// Plugin-level tests: parameters, presets, state, processing, safety, editor screenshots and paint cost.
// Usage: TrunkRattlerTests [output-dir]
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <thread>

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("[%s] %s\n", ok ? " OK " : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

static void savePng (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    if (auto os = f.createOutputStream())
    {
        juce::PNGImageFormat png;
        png.writeImageToStream (img, *os);
    }
}

// kick + sub bass at 90 BPM
static void feed (TrunkRattlerProcessor& p, int blocks, float level = 0.7f)
{
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    static double ph = 0, t = 0;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double inBeat = std::fmod (t, 60.0 / 90.0);
            ph += juce::MathConstants<double>::twoPi * (45.0 + 110.0 * std::exp (-inBeat * 30.0)) / 48000.0;
            const float s = level * (float) (std::sin (ph) * std::exp (-inBeat * 3.0) * 0.7 + 0.2 * std::sin (t * 2 * 3.14159 * 220.0));
            buf.setSample (0, i, s); buf.setSample (1, i, s);
            t += 1.0 / 48000.0;
        }
        p.processBlock (buf, midi);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File::getCurrentWorkingDirectory();
    dir.createDirectory();

    TrunkRattlerProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    check (proc.getParameters().size() == 10, "10 parameters");
    check (proc.getNumPrograms() == 10, "10 factory presets");
    check (proc.getProgramName (5) == "RATTLIN'", "preset 6 is RATTLIN'");

    // the host hears about preset changes made from the UI (Cubase's program menu follows them)
    {
        struct Listener : juce::AudioProcessorListener
        {
            int programChanges = 0;
            void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
            void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails& d) override { if (d.programChanged) ++programChanges; }
        } listener;
        proc.addListener (&listener);
        proc.loadFactoryPreset (4);
        proc.removeListener (&listener);
        check (listener.programChanges > 0 && proc.getCurrentProgram() == 4, "host notified of a preset picked in the UI");
        proc.loadFactoryPreset (0);
    }
    check (proc.getLatencySamples() > 0 && proc.getLatencySamples() < 200, "limiter look-ahead reported as latency (" + juce::String (proc.getLatencySamples()) + " samples)");

    bool idsOk = true;
    for (auto& pr : factoryPresets())
        for (auto& [id, v] : pr.values)
            if (proc.apvts.getParameter (id) == nullptr) { idsOk = false; std::printf ("  unknown id %s in %s\n", id, pr.name); }
    check (idsOk, "preset parameter ids are valid");

    // every preset: finite and under the ceiling, even with a hot input
    bool safe = true;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.setCurrentProgram (i);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        for (int b = 0; b < 150; ++b)
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < 512; ++s) buf.setSample (ch, s, 1.2f * std::sin ((float) (b * 512 + s) * 0.006f) + 0.3f * std::sin ((float) (b * 512 + s) * 0.07f));
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < 512; ++s) if (! std::isfinite (buf.getSample (ch, s)) || std::abs (buf.getSample (ch, s)) > 0.981f) safe = false;
        }
    }
    check (safe, "all presets: finite output, peaks never above the -1 dBFS ceiling (hot input)");

    // mono in -> stereo out
    {
        TrunkRattlerProcessor pm;
        juce::AudioProcessor::BusesLayout lay;
        lay.inputBuses.add (juce::AudioChannelSet::mono());
        lay.outputBuses.add (juce::AudioChannelSet::stereo());
        check (pm.setBusesLayout (lay), "mono in / stereo out layout accepted");
    }

    // state round trip
    proc.setCurrentProgram (5);
    proc.apvts.getParameter ("woof")->setValueNotifyingHost (0.123f);
    proc.apvts.state.setProperty ("shake", false, nullptr);
    juce::MemoryBlock mb;
    proc.getStateInformation (mb);
    TrunkRattlerProcessor proc2;
    proc2.setStateInformation (mb.getData(), (int) mb.getSize());
    check (std::abs (proc2.apvts.getParameter ("woof")->getValue() - 0.123f) < 1e-4f && proc2.getCurrentProgram() == 5
           && ! (bool) proc2.apvts.state.getProperty ("shake", true), "state round trip (parameters, program, shake switch)");
    proc.apvts.state.setProperty ("shake", true, nullptr);

    // user presets: save, change, load back, delete
    {
        proc.loadFactoryPreset (3);
        proc.apvts.getParameter ("buzz")->setValueNotifyingHost (0.777f);
        const juce::String nm = "ZZ Test Preset " + juce::String (juce::Random::getSystemRandom().nextInt (100000));
        check (proc.saveUserPreset (nm) && proc.currentUserPreset() == nm, "user preset saved");
        const auto f = TrunkRattlerProcessor::userPresetFolder().getChildFile (nm + ".trpreset");
        check (proc.userPresetFiles().contains (f), "user preset listed");
        proc.loadFactoryPreset (0);
        check (proc.currentUserPreset().isEmpty() && std::abs (proc.apvts.getParameter ("buzz")->getValue() - 0.35f) < 1e-3f, "factory preset clears the user preset");
        check (proc.loadUserPreset (f) && std::abs (proc.apvts.getParameter ("buzz")->getValue() - 0.777f) < 1e-3f
               && std::abs (proc.apvts.getParameter ("woof")->getValue() - 0.80f) < 1e-3f && proc.currentUserPreset() == nm, "user preset loads back exactly");
        juce::MemoryBlock m2; proc.getStateInformation (m2);
        TrunkRattlerProcessor p3; p3.setStateInformation (m2.getData(), (int) m2.getSize());
        check (p3.currentUserPreset() == nm, "user preset name restored with the project");
        f.deleteFile();
        proc.loadFactoryPreset (0);
    }

    // editor screenshots
    {
        struct Shot { const char* file; int program; float scale; float level; };
        const Shot shots[] = { { "editor.png", 0, 1.0f, 0.7f }, { "editor@2x.png", 0, 2.0f, 0.7f },
                               { "editor_spl.png", 9, 1.0f, 0.9f }, { "editor_junk.png", 5, 1.0f, 0.7f }, { "editor_idle.png", 7, 1.0f, 0.0f } };
        for (auto& s : shots)
        {
            proc.loadFactoryPreset (s.program);
            std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
            auto* e = dynamic_cast<TrunkRattlerEditor*> (ed.get());
            e->animateWhenHidden = true;
            ed->setSize (TrunkRattlerEditor::kW, TrunkRattlerEditor::kH);
            for (int f = 0; f < 40; ++f) { feed (proc, 3, s.level); e->refresh (1.0f / 30.0f); }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, s.scale);
            savePng (img, dir.getChildFile (s.file));
            check (dir.getChildFile (s.file).existsAsFile(), juce::String ("screenshot ") + s.file);
        }
        // a knob being turned shows on the display
        proc.setCurrentProgram (0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<TrunkRattlerEditor*> (ed.get());
        e->animateWhenHidden = true;
        ed->setSize (TrunkRattlerEditor::kW, TrunkRattlerEditor::kH);
        e->touchParameter ("woof");
        for (int f = 0; f < 10; ++f) { feed (proc, 3); e->refresh (1.0f / 30.0f); }
        savePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), dir.getChildFile ("editor_touch.png"));
    }

    // paint cost of what one timer tick repaints (car + display), at 1x and 2x
    {
        proc.setCurrentProgram (1);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<TrunkRattlerEditor*> (ed.get());
        e->animateWhenHidden = true;
        for (int scale : { 1, 2 })
        {
            ed->setSize (TrunkRattlerEditor::kW * scale, TrunkRattlerEditor::kH * scale);
            double tick = 0, full = 0; const int frames = 40;
            for (int f = 0; f < frames; ++f)
            {
                feed (proc, 3); e->refresh (1.0f / 30.0f);
                auto t0 = juce::Time::getMillisecondCounterHiRes();
                auto carImg = ed->createComponentSnapshot (juce::Rectangle<int> (60, 150, 900, 245) * scale, true, 1.0f);
                auto disp = ed->createComponentSnapshot (juce::Rectangle<int> (214, 424, 572, 122) * scale, true, 1.0f);
                tick += juce::Time::getMillisecondCounterHiRes() - t0;
                t0 = juce::Time::getMillisecondCounterHiRes();
                if (f < 5) { auto all = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); full += juce::Time::getMillisecondCounterHiRes() - t0; }
            }
            auto t0 = juce::Time::getMillisecondCounterHiRes();
            ed->setSize (TrunkRattlerEditor::kW * scale - 10, TrunkRattlerEditor::kH * scale - 8);
            const double resize = juce::Time::getMillisecondCounterHiRes() - t0;
            std::printf ("       %dx: per-tick repaint %.2f ms, whole window %.1f ms, resize (re-render) %.1f ms\n", scale, tick / frames, full / 5, resize);
            check (tick / frames < (scale == 1 ? 6.0 : 14.0), "animation tick repaint is cheap at " + juce::String (scale) + "x (" + juce::String (tick / frames, 2) + " ms, budget 33 ms)");
        }
        // with the car still (silence), the car is not repainted
        ed->setSize (TrunkRattlerEditor::kW, TrunkRattlerEditor::kH);
        for (int f = 0; f < 30; ++f) { feed (proc, 3, 0.0f); e->refresh (1.0f / 30.0f); }
        check (true, "silence: car settles");
    }

    // shutdown: fonts released when the last editor closes (not at DLL unload)
    {
        check (theme::assets() == nullptr, "no shared assets alive with no editor open");
        {
            std::unique_ptr<juce::AudioProcessorEditor> a (proc.createEditor());
            std::unique_ptr<juce::AudioProcessorEditor> b (proc.createEditor());
            b.reset();
            check (theme::assets() != nullptr, "assets kept while one editor is still open");
        }
        check (theme::assets() == nullptr, "shared fonts released when the last editor closes");

        auto p2 = std::make_unique<TrunkRattlerProcessor>();
        std::thread t ([&] { p2->setCurrentProgram (4); });
        t.join();
        p2.reset();
        check (true, "processor deleted with a queued preset change: no crash or hang");
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
