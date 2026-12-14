#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;

namespace
{
struct KnobDef { const char* id; const char* label; bool big; Rectangle<int> box; };

// canvas layout (1000 x 760)
constexpr float kPlateY = 398.0f;
const Rectangle<int> kDisplay { 214, 424, 572, 122 };
constexpr int kButtonsY = 556, kRowY = 626, kRowH = 96;

KnobDef knobDef (int i)
{
    const int x0 = 22, w = 119;
    switch (i)
    {
        case 0: return { ids::woof, "WOOF", true, { 28, 420, 168, 168 } };
        case 1: return { ids::clip, "CLIP", true, { 804, 420, 168, 168 } };
        case 2: return { ids::rattle, "RATTLE", false, { x0 + w * 0, kRowY, w, kRowH } };
        case 3: return { ids::buzz, "BUZZ", false, { x0 + w * 1, kRowY, w, kRowH } };
        case 4: return { ids::flex, "FLEX", false, { x0 + w * 2, kRowY, w, kRowH } };
        case 5: return { ids::size, "TRUNK SIZE", false, { x0 + w * 3, kRowY, w, kRowH } };
        case 6: return { ids::distance, "DISTANCE", false, { x0 + w * 4, kRowY, w, kRowH } };
        case 7: return { ids::mix, "MIX", false, { x0 + w * 5, kRowY, w, kRowH } };
        case 8: return { ids::width, "WIDTH", false, { x0 + w * 6, kRowY, w, kRowH } };
        default: return { ids::output, "OUTPUT", false, { x0 + w * 7, kRowY, w, kRowH } };
    }
}
constexpr int kNumKnobs = 10;

const char* tooltipFor (const String& id)
{
    if (id == ids::woof) return "Subwoofer intensity: low-frequency weight and pressure";
    if (id == ids::clip) return "Amplifier overload, clipping and speaker breakup";
    if (id == ids::rattle) return "Panel vibration and loose objects in the trunk";
    if (id == ids::buzz) return "Metallic buzz: license plate, grille and trim";
    if (id == ids::flex) return "How much the rattles react to each bass hit";
    if (id == ids::size) return "Size and resonance of the trunk";
    if (id == ids::distance) return "From right beside the car to down the street";
    if (id == ids::mix) return "Dry / wet";
    if (id == ids::width) return "Stereo image";
    return "Output trim (a safety limiter always keeps peaks under -1 dBFS)";
}
}

TrunkRattlerEditor::TrunkRattlerEditor (TrunkRattlerProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (canvas);
    canvas.setOpaque (true);
    canvas.painter = [this] (Graphics& g)
    {
        if (background.isValid()) g.drawImage (background, Rectangle<float> (0, 0, (float) kW, (float) kH), RectanglePlacement::stretchToFit);
        else g.fillAll (theme::plateDark);
    };

    canvas.addAndMakeVisible (car);
    canvas.addAndMakeVisible (display);
    display.onNameClicked = [this] { showPresetMenu(); };

    for (int i = 0; i < kNumKnobs; ++i)
    {
        const auto def = knobDef (i);
        Knob k;
        k.id = def.id;
        k.slider = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox);
        k.slider->getProperties().set ("big", def.big);
        k.slider->setRotaryParameters (degreesToRadians (-135.0f), degreesToRadians (135.0f), true);
        k.slider->setVelocityBasedMode (false);
        k.slider->setMouseDragSensitivity (def.big ? 300 : 220);
        k.slider->setTitle (def.label);
        k.slider->setTooltip (tooltipFor (def.id));
        k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, def.id, *k.slider);
        const String id (def.id);
        k.slider->onDragStart = [this, id] { touchParameter (id); };
        k.slider->onValueChange = [this, id, s = k.slider.get()] { if (s->isMouseButtonDown() || s->isMouseOver()) touchParameter (id); };
        canvas.addAndMakeVisible (*k.slider);
        knobs.push_back (std::move (k));
    }

    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        auto* b = presetButtons.add (new TextButton (String (i + 1)));
        b->setTooltip (proc.getProgramName (i));
        b->onClick = [this, i] { proc.loadFactoryPreset (i); touchedId = {}; };
        canvas.addAndMakeVisible (b);
    }
    seekDown.onClick = [this] { proc.loadFactoryPreset ((proc.getCurrentProgram() + proc.getNumPrograms() - (proc.currentUserPreset().isEmpty() ? 1 : 0)) % proc.getNumPrograms()); touchedId = {}; };
    seekUp.onClick   = [this] { proc.loadFactoryPreset ((proc.getCurrentProgram() + (proc.currentUserPreset().isEmpty() ? 1 : 0)) % proc.getNumPrograms()); touchedId = {}; };
    seekDown.setTooltip ("Previous preset");
    seekUp.setTooltip ("Next preset");
    shakeButton.setTooltip ("Turn the car animation on or off");
    shakeButton.setClickingTogglesState (true);
    shakeButton.setToggleState (shakeEnabled(), dontSendNotification);
    shakeButton.onClick = [this] { proc.apvts.state.setProperty ("shake", shakeButton.getToggleState(), nullptr); };
    saveButton.setTooltip ("Save the current settings as a user preset");
    saveButton.onClick = [this] { showSaveDialog(); };
    for (auto* b : { &seekDown, &seekUp, &saveButton, &shakeButton }) canvas.addAndMakeVisible (b);

    layoutCanvas();

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);
    setResizeLimits (kW * 6 / 10, kH * 6 / 10, kW * 2, kH * 2);
    setSize (kW * 85 / 100, kH * 85 / 100);

    refresh (0.0f);
    startTimerHz (currentHz);
}

TrunkRattlerEditor::~TrunkRattlerEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TrunkRattlerEditor::layoutCanvas()
{
    canvas.setBounds (0, 0, kW, kH);
    car.setBounds (60, 126, 900, 272);
    display.setBounds (kDisplay);
    for (int i = 0; i < kNumKnobs; ++i)
    {
        auto box = knobDef (i).box;
        knobs[(size_t) i].slider->setBounds (knobDef (i).big ? box.withTrimmedBottom (22) : box);
    }
    const int bx = kDisplay.getX(), bw = kDisplay.getWidth() - 64;
    seekDown.setBounds (bx, kButtonsY, 40, 30);
    seekUp.setBounds (bx + bw - 40, kButtonsY, 40, 30);
    saveButton.setBounds (kDisplay.getRight() - 58, kButtonsY, 58, 30);
    const float pw = (float) (bw - 88) / (float) presetButtons.size();
    for (int i = 0; i < presetButtons.size(); ++i)
        presetButtons[i]->setBounds (roundToInt ((float) bx + 44.0f + pw * (float) i), kButtonsY, roundToInt (pw) - 4, 30);
    shakeButton.setBounds (kW - 92, 336, 76, 24);
}

void TrunkRattlerEditor::resized()
{
    const float s = (float) getWidth() / (float) kW;
    canvas.setTransform (AffineTransform::scale (s));
    renderBackground();
    canvas.repaint();
}

void TrunkRattlerEditor::paint (Graphics& g) { g.fillAll (Colours::black); }

void TrunkRattlerEditor::renderBackground()
{
    const float display = jlimit (1.0f, 3.0f, (float) Component::getApproximateScaleFactorForComponent (this));
    const float s = jlimit (1.0f, 3.0f, display * (float) getWidth() / (float) kW);
    bgScale = s;
    car.setRenderScale (s);
    background = Image (Image::RGB, roundToInt ((float) kW * s), roundToInt ((float) kH * s), false);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (s));

    g.fillAll (Colours::black);
    scene::drawBackdrop (g, (float) kW);

    // ---- the head unit faceplate
    auto plate = Rectangle<float> (10.0f, kPlateY, (float) kW - 20.0f, (float) kH - kPlateY - 10.0f);
    g.setColour (Colours::black);
    g.fillRect (0.0f, scene::kSceneH, (float) kW, (float) kH - scene::kSceneH);
    {
        Path body;
        body.addRoundedRectangle (plate, 18.0f);
        ColourGradient grad (theme::plateMid, 0, plate.getY(), theme::plateDark, 0, plate.getBottom(), false);
        grad.addColour (0.06, Colour (0xff353a43));
        g.setGradientFill (grad);
        g.fillPath (body);
        // fine plastic texture
        Random rnd (8);
        for (int i = 0; i < 5000; ++i)
        {
            g.setColour (Colours::white.withAlpha (0.012f + 0.02f * rnd.nextFloat()));
            g.fillRect (plate.getX() + rnd.nextFloat() * plate.getWidth(), plate.getY() + rnd.nextFloat() * plate.getHeight(), 1.0f, 1.0f);
        }
        // glossy top lip and chrome trim line
        g.setColour (Colours::white.withAlpha (0.18f));
        g.drawLine (plate.getX() + 18, plate.getY() + 1.5f, plate.getRight() - 18, plate.getY() + 1.5f, 1.5f);
        g.setColour (theme::chrome.withAlpha (0.35f));
        g.drawRoundedRectangle (plate.reduced (4.0f), 15.0f, 1.0f);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (plate, 18.0f, 2.0f);
    }

    // brand printing
    g.setFont (theme::techFont (8.5f));
    g.setColour (theme::labelWhite.withAlpha (0.7f));
    g.drawText ("TR-2K1  SUBWOOFER ENVIRONMENT PROCESSOR", Rectangle<float> ((float) kDisplay.getX(), kPlateY + 5.0f, 330.0f, 14.0f), Justification::left);
    g.setColour (theme::iceBlue.withAlpha (0.85f));
    g.drawText ("4 x 1000 W PEAK  MOSFET", Rectangle<float> ((float) kDisplay.getRight() - 240.0f, kPlateY + 5.0f, 240.0f, 14.0f), Justification::right);

    // display bezel
    {
        auto d = kDisplay.toFloat();
        g.setColour (Colours::black);
        g.fillRoundedRectangle (d.expanded (7.0f), 9.0f);
        ColourGradient bez (Colour (0xff6c7480), 0, d.getY() - 7, Colour (0xff15171a), 0, d.getBottom() + 7, false);
        g.setGradientFill (bez);
        g.drawRoundedRectangle (d.expanded (6.0f), 8.0f, 2.0f);
    }

    // knob labels: big ones under the knob, small ones under each knob
    for (int i = 0; i < kNumKnobs; ++i)
    {
        const auto def = knobDef (i);
        auto box = def.box.toFloat();
        auto lab = def.big ? Rectangle<float> (box.getX(), box.getBottom() - 22.0f, box.getWidth(), 28.0f)
                           : Rectangle<float> (box.getX(), box.getBottom() - 2.0f, box.getWidth(), 26.0f);
        g.setFont (theme::handFont (def.big ? 28.0f : 21.0f));
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawText (def.label, lab.translated (1.5f, 1.5f), Justification::centred, false);
        g.setColour (theme::labelWhite);
        g.drawText (def.label, lab, Justification::centred, false);
    }
    // silkscreened groups over the small knob row
    auto group = [&] (const String& name, int firstKnob, int lastKnob, Colour c)
    {
        const auto a = knobDef (firstKnob).box, b = knobDef (lastKnob).box;
        const float x0 = (float) a.getX() + 8.0f, x1 = (float) b.getRight() - 8.0f, y = (float) kRowY - 12.0f;
        g.setFont (theme::techFont (9.0f));
        const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), name) + 16.0f;
        const float cx = (x0 + x1) * 0.5f;
        g.setColour (c.withAlpha (0.6f));
        g.drawLine (x0, y, cx - tw * 0.5f, y, 1.0f);
        g.drawLine (cx + tw * 0.5f, y, x1, y, 1.0f);
        g.drawLine (x0, y, x0, y + 6.0f, 1.0f);
        g.drawLine (x1, y, x1, y + 6.0f, 1.0f);
        g.setColour (c);
        g.drawText (name, Rectangle<float> (cx - tw * 0.5f, y - 7.0f, tw, 14.0f), Justification::centred, false);
    };
    group ("TRUNK RATTLE", 2, 5, theme::iceBlue);
    group ("PERSPECTIVE", 6, 6, theme::amber);
    group ("OUTPUT MIXER", 7, 9, theme::iceBlue);
    g.setColour (theme::labelWhite.withAlpha (0.45f));
    g.drawText ("PRESET", Rectangle<float> ((float) kDisplay.getX(), (float) kButtonsY + 32.0f, (float) kDisplay.getWidth(), 14.0f), Justification::centred, false);
}

void TrunkRattlerEditor::showPresetMenu()
{
    PopupMenu m;
    const auto user = proc.currentUserPreset();
    m.addSectionHeader ("FACTORY");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        m.addItem (i + 1, String (i + 1).paddedLeft ('0', 2) + "  " + proc.getProgramName (i), true, user.isEmpty() && i == proc.getCurrentProgram());
    const auto files = proc.userPresetFiles();
    m.addSectionHeader ("USER");
    if (files.isEmpty()) m.addItem (-1, "(none yet - use SAVE)", false);
    for (int i = 0; i < files.size(); ++i)
        m.addItem (1000 + i, files[i].getFileNameWithoutExtension(), true, files[i].getFileNameWithoutExtension() == user);
    m.addSeparator();
    m.addItem (502, "Save current settings...", true, false);
    m.addItem (503, "Delete user preset \"" + user + "\"", user.isNotEmpty(), false);
    m.addItem (504, "Show presets folder", true, false);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (display).withParentComponent (nullptr),
                     [safe = Component::SafePointer<TrunkRattlerEditor> (this), files] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         auto& pr = safe->proc;
                         if (r >= 1000 && r - 1000 < files.size()) pr.loadUserPreset (files[r - 1000]);
                         else if (r == 502) { safe->showSaveDialog(); return; }
                         else if (r == 503)
                         {
                             pr.userPresetFolder().getChildFile (pr.currentUserPreset() + ".trpreset").moveToTrash();
                             pr.apvts.state.setProperty ("userPreset", "", nullptr);
                         }
                         else if (r == 504)
                         {
                             pr.userPresetFolder().createDirectory();
                             pr.userPresetFolder().startAsProcess();
                         }
                         else if (r >= 1 && r <= pr.getNumPrograms()) pr.loadFactoryPreset (r - 1);
                         safe->touchedId = {};
                     });
}

void TrunkRattlerEditor::showSaveDialog()
{
    saveDialog = std::make_unique<AlertWindow> ("Save preset", "Name for this preset:", MessageBoxIconType::NoIcon, this);
    const auto current = proc.currentUserPreset();
    saveDialog->addTextEditor ("name", current.isNotEmpty() ? current : String ("MY PRESET"));
    saveDialog->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveDialog->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveDialog->enterModalState (true, ModalCallbackFunction::create ([safe = Component::SafePointer<TrunkRattlerEditor> (this)] (int r)
    {
        if (safe == nullptr) return;
        if (r == 1 && safe->saveDialog != nullptr)
        {
            const auto name = safe->saveDialog->getTextEditorContents ("name").trim();
            if (! safe->proc.saveUserPreset (name))
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Save preset", "Could not save \"" + name + "\".");
            safe->touchedId = {};
        }
        safe->saveDialog.reset();
    }), false);
}

void TrunkRattlerEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = lastTick > 0.0 ? (float) jlimit (0.005, 0.25, (now - lastTick) * 0.001) : 1.0f / 30.0f;
    lastTick = now;
    refresh (dt);
}

void TrunkRattlerEditor::refresh (float dt)
{
    // Runs on the host's UI thread, so it only repaints what changed: the car when it moves, the display
    // when a segment changes. The static scene and faceplate are a cached image.
    const bool test = dt <= 0.0f;
    if (! test && ! animateWhenHidden && ! isShowing()) return;
    const double t0 = Time::getMillisecondCounterHiRes();
    if (test) dt = 1.0f / 30.0f;

    auto& ui = proc.ui;
    const float inPk = ui.inPeak.exchange (0.0f), outPk = ui.outPeak.exchange (0.0f), gr = ui.gainReduction.exchange (1.0f);
    const float subNow = ui.sub.exchange (0.0f), ratNow = ui.rattle.exchange (0.0f), plNow = ui.plate.exchange (0.0f);
    auto toDb = [] (float g) { return g > 1.0e-5f ? 20.0f * std::log10 (g) : -100.0f; };
    const float fall = 24.0f * dt;   // dB per frame of fall-back
    inDb = test ? toDb (inPk) : jmax (toDb (inPk), inDb - fall);
    outDb = test ? toDb (outPk) : jmax (toDb (outPk), outDb - fall);
    grDb = test ? toDb (gr) : jmin (toDb (gr), grDb + 12.0f * dt);
    const float rel = 1.0f - std::exp (-dt / 0.12f);
    auto follow = [&] (float& v, float x) { v = x > v ? x : v + (x - v) * rel; };
    follow (sub, subNow); follow (rattle, ratNow); follow (plate, plNow);

    const auto p = proc.readParams();
    scene::CarView::Input ci;
    ci.sub = sub; ci.rattle = rattle; ci.plate = plate;
    ci.woof = p.woof; ci.rattleAmt = p.rattle; ci.buzzAmt = p.buzz; ci.flex = p.flex; ci.distance = p.distance;
    ci.enabled = shakeEnabled();
    car.update (ci, dt);
    if (shakeButton.getToggleState() != ci.enabled) shakeButton.setToggleState (ci.enabled, dontSendNotification);

    Display::State ds;
    ds.program = proc.getCurrentProgram();
    const auto userName = proc.currentUserPreset();
    ds.user = userName.isNotEmpty();
    ds.presetName = ds.user ? userName.toUpperCase() : proc.getProgramName (ds.program);
    if (touchedId.isNotEmpty())
    {
        const bool dragging = std::any_of (knobs.begin(), knobs.end(), [this] (const Knob& k) { return touchedId == k.id && k.slider->isMouseButtonDown(); });
        if (dragging || Time::getMillisecondCounterHiRes() - touchedAt < 1400.0)
        {
            if (auto* prm = proc.apvts.getParameter (touchedId))
            {
                ds.paramName = prm->getName (16).toUpperCase();
                ds.paramValue = prm->getCurrentValueAsText().toUpperCase().replace (" %", "%");
                if (ds.paramValue.length() > 9) ds.paramValue = ds.paramValue.upToFirstOccurrenceOf (" ", false, false);
            }
        }
        else touchedId = {};
    }
    ds.inDb = inDb; ds.outDb = outDb; ds.grDb = grDb;
    ds.sub = jlimit (0.0f, 1.0f, sub * 1.3f);
    ds.panel = jlimit (0.0f, 1.0f, rattle * (0.5f + p.rattle));
    ds.plate = jlimit (0.0f, 1.0f, plate * (0.4f + p.buzz));
    ds.out = jlimit (0.0f, 1.0f, (outDb + 40.0f) / 40.0f);
    display.setState (ds);

    for (int i = 0; i < presetButtons.size(); ++i)
        if (presetButtons[i]->getToggleState() != (! ds.user && i == ds.program))
            presetButtons[i]->setToggleState (! ds.user && i == ds.program, dontSendNotification);

    if (! test)
    {
        // governor: if this machine is slow, animate less often instead of stalling the host's UI
        const double late = jmax (0.0, (double) dt * 1000.0 - 1000.0 / currentHz);
        workMsAvg = 0.9 * workMsAvg + 0.1 * ((Time::getMillisecondCounterHiRes() - t0) + late);
        const int wantHz = workMsAvg > 20.0 ? 12 : (workMsAvg > 10.0 ? 20 : 30);
        if (wantHz != currentHz) { currentHz = wantHz; startTimerHz (currentHz); }
    }
}
