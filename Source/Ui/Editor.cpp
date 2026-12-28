#include "Editor.h"

using juce::Colour; using juce::Graphics; using juce::String;

namespace wn
{
    using look::Rect; using look::Pt; using look::label; using look::cream; using look::faint; using look::amber;
    using J = juce::Justification;
    namespace { constexpr float sweep = juce::MathConstants<float>::pi * 0.8f; }       // Endanschläge links und rechts

    Item::Item (Root& r) : root (r), proc (r.proc)          { setRepaintsOnMouseActivity (false); }

    //==============================================================================
    Knob::Knob (Root& r, int p, const String& l, float cx, float cy, float dia)
        : Item (r), param (p), name (l), d (dia), stepped (defs()[(size_t) p].kind == Kind::choice)
    {
        const float half = d * 0.5f + (stepped ? 26.0f : 17.0f);
        setBounds (Rect (2 * half, 2 * half + 8).withCentre ({ cx, cy - 4 }).toNearestInt());
        setTooltip (name);
    }
    float Knob::angleOf (float n) const                     { return stepped ? (n - 0.5f) * 1.25f * juce::MathConstants<float>::pi : (2 * n - 1) * sweep; }

    void Knob::paint (Graphics& g)
    {
        const Pt c ((float) getWidth() * 0.5f, (float) getHeight() * 0.5f + 4);
        const auto& def = defs()[(size_t) param]; const float r = d * 0.5f;
        if (stepped)
        {
            const int n = def.choices.size(), now = juce::roundToInt (proc.value (param));
            for (int i = 0; i < n; ++i)
            {
                const float a = angleOf ((float) i / (float) (n - 1));
                const auto col = i == now ? look::amber : cream.withAlpha (0.8f);
                g.setColour (col.withAlpha (0.6f)); g.drawLine ({ c.getPointOnCircumference (r + 2, a), c.getPointOnCircumference (r + 5, a) }, 1.2f);
                const auto q = c.getPointOnCircumference (r + 15, a);
                if (param == o1w || param == o2w || param == o3w) look::waveIcon (g, i, param == o3w, q, 13, 8, col);
                else { g.setFont (look::font (11)); g.setColour (col); g.drawText (def.choices[i], Rect (26, 14).withCentre (q), J::centred, false); }
            }
        }
        else
        {
            const bool centred = def.lo < 0 && def.lo == -def.hi;
            for (int i = 0; i <= 10; ++i)
            {
                const float a = angleOf ((float) i * 0.1f); const bool major = i % 2 == 0;
                g.setColour (cream.withAlpha (major ? 0.85f : 0.5f)); g.drawLine ({ c.getPointOnCircumference (r + 2.5f, a), c.getPointOnCircumference (r + (major ? 6.0f : 5.0f), a) }, 1.1f);
                if (major && (d > 40 || i % 10 == 0 || (centred && i == 5)))
                {
                    g.setFont (look::font (8.5f, 0, false)); g.setColour (cream.withAlpha (0.75f));
                    const String t = centred ? (i == 0 ? "-" : i == 10 ? "+" : String()) : String (i);
                    g.drawText (t, Rect (16, 10).withCentre (c.getPointOnCircumference (r + 11.5f, a)), J::centred, false);
                }
            }
        }
        look::knob (g, c, d, angleOf (proc.param (param).getValue()), hover || dragging);
    }

    void Knob::mouseDown (const juce::MouseEvent& e)
    {
        dragging = true; start = proc.param (param).getValue(); lastY = e.position.y - e.position.x;
        proc.param (param).beginChangeGesture(); root.say (name, textOf (param, proc.value (param)));
    }
    void Knob::mouseDrag (const juce::MouseEvent& e)
    {
        const float now = e.position.y - e.position.x, step = (lastY - now) * (e.mods.isShiftDown() ? 0.0006f : stepped ? 0.007f : 0.005f); lastY = now;
        start = juce::jlimit (0.0f, 1.0f, start + step);
        auto& p = proc.param (param); p.setValueNotifyingHost (stepped ? p.convertTo0to1 (p.convertFrom0to1 (start)) : start);
        root.say (name, textOf (param, proc.value (param)));
    }
    void Knob::mouseUp (const juce::MouseEvent& e)
    {
        dragging = false; auto& p = proc.param (param);
        if (stepped && ! e.mouseWasDraggedSinceMouseDown() && e.getNumberOfClicks() < 2)
        {
            // Klick auf eine Stellung am Rand wählt sie direkt
            const Pt c ((float) getWidth() * 0.5f, (float) getHeight() * 0.5f + 4); const int n = defs()[(size_t) param].choices.size();
            if (c.getDistanceFrom (e.position) > d * 0.5f)
            {
                int best = 0; float dist = 1e9f;
                for (int i = 0; i < n; ++i) { const float q = c.getPointOnCircumference (d * 0.5f + 15, angleOf ((float) i / (float) (n - 1))).getDistanceFrom (e.position); if (q < dist) { dist = q; best = i; } }
                proc.set (param, (float) best); root.say (name, textOf (param, (float) best));
            }
        }
        p.endChangeGesture(); repaint();
    }
    void Knob::mouseDoubleClick (const juce::MouseEvent&)
    {
        if (stepped) return;
        proc.set (param, defs()[(size_t) param].def); root.say (name, textOf (param, proc.value (param)));
    }
    void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
    {
        auto& p = proc.param (param);
        const float dy = w.isReversed ? -w.deltaY : w.deltaY;
        p.beginChangeGesture();
        if (stepped)
        {
            wheelSum += dy;
            if (std::abs (wheelSum) > 0.12f || ! w.isSmooth) { const float n = (float) defs()[(size_t) param].choices.size() - 1; proc.set (param, juce::jlimit (0.0f, n, proc.value (param) + (dy > 0 ? 1.0f : -1.0f))); wheelSum = 0; }
        }
        else p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p.getValue() + dy * (e.mods.isShiftDown() ? 0.02f : 0.12f)));
        p.endChangeGesture();
        root.say (name, textOf (param, proc.value (param)));
    }

    //==============================================================================
    Rocker::Rocker (Root& r, int p, const String& l, Colour c, float cx, float cy, const String& lt, const String& rt)
        : Item (r), param (p), name (l), left (lt), right (rt), colour (c)
    {
        setBounds (Rect (76, 32).withCentre ({ cx, cy - 5 }).toNearestInt()); setTooltip (name);
    }
    void Rocker::paint (Graphics& g)
    {
        const Pt c ((float) getWidth() * 0.5f, (float) getHeight() * 0.5f + 5);
        look::rocker (g, Rect (32, 14).withCentre (c), colour, shown, hover);
        g.setFont (look::font (8.5f, 0, false)); g.setColour (cream.withAlpha (0.75f));
        if (left.isNotEmpty())  g.drawFittedText (look::upper (T (left)), Rect (0, c.y - 6, c.x - 19, 12).toNearestInt(), J::centredRight, 1, 0.8f);
        if (right.isNotEmpty()) g.drawFittedText (look::upper (T (right)), Rect (c.x + 19, c.y - 6, c.x - 19, 12).toNearestInt(), J::centredLeft, 1, 0.8f);
    }
    void Rocker::mouseDown (const juce::MouseEvent&)
    {
        auto& p = proc.param (param);
        p.beginChangeGesture(); proc.set (param, shown ? 0.0f : 1.0f); p.endChangeGesture(); poll();
        root.say (name, left.isNotEmpty() ? T (shown ? right : left) : T (shown ? "On" : "Off"));
    }

    //==============================================================================
    Choice::Choice (Root& r, int p, const String& l, float x, float y, float w) : Item (r), param (p), name (l)
    { setBounds (Rect (x, y, w, 29).toNearestInt()); setTooltip (name); }
    void Choice::paint (Graphics& g)
    {
        const Rect b (0, 11, (float) getWidth(), 17);
        g.setFont (look::font (8.5f, 0.06f)); g.setColour (cream.withAlpha (0.85f)); g.drawText (look::upper (T (name)), Rect (0, 0, (float) getWidth(), 11), J::centredLeft, false);
        look::field (g, b, hover);
        g.setFont (look::font (11, 0, false)); g.setColour (amber);
        g.drawFittedText (T (textOf (param, proc.value (param))), b.withTrimmedLeft (5).withTrimmedRight (12).toNearestInt(), J::centredLeft, 1, 0.75f);
        juce::Path a; const Pt c (b.getRight() - 7.5f, b.getCentreY()); a.addTriangle (c.x - 3, c.y - 1.5f, c.x + 3, c.y - 1.5f, c.x, c.y + 2.5f); g.setColour (faint); g.fillPath (a);
    }
    void Choice::mouseDown (const juce::MouseEvent&)
    {
        const auto& d = defs()[(size_t) param]; juce::PopupMenu m; const int now = juce::roundToInt (proc.value (param));
        for (int i = (int) d.lo; i <= (int) d.hi; ++i) m.addItem (i + 1, T (textOf (param, (float) i)), true, i == now);
        root.menu (*this, m, [this] (int r) { auto& p = proc.param (param); p.beginChangeGesture(); proc.set (param, (float) (r - 1)); p.endChangeGesture(); });
    }

    //==============================================================================
    Wheel::Wheel (Root& r, bool isPitch, const String& l, float x, float y) : Item (r), pitch (isPitch), name (l) { setBounds (Rect (x, y, 36, 148).toNearestInt()); setTooltip (name); }
    float Wheel::get() const                                { return pitch ? proc.wheelBend.load() : proc.param (modAmt).getValue(); }
    void Wheel::put (float v)
    {
        v = juce::jlimit (0.0f, 1.0f, v);
        if (pitch) { proc.wheelBend = v; proc.bendMoved = true; root.say (name, String ((v - 0.5f) * 2 * std::round (proc.value (bend)), 2) + " st"); }
        else { proc.param (modAmt).setValueNotifyingHost (v); root.say (name, textOf (modAmt, proc.value (modAmt))); }
        poll();
    }
    void Wheel::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (r.reduced (0, 0.5f), 5);
        g.setColour (Colour (0xff050505)); g.fillRoundedRectangle (r.reduced (1), 5);
        r = r.reduced (5, 6);
        juce::ColourGradient q (Colour (0xff0a0a0a), 0, r.getY(), Colour (0xff0a0a0a), 0, r.getBottom(), false); q.addColour (0.35, Colour (0xff4b4844)); q.addColour (0.5, Colour (0xff57534e)); q.addColour (0.7, Colour (0xff2c2a28));
        g.setGradientFill (q); g.fillRect (r);
        // Rillen wandern mit der Drehung, zum Rand hin perspektivisch enger
        const float turn = (get() - 0.5f) * 1.5f, h = r.getHeight() * 0.5f;
        for (int i = -22; i <= 22; ++i)
        {
            const float a = (float) i * 0.11f - turn; if (std::abs (a) > 1.45f) continue;
            const float y = r.getCentreY() + h * std::sin (a);
            g.setColour (juce::Colours::black.withAlpha (0.55f * std::cos (a))); g.fillRect (r.getX(), y, r.getWidth(), 1.2f);
            g.setColour (juce::Colours::white.withAlpha (0.13f * std::cos (a))); g.fillRect (r.getX(), y + 1.2f, r.getWidth(), 0.8f);
        }
        const float y = r.getCentreY() - h * std::sin (turn);
        g.setColour (hover ? juce::Colours::white : cream); g.fillRect (r.getX() + 1, y - 1.5f, r.getWidth() - 2, 3.0f);
    }
    void Wheel::mouseDown (const juce::MouseEvent&)         { start = get(); if (! pitch) proc.param (modAmt).beginChangeGesture(); }
    void Wheel::mouseDrag (const juce::MouseEvent& e)       { put (start - (float) e.getDistanceFromDragStartY() / 110.0f); }
    void Wheel::mouseUp (const juce::MouseEvent&)           { if (pitch) put (0.5f); else proc.param (modAmt).endChangeGesture(); }

    //==============================================================================
    static bool isBlack (int offset)                        { const int k = offset % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
    static int whiteIndex (int offset)                      { static const int w[] { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; return offset / 12 * 7 + w[offset % 12]; }
    Rect Keys::keyRect (int o) const
    {
        const float w = (float) getWidth() / whites, h = (float) getHeight();
        if (! isBlack (o)) return { w * (float) whiteIndex (o), 0, w, h };
        const float shift = o % 12 == 1 || o % 12 == 6 ? -0.08f : o % 12 == 3 || o % 12 == 10 ? 0.08f : 0.0f;
        return { w * ((float) whiteIndex (o) + 1 + shift) - w * 0.29f, 0, w * 0.58f, h * 0.63f };
    }
    int Keys::noteAt (Pt p) const
    {
        for (bool black : { true, false })
            for (int o = 0; o <= 48; ++o) if (isBlack (o) == black && keyRect (o).contains (p)) return first() + o;
        return -1;
    }
    void Keys::play (const juce::MouseEvent& e)
    {
        const int n = noteAt (e.position); if (n == down) return;
        const int old = down; down = n;
        if (n >= 0) proc.keyboard.noteOn (1, n, juce::jlimit (0.2f, 1.0f, 0.35f + 0.65f * e.position.y / keyRect (n - first()).getHeight()));
        if (old >= 0) proc.keyboard.noteOff (1, old, 0);
        poll();
    }
    void Keys::mouseOff()                                   { if (down >= 0) proc.keyboard.noteOff (1, down, 0); down = -1; }
    void Keys::mouseUp (const juce::MouseEvent&)            { mouseOff(); poll(); }
    void Keys::poll()
    {
        juce::uint64 now[2] {};
        for (int n = 0; n < 128; ++n) if (proc.keyboard.isNoteOnForChannels (0xffff, n)) now[n / 64] |= (juce::uint64) 1 << (n % 64);
        if (now[0] != shown[0] || now[1] != shown[1] || first() != shownFirst) { shown[0] = now[0]; shown[1] = now[1]; shownFirst = first(); repaint(); }
    }
    void Keys::paint (Graphics& g)
    {
        g.fillAll (Colour (0xff050403));
        for (int o = 0; o <= 48; ++o)
        {
            if (isBlack (o)) continue;
            const bool on = proc.keyboard.isNoteOnForChannels (0xffff, first() + o);
            const auto r = keyRect (o).reduced (0.7f, 0).withTrimmedBottom (on ? 1.0f : 4.0f);
            juce::ColourGradient q (Colour (on ? 0xffcfc4ab : 0xffd9d0bd), 0, 0, Colour (on ? 0xffe5dac2 : 0xfff6f0e2), 0, r.getBottom(), false); q.addColour (0.12, Colour (on ? 0xffd9ceb5 : 0xffeee7d7));
            g.setGradientFill (q); g.fillRoundedRectangle (r.withTop (-4), 2.5f);
            g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillRect (r.getX(), 0.0f, 1.0f, r.getBottom() - 3);
            if (! on) { g.setColour (Colour (0xffa89c84)); g.fillRoundedRectangle (r.getX(), r.getBottom() - 1.5f, r.getWidth(), 3.5f, 1.5f); }
            if (o % 12 == 0) { g.setFont (look::font (10, 0, false)); g.setColour (Colour (0xff8d8069)); g.drawText ("C" + String ((first() + o) / 12 - 1), r.withTop (r.getBottom() - 20).withHeight (14), J::centred, false); }
        }
        for (int o = 0; o <= 48; ++o)
        {
            if (! isBlack (o)) continue;
            const bool on = proc.keyboard.isNoteOnForChannels (0xffff, first() + o); const auto r = keyRect (o);
            g.setColour (juce::Colours::black.withAlpha (on ? 0.25f : 0.4f)); g.fillRoundedRectangle (r.translated (on ? 1.0f : 2.5f, on ? 1.0f : 3.0f).withTop (-4), 2.5f);
            g.setColour (Colour (0xff0b0a09)); g.fillRoundedRectangle (r.withTop (-4), 2.5f);
            const auto top = r.reduced (2.6f, 0).withTrimmedBottom (on ? 5.0f : 9.0f);
            juce::ColourGradient q (Colour (0xff211f1d), 0, 0, Colour (on ? 0xff2b2926 : 0xff3f3b37), 0, top.getBottom(), false); g.setGradientFill (q); g.fillRoundedRectangle (top.withTop (-4), 2);
            g.setColour (juce::Colours::white.withAlpha (0.16f)); g.fillRect (top.getX() + 1, top.getBottom() - 1.2f, top.getWidth() - 2, 1.0f);
        }
        juce::ColourGradient s (juce::Colours::black.withAlpha (0.55f), 0, 0, juce::Colours::transparentBlack, 0, 14, false); g.setGradientFill (s); g.fillRect (0, 0, getWidth(), 14);
    }

    //==============================================================================
    void Button::paint (Graphics& g)
    {
        const bool lit = on != nullptr && on(); auto r = getLocalBounds().toFloat().reduced (3); look::button (g, r, held || lit, hover);
        if (held || lit) r.translate (0, 0.8f);
        const Colour ink = hover || lit ? juce::Colours::white : cream;
        if (text == "<" || text == ">")
        {
            const float s = text == "<" ? -1.0f : 1.0f; const auto c = r.getCentre().translated (0, -0.5f); juce::Path p;
            p.addTriangle (c.x - 3 * s, c.y - 5, c.x - 3 * s, c.y + 5, c.x + 4 * s, c.y);
            g.setColour (ink); g.fillPath (p); g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved));
        }
        else if (on != nullptr) { label (g, T (text), r.withTrimmedBottom (1), 11.5f, ink); look::lamp (g, Rect (18, 2.2f).withCentre ({ r.getCentreX(), r.getBottom() - 5.5f }), lit); }
        else label (g, T (text), r.withTrimmedBottom (1), 11.5f, ink);
    }

    //==============================================================================
    Display::Display (Root& r) : Item (r)
    {
        addChildComponent (input);
        input.setFont (look::font (17)); input.setJustification (J::centredLeft); input.setSelectAllWhenFocused (true); input.setInputRestrictions (40);
        for (auto [id, c] : std::initializer_list<std::pair<int, Colour>> { { juce::TextEditor::backgroundColourId, Colour (0xff120c05) }, { juce::TextEditor::textColourId, amber }, { juce::TextEditor::outlineColourId, Colour (0xff120c05) },
             { juce::TextEditor::focusedOutlineColourId, amber.withAlpha (0.6f) }, { juce::TextEditor::highlightColourId, amber.withAlpha (0.35f) }, { juce::TextEditor::highlightedTextColourId, juce::Colours::white }, { juce::CaretComponent::caretColourId, amber } }) input.setColour (id, c);
        input.onReturnKey = [this] { endEdit (true); }; input.onEscapeKey = [this] { endEdit (false); }; input.onFocusLost = [this] { endEdit (false); };
    }
    void Display::resized()                                 { input.setBounds (getLocalBounds().reduced (7, 5)); }
    void Display::edit()
    {
        const int i = proc.currentPreset(); const bool own = i >= 0 && proc.presets()[(size_t) i].user();
        input.setText (own || i < 0 ? proc.presetName() : proc.presetName() + " 2", false); input.setVisible (true); input.grabKeyboardFocus();
    }
    void Display::endEdit (bool save)
    {
        if (! input.isVisible()) return;
        input.setVisible (false); const auto name = input.getText().trim();
        if (save && name.isNotEmpty()) root.say (proc.savePreset (name) ? T ("Saved") : T ("Could not save"), name);
        repaint();
    }
    void Display::poll()
    {
        const bool talk = juce::Time::getMillisecondCounter() < root.sayEnd;
        const auto now = talk ? root.sayName + "\n" + root.sayValue : proc.presetName() + "\r" + proc.presetCategory() + (proc.presetModified() ? "*" : "");
        if (now != state) { state = now; repaint(); }
    }
    void Display::mouseDown (const juce::MouseEvent&)       { if (! input.isVisible()) root.showBrowser (! root.browser.isVisible()); }
    void Display::paint (Graphics& g)
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (r.translated (0, 0.8f), 5);
        g.setColour (Colour (0xff060403)); g.fillRoundedRectangle (r.reduced (0.5f), 5);
        juce::ColourGradient q (Colour (0xff2a1a08), r.getCentreX(), r.getCentreY(), Colour (0xff120a04), r.getX(), r.getY(), true); g.setGradientFill (q); g.fillRoundedRectangle (r.reduced (2), 4);
        const auto in = r.reduced (12, 3);
        const bool talk = state.containsChar ('\n'); const char cut2 = talk ? '\n' : '\r';
        const auto a = state.upToFirstOccurrenceOf (String::charToString ((juce::juce_wchar) cut2), false, false), b = state.fromFirstOccurrenceOf (String::charToString ((juce::juce_wchar) cut2), false, false);
        const auto big = talk ? b : a + (b.endsWithChar ('*') ? " *" : ""), small = talk ? T (a) : T (b.trimCharactersAtEnd ("*"));
        g.setFont (look::font (18)); g.setColour (amber.withAlpha (0.25f)); g.drawText (big, in.translated (0, 0.7f).expanded (0.7f, 0), J::centredLeft, true);
        g.setColour (amber); g.drawText (big, in, J::centredLeft, true);
        g.setFont (look::font (11, 0.08f, false)); g.setColour (amber.withAlpha (0.65f)); g.drawText (look::upper (small), in, J::centredRight, true);
        juce::ColourGradient s (juce::Colours::white.withAlpha (0.09f), 0, r.getY(), juce::Colours::transparentWhite, 0, r.getCentreY(), false); g.setGradientFill (s); g.fillRoundedRectangle (r.reduced (2).withHeight (r.getHeight() * 0.45f), 4);
    }

    //==============================================================================
    void Meter::poll()
    {
        const float db = juce::Decibels::gainToDecibels (proc.engine.peak.exchange (0), -60.0f), to = juce::jlimit (0.0f, 1.0f, (db + 30) / 33);
        needle += (to - needle) * (to > needle ? 0.45f : 0.16f);
        if (std::abs (needle - shown) > 0.003f) { shown = needle; repaint(); }
    }
    void Meter::paint (Graphics& g)
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (Colour (0xff050403)); g.fillRoundedRectangle (r, 4);
        const auto f = r.reduced (2); juce::ColourGradient q (Colour (0xfffbe9b8), f.getCentreX(), f.getBottom(), Colour (0xffd9b56a), f.getX(), f.getY(), true); g.setGradientFill (q); g.fillRoundedRectangle (f, 3);
        juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (f.toNearestInt());
        const Pt c (f.getCentreX(), f.getBottom() + 26); const float R = 54; const auto ang = [] (float n) { return (n - 0.5f) * 1.35f; };
        juce::Path arc; arc.addCentredArc (c.x, c.y, R, R, 0, ang (0), ang (0.909f), true); g.setColour (Colour (0xff33261a)); g.strokePath (arc, juce::PathStrokeType (1.2f));
        juce::Path hot; hot.addCentredArc (c.x, c.y, R, R, 0, ang (0.909f), ang (1), true); g.setColour (Colour (0xffc2321f)); g.strokePath (hot, juce::PathStrokeType (3));
        for (int i = 0; i <= 10; ++i) { const float a = ang ((float) i / 11); g.setColour (Colour (0xff33261a)); g.drawLine ({ c.getPointOnCircumference (R, a), c.getPointOnCircumference (R + (i % 5 == 0 ? 6.0f : 3.5f), a) }, 1); }
        g.setFont (look::font (9)); g.setColour (Colour (0xff33261a)); g.drawText ("dB", f.withTrimmedLeft (6).withTrimmedBottom (3), J::bottomLeft, false);
        g.setColour (Colour (0xff1a120b)); g.drawLine ({ c, c.getPointOnCircumference (R + 4, ang (needle)) }, 1.4f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), 0, f.getY(), juce::Colours::transparentWhite, 0, f.getCentreY(), false)); g.fillRect (f);
    }

    //==============================================================================
    Browser::Browser (Root& r) : Item (r),
        add (r, "Add pack", [this]
        {
            chooser = std::make_unique<juce::FileChooser> (T ("Add preset pack"), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.fhpack;*.zip;*.pbpreset");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                [safe = juce::Component::SafePointer<Root> (&root)] (const juce::FileChooser& c) { juce::StringArray f; for (auto& x : c.getResults()) f.add (x.getFullPathName()); if (safe != nullptr) safe->install (f); });
        }),
        folder (r, "Folder", [this] { proc.packFolder().createDirectory(); proc.userFolder().startAsProcess(); })
    {
        add.setTooltip ("Drop a .fhpack file onto the window, or choose one here"); folder.setTooltip ("Opens the folder with your presets and packs");
        addAndMakeVisible (add); addAndMakeVisible (folder);
    }
    void Browser::resized()
    {
        folder.setBounds (getWidth() - 94, 3, 86, 32); add.setBounds (getWidth() - 184, 3, 92, 32); refresh();
    }
    void Browser::visibilityChanged()
    {
        if (! isVisible()) return;
        proc.rescan(); refresh();
        if (const int i = proc.currentPreset(); i >= 0) { const auto& p = proc.presets()[(size_t) i]; showTab (p.user() ? "user" : p.pack, p.pack.isNotEmpty()); }
    }

    /** Reiter und Plätze neu verteilen: je Kategorie eine Spalte, volle Spalten laufen in der nächsten weiter. */
    void Browser::refresh()
    {
        const auto old = tab < (int) tabList.size() ? tabList[(size_t) tab] : Tab { {}, {}, false, {} };
        tabList.clear(); tabList.push_back ({ {}, "Factory", false, {} });
        for (auto& p : proc.packs()) tabList.push_back ({ p.id, p.name, true, {} });
        tabList.push_back ({ "user", "User", false, {} });
        float need = 0; std::vector<float> w;
        for (auto& t : tabList) { w.push_back (juce::GlyphArrangement::getStringWidth (look::font (12, 0.06f), look::upper (t.pack ? t.text : T (t.text))) + 26); need += w.back(); }
        const float room = (float) getWidth() - 200, shrink = juce::jmin (1.0f, room / need); float x = 8; tab = 0;
        for (size_t i = 0; i < tabList.size(); ++i)
        {
            auto& t = tabList[i]; t.at = { x, 4, w[i] * shrink, 30 }; x += w[i] * shrink;
            if (t.id == old.id && t.pack == old.pack) tab = (int) i;
        }

        const auto& b = proc.presets(); const auto& now = tabList[(size_t) tab]; places.assign (b.size(), { -1, 0 }); heads.clear(); used = 0;
        const bool own = now.id == "user" && ! now.pack; const juce::StringArray groups = own ? juce::StringArray ("User") : categories();
        for (auto& group : groups)
        {
            int row = 0;
            for (size_t i = 0; i < b.size(); ++i)
            {
                if (b[i].category != group || b[i].user() != own || (! own && b[i].pack != now.id)) continue;
                if (row == 0) heads.push_back ({ group, used });
                places[i] = { used + row / rows, row % rows }; ++row;
            }
            used += (row + rows - 1) / rows;
        }
        scroll = juce::jlimit (0, juce::jmax (0, used - columns), scroll); repaint();
    }
    void Browser::showTab (const String& id, bool pack)
    {
        for (int i = 0; i < (int) tabList.size(); ++i) if (tabList[(size_t) i].id == id && tabList[(size_t) i].pack == pack && i != tab) { tab = i; scroll = 0; refresh(); return; }
    }

    Rect Browser::cell (int i) const
    {
        if (i < 0 || i >= (int) places.size() || places[(size_t) i].x < scroll || places[(size_t) i].x >= scroll + columns) return {};
        const auto p = places[(size_t) i]; const float w = ((float) getWidth() - 16) / columns, h = ((float) getHeight() - 76) / rows;
        return { 8 + w * (float) (p.x - scroll), 70 + h * (float) p.y, w, h };
    }
    int Browser::at (Pt p) const                            { for (int i = 0; i < (int) places.size(); ++i) if (cell (i).contains (p)) return i; return -1; }
    void Browser::poll()
    {
        // Neue Dateien im Ordner erscheinen ohne Neustart, geprüft wird einmal je Sekunde
        if (++ticks % 30 == 0) proc.rescan();
        if (proc.presets().size() != places.size() || proc.packs().size() + 2 != tabList.size()) refresh();
        if (const int now = proc.currentPreset(); now != shown) { shown = now; repaint(); }
    }
    void Browser::mouseMove (const juce::MouseEvent& e)
    {
        int t = -1; for (int i = 0; i < (int) tabList.size(); ++i) if (tabList[(size_t) i].at.contains (e.position)) t = i;
        if (const int o = at (e.position); o != over || t != overTab) { over = o; overTab = t; repaint(); }
    }
    void Browser::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
    {
        scroll = juce::jlimit (0, juce::jmax (0, used - columns), scroll + (w.deltaY < 0 ? 1 : -1)); repaint();
    }
    void Browser::mouseDown (const juce::MouseEvent& e)
    {
        for (auto& t : tabList) if (t.at.contains (e.position))
        {
            const auto hit = t; showTab (hit.id, hit.pack);
            if (e.mods.isPopupMenu() && hit.pack)
            {
                juce::PopupMenu m; m.addItem (1, T ("Move to recycle bin"));
                root.menu (*this, m, [this, hit] (int) { if (proc.removePack (hit.id)) root.say (T ("Removed"), hit.text); refresh(); });
            }
            return;
        }
        const int i = at (e.position); if (i < 0) return;
        if (e.mods.isPopupMenu() && proc.presets()[(size_t) i].user())
        {
            juce::PopupMenu m; m.addItem (1, T ("Move to recycle bin")); const auto name = proc.presets()[(size_t) i].name;
            root.menu (*this, m, [this, name] (int) { for (int k = 0; k < (int) proc.presets().size(); ++k) if (proc.presets()[(size_t) k].user() && proc.presets()[(size_t) k].name == name) { proc.deletePreset (k); break; } refresh(); });
            return;
        }
        proc.loadPreset (i); poll();
    }
    void Browser::paint (Graphics& g)
    {
        const auto r = getLocalBounds().toFloat(); g.setColour (Colour (0xff17130f)); g.fillRoundedRectangle (r, 3);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.withHeight (38), 3); g.setColour (cream.withAlpha (0.12f)); g.fillRect (0.0f, 38.0f, r.getWidth(), 1.0f);
        for (int i = 0; i < (int) tabList.size(); ++i)
        {
            const auto& t = tabList[(size_t) i]; const bool now = i == tab;
            label (g, t.pack ? t.text : T (t.text), t.at.reduced (4, 0), 12, now ? juce::Colours::white : i == overTab ? cream : cream.withAlpha (0.65f));
            if (now) { g.setColour (look::orange); g.fillRoundedRectangle (t.at.withTop (35).withHeight (3).reduced (10, 0), 1.5f); }
        }
        const float w = (r.getWidth() - 16) / columns;
        for (int c = 1; c < juce::jmin ((int) columns, used - scroll); ++c) { g.setColour (cream.withAlpha (0.09f)); g.fillRect (8 + w * (float) c - 0.5f, 48.0f, 1.0f, r.getHeight() - 58); }
        for (auto& h : heads) if (h.column >= scroll && h.column < scroll + columns) label (g, T (h.text), { 17 + w * (float) (h.column - scroll), 48, w - 12, 18 }, 12, look::orange, J::centredLeft);

        const auto& b = proc.presets();
        for (int i = 0; i < juce::jmin ((int) b.size(), (int) places.size()); ++i)
        {
            const auto q = cell (i); if (q.isEmpty()) continue;
            const bool now = i == shown;
            if (now || i == over) { g.setColour (now ? look::orange : cream.withAlpha (0.12f)); g.fillRoundedRectangle (q.reduced (3, 1), 3); }
            g.setFont (look::font (13, 0, now)); g.setColour (now ? juce::Colours::white : cream);
            g.drawFittedText (b[(size_t) i].name, q.withTrimmedLeft (9).withTrimmedRight (5).toNearestInt(), J::centredLeft, 1, 0.75f);
        }

        const auto& now = tabList[(size_t) tab]; const Rect side (17 + w * 7, 48, w * 3 - 24, 200); g.setFont (look::font (13, 0, false));
        if (now.pack && used <= 7)
            for (auto& p : proc.packs()) if (p.id == now.id)
            {
                g.setColour (cream); g.setFont (look::font (17)); g.drawText (p.name, side.withHeight (22), J::centredLeft, true);
                g.setColour (faint); g.setFont (look::font (12, 0, false)); g.drawText (p.author + (p.version.isNotEmpty() ? "  " + p.version : String()), side.withTrimmedTop (22).withHeight (18), J::centredLeft, true);
                g.setColour (cream.withAlpha (0.85f)); g.setFont (look::font (13, 0, false)); g.drawFittedText (p.description, side.withTrimmedTop (48).toNearestInt(), J::topLeft, 7, 1.0f);
            }
        if (used == 0) { g.setColour (faint); g.drawText (T ("Your saved sounds appear here."), Rect (17, 48, 400, 20), J::centredLeft, false); }
    }

    //==============================================================================
    Root::Root (Processor& p) : proc (p), browser (*this), display (*this)
    {
        setSize (width, height); setWantsKeyboardFocus (true);
        using look::orange; using look::blue; const auto ivory = look::white;

        // Kopf
        addAndMakeVisible (display); display.setBounds (421, 21, 378, 36);
        make<Button> ("<", [this] { proc.stepPreset (-1); }).setBounds (384, 20, 38, 38);
        make<Button> (">", [this] { proc.stepPreset (1); }).setBounds (798, 20, 38, 38);
        auto& all = make<Button> ("Presets", [this] { showBrowser (! browser.isVisible()); }); all.setBounds (836, 20, 94, 38); all.on = [this] { return browser.isVisible(); };
        make<Button> ("Save", [this] { display.edit(); }).setBounds (927, 20, 88, 38);
        make<Meter>().setBounds (1096, 19, 104, 40);

        // Controllers
        make<Knob> (tune, "Tune", 120.0f, 138.0f, 50.0f);
        make<Knob> (glide, "Glide", 74.0f, 252.0f);
        make<Knob> (modMix, "Modulation mix", 164.0f, 252.0f);
        make<Knob> (lfoRate, "LFO rate", 74.0f, 366.0f);
        make<Choice> (modSrc, "Source", 122.0f, 310.0f, 80.0f);
        make<Choice> (lfoShape, "LFO shape", 122.0f, 343.0f, 80.0f);
        make<Choice> (lfoSync, "LFO sync", 122.0f, 376.0f, 80.0f);

        // Oszillatoren
        const int rangeP[] { o1r, o2r, o3r }, waveP[] { o1w, o2w, o3w };
        for (int i = 0; i < 3; ++i)
        {
            const float y = 138 + 114 * (float) i;
            make<Knob> (rangeP[i], "Range", 284.0f, y); make<Knob> (waveP[i], "Waveform", 478.0f, y);
        }
        make<Rocker> (oscMod, "Oscillator modulation", orange, 382.0f, 122.0f);
        make<Rocker> (o3k, "Osc 3 follows keyboard", orange, 382.0f, 164.0f);
        make<Knob> (o2t, "Tune", 382.0f, 252.0f); make<Knob> (o3t, "Tune", 382.0f, 366.0f);

        // Mischer
        make<Knob> (l1, "Osc 1", 582.0f, 138.0f, 44.0f); make<Knob> (l2, "Osc 2", 582.0f, 252.0f, 44.0f); make<Knob> (l3, "Osc 3", 582.0f, 366.0f, 44.0f);
        make<Knob> (load, "Feedback", 704.0f, 195.0f, 44.0f); make<Knob> (noise, "Noise", 704.0f, 309.0f, 44.0f);
        make<Rocker> (s1, "Osc 1", blue, 643.0f, 138.0f); make<Rocker> (loadOn, "Feedback", blue, 643.0f, 195.0f); make<Rocker> (s2, "Osc 2", blue, 643.0f, 252.0f);
        make<Rocker> (noiseOn, "Noise", blue, 643.0f, 309.0f); make<Rocker> (s3, "Osc 3", blue, 643.0f, 366.0f);
        make<Rocker> (noiseType, "Noise type", ivory, 704.0f, 374.0f, "White", "Pink");

        // Filter und Hüllkurven
        make<Rocker> (filMod, "Filter modulation", orange, 797.0f, 110.0f); make<Rocker> (key1, "Keyboard control 1", ivory, 797.0f, 146.0f); make<Rocker> (key2, "Keyboard control 2", ivory, 797.0f, 182.0f);
        const float mx[] { 874, 951, 1028 };
        make<Knob> (cut, "Cutoff frequency", mx[0], 138.0f); make<Knob> (res, "Emphasis", mx[1], 138.0f); make<Knob> (amt, "Amount of contour", mx[2], 138.0f);
        make<Knob> (velF, "Velocity", 797.0f, 256.0f, 34.0f); make<Knob> (fa, "Attack", mx[0], 252.0f); make<Knob> (fd, "Decay", mx[1], 252.0f); make<Knob> (wn::fs, "Sustain", mx[2], 252.0f);
        make<Knob> (velA, "Velocity", 797.0f, 370.0f, 34.0f); make<Knob> (aa, "Attack", mx[0], 366.0f); make<Knob> (ad, "Decay", mx[1], 366.0f); make<Knob> (as, "Sustain", mx[2], 366.0f);

        // Ausgang
        make<Knob> (vol, "Volume", 1140.0f, 138.0f, 56.0f);
        make<Knob> (drive, "Drive", 1106.0f, 252.0f, 36.0f); make<Knob> (wn::width, "Width", 1174.0f, 252.0f, 36.0f);
        make<Knob> (bass, "Bass", 1106.0f, 366.0f, 36.0f); make<Knob> (drift, "Drift", 1174.0f, 366.0f, 36.0f);

        // Linke Hand
        make<Wheel> (true, "Pitch", 44.0f, 474.0f); make<Wheel> (false, "Modulation", 88.0f, 474.0f);
        make<Button> ("<", [this] { proc.octave = juce::jmax (0, proc.octave - 1); }).setBounds (40, 651, 30, 30);
        make<Button> (">", [this] { proc.octave = juce::jmin (4, proc.octave + 1); }).setBounds (98, 651, 30, 30);
        make<Rocker> (glideOn, "Glide", orange, 176.0f, 492.0f); make<Rocker> (decay, "Decay", ivory, 176.0f, 528.0f);
        make<Choice> (trig, "Trigger", 138.0f, 542.0f, 78.0f); make<Choice> (prio, "Note priority", 138.0f, 576.0f, 78.0f);
        make<Choice> (phase, "Phase", 138.0f, 610.0f, 78.0f); make<Choice> (bend, "Bend range", 138.0f, 644.0f, 78.0f);
        make<Keys>().setBounds (232, 468, 972, 218);

        addChildComponent (browser); browser.setBounds (32, 66, 1176, 378);
        for (int i = 0; i < getNumChildComponents(); ++i) { auto* c = getChildComponent (i); c->setTopLeftPosition (c->getPosition().translated (insetX, insetY)); }
        startTimerHz (30);
    }

    void Root::say (const String& n, const String& v)       { sayName = n; sayValue = v; sayEnd = juce::Time::getMillisecondCounter() + 1600; display.poll(); }
    void Root::showBrowser (bool on)                        { browser.setVisible (on); if (on) browser.toFront (false); repaint(); }
    void Root::install (const juce::StringArray& files)
    {
        for (auto& f : files)
        {
            const auto got = proc.install (juce::File (f));
            if (! got.ok) { say (T ("Not a preset pack"), juce::File (f).getFileName()); continue; }
            showBrowser (true); browser.refresh(); browser.showTab (got.pack.isEmpty() ? "user" : got.pack, got.pack.isNotEmpty());
            if (got.needs.isNotEmpty()) say (T ("Needs a newer FH Walnut"), got.name + " (" + got.needs + ")"); else say (T ("Added"), got.name);
        }
    }
    void Root::menu (juce::Component& at, juce::PopupMenu m, std::function<void (int)> fn)
    {
        juce::Component::SafePointer<juce::Component> safe (&at);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (at).withStandardItemHeight (24), [safe, fn] (int r) { if (r > 0 && safe != nullptr) fn (r); });
    }
    void Root::timerCallback()
    {
        const int l = (int) pb::i18n::current();
        if (l != language) { language = l; backScale = 0; repaint(); for (auto* c : items) { c->repaint(); } browser.repaint(); display.state.clear(); }
        for (auto* c : items) c->poll();
        display.poll(); if (browser.isVisible()) browser.poll();
    }
    bool Root::keyPressed (const juce::KeyPress& k)
    {
        if (k == juce::KeyPress::escapeKey && browser.isVisible()) { showBrowser (false); return true; }
        return false;
    }

    /** Gehäuse und Beschriftung ändern sich nicht: einmal in der Auflösung des Bildschirms gezeichnet. */
    void Root::paint (Graphics& g)
    {
        const float s = juce::jlimit (0.5f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (s != backScale || back.isNull())
        {
            back = juce::Image (juce::Image::RGB, juce::roundToInt (width * s), juce::roundToInt (height * s), true); backScale = s;
            Graphics bg (back); bg.addTransform (juce::AffineTransform::scale (s)); paintBack (bg);
        }
        g.drawImage (back, getLocalBounds().toFloat());
        g.setFont (look::font (13)); g.setColour (amber); g.drawText ("C" + String (proc.octave), Rect (70 + insetX, 656 + insetY, 28, 20), J::centred, false);
    }

    void Root::paintBack (Graphics& g)
    {
        look::cabinet (g);
        g.addTransform (juce::AffineTransform::translation ((float) insetX, (float) insetY));

        // Kopfleiste
        look::panel (g, { 28, 14, 1184, 48 }); look::well (g, { 382, 18, 635, 41 }, 6);
        g.setFont (look::brand (27)); g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawText ("Walnut", Rect (46, 21, 160, 36), J::centredLeft, false);
        g.setColour (cream); g.drawText ("Walnut", Rect (46, 20, 160, 36), J::centredLeft, false);
        label (g, "Faderhaus", { 164, 23, 130, 14 }, 11, look::orange, J::centredLeft); label (g, T ("Analog bass synthesizer"), { 164, 38, 200, 14 }, 9.5f, faint, J::centredLeft);
        label (g, T ("Output"), { 1030, 32, 58, 14 }, 9.5f, faint, J::centredRight);

        // Hauptpanel
        look::panel (g, { 28, 64, 1184, 382 });
        const float edge[] { 28, 212, 534, 752, 1070, 1212 }; const char* titles[] { "Controllers", "Oscillator bank", "Mixer", "Modifiers", "Output" };
        for (int i = 0; i < 5; ++i)
        {
            if (i > 0) { g.setColour (cream.withAlpha (0.55f)); g.fillRect (edge[i] - 0.6f, 74.0f, 1.2f, 362.0f); }
            g.setFont (look::font (12.5f, 0.16f)); g.setColour (cream); g.drawText (look::upper (T (titles[i])), Rect (edge[i], 421, edge[i + 1] - edge[i], 16), J::centred, false);
        }
        const auto cap = [&] (const char* s, float cx, float cy, float px = 10.0f, float w = 96) { label (g, T (s), Rect (w, 13).withCentre ({ cx, cy }), px); };
        const float r1 = 92, r2 = 206, r3 = 320;
        cap ("Tune", 120, r1 - 2); cap ("Glide", 74, r2); cap ("Modulation mix", 164, r2, 10, 88); g.setFont (look::font (8.5f, 0, false)); g.setColour (cream.withAlpha (0.75f)); g.drawText (T ("Source"), Rect (128, 285, 36, 11), J::centredLeft, false); g.drawText (T ("Noise"), Rect (164, 285, 38, 11), J::centredRight, false);
        cap ("LFO rate", 74, r3);
        const char* osc[] { "Oscillator 1", "Oscillator 2", "Oscillator 3" };
        for (int i = 0; i < 3; ++i)
        {
            const float y = r1 - 5 + 114 * (float) i;
            cap ("Range", 284, y); cap ("Waveform", 478, y); if (i > 0) cap ("Tune", 382, y + 5);
            juce::Graphics::ScopedSaveState ss (g); g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, 224, 138 + 114 * (float) i));
            label (g, T (osc[i]), Rect (100, 12).withCentre ({ 224, 138 + 114 * (float) i }), 9.5f, look::orange);
        }
        cap ("Osc. modulation", 382, 105, 9.5f); cap ("Osc. 3 on keys", 382, 147, 9.5f);
        cap ("Osc 1", 582, r1 + 2); cap ("Osc 2", 582, r2 + 2); cap ("Osc 3", 582, r3 + 2); cap ("Feedback", 704, r1 + 59); cap ("Noise", 704, r2 + 59); cap ("On", 643, 120, 9);
        cap ("Filter mod", 797, 94, 9.5f, 74); cap ("Keyboard 1", 797, 130, 9.5f, 74); cap ("Keyboard 2", 797, 166, 9.5f, 74);
        cap ("Cutoff frequency", 874, r1, 10, 76); cap ("Emphasis", 951, r1, 10, 76); cap ("Amount of contour", 1028, r1, 10, 76);
        const char* env[] { "Filter contour", "Loudness contour" };
        for (int i = 0; i < 2; ++i)
        {
            const float y = r2 + 114 * (float) i; cap ("Velocity", 797, y + 14, 9.5f, 74); cap ("Attack", 874, y + 2); cap ("Decay", 951, y + 2); cap ("Sustain", 1028, y + 2);
            const auto t = look::upper (T (env[i])); const auto f = look::font (9.5f, 0.12f); const float w = juce::GlyphArrangement::getStringWidth (f, t) + 14, cx = 951, ly = y - 11;
            g.setColour (look::orange); g.setFont (f); g.drawText (t, Rect (w, 12).withCentre ({ cx, ly }), J::centred, false);
            g.setColour (cream.withAlpha (0.45f)); g.fillRect (846.0f, ly, cx - w * 0.5f - 846, 1.0f); g.fillRect (cx + w * 0.5f, ly, 1056 - cx - w * 0.5f, 1.0f); g.fillRect (846.0f, ly, 1.0f, 6.0f); g.fillRect (1055.0f, ly, 1.0f, 6.0f);
        }
        cap ("Volume", 1140, r1 - 4); cap ("Drive", 1106, r2 + 8); cap ("Width", 1174, r2 + 8); cap ("Bass", 1106, r3 + 8); cap ("Drift", 1174, r3 + 8);

        // Spalt und Spielhilfen
        look::panel (g, { 28, 456, 1184, 236 }, false);
        cap ("Pitch", 62, 632, 9.5f, 44); cap ("Mod", 106, 632, 9.5f, 44); cap ("Glide", 176, 475, 9.5f, 78); cap ("Decay", 176, 511, 9.5f, 78);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillRect (229, 464, 978, 225);
    }

    //==============================================================================
    struct Editor::Lnf : juce::LookAndFeel_V4
    {
        Lnf()
        {
            setColour (juce::PopupMenu::backgroundColourId, Colour (0xff1c1712)); setColour (juce::PopupMenu::textColourId, cream);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, look::orange); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        }
        juce::Font getPopupMenuFont() override                { return look::font (13.5f, 0, false); }
        juce::Rectangle<int> getTooltipBounds (const String& t, juce::Point<int> p, juce::Rectangle<int> area) override
        { return juce::Rectangle<int> (p.x + 12, p.y + 16, (int) juce::GlyphArrangement::getStringWidth (look::font (13, 0, false), T (t)) + 20, 24).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override
        { g.fillAll (Colour (0xff1c1712)); g.setColour (Colour (0xff5a4c3a)); g.drawRect (0, 0, w, h); g.setFont (look::font (13, 0, false)); g.setColour (cream); g.drawText (T (t), 0, 0, w, h, J::centred, true); }
    };

    Editor::Editor (Processor& p) : AudioProcessorEditor (p), lnf (std::make_unique<Lnf>()), proc (p), root (p)
    {
        setLookAndFeel (lnf.get()); setOpaque (true); addAndMakeVisible (root);
        tips = std::make_unique<juce::TooltipWindow> (this, 700); tips->setLookAndFeel (lnf.get());
        const int w = juce::jlimit (800, 2480, proc.uiWidth);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio ((double) Root::width / Root::height);
        getConstrainer()->setSizeLimits (800, juce::roundToInt (800.0 * Root::height / Root::width), 2480, 1440);
        setSize (w, juce::roundToInt ((double) w * Root::height / Root::width));
    }
    bool Editor::isInterestedInFileDrag (const juce::StringArray& files)
    {
        for (auto& f : files) if (juce::File (f).hasFileExtension ("fhpack;zip;pbpreset")) return true;
        return false;
    }
    Editor::~Editor()                                        { tips->setLookAndFeel (nullptr); tips.reset(); setLookAndFeel (nullptr); }
    void Editor::resized()
    {
        root.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) Root::width));
        proc.uiWidth = getWidth();
    }
}
