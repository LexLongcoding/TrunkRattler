#include "Display.h"
#include "Theme.h"

using namespace juce;

Display::Display()
{
    setOpaque (true);
    setTitle ("Display");
}

static int segsFromDb (float db, int segs, float floorDb)
{
    return jlimit (0, segs, (int) std::floor ((db - floorDb) / -floorDb * (float) segs + 0.5f));
}

bool Display::setState (const State& s)
{
    st = s;
    const int key[12] = { segsFromDb (s.inDb, 28, -48), segsFromDb (s.outDb, 28, -48), (int) std::round (s.grDb * 2),
                          (int) (s.sub * 10), (int) (s.panel * 10), (int) (s.plate * 10), (int) (s.out * 10), s.program,
                          s.outDb > -0.5f ? 1 : 0, s.sub > 0.08f ? 1 : 0, s.user ? 1 : 0, 0 };
    const String text = s.paramName + "|" + s.paramValue + "|" + s.presetName;
    bool changed = text != drawnText;
    for (int i = 0; i < 12; ++i) if (key[i] != drawnKey[i]) changed = true;
    if (! changed) return false;
    std::copy (key, key + 12, drawnKey);
    drawnText = text;
    repaint();
    return true;
}

void Display::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.fillAll (theme::vfdBg);
    // faint scan texture
    g.setColour (Colours::white.withAlpha (0.018f));
    for (float y = 0; y < r.getHeight(); y += 3.0f) g.fillRect (0.0f, y, r.getWidth(), 1.0f);

    const auto on = theme::vfdCyan, dim = theme::vfdDim;
    auto glowText = [&] (const String& t, Rectangle<float> a, const Font& f, Colour c, Justification j)
    {
        g.setFont (f);
        g.setColour (c.withAlpha (0.18f));
        g.drawText (t, a.translated (0.8f, 0.8f), j, false);
        g.drawText (t, a.translated (-0.8f, -0.8f), j, false);
        g.setColour (c);
        g.drawText (t, a, j, false);
    };

    // --- line 1: program number + name, or the control being turned
    const float rightW = 150.0f;
    auto main = r.withTrimmedRight (rightW).reduced (12.0f, 8.0f);
    auto line1 = main.removeFromTop (38.0f);
    nameArea = line1;
    g.setFont (theme::monoFont (34.0f));
    g.setColour (dim);
    g.drawText ("8888888888888888", line1, Justification::left, false);   // unlit segments
    if (st.paramName.isNotEmpty())
    {
        const float wn = GlyphArrangement::getStringWidth (theme::monoFont (34.0f), st.paramName + "  " + st.paramValue);
        const float hn = wn > line1.getWidth() ? jmax (20.0f, 34.0f * line1.getWidth() / wn) : 34.0f;
        glowText (st.paramName, line1, theme::monoFont (hn), on, Justification::centredLeft);
        glowText (st.paramValue, line1, theme::monoFont (hn), theme::amber, Justification::centredRight);
    }
    else
    {
        glowText (st.user ? String ("USR") : "P" + String (st.program + 1).paddedLeft ('0', 2), line1.removeFromLeft (62.0f), theme::monoFont (34.0f), theme::amber, Justification::left);
        // long names get a narrower font so the whole name always fits
        const float w34 = GlyphArrangement::getStringWidth (theme::monoFont (34.0f), st.presetName);
        const float h = w34 > line1.getWidth() ? jmax (20.0f, 34.0f * line1.getWidth() / w34) : 34.0f;
        glowText (st.presetName, line1, theme::monoFont (h), on, Justification::centredLeft);
    }

    // --- indicators
    auto ind = main.removeFromTop (18.0f);
    auto indicator = [&] (const String& t, bool lit, Colour c)
    {
        auto a = ind.removeFromLeft (60.0f);
        g.setFont (theme::techFont (9.5f));
        g.setColour (lit ? c : dim);
        g.drawText (t, a, Justification::left, false);
    };
    indicator ("SUB", st.sub > 0.08f, on);
    indicator ("BASS EQ", true, on);
    indicator ("LIMIT", st.grDb < -0.5f, theme::amber);
    indicator ("PEAK", st.outDb > -1.5f, theme::hotRed);

    // --- meters: IN and OUT, 28 segments each, -48..0 dBFS
    auto meter = [&] (const String& label, float db, Rectangle<float> a)
    {
        g.setFont (theme::techFont (9.0f));
        g.setColour (on);
        g.drawText (label, a.removeFromLeft (32.0f), Justification::centredLeft, false);
        const int segs = 28, lit = segsFromDb (db, segs, -48.0f);
        const float w = a.getWidth() / (float) segs;
        for (int i = 0; i < segs; ++i)
        {
            const bool l = i < lit;
            Colour c = i >= segs - 2 ? theme::hotRed : (i >= segs - 6 ? theme::amber : on);
            g.setColour (l ? c : dim);
            g.fillRect (a.getX() + w * (float) i + 1.0f, a.getY() + 2.0f, w - 2.5f, a.getHeight() - 4.0f);
        }
    };
    meter ("IN", st.inDb, main.removeFromTop (16.0f));
    main.removeFromTop (3.0f);
    meter ("OUT", st.outDb, main.removeFromTop (16.0f));
    g.setFont (theme::monoFont (13.0f));
    g.setColour (st.grDb < -0.5f ? theme::amber : dim);
    g.drawText ("LIMIT " + (st.grDb < -0.05f ? String (st.grDb, 1) : String ("0.0")) + " dB", main.removeFromTop (16.0f).withTrimmedLeft (32.0f), Justification::left, false);

    // --- band bars on the right: SUB, PANEL, PLATE, OUT
    auto bars = r.removeFromRight (rightW).reduced (10.0f, 10.0f);
    g.setColour (dim.brighter (0.2f));
    g.drawVerticalLine ((int) bars.getX() - 8, bars.getY(), bars.getBottom());
    const float vals[4] = { st.sub, st.panel, st.plate, st.out };
    const char* names[4] = { "SUB", "PNL", "PLT", "OUT" };
    const float bw = bars.getWidth() / 4.0f;
    auto labels = bars.removeFromBottom (14.0f);
    for (int b = 0; b < 4; ++b)
    {
        const int segs = 10, lit = jlimit (0, segs, (int) std::round (vals[b] * (float) segs));
        const float sh = bars.getHeight() / (float) segs;
        for (int i = 0; i < segs; ++i)
        {
            const bool l = i < lit;
            g.setColour (l ? (i >= 8 ? theme::hotRed : (i >= 6 ? theme::amber : on)) : dim);
            g.fillRect (bars.getX() + bw * (float) b + 3.0f, bars.getBottom() - sh * (float) (i + 1) + 1.0f, bw - 6.0f, sh - 2.0f);
        }
        g.setFont (theme::techFont (8.0f));
        g.setColour (on.withAlpha (0.85f));
        g.drawText (names[b], labels.getX() + bw * (float) b, labels.getY(), bw, labels.getHeight(), Justification::centred, false);
    }

    // glass reflection
    ColourGradient gl (Colours::white.withAlpha (0.06f), 0, 0, Colours::white.withAlpha (0.0f), 0, r.getHeight() * 0.5f, false);
    g.setGradientFill (gl);
    g.fillRect (getLocalBounds().toFloat().removeFromTop (getHeight() * 0.5f));
}

void Display::mouseUp (const MouseEvent& e)
{
    if (nameArea.contains (e.position) && onNameClicked) onNameClicked();
}

void Display::mouseMove (const MouseEvent& e)
{
    setMouseCursor (nameArea.contains (e.position) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}
