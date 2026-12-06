// Messprogramm für FH Vintage EQ - läuft im Release-CI, Release nur wenn alles grün ist.
#include "VintageEqDsp.h"
#include "PbTest.h"
#include <array>

using namespace pbtest;
using S = VintageEqDsp::Settings;

namespace
{
    constexpr double sr = 48000.0;

    S neutral()
    {
        S s;
        s.drive = 0.0f;
        return s;
    }

    /** Gemessener Pegel (dB) eines Sinus nach dem EQ, eingeschwungen (Sekunde 1..2). */
    float measureDb (const S& s, double hz, float amplitude = 0.1f)
    {
        VintageEqDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = sine (hz, 2.0, sr, amplitude);
        dsp.process (x, s);
        return toDb (magnitudeAt (x, hz, sr, 0, 48000, 48000) / amplitude);
    }

    /** Größte Abweichung zwischen Messung und berechneter Kurve über die Prüffrequenzen. */
    float worstMismatch (const S& s)
    {
        float worst = 0.0f;
        for (double hz : { 20.0, 40.0, 60.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 12000.0, 16000.0 })
            worst = juce::jmax (worst, std::abs (measureDb (s, hz) - (float) VintageEqDsp::responseDb (s, hz, sr)));
        return worst;
    }

    float responseAt (const S& s, double hz) { return (float) VintageEqDsp::responseDb (s, hz, sr); }
}

int main()
{
    Report r ("FH Vintage EQ");

    // Neutral: alles 0, Röhre 0 -> Ausgang = Eingang (Rauschen, Sample für Sample)
    {
        VintageEqDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = noise (1.0, sr, 0.5f);
        auto ref = x;
        dsp.process (x, neutral());
        float diff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < x.getNumSamples(); ++i)
                diff = juce::jmax (diff, std::abs (x.getSample (ch, i) - ref.getSample (ch, i)));
        r.check (diff < 1.0e-5f, "neutral (alles 0, Röhre 0): Ausgang = Eingang (größte Abweichung " + fmt (toDb (diff), 1) + " dB)");
    }

    // Messung = berechnete Kurve (die Anzeige zeigt, was passiert)
    {
        S s = neutral();
        s.lowBoost = 6; s.lowAtten = 4; s.highBoost = 5; s.highAtten = 3; s.midLow = 4; s.dip = 3; s.midHigh = 2;
        const float m = worstMismatch (s);
        r.check (m < 0.1f, "Messung = Kurve der Anzeige, alle Bänder aktiv (größte Abweichung " + fmt (m, 3) + " dB)");
    }

    // Tiefen: jede Stufe, Boost 10 -> deutliche Anhebung unterhalb der Stufe, oberhalb (x8) fast nichts
    for (int i = 0; i < 4; ++i)
    {
        S s = neutral();
        s.lowFreq = i;
        s.lowBoost = 10;
        const float f = VintageEqDsp::step (VintageEqDsp::lowSteps, i);
        const float below = measureDb (s, f * 0.5), above = measureDb (s, f * 8.0);
        r.check (below > 11.0f && below < 15.0f && std::abs (above) < 1.0f,
                 "Low Boost 10 bei " + juce::String (f, 0) + " Hz: " + fmt (below) + " dB bei f/2, " + fmt (above) + " dB bei 8 f");

        S a = neutral();
        a.lowFreq = i;
        a.lowAtten = 10;
        const float cut = measureDb (a, f * 0.5);
        r.check (cut < -7.0f && cut > -10.5f, "Low Atten 10 bei " + juce::String (f, 0) + " Hz: " + fmt (cut) + " dB bei f/2");
    }

    // Der Trick: Boost und Absenkung zugleich -> Anhebung unterhalb, Senke darüber
    {
        S s = neutral();
        s.lowFreq = 2;   // 60 Hz
        s.lowBoost = 10;
        s.lowAtten = 10;
        const float sub = measureDb (s, 30.0), dipDb = measureDb (s, 120.0), high = measureDb (s, 2000.0);
        r.check (sub > 3.0f && dipDb < -3.0f && std::abs (high) < 0.5f,
                 "Boost 10 + Atten 10 bei 60 Hz: 30 Hz " + fmt (sub) + " dB, 120 Hz " + fmt (dipDb) + " dB, 2 kHz " + fmt (high) + " dB");
    }

    // Höhen-Boost: jede Stufe, Spitze an der Stufe; Bandbreite macht die Glocke breiter
    for (int i = 0; i < 7; ++i)
    {
        S s = neutral();
        s.highFreq = i;
        s.highBoost = 10;
        const float f = VintageEqDsp::step (VintageEqDsp::highSteps, i);
        const float at = measureDb (s, f), low = measureDb (s, 200.0);
        r.check (std::abs (at - 16.0f) < 0.3f && std::abs (low) < 0.5f,
                 "High Boost 10 bei " + juce::String (f / 1000.0f, 0) + " kHz: " + fmt (at) + " dB (Soll 16), 200 Hz " + fmt (low) + " dB");
    }
    {
        S narrow = neutral(), broad = neutral();
        narrow.highBoost = broad.highBoost = 8;
        narrow.highWidth = 0;
        broad.highWidth = 10;
        const float n = responseAt (narrow, 5000.0), b = responseAt (broad, 5000.0);
        r.check (b > n + 6.0f, "Bandbreite: eine Oktave unter 10 kHz schmal " + fmt (n) + " dB, breit " + fmt (b) + " dB");
    }

    // Höhen-Absenkung: jede Stufe, oberhalb abgesenkt, Tiefen unberührt
    for (int i = 0; i < 3; ++i)
    {
        S s = neutral();
        s.attenFreq = i;
        s.highAtten = 10;
        const float f = VintageEqDsp::step (VintageEqDsp::attenSteps, i);
        const float atF = measureDb (s, juce::jmin (f, 20000.0f)), top = measureDb (s, 20000.0), low = measureDb (s, 300.0);
        r.check (atF < -3.0f && top < atF + 0.1f && std::abs (low) < 0.3f,
                 "High Atten 10 bei " + juce::String (f / 1000.0f, 0) + " kHz: " + fmt (atF) + " dB an der Stufe, 20 kHz "
                     + fmt (top) + " dB, 300 Hz " + fmt (low) + " dB");
    }

    // Mitten: jede Stufe, Wert an der Stufe = Regler (1 dB je Strich)
    const auto checkMid = [&] (const char* what, auto& steps, int count, float S::*amount, int S::*freq, float sign)
    {
        float worst = 0.0f;
        for (int i = 0; i < count; ++i)
        {
            S s = neutral();
            s.*freq = i;
            s.*amount = 8;
            const float f = steps[i];
            worst = juce::jmax (worst, std::abs (measureDb (s, f) - sign * 8.0f));
        }
        r.check (worst < 0.2f, juce::String (what) + " 8 an allen " + juce::String (count) + " Stufen: " + (sign > 0 ? "+" : "-")
                                   + "8 dB an der Stufe (größte Abweichung " + fmt (worst, 3) + " dB)");
    };
    checkMid ("Low Peak", VintageEqDsp::midLowSteps, 5, &S::midLow, &S::midLowFreq, 1.0f);
    checkMid ("Dip", VintageEqDsp::dipSteps, 11, &S::dip, &S::dipFreq, -1.0f);
    checkMid ("High Peak", VintageEqDsp::midHighSteps, 5, &S::midHigh, &S::midHighFreq, 1.0f);

    // Mitte/Seite: Mitte bearbeitet nur L+R, Seite nur L-R
    {
        S s = neutral();
        s.highBoost = 10;
        s.highFreq = 4;
        const auto run = [&] (VintageEqDsp::Channel c, bool antiPhase)
        {
            s.channel = c;
            VintageEqDsp dsp;
            dsp.prepare (sr, 512, 2);
            auto x = sine (10000.0, 1.0, sr, 0.1f);
            if (antiPhase)
                x.applyGain (1, 0, x.getNumSamples(), -1.0f);
            dsp.process (x, s);
            return toDb (magnitudeAt (x, 10000.0, sr, 0, 24000, 24000) / 0.1f);
        };
        const float midOnMono = run (VintageEqDsp::Channel::mid, false), midOnSide = run (VintageEqDsp::Channel::mid, true);
        const float sideOnMono = run (VintageEqDsp::Channel::side, false), sideOnSide = run (VintageEqDsp::Channel::side, true);
        r.check (midOnMono > 15.0f && std::abs (midOnSide) < 0.05f && std::abs (sideOnMono) < 0.05f && sideOnSide > 15.0f,
                 "Mitte/Seite: Mitte wirkt auf L=R (" + fmt (midOnMono) + " dB), nicht auf L=-R (" + fmt (midOnSide) + " dB); Seite umgekehrt ("
                     + fmt (sideOnMono) + " / " + fmt (sideOnSide) + " dB)");
    }

    // Röhre: Sättigung (2. Harmonische zuerst), Pegel bleibt
    {
        const auto harmonics = [&] (float drive, float amp)
        {
            S s = neutral();
            s.drive = drive;
            VintageEqDsp dsp;
            dsp.prepare (sr, 512, 2);
            auto x = sine (1000.0, 1.0, sr, amp);
            dsp.process (x, s);
            const float f1 = magnitudeAt (x, 1000.0, sr, 0, 24000, 24000);
            return std::array<float, 3> { toDb (f1 / amp), toDb (magnitudeAt (x, 2000.0, sr, 0, 24000, 24000) / f1),
                                          toDb (magnitudeAt (x, 3000.0, sr, 0, 24000, 24000) / f1) };
        };
        const auto clean = harmonics (0.0f, 0.25f);
        r.check (clean[1] < -120.0f && clean[2] < -120.0f, "Röhre 0 %: keine Obertöne (H2 " + fmt (clean[1], 0) + " dB, H3 " + fmt (clean[2], 0) + " dB)");

        const auto light = harmonics (0.2f, 0.25f);
        r.check (light[1] > -60.0f && light[1] < -25.0f && light[1] > light[2] && std::abs (light[0]) < 0.5f,
                 "Röhre 20 % bei -12 dBFS: H2 " + fmt (light[1], 1) + " dB, H3 " + fmt (light[2], 1) + " dB, Grundton " + fmt (light[0]) + " dB");

        const auto hot = harmonics (1.0f, 0.25f);
        r.check (hot[1] > light[1] + 6.0f && hot[2] > -45.0f && std::abs (hot[0]) < 3.0f,
                 "Röhre 100 % bei -12 dBFS: H2 " + fmt (hot[1], 1) + " dB, H3 " + fmt (hot[2], 1) + " dB, Grundton " + fmt (hot[0]) + " dB");

        // Kennlinie: monoton und begrenzt
        bool monotone = true;
        float prev = VintageEqDsp::tubeCurve (-4.0f, 1.0f), most = 0.0f;
        for (float v = -4.0f; v <= 4.0f; v += 0.001f)
        {
            const float y = VintageEqDsp::tubeCurve (v, 1.0f);
            monotone = monotone && y >= prev - 1.0e-6f;
            most = juce::jmax (most, std::abs (y));
            prev = y;
        }
        r.check (monotone && most < 0.5f, "Röhren-Kennlinie monoton, Ausgang bei 100 % begrenzt (größter Wert " + fmt (most, 3) + ")");
    }

    // Latenz 0: Impuls kommt bei Sample 0 heraus (neutral und mit EQ + Röhre)
    {
        S s = neutral();
        VintageEqDsp a;
        a.prepare (sr, 512, 2);
        auto x = impulse (4096, 0);
        x.applyGain (0.5f);
        a.process (x, s);
        S t = neutral();
        t.highBoost = 4; t.midLow = 3; t.drive = 0.3f;
        VintageEqDsp b;
        b.prepare (sr, 512, 2);
        auto y = impulse (4096, 0);
        y.applyGain (0.5f);
        b.process (y, t);
        r.check (indexOfPeak (x) == 0 && indexOfPeak (y) == 0, "Latenz 0 Samples (Impuls bei " + juce::String (indexOfPeak (x)) + " / "
                                                                    + juce::String (indexOfPeak (y)) + ")");
    }

    // Stille bleibt still, auch mit Röhre
    {
        S s = neutral();
        s.lowBoost = 10; s.highBoost = 10; s.drive = 1.0f; s.outputDb = 12.0f;
        VintageEqDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = silence (1.0, sr);
        dsp.process (x, s);
        r.check (peak (x) < 1.0e-7f, "Stille bleibt still (alles aufgedreht)");
    }

    // Keine Knackser beim Umschalten der Stufen und Regler mitten im Signal
    {
        VintageEqDsp dsp;
        dsp.prepare (sr, 256, 2);
        auto x = sine (200.0, 2.0, sr, 0.25f);
        S s = neutral();
        for (int block = 0; block * 256 < x.getNumSamples(); ++block)
        {
            if (block % 20 == 10)
            {
                s.lowFreq = (s.lowFreq + 1) % 4;
                s.dipFreq = (s.dipFreq + 3) % 11;
                s.lowBoost = s.lowBoost > 0 ? 0.0f : 10.0f;
                s.dip = s.dip > 0 ? 0.0f : 10.0f;
                s.channel = (VintageEqDsp::Channel) ((block / 20) % 3);
            }
            const int len = juce::jmin (256, x.getNumSamples() - block * 256);
            juce::AudioBuffer<float> view (x.getArrayOfWritePointers(), 2, block * 256, len);
            dsp.process (view, s);
        }
        const float worst = maxStep (x);
        // Sinus 200 Hz, 0,25: größter natürlicher Schritt ~0,007; mit Anhebung entsprechend mehr
        r.check (worst < 0.05f && allFinite (x), "Umschalten mitten im Signal: kein Sprung (größter Schritt " + fmt (worst, 4) + ")");
    }

    // Keine ungültigen Werte: lautes Rauschen, zufällige Einstellungen, Mono, 44,1 und 96 kHz
    {
        juce::Random rng (7);
        bool finite = true;
        float loudest = 0.0f;
        for (double rate : { 44100.0, 48000.0, 96000.0 })
            for (int channels : { 1, 2 })
                for (int run = 0; run < 8; ++run)
                {
                    S s;
                    s.lowFreq = rng.nextInt (4); s.highFreq = rng.nextInt (7); s.attenFreq = rng.nextInt (3);
                    s.midLowFreq = rng.nextInt (5); s.dipFreq = rng.nextInt (11); s.midHighFreq = rng.nextInt (5);
                    for (auto* v : { &s.lowBoost, &s.lowAtten, &s.highBoost, &s.highWidth, &s.highAtten, &s.midLow, &s.dip, &s.midHigh })
                        *v = rng.nextFloat() * 10.0f;
                    s.drive = rng.nextFloat();
                    s.outputDb = rng.nextFloat() * 24.0f - 12.0f;
                    s.channel = (VintageEqDsp::Channel) rng.nextInt (3);
                    VintageEqDsp dsp;
                    dsp.prepare (rate, 512, channels);
                    auto x = noise (0.5, rate, 2.0f, channels, run + 1);
                    dsp.process (x, s);
                    finite = finite && allFinite (x);
                    loudest = juce::jmax (loudest, peak (x));
                }
        r.check (finite, "keine NaN/Inf: 48 zufällige Einstellungen, Rauschen +6 dBFS, Mono/Stereo, 44,1/48/96 kHz (lautester Wert "
                             + fmt (toDb (loudest), 1) + " dBFS)");
    }

    return r.finish();
}
