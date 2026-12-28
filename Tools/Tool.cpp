// Werkzeug:  PbWalnutTool shots <Ordner> [Breite]   Bilder der Oberfläche
//            PbWalnutTool trims <Datei>             misst die Lautheit aller Presets und schreibt PresetTrims.h
//            PbWalnutTool packs <Liste.txt> <Ordner>   baut die Presets der Packs aus Textzeilen (Tools/packs.txt)
//            PbWalnutTool clicks <Datei.csv>        misst Klicker bei Anschlag und Loslassen
//            PbWalnutTool demo <Datei.wav> [Presets, durch Komma getrennt]   Hörprobe, je Preset zwei Takte
#include "Ui/Editor.h"
#include <juce_audio_formats/juce_audio_formats.h>
using namespace juce;

struct Head : AudioPlayHead
{
    double bpm = 110, ppq = 0;
    Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setIsPlaying (true); return i; }
};
struct Note { double beat, len; int note; float vel; };

static AudioBuffer<float> play (wn::Processor& p, const std::vector<Note>& notes, double beats, double bpm)
{
    constexpr double fs = 48000; constexpr int block = 256; const double perBeat = fs * 60 / bpm; const int total = (int) (beats * perBeat);
    Head head; head.bpm = bpm; p.setPlayHead (&head); AudioBuffer<float> out (2, total);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = jmin (block, total - pos); AudioBuffer<float> b (2, n); b.clear(); MidiBuffer m; head.ppq = pos / perBeat;
        for (auto& x : notes)
        {
            const int off = (int) ((x.beat + x.len) * perBeat) - pos, on = (int) (x.beat * perBeat) - pos;
            if (off >= 0 && off < n) m.addEvent (MidiMessage::noteOff (1, x.note), off);
            if (on >= 0 && on < n) m.addEvent (MidiMessage::noteOn (1, x.note, x.vel), on);
        }
        p.processBlock (b, m); for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, n);
    }
    p.setPlayHead (nullptr); return out;
}

/** Lautstärke in dB, mit der der eingestellte Klang so laut ist wie die anderen Presets. */
static float trim (wn::Processor& p, float& loud, float& peak)
{
    static const std::vector<Note> notes { { 0, .9, 33, .85f }, { 1, .45, 33, .75f }, { 1.5, .45, 45, .85f }, { 2, .9, 36, .85f }, { 3, .9, 28, .85f } };
    p.set (wn::vol, -20); p.prepareToPlay (48000, 256); auto a = play (p, notes, 4, 110);
    // Lautheit des lautesten Drittels; Tiefen unter 60 Hz zählen weniger, weil man sie leiser hört
    IIRFilter hp; hp.setCoefficients (IIRCoefficients::makeHighPass (48000, 55, 0.6)); AudioBuffer<float> w (a); hp.processSamples (w.getWritePointer (0), w.getNumSamples());
    std::vector<float> e; for (int k = 0; k + 4800 <= w.getNumSamples(); k += 4800) e.push_back (w.getRMSLevel (0, k, 4800)); std::sort (e.rbegin(), e.rend());
    double q = 0; const int n = (int) e.size() / 3; for (int k = 0; k < n; ++k) q += e[(size_t) k] * e[(size_t) k];
    loud = Decibels::gainToDecibels ((float) std::sqrt (q / n)) + 20; peak = Decibels::gainToDecibels (a.getMagnitude (0, a.getNumSamples())) + 20;
    return jlimit (-30.0f, 12.0f, jmin (-14.5f - loud, -5.0f - peak));
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const String mode (argc > 1 ? argv[1] : ""); if (argc < 3) return 2;
    const auto target = File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[2]));
    wn::Processor p; p.setPlayConfigDetails (0, 2, 48000, 256); p.prepareToPlay (48000, 256);
    if (mode == "shots")
    {
        target.createDirectory(); if (argc > 3) p.uiWidth = String (argv[3]).getIntValue();
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); auto& root = static_cast<wn::Editor*> (ed.get())->root;
        MidiBuffer m; AudioBuffer<float> b (2, 256); p.keyboard.noteOn (1, 36, 0.9f);
        const auto shot = [&] (const String& name)
        {
            for (int i = 0; i < 30; ++i) { b.clear(); p.processBlock (b, m); m.clear(); if (i % 6 == 0) root.pollNow(); }
            const auto f = target.getChildFile (name + ".png"); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), o);
        };
        shot ("walnut"); root.showBrowser (true); shot ("walnut-presets");
        if (! p.packs().empty()) { root.browser.showTab (p.packs()[0].id, true); shot ("walnut-pack"); } root.browser.showTab ("user", false); shot ("walnut-user"); root.showBrowser (false);
        pb::i18n::setLanguage (pb::Language::german, false); shot ("walnut-deutsch");
        p.editorBeingDeleted (ed.get()); return 0;
    }
    if (mode == "trims")
    {
        String s ("#pragma once\n\n// Lautheitsausgleich der Werks-Presets in dB, geschrieben von: PbWalnutTool trims Source/PresetTrims.h\n\nnamespace wn\n{\n    struct Trim { const char* name; float db; };\n    static const Trim presetTrims[] {\n");
        for (int i = 0; i < (int) p.presets().size(); ++i)
        {
            if (p.presets()[(size_t) i].user() || p.presets()[(size_t) i].pack.isNotEmpty()) continue;
            p.loadPreset (i); float loud = 0, peak = 0;
            const float g = trim (p, loud, peak);
            s << "        { \"" << p.presets()[(size_t) i].name << "\", " << String (g, 1) << "f },\n"; std::printf ("%-18s laut %6.1f  Spitze %6.1f  -> %5.1f\n", p.presets()[(size_t) i].name.toRawUTF8(), loud, peak, g);
        }
        s << "    };\n}\n"; target.replaceWithText (s, false, false, "\n"); return 0;
    }
    if (mode == "packs" && argc > 3)
    {
        // Zeilen "[id]" und "Kategorie | Name | Beschreibung | Klang" (Klang wie in Presets.cpp) -> <Ziel>/<id>/presets/<Name>.pbpreset
        const auto out = File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[3])); String id; int bad = 0;
        for (auto& line : StringArray::fromLines (target.loadFileAsString()))
        {
            if (line.startsWithChar ('[')) { id = line.retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789-"); continue; }
            auto t = StringArray::fromTokens (line, "|", ""); t.trim(); if (t.size() != 4 || line.startsWithChar ('#')) continue;
            auto v = wn::valuesFromLine (t[1], t[3]); for (int i = 0; i < wn::numParams; ++i) p.set (i, v[(size_t) i]);
            float loud = 0, peak = 0; v[wn::vol] = trim (p, loud, peak); if (! wn::categories().contains (t[0])) wn::presetErrors().add ("Kategorie " + t[0]);
            XmlElement xml ("WALNUT"); xml.setAttribute ("category", t[0]); xml.setAttribute ("description", t[2]); wn::valuesToXml (xml, v);
            const auto f = out.getChildFile (id + "/presets/" + t[1] + ".pbpreset"); f.getParentDirectory().createDirectory(); if (! xml.writeTo (f)) ++bad;
            std::printf ("%-20s %-18s laut %6.1f  Spitze %6.1f  -> %5.1f\n", id.toRawUTF8(), t[1].toRawUTF8(), loud, peak, v[wn::vol]);
        }
        for (auto& e : wn::presetErrors()) { std::printf ("FEHLER %s\n", e.toRawUTF8()); ++bad; }
        return bad;
    }
    if (mode == "clicks")
    {
        // Klicker je Preset: höchste Spitze über 3 kHz rund um Anschlag, neuen Anschlag und Loslassen, gegen die Spitze des Klangs und gegen dieselbe Höhe kurz davor bzw. danach
        String s ("name,start,start_ueber,neu,neu_ueber,ende,ende_ueber\n");
        for (int i = 0; i < (int) p.presets().size(); ++i)
        {
            p.loadPreset (i); p.prepareToPlay (48000, 256); s << p.presets()[(size_t) i].name;
            float on = -99, onOver = -99, re = -99, reOver = -99, off = -99, offOver = -99;
            for (int shift = 0; shift < 4; ++shift)       // verschiedene Stellen der Schwingung
            {
                p.prepareToPlay (48000, 256); const double o = 0.013 * shift, t[] { 0.1, 0.5 + o, 0.9 + o };
                const auto a = play (p, { { t[0], t[1] - t[0] - 0.01, 33, .85f }, { t[1], t[2] - t[1], 33, .6f } }, 1.3, 60);
                AudioBuffer<float> h (a); for (int k = 0; k < 2; ++k) { IIRFilter f; f.setCoefficients (IIRCoefficients::makeHighPass (48000, 3000, k == 0 ? 0.541 : 1.307)); f.processSamples (h.getWritePointer (0), h.getNumSamples()); }
                const auto pk = [&] (const AudioBuffer<float>& b, double from, double len) { return Decibels::gainToDecibels (b.getMagnitude (0, (int) (from * 48000), (int) (len * 48000)), -120.0f); };
                const float full = pk (a, 0.1, 1.1);
                const auto take = [&] (float& abs, float& over, double at, double len, double ref) { const float x = pk (h, at, len) - full, y = pk (h, ref, 0.05) - full; if (x - y > over) { over = x - y; abs = x; } };
                take (on, onOver, t[0], 0.02, t[0] + 0.03); take (re, reOver, t[1] - 0.01, 0.03, t[1] + 0.03); take (off, offOver, t[2], 0.02, t[2] - 0.055);
            }
            for (float x : { on, onOver, re, reOver, off, offOver }) s << "," << String (x, 1); s << "\n";
        }
        target.replaceWithText (s); return 0;
    }
    if (mode == "demo")
    {
        // je Preset zwei Takte: Grundton-Riff mit Oktave, Bindung und einem gehaltenen Ton am Ende
        const std::vector<Note> riff { { 0, .7, 33, .9f }, { .75, .2, 33, .6f }, { 1, .4, 45, .85f }, { 1.5, .45, 43, .75f }, { 2, .7, 36, .9f }, { 2.75, .2, 36, .6f }, { 3, .55, 38, .8f }, { 3.5, .5, 40, .85f },
                                       { 4, .7, 33, .9f }, { 4.75, .2, 33, .6f }, { 5, .45, 45, .9f }, { 5.5, .3, 40, .7f }, { 6, 1.7, 28, .95f } };
        StringArray names; if (argc > 3) names.addTokens (String::fromUTF8 (argv[3]), ",", "");
        AudioBuffer<float> all (2, 0);
        for (int i = 0; i < (int) p.presets().size(); ++i) if (argc <= 3) names.add (p.presets()[(size_t) i].name);
        for (auto& n : names) for (int i = 0; i < (int) p.presets().size(); ++i) if (p.presets()[(size_t) i].name == n)
        {
            p.loadPreset (i); p.prepareToPlay (48000, 256); auto a = play (p, riff, 8, 110); const int at = all.getNumSamples(); all.setSize (2, at + a.getNumSamples(), true);
            a.applyGainRamp (a.getNumSamples() - 480, 480, 1, 0); for (int c = 0; c < 2; ++c) all.copyFrom (c, at, a, c, 0, a.getNumSamples());
        }
        target.deleteFile(); std::unique_ptr<OutputStream> o (target.createOutputStream().release());
        auto w = WavAudioFormat().createWriterFor (o, AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (2).withBitsPerSample (24)); w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
        return 0;
    }
    return 2;
}
