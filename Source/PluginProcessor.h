#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "dsp/RattleEngine.h"

class TrunkRattlerProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    TrunkRattlerProcessor();
    ~TrunkRattlerProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Trunk Rattler"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.3; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    trk::Params readParams() const;

    // ---- user presets: one .trpreset file (XML) per preset in the user's app-data folder
    static juce::File userPresetFolder();
    juce::Array<juce::File> userPresetFiles() const;
    bool saveUserPreset (const juce::String& name);          // message thread
    bool loadUserPreset (const juce::File&);                 // message thread
    void loadFactoryPreset (int i) { if (juce::isPositiveAndBelow (i, getNumPrograms())) applyProgram (i); }   // message thread, always re-applies
    juce::String currentUserPreset() const { return apvts.state.getProperty ("userPreset", "").toString(); }

    // Live values for the UI, written by the audio thread (relaxed atomics, no locks)
    struct UiMeters
    {
        std::atomic<float> inPeak { 0 }, outPeak { 0 }, gainReduction { 1 };
        std::atomic<float> sub { 0 }, rattle { 0 }, plate { 0 };
    } ui;

private:
    void handleAsyncUpdate() override;
    void applyProgram (int);

    trk::RattleEngine engine;
    std::atomic<int> pendingProgram { -1 };
    int currentProgram = 0;
    std::atomic<float>* ptr[10] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrunkRattlerProcessor)
};
