#include "VintageEqDsp.h"

namespace
{
    constexpr double lowBoostPerStep = 1.35, lowAttenPerStep = 1.0, highBoostPerStep = 1.6, highAttenPerStep = 1.6, midPerStep = 1.0;
    constexpr double lowBoostCorner = 1.2, lowBoostQ = 0.9, lowAttenCentre = 2.0;
    constexpr double highAttenQ = 0.55;
    constexpr int coefficientInterval = 8;   // beim Glätten: Filter alle 8 Samples neu einstellen

    /** Bandbreite 0..10 -> Güte 2,5 (schmal) .. 0,35 (breit), logarithmisch. */
    double highQFor (float width) { return 2.5 * std::pow (0.35 / 2.5, juce::jlimit (0.0f, 10.0f, width) / 10.0); }

    /** Güte der Mitten wird mit der Stärke etwas enger (wie bei passiven Netzwerken: kräftiger = spitzer). */
    double midQ (double baseQ, double db) { return baseQ * (1.0 + 0.04 * std::abs (db)); }

    float clampSteps (float v) { return juce::jlimit (0.0f, 10.0f, v); }
}

VintageEqDsp::Shape VintageEqDsp::shapeFor (const Settings& s)
{
    Shape p;
    p.lowHz       = step (lowSteps, s.lowFreq);
    p.lowBoostDb  = clampSteps (s.lowBoost) * lowBoostPerStep;
    p.lowAttenDb  = -clampSteps (s.lowAtten) * lowAttenPerStep;
    p.highHz      = step (highSteps, s.highFreq);
    p.highQ       = highQFor (s.highWidth);
    p.highBoostDb = clampSteps (s.highBoost) * highBoostPerStep;
    p.attenHz     = step (attenSteps, s.attenFreq);
    p.highAttenDb = -clampSteps (s.highAtten) * highAttenPerStep;
    p.midLowHz    = step (midLowSteps, s.midLowFreq);
    p.midLowDb    = clampSteps (s.midLow) * midPerStep;
    p.dipHz       = step (dipSteps, s.dipFreq);
    p.dipDb       = -clampSteps (s.dip) * midPerStep;
    p.midHighHz   = step (midHighSteps, s.midHighFreq);
    p.midHighDb   = clampSteps (s.midHigh) * midPerStep;
    return p;
}

void VintageEqDsp::Bank::configure (const Shape& p, double sr)
{
    lowBoost.set (Svf::Mode::lowShelf, p.lowHz * lowBoostCorner, lowBoostQ, p.lowBoostDb, sr);
    lowAtten.set (p.lowHz * lowAttenCentre, p.lowAttenDb, sr);
    midLow.set (Svf::Mode::peak, p.midLowHz, midQ (0.9, p.midLowDb), p.midLowDb, sr);
    dip.set (Svf::Mode::peak, p.dipHz, midQ (0.8, p.dipDb), p.dipDb, sr);
    midHigh.set (Svf::Mode::peak, p.midHighHz, midQ (1.0, p.midHighDb), p.midHighDb, sr);
    highBoost.set (Svf::Mode::peak, p.highHz, p.highQ, p.highBoostDb, sr);
    // Höhen-Absenkung: Kuhschwanz, über 0,45 x Abtastrate gekappt (20 kHz bei 44,1 kHz)
    highAtten.set (Svf::Mode::highShelf, std::fmin (p.attenHz, 0.45 * sr), highAttenQ, p.highAttenDb, sr);
}

void VintageEqDsp::Bank::reset()
{
    for (auto* f : { &lowBoost, &midLow, &dip, &midHigh, &highBoost, &highAtten })
        f->reset();
    lowAtten.reset();
}

float VintageEqDsp::tubeCurve (float x, float d) noexcept
{
    if (d <= 0.0f)
        return x;
    d = juce::jmin (d, 1.0f);
    const float g = std::pow (10.0f, d * 12.0f / 20.0f);    // bis +12 dB in die Röhre, danach wieder zurück
    const float u = g * x;
    // weiche Kennlinie 3. Ordnung: Steigung 1 bei 0, flach bei |u| = 1,5 (Ausgang 1)
    const float s = std::abs (u) < 1.5f ? u - (4.0f / 27.0f) * u * u * u : (u > 0.0f ? 1.0f : -1.0f);
    const float even = 0.3f * d * s * s;                      // Unsymmetrie der Röhre: 2. Harmonische
    return (s + even) / g;
}

void VintageEqDsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    for (auto& h : hz)     h.reset (sr, 0.03);
    for (auto& a : amount) a.reset (sr, 0.03);
    drive.reset (sr, 0.03);
    output.reset (sr, 0.02);
    midAmount.reset (sr, 0.03);
    sideAmount.reset (sr, 0.03);
    dcCoeff = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * 5.0 / sr));   // Gleichanteil-Filter 5 Hz
    initialised = false;
    reset();
}

void VintageEqDsp::reset()
{
    for (auto& h : hz)     h.setCurrentAndTargetValue (h.getTargetValue());
    for (auto& a : amount) a.setCurrentAndTargetValue (a.getTargetValue());
    for (auto* v : { &drive, &output, &midAmount, &sideAmount })
        v->setCurrentAndTargetValue (v->getTargetValue());
    dcState[0] = dcState[1] = 0.0f;
    countdown = 0;

    Shape p {};
    p.lowHz = hz[0].getCurrentValue();      p.highHz = hz[1].getCurrentValue();   p.attenHz = hz[2].getCurrentValue();
    p.midLowHz = hz[3].getCurrentValue();   p.dipHz = hz[4].getCurrentValue();    p.midHighHz = hz[5].getCurrentValue();
    p.lowBoostDb = amount[0].getCurrentValue();  p.lowAttenDb = amount[1].getCurrentValue();
    p.highQ = amount[2].getCurrentValue();       p.highBoostDb = amount[3].getCurrentValue();
    p.highAttenDb = amount[4].getCurrentValue(); p.midLowDb = amount[5].getCurrentValue();
    p.dipDb = amount[6].getCurrentValue();       p.midHighDb = amount[7].getCurrentValue();
    if (! initialised)   // noch nie eingestellt
        p = shapeFor ({});
    for (auto& b : banks)
    {
        b.reset();
        b.configure (p, sampleRate);
    }
}

void VintageEqDsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    const auto target = shapeFor (s);
    const double targetHz[] = { target.lowHz, target.highHz, target.attenHz, target.midLowHz, target.dipHz, target.midHighHz };
    const double targetAmount[] = { target.lowBoostDb, target.lowAttenDb, target.highQ, target.highBoostDb,
                                    target.highAttenDb, target.midLowDb, target.dipDb, target.midHighDb };

    // Erster Block nach prepare: ohne Glätten auf die Einstellung springen
    const bool first = ! initialised;
    initialised = true;
    for (int i = 0; i < 6; ++i)
        first ? hz[i].setCurrentAndTargetValue ((float) targetHz[i]) : hz[i].setTargetValue ((float) targetHz[i]);
    for (int i = 0; i < 8; ++i)
        first ? amount[i].setCurrentAndTargetValue ((float) targetAmount[i]) : amount[i].setTargetValue ((float) targetAmount[i]);
    if (first)
        for (auto& b : banks)
            b.configure (target, sampleRate);

    drive.setTargetValue (juce::jlimit (0.0f, 1.0f, s.drive));
    output.setTargetValue (juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 12.0f, s.outputDb)));
    midAmount.setTargetValue (s.channel == Channel::side ? 0.0f : 1.0f);
    sideAmount.setTargetValue (s.channel == Channel::mid ? 0.0f : 1.0f);

    const int n = buffer.getNumSamples();
    const int numChannels = juce::jmin (2, buffer.getNumChannels());
    auto* left = buffer.getWritePointer (0);
    auto* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < n; ++i)
    {
        bool smoothing = false;
        for (auto& h : hz)     smoothing = smoothing || h.isSmoothing();
        for (auto& a : amount) smoothing = smoothing || a.isSmoothing();

        if (smoothing)
        {
            float h[6], a[8];
            for (int k = 0; k < 6; ++k) h[k] = hz[k].getNextValue();
            for (int k = 0; k < 8; ++k) a[k] = amount[k].getNextValue();
            if (--countdown <= 0)
            {
                countdown = coefficientInterval;
                const Shape p { h[0], a[0], a[1], h[1], a[2], a[3], h[2], a[4], h[3], a[5], h[4], a[6], h[5], a[7] };
                for (int ch = 0; ch < numChannels; ++ch)
                    banks[ch].configure (p, sampleRate);
            }
        }
        else if (countdown > 0)
        {
            // Glätten eben fertig: genau auf den Zielwert stellen
            countdown = 0;
            for (int ch = 0; ch < numChannels; ++ch)
                banks[ch].configure (target, sampleRate);
        }

        const float wm = midAmount.getNextValue(), ws = sideAmount.getNextValue();
        const float d = drive.getNextValue(), out = output.getNextValue();

        // EQ immer in Mitte/Seite: bei Stereo bearbeiten beide (gleichwertig zu L/R, der EQ ist linear),
        // bei Mitte oder Seite wird nur ein Teil bearbeitet. Weiches Umschalten über die Gewichte.
        float l = left[i], r = right != nullptr ? right[i] : left[i];
        if (right != nullptr)
        {
            const float m = 0.5f * (l + r), sd = 0.5f * (l - r);
            const float m2 = m + wm * (banks[0].process (m) - m);
            const float s2 = sd + ws * (banks[1].process (sd) - sd);
            l = m2 + s2;
            r = m2 - s2;
        }
        else
        {
            l = l + wm * (banks[0].process (l) - l);   // Mono = nur Mitte
        }

        float* outs[2] = { &l, &r };
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float& v = *outs[ch];
            if (d > 0.0f)
            {
                // Röhrenstufe: Kennlinie, der Gleichanteil der 2. Harmonischen wird abgezogen
                const float shaped = tubeCurve (v, d);
                const float bend = shaped - v;
                dcState[ch] += dcCoeff * (bend - dcState[ch]);
                v = v + bend - dcState[ch];
            }
            else
            {
                dcState[ch] *= 1.0f - dcCoeff;
                v -= dcState[ch];
            }
            v *= out;
        }

        left[i] = l;
        if (right != nullptr)
            right[i] = r;
    }

    for (auto& st : dcState)
        if (! std::isfinite (st) || std::abs (st) < 1.0e-20f)
            st = 0.0f;
}

double VintageEqDsp::responseDb (const Settings& s, double f, double sr)
{
    Bank b;
    b.configure (shapeFor (s), sr);
    const auto h = b.lowBoost.response (f, sr) * b.lowAtten.response (f, sr) * b.midLow.response (f, sr) * b.dip.response (f, sr)
                 * b.midHigh.response (f, sr) * b.highBoost.response (f, sr) * b.highAtten.response (f, sr);
    return 20.0 * std::log10 (std::max (1.0e-9, std::abs (h)));
}
