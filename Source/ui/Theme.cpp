#include "Theme.h"
#include "BinaryData.h"

namespace theme
{
using namespace juce;

static Assets* liveAssets = nullptr;   // message thread only

Assets::Assets()
{
    tag  = Typeface::createSystemTypefaceFor (BinaryData::SedgwickAveDisplayRegular_ttf, BinaryData::SedgwickAveDisplayRegular_ttfSize);
    hand = Typeface::createSystemTypefaceFor (BinaryData::SedgwickAveRegular_ttf, BinaryData::SedgwickAveRegular_ttfSize);
    tech = Typeface::createSystemTypefaceFor (BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize);
    mono = Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
    liveAssets = this;
}

Assets::~Assets() { if (liveAssets == this) liveAssets = nullptr; }
const Assets* assets() { return liveAssets; }

static Font fontFrom (Typeface::Ptr t, float h, int fallbackStyle)
{
    if (t != nullptr) return Font (FontOptions (t).withHeight (h));
    return Font (FontOptions (h, fallbackStyle));
}
Font tagFont (float h)  { return fontFrom (assets() ? assets()->tag : nullptr, h, Font::bold); }
Font handFont (float h) { return fontFrom (assets() ? assets()->hand : nullptr, h, Font::bold); }
Font techFont (float h) { return fontFrom (assets() ? assets()->tech : nullptr, h, Font::plain); }
Font monoFont (float h)
{
    if (assets() != nullptr) return Font (FontOptions (assets()->mono).withHeight (h));
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), h, Font::plain));
}

// ------------------------------------------------------------------ graffiti
void graffitiText (Graphics& g, const String& text, Rectangle<float> area, float height, float slant)
{
    GlyphArrangement ga;
    ga.addLineOfText (tagFont (height), text, 0, 0);
    Path p;
    ga.createPath (p);
    auto b = p.getBounds();
    p.applyTransform (AffineTransform::translation (-b.getX(), -b.getY()).sheared (-slant, 0.0f));
    b = p.getBounds();
    const float s = jmin (area.getWidth() / b.getWidth(), area.getHeight() / b.getHeight());
    p.applyTransform (AffineTransform::translation (-b.getX(), -b.getY()).scaled (s)
                          .translated (area.getCentreX() - b.getWidth() * s * 0.5f, area.getCentreY() - b.getHeight() * s * 0.5f));
    b = p.getBounds();

    Random rnd (2001);
    // overspray haze
    for (int i = 0; i < 900; ++i)
    {
        const float x = b.getX() - 14 + rnd.nextFloat() * (b.getWidth() + 28), y = b.getY() - 12 + rnd.nextFloat() * (b.getHeight() + 24);
        g.setColour ((rnd.nextBool() ? sprayPink : iceBlue).withAlpha (0.05f + 0.07f * rnd.nextFloat()));
        g.fillEllipse (x, y, 1.6f, 1.6f);
    }

    // drips: find letter bottoms by scanning up from below the text
    Path drips;
    for (int i = 0; i < 16; ++i)
    {
        const float x = b.getX() + 10 + rnd.nextFloat() * (b.getWidth() - 20);
        float y = b.getBottom();
        while (y > b.getY() + b.getHeight() * 0.4f && ! p.contains (x, y)) y -= 1.0f;
        if (! p.contains (x, y)) continue;
        const float len = 8.0f + rnd.nextFloat() * rnd.nextFloat() * 46.0f, w = 2.2f + rnd.nextFloat() * 2.4f;
        drips.addRoundedRectangle (x - w * 0.5f, y - 3, w, len, w * 0.5f);
        drips.addEllipse (x - w * 0.75f, y + len - w * 1.2f, w * 1.5f, w * 1.7f);
    }

    // 3D drop in pink
    for (int k = 9; k >= 1; --k)
    {
        g.setColour (sprayPink.darker (0.15f + 0.05f * (float) k));
        g.fillPath (p, AffineTransform::translation ((float) k * 0.8f, (float) k * 0.9f));
    }
    // fat black outline
    g.setColour (Colour (0xff050507));
    g.strokePath (p, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.strokePath (drips, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
    // fill: white hot top fading to ice blue and electric blue
    ColourGradient fill (Colours::white, 0, b.getY(), Colour (0xff2a62ff), 0, b.getBottom() + 30, false);
    fill.addColour (0.45, iceBlue);
    g.setGradientFill (fill);
    g.fillPath (p);
    g.fillPath (drips);
    // a few highlight flecks
    g.setColour (Colours::white.withAlpha (0.85f));
    for (int i = 0; i < 12; ++i)
    {
        const float x = b.getX() + rnd.nextFloat() * b.getWidth(), y = b.getY() + rnd.nextFloat() * b.getHeight() * 0.45f;
        if (p.contains (x, y) && p.contains (x + 6, y + 2)) g.drawLine (x, y + 3, x + 5, y, 2.0f);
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
