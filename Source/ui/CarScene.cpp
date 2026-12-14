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

    // the title, sprayed on the wall
    theme::graffitiText (g, "Trunk Rattler", { 150.0f, 34.0f, W - 300.0f, 150.0f }, 120.0f, 0.06f);
    // small tags and stencil text
    g.setFont (theme::handFont (20.0f));
    g.setColour (theme::sprayLime.withAlpha (0.85f));
    g.drawText ("bass you can feel from the curb", Rectangle<float> (W - 330.0f, 186.0f, 300.0f, 24.0f), Justification::centredRight);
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

// ================================================================== the car (car coordinates: ground at y = 200)
namespace
{
const Point<float> kRearWheel { 530.0f, 156.0f }, kFrontWheel { 140.0f, 156.0f };
constexpr float kTyre = 44.0f;
const Point<float> kLidHinge { 566.0f, 80.0f };
const Point<float> kPlateBolt { 682.0f, 110.0f };
const Rectangle<float> kLidBox { 560.0f, 56.0f, 128.0f, 58.0f };
const Rectangle<float> kPlateBox { 672.0f, 102.0f, 24.0f, 42.0f };

void addArch (Path& p, Point<float> c, float r, float fromX, float toX)
{
    // from the right side over the top to the left side
    p.lineTo (fromX, 172.0f);
    for (int i = 0; i <= 24; ++i)
    {
        const float a = MathConstants<float>::pi * (float) i / 24.0f;
        p.lineTo (c.x + r * std::cos (a), c.y + 4.0f - r * 0.98f * std::sin (a));
    }
    p.lineTo (toX, 172.0f);
}

Path silhouette()
{
    Path p;
    p.startNewSubPath (20, 170);
    p.quadraticTo (6, 166, 6, 148);
    p.lineTo (8, 130);
    p.quadraticTo (10, 116, 34, 110);
    p.lineTo (100, 98);
    p.quadraticTo (170, 90, 212, 86);
    p.lineTo (298, 32);
    p.quadraticTo (312, 22, 340, 20);
    p.lineTo (460, 21);
    p.quadraticTo (482, 22, 498, 34);
    p.lineTo (566, 76);
    p.lineTo (650, 82);
    p.quadraticTo (672, 84, 676, 98);
    p.lineTo (680, 126);
    p.quadraticTo (682, 160, 672, 170);
    addArch (p, kRearWheel, 57.0f, 590.0f, 470.0f);
    addArch (p, kFrontWheel, 57.0f, 200.0f, 82.0f);
    p.closeSubPath();
    return p;
}

Path lidPath()
{
    Path p;
    p.startNewSubPath (566, 76);
    p.lineTo (650, 82);
    p.quadraticTo (672, 84, 676, 98);
    p.lineTo (678, 110);
    p.lineTo (665, 107);
    p.quadraticTo (652, 92, 604, 89);
    p.lineTo (570, 86);
    p.closeSubPath();
    return p;
}

void paintPaint (Graphics& g, const Path& p, Rectangle<float> b)
{
    // glossy black paint: dark body, sky reflection on the upper surfaces, street light along the shoulder
    ColourGradient paint (Colour (0xff3b404b), 0, b.getY(), Colour (0xff040405), 0, b.getBottom(), false);
    paint.addColour (0.30, Colour (0xff15171c));
    paint.addColour (0.42, Colour (0xff6c5876));     // dusk sky in the shoulder line
    paint.addColour (0.47, Colour (0xff111216));
    paint.addColour (0.75, Colour (0xff08090b));
    g.setGradientFill (paint);
    g.fillPath (p);
}

void drawWheel (Graphics& g, Point<float> c)
{
    // tyre
    ColourGradient tyre (Colour (0xff2a2b2e), c.x, c.y - kTyre, Colour (0xff070708), c.x, c.y + kTyre, false);
    g.setGradientFill (tyre);
    g.fillEllipse (c.x - kTyre, c.y - kTyre, kTyre * 2, kTyre * 2);
    g.setColour (Colour (0xff3a3b3f));
    g.drawEllipse (c.x - kTyre + 5, c.y - kTyre + 5, kTyre * 2 - 10, kTyre * 2 - 10, 1.0f);
    // plastic wheel cover, five-slot design
    const float hr = 29.0f;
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
        slot.startNewSubPath (pt (a - 0.20f, 11.0f));
        slot.lineTo (pt (a - 0.42f, 24.0f));
        slot.quadraticTo (pt (a, 26.0f), pt (a + 0.42f, 24.0f));
        slot.lineTo (pt (a + 0.20f, 11.0f));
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
}

void drawBody (Graphics& g)
{
    const auto sil = silhouette();
    const auto b = sil.getBounds();

    // shadow on the asphalt
    {
        ColourGradient sh (Colours::black.withAlpha (0.75f), 345, 198, Colours::black.withAlpha (0.0f), 345, 216, false);
        g.setGradientFill (sh);
        g.fillEllipse (-10, 188, 710, 26);
    }
    // wheel wells (dark) and wheels
    g.setColour (Colour (0xff050506));
    g.fillEllipse (kRearWheel.x - 54, kRearWheel.y - 52, 108, 104);
    g.fillEllipse (kFrontWheel.x - 54, kFrontWheel.y - 52, 108, 104);
    drawWheel (g, kRearWheel);
    drawWheel (g, kFrontWheel);

    paintPaint (g, sil, b);

    // the trunk opening under the lid (seen when the lid jumps)
    g.setColour (Colour (0xff020203));
    g.fillPath (lidPath(), AffineTransform::translation (0, 2.0f));

    // glass area: black window frame then tinted glass with a sky reflection
    Path dlo;
    dlo.startNewSubPath (216, 90); dlo.lineTo (298, 34); dlo.quadraticTo (312, 24, 338, 24); dlo.lineTo (458, 25);
    dlo.quadraticTo (480, 27, 494, 38); dlo.lineTo (556, 79); dlo.closeSubPath();
    g.setColour (Colour (0xff030304));
    g.fillPath (dlo);
    auto glass = [&] (Path p)
    {
        ColourGradient gl (Colour (0xff3d4658), 0, 28, Colour (0xff0b0d12), 0, 90, false);
        gl.addColour (0.35, Colour (0xff1a1f2b));
        g.setGradientFill (gl);
        g.fillPath (p);
        // diagonal reflection streak
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);
        g.setColour (Colours::white.withAlpha (0.10f));
        Path streak;
        streak.addQuadrilateral (260, 90, 300, 90, 380, 20, 340, 20);
        g.fillPath (streak);
        g.setColour (Colours::white.withAlpha (0.05f));
        streak.applyTransform (AffineTransform::translation (150, 0));
        g.fillPath (streak);
    };
    { Path w; w.startNewSubPath (224, 87); w.lineTo (300, 37); w.quadraticTo (310, 30, 330, 30); w.lineTo (390, 30); w.lineTo (390, 85); w.closeSubPath(); glass (w); }
    { Path w; w.startNewSubPath (404, 30); w.lineTo (458, 30); w.quadraticTo (474, 32, 484, 40); w.lineTo (512, 79); w.lineTo (404, 83); w.closeSubPath(); glass (w); }
    { Path w; w.startNewSubPath (494, 42); w.lineTo (546, 77); w.lineTo (521, 79); w.closeSubPath(); glass (w); }

    // door shut lines, belt and side molding
    g.setColour (Colours::black.withAlpha (0.85f));
    {
        Path d;
        d.startNewSubPath (214, 90); d.quadraticTo (208, 130, 212, 170);
        d.startNewSubPath (398, 84); d.lineTo (398, 172);
        d.startNewSubPath (514, 80); d.quadraticTo (520, 110, 474, 132);
        g.strokePath (d, PathStrokeType (1.4f));
    }
    g.setColour (Colour (0xff8d96a6).withAlpha (0.55f));
    g.drawLine (40, 107, 664, 99, 1.1f);                      // shoulder crease highlight
    g.setColour (Colour (0xff1e2026));
    g.fillRoundedRectangle (84, 136, 380, 5, 2.5f);          // body-side molding
    g.fillRoundedRectangle (588, 134, 80, 5, 2.5f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawLine (86, 136.5f, 462, 136.5f, 0.8f);

    // door handles, mirror, fuel door
    for (auto r : { Rectangle<float> (300, 108, 28, 7), Rectangle<float> (470, 104, 26, 7) })
    {
        g.setColour (Colour (0xff0d0e11)); g.fillRoundedRectangle (r, 3.0f);
        g.setColour (Colours::white.withAlpha (0.25f)); g.drawLine (r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 0.8f);
    }
    { Path m; m.startNewSubPath (222, 98); m.quadraticTo (213, 93, 218, 85); m.lineTo (238, 84); m.quadraticTo (246, 91, 236, 99); m.closeSubPath();
      g.setColour (Colour (0xff0b0c0f)); g.fillPath (m); g.setColour (Colour (0xff6b7280).withAlpha (0.6f)); g.strokePath (m, PathStrokeType (0.8f)); }
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (586, 104, 22, 16, 4, 1.0f);

    // headlight
    { Path h; h.startNewSubPath (10, 128); h.quadraticTo (14, 116, 36, 112); h.lineTo (64, 108); h.quadraticTo (60, 121, 44, 126); h.lineTo (14, 134); h.closeSubPath();
      ColourGradient hl (Colour (0xffe9eef5), 14, 112, Colour (0xff7c8794), 50, 130, false);
      g.setGradientFill (hl); g.fillPath (h); g.setColour (Colour (0xff22252b)); g.strokePath (h, PathStrokeType (1.0f)); }
    // amber side marker and front bumper intake
    g.setColour (theme::amber.withAlpha (0.85f));
    g.fillRoundedRectangle (18, 136, 10, 4, 2);
    g.setColour (Colours::black.withAlpha (0.8f));
    g.drawLine (14, 156, 70, 160, 2.0f);

    // tail light
    { Path t; t.startNewSubPath (640, 90); t.lineTo (673, 91); t.quadraticTo (678, 104, 679, 124); t.lineTo (650, 117); t.quadraticTo (640, 104, 640, 90); t.closeSubPath();
      ColourGradient tl (Colour (0xffff5a4a), 650, 92, Colour (0xff7a0b0b), 670, 122, false);
      g.setGradientFill (tl); g.fillPath (t);
      g.setColour (Colour (0xffffc3b8).withAlpha (0.6f)); g.drawLine (645, 95, 668, 96, 1.2f);
      g.setColour (Colours::black.withAlpha (0.7f)); g.strokePath (t, PathStrokeType (1.0f)); }
    // rear bumper line
    g.setColour (Colours::black.withAlpha (0.8f));
    g.drawLine (600, 150, 681, 148, 1.3f);

    // top edge highlight
    g.setColour (Colour (0xffaab4c4).withAlpha (0.35f));
    g.strokePath (sil, PathStrokeType (1.0f));
}

void drawLid (Graphics& g)
{
    const auto lp = lidPath();
    paintPaint (g, lp, Rectangle<float> (0, 10, 10, 160));
    g.setColour (Colour (0xffaab4c4).withAlpha (0.45f));
    g.drawLine (568, 77, 650, 83, 1.0f);
    g.setColour (Colours::black.withAlpha (0.9f));
    g.strokePath (lp, PathStrokeType (0.9f));
    // lip spoiler, very 2002
    Path posts;
    posts.addRectangle (612, 74, 4, 10);
    posts.addRectangle (652, 76, 4, 9);
    g.setColour (Colour (0xff0a0b0d));
    g.fillPath (posts);
    Path wing;
    wing.startNewSubPath (598, 72); wing.lineTo (666, 73); wing.quadraticTo (674, 75, 671, 80); wing.lineTo (604, 79); wing.quadraticTo (596, 77, 598, 72); wing.closeSubPath();
    ColourGradient wg (Colour (0xff4a505b), 0, 72, Colour (0xff060607), 0, 80, false);
    g.setGradientFill (wg);
    g.fillPath (wing);
    g.setColour (Colour (0xffc1c9d6).withAlpha (0.5f));
    g.drawLine (600, 72.5f, 664, 73.5f, 0.8f);
}

void drawPlate (Graphics& g)
{
    // seen almost edge-on from the side, hanging from its one remaining bolt
    Path p;
    p.startNewSubPath (678, 108); p.lineTo (688, 110); p.lineTo (690, 140); p.lineTo (680, 138); p.closeSubPath();
    ColourGradient pg (Colour (0xfff3f0e6), 680, 110, Colour (0xffa7a399), 690, 140, false);
    g.setGradientFill (pg);
    g.fillPath (p);
    g.setColour (Colour (0xff1c3f8a));
    g.drawLine (681, 113, 688, 114, 1.6f);
    g.setColour (Colour (0xff222222));
    g.strokePath (p, PathStrokeType (0.9f));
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
        const Point<float> c (kOx + 620.0f, kOy + 92.0f);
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
        const float x = kOx + 698.0f, y = kOy + 116.0f + by;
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
