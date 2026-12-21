#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

class TerraLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
};

class TerraAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  public juce::ListBoxModel,
                                  private juce::Timer
{
public:
    explicit TerraAudioProcessorEditor (TerraAudioProcessor&);
    ~TerraAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    // ListBoxModel
    int getNumRows() override { return (int) filtered.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int lastRowSelected) override;

private:
    TerraAudioProcessor& processor;
    TerraLookAndFeel lnf;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    Knob cutoff, resonance, attack, decay, sustain, release, drive;
    Knob calor, brillo, movimiento, espacio, master;

    std::array<juce::TextButton, NumCategories> categoryButtons;
    juce::ListBox presetList { "presets", this };
    std::vector<int> filtered;
    int selectedCategory = -1; // -1 = ALL
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::TextButton fxChorusBtn, fxDelayBtn, fxReverbBtn, fxDriveBtn;
    juce::MidiKeyboardComponent keyboard;

    float meterLevel = 0.0f;
    float scaleX = 1.0f, scaleY = 1.0f;
    static constexpr int designWidth = 1400, designHeight = 800;
    double animPhase = 0.0;

    void setupKnob (Knob&, const char* paramId, const char* text, bool orange);
    void refreshFilter();
    void selectPreset (int presetIndex);
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TerraAudioProcessorEditor)
};
