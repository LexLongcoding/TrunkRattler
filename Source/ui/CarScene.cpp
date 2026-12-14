#include "CarScene.h"
#include "Theme.h"

namespace scene
{
using namespace juce;

// ================================================================== backdrop
void drawBackdrop (Graphics& g, float W)
{
    const float H = kSceneH;
    // dusk sky
    ColourGradient sky (Colour (0xff120a26), 0, 0, Colour (0xffd8703f), 0, 60, false);
    sky.addColour (0.55, Colour (0xff5a2752));
    g.setGradientFill (sky);
    g.fillRect (0.0f, 0.0f, W, 60.0f);

    // brick wall
    const float wallTop = 26.0f, wallBot = 318.0f;
    g.setColour (Colour (0xff3a1d1a));
    g.fillRect (0.0f, wallTop, W, wallBot - wallTop);
    Random rnd (1999);
    const float bh = 15.0f, bw = 44.0f;
    for (int row = 0; wallTop + (float) row * bh < wallBot; ++row)
    {
        const float y = wallTop + (float) row * bh;
        const float off = (row % 2) ? bw * 0.5f : 0.0f;
        for (float x = -bw + off; x < W; x += bw)
        {
            const float v = rnd.nextFloat();
            const Colour brick = Colour (0xff7a3a2e).interpolatedWith (Colour (0xff4b241f), v).withMultipliedBrightness (0.85f + 0.3f * rnd.nextFloat());
            g.setColour (brick);
            g.fillRect (x + 1.5f, y + 1.5f, bw - 3.0f, bh - 3.0f);
            g.setColour (Colours::black.withAlpha (0.18f));
            g.fillRect (x + 1.5f, y + bh - 4.0f, bw - 3.0f, 2.5f);
        }
    }
    // coping on top of the wall
    g.setColour (Colour (0xff4d4a4a));
    g.fillRect (0.0f, wallTop - 6.0f, W, 8.0f);
    g.setColour (Colour (0xff8c8686));
    g.fillRect (0.0f, wallTop - 6.0f, W, 1.5f);

    // sodium street light pooling from the upper left, darker towards the right
    {
        ColourGradient lamp (Colour (0xffffb25a).withAlpha (0.42f), W * 0.22f, 20.0f, Colour (0xffffb25a).withAlpha (0.0f), W * 0.22f + 520.0f, 300.0f, true);
        g.setGradientFill (lamp);
        g.fillRect (0.0f, wallTop - 6.0f, W, wallBot - wallTop + 6.0f);
        ColourGradient shade (Colours::black.withAlpha (0.0f), W * 0.45f, 0, Colours::black.withAlpha (0.45f), W, 0, false);
        g.setGradientFill (shade);
        g.fillRect (0.0f, wallTop - 6.0f, W, wallBot - wallTop + 6.0f);
    }

    // the title: iced-out lettering on the wall
    theme::blingText (g, "TRUNK RATTLER", { 110.0f, 44.0f, W - 220.0f, 118.0f });
    // stencil sign
    g.setFont (theme::techFont (9.0f));
    g.setColour (Colour (0xffd7d2c8).withAlpha (0.55f));
    g.drawText ("NO LOITERING  -  NO LOUD MUSIC AFTER 10 PM", Rectangle<float> (24.0f, 200.0f, 320.0f, 14.0f), Justification::left);
    g.setColour (Colour (0xffd7d2c8).withAlpha (0.25f));
    g.drawRect (Rectangle<float> (20.0f, 196.0f, 300.0f, 22.0f), 1.0f);

    // curb and asphalt
    g.setColour (Colour (0xff6e6b66));
    g.fillRect (0.0f, wallBot, W, 7.0f);
    g.setColour (Colour (0xff9d9993));
    g.fillRect (0.0f, wallBot, W, 1.5f);
    ColourGradient asphalt (Colour (0xff2a2a2c), 0, wallBot + 7, Colour (0xff141416), 0, H, false);
    g.setGradientFill (asphalt);
    g.fillRect (0.0f, wallBot + 7.0f, W, H - wallBot - 7.0f);
    for (int i = 0; i < 2600; ++i)
    {
        g.setColour (Colours::white.withAlpha (0.03f + 0.05f * rnd.nextFloat()));
        g.fillRect (rnd.nextFloat() * W, wallBot + 7.0f + rnd.nextFloat() * (H - wallBot - 7.0f), 1.0f, 1.0f);
    }
    // faded parking-space lines
    g.setColour (Colour (0xffd9c34a).withAlpha (0.55f));
    for (float x : { 70.0f, 930.0f })
    {
        Path line;
        line.startNewSubPath (x, wallBot + 9.0f);
        line.lineTo (x - 26.0f, H);
        g.strokePath (line, PathStrokeType (5.0f));
    }
}

// ================================================================== the car
// Drawn in "reference" units (a 1400 px wide side view, ground at y = 555) and mapped to car
// coordinates (ground at y = 200) by T(). Proportions follow a typical early-2000s compact sedan:
// tall body, thick sloping hood, high beltline, short high trunk.
namespace
{
constexpr float kK = 0.46f;
inline Point<float> T (float x, float y) { return { (x - 5.0f) * kK, 200.0f - (555.0f - y) * kK }; }
inline float L (float v) { return v * kK; }   // a length

struct PB   // path builder in reference units
{
    Path p;
    PB& m (float x, float y) { p.startNewSubPath (T (x, y)); return *this; }
    PB& l (float x, float y) { p.lineTo (T (x, y)); return *this; }
    PB& q (float cx, float cy, float x, float y) { p.quadraticTo (T (cx, cy), T (x, y)); return *this; }
    PB& z() { p.closeSubPath(); return *this; }
    PB& arch (float cx, float cy, float r, float startX, float endX)
    {
        // wheel opening: from the right, over the top, to the left
        l (startX, cy + 6.0f);
        for (int i = 0; i <= 28; ++i)
        {
            const float a = -0.08f + (MathConstants<float>::pi + 0.16f) * (float) i / 28.0f;
            l (cx + r * std::cos (a), cy - r * std::sin (a));
        }
        return l (endX, cy + 6.0f);
    }
};

const Point<float> kRearWheel = T (1150, 465), kFrontWheel = T (295, 465);
const float kTyre = L (92);
const Point<float> kLidHinge = T (1228, 220);
const Point<float> kPlateBolt = T (1393, 352);
const Rectangle<float> kLidBox = Rectangle<float>::leftTopRightBottom (T (1215, 0).x, T (0, 185).y, T (1385, 0).x, T (0, 262).y);
const Rectangle<float> kPlateBox = Rectangle<float>::leftTopRightBottom (T (1378, 0).x, T (0, 338).y, T (1412, 0).x, T (0, 408).y);

Path silhouette()
{
    PB b;
    b.m (22, 497).q (6, 494, 6, 470).l (8, 420).q (10, 396, 34, 384)          // front bumper
     .q (46, 352, 84, 336)                                                   // nose
     .q (200, 292, 330, 271).q (400, 262, 434, 258)                          // hood up to the cowl
     .l (628, 146).q (650, 131, 700, 126)                                    // windshield
     .q (860, 111, 1010, 117).q (1046, 121, 1066, 138)                       // roof
     .l (1226, 214)                                                          // rear window
     .l (1335, 226).q (1362, 230, 1368, 250)                                 // trunk deck
     .l (1372, 330).q (1399, 334, 1401, 362).l (1401, 425).q (1399, 446, 1374, 452)   // rear bumper
     .arch (1150, 465, 120, 1272, 1028)
     .l (1020, 497).l (420, 497)
     .arch (295, 465, 120, 417, 173)
     .l (166, 502).z();
    return b.p;
}

Path lidPath()
{
    PB b;
    b.m (1226, 214).l (1335, 226).q (1360, 229, 1366, 240).l (1361, 252).l (1300, 245).l (1232, 233).z();
    return b.p;
}

void paintPaint (Graphics& g, const Path& p, Rectangle<float> b)
{
    // glossy black paint, evenly lit: only a gentle fall-off from the top surfaces to the sills
    ColourGradient paint (Colour (0xff2b2e35), 0, b.getY(), Colour (0xff111216), 0, b.getBottom(), false);
    paint.addColour (0.35, Colour (0xff1e2026));
    paint.addColour (0.70, Colour (0xff17191d));
    g.setGradientFill (paint);
    g.fillPath (p);
}

void drawWheel (Graphics& g, Point<float> c)
{
    ColourGradient tyre (Colour (0xff2a2b2e), c.x, c.y - kTyre, Colour (0xff070708), c.x, c.y + kTyre, false);
    g.setGradientFill (tyre);
    g.fillEllipse (c.x - kTyre, c.y - kTyre, kTyre * 2, kTyre * 2);
    g.setColour (Colour (0xff3a3b3f));
    g.drawEllipse (c.x - kTyre + 5, c.y - kTyre + 5, kTyre * 2 - 10, kTyre * 2 - 10, 1.0f);
    // plastic wheel cover, five-slot design
    const float hr = kTyre * 0.68f;
    ColourGradient cover (Colour (0xffe3e7ec), c.x - hr, c.y - hr, Colour (0xff6d747d), c.x + hr * 0.6f, c.y + hr, false);
    g.setGradientFill (cover);
    g.fillEllipse (c.x - hr, c.y - hr, hr * 2, hr * 2);
    g.setColour (Colour (0xff4b5058));
    g.drawEllipse (c.x - hr, c.y - hr, hr * 2, hr * 2, 1.2f);
    for (int k = 0; k < 5; ++k)
    {
        const float a = MathConstants<float>::twoPi * (float) k / 5.0f + 0.3f;
        Path slot;
        auto pt = [&] (float ang, float rad) { return Point<float> (c.x + std::cos (ang) * rad, c.y + std::sin (ang) * rad); };
        slot.startNewSubPath (pt (a - 0.20f, hr * 0.38f));
        slot.lineTo (pt (a - 0.42f, hr * 0.82f));
        slot.quadraticTo (pt (a, hr * 0.9f), pt (a + 0.42f, hr * 0.82f));
        slot.lineTo (pt (a + 0.20f, hr * 0.38f));
        slot.closeSubPath();
        g.setColour (Colour (0xff17191c));
        g.fillPath (slot);
        g.setColour (Colours::white.withAlpha (0.35f));
        g.strokePath (slot, PathStrokeType (0.7f));
    }
    g.setColour (Colour (0xffb7bec7));
    g.fillEllipse (c.x - 8, c.y - 8, 16, 16);
    g.setColour (Colour (0xff50565e));
    g.drawEllipse (c.x - 8, c.y - 8, 16, 16, 1.0f);
    for (int k = 0; k < 5; ++k)   // lug nuts
    {
        const float a = MathConstants<float>::twoPi * (float) k / 5.0f;
        g.setColour (Colour (0xff3c4148));
        g.fillEllipse (c.x + std::cos (a) * 4.5f - 1.2f, c.y + std::sin (a) * 4.5f - 1.2f, 2.4f, 2.4f);
    }
}

void drawBody (Graphics& g)
{
    const auto sil = silhouette();
    const auto b = sil.getBounds();

    // shadow on the asphalt
    {
        const auto c = T (700, 552);
        ColourGradient sh (Colours::black.withAlpha (0.75f), c.x, c.y - 6, Colours::black.withAlpha (0.0f), c.x, c.y + 14, false);
        g.setGradientFill (sh);
        g.fillEllipse (T (-10, 0).x, c.y - 12, L (1440), 26);
    }
    // wheel wells and wheels
    g.setColour (Colour (0xff050506));
    for (auto c : { kRearWheel, kFrontWheel })
    {
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (Rectangle<float> (c.x - L (130), c.y - L (130), L (260), L (130) + L (40)).toNearestInt());
        g.fillEllipse (c.x - L (121), c.y - L (121), L (242), L (242));
    }
    drawWheel (g, kRearWheel);
    drawWheel (g, kFrontWheel);

    paintPaint (g, sil, b);

    // black lower edge (rocker and bumper lips)
    g.setColour (Colour (0xff0a0a0c));
    { PB r; r.m (420, 486).l (1020, 486).l (1020, 498).l (420, 498).z(); g.fillPath (r.p); }
    { PB r; r.m (20, 484).l (168, 490).l (166, 503).l (22, 498).z(); g.fillPath (r.p); }

    // the trunk opening under the lid (seen when the lid jumps)
    g.setColour (Colour (0xff020203));
    g.fillPath (lidPath(), AffineTransform::translation (0, 2.0f));

    // window frame, then tinted glass with a sky reflection
    { PB d; d.m (498, 280).l (628, 152).q (650, 137, 700, 132).l (1008, 126).q (1042, 129, 1062, 146).l (1112, 238).z();
      g.setColour (Colour (0xff030304)); g.fillPath (d.p); }
    auto glass = [&] (const Path& p)
    {
        const auto gb = p.getBounds();
        ColourGradient gl (Colour (0xff414b5e), 0, gb.getY(), Colour (0xff0b0d12), 0, gb.getBottom(), false);
        gl.addColour (0.35, Colour (0xff1a1f2b));
        g.setGradientFill (gl);
        g.fillPath (p);
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);
        PB st; st.m (560, 285).l (640, 285).l (800, 120).l (720, 120).z();
        g.setColour (Colours::white.withAlpha (0.10f));
        g.fillPath (st.p);
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillPath (st.p, AffineTransform::translation (L (330), 0));
    };
    // windshield, seen almost edge-on: a sliver of glass between the hood and the roof
    { PB ws; ws.m (442, 261).l (624, 151).q (638, 141, 662, 136).l (640, 154).l (494, 272).z();
      const auto wb = ws.p.getBounds();
      ColourGradient wg (Colour (0xff6f8496), wb.getX(), wb.getBottom(), Colour (0xff2a3442), wb.getRight(), wb.getY(), false);
      wg.addColour (0.5, Colour (0xff46566a));
      g.setGradientFill (wg); g.fillPath (ws.p);
      g.setColour (Colours::white.withAlpha (0.22f));
      { PB e; e.m (446, 262).l (626, 152); g.strokePath (e.p, PathStrokeType (0.9f)); }
      g.setColour (Colour (0xff050506));
      { PB c; c.m (438, 262).l (500, 280); g.strokePath (c.p, PathStrokeType (2.2f)); }   // cowl trim
    }
    { PB w; w.m (526, 272).l (638, 162).q (654, 150, 690, 148).l (782, 146).l (782, 262).z(); glass (w.p); }
    { PB w; w.m (818, 144).l (986, 140).q (1010, 142, 1026, 156).l (1080, 232).l (818, 254).z(); glass (w.p); }
    { PB v; v.m (958, 141).l (962, 248); g.setColour (Colour (0xff050506)); g.strokePath (v.p, PathStrokeType (L (9))); }

    // door shut lines
    g.setColour (Colours::black.withAlpha (0.85f));
    {
        PB d;
        d.m (446, 282).q (428, 380, 440, 486);
        d.m (800, 266).l (800, 488);
        d.m (1110, 240).q (1128, 300, 1076, 350);
        g.strokePath (d.p, PathStrokeType (1.4f));
    }
    // lower body crease
    {
        PB c; c.m (425, 402).q (720, 397, 1026, 392);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.strokePath (c.p, PathStrokeType (1.0f));
        g.setColour (Colours::black.withAlpha (0.5f));
        g.strokePath (c.p, PathStrokeType (1.0f), AffineTransform::translation (0, 1.2f));
    }

    // door handles, mirror, fuel door, lock
    for (auto xy : { Point<float> (715, 298), Point<float> (1050, 282) })
    {
        const auto a = T (xy.x, xy.y);
        Rectangle<float> r (a.x, a.y, L (55), L (14));
        g.setColour (Colour (0xff0d0e11)); g.fillRoundedRectangle (r, 3.0f);
        g.setColour (Colours::white.withAlpha (0.25f)); g.drawLine (r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 0.8f);
    }
    { const auto lk = T (765, 328); g.setColour (Colour (0xff15171b)); g.fillEllipse (lk.x - 2, lk.y - 2, 4, 4); }
    { PB m; m.m (508, 282).q (494, 266, 508, 248).l (538, 240).q (560, 252, 548, 278).z();
      g.setColour (Colour (0xff0b0c0f)); g.fillPath (m.p); g.setColour (Colour (0xff6b7280).withAlpha (0.6f)); g.strokePath (m.p, PathStrokeType (0.8f)); }
    { const auto f = T (1180, 278); g.setColour (Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (f.x, f.y, L (44), L (34), 4, 1.0f); }

    // headlight: clear lens with the amber corner
    { PB h; h.m (50, 390).q (58, 362, 92, 352).l (160, 380).q (120, 394, 54, 394).z();
      ColourGradient hl (Colour (0xfff1f5fa), T (60, 360).x, T (0, 360).y, Colour (0xff7c8794), T (110, 0).x, T (0, 392).y, false);
      g.setGradientFill (hl); g.fillPath (h.p);
      PB a; a.m (104, 366).l (158, 381).q (132, 390, 104, 390).z();
      g.setColour (theme::amber.withAlpha (0.9f)); g.fillPath (a.p);
      g.setColour (Colour (0xff22252b)); g.strokePath (h.p, PathStrokeType (1.0f)); }
    // bumper detail: fog light and grille slot
    { const auto f = T (30, 445); g.setColour (Colour (0xff15171b)); g.fillEllipse (f.x - 3, f.y - 3, 6, 6); }
    g.setColour (Colours::black.withAlpha (0.8f));
    { PB s; s.m (12, 425).q (60, 430, 160, 432); g.strokePath (s.p, PathStrokeType (1.4f)); }

    // tail light
    { PB t; t.m (1318, 258).l (1366, 250).q (1372, 268, 1373, 294).l (1330, 284).q (1316, 272, 1318, 258).z();
      ColourGradient tl (Colour (0xffff5a4a), T (1330, 0).x, T (0, 258).y, Colour (0xff7a0b0b), T (1368, 0).x, T (0, 292).y, false);
      g.setGradientFill (tl); g.fillPath (t.p);
      g.setColour (Colour (0xffffc3b8).withAlpha (0.6f));
      { PB s; s.m (1324, 262).l (1362, 256); g.strokePath (s.p, PathStrokeType (1.2f)); }
      g.setColour (Colours::black.withAlpha (0.7f)); g.strokePath (t.p, PathStrokeType (1.0f)); }
    // rear bumper line
    g.setColour (Colours::black.withAlpha (0.8f));
    { PB s; s.m (1240, 330).l (1372, 332); g.strokePath (s.p, PathStrokeType (1.3f)); }

    // top edge highlight
    g.setColour (Colour (0xffaab4c4).withAlpha (0.35f));
    g.strokePath (sil, PathStrokeType (1.0f));
}

void drawLid (Graphics& g)
{
    const auto lp = lidPath();
    paintPaint (g, lp, Rectangle<float> (0, T (0, 120).y, 10, T (0, 500).y - T (0, 120).y));
    g.setColour (Colour (0xffaab4c4).withAlpha (0.5f));
    { PB s; s.m (1228, 215).l (1335, 227); g.strokePath (s.p, PathStrokeType (1.0f)); }
    g.setColour (Colours::black.withAlpha (0.9f));
    g.strokePath (lp, PathStrokeType (0.9f));
    // lip spoiler on posts
    PB posts;
    posts.m (1282, 200).l (1290, 200).l (1290, 226).l (1282, 226).z();
    posts.m (1340, 204).l (1348, 204).l (1348, 230).l (1340, 230).z();
    g.setColour (Colour (0xff0a0b0d));
    g.fillPath (posts.p);
    PB wing;
    wing.m (1250, 196).l (1370, 199).q (1384, 203, 1378, 212).l (1258, 210).q (1244, 205, 1250, 196).z();
    const auto wb = wing.p.getBounds();
    ColourGradient wg (Colour (0xff4a505b), 0, wb.getY(), Colour (0xff060607), 0, wb.getBottom(), false);
    g.setGradientFill (wg);
    g.fillPath (wing.p);
    g.setColour (Colour (0xffc1c9d6).withAlpha (0.5f));
    { PB s; s.m (1254, 197).l (1366, 200); g.strokePath (s.p, PathStrokeType (0.8f)); }
}

void drawPlate (Graphics& g)
{
    // seen almost edge-on from the side, hanging from its one remaining bolt
    PB p;
    p.m (1386, 346).l (1404, 350).l (1408, 402).l (1390, 398).z();
    const auto pb = p.p.getBounds();
    ColourGradient pg (Colour (0xfff3f0e6), pb.getX(), pb.getY(), Colour (0xffa7a399), pb.getRight(), pb.getBottom(), false);
    g.setGradientFill (pg);
    g.fillPath (p.p);
    g.setColour (Colour (0xff1c3f8a));
    { PB s; s.m (1390, 356).l (1403, 358); g.strokePath (s.p, PathStrokeType (1.6f)); }
    g.setColour (Colour (0xff222222));
    g.strokePath (p.p, PathStrokeType (0.9f));
    g.setColour (Colour (0xff9aa2ac));
    g.fillEllipse (kPlateBolt.x - 1.8f, kPlateBolt.y - 1.8f, 3.6f, 3.6f);
}
} // namespace

// ================================================================== CarView
CarView::CarView()
{
    setInterceptsMouseClicks (false, false);
}

void CarView::setRenderScale (float s)
{
    s = jlimit (1.0f, 3.0f, s);
    if (std::abs (s - renderScale) < 0.01f && body.isValid()) return;
    renderScale = s;
    renderImages();
}

void CarView::renderImages()
{
    const float s = renderScale;
    body = Image (Image::ARGB, roundToInt ((float) getWidth() * s), roundToInt ((float) getHeight() * s), true);
    {
        Graphics g (body);
        g.addTransform (AffineTransform::translation (kOx, kOy).scaled (s));
        drawBody (g);
    }
    auto crop = [s] (Rectangle<float> box, auto fn)
    {
        Image img (Image::ARGB, roundToInt (box.getWidth() * s), roundToInt (box.getHeight() * s), true);
        Graphics g (img);
        g.addTransform (AffineTransform::translation (-box.getX(), -box.getY()).scaled (s));
        fn (g);
        return img;
    };
    lid = crop (kLidBox, [] (Graphics& g) { drawLid (g); });
    plate = crop (kPlateBox, [] (Graphics& g) { drawPlate (g); });
}

bool CarView::update (const Input& in, float dt)
{
    const float sub = in.enabled ? jlimit (0.0f, 1.5f, in.sub) : 0.0f;
    const float rat = in.enabled ? jlimit (0.0f, 1.5f, in.rattle) : 0.0f;
    const float pl  = in.enabled ? jlimit (0.0f, 1.5f, in.plate) : 0.0f;
    const float k = 1.0f - std::exp (-dt / 0.05f);

    // body squats with the bass and shivers
    const float push = std::min (1.0f, sub * 1.4f) * (0.4f + in.woof);
    bounce += (push * 2.6f - bounce) * k;
    shakeX = (rnd.nextFloat() - 0.5f) * push * 0.9f;
    // the trunk lid jumps on its hinges; FLEX makes it twitchier
    const float lidAmt = std::min (1.0f, rat * 1.3f) * (0.35f + in.rattleAmt) * (0.6f + 0.6f * in.flex);
    lidAngle = (rnd.nextFloat() * 2.0f - 1.0f) * 1.6f * lidAmt;
    lidLift = rnd.nextFloat() * 2.2f * lidAmt;
    // the plate swings and buzzes
    const float plAmt = std::min (1.0f, pl * 0.8f + rat * 0.3f) * (0.25f + in.buzzAmt);
    plateAngle = (rnd.nextFloat() * 2.0f - 1.0f) * 9.0f * plAmt;
    // pressure waves out of the trunk
    ringPhase = std::fmod (ringPhase + dt * (0.8f + 1.6f * sub), 1.0f);
    ringAlpha += (std::min (1.0f, sub * 1.5f) * (1.0f - 0.4f * in.distance) - ringAlpha) * k;
    buzzAlpha = plAmt;

    const float now[8] = { bounce, shakeX, lidAngle, lidLift, plateAngle, ringAlpha > 0.01f ? ringPhase : 0.0f, ringAlpha, buzzAlpha };
    bool changed = false;
    for (int i = 0; i < 8; ++i)
        if (std::abs (now[i] - drawn[i]) > 0.01f) changed = true;
    if (! changed) return false;
    std::copy (now, now + 8, drawn);
    repaint();
    return true;
}

void CarView::paint (Graphics& g)
{
    const float inv = 1.0f / renderScale;
    // pressure waves behind the car
    if (ringAlpha > 0.01f)
    {
        const auto tc = T (1290, 250);
        const Point<float> c (kOx + tc.x, kOy + tc.y);
        for (int i = 0; i < 3; ++i)
        {
            const float t = std::fmod (ringPhase + (float) i / 3.0f, 1.0f);
            const float r = 30.0f + t * 150.0f;
            Path arc;
            arc.addCentredArc (c.x, c.y, r, r * 0.8f, 0.0f, 0.35f, 2.6f, true);
            g.setColour (theme::iceBlue.withAlpha (jmin (1.0f, ringAlpha * 0.9f) * (1.0f - t)));
            g.strokePath (arc, PathStrokeType (2.5f + 3.0f * (1.0f - t)));
        }
    }

    // body: squats with the bass and shivers
    // offsets snapped to whole physical pixels: the body image is then copied, not resampled
    g.setOpacity (1.0f);
    const float bx = std::round (shakeX * renderScale) * inv, byy = std::round (bounce * 0.6f * renderScale) * inv;
    g.drawImageTransformed (body, AffineTransform::scale (inv).translated (bx, byy));
    g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
    const float by = bounce;   // the trunk end moves a bit more than the body as a whole

    // trunk lid rotates a hair around its hinge and lifts off its latch
    {
        const auto hinge = Point<float> (kOx + kLidHinge.x, kOy + kLidHinge.y + by);
        auto t = AffineTransform::scale (inv).translated (kOx + kLidBox.getX() + shakeX, kOy + kLidBox.getY() + by - lidLift)
                     .rotated (degreesToRadians (-lidAngle), hinge.x, hinge.y);
        g.drawImageTransformed (lid, t);
    }
    // license plate swings from its bolt
    {
        const auto bolt = Point<float> (kOx + kPlateBolt.x + shakeX, kOy + kPlateBolt.y + by);
        auto t = AffineTransform::scale (inv).translated (kOx + kPlateBox.getX() + shakeX, kOy + kPlateBox.getY() + by)
                     .rotated (degreesToRadians (plateAngle), bolt.x, bolt.y);
        g.drawImageTransformed (plate, t);
    }
    // buzz marks around the plate
    if (buzzAlpha > 0.05f)
    {
        g.setColour (theme::labelWhite.withAlpha (jmin (0.9f, buzzAlpha)));
        const auto pz = T (1418, 372);
        const float x = kOx + pz.x, y = kOy + pz.y + by;
        for (int i = 0; i < 3; ++i)
        {
            Path z;
            const float yy = y + (float) i * 9.0f - 6.0f, len = 8.0f + 6.0f * buzzAlpha;
            z.startNewSubPath (x, yy);
            for (int s = 1; s <= 4; ++s) z.lineTo (x + len * (float) s / 4.0f, yy + ((s % 2) ? -2.5f : 2.5f));
            g.strokePath (z, PathStrokeType (1.3f));
        }
    }
}
} // namespace scene
