#include "Params.h"

namespace wn
{
    const std::array<Def, numParams>& defs()
    {
        static const juce::StringArray ranges { "Lo", "32'", "16'", "8'", "4'", "2'" },
            waves  { "Triangle", "Shark tooth", "Saw", "Square", "Wide pulse", "Narrow pulse" },
            waves3 { "Triangle", "Reverse saw", "Saw", "Square", "Wide pulse", "Narrow pulse" },
            syncs  { "Free", "2 bars", "1 bar", "1/2", "1/4 dotted", "1/4", "1/4 triplet", "1/8 dotted", "1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/32" };
        const auto K = [] (const char* id, const char* n, float lo, float hi, float d, const char* u = "", Kind k = Kind::linear) { return Def { id, n, k, lo, hi, d, u, {} }; };
        const auto C = [] (const char* id, const char* n, const juce::StringArray& c, int d) { return Def { id, n, Kind::choice, 0, (float) (c.size() - 1), (float) d, "", c }; };
        const auto S = [] (const char* id, const char* n, bool d) { return Def { id, n, Kind::toggle, 0, 1, d ? 1.0f : 0.0f, "", {} }; };
        static const std::array<Def, numParams> d { {
            K ("tune", "Tune", -2.5f, 2.5f, 0, "st"), K ("glide", "Glide", 1, 3000, 60, "ms", Kind::log), S ("glideOn", "Glide on", false),
            K ("bend", "Bend range", 1, 12, 2, "st"), K ("modAmt", "Mod wheel", 0, 10, 0), K ("modMix", "Mod mix", 0, 10, 0),
            C ("modSrc", "Mod source", { "Osc 3", "LFO" }, 1), K ("lfoRate", "LFO rate", 0.05f, 30, 5, "Hz", Kind::log),
            C ("lfoShape", "LFO shape", { "Triangle", "Sine", "Saw", "Square", "Random" }, 0), C ("lfoSync", "LFO sync", syncs, 0),
            S ("oscMod", "Oscillator modulation", false), S ("filMod", "Filter modulation", false),
            C ("o1r", "Osc 1 range", ranges, 3), C ("o1w", "Osc 1 waveform", waves, 2),
            C ("o2r", "Osc 2 range", ranges, 3), K ("o2t", "Osc 2 tune", -12, 12, 0, "st", Kind::fine), C ("o2w", "Osc 2 waveform", waves, 2),
            C ("o3r", "Osc 3 range", ranges, 2), K ("o3t", "Osc 3 tune", -12, 12, 0, "st", Kind::fine), C ("o3w", "Osc 3 waveform", waves3, 2), S ("o3k", "Osc 3 keyboard", true),
            K ("l1", "Osc 1 level", 0, 10, 8), S ("s1", "Osc 1 on", true), K ("l2", "Osc 2 level", 0, 10, 8), S ("s2", "Osc 2 on", false),
            K ("l3", "Osc 3 level", 0, 10, 8), S ("s3", "Osc 3 on", false), K ("load", "Feedback", 0, 10, 0), S ("loadOn", "Feedback on", false),
            K ("noise", "Noise level", 0, 10, 0), S ("noiseOn", "Noise on", false), C ("noiseType", "Noise type", { "White", "Pink" }, 0),
            K ("cut", "Cutoff", 20, 20000, 800, "Hz", Kind::log), K ("res", "Emphasis", 0, 10, 1), K ("amt", "Contour amount", 0, 10, 3),
            S ("key1", "Keyboard control 1", false), S ("key2", "Keyboard control 2", false),
            K ("fa", "Filter attack", 0.5f, 10000, 1, "ms", Kind::log), K ("fd", "Filter decay", 5, 30000, 400, "ms", Kind::log), K ("fs", "Filter sustain", 0, 10, 2),
            K ("aa", "Loudness attack", 0.5f, 10000, 1, "ms", Kind::log), K ("ad", "Loudness decay", 5, 30000, 400, "ms", Kind::log), K ("as", "Loudness sustain", 0, 10, 8),
            S ("decay", "Decay on release", false), K ("velF", "Velocity to filter", 0, 10, 3), K ("velA", "Velocity to loudness", 0, 10, 3),
            K ("vol", "Volume", -36, 12, 0, "dB"), K ("drive", "Drive", 0, 10, 0), K ("width", "Width", 0, 10, 0), K ("bass", "Bass", 0, 10, 0), K ("drift", "Drift", 0, 10, 2),
            C ("prio", "Note priority", { "Last", "Low", "High" }, 0), C ("trig", "Trigger", { "Legato", "Every note" }, 0), C ("phase", "Oscillator phase", { "Free", "Reset" }, 0)
        } };
        return d;
    }

    int indexOf (const juce::String& id)
    {
        for (int i = 0; i < numParams; ++i) if (id == defs()[(size_t) i].id) return i;
        return -1;
    }

    juce::NormalisableRange<float> rangeOf (const Def& d)
    {
        using R = juce::NormalisableRange<float>;
        if (d.kind == Kind::log)
            return R (d.lo, d.hi, [] (float a, float b, float x) { return a * std::pow (b / a, x); },
                                  [] (float a, float b, float v) { return std::log (juce::jmax (a, v) / a) / std::log (b / a); });
        if (d.kind == Kind::fine)       // in der Mitte fein: Schwebungen von wenigen Cent lassen sich ziehen
            return R (d.lo, d.hi, [] (float, float b, float x) { const float t = 2 * x - 1; return b * t * t * t; },
                                  [] (float, float b, float v) { return 0.5f + 0.5f * std::cbrt (v / b); });
        return R (d.lo, d.hi, d.kind == Kind::linear ? 0.0f : 1.0f);
    }

    juce::String textOf (int p, float v)
    {
        const auto& d = defs()[(size_t) p];
        const juce::String u (d.unit);
        if (d.kind == Kind::toggle) return v > 0.5f ? "On" : "Off";
        if (d.kind == Kind::choice) return d.choices[juce::roundToInt (v)];
        if (u == "Hz") return v >= 1000 ? juce::String (v / 1000, 2) + " kHz" : juce::String (v, v < 100 ? 2 : 0) + " Hz";
        if (u == "ms") return v >= 1000 ? juce::String (v / 1000, 2) + " s" : juce::String (v, v < 10 ? 1 : 0) + " ms";
        if (p == bend) return juce::String (juce::roundToInt (v)) + " st";
        if (u == "st") return (v > 0.0049f ? "+" : "") + juce::String (v, 2) + " st";
        if (u == "dB") return juce::String (v, 1) + " dB";
        return juce::String (v, 1);
    }

    static float parse (int p, const juce::String& t)
    {
        const auto& d = defs()[(size_t) p];
        if (d.kind == Kind::toggle) return t.trim().equalsIgnoreCase ("On") ? 1.0f : 0.0f;
        if (d.kind == Kind::choice) return (float) juce::jmax (0, d.choices.indexOf (t.trim(), true));
        const float v = t.getFloatValue();
        if (juce::String (d.unit) == "Hz" && t.containsIgnoreCase ("k")) return v * 1000;
        if (juce::String (d.unit) == "ms" && t.containsIgnoreCase ("s") && ! t.containsIgnoreCase ("ms")) return v * 1000;
        return v;
    }

    juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (int i = 0; i < numParams; ++i)
        {
            const auto& d = defs()[(size_t) i];
            const juce::ParameterID id { d.id, 1 };
            if (d.kind == Kind::toggle) l.add (std::make_unique<juce::AudioParameterBool> (id, d.name, d.def > 0.5f));
            else if (d.kind == Kind::choice) l.add (std::make_unique<juce::AudioParameterChoice> (id, d.name, d.choices, (int) d.def));
            else l.add (std::make_unique<juce::AudioParameterFloat> (id, d.name, rangeOf (d), d.def, juce::AudioParameterFloatAttributes()
                    .withStringFromValueFunction ([i] (float v, int) { return textOf (i, v); })
                    .withValueFromStringFunction ([i] (const juce::String& t) { return parse (i, t); })));
        }
        return l;
    }

    Values defaults()
    {
        Values v {};
        for (size_t i = 0; i < numParams; ++i) v[i] = defs()[i].def;
        return v;
    }

    Values valuesFromXml (const juce::XmlElement& xml)
    {
        auto v = defaults();
        for (size_t i = 0; i < numParams; ++i)
        {
            const auto& d = defs()[i];
            const auto x = (float) xml.getDoubleAttribute (d.id, d.def);
            if (std::isfinite (x)) v[i] = juce::jlimit (d.lo, d.hi, x);
        }
        return v;
    }
    void valuesToXml (juce::XmlElement& xml, const Values& v)
    {
        for (size_t i = 0; i < numParams; ++i) xml.setAttribute (defs()[i].id, (double) v[i]);
    }
}
