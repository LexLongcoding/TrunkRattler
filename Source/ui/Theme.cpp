#include "Theme.h"
#include "BinaryData.h"

namespace theme
{
using namespace juce;

static Assets* liveAssets = nullptr;   // message thread only

Assets::Assets()
{
    hand = Typeface::createSystemTypefaceFor (BinaryData::SedgwickAveRegular_ttf, BinaryData::SedgwickAveRegular_ttfSize);
    tech = Typeface::createSystemTypefaceFor (BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize);
    mono = Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
    bling = Typeface::createSystemTypefaceFor (BinaryData::ArchivoBlackRegular_ttf, BinaryData::ArchivoBlackRegular_ttfSize);
    liveAssets = this;
}

Assets::~Assets() { if (liveAssets == this) liveAssets = nullptr; }
const Assets* assets() { return liveAssets; }

static Font fontFrom (Typeface::Ptr t, float h, int fallbackStyle)
{
    if (t != nullptr) return Font (FontOptions (t).withHeight (h));
    return Font (FontOptions (h, fallbackStyle));
}
Font blingFont (float h) { return fontFrom (assets() ? assets()->bling : nullptr, h, Font::bold); }
Font handFont (float h) { return fontFrom (assets() ? assets()->hand : nullptr, h, Font::bold); }
Font techFont (float h) { return fontFrom (assets() ? assets()->tech : nullptr, h, Font::plain); }
Font monoFont (float h)
{
    if (assets() != nullptr) return Font (FontOptions (assets()->mono).withHeight (h));
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), h, Font::plain));
}

// ------------------------------------------------------------------ bling
namespace
{
Path archPath (const Path& src, float arch)
{
    // bend the baseline so the ends hang lower, like a pendant on a chain
    const auto b = src.getBounds();
    const float cx = b.getCentreX(), hw = b.getWidth() * 0.5f;
    auto warp = [&] (float x, float y) { const float n = (x - cx) / hw; return Point<float> (x, y + arch * n * n); };
    Path out;
    for (PathFlatteningIterator it (src, {}, 0.25f); it.next();)
    {
        if (it.subPathIndex == 0) out.startNewSubPath (warp (it.x1, it.y1));
        out.lineTo (warp (it.x2, it.y2));
        if (it.closesSubPath) out.closeSubPath();
    }
    out.setUsingNonZeroWinding (src.isUsingNonZeroWinding());
    return out;
}

ColourGradient chromeGradient (Rectangle<float> b)
{
    ColourGradient c (Colours::white, 0, b.getY(), Colour (0xff4d545e), 0, b.getBottom(), false);
    c.addColour (0.22, Colour (0xff7c8592));
    c.addColour (0.42, Colour (0xfff6f9fc));
    c.addColour (0.55, Colour (0xff3a4048));
    c.addColour (0.72, Colour (0xffd5dce5));
    c.addColour (0.88, Colour (0xff8c95a1));
    return c;
}

void sparkle (Graphics& g, float x, float y, float size)
{
    g.setColour (Colours::white.withAlpha (0.25f));
    g.fillEllipse (x - size * 0.35f, y - size * 0.35f, size * 0.7f, size * 0.7f);
    g.setColour (Colours::white);
    Path star;
    star.startNewSubPath (x - size, y); star.quadraticTo (x, y, x, y - size); star.quadraticTo (x, y, x + size, y);
    star.quadraticTo (x, y, x, y + size); star.quadraticTo (x, y, x - size, y); star.closeSubPath();
    g.fillPath (star);
    g.setColour (Colours::white.withAlpha (0.7f));
    const float d = size * 0.45f;
    g.drawLine (x - d, y - d, x + d, y + d, 0.8f);
    g.drawLine (x - d, y + d, x + d, y - d, 0.8f);
}

} // namespace

void blingText (Graphics& g, const String& text, Rectangle<float> area)
{
    GlyphArrangement ga;
    ga.addLineOfText (blingFont (100.0f), text, 0, 0);
    Path p;
    ga.createPath (p);
    auto b = p.getBounds();
    const float s = jmin (area.getWidth() / b.getWidth(), area.getHeight() / b.getHeight());
    p.applyTransform (AffineTransform::translation (-b.getX(), -b.getY()).scaled (s)
                          .translated (area.getCentreX() - b.getWidth() * s * 0.5f, area.getY()));
    p = archPath (p, area.getHeight() * 0.10f);
    b = p.getBounds();
    Random rnd (24);

    // soft shadow on the wall
    for (int k = 0; k < 6; ++k)
    {
        g.setColour (Colours::black.withAlpha (0.10f));
        g.fillPath (p, AffineTransform::translation (3.0f + (float) k, 12.0f + (float) k * 1.5f));
    }

    // 3D edge: stacked silver, then glitter on the visible side
    const int depth = 9;
    for (int k = depth; k >= 1; --k)
    {
        g.setColour (Colour (0xff9aa2ad).interpolatedWith (Colour (0xff3d424a), (float) k / (float) depth));
        g.fillPath (p, AffineTransform::translation ((float) k * 0.35f, (float) k));
    }
    for (int i = 0; i < 2600; ++i)
    {
        const float x = b.getX() + rnd.nextFloat() * (b.getWidth() + 4.0f), y = b.getY() + rnd.nextFloat() * (b.getHeight() + (float) depth + 2.0f);
        if (p.contains (x, y)) continue;
        bool side = false;
        for (int k = 1; k <= depth && ! side; k += 2) side = p.contains (x - (float) k * 0.35f, y - (float) k);
        if (! side) continue;
        g.setColour (Colours::white.withAlpha (0.25f + 0.6f * rnd.nextFloat() * rnd.nextFloat()));
        g.fillRect (x, y, 1.0f, 1.0f);
    }

    // chrome rim with a dark outer edge
    g.setColour (Colour (0xff0e1013));
    g.strokePath (p, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setGradientFill (chromeGradient (b));
    g.strokePath (p, PathStrokeType (6.5f, PathStrokeType::curved, PathStrokeType::rounded));

    // pave face: dark setting full of tiny stones, in shimmering horizontal bands
    {
        Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (p);
        g.setColour (Colour (0xff23272d));
        g.fillPath (p);
        const float sp = 3.6f;
        int row = 0;
        for (float y = b.getY() + 1.5f; y < b.getBottom(); y += sp, ++row)
        {
            const float band = 0.5f + 0.5f * std::sin ((y - b.getY()) * 0.32f);
            for (float x = b.getX() + ((row % 2) ? sp * 0.5f : 0.0f); x < b.getRight(); x += sp)
            {
                if (! p.contains (x, y)) continue;
                const float v = jlimit (0.0f, 1.0f, 0.25f + 0.6f * band + 0.35f * (rnd.nextFloat() - 0.5f));
                g.setColour (Colour (0xff59606b).interpolatedWith (Colour (0xfff3f7ff), v));
                g.fillEllipse (x - 1.25f, y - 1.25f, 2.5f, 2.5f);
                if (v > 0.85f && rnd.nextFloat() < 0.35f)
                {
                    g.setColour (Colours::white);
                    g.fillEllipse (x - 0.6f, y - 0.9f, 1.0f, 1.0f);
                }
            }
        }
        // inner bevel: a dark inner line and a bright lip catching the light
        g.setColour (Colour (0xff15181c));
        g.strokePath (p, PathStrokeType (3.2f));
        g.setColour (Colours::white.withAlpha (0.35f));
        g.strokePath (p, PathStrokeType (1.2f), AffineTransform::translation (1.4f, 1.6f));
    }

    // sparkles on the rim
    for (int i = 0, placed = 0; i < 400 && placed < 9; ++i)
    {
        const float x = b.getX() + rnd.nextFloat() * b.getWidth(), y = b.getY() + rnd.nextFloat() * b.getHeight() * 0.6f;
        if (p.contains (x, y) && ! p.contains (x + 4.0f, y - 4.0f))
        {
            sparkle (g, x + 2.0f, y - 2.0f, 4.0f + 5.0f * rnd.nextFloat());
            ++placed;
        }
    }
}

// ------------------------------------------------------------------ LookAndFeel
LookAndFeel::LookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, vfdBg);
    setColour (PopupMenu::textColourId, vfdCyan);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff0e4a5c));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
}

Image LookAndFeel::knobBody (int d, bool big)
{
    const int key = d * 2 + (big ? 1 : 0);
    if (auto it = bodyCache.find (key); it != bodyCache.end()) return it->second;

    const int ss = 2;   // drawn at twice the size so it stays crisp when the window is enlarged
    Image img (Image::ARGB, d * ss, d * ss, true);
    Graphics g (img);
    g.addTransform (AffineTransform::scale ((float) ss));
    const float r = (float) d * 0.5f, c = r;

    // drop shadow on the faceplate
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (1.5f, 3.0f, (float) d - 3.0f, (float) d - 3.0f);

    // chrome bezel
    ColourGradient bez (Colour (0xfff4f7fb), c - r, c - r, Colour (0xff3b4048), c + r * 0.6f, c + r, false);
    bez.addColour (0.35, Colour (0xff9aa3ae));
    bez.addColour (0.55, Colour (0xffe6ebf1));
    bez.addColour (0.8, Colour (0xff5b636d));
    g.setGradientFill (bez);
    g.fillEllipse (0.5f, 0.5f, (float) d - 1.0f, (float) d - 1.0f);

    // knurled rubber grip
    const float gr = r * (big ? 0.86f : 0.84f);
    ColourGradient grip (Colour (0xff3a3e45), c, c - gr, Colour (0xff0a0b0d), c, c + gr, false);
    g.setGradientFill (grip);
    g.fillEllipse (c - gr, c - gr, gr * 2, gr * 2);
    const int ridges = big ? 44 : 28;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / (float) ridges;
        const float lit = 0.5f + 0.5f * std::cos (a + 2.2f);   // light from upper left
        g.setColour (Colour (0xff6d737c).withAlpha (0.18f + 0.45f * lit));
        g.drawLine (c + std::sin (a) * gr * 0.80f, c - std::cos (a) * gr * 0.80f, c + std::sin (a) * gr * 0.98f, c - std::cos (a) * gr * 0.98f, big ? 1.4f : 1.1f);
    }
    // concave face with a soft gloss
    const float fr = gr * 0.74f;
    ColourGradient face (Colour (0xff050608), c, c - fr, Colour (0xff2b3038), c, c + fr, false);
    g.setGradientFill (face);
    g.fillEllipse (c - fr, c - fr, fr * 2, fr * 2);
    g.setColour (Colour (0xff8a929c).withAlpha (0.55f));
    g.drawEllipse (c - fr, c - fr, fr * 2, fr * 2, 0.8f);
    ColourGradient gloss (Colours::white.withAlpha (0.20f), c - fr * 0.4f, c - fr * 0.7f, Colours::white.withAlpha (0.0f), c, c, true);
    g.setGradientFill (gloss);
    g.fillEllipse (c - fr, c - fr, fr * 2, fr * 1.3f);
    if (big)
    {
        // brushed-metal centre cap like a volume encoder
        const float cr = fr * 0.42f;
        ColourGradient cap (Colour (0xffc9d0d9), c - cr, c - cr, Colour (0xff4e5660), c + cr, c + cr, false);
        g.setGradientFill (cap);
        g.fillEllipse (c - cr, c - cr, cr * 2, cr * 2);
        for (int i = 0; i < 10; ++i)
        {
            g.setColour (Colours::white.withAlpha (0.06f));
            g.drawEllipse (c - cr * (0.2f + 0.08f * (float) i), c - cr * (0.2f + 0.08f * (float) i), cr * (0.4f + 0.16f * (float) i), cr * (0.4f + 0.16f * (float) i), 0.5f);
        }
    }
    bodyCache[key] = img;
    return img;
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const bool big = (bool) s.getProperties().getWithDefault ("big", false);
    const float ringMargin = big ? 13.0f : 10.0f;
    const float side = (float) jmin (w, h);
    const int d = jmax (16, roundToInt (side - ringMargin * 2.0f));
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const float angle = start + pos * (end - start);

    // LED ring: dots lit up to the value, like the illuminated volume rings of the era
    const int dots = big ? 23 : 15;
    const float rr = (float) d * 0.5f + ringMargin * 0.55f;
    for (int i = 0; i < dots; ++i)
    {
        const float t = (float) i / (float) (dots - 1);
        const float a = start + t * (end - start);
        const float px = cx + std::sin (a) * rr, py = cy - std::cos (a) * rr;
        const bool lit = t <= pos + 1.0e-3f;
        const float dr = big ? 2.3f : 1.9f;
        if (lit)
        {
            const Colour c = t > 0.85f ? hotRed : (t > 0.66f ? amber : iceBlue);
            g.setColour (c.withAlpha (0.25f));
            g.fillEllipse (px - dr * 2.2f, py - dr * 2.2f, dr * 4.4f, dr * 4.4f);
            g.setColour (c.brighter (0.3f));
        }
        else g.setColour (Colour (0xff1d2a33));
        g.fillEllipse (px - dr, py - dr, dr * 2, dr * 2);
    }

    const auto body = knobBody (d, big);
    g.drawImage (body, Rectangle<float> (cx - (float) d * 0.5f, cy - (float) d * 0.5f, (float) d, (float) d));

    // illuminated pointer
    const float pr0 = (float) d * (big ? 0.22f : 0.12f), pr1 = (float) d * 0.36f;
    const float sx = std::sin (angle), sy = -std::cos (angle);
    g.setColour (iceBlue.withAlpha (0.35f));
    g.drawLine (cx + sx * pr0, cy + sy * pr0, cx + sx * pr1, cy + sy * pr1, big ? 6.0f : 5.0f);
    g.setColour (Colour (0xffd8f6ff));
    g.drawLine (cx + sx * pr0, cy + sy * pr0, cx + sx * pr1, cy + sy * pr1, big ? 2.6f : 2.0f);
    if (s.isMouseOverOrDragging())
    {
        g.setColour (iceBlue.withAlpha (0.18f));
        g.drawEllipse (cx - (float) d * 0.5f - 1, cy - (float) d * 0.5f - 1, (float) d + 2, (float) d + 2, 2.0f);
    }
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    // rubber key with a chrome-ish edge
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 4.0f);
    ColourGradient key (Colour (down ? 0xff15181c : 0xff3a4049), 0, r.getY(), Colour (0xff121418), 0, r.getBottom(), false);
    g.setGradientFill (key);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colour (over ? 0xff8b95a3 : 0xff59616c));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    if (b.getToggleState())
    {
        g.setColour (iceBlue.withAlpha (0.22f));
        g.fillRoundedRectangle (r.reduced (2.0f), 3.0f);
        g.setColour (iceBlue);
        g.fillRoundedRectangle (r.getX() + 5, r.getBottom() - 4.0f, r.getWidth() - 10, 2.0f, 1.0f);
    }
}

void LookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool over, bool)
{
    g.setFont (techFont (b.getHeight() > 30 ? 11.5f : 12.5f));
    g.setColour (b.getToggleState() ? Colour (0xffcff3ff) : (over ? labelWhite : Colour (0xffaeb7c2)));
    g.drawText (b.getButtonText(), b.getLocalBounds().translated (0, -1), Justification::centred, false);
}

void LookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (vfdBg);
    g.setColour (vfdCyan.withAlpha (0.5f));
    g.drawRect (0, 0, w, h, 1);
}
} // namespace theme
