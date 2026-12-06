#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Svf.h"

/** DSP von FH EQ: drei Bänder (Tiefen, Mitten, Höhen) mit zwei Trennfrequenzen. Ohne Latenz.
    Aufteilung mit Linkwitz-Riley-Weichen (24 dB/Okt); die Tiefen laufen durch einen Allpass, damit alle drei Bänder
    phasengleich sind. Alle Regler auf 0 dB: Betrag exakt flach. */
class EqDsp
{
public:
    struct Settings
    {
        float lowDb = 0.0f, midDb = 0.0f, highDb = 0.0f;     // -15..+15 dB
        float lowFreq = 250.0f;                               // 30..1000 Hz: Tiefen | Mitten
        float highFreq = 2500.0f;                             // 1000..15000 Hz: Mitten | Höhen
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void process (juce::AudioBuffer<float>&, const Settings&);

    /** Exakter Frequenzgang in dB - für Anzeige und Test, mit denselben Filtern wie die Verarbeitung. */
    static double responseDb (const Settings&, double hz, double sampleRate);

private:
    /** Die Filter eines Kanals. */
    struct Bank
    {
        Svf lowA, lowB, upA, upB;           // Weiche 1: Tiefen | Rest
        Svf allpass;                        // Tiefen auf die Phase der Weiche 2 bringen
        Svf midA, midB, highA, highB;       // Weiche 2: Mitten | Höhen

        void configure (double lowHz, double highHz, double sampleRate);
        void reset();
    };

    double sampleRate = 44100.0;
    Bank banks[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> lowGain { 1.0f }, midGain { 1.0f }, highGain { 1.0f },
                                                                          lowHz { 250.0f }, highHz { 2500.0f };
};
