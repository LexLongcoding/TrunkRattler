#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

// The head unit's vacuum-fluorescent display: preset name (or the control being turned), input/output
// meters, limiter and sub indicators, and a four-band "spectrum" of what is rattling.
class Display : public juce::Component
{
public:
    Display();

    struct State
    {
        int program = 0;
        bool user = false;              // a user preset is loaded: show USR instead of the number
        juce::String presetName;
        juce::String paramName, paramValue;   // shown instead of the preset while a control is touched
        float inDb = -100, outDb = -100, grDb = 0;
        float sub = 0, panel = 0, plate = 0, out = 0;   // 0..1 band bars
    };
    // returns true when it repainted
    bool setState (const State&);

    std::function<void()> onNameClicked;

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

private:
    State st;
    int drawnKey[12] {};
    juce::String drawnText;
    juce::Rectangle<float> nameArea;
};
