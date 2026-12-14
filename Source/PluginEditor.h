#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/CarScene.h"
#include "ui/Display.h"

class TrunkRattlerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kW = 1000, kH = 760;

    explicit TrunkRattlerEditor (TrunkRattlerProcessor&);
    ~TrunkRattlerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // advance the animation by dt seconds (the timer calls this; tests call it directly)
    void refresh (float dt);
    bool animateWhenHidden = false;   // tests render the editor without putting it on screen
    void touchParameter (const juce::String& id) { touchedId = id; touchedAt = juce::Time::getMillisecondCounterHiRes(); }

private:
    void timerCallback() override;
    void renderBackground();
    void layoutCanvas();
    void showPresetMenu();
    void showSaveDialog();
    std::unique_ptr<juce::AlertWindow> saveDialog;
    bool shakeEnabled() const { return (bool) proc.apvts.state.getProperty ("shake", true); }

    theme::Assets::Holder assets;   // first: fonts outlive everything that draws with them
    TrunkRattlerProcessor& proc;
    theme::LookAndFeel lnf;

    struct Canvas : juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    } canvas;

    juce::TooltipWindow tooltipWindow { this, 700 };
    scene::CarView car;
    Display display;

    struct Knob
    {
        const char* id;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::vector<Knob> knobs;
    juce::OwnedArray<juce::TextButton> presetButtons;
    juce::TextButton seekDown { "<<" }, seekUp { ">>" }, saveButton { "SAVE" }, shakeButton { "SHAKE" };

    juce::Image background;
    float bgScale = 1.0f;

    juce::String touchedId;
    double touchedAt = 0.0, lastTick = 0.0;
    float inDb = -100, outDb = -100, grDb = 0, sub = 0, rattle = 0, plate = 0;
    double workMsAvg = 0.0;
    int currentHz = 30;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrunkRattlerEditor)
};
