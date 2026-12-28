#pragma once

// FH Walnut - Parameter: eine Tabelle für Host, Engine, Presets und Oberfläche. Die ids stehen in gespeicherten Projekten.

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace wn
{
    enum P
    {
        tune, glide, glideOn, bend, modAmt, modMix, modSrc, lfoRate, lfoShape, lfoSync, oscMod, filMod,
        o1r, o1w, o2r, o2t, o2w, o3r, o3t, o3w, o3k,
        l1, s1, l2, s2, l3, s3, load, loadOn, noise, noiseOn, noiseType,
        cut, res, amt, key1, key2, fa, fd, fs, aa, ad, as, decay, velF, velA,
        vol, drive, width, bass, drift, prio, trig, phase, numParams
    };

    enum class Kind { linear, log, fine, choice, toggle };
    struct Def
    {
        const char *id, *name;
        Kind kind; float lo, hi, def;
        const char* unit;               // Anzeige: Hz, ms, st, dB oder leer
        juce::StringArray choices;
    };
    const std::array<Def, numParams>& defs();
    int indexOf (const juce::String& id);

    juce::NormalisableRange<float> rangeOf (const Def&);
    /** Wert für Anzeige und Host, z.B. "320 Hz". */
    juce::String textOf (int param, float value);

    juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();

    using Values = std::array<float, numParams>;
    Values defaults();
    /** Fehlende Werte behalten den Standard, unbekannte werden übergangen: alte Presets und Projekte laden weiter. */
    Values valuesFromXml (const juce::XmlElement&);
    void valuesToXml (juce::XmlElement&, const Values&);

    //--- Presets ---
    struct Preset
    {
        juce::String name, category, pack;      // pack = id des Preset-Packs, leer = Werk oder eigenes
        Values v {};
        juce::File file;                // nur eigene Presets
        bool user() const               { return file != juce::File(); }
    };
    const juce::StringArray& categories();
    std::vector<Preset> factoryPresets();
    /** Reglerwerte aus einer Preset-Zeile, Format siehe Presets.cpp. */
    Values valuesFromLine (const juce::String& name, const juce::String& text);
    /** Tippfehler in der Preset-Tabelle; der Messtest prüft, dass die Liste leer bleibt. */
    juce::StringArray& presetErrors();
}
