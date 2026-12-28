#pragma once

// FH Walnut - Processor: Host-Parameter, Presets (Werk und eigene), Bildschirmtastatur und Übergabe an die Engine.

#include "Dsp/Engine.h"
#include "PbI18n.h"

namespace wn
{
    /** Kopfdaten eines Preset-Packs (pack.json), siehe Packs.h und docs/preset-packs.md. */
    struct PackInfo { juce::String id, name, author, description, version, needs, code; juce::File file; };

    class Processor : public juce::AudioProcessor
    {
    public:
        Processor();

        void prepareToPlay (double sampleRate, int) override;
        void releaseResources() override {}
        bool isBusesLayoutSupported (const BusesLayout&) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
        using AudioProcessor::processBlock;
        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override                                { return true; }
        const juce::String getName() const override                    { return JucePlugin_Name; }
        bool acceptsMidi() const override                              { return true; }
        bool producesMidi() const override                             { return false; }
        double getTailLengthSeconds() const override                   { return 4.0; }
        int getNumPrograms() override                                  { return 1; }
        int getCurrentProgram() override                               { return 0; }
        void setCurrentProgram (int) override                          {}
        const juce::String getProgramName (int) override               { return {}; }
        void changeProgramName (int, const juce::String&) override     {}
        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::RangedAudioParameter& param (int i) const                { return *params[(size_t) i]; }
        float value (int i) const                                      { return raw[(size_t) i]->load(); }
        void set (int i, float real)                                   { params[(size_t) i]->setValueNotifyingHost (params[(size_t) i]->convertTo0to1 (real)); }
        Values values() const;

        const std::vector<Preset>& presets() const                     { return bank; }
        int currentPreset() const;                                     // -1 = nicht in der Liste
        juce::String presetName() const                                { return curName; }
        juce::String presetCategory() const                            { return curCategory; }
        bool presetModified() const;
        void loadPreset (int index);
        void stepPreset (int delta);
        bool savePreset (const juce::String& name);                    // gleichnamiges eigenes Preset geht in den Papierkorb
        bool deletePreset (int index);                                 // nur eigene, in den Papierkorb
        static juce::File userFolder();

        static juce::File packFolder()                                 { return userFolder().getChildFile ("Packs"); }
        const std::vector<PackInfo>& packs() const                     { return packList; }
        bool rescan();                                                 // liest neu, wenn sich in den Ordnern etwas geändert hat
        struct Installed { bool ok = false; juce::String pack, name, needs; };      // needs = Version, falls das Pack eine neuere braucht
        Installed install (const juce::File&);                         // Pack (.fhpack, .zip) oder einzelnes Preset (.pbpreset) übernehmen
        bool removePack (const juce::String& id);                      // in den Papierkorb

        juce::MidiKeyboardState keyboard;
        std::atomic<float> wheelBend { 0.5f };                         // Rad der Oberfläche
        std::atomic<bool> bendMoved { false };
        Engine engine;
        int uiWidth = 1280, octave = 1;

    private:
        void readBank();
        juce::AudioProcessorValueTreeState state;
        std::array<juce::RangedAudioParameter*, numParams> params {};
        std::array<std::atomic<float>*, numParams> raw {};
        std::vector<Preset> bank;
        std::vector<PackInfo> packList;
        std::shared_ptr<void> packCache;
        juce::String curName, curCategory, curPack, bankSignature;
        Values loaded {};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
    };
}
