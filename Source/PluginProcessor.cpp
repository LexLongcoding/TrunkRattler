#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

namespace
{
const char* const kIds[10] = { ids::woof, ids::rattle, ids::buzz, ids::clip, ids::flex,
                               ids::distance, ids::size, ids::mix, ids::width, ids::output };
}

TrunkRattlerProcessor::TrunkRattlerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRUNKRATTLER", params::createLayout())
{
    for (int i = 0; i < 10; ++i)
        ptr[i] = apvts.getRawParameterValue (kIds[i]);
}

bool TrunkRattlerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void TrunkRattlerProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setParams (readParams());
    setLatencySamples (engine.latencySamples());
}

trk::Params TrunkRattlerProcessor::readParams() const
{
    auto v = [this] (int i) { return ptr[i]->load (std::memory_order_relaxed); };
    trk::Params p;
    p.woof     = v (0) * 0.01f;
    p.rattle   = v (1) * 0.01f;
    p.buzz     = v (2) * 0.01f;
    p.clip     = v (3) * 0.01f;
    p.flex     = v (4) * 0.01f;
    p.distance = v (5) * 0.01f;
    p.size     = v (6) * 0.01f;
    p.mix      = v (7) * 0.01f;
    p.width    = v (8) * 0.01f;
    p.outputDb = v (9);
    return p;
}

void TrunkRattlerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();

    int filled = inCh;
    if (inCh == 1 && outCh > 1) { buffer.copyFrom (1, 0, buffer, 0, 0, n); filled = 2; }
    for (int ch = filled; ch < outCh; ++ch) buffer.clear (ch, 0, n);

    engine.setParams (readParams());
    float* l = buffer.getWritePointer (0);
    float* r = outCh > 1 ? buffer.getWritePointer (1) : nullptr;
    engine.process (l, r, n);

    // peak-hold style: the UI reads and decays these
    auto bump = [] (std::atomic<float>& a, float v) { if (v > a.load (std::memory_order_relaxed)) a.store (v, std::memory_order_relaxed); };
    const auto& m = engine.meters;
    bump (ui.inPeak, m.inPeak);
    bump (ui.outPeak, m.outPeak);
    bump (ui.sub, m.sub);
    bump (ui.rattle, m.rattle);
    bump (ui.plate, m.plate);
    if (m.gainReduction < ui.gainReduction.load (std::memory_order_relaxed)) ui.gainReduction.store (m.gainReduction, std::memory_order_relaxed);
}

// ------------------------------------------------------------------ programs
int TrunkRattlerProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String TrunkRattlerProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String (factoryPresets()[(size_t) i].name) : juce::String();
}

void TrunkRattlerProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    // Some hosts call this from the audio thread or re-send the current program after restoring a project.
    // Presets are always applied on the message thread, and the current program is not re-applied.
    if (i == currentProgram && pendingProgram.load() < 0) return;
    if (juce::MessageManager::existsAndIsCurrentThread()) { applyProgram (i); return; }
    pendingProgram.store (i);
    triggerAsyncUpdate();
}

void TrunkRattlerProcessor::handleAsyncUpdate()
{
    const int i = pendingProgram.exchange (-1);
    if (i >= 0) applyProgram (i);
}

void TrunkRattlerProcessor::applyProgram (int i)
{
    currentProgram = i;
    apvts.state.setProperty ("userPreset", "", nullptr);
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& [id, value] : factoryPresets()[(size_t) i].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    // tell the host the program changed, so its own preset list (e.g. Cubase's program menu) follows the UI
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
}

// ------------------------------------------------------------------ user presets
juce::File TrunkRattlerProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("LexLongcoding").getChildFile ("Trunk Rattler").getChildFile ("Presets");
}

juce::Array<juce::File> TrunkRattlerProcessor::userPresetFiles() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.trpreset");
    files.sort();
    return files;
}

bool TrunkRattlerProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim()).substring (0, 40);
    if (name.isEmpty()) return false;
    const auto dir = userPresetFolder();
    if (! dir.createDirectory()) return false;
    juce::XmlElement xml ("TRUNKRATTLERPRESET");
    xml.setAttribute ("name", name);
    xml.setAttribute ("version", 1);
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", rp->getParameterID());
            e->setAttribute ("value", rp->convertFrom0to1 (rp->getValue()));
        }
    if (! xml.writeTo (dir.getChildFile (name + ".trpreset"))) return false;
    apvts.state.setProperty ("userPreset", name, nullptr);
    return true;
}

bool TrunkRattlerProcessor::loadUserPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("TRUNKRATTLERPRESET")) return false;
    // parameters not in the file go back to their defaults
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
        if (auto* rp = apvts.getParameter (e->getStringAttribute ("id")))
            rp->setValueNotifyingHost (rp->convertTo0to1 ((float) e->getDoubleAttribute ("value")));
    apvts.state.setProperty ("userPreset", xml->getStringAttribute ("name", f.getFileNameWithoutExtension()), nullptr);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    return true;
}

// ------------------------------------------------------------------ state
void TrunkRattlerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TrunkRattlerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
            updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
        }
}

juce::AudioProcessorEditor* TrunkRattlerProcessor::createEditor() { return new TrunkRattlerEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TrunkRattlerProcessor(); }
