#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// The street scene: a brick wall with the iced-out title, a parking lot, and an ordinary early-2000s
// four-door sedan whose trunk lid, license plate and body shake with the audio.
//
// Performance: the car is pre-rendered into three images (body, trunk lid, plate) whenever the
// window size changes. Each animation frame only draws those images with small offsets/rotations,
// so the cost per frame is tiny and nothing is drawn when the car is still.
namespace scene
{
// Draws the static backdrop (sky, wall, title, asphalt) into the top kSceneH pixels of the canvas.
void drawBackdrop (juce::Graphics&, float width);
constexpr float kSceneH = 392.0f;

class CarView : public juce::Component
{
public:
    CarView();
    void paint (juce::Graphics&) override;

    struct Input
    {
        float sub = 0, rattle = 0, plate = 0;      // live audio activity (0..1-ish)
        float woof = 0.6f, rattleAmt = 0.5f, buzzAmt = 0.35f, flex = 0.6f, distance = 0.3f;
        bool enabled = true;
    };
    // Advance the animation. Returns true when it repainted.
    bool update (const Input&, float dt);

    void setRenderScale (float s);   // physical pixels per canvas pixel (for crisp cached images)

    // The car's own coordinate system: about 650 wide, ground at y = 200, roof near y = 0.
    static constexpr float kOx = 128.0f, kOy = 46.0f;

private:
    void renderImages();

    float renderScale = 1.0f;
    juce::Image body, lid, plate;
    float bounce = 0, lidAngle = 0, lidLift = 0, plateAngle = 0, ringPhase = 0, ringAlpha = 0, buzzAlpha = 0, shakeX = 0;
    float drawn[8] {};
    juce::Random rnd { 7 };
};
} // namespace scene
