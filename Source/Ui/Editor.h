#pragma once

#include "Look.h"
#include "../Processor.h"

namespace wn
{
    class Root;

    /** Bedienelement in Entwurfspixeln; wird 30-mal je Sekunde nach Änderungen gefragt. */
    struct Item : juce::Component, juce::SettableTooltipClient
    {
        explicit Item (Root& r);
        virtual void poll() {}
        Root& root; Processor& proc;
        bool hover = false;
        void mouseEnter (const juce::MouseEvent&) override  { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override   { hover = false; repaint(); }
    };

    struct Knob : Item
    {
        /** Mitte und Durchmesser; Auswahl-Parameter bekommen ihre Stellungen (Fußlage, Welle) um den Knopf. */
        Knob (Root&, int param, const juce::String& label, float cx, float cy, float diameter = 46);
        void paint (juce::Graphics&) override;
        void poll() override                                { const float v = proc.value (param); if (v != shown) { shown = v; repaint(); } }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        int param; juce::String name; float d, shown = -1e9f, start = 0, lastY = 0, wheelSum = 0; bool stepped, dragging = false;
        float angleOf (float norm) const;
    };

    struct Rocker : Item
    {
        Rocker (Root&, int param, const juce::String& label, juce::Colour, float cx, float cy, const juce::String& left = {}, const juce::String& right = {});
        void paint (juce::Graphics&) override;
        void poll() override                                { const bool v = proc.value (param) > 0.5f; if (v != shown) { shown = v; repaint(); } }
        void mouseDown (const juce::MouseEvent&) override;
        int param; juce::String name, left, right; juce::Colour colour; bool shown = false;
    };

    /** Feld mit Aufklappliste für seltene Einstellungen. */
    struct Choice : Item
    {
        Choice (Root&, int param, const juce::String& label, float x, float y, float w);
        void paint (juce::Graphics&) override;
        void poll() override                                { const float v = proc.value (param); if (v != shown) { shown = v; repaint(); } }
        void mouseDown (const juce::MouseEvent&) override;
        int param; juce::String name; float shown = -1;
    };

    struct Wheel : Item
    {
        Wheel (Root&, bool pitch, const juce::String& label, float x, float y);
        void paint (juce::Graphics&) override;
        void poll() override                                { const float v = get(); if (std::abs (v - shown) > 0.001f) { shown = v; repaint(); } }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        float get() const;
        void put (float);
        bool pitch; juce::String name; float shown = -1, start = 0;
    };

    struct Keys : Item
    {
        explicit Keys (Root& r) : Item (r) {}
        void paint (juce::Graphics&) override;
        void poll() override;
        void mouseDown (const juce::MouseEvent& e) override { play (e); }
        void mouseDrag (const juce::MouseEvent& e) override { play (e); }
        void mouseUp (const juce::MouseEvent&) override;
        ~Keys() override                                    { mouseOff(); }
        static constexpr int whites = 29;
        int first() const                                   { return 12 * (proc.octave + 1); }
        look::Rect keyRect (int offset) const;
        int noteAt (juce::Point<float>) const;
        void play (const juce::MouseEvent&);
        void mouseOff();
        int down = -1; juce::uint64 shown[2] { 1, 1 }; int shownFirst = -1;
    };

    struct Button : Item
    {
        Button (Root& r, const juce::String& t, std::function<void()> c) : Item (r), text (t), click (std::move (c)) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override   { held = true; click(); repaint(); }
        void mouseUp (const juce::MouseEvent&) override     { held = false; repaint(); }
        void poll() override                                { const bool now = on != nullptr && on(); if (now != shown) { shown = now; repaint(); } }
        juce::String text; std::function<void()> click; std::function<bool()> on;       // mit on: Taste mit Lämpchen
        bool held = false, shown = false;
    };

    /** Anzeige im Kopf: Preset oder der Wert, der gerade bewegt wird; beim Speichern ein Eingabefeld. */
    struct Display : Item
    {
        explicit Display (Root&);
        void paint (juce::Graphics&) override;
        void poll() override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void edit();
        void endEdit (bool save);
        juce::String state; juce::TextEditor input;
    };

    struct Meter : Item
    {
        explicit Meter (Root& r) : Item (r) {}
        void paint (juce::Graphics&) override;
        void poll() override;
        float needle = 0, shown = -1;
    };

    /** Alle Presets auf einen Blick, je Kategorie eine Spalte. */
    struct Browser : Item
    {
        explicit Browser (Root&);
        void resized() override;
        void visibilityChanged() override;
        void paint (juce::Graphics&) override;
        void poll() override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override   { over = overTab = -1; repaint(); }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        look::Rect cell (int preset) const;
        int at (juce::Point<float>) const;
        /** Reiter: Werk (id leer), je Pack einer, zuletzt die eigenen ("user"; ein Pack darf auch so heißen, daher pack). */
        struct Tab { juce::String id, text; bool pack; look::Rect at; };
        const std::vector<Tab>& tabs() const                { return tabList; }
        void showTab (const juce::String& id, bool pack);
        void refresh();
        int over = -1, overTab = -1, shown = -2, scroll = 0;
        static constexpr int rows = 12, columns = 10;
    private:
        struct Head { juce::String text; int column; };
        std::vector<Tab> tabList; std::vector<Head> heads; std::vector<juce::Point<int>> places;     // Spalte und Zeile je Preset, Spalte -1 = anderer Reiter
        int tab = 0, used = 0, ticks = 0;
        Button add, folder; std::unique_ptr<juce::FileChooser> chooser;
    };

    class Root : public juce::Component, private juce::Timer
    {
    public:
        explicit Root (Processor&);
        Processor& proc;
        static constexpr int width = look::width, height = look::height;
        /** Das Bedienfeld ist in eigenen Koordinaten angelegt und liegt so weit rechts unten im Gehäuse. */
        static constexpr int insetX = 20, insetY = 8;
        void paint (juce::Graphics&) override;
        bool keyPressed (const juce::KeyPress&) override;
        /** Kurz in der Anzeige zeigen, z.B. den bewegten Regler. */
        void say (const juce::String& what, const juce::String& value);
        juce::String sayName, sayValue; juce::uint32 sayEnd = 0;
        void showBrowser (bool);
        void install (const juce::StringArray& files);
        void menu (juce::Component& at, juce::PopupMenu, std::function<void (int)>);
        void pollNow()                                      { timerCallback(); }
        Browser browser; Display display;
        juce::OwnedArray<Item> items;
    private:
        void timerCallback() override;
        void paintBack (juce::Graphics&);
        juce::Image back; float backScale = 0; int language = -1;
        template <typename C, typename... A> C& make (A&&... a) { auto* c = new C (*this, std::forward<A> (a)...); items.add (c); addAndMakeVisible (c); return *c; }
    };

    struct Editor : juce::AudioProcessorEditor, juce::FileDragAndDropTarget
    {
        explicit Editor (Processor&);
        ~Editor() override;
        void resized() override;
        bool isInterestedInFileDrag (const juce::StringArray&) override;
        void filesDropped (const juce::StringArray& files, int, int) override { root.install (files); }
        void paint (juce::Graphics& g) override             { g.fillAll (juce::Colour (0xff1f0f07)); }
        struct Lnf; std::unique_ptr<Lnf> lnf;
        Processor& proc; Root root;
        std::unique_ptr<juce::TooltipWindow> tips;
    };
}
