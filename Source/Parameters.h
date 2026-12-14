#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ids
{
inline constexpr const char* woof     = "woof";
inline constexpr const char* rattle   = "rattle";
inline constexpr const char* buzz     = "buzz";
inline constexpr const char* clip     = "clip";
inline constexpr const char* flex     = "flex";
inline constexpr const char* distance = "distance";
inline constexpr const char* size     = "trunk_size";
inline constexpr const char* mix      = "mix";
inline constexpr const char* width    = "width";
inline constexpr const char* output   = "output";
}

namespace params
{
using namespace juce;

inline std::unique_ptr<AudioParameterFloat> percent (const char* id, const char* name, float def, float hi = 100.0f)
{
    return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, hi, 0.1f), def,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; }));
}

inline AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (percent (ids::woof, "Woof", 60.0f));
    l.add (percent (ids::rattle, "Rattle", 50.0f));
    l.add (percent (ids::buzz, "Buzz", 35.0f));
    l.add (percent (ids::clip, "Clip", 40.0f));
    l.add (percent (ids::flex, "Flex", 60.0f));
    l.add (percent (ids::distance, "Distance", 30.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::size, 1 }, "Trunk Size", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int)
            {
                const char* name = v < 25.0f ? "COUPE" : (v < 50.0f ? "COMPACT" : (v < 75.0f ? "SEDAN" : "FULL SIZE"));
                return String (roundToInt (v)) + " % " + name;
            })));
    l.add (percent (ids::mix, "Mix", 100.0f));
    l.add (percent (ids::width, "Width", 100.0f, 200.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::output, 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; })));
    return l;
}
} // namespace params
