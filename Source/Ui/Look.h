#pragma once

// FH Walnut - Aussehen: Nussbaumgehäuse, schwarzes Metallpanel, Drehknöpfe mit Alukappe, Wippschalter. Maße in Entwurfspixeln (1280 x 736).

#include <juce_gui_basics/juce_gui_basics.h>
#include "PbI18n.h"

namespace wn::look
{
    using juce::Colour; using juce::Graphics; using juce::String;
    using Rect = juce::Rectangle<float>; using Pt = juce::Point<float>;

    const Colour cream { 0xfff1e9d8 }, faint { 0xffa69f92 }, amber { 0xffffb347 }, orange { 0xffe2702b }, blue { 0xff3f7fb5 }, white { 0xffe9e4d8 };

    /** Gehäuse: Breite der Wangen, Höhe der oberen und der vorderen Leiste. */
    constexpr int width = 1280, height = 736, cheek = 48, rimTop = 22, rimFront = 36;

    juce::Font font (float px, float spacing = 0, bool bold = true);
    juce::Font brand (float px);
    /** Großbuchstaben auch für Umlaute. */
    String upper (const String&);
    void label (Graphics&, const String&, Rect, float px = 11, Colour = cream, juce::Justification = juce::Justification::centred);

    void cabinet (Graphics&);
    void panel (Graphics&, Rect, bool raised = true);
    void knob (Graphics&, Pt centre, float diameter, float angle, bool hover);
    void rocker (Graphics&, Rect, Colour, bool on, bool hover);
    void field (Graphics&, Rect, bool hover);
    /** Vertiefung, in der Tasten und Anzeige sitzen. */
    void well (Graphics&, Rect, float radius);
    void button (Graphics&, Rect, bool pressed, bool hover);
    void lamp (Graphics&, Rect, bool on);
    void waveIcon (Graphics&, int wave, bool third, Pt centre, float w, float h, Colour);
}
namespace wn { inline juce::String T (const juce::String& s) { return pb::tr (s); } }
