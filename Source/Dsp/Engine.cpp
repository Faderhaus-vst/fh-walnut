#include "Engine.h"

namespace wn
{
    namespace
    {
        constexpr float pi = juce::MathConstants<float>::pi;

        /** tanh (x) / x als Bruch, genau genug bis weit in die Sättigung. */
        inline float slope (float x)
        {
            const float a = x * x;
            return a > 60.0f ? 1.0f / std::sqrt (a) : ((a + 105.0f) * a + 945.0f) / ((15.0f * a + 420.0f) * a + 945.0f);
        }
        inline float soft (float x)     { return x * slope (x); }

        /** Rundet einen Sprung um -2 am Phasenanfang (PolyBLEP). */
        inline float blep (float t, float dt)
        {
            if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
            if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
            return 0.0f;
        }
        inline float saw (float t, float dt)
        {
            const float x = 2.0f * t - 1.0f;
            return x - 0.06f * (x * x - 0.3333f) - blep (t, dt);        // leicht gebogene Rampe wie beim Laden eines Kondensators
        }
        inline float pulse (float t, float dt, float w)
        {
            float u = t + 1.0f - w; if (u >= 1.0f) u -= 1.0f;
            return (t < w ? 1.0f : -1.0f) + blep (t, dt) - blep (u, dt) - (2.0f * w - 1.0f);
        }
        inline float triangle (float t) { return 4.0f * std::abs (t - 0.5f) - 1.0f; }

        inline float wave (int w, bool third, float t, float dt)
        {
            switch (w)
            {
                case 0:  return triangle (t);
                case 1:  return third ? -saw (t, dt) : 0.5f * (triangle (t) + saw (t, dt));
                case 2:  return saw (t, dt);
                case 3:  return pulse (t, dt, 0.485f);
                case 4:  return pulse (t, dt, 0.29f);
                default: return pulse (t, dt, 0.14f);
            }
        }
        /** Stelle, an der die Welle steigend durch null geht (Rechteck: Anfang), damit ein Neustart nicht knackt. */
        inline double startPhase (int w, bool third) { return w == 0 ? 0.75 : w == 1 ? (third ? 0.5 : 2.0 / 3) : w == 2 ? 0.5 : 0.0; }
        /** Fußlage in Halbtönen gegen 8'. Lo: Schwingungen unter der Hörgrenze. */
        inline float footage (float r)
        {
            static constexpr float st[] { -84, -24, -12, 0, 12, 24 };
            return st[juce::jlimit (0, 5, (int) r)];
        }
        const float syncBeats[] { 0, 8, 4, 2, 1.5f, 1, 2.0f / 3, 0.75f, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };
    }

    float Ladder::process (float in, float g, float k)
    {
        // Steigungen aus dem bekannten Zustand, danach ist das Netz linear und die Rückkopplung lässt sich direkt auflösen
        const float mid = 0.5f * (in + last); last = in;
        const float a = slope (mid - k * s[3]), b0 = slope (s[0]), b1 = slope (s[1]), b2 = slope (s[2]), b3 = slope (s[3]);
        const float d0 = 1 / (1 + g * b0), d1 = 1 / (1 + g * b1), d2 = 1 / (1 + g * b2), d3 = 1 / (1 + g * b3);
        // y[i] = c[i] * u + e[i], u = Eingang nach der Rückkopplung
        const float c0 = g * a * d0, e0 = s[0] * d0;
        const float c1 = g * b0 * d1 * c0, e1 = (s[1] + g * b0 * e0) * d1;
        const float c2 = g * b1 * d2 * c1, e2 = (s[2] + g * b1 * e1) * d2;
        const float c3 = g * b2 * d3 * c2, e3 = (s[3] + g * b2 * e2) * d3;
        const float y3 = (c3 * in + e3) / (1 + k * c3), u = in - k * y3;
        const float y0 = c0 * u + e0, y1 = c1 * u + e1, y2 = c2 * u + e2;
        const float i0 = a * u, i1 = b0 * y0, i2 = b1 * y1, i3 = b2 * y2;
        s[0] += 2 * g * (i0 - i1); s[1] += 2 * g * (i1 - i2); s[2] += 2 * g * (i2 - i3); s[3] += 2 * g * (i3 - b3 * y3);
        return y3;
    }

    float Contour::next (float attack, float fall, float release, float sustain)
    {
        if (attacking)
        {
            level += (1.3f - level) * attack;
            if (level >= 1.0f) { level = 1.0f; attacking = false; }
        }
        else if (gate) level += (sustain - level) * fall;
        else level += -level * release;
        return level;
    }

    Halver::Halver()
    {
        const int m = taps / 2; float sum = 0;
        for (int i = 0; i < taps; ++i)
        {
            const float x = (float) (i - m), w = (float) i / (float) (taps - 1);
            const float win = 0.42f - 0.5f * std::cos (2 * pi * w) + 0.08f * std::cos (4 * pi * w);
            h[i] = (i == m ? 0.5f : std::sin (0.5f * pi * x) / (pi * x)) * win; sum += h[i];
        }
        for (auto& x : h) x /= sum;
    }
    void Halver::push (float x)         { pos = pos == 0 ? taps - 1 : pos - 1; z[pos] = z[pos + taps] = x; }
    float Halver::process (float a, float b)
    {
        push (a); push (b);
        float y = 0; const float* p = z + pos;
        for (int i = 0; i < taps; ++i) y += h[i] * p[i];
        return y;
    }

    //==============================================================================
    void Engine::prepare (double r)
    {
        fs = r; os = r > 80000 ? 2 : 4; osRate = (float) (r * os);
        held.reserve (128); pedalled.reserve (128);
        reset();
    }

    void Engine::reset()
    {
        held.clear(); pedalled.clear(); pedal = false; note = -1; sounding = -1;
        ladder.reset(); filterEnv = {}; ampEnv = {}; ampRound = {}; filterRound = {}; modRound = {}; lastIn = jump = 0; restarted = false; for (auto& h : half) h.reset();
        feedback = feedbackDc = dcIn = dcOut = modNoise = 0; wheel = bendPos = 0;
        for (auto& a : lp) for (auto& x : a) x = 0;
        for (auto& x : pink) x = 0;
        std::fill (std::begin (chorus), std::end (chorus), 0.0f);
        snap = true;
    }

    void Engine::midi (const juce::MidiMessage& m)
    {
        const auto remove = [this] (int n)
        {
            const bool was = ! held.empty();
            held.erase (std::remove_if (held.begin(), held.end(), [n] (const Held& h) { return h.note == n; }), held.end());
            if (held.empty()) { if (was) { filterEnv.stop(); ampEnv.stop(); sounding = -1; } }
            else noteChanged (false);
        };
        if (m.isNoteOn())
        {
            const int n = m.getNoteNumber(); const bool empty = held.empty();
            held.erase (std::remove_if (held.begin(), held.end(), [n] (const Held& h) { return h.note == n; }), held.end());
            pedalled.erase (std::remove (pedalled.begin(), pedalled.end(), n), pedalled.end());
            held.push_back ({ n, m.getFloatVelocity() });
            noteChanged (empty);
        }
        else if (m.isNoteOff())
        {
            if (pedal) pedalled.push_back (m.getNoteNumber()); else remove (m.getNoteNumber());
        }
        else if (m.isSustainPedalOn())  pedal = true;
        else if (m.isSustainPedalOff()) { pedal = false; for (int n : pedalled) remove (n); pedalled.clear(); }
        else if (m.isPitchWheel())      bendPos = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isControllerOfType (1)) wheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { held.clear(); pedalled.clear(); filterEnv.stop(); ampEnv.stop(); sounding = -1; if (m.isAllSoundOff()) ampEnv.level = 0; }
    }

    void Engine::noteChanged (bool wasEmpty)
    {
        const int p = (int) v (prio); const Held* best = &held.back();
        for (auto& h : held) if ((p == 1 && h.note < best->note) || (p == 2 && h.note > best->note)) best = &h;
        const bool changed = best->note != note || wasEmpty;
        if (wasEmpty || v (trig) > 0.5f) velocity = best->vel;
        note = best->note; sounding = note;
        if (wasEmpty || (changed && v (trig) > 0.5f))
        {
            if (v (phase) > 0.5f)
            {
                for (int i = 0; i < 3; ++i) osc[i].phase = startPhase ((int) v (i == 0 ? o1w : i == 1 ? o2w : o3w), i == 2);
                lfoPhase = 0; restarted = ampEnv.level > 0.0001f;
            }
            filterEnv.start(); ampEnv.start();
        }
        if (wasEmpty && v (glideOn) < 0.5f) pitch = (float) note;
    }

    void Engine::process (float* l, float* r, int n, const juce::MidiBuffer& mb, const Transport& t)
    {
        transport = t; ppqNow = t.ppq;
        int pos = 0;
        for (const auto m : mb)
        {
            const int at = juce::jlimit (pos, n, m.samplePosition);
            if (at > pos) render (l + pos, r + pos, at - pos);
            pos = at; midi (m.getMessage());
        }
        if (pos < n) render (l + pos, r + pos, n - pos);
    }

    void Engine::render (float* L, float* R, int count)
    {
        constexpr int chunk = 16;
        while (count > 0)
        {
            const int n = juce::jmin (chunk, count);
            const float glideCoef = 1.0f - std::exp (-1.0f / (0.25f * 0.001f * v (glide) * osRate));

            // Regler: über etwa 5 ms geglättet, Schalter springen
            const float a = snap ? 1.0f : 1.0f - std::exp (-(float) n / (0.005f * (float) fs));
            for (int i = 0; i < numParams; ++i)
            {
                const auto k = defs()[(size_t) i].kind;
                float x = v (i);
                if (i == cut) x = std::log2 (x);
                if (k == Kind::choice) sm[i] = x; else sm[i] += (x - sm[i]) * a;
            }
            snap = false;

            const auto coef = [this] (float ms, float div) { return 1.0f - std::exp (-1.0f / juce::jmax (1.0f, 0.001f * ms / div * osRate)); };
            const float fAtt = coef (v (fa), 1.466f), fDec = coef (v (fd), 3), aAtt = coef (v (aa), 1.466f), aDec = coef (v (ad), 3);
            const float quick = coef (15, 3), fRel = v (decay) > 0.5f ? fDec : quick, aRel = v (decay) > 0.5f ? aDec : quick;
            const float round = coef (0.7f, 1), modRnd = coef (1, 1), jumpC = coef (2, 1);
            const float fSus = v (wn::fs) * 0.1f, aSus = v (as) * 0.1f;

            // Alterung: jeder Oszillator wandert langsam für sich
            const float age = sm[drift] * 0.1f;
            if ((driftCount -= n) <= 0)
            {
                driftCount = (int) (fs * 0.35);
                for (auto& o : osc) o.target = rnd.nextFloat() * 2 - 1;
            }
            const float slow = 1.0f - std::exp (-(float) n / (0.6f * (float) fs));
            for (auto& o : osc) o.drift += (o.target - o.drift) * slow;
            static constexpr float offset[3] { 0.012f, -0.017f, 0.021f };
            float oscSt[3];
            const float common = sm[tune] + bendPos * std::round (v (bend));
            for (int i = 0; i < 3; ++i) oscSt[i] = common + footage (v (i == 0 ? o1r : i == 1 ? o2r : o3r)) + age * (0.09f * osc[i].drift + offset[i]);
            oscSt[1] += sm[o2t]; oscSt[2] += sm[o3t];
            const bool thirdKeys = v (o3k) > 0.5f;

            // Mischer (0..10 mit der Kennlinie eines Lautstärkereglers)
            const auto level = [this] (int lv, int sw) { const float x = sm[lv] * 0.1f; return 0.62f * x * std::sqrt (x) * sm[sw]; };
            const float m1 = level (l1, s1), m2 = level (l2, s2), m3 = level (l3, s3), mn = level (noise, noiseOn), mf = 3.0f * level (load, loadOn);
            const bool isPink = v (noiseType) > 0.5f;

            const float depth = juce::jlimit (0.0f, 1.0f, sm[modAmt] * 0.1f + wheel), mix = sm[modMix] * 0.1f;
            const float toPitch = depth * depth * 12.0f * sm[oscMod], toCut = depth * 2.5f * sm[filMod];
            const bool lfoOn = v (modSrc) > 0.5f; const int shape = (int) v (lfoShape), sync = juce::jlimit (0, 12, (int) v (lfoSync));
            const double beats = sync > 0 ? syncBeats[sync] : 0, lfoInc = sync > 0 ? transport.bpm / 60.0 / beats / osRate : v (lfoRate) / osRate;
            if (sync > 0 && transport.playing) { const double q = ppqNow / beats, f = q - std::floor (q); if (f < lfoPhase - 0.5) lfoHold = rnd.nextFloat() * 2 - 1; lfoPhase = f; }

            const float k = 4.35f * sm[res] * 0.1f;
            const float keep = sm[bass] * 0.1f, makeUp = 1 + keep * k * 0.55f;
            const float keys = (sm[key1] + 2 * sm[key2]) / 3.0f;
            const float velCut = 1.0f - 0.1f * sm[velF] * (1 - velocity), velAmp = 1.0f - 0.1f * sm[velA] * (1 - velocity);
            const float contour = 5.0f * sm[amt] * 0.1f, cutBase = sm[cut] + 0.0252f * std::pow (sm[res] * 0.1f, 4.0f) + age * 0.05f * osc[1].drift;
            const float push = sm[drive] * 0.1f, dGain = 1 + 14 * push * push, dBack = 1.0f / (1 + 2.1f * std::sqrt (push) * (1 + push)), dRest = soft (0.12f * push);
            const float outGain = juce::Decibels::decibelsToGain (sm[vol]);
            const float noiseSc = os == 4 ? 1.7f : 1.2f;

            const float wAmt = sm[width] * 0.1f;
            const float split = 1.0f - std::exp (-2 * pi * 170.0f / (float) fs), dcC = 1.0f - 2 * pi * 6.0f / (float) fs, fbC = 2 * pi * 25.0f / osRate;
            const int w1 = (int) v (o1w), w2 = (int) v (o2w), w3 = (int) v (o3w);
            float top = 0;

            for (int i = 0; i < n; ++i)
            {
                float over[4];
                for (int j = 0; j < os; ++j)
                {
                    pitch += v (glideOn) > 0.5f ? ((float) (note < 0 ? 36 : note) - pitch) * glideCoef : (float) (note < 0 ? 36 : note) - pitch;

                    const float white = (rnd.nextFloat() * 2 - 1) * noiseSc;
                    float colour = white;
                    if (isPink || mix > 0)
                    {
                        pink[0] += (white - pink[0]) * 0.0009f; pink[1] += (white - pink[1]) * 0.012f; pink[2] += (white - pink[2]) * 0.14f;
                        if (isPink) colour = 9.0f * pink[0] + 2.8f * pink[1] + 0.7f * pink[2];
                        modNoise = 14.0f * pink[0] + 2.0f * pink[1];
                    }

                    // Modulation: LFO oder der Oszillator 3 des letzten Schritts, überblendet mit Rauschen
                    lfoPhase += lfoInc; if (lfoPhase >= 1) { lfoPhase -= 1; lfoHold = rnd.nextFloat() * 2 - 1; }
                    float mod = 0;
                    if (depth > 0)
                    {
                        const float t = (float) lfoPhase;
                        if (lfoOn) mod = shape == 0 ? 1 - 4 * std::abs (t - 0.5f) : shape == 1 ? -std::cos (2 * pi * t) : shape == 2 ? 1 - 2 * t : shape == 3 ? (t < 0.5f ? 1.0f : -1.0f) : lfoHold;
                        if (lfoOn) mod = modRound.next (mod, modRnd);
                        else mod = wave (w3, true, (float) osc[2].phase, 0.0001f);
                        mod += (modNoise - mod) * mix;
                    }

                    float y[3];
                    for (int o = 0; o < 3; ++o)
                    {
                        const float st = oscSt[o] + (o < 2 || thirdKeys ? pitch : 36.0f) + (o < 2 || lfoOn ? mod * toPitch : 0.0f);
                        const float dt = juce::jmin (0.45f, 440.0f * std::exp2 ((st - 69.0f) / 12.0f) / osRate);
                        auto& ph = osc[o].phase; ph += dt; if (ph >= 1) ph -= 1;
                        y[o] = wave (o == 0 ? w1 : o == 1 ? w2 : w3, o == 2, (float) ph, dt);
                    }

                    float tones = m1 * y[0] + m2 * y[1] + m3 * y[2];
                    if (restarted) { jump = lastIn - tones; restarted = false; }
                    jump -= jump * jumpC; tones += jump; lastIn = tones;
                    const float in = tones + mn * colour + mf * feedback;
                    const float fe = filterRound.next (velCut * filterEnv.next (fAtt, fDec, fRel, fSus), round), ae = ampRound.next (velAmp * ampEnv.next (aAtt, aDec, aRel, aSus), round);
                    const float oct = cutBase + contour * fe + toCut * mod + keys * (pitch - 36.0f) / 12.0f;
                    const float hz = juce::jlimit (12.0f, 0.42f * osRate, std::exp2 (juce::jlimit (3.0f, 17.0f, oct)));
                    float x = ladder.process (in * makeUp, std::tan (pi * juce::jmin (0.42f, hz / osRate)), k);

                    x = soft (x * ae * 1.25f);
                    feedbackDc += (x - feedbackDc) * fbC; feedback = x - feedbackDc;
                    if (push > 0.001f) x = (soft (x * dGain + 0.12f * push) - dRest) * dBack * (1 + push);
                    over[j] = x;
                }
                if (transport.playing) ppqNow += transport.bpm / 60.0 / fs;
                float x;
                if (os == 4)
                {
                    const float a0 = half[0].process (over[0], over[1]), a1 = half[0].process (over[2], over[3]);
                    x = half[1].process (a0, a1);
                }
                else x = half[1].process (over[0], over[1]);
                dcOut = x - dcIn + dcC * dcOut; dcIn = x; x = dcOut * outGain;

                // Breite: nur über 170 Hz, als reines Seitensignal - in Mono bleibt der Klang genau gleich
                lp[0][0] += (x - lp[0][0]) * split; lp[0][1] += (lp[0][0] - lp[0][1]) * split;
                chorus[chorusPos] = x - lp[0][1];
                chorusPhase += 0.37f / (float) fs; if (chorusPhase >= 1) chorusPhase -= 1;
                float side = 0;
                if (wAmt > 0.001f)
                    for (int c = 0; c < 2; ++c)
                    {
                        const float d = (float) fs * (0.0085f + 0.0055f * (float) c + 0.0021f * std::sin (2 * pi * (chorusPhase + 0.5f * (float) c)));
                        const int whole = (int) d; const float fr = d - (float) whole;
                        const float s = chorus[(chorusPos - whole) & 4095] * (1 - fr) + chorus[(chorusPos - whole - 1) & 4095] * fr;
                        side += c == 0 ? s : -s;
                    }
                chorusPos = (chorusPos + 1) & 4095;
                side *= wAmt * 0.75f;
                L[i] = x + side; R[i] = x - side;
                top = juce::jmax (top, std::abs (L[i]), std::abs (R[i]));
            }
            float old = peak.load(); while (top > old && ! peak.compare_exchange_weak (old, top)) {}
            if (! std::isfinite (top)) { const auto keepHeld = held; reset(); held = keepHeld; std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); }
            L += n; R += n; count -= n;
        }
    }
}
