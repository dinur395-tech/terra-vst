#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour bgDark   { 0xff050807 };
    const juce::Colour panel    { 0xff0b100e };
    const juce::Colour panelEdge{ 0xff1d2b24 };
    const juce::Colour emerald  { 0xff00e68c };
    const juce::Colour emeraldDim{ 0xff0a5c3d };
    const juce::Colour orange   { 0xffff7a1a };
    const juce::Colour textMain { 0xffe8f2ec };
    const juce::Colour textDim  { 0xff8fa398 };

    void panelRect (juce::Graphics& g, juce::Rectangle<float> r, float radius = 10.0f)
    {
        g.setColour (panel);
        g.fillRoundedRectangle (r, radius);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (r, radius, 1.0f);
    }
}

void TerraLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    const bool isOrange = (bool) slider.getProperties().getWithDefault ("orange", false);
    const juce::Colour accent = isOrange ? orange : emerald;
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // glow
    g.setColour (accent.withAlpha (0.18f));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    // track arc
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff22302a));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // value arc
    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // body
    auto body = juce::Rectangle<float> (centre.x - radius * 0.72f, centre.y - radius * 0.72f,
                                        radius * 1.44f, radius * 1.44f);
    juce::ColourGradient grad (juce::Colour (0xff2a332f), body.getTopLeft(),
                               juce::Colour (0xff0a0d0c), body.getBottomRight(), false);
    g.setGradientFill (grad);
    g.fillEllipse (body);
    g.setColour (juce::Colour (0xff3a4741));
    g.drawEllipse (body, 1.0f);
    // pointer
    const float px1 = centre.x + std::sin (angle) * radius * 0.38f;
    const float py1 = centre.y - std::cos (angle) * radius * 0.38f;
    const float px2 = centre.x + std::sin (angle) * radius * 0.62f;
    const float py2 = centre.y - std::cos (angle) * radius * 0.62f;
    g.setColour (textMain);
    g.drawLine (px1, py1, px2, py2, 2.5f);
}

TerraAudioProcessorEditor::TerraAudioProcessorEditor (TerraAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setupKnob (cutoff, "cutoff", "CUTOFF", false);
    setupKnob (resonance, "resonance", "RESONANCE", true);
    setupKnob (attack, "attack", "ATTACK", false);
    setupKnob (decay, "decay", "DECAY", false);
    setupKnob (sustain, "sustain", "SUSTAIN", false);
    setupKnob (release, "release", "RELEASE", true);
    setupKnob (drive, "drive", "DRIVE", true);
    setupKnob (calor, "calor", "CALOR", false);
    setupKnob (brillo, "brillo", "BRILLO", false);
    setupKnob (movimiento, "movimiento", "MOVIMIENTO", false);
    setupKnob (espacio, "espacio", "ESPACIO", true);
    setupKnob (master, "master", "MASTER", false);

    for (int i = 0; i < NumCategories; ++i)
    {
        auto& b = categoryButtons[(size_t) i];
        b.setButtonText (TerraAudioProcessor::categoryName (i));
        b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
        b.onClick = [this, i]
        {
            selectedCategory = (selectedCategory == i) ? -1 : i;
            refreshFilter();
            repaint();
        };
        addAndMakeVisible (b);
    }

    presetList.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    presetList.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    presetList.setRowHeight (24);
    addAndMakeVisible (presetList);

    prevButton.onClick = [this] { selectPreset (juce::jmax (0, processor.getCurrentPreset() - 1)); };
    nextButton.onClick = [this] { selectPreset (juce::jmin ((int) TerraAudioProcessor::presets.size() - 1,
                                                             processor.getCurrentPreset() + 1)); };
    for (auto* b : { &prevButton, &nextButton })
    {
        b->setColour (juce::TextButton::buttonColourId, panel);
        b->setColour (juce::TextButton::textColourOffId, textMain);
        addAndMakeVisible (b);
    }

    auto setupFx = [this] (juce::TextButton& b, std::atomic<bool>& flag)
    {
        b.setButtonText ("ON");
        b.setColour (juce::TextButton::buttonColourId, emeraldDim);
        b.setColour (juce::TextButton::textColourOffId, textMain);
        b.onClick = [&b, &flag]
        {
            const bool now = ! flag.load();
            flag.store (now);
            b.setButtonText (now ? "ON" : "OFF");
            b.setColour (juce::TextButton::buttonColourId, now ? emeraldDim : juce::Colour (0xff222222));
        };
        addAndMakeVisible (b);
    };
    setupFx (fxChorusBtn, processor.fxChorus);
    setupFx (fxDelayBtn, processor.fxDelay);
    setupFx (fxReverbBtn, processor.fxReverb);
    setupFx (fxDriveBtn, processor.fxDrive);

    keyboard.setAvailableRange (36, 84);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe9e6df));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff11151a));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff2a2f2c));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, emerald.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, orange.withAlpha (0.65f));
    addAndMakeVisible (keyboard);

    refreshFilter();
    setResizable (true, true);
    if (auto* constrainer = getConstrainer())
    {
        constrainer->setSizeLimits (980, 560, 2100, 1200);
        constrainer->setFixedAspectRatio ((double) designWidth / (double) designHeight);
    }
    setSize (juce::jlimit (980, 2100, processor.editorWidth.load()),
             juce::jlimit (560, 1200, processor.editorHeight.load()));
    startTimerHz (30);
}

TerraAudioProcessorEditor::~TerraAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void TerraAudioProcessorEditor::setupKnob (Knob& k, const char* paramId, const char* text, bool isOrange)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.slider.getProperties().set ("orange", isOrange);
    addAndMakeVisible (k.slider);
    k.label.setText (text, juce::dontSendNotification);
    k.label.setFont (juce::Font (11.0f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, textDim);
    k.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramId, k.slider);
}

void TerraAudioProcessorEditor::refreshFilter()
{
    filtered.clear();
    const auto& presets = TerraAudioProcessor::presets;
    for (int i = 0; i < (int) presets.size(); ++i)
        if (selectedCategory < 0 || presets[(size_t) i].category == selectedCategory)
            filtered.push_back (i);
    presetList.updateContent();
    const int current = processor.getCurrentPreset();
    for (int row = 0; row < (int) filtered.size(); ++row)
        if (filtered[(size_t) row] == current)
        {
            presetList.selectRow (row, false, true);
            break;
        }
}

void TerraAudioProcessorEditor::selectPreset (int presetIndex)
{
    processor.applyPreset (presetIndex);
    refreshFilter();
    repaint();
}

void TerraAudioProcessorEditor::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool)
{
    if (row < 0 || row >= (int) filtered.size()) return;
    const int idx = filtered[(size_t) row];
    const auto& preset = TerraAudioProcessor::presets[(size_t) idx];
    const bool isCurrent = idx == processor.getCurrentPreset();
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (2.0f, 1.0f);
    if (isCurrent)
    {
        juce::ColourGradient grad (emeraldDim, bounds.getTopLeft(),
                                   juce::Colour (0xff06301f), bounds.getBottomRight(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, 5.0f);
        g.setColour (emerald);
        g.fillRect (bounds.getX(), bounds.getY() + 3.0f, 3.0f, bounds.getHeight() - 6.0f);
    }
    g.setColour (isCurrent ? textMain : textDim);
    g.setFont (juce::Font (12.0f * (float) height / 24.0f));
    g.drawText (preset.name, bounds.reduced (10.0f, 0.0f).withTrimmedRight (64.0f),
                juce::Justification::centredLeft);
    g.setColour (isCurrent ? emerald : textDim.withAlpha (0.7f));
    g.setFont (juce::Font (10.0f * (float) height / 24.0f, juce::Font::bold));
    g.drawText (TerraAudioProcessor::categoryName (preset.category),
                bounds.reduced (6.0f, 0.0f), juce::Justification::centredRight);
}

void TerraAudioProcessorEditor::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < (int) filtered.size())
        selectPreset (filtered[(size_t) row]);
}

void TerraAudioProcessorEditor::selectedRowsChanged (int lastRowSelected)
{
    if (lastRowSelected >= 0 && lastRowSelected < (int) filtered.size()
        && filtered[(size_t) lastRowSelected] != processor.getCurrentPreset())
        selectPreset (filtered[(size_t) lastRowSelected]);
}

void TerraAudioProcessorEditor::timerCallback()
{
    const float peak = processor.outPeak.load();
    meterLevel = juce::jmax (peak, meterLevel * 0.88f);
    animPhase += 1.0 / 30.0;
    auto scaled = [this] (int x, int y, int w, int h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * scaleX), juce::roundToInt (y * scaleY),
                                     juce::roundToInt (w * scaleX), juce::roundToInt (h * scaleY));
    };
    repaint (scaled (300, 130, 800, 230));   // display waves
    repaint (scaled (1010, 20, 260, 90));    // meter
    repaint (scaled (740, 486, 400, 138));   // dembow bars
}

void TerraAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (14);
    // top bar
    auto top = area.removeFromTop (96);
    prevButton.setBounds (top.getX() + 800, top.getY() + 8, 30, 26);
    nextButton.setBounds (top.getX() + 836, top.getY() + 8, 30, 26);
    master.slider.setBounds (top.getRight() - 120, top.getY() - 4, 86, 86);
    master.label.setBounds (top.getRight() - 120, top.getY() + 78, 86, 16);

    area.removeFromTop (10);
    auto left = area.removeFromLeft (272);
    auto right = area.removeFromRight (252);
    area.removeFromLeft (12);
    area.removeFromRight (12);
    auto center = area;

    // left: categories then preset list
    left.removeFromTop (30); // CATEGORIES label (painted)
    for (int i = 0; i < NumCategories; ++i)
        categoryButtons[(size_t) i].setBounds (left.removeFromTop (27).reduced (4, 1));
    left.removeFromTop (28); // PRESETS label (painted)
    presetList.setBounds (left);

    // right: FX toggles
    auto fx = right;
    fx.removeFromTop (118);                       // EFFECTS + EQ (painted)
    fxChorusBtn.setBounds (fx.removeFromTop (64).removeFromRight (56).reduced (4, 18));
    fxDelayBtn.setBounds  (fx.removeFromTop (84).removeFromRight (56).reduced (4, 18));
    fxReverbBtn.setBounds (fx.removeFromTop (84).removeFromRight (56).reduced (4, 18));
    fxDriveBtn.setBounds  (fx.removeFromTop (84).removeFromRight (56).reduced (4, 18));

    // center: display, knob row, macro row, keyboard
    center.removeFromTop (238); // display (painted)
    auto knobRow = center.removeFromTop (128);
    Knob* knobs[] = { &cutoff, &resonance, &attack, &decay, &sustain, &release, &drive };
    const int kw = knobRow.getWidth() / 7;
    for (int i = 0; i < 7; ++i)
    {
        auto cell = knobRow.removeFromLeft (kw);
        knobs[i]->slider.setBounds (cell.removeFromTop (100).reduced (6, 2));
        knobs[i]->label.setBounds (cell);
    }
    auto macroRow = center.removeFromTop (138);
    macroRow.removeFromTop (22);
    auto macroArea = macroRow.removeFromLeft (macroRow.getWidth() * 52 / 100);
    Knob* macros[] = { &calor, &brillo, &movimiento, &espacio };
    const int mw = macroArea.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto cell = macroArea.removeFromLeft (mw);
        macros[i]->slider.setBounds (cell.removeFromTop (92).reduced (8, 2));
        macros[i]->label.setBounds (cell);
    }
    center.removeFromTop (8);
    keyboard.setBounds (center);
}

void TerraAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scaleX, scaleY));
    // background: near-black with emerald/orange glows
    juce::ColourGradient bg (juce::Colour (0xff0a120e), 0.0f, 0.0f,
                             bgDark, (float) designWidth, (float) designHeight, false);
    g.setGradientFill (bg);
    g.fillAll();
    g.setColour (emerald.withAlpha (0.06f));
    g.fillEllipse (-160.0f, -120.0f, 560.0f, 380.0f);
    g.setColour (orange.withAlpha (0.05f));
    g.fillEllipse ((float) designWidth - 420.0f, 60.0f, 520.0f, 360.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (juce::Rectangle<float> (0.0f, 0.0f, (float) designWidth, (float) designHeight).reduced (6.0f), 16.0f, 1.5f);

    const auto& preset = TerraAudioProcessor::presets[(size_t) processor.getCurrentPreset()];

    // ---- top bar: logo mark + TERRA ----
    {
        juce::Path mountain;
        mountain.startNewSubPath (44.0f, 92.0f);
        mountain.lineTo (84.0f, 34.0f);
        mountain.lineTo (108.0f, 66.0f);
        mountain.lineTo (124.0f, 48.0f);
        mountain.lineTo (152.0f, 92.0f);
        mountain.closeSubPath();
        g.setColour (emerald);
        g.strokePath (mountain, juce::PathStrokeType (2.5f));
        g.setColour (orange);
        g.fillEllipse (128.0f, 30.0f, 12.0f, 12.0f);

        juce::ColourGradient titleGrad (juce::Colour (0xfff4f7f5), 170.0f, 24.0f,
                                        juce::Colour (0xff9fb3a8), 170.0f, 84.0f, false);
        titleGrad.addColour (0.85, orange);
        g.setGradientFill (titleGrad);
        g.setFont (juce::Font (64.0f, juce::Font::bold));
        g.drawText ("TERRA", 168, 18, 360, 72, juce::Justification::centredLeft);
        g.setColour (emerald.withAlpha (0.7f));
        g.fillRect (172, 96, 300, 2);
        g.setColour (orange.withAlpha (0.7f));
        g.fillRect (472, 96, 60, 2);
    }

    // ---- current preset box ----
    {
        auto box = juce::Rectangle<float> (742.0f, 20.0f, 300.0f, 82.0f);
        panelRect (g, box, 10.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("CURRENT PRESET", box.reduced (16.0f, 8.0f), juce::Justification::topLeft);
        g.setColour (textMain);
        g.setFont (juce::Font (preset.name.size() > 24 ? 19.0f : 26.0f, juce::Font::bold));
        g.drawText (preset.name, box.reduced (16.0f, 0.0f).withTrimmedTop (24.0f),
                    juce::Justification::topLeft);
        g.setFont (juce::Font (12.0f));
        g.setColour (textDim);
        g.drawText ("Reggaeton  -  ", box.reduced (16.0f, 0.0f).withTrimmedTop (56.0f),
                    juce::Justification::topLeft);
        g.setColour (emerald);
        g.drawText (juce::String (TerraAudioProcessor::categoryName (preset.category))
                        + "  -  " + TerraAudioProcessor::subEngineName (preset.category, preset.subEngine)
                        + "  -  1024 SOUNDS",
                    box.reduced (16.0f, 0.0f).withTrimmedTop (56.0f).withTrimmedLeft (86.0f),
                    juce::Justification::topLeft);
    }

    // ---- output meter ----
    {
        auto meter = juce::Rectangle<float> (1062.0f, 44.0f, 190.0f, 16.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("OUTPUT", meter.translated (0.0f, 20.0f), juce::Justification::topLeft);
        const int segments = 24;
        const int lit = (int) (juce::jlimit (0.0f, 1.0f, meterLevel) * (float) segments);
        for (int i = 0; i < segments; ++i)
        {
            auto seg = juce::Rectangle<float> (meter.getX() + (float) i * (meter.getWidth() / segments),
                                               meter.getY(), meter.getWidth() / segments - 2.0f, 14.0f);
            g.setColour (i < lit ? (i > segments - 5 ? orange : emerald)
                                 : juce::Colour (0xff1c2621));
            g.fillRoundedRectangle (seg, 2.0f);
        }
    }

    // ---- left panel ----
    {
        auto left = juce::Rectangle<float> (14.0f, 120.0f, 272.0f, (float) designHeight - 134.0f);
        panelRect (g, left, 12.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("CATEGORIES", left.reduced (14.0f, 10.0f), juce::Justification::topLeft);
        if (selectedCategory >= 0)
        {
            auto hl = juce::Rectangle<float> (left.getX() + 6.0f,
                                              left.getY() + 30.0f + (float) selectedCategory * 27.0f,
                                              left.getWidth() - 12.0f, 25.0f);
            juce::ColourGradient grad (emeraldDim, hl.getTopLeft(),
                                       juce::Colour (0xff06301f), hl.getBottomRight(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (hl, 6.0f);
            g.setColour (emerald);
            g.fillRect (hl.getX(), hl.getY() + 3.0f, 3.0f, hl.getHeight() - 6.0f);
        }
        g.setFont (juce::Font (13.0f, juce::Font::bold));
        for (int i = 0; i < NumCategories; ++i)
        {
            g.setColour (i == selectedCategory ? emerald : textDim);
            g.drawText (TerraAudioProcessor::categoryName (i),
                        left.getX() + 26.0f, left.getY() + 30.0f + (float) i * 27.0f + 4.0f,
                        160.0f, 18.0f, juce::Justification::topLeft);
        }
        const float presetsY = left.getY() + 30.0f + (float) NumCategories * 27.0f + 6.0f;
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("PRESETS", left.getX() + 14.0f, presetsY, 120.0f, 16.0f, juce::Justification::topLeft);
        g.setColour (emerald);
        g.drawText (juce::String ((int) filtered.size()),
                    left.getRight() - 74.0f, presetsY, 60.0f, 16.0f, juce::Justification::topRight);
    }

    // ---- center display: waves over sunset mountains ----
    {
        auto disp = juce::Rectangle<float> (298.0f, 120.0f, 838.0f, 220.0f);
        panelRect (g, disp, 12.0f);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (disp.toNearestInt().reduced (2));

        juce::ColourGradient sky (juce::Colour (0xff04120c), disp.getTopLeft(),
                                  juce::Colour (0xff1a0d05), disp.getBottomRight(), false);
        g.setGradientFill (sky);
        g.fillRect (disp);
        // sunset glow
        g.setColour (orange.withAlpha (0.35f));
        g.fillEllipse (disp.getRight() - 300.0f, disp.getY() + 60.0f, 240.0f, 150.0f);
        g.setColour (orange.withAlpha (0.8f));
        g.fillEllipse (disp.getRight() - 196.0f, disp.getY() + 108.0f, 34.0f, 34.0f);
        // mountains
        juce::Path mtn;
        mtn.startNewSubPath (disp.getX(), disp.getBottom());
        mtn.lineTo (disp.getX() + 180.0f, disp.getY() + 110.0f);
        mtn.lineTo (disp.getX() + 320.0f, disp.getY() + 160.0f);
        mtn.lineTo (disp.getX() + 500.0f, disp.getY() + 84.0f);
        mtn.lineTo (disp.getX() + 650.0f, disp.getY() + 150.0f);
        mtn.lineTo (disp.getRight() - 90.0f, disp.getY() + 96.0f);
        mtn.lineTo (disp.getRight(), disp.getBottom());
        mtn.closeSubPath();
        g.setColour (juce::Colour (0xff060b09).withAlpha (0.88f));
        g.fillPath (mtn);
        // layered waves
        for (int layer = 0; layer < 5; ++layer)
        {
            juce::Path wave;
            const float midY = disp.getCentreY() + 18.0f;
            const float amp = 26.0f + (float) layer * 13.0f;
            for (float x = 0.0f; x <= disp.getWidth(); x += 6.0f)
            {
                const float t = x / disp.getWidth();
                const float env = std::sin (t * juce::MathConstants<float>::pi);
                const float y = midY + std::sin (t * 9.0f + (float) animPhase * 1.6f + (float) layer * 0.9f)
                                       * amp * env;
                if (x == 0.0f) wave.startNewSubPath (disp.getX() + x, y);
                else wave.lineTo (disp.getX() + x, y);
            }
            const bool isOrange = layer == 2;
            g.setColour ((isOrange ? orange : emerald).withAlpha (0.28f + 0.14f * (float) layer));
            g.strokePath (wave, juce::PathStrokeType (layer == 2 ? 2.4f : 1.4f));
        }
        // centre line
        g.setColour (orange.withAlpha (0.55f));
        g.fillRect (disp.getX(), disp.getCentreY() + 17.0f, disp.getWidth(), 1.0f);
        // labels
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText (juce::String ("OSC  ") + TerraAudioProcessor::categoryName (preset.category),
                    disp.reduced (16.0f, 12.0f), juce::Justification::topLeft);
        g.drawText ("VOICES 32   UNISON", disp.reduced (16.0f, 12.0f), juce::Justification::topRight);
    }

    // ---- filter / envelope captions ----
    g.setColour (textDim);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText ("FILTER", 330, 342, 120, 14, juce::Justification::centredLeft);
    g.drawText ("ENVELOPE", 660, 342, 120, 14, juce::Justification::centred);

    // ---- macro panel + dembow pattern ----
    {
        auto panelArea = juce::Rectangle<float> (298.0f, 486.0f, 838.0f, 138.0f);
        panelRect (g, panelArea, 12.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("MACROS", panelArea.reduced (16.0f, 8.0f), juce::Justification::topLeft);
        g.drawText ("DEMBOW PATTERN", panelArea.getX() + 452.0f, panelArea.getY() + 8.0f,
                    160.0f, 14.0f, juce::Justification::topLeft);
        const float heights[16] = { 0.45f, 0.3f, 0.62f, 0.5f, 0.85f, 0.95f, 0.4f, 0.3f,
                                    0.55f, 0.9f, 0.6f, 0.42f, 0.3f, 0.25f, 0.2f, 0.15f };
        const int activeStep = (int) (animPhase * 4.0) % 16;
        for (int i = 0; i < 16; ++i)
        {
            const float bx = panelArea.getX() + 452.0f + (float) i * 22.0f;
            const float bh = heights[i] * 74.0f;
            const float by = panelArea.getBottom() - 26.0f - bh;
            g.setColour (i == activeStep ? orange
                                         : (i % 4 == 2 ? orange.withAlpha (0.65f) : emerald.withAlpha (0.8f)));
            for (float yy = by; yy < panelArea.getBottom() - 26.0f; yy += 7.0f)
                g.fillRoundedRectangle (bx, yy, 15.0f, 4.5f, 1.5f);
            g.setColour (textDim);
            g.setFont (juce::Font (9.0f));
            g.drawText (juce::String (i + 1), (int) bx - 2, (int) panelArea.getBottom() - 22,
                        19, 12, juce::Justification::centred);
        }
    }

    // ---- right FX panel ----
    {
        auto fx = juce::Rectangle<float> (1148.0f, 120.0f, 252.0f, 446.0f);
        panelRect (g, fx, 12.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText ("EFFECTS", fx.reduced (16.0f, 12.0f), juce::Justification::topLeft);
        g.setColour (emerald);
        g.drawText ("FX ON", fx.reduced (16.0f, 12.0f), juce::Justification::topRight);

        auto row = [&g, &fx] (float y, float h, const char* title)
        {
            auto r = juce::Rectangle<float> (fx.getX() + 10.0f, y, fx.getWidth() - 20.0f, h);
            g.setColour (juce::Colour (0xff0d130f));
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (panelEdge);
            g.drawRoundedRectangle (r, 8.0f, 1.0f);
            g.setColour (textMain);
            g.setFont (juce::Font (12.0f, juce::Font::bold));
            g.drawText (title, r.reduced (14.0f, 10.0f), juce::Justification::topLeft);
            return r;
        };
        // EQ row with curve
        auto eq = row (fx.getY() + 38.0f, 80.0f, "EQ");
        juce::Path curve;
        const float pts[6] = { 0.55f, 0.35f, 0.45f, 0.28f, 0.4f, 0.2f };
        for (int i = 0; i < 6; ++i)
        {
            const float px = eq.getX() + 16.0f + (float) i * (eq.getWidth() - 32.0f) / 5.0f;
            const float py = eq.getY() + 34.0f + pts[i] * 34.0f;
            if (i == 0) curve.startNewSubPath (px, py); else curve.lineTo (px, py);
            g.setColour (emerald);
            g.fillEllipse (px - 3.0f, py - 3.0f, 6.0f, 6.0f);
        }
        g.setColour (emerald.withAlpha (0.8f));
        g.strokePath (curve, juce::PathStrokeType (1.6f));
        g.setColour (textDim);
        g.setFont (juce::Font (9.0f, juce::Font::bold));
        g.drawText ("LOW        MID        HIGH", eq.reduced (14.0f, 4.0f), juce::Justification::bottomLeft);

        row (fx.getY() + 118.0f, 64.0f, "CHORUS");
        row (fx.getY() + 182.0f, 84.0f, "DELAY");
        row (fx.getY() + 266.0f, 84.0f, "REVERB");
        row (fx.getY() + 350.0f, 84.0f, "SATURATION");
        g.setColour (textDim);
        g.setFont (juce::Font (10.0f));
        g.drawText ("MOVIMIENTO", fx.getX() + 24.0f, fx.getY() + 146.0f, 140.0f, 14.0f, juce::Justification::topLeft);
        g.drawText ("ESPACIO", fx.getX() + 24.0f, fx.getY() + 222.0f, 140.0f, 14.0f, juce::Justification::topLeft);
        g.drawText ("ESPACIO", fx.getX() + 24.0f, fx.getY() + 306.0f, 140.0f, 14.0f, juce::Justification::topLeft);
        g.drawText ("CALOR + DRIVE", fx.getX() + 24.0f, fx.getY() + 390.0f, 140.0f, 14.0f, juce::Justification::topLeft);
    }

}
