#pragma once

#include "PbPlugin.h"
#include "PbLayout.h"
#include "PbDisplays.h"

/** Anzeige-Bereich von FH Vintage EQ (über der Reglerzeile des Rahmens), Alu v2 (Schema 7c): oben die Kurve in einer
    Mulde, darunter Reihe 1 mit drei Abschnitten auf der Platte - TIEFEN | MITTEN | HÖHEN - (pb::Plate::sections:
    Titel, senkrechte Nähte; waagerechte Naht darunter). Über einem Regler mit eigener Frequenzstufe steht ein
    Frequenz-Stepper (pb::LabeledChoice "FREQ.", ‹ Wert ›); Regler ohne Stepper lassen den Platz frei, damit die Knöpfe
    auf einer Linie bleiben. Reihe 2 (Kanal, Röhre, Ausgang) ist die Reglerzeile des Rahmens.
    Die Plate rechnet in Editor-Koordinaten nur senkrecht (y + getY()); x ist hier die eigene Breite. */
namespace vintage
{
    class Panel : public pb::Plate
    {
    public:
        Panel (pb::Processor& p, std::unique_ptr<pb::ResponseDisplay> responseDisplay)
            : pb::Plate (&p), curve (own (std::move (responseDisplay)))
        {
            // Spalten in der Reihenfolge der Abschnitte: Regler und (falls vorhanden) seine Frequenzstufe, je mit Tooltip
            struct Column { const char *knobId, *knobTip, *freqId, *freqTip; };
            const Column columns[] = {
                { "lowBoost",  "tip.lowBoost",  "lowFreq",     "tip.lowFreq" },
                { "lowAtten",  "tip.lowAtten",  nullptr,       nullptr },
                { "midLow",    "tip.midLow",    "midLowFreq",  "tip.midLowFreq" },
                { "dip",       "tip.dip",       "dipFreq",     "tip.dipFreq" },
                { "midHigh",   "tip.midHigh",   "midHighFreq", "tip.midHighFreq" },
                { "highBoost", "tip.highBoost", "highFreq",    "tip.highFreq" },
                { "highWidth", "tip.highWidth", nullptr,       nullptr },
                { "highAtten", "tip.highAtten", "attenFreq",   "tip.attenFreq" } };

            for (auto& [knobId, knobTip, freqId, freqTip] : columns)
            {
                auto& knob = control (knobId);
                pb::setTooltipKey (knob, knobTip);
                knobs.push_back (&knob);

                pb::LabeledChoice* stepper = nullptr;
                if (freqId != nullptr)
                {
                    stepper = &make<pb::LabeledChoice> (p.params, freqId, 10.0f, stepperLabelH, "label.freq");
                    pb::setTooltipKey (stepper->stepper, freqTip);
                }
                steppers.push_back (stepper);
            }
        }

        void layout() override
        {
            const int top = getY();   // Editor-Koordinate der Oberkante
            const int rowH = knobs.front()->getRowHeight();
            const int sectionH = titleH + stepperBlockH + 4 + rowH;
            const int curveH = getHeight() - sectionH - gapBelowCurve - 4;
            place (curve, 0, top, getWidth(), curveH);

            const int y0 = top + curveH + gapBelowCurve;
            const int pad = 7;
            // 8 Spalten: Tiefen 2, Mitten 3, Höhen 3 - dazwischen Nähte
            const int col = juce::jmin (ds::aluMetrics::colW, (getWidth() - 6 * pad) / 8);

            std::vector<Section> secs = { { "section.low", {} }, { "section.mid", {} }, { "section.high", {} } };
            size_t index = 0;
            for (size_t s = 0; s < secs.size(); ++s)
                for (int i = 0; i < (s == 0 ? 2 : 3); ++i, ++index)
                {
                    auto* knob = knobs[index];
                    auto* stepper = steppers[index];
                    secs[s].flow.add (col, [this, knob, stepper, col, y = y0 + titleH] (int x)
                    {
                        if (stepper != nullptr)
                            place (*stepper, x + (col - stepperW) / 2, y, stepperW, stepperBlockH);
                        placeColumn (*knob, x + (col - knob->getColumnWidth (col)) / 2, y + stepperBlockH + 4, col);
                    });
                }

            int span = 0;
            for (auto& s : secs) span += s.flow.width() + 2 * pad;
            sections (0, getWidth(), y0, sectionH, secs, pad);
            seamH ((getWidth() - span) / 2, y0 + sectionH + 2, span);
        }

    private:
        static constexpr int titleH = 18, gapBelowCurve = 10, stepperW = 86, stepperLabelH = 12,
                             stepperBlockH = stepperLabelH + 3 + ds::aluMetrics::stepperH + 8;

        pb::ResponseDisplay& curve;
        std::vector<pb::ParamControl*> knobs;
        std::vector<pb::LabeledChoice*> steppers;
    };
}
