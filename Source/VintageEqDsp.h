#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Svf.h"

/** DSP von FH Vintage EQ: passiver Röhren-EQ mit festen Frequenzstufen. Ohne Latenz.

    Reihenfolge: Tiefen (Boost + Absenkung) -> Mitten (Anhebung tief, Senke, Anhebung hoch) -> Höhen (Boost mit
    Bandbreite, Absenkung) -> Röhrenstufe (leichte Sättigung, vor allem 2. Harmonische) -> Ausgang.

    Tiefen: Boost ist ein Kuhschwanz 2. Ordnung mit leichter Resonanz (Ecke bei 1,2 x Stufe), Absenkung ein breiter
    Kuhschwanz 1. Ordnung (Mitte bei 2 x Stufe). Beide gleichzeitig: Anhebung unterhalb der Stufe, Senke darüber.
    Regler 0..10 wie an einem Gerät (Boost 1,35 dB je Strich, Absenkung 1 dB, Höhen-Boost 1,6 dB, Höhen-Absenkung
    1,6 dB, Mitten 1 dB). Alles auf 0 und Röhre 0 %: exakt neutral. */
class VintageEqDsp
{
public:
    // Feste Frequenzstufen (Index = gespeicherter Wert der Auswahl-Parameter)
    static constexpr float lowSteps[]      = { 20.0f, 30.0f, 60.0f, 100.0f };
    static constexpr float highSteps[]     = { 3000.0f, 4000.0f, 5000.0f, 8000.0f, 10000.0f, 12000.0f, 16000.0f };
    static constexpr float attenSteps[]    = { 5000.0f, 10000.0f, 20000.0f };
    static constexpr float midLowSteps[]   = { 200.0f, 300.0f, 500.0f, 700.0f, 1000.0f };
    static constexpr float dipSteps[]      = { 200.0f, 300.0f, 500.0f, 700.0f, 1000.0f, 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f, 7000.0f };
    static constexpr float midHighSteps[]  = { 1500.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f };

    enum class Channel { stereo, mid, side };

    struct Settings
    {
        int lowFreq = 2, highFreq = 4, attenFreq = 1, midLowFreq = 2, dipFreq = 4, midHighFreq = 2;   // Indizes
        float lowBoost = 0.0f, lowAtten = 0.0f;              // 0..10
        float highBoost = 0.0f, highWidth = 5.0f;            // 0..10 (Bandbreite: 0 schmal, 10 breit)
        float highAtten = 0.0f;                              // 0..10
        float midLow = 0.0f, dip = 0.0f, midHigh = 0.0f;     // 0..10
        float drive = 0.0f;                                  // 0..1 Röhre
        float outputDb = 0.0f;                               // -12..+12
        Channel channel = Channel::stereo;
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void process (juce::AudioBuffer<float>&, const Settings&);

    /** Exakter Frequenzgang des EQ-Teils in dB (ohne Röhre und Ausgang) - für Anzeige und Test. */
    static double responseDb (const Settings&, double hz, double sampleRate);

    /** Frequenz einer Stufe (Index wird begrenzt). */
    template <size_t N>
    static float step (const float (&steps)[N], int index) { return steps[(size_t) juce::jlimit (0, (int) N - 1, index)]; }

    /** Röhrenkennlinie (ohne Gleichanteil-Filter) - für Test. drive 0..1. */
    static float tubeCurve (float x, float drive) noexcept;

private:
    /** Werte, aus denen die Filter eingestellt werden (dB und Hz), geglättet. */
    struct Shape
    {
        double lowHz, lowBoostDb, lowAttenDb, highHz, highQ, highBoostDb, attenHz, highAttenDb,
               midLowHz, midLowDb, dipHz, dipDb, midHighHz, midHighDb;
    };

    struct Bank
    {
        Svf lowBoost, midLow, dip, midHigh, highBoost, highAtten;
        LowShelf1 lowAtten;

        void configure (const Shape&, double sampleRate);
        void reset();
        float process (float x) noexcept
        {
            x = lowAtten.process (lowBoost.process (x));
            x = midHigh.process (dip.process (midLow.process (x)));
            return highAtten.process (highBoost.process (x));
        }
    };

    static Shape shapeFor (const Settings&);

    double sampleRate = 44100.0;
    Bank banks[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> hz[6];
    juce::SmoothedValue<float> amount[8];   // dB-Werte der Bänder und Güte des Höhen-Boosts
    juce::SmoothedValue<float> drive, output { 1.0f }, midAmount { 1.0f }, sideAmount { 1.0f };
    int countdown = 0;
    bool initialised = false;
    float dcState[2] = {}, dcCoeff = 0.0f;
};
