// Loads the built VST3 the way a host does, plays a string into it, and checks
// pass-through, mute, the saved state and that it can make an editor.
//
//   GigabullTunerHostCheck "<path>/Gigabull Tuner.vst3"
//
// On Linux without a display, run it under xvfb-run.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdio>

namespace
{
int failures = 0;

void expect (bool condition, const juce::String& message)
{
    std::printf ("  %s %s\n", condition ? "ok  " : "FAIL", message.toRawUTF8());
    if (! condition)
        ++failures;
}

juce::AudioProcessorParameter* findParameter (juce::AudioPluginInstance& plugin, const juce::String& name)
{
    for (auto* parameter : plugin.getParameters())
        if (parameter->getName (64) == name)
            return parameter;
    return nullptr;
}

/** A plucked string: decaying harmonics. */
void fillPluck (juce::AudioBuffer<float>& buffer, double frequency, double sampleRate, int64_t& sampleClock)
{
    for (int index = 0; index < buffer.getNumSamples(); ++index)
    {
        const auto time = static_cast<double> (sampleClock++) / sampleRate;
        double value = 0.0;
        for (int harmonic = 1; harmonic <= 6; ++harmonic)
            value += std::sin (juce::MathConstants<double>::twoPi * frequency * harmonic * time) / harmonic;
        const auto sample = static_cast<float> (0.3 * value * std::exp (-0.8 * time));
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample (channel, index, sample);
    }
}
} // namespace

int main (int argumentCount, char* arguments[])
{
    if (argumentCount < 2)
    {
        std::printf ("usage: GigabullTunerHostCheck <plugin.vst3>\n");
        return 2;
    }

    juce::ScopedJuceInitialiser_GUI gui;
    juce::VST3PluginFormat format;

    juce::OwnedArray<juce::PluginDescription> found;
    format.findAllTypesForFile (found, juce::String (arguments[1]));
    expect (found.size() == 1, "the VST3 holds one plugin");
    if (found.isEmpty())
        return 1;

    const auto& description = *found.getFirst();
    expect (description.name == "Gigabull Tuner", "named Gigabull Tuner (" + description.name + ")");
    expect (description.manufacturerName == "Gigabull", "made by Gigabull (" + description.manufacturerName + ")");
    expect (! description.isInstrument, "an effect, not an instrument");

    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;
    juce::String error;
    auto plugin = format.createInstanceFromDescription (description, sampleRate, blockSize, error);
    expect (plugin != nullptr, "the host can create it " + error);
    if (plugin == nullptr)
        return 1;

    auto layout = plugin->getBusesLayout();
    layout.inputBuses.getReference (0) = juce::AudioChannelSet::mono();
    layout.outputBuses.getReference (0) = juce::AudioChannelSet::mono();
    expect (plugin->checkBusesLayoutSupported (layout), "accepts a mono track");
    layout.inputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    layout.outputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    expect (plugin->setBusesLayout (layout), "accepts a stereo track");

    auto* reference = findParameter (*plugin, "Reference A4");
    auto* mute = findParameter (*plugin, "Mute");
    expect (reference != nullptr && mute != nullptr, "has Reference A4 and Mute parameters");
    if (reference == nullptr || mute == nullptr)
        return 1;
    expect (reference->getText (reference->getValue(), 16).startsWith ("440"), "reference defaults to 440 Hz");

    plugin->prepareToPlay (sampleRate, blockSize);
    std::unique_ptr<juce::AudioProcessorEditor> editor (plugin->createEditorIfNeeded());
    expect (editor != nullptr, "opens its editor");

    juce::AudioBuffer<float> buffer (2, blockSize), input (2, blockSize);
    juce::MidiBuffer midi;
    int64_t clock = 0;
    const auto detunedA = 110.0 * std::exp2 (12.0 / 1200.0); // A2, 12 cents sharp
    auto largestDifference = 0.0f;

    // About 1.5 seconds of a sharp A string.
    for (int block = 0; block < 140; ++block)
    {
        fillPluck (input, detunedA, sampleRate, clock);
        buffer.makeCopyOf (input);
        plugin->processBlock (buffer, midi);
        for (int channel = 0; channel < 2; ++channel)
            for (int index = 0; index < blockSize; ++index)
                largestDifference = std::max (largestDifference, std::abs (buffer.getSample (channel, index) - input.getSample (channel, index)));
    }
    expect (largestDifference <= 1.0e-9f, "passes audio through untouched while unmuted");

    mute->setValueNotifyingHost (1.0f);
    fillPluck (buffer, detunedA, sampleRate, clock);
    plugin->processBlock (buffer, midi);
    expect (buffer.getMagnitude (0, blockSize) <= 1.0e-9f, "silences the output when muted");

    reference->setValueNotifyingHost ((432.0f - 430.0f) / (450.0f - 430.0f)); // the parameter's 430 to 450 Hz range
    juce::MemoryBlock saved;
    plugin->getStateInformation (saved);
    mute->setValueNotifyingHost (0.0f);
    reference->setValueNotifyingHost (reference->getDefaultValue());
    plugin->setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    expect (mute->getValue() >= 0.5f && reference->getText (reference->getValue(), 16).startsWith ("432"),
            "restores mute and a 432 Hz reference from saved state");

    editor.reset();
    plugin->releaseResources();
    plugin.reset();

    std::printf ("%s\n", failures == 0 ? "Host check passed" : "Host check failed");
    return failures == 0 ? 0 : 1;
}
