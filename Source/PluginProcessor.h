#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class Comp2AAudioProcessor : public juce::AudioProcessor
{
public:
    Comp2AAudioProcessor();
    ~Comp2AAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    float getCurrentGainReductionDb() const noexcept
    {
        return currentGrDb.load (std::memory_order_relaxed);
    }

    static constexpr const char* kPeakReductionId = "peakReduction";
    static constexpr const char* kGainId          = "gain";
    static constexpr const char* kLimitModeId     = "limitMode";
    static constexpr const char* kBypassId        = "bypass";

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::atomic<float>* peakReductionParam = nullptr;
    std::atomic<float>* gainParam          = nullptr;
    std::atomic<float>* limitModeParam     = nullptr;
    std::atomic<float>* bypassParam        = nullptr;

    std::atomic<float> currentGrDb { 0.0f };

    double currentSampleRate = 48000.0;

    // Sidechain 1-pole high-pass (~100 Hz)
    float hpCoeff   = 0.98f;
    float hpPrevIn  = 0.0f;
    float hpPrevOut = 0.0f;

    // Dual-stage T4B optical ballistics
    float attFastCoeff = 0.0f;
    float attSlowCoeff = 0.0f;
    float relFastCoeff = 0.0f;
    float relSlowCoeff = 0.0f;

    float grFastDb = 0.0f;
    float grSlowDb = 0.0f;

    // Smoothed controls to prevent zipper noise and clicks
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedGainDb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedActive;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Comp2AAudioProcessor)
};
