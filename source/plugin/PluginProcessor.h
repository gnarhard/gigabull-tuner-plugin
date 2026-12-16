#pragma once

#include "AnalysisThread.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace gigabull::tuner
{
namespace ParameterIds
{
    inline const juce::ParameterID referencePitch { "referencePitch", 1 };
    inline const juce::ParameterID mute { "mute", 1 };
} // namespace ParameterIds

class GigabullTunerProcessor : public juce::AudioProcessor
{
public:
    GigabullTunerProcessor();
    ~GigabullTunerProcessor() override;

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destination) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& state() { return parameters; }
    AnalysisThread& analysis() { return analysisThread; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* referencePitch = nullptr;
    std::atomic<float>* mute = nullptr;

    AnalysisThread analysisThread;
    juce::AudioBuffer<float> monoMix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GigabullTunerProcessor)
};
} // namespace gigabull::tuner
