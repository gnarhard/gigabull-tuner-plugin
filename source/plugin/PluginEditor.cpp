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

    for (auto* child : std::initializer_list<juce::Component*> { &display, &referenceSlider, &holdButton, &muteButton, &scanlines })
        content.addAndMakeVisible (child);
    addAndMakeVisible (content);

    display.setBounds (0, 0, TunerDisplayComponent::designWidth, TunerDisplayComponent::designHeight);
    scanlines.setBounds (display.getBounds());
    content.setBounds (display.getBounds());

    referenceSlider.setBounds (TunerDisplayComponent::referenceSliderArea());
    referenceSlider.setDoubleClickReturnValue (true, 440.0);
    referenceSlider.setTooltip ("Reference pitch for A4. Double click for 440 Hz.");

    holdButton.setBounds (TunerDisplayComponent::holdButtonArea());
    holdButton.setClickingTogglesState (true);
    holdButton.setTooltip ("Freezes the reading, like Auto-Tune's Hold.");

    muteButton.setBounds (TunerDisplayComponent::muteButtonArea());
    muteButton.setClickingTogglesState (true);
    muteButton.setColour (juce::TextButton::buttonOnColourId, Palette::red);
    muteButton.setColour (juce::TextButton::textColourOffId, Palette::red);
    muteButton.onStateChange = [this] { muteButton.setButtonText (muteButton.getToggleState() ? "MUTED" : "MUTE"); };
    muteButton.onStateChange();

    setResizable (true, true);
    setResizeLimits (TunerDisplayComponent::designWidth * 3 / 4, TunerDisplayComponent::designHeight * 3 / 4,
                     TunerDisplayComponent::designWidth * 2, TunerDisplayComponent::designHeight * 2);
    if (auto* aspectConstrainer = getConstrainer())
        aspectConstrainer->setFixedAspectRatio (static_cast<double> (TunerDisplayComponent::designWidth) / TunerDisplayComponent::designHeight);
    setSize (TunerDisplayComponent::designWidth, TunerDisplayComponent::designHeight);

    tunerProcessor.analysis().setAnalysing (true);
    lastFrameSeconds = juce::Time::getMillisecondCounterHiRes() * 0.001;
    startTimerHz (60);
}

GigabullTunerEditor::~GigabullTunerEditor()
{
    tunerProcessor.analysis().setAnalysing (false);
    setLookAndFeel (nullptr);
}

void GigabullTunerEditor::paint (juce::Graphics& graphics)
{
    graphics.fillAll (Palette::background);
}

void GigabullTunerEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / TunerDisplayComponent::designWidth));
}

void GigabullTunerEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const auto elapsed = juce::jlimit (0.0, 0.1, now - lastFrameSeconds); // a stalled frame must not jump the bar
    lastFrameSeconds = now;

    const auto held = holdButton.getToggleState();
    ballistics.setHeld (held);

    // While held, the readings freeze with the bar.
    if (! held)
    {
        const auto& published = tunerProcessor.analysis().published();
        shown.hasNote = published.hasNote.load();
        shown.midiNote = published.midiNote.load();
        shown.cents = published.cents.load();
        shown.frequency = published.frequency.load();
        shown.inTune = published.inTune.load();
        shown.signalLevel = shown.hasNote ? juce::jlimit (0.0f, 1.0f, (published.levelDecibels.load() + 60.0f) / 60.0f) : 0.0f;
        ballistics.setTarget (shown.hasNote, shown.cents);
    }
    ballistics.advance (elapsed);

    shown.barCents = static_cast<float> (ballistics.position());
    shown.barBrightness = static_cast<float> (ballistics.brightness());
    shown.held = held;
    shown.blinkOn = juce::Time::getMillisecondCounter() % 1000 < 500; // the site's gb-blink
    shown.referencePitch = static_cast<float> (referenceSlider.getValue());
    display.setState (shown);
}
} // namespace gigabull::tuner
