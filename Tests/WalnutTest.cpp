// Aufruf mit Pack-Dateien (.fhpack) prüft deren Presets mit.
// FH Walnut - Messprogramm: Tonhöhe, Aliasing, Leiterfilter, Hüllkurven, Spielweise, alle Presets, Zustand und Bedienung.

#include "Ui/Editor.h"
#include "PbTest.h"
#include <juce_dsp/juce_dsp.h>
using namespace juce; using wn::Processor;

namespace
{
    double fs = 48000;
    struct Ev { double t; int note; float vel; };        // vel 0 = loslassen
    AudioBuffer<float> play (Processor& p, double seconds, const std::vector<Ev>& ev, int block = 256)
    {
        const int total = (int) (seconds * fs); AudioBuffer<float> out (2, total);
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = jmin (block, total - pos); AudioBuffer<float> b (2, n); b.clear(); MidiBuffer m;
            for (auto& e : ev) { const int at = (int) (e.t * fs) - pos; if (at >= 0 && at < n) m.addEvent (e.vel > 0 ? MidiMessage::noteOn (1, e.note, e.vel) : MidiMessage::noteOff (1, e.note), at); }
            p.processBlock (b, m); for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, b, c, 0, n);
        }
        return out;
    }
    /** Ein Oszillator, Filter offen, keine Alterung. */
    void init (Processor& p, double rate = 48000)
    {
        fs = rate; p.setPlayConfigDetails (0, 2, fs, 256); p.prepareToPlay (fs, 256);
        const auto d = wn::defaults(); for (int i = 0; i < wn::numParams; ++i) p.set (i, d[(size_t) i]);
        p.set (wn::drift, 0); p.set (wn::cut, 20000); p.set (wn::res, 0); p.set (wn::amt, 0); p.set (wn::as, 10); p.set (wn::velF, 0); p.set (wn::velA, 0); p.prepareToPlay (fs, 256);
    }
    std::vector<float> spectrum (const AudioBuffer<float>& b, int from)
    {
        constexpr int order = 15, n = 1 << order; dsp::FFT f (order); std::vector<float> d (2 * n);
        dsp::WindowingFunction<float> w (n, dsp::WindowingFunction<float>::blackmanHarris, false);
        for (int i = 0; i < n; ++i) d[(size_t) i] = b.getSample (0, from + i);
        w.multiplyWithWindowingTable (d.data(), n); f.performFrequencyOnlyForwardTransform (d.data()); d.resize (n / 2); return d;
    }
    double peakHz (const std::vector<float>& s)
    {
        const auto k = (int) std::distance (s.begin(), std::max_element (s.begin() + 4, s.end() - 1));
        const double a = std::log (s[(size_t) k - 1] + 1e-12), b = std::log (s[(size_t) k] + 1e-12), c = std::log (s[(size_t) k + 1] + 1e-12);
        return (k + 0.5 * (a - c) / (a - 2 * b + c)) * fs / (2.0 * (double) s.size());
    }
    float dB (double x)                                  { return (float) (20 * std::log10 (jmax (1e-9, x))); }
    double hz (int note)                                 { return 440 * std::exp2 ((note - 69) / 12.0); }
    float cents (double a, double b)                     { return (float) (1200 * std::log2 (a / b)); }
    float rms (const AudioBuffer<float>& b, double from, double len) { return b.getRMSLevel (0, (int) (from * fs), (int) (len * fs)); }

    MouseEvent mouse (Component& c, Point<float> at, Point<float> from, int clicks = 1)
    {
        const auto t = Time::getCurrentTime();
        return MouseEvent (Desktop::getInstance().getMainMouseSource(), at, ModifierKeys (ModifierKeys::leftButtonModifier), 1, 0, 0, 0, 0, &c, &c, t, from, t, clicks, at != from);
    }
    void drag (Component& c, float dy, Point<float> from) { c.mouseDown (mouse (c, from, from)); c.mouseDrag (mouse (c, from.translated (0, dy), from)); c.mouseUp (mouse (c, from.translated (0, dy), from)); }
}

int main (int argc, char** argv)
{
    const auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("fh-walnut-test"); dir.deleteRecursively();
   #ifdef _WIN32
    _putenv_s ("WALNUT_USER_DIR", dir.getFullPathName().toRawUTF8());
   #else
    setenv ("WALNUT_USER_DIR", dir.getFullPathName().toRawUTF8(), 1);
   #endif
    ScopedJuceInitialiser_GUI gui; pbtest::Report r ("FH Walnut"); Processor p;

    //--- Oszillator ---
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        init (p, rate); float worst = 0;
        for (int n : { 33, 57, 81 }) { p.prepareToPlay (fs, 256); p.set (wn::o1w, 0); worst = jmax (worst, std::abs (cents (peakHz (spectrum (play (p, 1.2, { { 0, n, 1 } }), (int) (0.3 * fs))), hz (n)))); }
        r.check (worst < 2.0f, "Tonhoehe bei " + String (rate / 1000, 1) + " kHz: groesste Abweichung " + String (worst, 2) + " Cent");
    }
    for (int w : { 2, 3, 5 })
    {
        init (p); p.set (wn::o1w, (float) w); p.set (wn::l1, 3); const int n = 84; const double f0 = hz (n);
        const auto s = spectrum (play (p, 1.2, { { 0, n, 1 } }), 14400); float top = 0, junk = 0;
        for (int i = 20; i < (int) s.size(); ++i) { const double f = i * fs / 32768, k = std::round (f / f0); if (f > 16000) break; if (k >= 1 && std::abs (f - k * f0) < 12) top = jmax (top, s[(size_t) i]); else if (k < 1 || std::abs (f - k * f0) > 40) junk = jmax (junk, s[(size_t) i]); }
        r.check (dB (junk / top) < -60, "Aliasing " + wn::defs()[wn::o1w].choices[w] + " bei C6: " + String (dB (junk / top), 1) + " dB");
    }

    //--- Leiterfilter ---
    {
        const auto gain = [] (float f, float cutHz, float k) { wn::Ladder l; constexpr float rate = 192000; const float g = std::tan (MathConstants<float>::pi * cutHz / rate); double s = 0, c = 0; const int per = (int) (rate / f), n = per * 40;
            for (int i = 0; i < 2 * n; ++i) { const double a = MathConstants<double>::twoPi * i / per; const float y = l.process (0.001f * (float) std::sin (a), g, k); if (i >= n) { s += y * std::sin (a); c += y * std::cos (a); } } return dB (2 * std::sqrt (s * s + c * c) / n / 0.001); };
        const float a = gain (100, 1000, 0), b = gain (1000, 1000, 0), c = gain (8000, 1000, 0), d = gain (16000, 1000, 0);
        r.check (std::abs (a) < 0.3f && std::abs (b + 12) < 0.4f, "Filter offen " + String (a, 2) + " dB, bei Cutoff " + String (b, 2) + " dB (Soll -12)");
        r.check (std::abs (c - d - 24) < 1, "Flanke " + String (c - d, 1) + " dB je Oktave");
        for (float f : { 110.0f, 880.0f, 3520.0f })
        {
            init (p); p.set (wn::s1, 0); p.set (wn::noiseOn, 1); p.set (wn::noise, 0.5f); p.set (wn::cut, f); p.set (wn::res, 10); p.prepareToPlay (fs, 256);
            const auto x = play (p, 2, { { 0, 36, 1 } }); const float e = cents (peakHz (spectrum (x, 50000)), f);
            r.check (std::abs (e) < 40 && rms (x, 1.2, 0.5) > 0.02f, "Selbstschwingung bei " + String (f, 0) + " Hz: " + String (e, 1) + " Cent, " + String (dB (rms (x, 1.2, 0.5)), 1) + " dB");
        }
    }

    //--- Hüllkurve, Glide, Vorrang ---
    {
        init (p); auto x = play (p, 1, { { 0, 45, 1 }, { 0.5, 45, 0 } });
        r.check (rms (x, 0.6, 0.3) < 1e-4f, "Decay-Schalter aus: 100 ms nach dem Loslassen still");
        p.set (wn::decay, 1); p.set (wn::ad, 1500); x = play (p, 1, { { 0, 45, 1 }, { 0.5, 45, 0 } }); r.check (rms (x, 0.6, 0.1) > 0.02f, "Decay-Schalter an: Ton klingt aus");
        init (p); p.set (wn::aa, 200); x = play (p, 0.5, { { 0, 45, 1 } }); r.check (rms (x, 0.02, 0.02) < 0.45f * rms (x, 0.3, 0.1), "Attack 200 ms blendet ein");
        const auto heard = [&] (const std::vector<Ev>& e) { p.set (wn::o1w, 0); return peakHz (spectrum (play (p, 1.2, e), (int) (0.45 * fs))); };
        const char* names[] { "Letzte", "Tiefste", "Hoechste" }; const int want[] { 50, 45, 57 };
        for (int k = 0; k < 3; ++k) { init (p); p.set (wn::prio, (float) k); const auto f = heard ({ { 0, 45, 1 }, { 0.1, 57, 1 }, { 0.2, 50, 1 } }); r.check (std::abs (cents (f, hz (want[k]))) < 3, "Vorrang " + String (names[k]) + ": " + String (f, 1) + " Hz"); }
        init (p); r.check (std::abs (cents (heard ({ { 0, 45, 1 }, { 0.1, 57, 1 }, { 0.3, 57, 0 } }), hz (45))) < 3, "Loslassen kehrt zur gehaltenen Note zurueck");
        init (p); p.set (wn::glideOn, 1); p.set (wn::glide, 400); p.set (wn::o1w, 0); x = play (p, 1.4, { { 0, 40, 1 }, { 0.3, 64, 1 } });
        const auto zero = [&] (double from) { int c = 0; for (int i = (int) (from * fs); i < (int) ((from + 0.05) * fs); ++i) c += x.getSample (0, i) <= 0 && x.getSample (0, i + 1) > 0 ? 1 : 0; return c * 20; };
        r.check (zero (0.33) < 280 && zero (1.2) > 300, "Glide: " + String (zero (0.33)) + " Hz kurz nach dem Wechsel, am Ende " + String (zero (1.2)) + " Hz");
        const auto dip = [&] (float mode) { init (p); p.set (wn::as, 0); p.set (wn::ad, 150); p.set (wn::trig, mode); const auto y = play (p, 1, { { 0, 45, 1 }, { 0.5, 47, 1 } }); return rms (y, 0.5, 0.08); };
        const float leg = dip (0), re = dip (1); r.check (leg < 0.1f * re, "Legato startet die Huellkurve nicht neu, 'Jede Note' schon");
    }

    //--- Breite: mono unverändert ---
    {
        const auto run = [&] (float w) { init (p); p.set (wn::phase, 1); p.set (wn::cut, 3000); p.set (wn::width, w); p.prepareToPlay (fs, 256); return play (p, 1, { { 0, 40, 1 } }); };
        const auto a = run (0), b = run (10); float diff = 0, side = 0; for (int i = 0; i < a.getNumSamples(); ++i) { diff = jmax (diff, std::abs (a.getSample (0, i) + a.getSample (1, i) - b.getSample (0, i) - b.getSample (1, i))); side = jmax (side, std::abs (b.getSample (0, i) - b.getSample (1, i))); }
        r.check (diff < 1e-3f && side > 0.05f, "Breite 10: Monosumme gleich (Abweichung " + String (dB (diff), 0) + " dB), Seite " + String (side, 2));
    }

    //--- Klicken: dunkler Klang, Anschlag, neuer Anschlag mit anderer Stärke in den Ausklang, Loslassen an verschiedenen Stellen der Schwingung ---
    for (int k = 0; k < 6; ++k)
    {
        float worst = -120;
        for (int shift = 0; shift < 4; ++shift)
        {
            init (p); p.set (wn::o1w, k == 5 ? 2.0f : 0.0f); p.set (wn::cut, 200); p.set (wn::aa, 1); p.set (wn::ad, 900); p.set (wn::velA, 5); p.set (wn::decay, k == 1 || k == 5 ? 1.0f : 0.0f); p.set (wn::phase, k >= 2 && k < 5 ? 1.0f : 0.0f); p.set (wn::trig, k == 3 ? 1.0f : 0.0f); p.set (wn::drive, k == 4 ? 8.0f : 0.0f); p.prepareToPlay (fs, 256);
            const double o = 0.007 * shift; auto x = play (p, 1.2, { { 0.1, 33, 1 }, { 0.5 + o, 33, 0 }, { 0.51 + o, 33, .5f }, { 0.7 + o, 40, 1 }, { 0.9 + o, 40, 0 }, { 0.9 + o, 33, 0 } }); const float full = x.getMagnitude (0, x.getNumSamples());
            for (double q : { 0.541, 1.307 }) { IIRFilter f; f.setCoefficients (IIRCoefficients::makeHighPass (fs, 3000, q)); f.processSamples (x.getWritePointer (0), x.getNumSamples()); }
            worst = jmax (worst, dB (x.getMagnitude (0, 0, x.getNumSamples()) / full));
        }
        const char* names[] { "kurzer Ausklang", "langer Ausklang", "Phase neu", "Phase und Huellkurve neu", "Drive", "Saegezahn" };
        r.check (worst < -45, String ("kein Klicken, ") + names[k] + ": ueber 3 kHz " + String (worst, 1) + " dB");
    }

    //--- Presets ---
    {
        r.check (wn::presetErrors().isEmpty(), "Preset-Tabelle ohne Tippfehler " + wn::presetErrors().joinIntoString (", "));
        for (int i = 1; i < argc; ++i) r.check (p.install (File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[i]))).ok, "Pack " + String::fromUTF8 (argv[i]));      // Packs mitprüfen
        StringArray names, quiet, loud, hang; bool finite = true; int count = 0; float hi = -99;
        for (int i = 0; i < (int) p.presets().size(); ++i, ++count)
        {
            p.loadPreset (i); names.addIfNotAlreadyThere (p.presetName()); p.prepareToPlay (fs, 256);
            for (int n : { 28, 40 })
            {
                const auto x = play (p, 0.7, { { 0, n, 1 }, { 0.6, n, 0 } }); const float pk = x.getMagnitude (0, x.getNumSamples()); finite = finite && std::isfinite (pk); hi = jmax (hi, dB (pk));
                if (dB (jmax (rms (x, 0.02, 0.2), rms (x, 0.35, 0.2))) < -32) quiet.addIfNotAlreadyThere (p.presetName()); if (pk > 1.0f) loud.addIfNotAlreadyThere (p.presetName() + " " + String (dB (pk), 1));
            }
            const auto tail = play (p, p.value (wn::decay) > 0.5f ? 0.003 * p.value (wn::ad) + 0.2 : 0.3, {}); if (tail.getRMSLevel (0, tail.getNumSamples() - 2400, 2400) > 0.004f) hang.add (p.presetName());
        }
        r.check (count >= 100 && names.size() == count, String (count) + " Presets, alle Namen verschieden");
        r.check (finite && quiet.isEmpty(), "alle hoerbar " + quiet.joinIntoString (", ")); r.check (loud.isEmpty(), "volle Anschlagstaerke hoechstens " + String (hi, 1) + " dBFS " + loud.joinIntoString (", ")); r.check (hang.isEmpty(), "alle enden nach dem Loslassen " + hang.joinIntoString (", "));
        while (! p.packs().empty() && p.removePack (String (p.packs()[0].id))) {}
    }

    //--- Zufällige Einstellungen ---
    {
        Random rnd (5); bool ok = true; float hi = 0;
        for (int k = 0; k < 60; ++k)
        {
            init (p, k % 3 == 0 ? 44100 : k % 3 == 1 ? 48000 : 96000); for (int i = 0; i < wn::numParams; ++i) p.param (i).setValueNotifyingHost (k % 4 == 0 ? (rnd.nextBool() ? 1.0f : 0.0f) : rnd.nextFloat());
            const auto x = play (p, 0.25, { { 0, 20 + rnd.nextInt (90), 1 }, { 0.1, 20 + rnd.nextInt (90), 1 } }, 1 + rnd.nextInt (700)); const float m = x.getMagnitude (0, x.getNumSamples()); ok = ok && std::isfinite (m) && m < 16; hi = jmax (hi, m / Decibels::decibelsToGain (p.value (wn::vol)));
        }
        r.check (ok && hi < 4, "60 zufaellige Einstellungen stabil, Spitze ohne Lautstaerkeregler " + String (hi, 2));
    }

    //--- Zustand und eigene Presets ---
    {
        init (p); p.loadPreset (7); p.set (wn::cut, 1234); MemoryBlock m; p.getStateInformation (m); Processor q; q.setStateInformation (m.getData(), (int) m.getSize());
        float diff = 0; for (int i = 0; i < wn::numParams; ++i) diff = jmax (diff, std::abs (p.param (i).getValue() - q.param (i).getValue()));
        r.check (diff < 1e-4f && q.presetName() == p.presetName() && q.presetModified(), "Projekt speichern und laden, Preset als geaendert markiert");
        const int n = (int) p.presets().size(); r.check (p.savePreset ("Mein Bass") && (int) p.presets().size() == n + 1 && ! p.presetModified(), "Eigenes Preset speichern");
        p.loadPreset (0); p.loadPreset (n); r.check (std::abs (p.value (wn::cut) - 1234) < 1, "und wieder laden"); r.check (! p.savePreset ("  ") && ! p.deletePreset (0), "leerer Name und Werks-Preset loeschen gehen nicht");
        q.setStateInformation ("kaputt", 6); r.check (q.presetName() == "Copper Wire", "kaputter Zustand wird uebergangen");
    }

    //--- Preset-Packs ---
    {
        init (p); const auto src = dir.getSiblingFile ("fh-walnut-pack"); src.deleteRecursively(); src.createDirectory(); const int n = (int) p.presets().size();
        const auto preset = [] (const String& cat, float cut) { XmlElement x ("WALNUT"); x.setAttribute ("category", cat); auto v = wn::defaults(); v[wn::cut] = cut; wn::valuesToXml (x, v); return x.toString(); };
        const auto pack = [&] (const String& file, const String& version, const String& product, const String& needs)
        {
            ZipFile::Builder z; const auto put = [&] (const String& name, const String& text) { z.addEntry (new MemoryInputStream (text.toRawUTF8(), text.getNumBytesAsUTF8(), true), 6, name, Time()); };
            put ("pack.json", "{\"id\":\"test-pack\",\"product\":\"" + product + "\",\"name\":\"Test Pack\",\"code\":\"TEST\",\"version\":\"" + version + "\",\"requires\":\"" + needs + "\"}");
            put ("presets/Copper Wire.pbpreset", preset ("Classic", 777)); put ("presets/Two.pbpreset", preset ("Funk", 888)); put ("presets/Bad.pbpreset", "<!DOCTYPE a><WALNUT/>"); put ("presets/Other.pbpreset", "<OTHER/>");
            const auto f = src.getChildFile (file); f.deleteFile(); { FileOutputStream o (f); z.writeToStream (o, nullptr); } return f;
        };
        auto got = p.install (pack ("a.fhpack", "1.0.0", "fh-walnut", "0.2.0"));
        r.check (got.ok && got.needs.isEmpty() && p.packs().size() == 1 && (int) p.presets().size() == n + 2 && p.packFolder().getChildFile ("test-pack.fhpack").existsAsFile(), "Pack mit 2 gueltigen und 2 kaputten Presets hinzufuegen");
        int at = -1; for (int i = 0; i < (int) p.presets().size(); ++i) if (p.presets()[(size_t) i].pack == "test-pack" && p.presets()[(size_t) i].name == "Copper Wire") at = i;
        p.loadPreset (at); r.check (std::abs (p.value (wn::cut) - 777) < 1 && p.currentPreset() == at, "Pack-Preset laden, obwohl ein Werks-Preset genauso heisst");
        MemoryBlock m; p.getStateInformation (m); Processor q; q.setStateInformation (m.getData(), (int) m.getSize()); r.check (q.currentPreset() == at && ! q.presetModified(), "Projekt findet das Pack-Preset wieder");
        got = p.install (pack ("b.fhpack", "1.1.0", "fh-walnut", "99.0 (Fassung mit anderer Dateigroesse)")); r.check (got.ok && got.needs.startsWith ("99.0") && p.packs().size() == 1 && p.packs()[0].version == "1.1.0", "neuere Fassung ersetzt die alte, zu neues Pack wird gemeldet");
        r.check (! p.install (pack ("c.fhpack", "1.0.0", "fh-oszillo", "1.0")).ok && ! p.install (src.getChildFile ("fehlt.fhpack")).ok, "fremdes Pack und fehlende Datei werden abgelehnt");
        r.check (q.rescan() && ! q.rescan(), "andere Instanz sieht das neue Pack");
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); auto& root = static_cast<wn::Editor*> (ed.get())->root; root.showBrowser (true); auto& b = root.browser;
        r.check (b.tabs().size() == 3 && ! b.cell (at).isEmpty() && b.cell (0).isEmpty(), "Preset-Liste oeffnet den Reiter des geladenen Presets");
        const auto first = b.tabs()[0].at.getCentre(); b.mouseDown (mouse (b, first, first)); r.check (b.cell (at).isEmpty() && ! b.cell (0).isEmpty(), "Klick auf den Reiter Werk");
        bool fits = true; for (int i = 0; i < 104; ++i) fits = fits && b.getLocalBounds().toFloat().contains (b.cell (i)); r.check (fits, "alle Werks-Presets passen in die Liste");
        p.removePack ("test-pack"); root.pollNow(); r.check (p.packs().empty() && (int) p.presets().size() == n && b.tabs().size() == 2, "Pack entfernen");
        p.editorBeingDeleted (ed.get()); src.deleteRecursively();
    }

    //--- Bedienung ---
    {
        init (p); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); auto& root = static_cast<wn::Editor*> (ed.get())->root;
        const auto find = [&] (int param) -> wn::Item* { for (auto* c : root.items) { if (auto* k = dynamic_cast<wn::Knob*> (c); k && k->param == param) return k; if (auto* s = dynamic_cast<wn::Rocker*> (c); s && s->param == param) return s; if (auto* f = dynamic_cast<wn::Choice*> (c); f && f->param == param) return f; } return nullptr; };
        StringArray missing; for (int i = 0; i < wn::numParams; ++i) if (i != wn::modAmt && find (i) == nullptr) missing.add (wn::defs()[(size_t) i].id);
        r.check (missing.isEmpty(), "jeder Parameter hat ein Bedienelement " + missing.joinIntoString (", "));
        auto* k = find (wn::res); drag (*k, -100, k->getLocalBounds().getCentre().toFloat()); r.check (std::abs (p.value (wn::res) - 5) < 0.1f, "Regler 100 px hoch: Emphasis " + String (p.value (wn::res), 1));
        k->mouseDoubleClick (mouse (*k, { 30, 30 }, { 30, 30 }, 2)); r.check (std::abs (p.value (wn::res) - 1) < 0.01f, "Doppelklick setzt zurueck");
        auto* s = find (wn::s2); root.pollNow(); s->mouseDown (mouse (*s, { 5, 5 }, { 5, 5 })); r.check (p.value (wn::s2) > 0.5f, "Wippschalter Osc 2 an");
        auto* w = find (wn::o1r); const auto c = w->getLocalBounds().toFloat().getCentre().translated (0, 4); const auto at = c.getPointOnCircumference (38, static_cast<wn::Knob*> (w)->angleOf (0.2f)); w->mouseDown (mouse (*w, at, at)); w->mouseUp (mouse (*w, at, at)); r.check (p.value (wn::o1r) == 1.0f, "Klick auf 32' waehlt die Fusslage");
        for (auto* i : root.items) if (auto* keys = dynamic_cast<wn::Keys*> (i))
        {
            const Point<float> pt (keys->keyRect (12).getCentreX(), (float) keys->getHeight() - 10); keys->mouseDown (mouse (*keys, pt, pt)); r.check (p.keyboard.isNoteOn (1, 36) && keys->noteAt (keys->keyRect (13).getCentre()) == 37, "Klaviatur: Taste C2 spielt Note 36"); keys->mouseUp (mouse (*keys, pt, pt)); r.check (! p.keyboard.isNoteOn (1, 36), "und laesst wieder los");
        }
        root.showBrowser (true); const auto cell = root.browser.cell (30).getCentre(); root.browser.mouseDown (mouse (root.browser, cell, cell)); r.check (p.currentPreset() == 30, "Preset-Liste: Klick laedt " + p.presetName());
        // Kein Bedienelement überdeckt ein anderes
        StringArray hit; for (int i = 0; i < root.items.size(); ++i) for (int j = 0; j < i; ++j) { const auto o = root.items[i]->getBounds().getIntersection (root.items[j]->getBounds()); if (o.getWidth() > 24 && o.getHeight() > 24) hit.add (root.items[i]->getBounds().toString() + " / " + root.items[j]->getBounds().toString()); }
        r.check (hit.isEmpty(), "Bedienelemente liegen frei " + hit.joinIntoString (", ")); p.editorBeingDeleted (ed.get());
    }
    dir.deleteRecursively(); return r.finish();
}
