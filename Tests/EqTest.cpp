// Messprogramm für FH EQ - läuft im Release-CI, Release nur wenn alles grün ist.
#include "EqDsp.h"
#include "PbTest.h"

using namespace pbtest;

namespace
{
    constexpr double sr = 48000.0;

    EqDsp preparedWith (const EqDsp::Settings& s, int channels = 2)
    {
        EqDsp dsp;
        dsp.prepare (sr, 512, channels);
        auto prime = silence (0.1, sr, channels);
        dsp.process (prime, s);
        dsp.reset();
        return dsp;
    }

    /** Gemessener Pegel (dB) eines Sinus nach dem EQ, eingeschwungen. hz muss ein Vielfaches von 2 sein. */
    float measureDb (const EqDsp::Settings& s, double hz)
    {
        auto dsp = preparedWith (s);
        auto x = sine (hz, 1.0, sr, 0.25f);
        dsp.process (x, s);
        return toDb (magnitudeAt (x, hz, sr, 0, 24000, 24000) / 0.25f);
    }

    EqDsp::Settings make (float low, float mid, float high, float lowFreq = 250.0f, float highFreq = 2500.0f)
    {
        EqDsp::Settings s;
        s.lowDb = low;
        s.midDb = mid;
        s.highDb = high;
        s.lowFreq = lowFreq;
        s.highFreq = highFreq;
        return s;
    }

    const double probe[] = { 20.0, 60.0, 250.0, 800.0, 2500.0, 6000.0, 16000.0 };
}

int main()
{
    Report r ("FH EQ");

    // Alle Bänder 0 dB: Betrag flach (die Weichen summieren sich zum Allpass)
    {
        float worst = 0.0f;
        for (double hz : probe)
            worst = juce::jmax (worst, std::abs (measureDb ({}, hz)));
        r.check (worst < 0.02f, "0 dB überall: flach (größte Abweichung " + fmt (worst, 3) + " dB)");
    }

    // Einzelne Bänder
    {
        const auto lowBoost = make (12.0f, 0.0f, 0.0f);
        const auto a = measureDb (lowBoost, 40.0), b = measureDb (lowBoost, 6000.0);
        r.check (near (a, 12.0f, 0.2f) && near (b, 0.0f, 0.1f), "Low +12 dB: 40 Hz " + fmt (a) + " dB, 6 kHz " + fmt (b) + " dB");

        const auto midCut = make (0.0f, -12.0f, 0.0f);
        const auto c = measureDb (midCut, 800.0), d = measureDb (midCut, 20.0), e = measureDb (midCut, 16000.0);
        r.check (near (c, -12.0f, 0.5f) && near (d, 0.0f, 0.1f) && near (e, 0.0f, 0.1f),
                 "Mid -12 dB: 800 Hz " + fmt (c) + " dB, 20 Hz " + fmt (d) + " dB, 16 kHz " + fmt (e) + " dB");

        const auto highBoost = make (0.0f, 0.0f, 9.0f);
        const auto f = measureDb (highBoost, 16000.0), g = measureDb (highBoost, 60.0);
        r.check (near (f, 9.0f, 0.2f) && near (g, 0.0f, 0.1f), "High +9 dB: 16 kHz " + fmt (f) + " dB, 60 Hz " + fmt (g) + " dB");

        const auto allUp = make (6.0f, 6.0f, 6.0f, 120.0f, 6000.0f);
        float worst = 0.0f;
        for (double hz : probe)
            worst = juce::jmax (worst, std::abs (measureDb (allUp, hz) - 6.0f));
        r.check (worst < 0.02f, "alle +6 dB: überall +6 dB (größte Abweichung " + fmt (worst, 3) + " dB)");
    }

    // Trennfrequenzen: Weiche 1 bei 250 Hz -> Tiefen +12 wirken dort mit etwa der Hälfte (LR-Weiche: -6 dB je Zweig)
    {
        const auto s = make (12.0f, 0.0f, 0.0f, 500.0f, 5000.0f);
        const auto at = measureDb (s, 500.0);
        r.check (at > 3.0f && at < 9.0f, "Low +12 dB, Trennung 500 Hz: bei 500 Hz " + fmt (at) + " dB (Übergang)");
        const auto above = measureDb (s, 2500.0);
        r.check (above < 0.5f, "Low +12 dB, Trennung 500 Hz: bei 2,5 kHz " + fmt (above) + " dB (kaum noch)");
    }

    // Anzeige = Messung
    {
        float worst = 0.0f;
        for (auto s : { make (10.0f, -7.0f, 4.0f, 90.0f, 3000.0f), make (-15.0f, 15.0f, -15.0f, 600.0f, 1200.0f), make (3.0f, 0.0f, -9.0f) })
            for (double hz : probe)
                worst = juce::jmax (worst, std::abs (measureDb (s, hz) - (float) EqDsp::responseDb (s, hz, sr)));
        r.check (worst < 0.05f, "Anzeige zeigt den echten Frequenzgang (größte Abweichung " + fmt (worst, 3) + " dB)");
    }

    // Latenz 0: Impuls bei 0 dB -> Antwort beginnt im Impuls-Sample, nichts davor
    {
        auto dsp = preparedWith ({});
        auto x = impulse (4096, 300);
        dsp.process (x, {});
        r.check (peak (x, 0, 300) == 0.0f && std::abs (x.getSample (0, 300)) > 0.3f, "Latenz 0: Antwort beginnt im Impuls-Sample");
    }

    // Regler und Trennfrequenzen bewegen: ohne Sprung
    {
        EqDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = sine (300.0, 3.0, sr, 0.25f);
        for (int start = 0, block = 0; start < x.getNumSamples(); start += 256, ++block)
        {
            const bool a = (block / 20) % 2 == 1, b = (block / 33) % 2 == 1;
            auto s = make (a ? 15.0f : -15.0f, b ? -15.0f : 15.0f, 0.0f, a ? 900.0f : 40.0f, b ? 14000.0f : 1000.0f);
            juce::AudioBuffer<float> view (x.getArrayOfWritePointers(), 2, start, juce::jmin (256, x.getNumSamples() - start));
            dsp.process (view, s);
        }
        // natürlicher Schritt bei +15 dB: 300 Hz, 0,25 * 5,6 -> 0,055
        r.check (maxStep (x) < 0.09f && allFinite (x), "Regler und Trennfrequenzen bewegen ohne Sprung (größter Schritt " + fmt (maxStep (x), 4) + ")");
    }

    // Mono, Extremwerte, Stille
    {
        auto s = make (15.0f, 15.0f, 15.0f, 1000.0f, 1000.0f);
        auto dsp = preparedWith (s);
        auto x = noise (0.5, sr, 1.0f);
        dsp.process (x, s);
        r.check (allFinite (x), "+15 dB überall auf lautes Rauschen: keine ungültigen Werte");

        auto mono = preparedWith (make (-6.0f, -6.0f, -6.0f), 1);
        auto m = sine (1000.0, 0.5, sr, 0.5f, 1);
        mono.process (m, make (-6.0f, -6.0f, -6.0f));
        r.check (near (peakDb (m, 12000), toDb (0.5f) - 6.0f, 0.05f), "Mono: -6 dB überall wirkt");

        auto quiet = silence (0.5, sr);
        dsp.process (quiet, s);
        r.check (peak (quiet, 12000) < 1.0e-6f, "Stille bleibt still");
    }

    return r.finish();
}
