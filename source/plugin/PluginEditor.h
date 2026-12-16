#pragma once

#include "GigabullLookAndFeel.h"
#include "MeterBallistics.h"
#include "PluginProcessor.h"
#include "ScanlineOverlay.h"
#include "TunerDisplayComponent.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace gigabull::tuner
{
class FlauxFinderEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FlauxFinderEditor (FlauxFinderProcessor& processorToEdit);
    ~FlauxFinderEditor() override;

    void paint (juce::Graphics& graphics) override;
    void resized() override;

private:
    void timerCallback() override;

    FlauxFinderProcessor& tunerProcessor;
    GigabullLookAndFeel gigabullLookAndFeel;

    // Laid out at the design size, then scaled as a whole when the window is resized.
    juce::Component content;
    TunerDisplayComponent display { gigabullLookAndFeel };
    juce::Slider referenceSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::TextButton holdButton { "HOLD" };
    ScanlineOverlay scanlines;

    juce::AudioProcessorValueTreeState::SliderAttachment referenceAttachment;

    MeterBallistics ballistics;
    DisplayState shown;
    double lastFrameSeconds = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FlauxFinderEditor)
};
} // namespace gigabull::tuner
