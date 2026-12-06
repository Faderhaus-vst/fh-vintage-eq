#include "PbPlugin.h"
#include "VintageEqDsp.h"
#include "VintageEqPanel.h"

using namespace juce;

/** FH Vintage EQ: passiver Röhren-EQ fürs Mastering. Feste Frequenzstufen, Tiefen mit Boost und Absenkung zugleich,
    Höhen-Boost mit Bandbreite, Höhen-Absenkung, Mitten (Anhebung tief, Senke, Anhebung hoch), Röhrenstufe. Ohne Latenz. */
class VintageEqProcessor : public pb::Processor
{
public:
    VintageEqProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        const auto steps = [] (const char* id, const char* key, float def)
        {
            return pb::floatParam (id, key, 0.0f, 10.0f, def, {}, 0.0f, 1);
        };

        pb::Layout layout;
        // Tiefen
        layout.add (pb::choiceParam ("lowFreq", "param.lowFreq", { "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2));
        layout.add (steps ("lowBoost", "param.lowBoost", 0.0f));
        layout.add (steps ("lowAtten", "param.lowAtten", 0.0f));
        // Höhen
        layout.add (pb::choiceParam ("highFreq", "param.highFreq", { "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 4));
        layout.add (steps ("highBoost", "param.highBoost", 0.0f));
        layout.add (steps ("highWidth", "param.highWidth", 5.0f));
        layout.add (pb::choiceParam ("attenFreq", "param.attenFreq", { "5 kHz", "10 kHz", "20 kHz" }, 1));
        layout.add (steps ("highAtten", "param.highAtten", 0.0f));
        // Mitten
        layout.add (pb::choiceParam ("midLowFreq", "param.midLowFreq", { "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1 kHz" }, 2));
        layout.add (steps ("midLow", "param.midLow", 0.0f));
        layout.add (pb::choiceParam ("dipFreq", "param.dipFreq",
                                     { "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1 kHz", "choice.freq.1k5", "2 kHz", "3 kHz",
                                       "4 kHz", "5 kHz", "7 kHz" }, 4));
        layout.add (steps ("dip", "param.dip", 0.0f));
        layout.add (pb::choiceParam ("midHighFreq", "param.midHighFreq", { "choice.freq.1k5", "2 kHz", "3 kHz", "4 kHz", "5 kHz" }, 2));
        layout.add (steps ("midHigh", "param.midHigh", 0.0f));
        // Röhre und Ausgang
        layout.add (pb::percentParam ("drive", "param.drive", 0.2f));
        layout.add (pb::dbParam ("output", "param.output", -12.0f, 12.0f, 0.0f));
        layout.add (pb::choiceParam ("channel", "param.channel",
                                     { "choice.channel.stereo", "choice.channel.mid", "choice.channel.side" }, 0));
        return layout;
    }

    StringArray getEditorParameters() const override { return { "channel", "drive", "output" }; }
    Point<int> getEditorSize() const override { return { 960, 600 }; }
    Colour getPluginColour() const override { return ds::alu::pluginColour ("Vintage EQ"); }   // Schema 7c

    /** Werks-Presets fürs Mastering: je Kategorie von zurückhaltend bis kräftig. Nur Abweichungen vom Standard
        (alles 0, Stufen 60 Hz / 10 kHz / 10 kHz / 500 Hz / 1 kHz / 3 kHz, Bandbreite 5, Röhre 20 %). */
    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "category.master", "preset.gentleAir",     { { "highFreq", 5 }, { "highBoost", 2 }, { "highWidth", 7 }, { "attenFreq", 2 }, { "highAtten", 1 } } },
            { "category.master", "preset.warmMaster",    { { "lowFreq", 3 }, { "lowBoost", 2 }, { "attenFreq", 1 }, { "highAtten", 1.5f }, { "drive", 35 }, { "output", -0.5f } } },
            { "category.master", "preset.lowEndTrick",   { { "lowBoost", 5 }, { "lowAtten", 4 }, { "drive", 25 } } },
            { "category.master", "preset.subTrick",      { { "lowFreq", 1 }, { "lowBoost", 6 }, { "lowAtten", 5 }, { "output", -0.5f } } },
            { "category.master", "preset.openTop",       { { "highFreq", 4 }, { "highBoost", 3.5f }, { "highWidth", 8 }, { "dipFreq", 7 }, { "dip", 1.5f }, { "output", -1 } } },
            { "category.master", "preset.loudnessCurve", { { "lowBoost", 4 }, { "lowAtten", 2 }, { "dipFreq", 2 }, { "dip", 2 }, { "highFreq", 5 }, { "highBoost", 3 }, { "highWidth", 7 }, { "output", -1.5f } } },

            { "category.bus", "preset.drumBusPunch",     { { "lowBoost", 4 }, { "lowAtten", 2 }, { "dipFreq", 2 }, { "dip", 2.5f }, { "midHighFreq", 3 }, { "midHigh", 2 }, { "drive", 45 }, { "output", -1 } } },
            { "category.bus", "preset.tubeGlue",         { { "lowFreq", 3 }, { "lowBoost", 1.5f }, { "highFreq", 6 }, { "highBoost", 1.5f }, { "highWidth", 9 }, { "drive", 60 } } },

            { "category.correction", "preset.lessMud",   { { "dipFreq", 1 }, { "dip", 3 }, { "lowFreq", 1 }, { "lowBoost", 1.5f } } },
            { "category.correction", "preset.tameHarsh", { { "dipFreq", 7 }, { "dip", 2.5f }, { "attenFreq", 1 }, { "highAtten", 2 } } },

            { "category.midSide", "preset.sideAir",      { { "channel", 2 }, { "highFreq", 5 }, { "highBoost", 4 }, { "highWidth", 8 }, { "drive", 0 } } },
            { "category.midSide", "preset.midFoundation",{ { "channel", 1 }, { "lowBoost", 3 }, { "lowAtten", 2 }, { "midHighFreq", 2 }, { "midHigh", 1.5f } } },
        };
    }

    std::unique_ptr<Component> createDisplay() override
    {
        auto curve = std::make_unique<pb::ResponseDisplay> (
            [this] { return stateKey(); },
            [this] (double hz) { return VintageEqDsp::responseDb (settings(), hz, displayRate()); },
            15.0f, 6.0f,   // Schema 7c: Frequenzgang ±15 dB
            [this] { return activeBands(); });
        return std::make_unique<vintage::Panel> (*this, std::move (curve));
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override { dsp.process (buffer, settings()); }

private:
    VintageEqDsp::Settings settings() const
    {
        VintageEqDsp::Settings s;
        s.lowFreq = (int) param ("lowFreq");
        s.lowBoost = param ("lowBoost");
        s.lowAtten = param ("lowAtten");
        s.highFreq = (int) param ("highFreq");
        s.highBoost = param ("highBoost");
        s.highWidth = param ("highWidth");
        s.attenFreq = (int) param ("attenFreq");
        s.highAtten = param ("highAtten");
        s.midLowFreq = (int) param ("midLowFreq");
        s.midLow = param ("midLow");
        s.dipFreq = (int) param ("dipFreq");
        s.dip = param ("dip");
        s.midHighFreq = (int) param ("midHighFreq");
        s.midHigh = param ("midHigh");
        s.drive = param ("drive");
        s.outputDb = param ("output");
        s.channel = (VintageEqDsp::Channel) jlimit (0, 2, (int) param ("channel"));
        return s;
    }

    String stateKey() const
    {
        String key;
        for (auto* id : { "lowFreq", "lowBoost", "lowAtten", "highFreq", "highBoost", "highWidth", "attenFreq", "highAtten",
                          "midLowFreq", "midLow", "dipFreq", "dip", "midHighFreq", "midHigh" })
            key << param (id) << "/";
        return key + String (displayRate());
    }

    /** Griffe auf der Kurve: an den Stufen der Bänder, die gerade wirken. */
    std::vector<double> activeBands() const
    {
        const auto s = settings();
        std::vector<double> f;
        if (s.lowBoost > 0.0f || s.lowAtten > 0.0f) f.push_back (VintageEqDsp::step (VintageEqDsp::lowSteps, s.lowFreq));
        if (s.midLow > 0.0f)    f.push_back (VintageEqDsp::step (VintageEqDsp::midLowSteps, s.midLowFreq));
        if (s.dip > 0.0f)       f.push_back (VintageEqDsp::step (VintageEqDsp::dipSteps, s.dipFreq));
        if (s.midHigh > 0.0f)   f.push_back (VintageEqDsp::step (VintageEqDsp::midHighSteps, s.midHighFreq));
        if (s.highBoost > 0.0f) f.push_back (VintageEqDsp::step (VintageEqDsp::highSteps, s.highFreq));
        if (s.highAtten > 0.0f) f.push_back (VintageEqDsp::step (VintageEqDsp::attenSteps, s.attenFreq));
        return f;
    }

    double displayRate() const { return jmax (44100.0, getProcessingSampleRate()); }

    VintageEqDsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VintageEqProcessor(); }
