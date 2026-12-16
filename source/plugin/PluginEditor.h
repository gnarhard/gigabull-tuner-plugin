#pragma once

#include "GigabullLookAndFeel.h"
#include "PluginProcessor.h"
#include "TunerDisplayComponent.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace gigabull::tuner
{
class GigabullTunerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GigabullTunerEditor (GigabullTunerProcessor& processorToEdit);
    ~GigabullTunerEditor() override;

    void paint (juce::Graphics& graphics) override;
    void resized() override;

private:
    void timerCallback() override;

    GigabullTunerProcessor& tunerProcessor;
    GigabullLookAndFeel gigabullLookAndFeel;

    // Laid out at the design size, then scaled as a whole when the window is resized.
    juce::Component content;
    TunerDisplayComponent display { gigabullLookAndFeel };
    juce::Slider referenceSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextButton muteButton { "MUTE" };

    juce::AudioProcessorValueTreeState::SliderAttachment referenceAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment muteAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GigabullTunerEditor)
};
} // namespace gigabull::tuner
