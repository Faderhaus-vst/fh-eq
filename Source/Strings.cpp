// FH EQ: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: FH Kit\I18N.md.
// Preset-Namen: Schlüssel = bisheriger deutscher Name (steht so in gespeicherten Projekten), nie ändern.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        // Parameter
        { "param.low",      "Low",       "Low" },
        { "param.mid",      "Mid",       "Mid" },
        { "param.high",     "High",      "High" },
        { "param.lowFreq",  "Low Freq",  "Low Freq" },
        { "param.highFreq", "High Freq", "High Freq" },

        // Preset-Kategorien (Kreativ, Gesang aus dem Kit)
        { "Korrektur",      "Correction", "Korrektur" },

        // Werks-Presets
        { "Tiefen leicht raus", "Less Lows",          "Tiefen leicht raus" },
        { "Tiefen weg",         "Cut Lows",           "Tiefen weg" },
        { "Mitten raus",        "Cut Mids",           "Mitten raus" },
        { "Höhen weg",          "Cut Highs",          "Höhen weg" },
        { "Kick mehr Druck",    "Kick More Punch",    "Kick mehr Druck" },
        { "Kick nach vorn",     "Kick Forward",       "Kick nach vorn" },
        { "Bass warm",          "Warm Bass",          "Bass warm" },
        { "Bass mit Biss",      "Bass with Bite",     "Bass mit Biss" },
        { "Gesang klar",        "Clear Vocals",       "Gesang klar" },
        { "Gesang Präsenz",     "Vocal Presence",     "Gesang Präsenz" },
        { "Mix aufhellen",      "Brighten Mix",       "Mix aufhellen" },
        { "Loudness-Kurve",     "Loudness Curve",     "Loudness-Kurve" },
        { "Telefon",            "Telephone",          "Telefon" },
        { "Extreme Mitten",     "Extreme Mids",       "Extreme Mitten" },
    };
    return table;
}
