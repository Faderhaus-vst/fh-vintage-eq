// FH Vintage EQ: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: FH Kit\I18N.md.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        // Parameter
        { "param.lowFreq",     "Low Freq",       "Tiefen-Freq." },
        { "param.lowBoost",    "Boost",          "Boost" },
        { "param.lowAtten",    "Atten",          "Absenkung" },
        { "param.highFreq",    "High Freq",      "Höhen-Freq." },
        { "param.highBoost",   "Boost",          "Boost" },
        { "param.highWidth",   "Bandwidth",      "Bandbreite" },
        { "param.attenFreq",   "Atten Freq",     "Absenk-Freq." },
        { "param.highAtten",   "Atten",          "Absenkung" },
        { "param.midLowFreq",  "Low Peak Freq",  "Tief-Freq." },
        { "param.midLow",      "Low Peak",       "Tief-Peak" },
        { "param.dipFreq",     "Dip Freq",       "Senke-Freq." },
        { "param.dip",         "Dip",            "Senke" },
        { "param.midHighFreq", "High Peak Freq", "Hoch-Freq." },
        { "param.midHigh",     "High Peak",      "Hoch-Peak" },
        { "param.drive",       "Tube",           "Röhre" },
        { "param.output",      "Output",         "Ausgang" },
        { "param.channel",     "Channel",        "Kanal" },

        // Auswahl
        { "choice.freq.1k5",        "1.5 kHz", "1,5 kHz" },
        { "choice.channel.stereo",  "Stereo",  "Stereo" },
        { "choice.channel.mid",     "Mid",     "Mitte" },
        { "choice.channel.side",    "Side",    "Seite" },

        // Oberfläche
        { "label.freq",     "Freq",  "Freq." },
        { "section.low",    "Low",   "Tiefen" },
        { "section.mid",    "Mid",   "Mitten" },
        { "section.high",   "High",  "Höhen" },

        // Tooltips
        { "tip.lowFreq",     "Low section step: boost and attenuation work around this frequency",
                             "Stufe der Tiefen: Boost und Absenkung wirken um diese Frequenz" },
        { "tip.lowBoost",    "Low boost (shelf with a slight bump). Together with Atten: boost below, dip above",
                             "Tiefen-Boost (Kuhschwanz mit leichter Wölbung). Zusammen mit Absenkung: Anhebung darunter, Senke darüber" },
        { "tip.lowAtten",    "Low attenuation, a broad gentle shelf centred a bit higher than the boost",
                             "Tiefen-Absenkung, ein breiter sanfter Kuhschwanz etwas oberhalb des Boosts" },
        { "tip.highFreq",    "Frequency of the high boost", "Frequenz des Höhen-Boosts" },
        { "tip.highBoost",   "High boost (bell)", "Höhen-Boost (Glocke)" },
        { "tip.highWidth",   "Bandwidth of the high boost: left sharp, right broad", "Bandbreite des Höhen-Boosts: links schmal, rechts breit" },
        { "tip.attenFreq",   "Frequency of the high attenuation shelf", "Frequenz des Höhen-Kuhschwanzes" },
        { "tip.highAtten",   "High attenuation (shelf)", "Höhen-Absenkung (Kuhschwanz)" },
        { "tip.midLowFreq",  "Frequency of the low mid peak", "Frequenz der tiefen Mitten-Anhebung" },
        { "tip.midLow",      "Low mid peak", "Anhebung der tiefen Mitten" },
        { "tip.dipFreq",     "Frequency of the mid dip", "Frequenz der Mitten-Senke" },
        { "tip.dip",         "Mid dip", "Senke in den Mitten" },
        { "tip.midHighFreq", "Frequency of the high mid peak", "Frequenz der hohen Mitten-Anhebung" },
        { "tip.midHigh",     "High mid peak", "Anhebung der hohen Mitten" },

        // Preset-Kategorien
        { "category.master",     "Master",     "Master" },
        { "category.bus",        "Bus",        "Bus" },
        { "category.correction", "Correction", "Korrektur" },
        { "category.midSide",    "Mid/Side",   "Mitte/Seite" },

        // Werks-Presets
        { "preset.gentleAir",     "Gentle Air",       "Sanfte Luft" },
        { "preset.warmMaster",    "Warm Master",      "Warmer Master" },
        { "preset.lowEndTrick",   "Low End Trick",    "Tiefen-Trick" },
        { "preset.subTrick",      "Sub Trick 30 Hz",  "Sub-Trick 30 Hz" },
        { "preset.openTop",       "Open Top",         "Offene Höhen" },
        { "preset.loudnessCurve", "Loudness Curve",   "Loudness-Kurve" },
        { "preset.drumBusPunch",  "Drum Bus Punch",   "Drumbus mit Druck" },
        { "preset.tubeGlue",      "Tube Glue",        "Röhrenkleber" },
        { "preset.lessMud",       "Less Mud",         "Weniger Mulm" },
        { "preset.tameHarsh",     "Tame Harshness",   "Schärfe zähmen" },
        { "preset.sideAir",       "Air on the Sides", "Luft an den Seiten" },
        { "preset.midFoundation", "Solid Centre",     "Feste Mitte" },
    };
    return table;
}
