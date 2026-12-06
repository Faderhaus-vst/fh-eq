#include "PbPlugin.h"
#include "EqDsp.h"
#include "PbDisplays.h"

using namespace juce;

/** FH EQ: der einfache 3-Band-EQ - Tiefen, Mitten, Höhen und zwei Trennfrequenzen, ohne Latenz. */
class EqProcessor : public pb::Processor
{
public:
    EqProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::dbParam ("low", "param.low", -15.0f, 15.0f, 0.0f));
        layout.add (pb::dbParam ("mid", "param.mid", -15.0f, 15.0f, 0.0f));
        layout.add (pb::dbParam ("high", "param.high", -15.0f, 15.0f, 0.0f));
        layout.add (pb::hzParam ("lowFreq", "param.lowFreq", 30.0f, 1000.0f, 250.0f));
        layout.add (pb::hzParam ("highFreq", "param.highFreq", 1000.0f, 15000.0f, 2500.0f));
        return layout;
    }

    StringArray getEditorParameters() const override { return { "low", "mid", "high", "lowFreq", "highFreq" }; }
    Point<int> getEditorSize() const override { return { 600, 360 }; }

    /** Werks-Presets: je Kategorie von zurückhaltend bis extrem. Nur Abweichungen vom Standard
        (alle Bänder 0 dB, Trennung 250 Hz / 2,5 kHz). */
    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "Korrektur", "Tiefen leicht raus",     { { "low", -4 }, { "lowFreq", 120 } } },
            { "Korrektur", "Tiefen weg",             { { "low", -15 }, { "lowFreq", 200 } } },
            { "Korrektur", "Mitten raus",            { { "mid", -6 } } },
            { "Korrektur", "Höhen weg",            { { "high", -15 }, { "highFreq", 2200 } } },

            { "Drums", "Kick mehr Druck",            { { "low", 4 }, { "lowFreq", 90 }, { "mid", -2 }, { "highFreq", 4000 }, { "high", 1.5f } } },
            { "Drums", "Kick nach vorn",             { { "low", -2 }, { "mid", 5 }, { "high", 3 }, { "lowFreq", 80 }, { "highFreq", 700 } } },

            { "Bass", "Bass warm",                   { { "low", 3 }, { "lowFreq", 150 }, { "high", -3 }, { "highFreq", 3000 } } },
            { "Bass", "Bass mit Biss",               { { "low", 1 }, { "lowFreq", 200 }, { "mid", 4 }, { "highFreq", 1500 }, { "high", -2 } } },

            { "Gesang", "Gesang klar",               { { "low", -3 }, { "lowFreq", 150 }, { "high", 2.5f }, { "highFreq", 5000 } } },
            { "Gesang", "Gesang Präsenz",          { { "low", -2 }, { "lowFreq", 200 }, { "mid", 3.5f }, { "highFreq", 5000 }, { "high", 1 } } },

            { "Bus", "Mix aufhellen",                { { "high", 2 }, { "highFreq", 8000 } } },
            { "Bus", "Loudness-Kurve",               { { "low", 3 }, { "lowFreq", 120 }, { "mid", -1.5f }, { "high", 3 }, { "highFreq", 6000 } } },

            { "Kreativ", "Telefon",                  { { "low", -15 }, { "lowFreq", 600 }, { "mid", 6 }, { "high", -15 }, { "highFreq", 3000 } } },
            { "Kreativ", "Extreme Mitten",           { { "low", -9 }, { "mid", 10 }, { "high", -7 }, { "lowFreq", 600 }, { "highFreq", 6900 } } },
        };
    }

    std::unique_ptr<Component> createDisplay() override
    {
        return std::make_unique<pb::ResponseDisplay> (
            [this] { const auto s = settings(); return String (s.lowDb) + "/" + String (s.midDb) + "/" + String (s.highDb) + "/"
                                                       + String (s.lowFreq) + "/" + String (s.highFreq) + "/" + String (displayRate()); },
            [this] (double hz) { return EqDsp::responseDb (settings(), hz, displayRate()); },
            18.0f, 6.0f,
            [this] { return std::vector<double> { param ("lowFreq"), param ("highFreq") }; });   // Griffe an den Trennfrequenzen
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override { dsp.process (buffer, settings()); }

private:
    EqDsp::Settings settings() const
    {
        EqDsp::Settings s;
        s.lowDb = param ("low");
        s.midDb = param ("mid");
        s.highDb = param ("high");
        s.lowFreq = param ("lowFreq");
        s.highFreq = param ("highFreq");
        return s;
    }

    double displayRate() const { return jmax (44100.0, getProcessingSampleRate()); }

    EqDsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EqProcessor(); }
