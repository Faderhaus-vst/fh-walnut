#pragma once

// FH Walnut - Klang: drei Oszillatoren, Mischer mit Rückkopplung, vierpoliger Leiterfilter, zwei Hüllkurven, eine Stimme.
// Alles bis zur Ausgangsstufe läuft vierfach überabgetastet (ab 88.2 kHz zweifach).

#include "../Params.h"
#include <atomic>

namespace wn
{
    /** Transistor-Leiter, implizit gelöst; die tanh-Kennlinien der Stufen gehen als Steigung des letzten Schritts ein. */
    struct Ladder
    {
        float s[4] {}, last = 0;
        void reset()                    { *this = {}; }
        /** g = tan (pi * Frequenz / Rate), k = Rückkopplung (ab etwa 4 schwingt der Filter selbst). */
        float process (float in, float g, float k);
    };

    /** ADS-Hüllkurve wie eine Kondensatorladung; Ausklang mit der Decay-Zeit oder sofort. */
    struct Contour
    {
        float level = 0; bool gate = false, attacking = false;
        void start()                    { gate = attacking = true; }
        void stop()                     { gate = attacking = false; }
        float next (float attack, float fall, float release, float sustain);
    };

    /** Zwei Tiefpässe hintereinander: rundet Ecken und Sprünge einer Steuerspannung, damit sie nicht klicken. */
    struct Rounder
    {
        float a = 0, b = 0;
        float next (float x, float c)   { a += (x - a) * c; b += (a - b) * c; return b; }
    };

    /** Halbband-FIR, halbiert die Rate. */
    struct Halver
    {
        static constexpr int taps = 63;
        Halver();
        float process (float a, float b);
        void reset()                    { std::fill (std::begin (z), std::end (z), 0.0f); pos = 0; }
    private:
        float h[taps] {}, z[2 * taps] {}; int pos = 0;
        void push (float);
    };

    struct Transport { double bpm = 120, ppq = 0; bool playing = false; };

    class Engine
    {
    public:
        void setParameters (const std::array<std::atomic<float>*, numParams>& p)   { raw = p; }
        void prepare (double sampleRate);
        void reset();
        void process (float* left, float* right, int n, const juce::MidiBuffer&, const Transport&);
        std::atomic<float> peak { 0 };              // Ausgang seit dem letzten Lesen, für die Anzeige
        std::atomic<int> sounding { -1 };           // klingende Note oder -1

    private:
        void midi (const juce::MidiMessage&);
        void noteChanged (bool wasEmpty);
        void render (float* l, float* r, int n);
        float v (int p) const                       { return raw[(size_t) p]->load (std::memory_order_relaxed); }

        std::array<std::atomic<float>*, numParams> raw {};
        double fs = 48000; int os = 4; float osRate = 192000;

        // Tasten
        struct Held { int note; float vel; };
        std::vector<Held> held; bool pedal = false; std::vector<int> pedalled;
        int note = -1; float velocity = 0.8f, bendPos = 0, wheel = 0;

        // Oszillatoren
        struct Osc { double phase = 0; float drift = 0, target = 0; };
        Osc osc[3]; double lfoPhase = 0; float lfoHold = 0; juce::Random rnd { 20261228 };
        float pitch = 36, pink[3] {}, modNoise = 0, feedback = 0, feedbackDc = 0, cutDrift = 0;
        int driftCount = 0;

        Rounder ampRound, filterRound, modRound; float lastIn = 0, jump = 0; bool restarted = false;     // jump gleicht den Sprung beim Neustart der Phasen aus
        Ladder ladder; Contour filterEnv, ampEnv; Halver half[2];
        Transport transport; double ppqNow = 0;

        // geglättete Regler
        float sm[numParams] {}; bool snap = true;
        float dcIn = 0, dcOut = 0, lp[2][2] {}, chorus[4096] {}, chorusPhase = 0; int chorusPos = 0;
    };
}
