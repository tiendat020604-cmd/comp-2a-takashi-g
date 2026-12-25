#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <algorithm>

Comp2AAudioProcessor::Comp2AAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    peakReductionParam = apvts.getRawParameterValue (kPeakReductionId);
    gainParam          = apvts.getRawParameterValue (kGainId);
    limitModeParam     = apvts.getRawParameterValue (kLimitModeId);
    bypassParam        = apvts.getRawParameterValue (kBypassId);
}

Comp2AAudioProcessor::~Comp2AAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout Comp2AAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kPeakReductionId, 1 },
        "Peak Reduction",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kGainId, 1 },
        "Gain",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kLimitModeId, 1 },
        "Limit Mode",
        false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kBypassId, 1 },
        "Bypass",
        false));

    return { params.begin(), params.end() };
}

const juce::String Comp2AAudioProcessor::getName() const { return JucePlugin_Name; }
bool Comp2AAudioProcessor::acceptsMidi() const { return false; }
bool Comp2AAudioProcessor::producesMidi() const { return false; }
bool Comp2AAudioProcessor::isMidiEffect() const { return false; }
double Comp2AAudioProcessor::getTailLengthSeconds() const { return 1.0; }

int Comp2AAudioProcessor::getNumPrograms() { return 1; }
int Comp2AAudioProcessor::getCurrentProgram() { return 0; }
void Comp2AAudioProcessor::setCurrentProgram (int) {}
const juce::String Comp2AAudioProcessor::getProgramName (int) { return {}; }
void Comp2AAudioProcessor::changeProgramName (int, const juce::String&) {}

void Comp2AAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = (sampleRate > 0.0) ? sampleRate : 48000.0;
    const float sr = static_cast<float> (currentSampleRate);

    // 1-pole high-pass at ~100 Hz for sidechain detector
    const float fc = 100.0f;
    hpCoeff = std::exp (-2.0f * juce::MathConstants<float>::pi * fc / sr);
    hpPrevIn = 0.0f;
    hpPrevOut = 0.0f;

    // Dual-stage T4B optical attack/release time constants
    auto coeffFromSec = [sr] (float sec) -> float
    {
        return std::exp (-1.0f / std::max (1.0f, sec * sr));
    };

    attFastCoeff = coeffFromSec (0.008f);  // ~8 ms fast optical attack
    attSlowCoeff = coeffFromSec (0.025f);  // ~25 ms secondary attack
    relFastCoeff = coeffFromSec (0.070f);  // ~70 ms fast recovery stage
    relSlowCoeff = coeffFromSec (0.850f);  // ~850 ms memory tail stage

    grFastDb = 0.0f;
    grSlowDb = 0.0f;
    currentGrDb.store (0.0f, std::memory_order_relaxed);

    const float initGainDb = (gainParam != nullptr) ? (gainParam->load() * 0.24f) : 0.0f;
    const float initPr     = (peakReductionParam != nullptr) ? peakReductionParam->load() : 0.0f;
    const float initActive = (bypassParam != nullptr && bypassParam->load() >= 0.5f) ? 0.0f : 1.0f;

    smoothedGainDb.reset (currentSampleRate, 0.020);
    smoothedGainDb.setCurrentAndTargetValue (initGainDb);

    smoothedPr.reset (currentSampleRate, 0.020);
    smoothedPr.setCurrentAndTargetValue (initPr);

    smoothedActive.reset (currentSampleRate, 0.015);
    smoothedActive.setCurrentAndTargetValue (initActive);
}

void Comp2AAudioProcessor::releaseResources() {}

bool Comp2AAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    if (outSet != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void Comp2AAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples == 0 || totalNumInputChannels == 0)
        return;

    const float targetPr     = (peakReductionParam != nullptr) ? peakReductionParam->load() : 0.0f;
    const float targetGainDb = (gainParam != nullptr) ? (gainParam->load() * 0.24f) : 0.0f;
    const bool  isLimit      = (limitModeParam != nullptr) && (limitModeParam->load() >= 0.5f);
    const bool  isBypassed   = (bypassParam != nullptr) && (bypassParam->load() >= 0.5f);

    smoothedPr.setTargetValue (targetPr);
    smoothedGainDb.setTargetValue (targetGainDb);
    smoothedActive.setTargetValue (isBypassed ? 0.0f : 1.0f);

    const float slope = isLimit ? 0.9f : (2.0f / 3.0f);
    constexpr float knee  = 10.0f;
    constexpr float drive = 0.65f;

    float* leftPtr  = buffer.getWritePointer (0);
    float* rightPtr = (totalNumInputChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    float blockMaxGr = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float dryL = leftPtr[n];
        const float dryR = (rightPtr != nullptr) ? rightPtr[n] : dryL;

        // Stereo-linked sidechain mono sum -> 100 Hz 1-pole HPF
        const float scIn = (rightPtr != nullptr) ? 0.5f * (dryL + dryR) : dryL;
        const float scHp = hpCoeff * (hpPrevOut + scIn - hpPrevIn);
        hpPrevIn  = scIn;
        hpPrevOut = std::isfinite (scHp) ? scHp : 0.0f;

        const float pr        = smoothedPr.getNextValue();
        const float makeupDb  = smoothedGainDb.getNextValue();
        const float activeMix = smoothedActive.getNextValue();

        // Detector envelope in dBFS
        const float envLevel = std::max (std::abs (hpPrevOut), 1.0e-5f);
        const float envDb    = 20.0f * std::log10 (envLevel);

        float targetGrDb = 0.0f;
        if (pr > 0.01f)
        {
            const float thresholdDb = -(pr / 100.0f) * 48.0f;
            const float over = envDb - thresholdDb;

            if (over >= knee * 0.5f)
            {
                targetGrDb = over * slope;
            }
            else if (over > -knee * 0.5f)
            {
                const float x = over + knee * 0.5f;
                targetGrDb = slope * (x * x) / (2.0f * knee);
            }
        }

        targetGrDb = juce::jlimit (0.0f, 36.0f, targetGrDb);

        // Two-stage T4B optical ballistics
        grFastDb = (targetGrDb > grFastDb)
                       ? (attFastCoeff * grFastDb + (1.0f - attFastCoeff) * targetGrDb)
                       : (relFastCoeff * grFastDb + (1.0f - relFastCoeff) * targetGrDb);

        grSlowDb = (targetGrDb > grSlowDb)
                       ? (attSlowCoeff * grSlowDb + (1.0f - attSlowCoeff) * targetGrDb)
                       : (relSlowCoeff * grSlowDb + (1.0f - relSlowCoeff) * targetGrDb);

        const float grDb = 0.55f * grFastDb + 0.45f * grSlowDb;
        if (grDb > blockMaxGr)
            blockMaxGr = grDb;

        // Apply compression + makeup gain + subtle unity-slope tube warmth
        const float totalGainDb = makeupDb - grDb;
        const float totalGain   = std::pow (10.0f, totalGainDb * 0.05f);

        float wetL = std::tanh ((dryL * totalGain) * drive) / drive;
        float wetR = std::tanh ((dryR * totalGain) * drive) / drive;

        // Smooth crossfade for click-free bypass
        float outL = dryL + (wetL - dryL) * activeMix;
        float outR = dryR + (wetR - dryR) * activeMix;

        // NaN / Inf & safety clamp protection
        if (! std::isfinite (outL)) outL = 0.0f;
        if (! std::isfinite (outR)) outR = 0.0f;
        leftPtr[n] = juce::jlimit (-4.0f, 4.0f, outL);
        if (rightPtr != nullptr)
            rightPtr[n] = juce::jlimit (-4.0f, 4.0f, outR);
    }

    currentGrDb.store (isBypassed ? 0.0f : blockMaxGr, std::memory_order_relaxed);
}

bool Comp2AAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* Comp2AAudioProcessor::createEditor()
{
    return new Comp2AAudioProcessorEditor (*this);
}

void Comp2AAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void Comp2AAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Comp2AAudioProcessor();
}
