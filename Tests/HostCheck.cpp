// FH Walnut - Host-Prüfung: lädt die gebaute .vst3 über JUCEs VST3-Host (Busse, Noten in mehreren Raten und Blockgrößen,
// Zustand, Editor).   PbWalnutHostCheck.exe "<Pfad>\FH Walnut (test).vst3" [--entfernen]
#include <juce_audio_processors/juce_audio_processors.h>
#include "PbTest.h"
#include "Pump.h"
#include <atomic>
#include <cstdlib>
#include <thread>
using namespace juce;

/** Bricht ab, wenn der Test stehen bleibt: ein Hänger soll als Fehler enden, nicht ewig dauern. */
struct Watchdog
{
    std::atomic<int> alive { 0 };
    std::atomic<bool> stop { false };
    std::thread thread { [this]
    {
        for (int last = -1, quiet = 0; ! stop; Thread::sleep (100))
        {
            quiet = alive.load() == last ? quiet + 1 : 0;
            last = alive.load();
            if (quiet > 300)
            {
                std::printf ("  [FAIL] haengt seit 30 s in Durchlauf %d\n", last);
                std::fflush (stdout);
               #ifdef _WIN32
                TerminateProcess (GetCurrentProcess(), 3);      // normales Beenden würde an derselben Stelle hängen
               #endif
                std::_Exit (3);
            }
        }
    } };
    ~Watchdog()     { stop = true; thread.join(); }
};

/** Laden, spielen, Fenster zeichnen, entfernen - immer wieder. Beim letzten Entfernen gibt der Host die Datei frei. */
static void testRemoving (pbtest::Report& r, AudioPluginFormatManager& fm, const PluginDescription& d, int rounds)
{
    Watchdog dog;
    bool loaded = true;
    int unloaded = 0;
    for (int round = 0; round < rounds; ++round, ++dog.alive)
    {
        std::vector<std::unique_ptr<AudioPluginInstance>> all;
        for (int i = 0; i <= round % 3; ++i)
        {
            String err;
            all.push_back (fm.createPluginInstance (d, 48000.0, 512, err));
            if (all.back() == nullptr) { loaded = false; break; }
            all.back()->prepareToPlay (48000.0, 512);
        }
        if (! loaded) break;
        for (auto& p : all)
        {
            AudioBuffer<float> b (2, 512);
            MidiBuffer midi;
            midi.addEvent (MidiMessage::noteOn (1, 60, (uint8) 100), 0);
            for (int i = 0; i < 20; ++i) { p->processBlock (b, midi); midi.clear(); }
            if (round % 2 == 0)
            {
                std::unique_ptr<AudioProcessorEditor> ed (p->createEditorAndMakeActive());
                if (ed != nullptr)
                {
                    if (round % 4 == 0) { ed->addToDesktop (ComponentPeer::windowIsTemporary); ed->setVisible (true); }
                    pumpMessages (150);
                    ed->createComponentSnapshot (ed->getLocalBounds());
                    p->editorBeingDeleted (ed.get());
                }
            }
        }
        while (! all.empty()) { all.pop_back(); pumpMessages (20); }
        pumpMessages (120);
       #ifdef _WIN32
        unloaded += GetModuleHandleW (File (d.fileOrIdentifier).getFileName().toWideCharPointer()) == nullptr ? 1 : 0;
       #endif
    }
    r.check (loaded, String (rounds) + "-mal laden, spielen und entfernen, 1 bis 3 Instanzen, mit und ohne Fenster (Datei dabei " + String (unloaded) + "-mal entladen)");
}

int main (int argc, char** argv)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    ScopedJuceInitialiser_GUI gui;
    pbtest::Report r ("FH Walnut - Host-Pruefung (VST3)");
    if (argc < 2) return 2;
    AudioPluginFormatManager fm;
    fm.addFormat (std::make_unique<VST3PluginFormat>());
    OwnedArray<PluginDescription> found;
    VST3PluginFormat vst3;
    vst3.findAllTypesForFile (found, String::fromUTF8 (argv[1]));
    if (! r.check (found.size() == 1, "VST3 gefunden")) return r.finish();
    const auto& d = *found[0];
    if (argc > 2 && String (argv[2]) == "--entfernen")      // nur diese Prüfung, geht mit jedem Plugin
    {
        testRemoving (r, fm, d, 24);
        return r.finish();
    }
    r.check (d.name.startsWith ("FH Walnut") && d.manufacturerName == "Faderhaus" && d.isInstrument, d.name + " / " + d.manufacturerName + " / " + d.category);

    for (double rate : { 44100.0, 96000.0 })
        for (int bs : { 17, 256, 1024 })
        {
            String err;
            auto p = fm.createPluginInstance (d, rate, bs, err);
            if (! r.check (p != nullptr, "Instanz " + String (rate) + " / " + String (bs) + " " + err)) continue;
            r.check (p->acceptsMidi() && p->getTotalNumOutputChannels() == 2, "MIDI rein, Stereo raus");
            p->prepareToPlay (rate, bs);
            AudioBuffer<float> buf (2, bs); MidiBuffer midi; Random rnd (3);
            bool finite = true; float peak = 0;
            for (int i = 0; i < (int) (rate / bs); ++i)
            {
                midi.clear(); buf.clear();
                if (rnd.nextInt (10) == 0) midi.addEvent (MidiMessage::noteOn (1, 40 + rnd.nextInt (32), (uint8) 100), rnd.nextInt (bs));
                if (rnd.nextInt (12) == 0) midi.addEvent (MidiMessage::noteOff (1, 40 + rnd.nextInt (32)), rnd.nextInt (bs));
                p->processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) for (int k = 0; k < bs; ++k) { finite = finite && std::isfinite (buf.getSample (c, k)); peak = jmax (peak, std::abs (buf.getSample (c, k))); }
            }
            r.check (finite && peak > 0.01f && peak < 3.0f, "1 s Noten: Spitze " + String (peak, 2));
            p->releaseResources();
        }
    String err;
    auto p = fm.createPluginInstance (d, 48000.0, 512, err);
    p->prepareToPlay (48000.0, 512);
    r.check (p->getParameters().size() > 50, "Parameter: " + String (p->getParameters().size()));
    MemoryBlock state; p->getStateInformation (state); p->setStateInformation (state.getData(), (int) state.getSize());
    r.check (state.getSize() > 0, "Zustand " + String ((int) state.getSize()) + " Bytes");
    for (int i = 0; i < 3; ++i)
    {
        std::unique_ptr<AudioProcessorEditor> ed (p->createEditorIfNeeded());
        r.check (ed != nullptr && ed->getWidth() >= 640, "Editor oeffnen/schliessen #" + String (i + 1) + " " + (ed ? String (ed->getWidth()) + "x" + String (ed->getHeight()) : String()));
        if (ed != nullptr) p->editorBeingDeleted (ed.get());
    }
    p = nullptr;
    pumpMessages (200);
    testRemoving (r, fm, d, 24);
    return r.finish();
}
