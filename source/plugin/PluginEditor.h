#pragma once

#include "GigabullLookAndFeel.h"
#include "MeterBallistics.h"
#include "PluginProcessor.h"
#include "ScanlineOverlay.h"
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
    juce::TextButton holdButton { "HOLD" };
    juce::TextButton muteButton { "MUTE" };
    ScanlineOverlay scanlines;

    juce::AudioProcessorValueTreeState::SliderAttachment referenceAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment muteAttachment;

    MeterBallistics ballistics;
    DisplayState shown;
    double lastFrameSeconds = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GigabullTunerEditor)
};
} // namespace gigabull::tuner
