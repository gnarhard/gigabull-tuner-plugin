#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace gigabull::tuner
{
FlauxFinderProcessor::FlauxFinderProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "FlauxFinder", createLayout())
{
    referencePitch = parameters.getRawParameterValue (ParameterIds::referencePitch.getParamID());
}

FlauxFinderProcessor::~FlauxFinderProcessor()
{
    analysisThread.stop();
}

juce::AudioProcessorValueTreeState::ParameterLayout FlauxFinderProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIds::referencePitch,
        "Reference A4",
        juce::NormalisableRange<float> (430.0f, 450.0f, 1.0f),
        440.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction ([] (float value, int) { return juce::String (juce::roundToInt (value)); })));

    return layout;
}

void FlauxFinderProcessor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    monoMix.setSize (1, std::max (maximumBlockSize, 512));
    analysisThread.prepare (sampleRate);
}

void FlauxFinderProcessor::releaseResources()
{
    analysisThread.stop();
}

bool FlauxFinderProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == output;
}

void FlauxFinderProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const auto inputs = getTotalNumInputChannels();
    const auto samples = buffer.getNumSamples();

    for (auto channel = inputs; channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, samples);

    analysisThread.setReferencePitch (referencePitch->load());

    // Mix to mono in pieces, in case a host sends more samples than it promised.
    for (int start = 0; start < samples && inputs > 0; start += monoMix.getNumSamples())
    {
        const auto length = std::min (samples - start, monoMix.getNumSamples());
        monoMix.copyFrom (0, 0, buffer, 0, start, length);
        for (int channel = 1; channel < inputs; ++channel)
            monoMix.addFrom (0, 0, buffer, channel, start, length);
        if (inputs > 1)
            monoMix.applyGain (0, 0, length, 1.0f / static_cast<float> (inputs));
        analysisThread.pushSamples (monoMix.getReadPointer (0), length);
    }
}

juce::AudioProcessorEditor* FlauxFinderProcessor::createEditor()
{
    return new FlauxFinderEditor (*this);
}

void FlauxFinderProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void FlauxFinderProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary (data, sizeInBytes); xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}
} // namespace gigabull::tuner

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new gigabull::tuner::FlauxFinderProcessor();
}
