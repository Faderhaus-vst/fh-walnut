#include "Processor.h"
#include "Ui/Editor.h"

using juce::String;

namespace wn
{
    static const juce::Identifier stateId { "WALNUT" };

    Processor::Processor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, stateId, makeLayout())
    {
        for (int i = 0; i < numParams; ++i)
        {
            params[(size_t) i] = state.getParameter (defs()[(size_t) i].id);
            raw[(size_t) i] = state.getRawParameterValue (defs()[(size_t) i].id);
        }
        engine.setParameters (raw);
        readBank();
        loadPreset (0);
    }

    bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled();
    }

    void Processor::prepareToPlay (double rate, int)     { engine.prepare (rate); keyboard.reset(); }

    void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
    {
        const juce::ScopedNoDenormals noDenormals;
        const int n = b.getNumSamples();
        if (n == 0 || b.getNumChannels() < 2) { b.clear(); return; }

        keyboard.processNextMidiBuffer (midi, 0, n, true);
        if (bendMoved.exchange (false))
            midi.addEvent (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, juce::roundToInt (wheelBend.load() * 16384.0f))), 0);
        for (const auto m : midi) if (m.getMessage().isPitchWheel()) wheelBend = (float) m.getMessage().getPitchWheelValue() / 16384.0f;

        Transport t;
        if (auto* head = getPlayHead())
            if (const auto pos = head->getPosition())
            {
                if (const auto bpm = pos->getBpm()) t.bpm = juce::jlimit (20.0, 999.0, *bpm);
                if (const auto ppq = pos->getPpqPosition()) { t.ppq = *ppq; t.playing = pos->getIsPlaying(); }
            }
        engine.process (b.getWritePointer (0), b.getWritePointer (1), n, midi, t);
        for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
        midi.clear();
    }

    //==============================================================================
    Values Processor::values() const
    {
        Values v {};
        for (int i = 0; i < numParams; ++i) v[(size_t) i] = value (i);
        return v;
    }

    juce::File Processor::userFolder()
    {
        const auto test = juce::SystemStats::getEnvironmentVariable ("WALNUT_USER_DIR", {});
        if (test.isNotEmpty()) return juce::File (test);
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Faderhaus/Presets/FH Walnut");
    }

    /** Fehlende Werte behalten den Standard, unbekannte werden übergangen: alte Presets und Projekte laden weiter. */
    static Values fromXml (const juce::XmlElement& xml)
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
    static void toXml (juce::XmlElement& xml, const Values& v)
    {
        for (size_t i = 0; i < numParams; ++i) xml.setAttribute (defs()[i].id, (double) v[i]);
    }

    void Processor::readBank()
    {
        bank = factoryPresets();
        auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.pbpreset");
        files.sort();
        for (auto& f : files)
            if (const auto xml = juce::parseXML (f); xml != nullptr && xml->hasTagName ("WALNUT"))
            {
                Preset p; p.name = f.getFileNameWithoutExtension(); p.category = "User"; p.v = fromXml (*xml); p.file = f;
                bank.push_back (std::move (p));
            }
    }

    int Processor::currentPreset() const
    {
        for (size_t i = 0; i < bank.size(); ++i) if (bank[i].name == curName && bank[i].category == curCategory) return (int) i;
        return -1;
    }

    bool Processor::presetModified() const
    {
        for (int i = 0; i < numParams; ++i)
        {
            const auto& p = param (i);
            if (std::abs (p.convertTo0to1 (loaded[(size_t) i]) - p.getValue()) > 0.0005f) return true;
        }
        return false;
    }

    void Processor::loadPreset (int index)
    {
        if (index < 0 || index >= (int) bank.size()) return;
        const auto& p = bank[(size_t) index];
        for (int i = 0; i < numParams; ++i) if (i != tune && i != bend) set (i, p.v[(size_t) i]);     // Stimmung und Bend gehören zum Projekt
        curName = p.name; curCategory = p.category; loaded = values();
    }

    void Processor::stepPreset (int delta)
    {
        const int n = (int) bank.size(), now = currentPreset();
        loadPreset (now < 0 ? 0 : ((now + delta) % n + n) % n);
    }

    bool Processor::savePreset (const String& name)
    {
        const auto clean = juce::File::createLegalFileName (name.trim());
        if (clean.isEmpty()) return false;
        juce::XmlElement xml ("WALNUT"); toXml (xml, values());
        if (! userFolder().createDirectory()) return false;
        const auto file = userFolder().getChildFile (clean + ".pbpreset");
        juce::TemporaryFile temp (file);
        if (! xml.writeTo (temp.getFile())) return false;
        if (file.existsAsFile() && ! file.moveToTrash()) return false;
        if (! temp.overwriteTargetFileWithTemporary()) return false;
        readBank();
        curName = clean; curCategory = "User"; loaded = values();
        return true;
    }

    bool Processor::deletePreset (int index)
    {
        if (index < 0 || index >= (int) bank.size() || ! bank[(size_t) index].user()) return false;
        const bool ok = bank[(size_t) index].file.moveToTrash();
        readBank();
        return ok;
    }

    //==============================================================================
    void Processor::getStateInformation (juce::MemoryBlock& m)
    {
        juce::XmlElement xml ("WALNUT"); toXml (xml, values());
        xml.setAttribute ("presetName", curName); xml.setAttribute ("presetCategory", curCategory); xml.setAttribute ("modified", presetModified() ? 1 : 0);
        xml.setAttribute ("uiWidth", uiWidth); xml.setAttribute ("uiOctave", octave);
        copyXmlToBinary (xml, m);
    }

    void Processor::setStateInformation (const void* data, int size)
    {
        const auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr || ! xml->hasTagName ("WALNUT")) return;
        const auto v = fromXml (*xml);
        for (int i = 0; i < numParams; ++i) set (i, v[(size_t) i]);
        curName = xml->getStringAttribute ("presetName"); curCategory = xml->getStringAttribute ("presetCategory");
        loaded = values();
        if (xml->getBoolAttribute ("modified")) loaded[cut] = loaded[cut] > 1000 ? 20.0f : 20000.0f;      // bleibt als geändert markiert
        uiWidth = juce::jlimit (800, 2480, xml->getIntAttribute ("uiWidth", 1280)); octave = juce::jlimit (0, 5, xml->getIntAttribute ("uiOctave", 1));
    }

    juce::AudioProcessorEditor* Processor::createEditor()   { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()    { return new wn::Processor(); }
