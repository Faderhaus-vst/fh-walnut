#include "Look.h"
#include "WalnutAssets.h"
#include <array>

namespace wn::look
{
    namespace
    {
        float smooth (float a, float b, float x)    { const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
        float hash (int x, int y)
        {
            auto h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u;
            return (float) ((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
        }
        float noise (float x, float y)
        {
            const int ix = (int) std::floor (x), iy = (int) std::floor (y); float fx = x - (float) ix, fy = y - (float) iy;
            fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
            const float a = hash (ix, iy), b = hash (ix + 1, iy), c = hash (ix, iy + 1), d = hash (ix + 1, iy + 1);
            return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
        }

        // Schriften und Bilder müssen weg sein, bevor JUCE sich abmeldet, sonst hängt Windows beim Entladen der DLL.
        struct Assets : juce::DeletedAtShutdown
        {
            juce::Typeface::Ptr semi, bold, name;
            juce::Image cheekLeft, cheekRight, railTop, railFront, knob;
            static Assets* current;

            /** Nussbaumbrett samt gerundeter Kanten. Die Maserung ist ein Schnitt durch Jahresringe um einen leicht schief liegenden Kern, daher die Fladern.
                w, h in Entwurfspixeln; heart = Lage des Kerns quer zur Faser; round = Kantenradius links, oben, rechts, unten. */
            static juce::Image makePlank (int w, int h, bool upright, float seed, float heart, std::array<float, 4> round)
            {
                constexpr int scale = 2;
                juce::Image img (juce::Image::RGB, w * scale, h * scale, false);
                juce::Image::BitmapData d (img, juce::Image::BitmapData::writeOnly);
                const Colour deep (0xff22120b), base (0xff56301d), pale (0xff80502f), glow (0xffbd8450);
                const float length = (float) (upright ? h : w);
                for (int py = 0; py < h * scale; ++py)
                    for (int px = 0; px < w * scale; ++px)
                    {
                        const float ex = ((float) px + 0.5f) / scale, ey = ((float) py + 0.5f) / scale;
                        const float x = (upright ? ey : ex), y = (upright ? ex : ey);
                        // Jahresringe: Abstand zum Kern, der entlang des Bretts mal näher, mal tiefer unter der Fläche liegt
                        const float sway = 13 * (noise (x * 0.006f + seed, 1.5f) - 0.5f) + 3.5f * (noise (x * 0.021f + seed, y * 0.04f + 5) - 0.5f);
                        const float across = y - heart + sway, depth = 13 + 46 * std::abs (x / length - 0.42f) + 26 * noise (x * 0.0042f + seed, 7.5f);
                        const float rings = std::sqrt (across * across + depth * depth) / 4.6f + 0.22f * noise (x * 0.05f + seed, y * 0.5f);
                        const float n = std::floor (rings), f = rings - n, strength = 0.35f + 0.65f * hash ((int) n, (int) seed);
                        const float late = smooth (0.15f, 0.86f, f) * (1 - smooth (0.9f, 1.0f, f)) * strength;       // Spätholz: langsam dunkler, scharfe Kante
                        // Faser, Poren und die breiten Farbbahnen des Kernholzes
                        const float fibre = noise (x * 0.022f + seed, y * 2.6f) - 0.5f, fine = noise (x * 0.09f, y * 5.3f + seed) - 0.5f;
                        const float pore = smooth (0.77f, 0.93f, noise (x * 0.075f + seed, y * 2.9f + 31)) * (0.45f + 0.55f * late);
                        const float band = noise (x * 0.0035f + seed, y * 0.055f + 11), sheen = noise (x * 0.034f + y * 0.03f + seed, y * 0.012f + 3);
                        const float t = juce::jlimit (0.0f, 1.0f, 0.78f - 0.5f * late + 0.34f * fibre + 0.16f * fine + 0.5f * (band - 0.55f) + 0.2f * (sheen - 0.5f));
                        auto c = t < 0.45f ? deep.interpolatedWith (base, t / 0.45f) : base.interpolatedWith (pale, (t - 0.45f) / 0.55f);
                        c = c.interpolatedWith (deep.darker (0.5f), 0.6f * pore);

                        // Kanten: Neigung der Oberfläche gegen das Licht von oben links
                        const auto tilt = [] (float dist, float r) { return r > 0 && dist < r ? 1 - dist / r : 0.0f; };
                        const float nx = tilt ((float) w - ex, round[2]) - tilt (ex, round[0]), ny = tilt ((float) h - ey, round[3]) - tilt (ey, round[1]);
                        const float lit = -0.45f * nx - 0.9f * ny, steep = juce::jmin (1.0f, nx * nx + ny * ny);
                        const float light = 1 + 0.42f * lit - 0.38f * steep * steep, shine = juce::jlimit (0.0f, 1.0f, 0.55f * std::exp (-40 * (lit - 0.42f) * (lit - 0.42f)) * (steep > 0 ? 1.0f : 0.0f) + 0.1f * smooth (0.45f, 0.9f, sheen));
                        c = c.interpolatedWith (glow, shine * 0.6f);
                        const auto q = [light] (juce::uint8 v) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt ((float) v * light)); };
                        d.setPixelColour (px, py, Colour (q (c.getRed()), q (c.getGreen()), q (c.getBlue())));
                    }
                return img;
            }

            /** Drehknopf ohne Zeiger: flache Schürze, geriffelter Körper, gedrehte Alukappe. */
            static juce::Image makeKnob()
            {
                constexpr int n = 288; const float R = n * 0.5f - 2;
                juce::Image img (juce::Image::ARGB, n, n, true);
                juce::Image::BitmapData d (img, juce::Image::BitmapData::writeOnly);
                for (int py = 0; py < n; ++py)
                    for (int px = 0; px < n; ++px)
                    {
                        const float x = ((float) px + 0.5f - n * 0.5f) / R, y = ((float) py + 0.5f - n * 0.5f) / R;
                        const float r = std::sqrt (x * x + y * y), a = std::atan2 (y, x), aa = 1.6f / R;
                        if (r > 1 + aa) continue;
                        const float up = r > 0.001f ? -y / r : 0;                 // 1 = Kante zeigt nach oben ins Licht
                        const float flute = 0.5f + 0.5f * std::cos (a * 30);
                        // Schürze
                        float v = 0.105f + 0.05f * (1 - y) * 0.5f + 0.16f * smooth (0.93f, 0.985f, r) * juce::jmax (0.0f, up);
                        // Körper mit Riffelung an der Flanke
                        const float body = 0.76f + 0.022f * flute;
                        const float inBody = 1 - smooth (body - aa, body + aa, r);
                        float b = 0.085f + 0.05f * juce::jmax (0.0f, up);
                        b += smooth (0.63f, 0.7f, r) * (0.02f + 0.17f * flute * juce::jmax (0.12f, up));
                        v *= 1 - 0.55f * (1 - smooth (body, body + 0.1f, r));      // Schatten am Fuß
                        v += (b - v) * inBody;
                        float cr = v, cg = v * 0.99f, cb = v * 0.985f;
                        // Kappe: Drehspuren und zwei Lichtkeulen
                        const float cap = 1 - smooth (0.5f - aa, 0.5f + aa, r);
                        if (cap > 0)
                        {
                            const float lobes = std::pow (std::abs (std::cos (a + 0.9f)), 5.0f), lobes2 = std::pow (std::abs (std::cos (a - 0.55f)), 14.0f);
                            float m = 0.5f + 0.34f * lobes + 0.14f * lobes2 + 0.07f * (noise (r * 95, 3) - 0.5f) + 0.05f * (1 - r * 2);
                            m *= 1 - 0.45f * smooth (0.455f, 0.5f, r) * (0.6f - 0.6f * up);
                            m += 0.2f * smooth (0.455f, 0.49f, r) * juce::jmax (0.0f, up);
                            cr += (m - cr) * cap; cg += (m * 0.985f - cg) * cap; cb += (m * 0.95f - cb) * cap;
                        }
                        const auto q = [] (float f) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (f * 255)); };
                        d.setPixelColour (px, py, Colour (q (cr), q (cg), q (cb), 1 - smooth (1 - aa, 1 + aa, r)));
                    }
                return img;
            }
            Assets()
            {
                using namespace WalnutAssets;
                semi = juce::Typeface::createSystemTypefaceFor (BarlowSemiCondensedSemiBold_ttf, BarlowSemiCondensedSemiBold_ttfSize);
                bold = juce::Typeface::createSystemTypefaceFor (BarlowSemiCondensedBold_ttf, BarlowSemiCondensedBold_ttfSize);
                name = juce::Typeface::createSystemTypefaceFor (RighteousRegular_ttf, RighteousRegular_ttfSize);
                cheekLeft = makePlank (cheek, height, true, 3, 20, { 7, 5, 4, 5 }); cheekRight = makePlank (cheek, height, true, 58, 30, { 4, 5, 7, 5 });
                railTop = makePlank (width - 2 * cheek, rimTop, false, 21, 34, { 0, 5, 0, 3 }); railFront = makePlank (width - 2 * cheek, rimFront, false, 91, 15, { 0, 5, 0, 7 });
                knob = makeKnob();
            }
            ~Assets() override                      { current = nullptr; }
        };
        Assets* Assets::current = nullptr;
        /** Nur im Message-Thread. */
        const Assets& assets()                      { if (Assets::current == nullptr) Assets::current = new Assets(); return *Assets::current; }
        juce::ColourGradient down (Rect r, Colour a, Colour b) { return { a, 0, r.getY(), b, 0, r.getBottom(), false }; }
        void shadow (Graphics& g, Rect r, float radius, float blur, float dy, float alpha)
        {
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (juce::Colours::black.withAlpha (alpha * 0.28f));
                g.fillRoundedRectangle (r.expanded (blur * (float) i / 4 - blur * 0.35f).translated (0, dy), radius + blur * (float) i / 4);
            }
        }
    }

    juce::Font font (float px, float spacing, bool b)
    {
        juce::Font f (juce::FontOptions (b ? assets().bold : assets().semi).withPointHeight (px));
        return spacing > 0 ? f.withExtraKerningFactor (spacing * px / f.getHeight()) : f;
    }
    juce::Font brand (float px)                     { return juce::Font (juce::FontOptions (assets().name).withPointHeight (px)); }
    String upper (const String& s)
    {
        auto t = s.toUpperCase();
        for (juce::juce_wchar c : { 0xe4, 0xf6, 0xfc }) t = t.replaceCharacter (c, c - 32);
        return t;
    }
    void label (Graphics& g, const String& s, Rect r, float px, Colour c, juce::Justification j)
    {
        g.setFont (font (px, 0.06f)); g.setColour (c); g.drawFittedText (upper (s), r.toNearestInt(), j, 1, 0.75f);
    }

    void cabinet (Graphics& g)
    {
        const auto& a = assets(); const float w = width, h = height, c = cheek, t = rimTop, f = rimFront;
        g.fillAll (Colour (0xff0a0705));
        g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (a.railTop, Rect (c, 0, w - 2 * c, t)); g.drawImage (a.railFront, Rect (c, h - f, w - 2 * c, f));
        // Die Wangen stehen vor: Schatten auf Leisten, dann die Bretter selbst
        for (const Rect r : { Rect (c, 0, 9, t), Rect (c, h - f, 9, f) })              { g.setGradientFill ({ juce::Colours::black.withAlpha (0.6f), r.getX(), 0, juce::Colours::transparentBlack, r.getRight(), 0, false }); g.fillRect (r); }
        for (const Rect r : { Rect (w - c - 5, 0, 5, t), Rect (w - c - 5, h - f, 5, f) }) { g.setGradientFill ({ juce::Colours::transparentBlack, r.getX(), 0, juce::Colours::black.withAlpha (0.5f), r.getRight(), 0, false }); g.fillRect (r); }
        g.setOpacity (1);
        g.drawImage (a.cheekLeft, Rect (0, 0, c, h)); g.drawImage (a.cheekRight, Rect (w - c, 0, c, h));
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillRect (c - 0.6f, 0.0f, 1.2f, h); g.fillRect (w - c - 0.6f, 0.0f, 1.2f, h);
        g.fillRect (c, t - 1, w - 2 * c, 1.0f); g.fillRect (c, h - f - 0.6f, w - 2 * c, 1.2f);
    }

    void panel (Graphics& g, Rect r, bool raised)
    {
        if (raised) shadow (g, r, 3, 6, 2, 0.5f);
        auto q = down (r, Colour (0xff2a2927), Colour (0xff191817)); q.addColour (0.5, Colour (0xff201f1e));
        g.setGradientFill (q); g.fillRoundedRectangle (r, 3);
        g.setColour (juce::Colours::white.withAlpha (0.13f)); g.fillRect (r.getX() + 2, r.getY(), r.getWidth() - 4, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRect (r.getX() + 2, r.getBottom() - 1, r.getWidth() - 4, 1.0f);
        // feine Körnung des Lacks
        juce::Random rnd (7);
        for (int i = 0; i < (int) (r.getWidth() * r.getHeight() / 26); ++i)
        {
            g.setColour ((i & 1 ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f + 0.03f * rnd.nextFloat()));
            g.fillRect (r.getX() + rnd.nextFloat() * (r.getWidth() - 1), r.getY() + rnd.nextFloat() * (r.getHeight() - 1), 0.8f, 0.8f);
        }
    }

    void knob (Graphics& g, Pt c, float d, float angle, bool hover)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.16f));
            g.fillEllipse (Rect (d + (float) i * 2.2f, d + (float) i * 2.2f).withCentre (c.translated (0, d * 0.07f)));
        }
        g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (assets().knob, Rect (d, d).withCentre (c));
        const float r = d * 0.5f;
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawLine ({ c.getPointOnCircumference (r * 0.53f, angle).translated (0, 0.8f), c.getPointOnCircumference (r * 0.95f, angle).translated (0, 0.8f) }, d * 0.055f);
        g.setColour (hover ? juce::Colours::white : Colour (0xfff4eee0)); g.drawLine ({ c.getPointOnCircumference (r * 0.53f, angle), c.getPointOnCircumference (r * 0.95f, angle) }, d * 0.055f);
        if (hover) { g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillEllipse (Rect (d, d).withCentre (c)); }
    }

    void rocker (Graphics& g, Rect r, Colour c, bool on, bool hover)
    {
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (r.expanded (1.6f).translated (0, 0.8f), 3);
        g.setColour (Colour (0xff060606)); g.fillRoundedRectangle (r.expanded (1.6f), 3);
        if (hover) c = c.brighter (0.12f);
        const auto a = r.removeFromLeft (r.getWidth() * 0.5f), b = r;           // gedrückte Hälfte liegt im Schatten
        const auto half = [&] (Rect h, bool pressed)
        {
            g.setGradientFill (pressed ? down (h, c.darker (0.75f), c.darker (0.25f)) : down (h, c.brighter (0.45f), c.darker (0.05f)));
            g.fillRect (h.reduced (0.0f, 0.5f));
        };
        half (a, ! on); half (b, on);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (b.getX() - 0.5f, b.getY(), 1.0f, b.getHeight());
        g.setColour (juce::Colours::white.withAlpha (0.3f)); g.fillRect (on ? a.getX() + 1 : b.getX() + 1, a.getY() + 1, a.getWidth() - 2, 1.0f);
        const auto mark = on ? b : a;
        g.setColour (on ? juce::Colours::white.withAlpha (0.85f) : juce::Colours::black.withAlpha (0.4f));
        if (on) g.fillRect (Rect (1.8f, 7).withCentre (mark.getCentre())); else g.drawEllipse (Rect (5.5f, 5.5f).withCentre (mark.getCentre()), 1.4f);
    }

    void field (Graphics& g, Rect r, bool hover)
    {
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (r.translated (0, 1), 3);
        g.setColour (Colour (hover ? 0xff1c1a17 : 0xff0c0b0a)); g.fillRoundedRectangle (r, 3);
        g.setColour (Colour (0xff4a453d)); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1);
    }
    void well (Graphics& g, Rect r, float radius)
    {
        g.setColour (juce::Colours::white.withAlpha (0.13f)); g.fillRoundedRectangle (r.translated (0, 1), radius);
        g.setGradientFill (down (r, Colour (0xff030303), Colour (0xff100e0c))); g.fillRoundedRectangle (r, radius);
    }
    void button (Graphics& g, Rect r, bool pressed, bool hover)
    {
        constexpr float radius = 4;
        if (pressed) r = r.translated (0, 0.8f);
        else shadow (g, r, radius, 2.5f, 1.4f, 0.55f);
        // Flanke, darauf die leicht gewölbte Kappe
        g.setGradientFill (down (r, Colour (0xff57514a), Colour (0xff12100e))); g.fillRoundedRectangle (r, radius);
        const auto top = r.reduced (1.2f).withTrimmedBottom (pressed ? 0.4f : 1.6f); const float lift = hover ? 0.14f : 0.0f;
        auto q = pressed ? down (top, Colour (0xff1d1a17), Colour (0xff302c28)) : down (top, Colour (0xff4a453f).brighter (lift), Colour (0xff28241f).brighter (lift));
        if (! pressed) q.addColour (0.5, Colour (0xff37322d).brighter (lift));
        g.setGradientFill (q); g.fillRoundedRectangle (top, radius - 1);
        g.setColour (juce::Colours::white.withAlpha (pressed ? 0.05f : 0.24f)); g.fillRect (top.getX() + 3, top.getY(), top.getWidth() - 6, 1.0f);
    }
    void lamp (Graphics& g, Rect r, bool on)
    {
        if (on) for (int i = 3; i >= 1; --i) { g.setColour (amber.withAlpha (0.13f)); g.fillRoundedRectangle (r.expanded ((float) i * 1.7f), r.getHeight() * 0.5f + (float) i * 1.7f); }
        g.setColour (on ? Colour (0xffffc873) : Colour (0xff17110b)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    }

    void waveIcon (Graphics& g, int w, bool third, Pt c, float wd, float h, Colour col)
    {
        const float x = c.x - wd * 0.5f, y = c.y - h * 0.5f, b = y + h; juce::Path p;
        const auto line = [&] (std::initializer_list<Pt> pts) { bool first = true; for (auto q : pts) { const Pt a (x + q.x * wd, b - q.y * h); if (first) p.startNewSubPath (a); else p.lineTo (a); first = false; } };
        switch (w)
        {
            case 0:  line ({ { 0, 0 }, { .5f, 1 }, { 1, 0 } }); break;
            case 1:  if (third) line ({ { 0, 0 }, { 0, 1 }, { 1, 0 } }); else line ({ { 0, 0 }, { .3f, .35f }, { .8f, 1 }, { 1, 0 } }); break;
            case 2:  line ({ { 0, 0 }, { 1, 1 }, { 1, 0 } }); break;
            case 3:  line ({ { 0, 0 }, { 0, 1 }, { .5f, 1 }, { .5f, 0 }, { 1, 0 } }); break;
            case 4:  line ({ { 0, 0 }, { 0, 1 }, { .32f, 1 }, { .32f, 0 }, { 1, 0 } }); break;
            default: line ({ { 0, 0 }, { .1f, 0 }, { .1f, 1 }, { .28f, 1 }, { .28f, 0 }, { 1, 0 } }); break;
        }
        g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::mitered));
    }
}
