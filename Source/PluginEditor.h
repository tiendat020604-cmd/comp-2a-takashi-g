#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class Comp2ALookAndFeel : public juce::LookAndFeel_V4
{
public:
    Comp2ALookAndFeel() = default;

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;
};

class VuMeterComponent : public juce::Component
{
public:
    VuMeterComponent() = default;

    void setGainReductionDb (float newGrDb);
    void paint (juce::Graphics& g) override;

private:
    float displayedGrDb = 0.0f;
};

class Comp2AAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit Comp2AAudioProcessorEditor (Comp2AAudioProcessor&);
    ~Comp2AAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawScrew (juce::Graphics& g, float cx, float cy, float radius) const;
    void drawJewelLamp (juce::Graphics& g, float cx, float cy, float radius, bool isOn) const;

    Comp2AAudioProcessor& audioProcessor;
    Comp2ALookAndFeel customLookAndFeel;

    VuMeterComponent vuMeter;

    juce::Slider gainSlider;
    juce::Slider peakReductionSlider;
    juce::ToggleButton modeToggle;
    juce::ToggleButton bypassToggle;

    juce::Label gainValueLabel;
    juce::Label prValueLabel;

    // Destroy attachments BEFORE components above
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> prAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    float smoothedMeterGr = 0.0f;
    bool lastLimitState   = false;
    bool lastBypassState  = false;
    juce::String lastGainText;
    juce::String lastPrText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Comp2AAudioProcessorEditor)
};
