#include "PluginEditor.h"

namespace gigabull::tuner
{
GigabullTunerEditor::GigabullTunerEditor (GigabullTunerProcessor& processorToEdit)
    : juce::AudioProcessorEditor (processorToEdit),
      tunerProcessor (processorToEdit),
      referenceAttachment (processorToEdit.state(), ParameterIds::referencePitch.getParamID(), referenceSlider),
      muteAttachment (processorToEdit.state(), ParameterIds::mute.getParamID(), muteButton)
{
    setLookAndFeel (&gigabullLookAndFeel);

    content.addAndMakeVisible (display);
    content.addAndMakeVisible (referenceSlider);
    content.addAndMakeVisible (muteButton);
    addAndMakeVisible (content);

    display.setBounds (0, 0, TunerDisplayComponent::designWidth, TunerDisplayComponent::designHeight);
    content.setBounds (display.getBounds());
    referenceSlider.setBounds (TunerDisplayComponent::referenceSliderArea());
    referenceSlider.setDoubleClickReturnValue (true, 440.0);
    referenceSlider.setTooltip ("Reference pitch for A4. Double click for 440 Hz.");
    muteButton.setBounds (TunerDisplayComponent::muteButtonArea());
    muteButton.setClickingTogglesState (true);
    muteButton.onStateChange = [this] { muteButton.setButtonText (muteButton.getToggleState() ? "MUTED" : "MUTE"); };
    muteButton.onStateChange();

    setResizable (true, true);
    setResizeLimits (TunerDisplayComponent::designWidth * 3 / 4, TunerDisplayComponent::designHeight * 3 / 4,
                     TunerDisplayComponent::designWidth * 2, TunerDisplayComponent::designHeight * 2);
    if (auto* aspectConstrainer = getConstrainer())
        aspectConstrainer->setFixedAspectRatio (static_cast<double> (TunerDisplayComponent::designWidth) / TunerDisplayComponent::designHeight);
    setSize (TunerDisplayComponent::designWidth, TunerDisplayComponent::designHeight);

    tunerProcessor.analysis().setAnalysing (true);
    startTimerHz (30);
}

GigabullTunerEditor::~GigabullTunerEditor()
{
    tunerProcessor.analysis().setAnalysing (false);
    setLookAndFeel (nullptr);
}

void GigabullTunerEditor::paint (juce::Graphics& graphics)
{
    graphics.fillAll (Palette::ink);
}

void GigabullTunerEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / TunerDisplayComponent::designWidth));
}

void GigabullTunerEditor::timerCallback()
{
    const auto& published = tunerProcessor.analysis().published();
    DisplayState state;
    state.hasNote = published.hasNote.load();
    state.midiNote = published.midiNote.load();
    state.cents = published.cents.load();
    state.frequency = published.frequency.load();
    state.inTune = published.inTune.load();
    state.referencePitch = static_cast<float> (referenceSlider.getValue());
    display.setState (state);
}
} // namespace gigabull::tuner
