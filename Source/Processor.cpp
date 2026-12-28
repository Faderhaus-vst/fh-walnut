#include "Packs.h"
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
        packCache = packs::hold();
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

    void Processor::readBank()
    {
        bankSignature = packs::signature (userFolder());
        bank = factoryPresets();
        auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.pbpreset");
        files.sort();
        for (auto& f : files)
            if (const auto xml = packs::parsePreset (f.loadFileAsString()))
            {
                Preset p; p.name = f.getFileNameWithoutExtension(); p.category = "User"; p.v = valuesFromXml (*xml); p.file = f;
                bank.push_back (std::move (p));
            }
        packList.clear();
        for (auto& pack : packs::scan (packFolder()))
        {
            packList.push_back (pack->info);
            bank.insert (bank.end(), pack->presets.begin(), pack->presets.end());
        }
    }

    bool Processor::rescan()
    {
        if (packs::signature (userFolder()) == bankSignature) return false;
        readBank();
        return true;
    }

    Processor::Installed Processor::install (const juce::File& source)
    {
        if (source.hasFileExtension ("pbpreset"))
        {
            if (source.getSize() > 512 * 1024 || packs::parsePreset (source.loadFileAsString()) == nullptr) return {};
            userFolder().createDirectory();
            const auto to = source.getParentDirectory() == userFolder() ? source : userFolder().getNonexistentChildFile (source.getFileNameWithoutExtension(), ".pbpreset", false);
            const bool ok = to == source || source.copyFileTo (to);
            readBank();
            return { ok, {}, to.getFileNameWithoutExtension(), {} };
        }
        const auto pack = source.isDirectory() ? nullptr : packs::read (source);
        if (pack == nullptr) return {};
        packFolder().createDirectory();
        const auto to = packFolder().getChildFile (pack->info.id + ".fhpack");
        const bool ok = to == source || source.copyFileTo (to);
        // Dasselbe Pack unter anderem Dateinamen würde sonst weiter gelten
        if (ok) for (auto& p : packList) if (p.id == pack->info.id && p.file != to && p.file != source && ! p.file.isDirectory()) p.file.moveToTrash();
        readBank();
        return { ok, pack->info.id, pack->info.name, packs::compareVersions (pack->info.needs, JucePlugin_VersionString) > 0 ? pack->info.needs : juce::String() };
    }

    bool Processor::removePack (const juce::String& id)
    {
        bool ok = false;
        for (auto& p : packList) if (p.id == id) ok = p.file.moveToTrash();
        readBank();
        return ok;
    }

    int Processor::currentPreset() const
    {
        for (size_t i = 0; i < bank.size(); ++i) if (bank[i].name == curName && bank[i].category == curCategory && bank[i].pack == curPack) return (int) i;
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
        curName = p.name; curCategory = p.category; curPack = p.pack; loaded = values();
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
        juce::XmlElement xml ("WALNUT"); valuesToXml (xml, values());
        if (! userFolder().createDirectory()) return false;
        const auto file = userFolder().getChildFile (clean + ".pbpreset");
        juce::TemporaryFile temp (file);
        if (! xml.writeTo (temp.getFile())) return false;
        if (file.existsAsFile() && ! file.moveToTrash()) return false;
        if (! temp.overwriteTargetFileWithTemporary()) return false;
        readBank();
        curName = clean; curCategory = "User"; curPack.clear(); loaded = values();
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
        juce::XmlElement xml ("WALNUT"); valuesToXml (xml, values());
        xml.setAttribute ("presetName", curName); xml.setAttribute ("presetCategory", curCategory); xml.setAttribute ("presetPack", curPack); xml.setAttribute ("modified", presetModified() ? 1 : 0);
        xml.setAttribute ("uiWidth", uiWidth); xml.setAttribute ("uiOctave", octave);
        copyXmlToBinary (xml, m);
    }

    void Processor::setStateInformation (const void* data, int size)
    {
        const auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr || ! xml->hasTagName ("WALNUT")) return;
        const auto v = valuesFromXml (*xml);
        for (int i = 0; i < numParams; ++i) set (i, v[(size_t) i]);
        curName = xml->getStringAttribute ("presetName"); curCategory = xml->getStringAttribute ("presetCategory"); curPack = xml->getStringAttribute ("presetPack");
        loaded = values();
        if (xml->getBoolAttribute ("modified")) loaded[cut] = loaded[cut] > 1000 ? 20.0f : 20000.0f;      // bleibt als geändert markiert
        uiWidth = juce::jlimit (800, 2480, xml->getIntAttribute ("uiWidth", 1280)); octave = juce::jlimit (0, 5, xml->getIntAttribute ("uiOctave", 1));
    }

    juce::AudioProcessorEditor* Processor::createEditor()   { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()    { return new wn::Processor(); }
