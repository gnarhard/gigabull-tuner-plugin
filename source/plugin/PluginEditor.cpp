#include "PluginEditor.h"

namespace gigabull::tuner
{
FlauxFinderEditor::FlauxFinderEditor (FlauxFinderProcessor& processorToEdit)
    : juce::AudioProcessorEditor (processorToEdit),
      tunerProcessor (processorToEdit),
      referenceAttachment (processorToEdit.state(), ParameterIds::referencePitch.getParamID(), referenceSlider)
{
    setLookAndFeel (&gigabullLookAndFeel);

    for (auto* child : std::initializer_list<juce::Component*> { &display, &referenceSlider, &holdButton, &scanlines })
        content.addAndMakeVisible (child);
    addAndMakeVisible (content);

    display.setBounds (0, 0, TunerDisplayComponent::designWidth, TunerDisplayComponent::designHeight);
    scanlines.setBounds (display.getBounds());
    content.setBounds (display.getBounds());

    // The A4 adjuster: a value box to type in, and - and + buttons that step a hertz or drag.
    referenceSlider.setBounds (TunerDisplayComponent::referenceAdjusterArea());
    referenceSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 70, TunerDisplayComponent::referenceAdjusterArea().getHeight());
    referenceSlider.setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_AutoDirection);
    referenceSlider.textFromValueFunction = [] (double value) { return juce::String (juce::roundToInt (value)) + " HZ"; };
    referenceSlider.updateText();
    referenceSlider.setTooltip ("Reference pitch for A4, 430 to 450 Hz. Click or drag - and +, or type a value.");

    holdButton.setBounds (TunerDisplayComponent::holdButtonArea());
    holdButton.setClickingTogglesState (true);
    holdButton.setTooltip ("Freezes the reading, like Auto-Tune's Hold.");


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

FlauxFinderEditor::~FlauxFinderEditor()
{
    tunerProcessor.analysis().setAnalysing (false);
    setLookAndFeel (nullptr);
}

void FlauxFinderEditor::paint (juce::Graphics& graphics)
{
    graphics.fillAll (Palette::background);
}

void FlauxFinderEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / TunerDisplayComponent::designWidth));
}

void FlauxFinderEditor::timerCallback()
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
        ballistics.setTarget (shown.hasNote, shown.cents);
    }
    ballistics.advance (elapsed);

    shown.barCents = static_cast<float> (ballistics.position());
    shown.barBrightness = static_cast<float> (ballistics.brightness());
    shown.referencePitch = static_cast<float> (referenceSlider.getValue());
    display.setState (shown);
}
} // namespace gigabull::tuner
