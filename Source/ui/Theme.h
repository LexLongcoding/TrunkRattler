#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

// Colours, fonts and the early-2000s car-stereo LookAndFeel.
namespace theme
{
using juce::Colour;

inline const Colour plateDark  { 0xff15171b };   // faceplate plastic
inline const Colour plateMid   { 0xff262a31 };
inline const Colour plateHi    { 0xff4a515c };
inline const Colour chrome     { 0xffd9dee6 };
inline const Colour vfdBg      { 0xff03080c };
inline const Colour vfdCyan    { 0xff38e1ff };   // vacuum-fluorescent display blue
inline const Colour vfdDim     { 0xff0d2a33 };
inline const Colour iceBlue    { 0xff5ad1ff };   // button / knob illumination
inline const Colour amber      { 0xffffa21f };
inline const Colour hotRed     { 0xffff3a2e };
inline const Colour labelWhite { 0xffeef4ff };
inline const Colour sprayPink  { 0xffff2f9a };   // graffiti
inline const Colour sprayLime  { 0xffb6ff3b };

// Fonts live here (not in statics): released when the last editor closes, before the host tears down graphics.
struct Assets
{
    Assets();
    ~Assets();
    juce::Typeface::Ptr tag, hand, tech, mono;
    using Holder = juce::SharedResourcePointer<Assets>;
};
const Assets* assets();

juce::Font tagFont (float height);    // Sedgwick Ave Display - graffiti handstyle (title)
juce::Font handFont (float height);   // Sedgwick Ave - legible graffiti marker (labels)
juce::Font techFont (float height);   // Michroma - faceplate printing
juce::Font monoFont (float height);   // Share Tech Mono - display

// Fills a spray-painted graffiti word: outline, 3D drop, fill gradient, highlight, drips.
void graffitiText (juce::Graphics&, const juce::String&, juce::Rectangle<float> area, float height, float slant);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getPopupMenuFont() override { return monoFont (17.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;

private:
    // knurled knob bodies are drawn once per size and reused
    juce::Image knobBody (int diameter, bool big);
    std::map<int, juce::Image> bodyCache;
};
} // namespace theme
