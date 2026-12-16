// Builds the tuner's processor and editor without a host, plays strings into it at real-time
// pace, checks what the editor would show, and saves pictures of the editor.
//
//   FlauxFinderEditorCheck [folder for pictures]
//
// On Linux without a display, run it under xvfb-run.

#include "../source/plugin/AnalysisThread.h"
#include "../source/plugin/PluginEditor.h"
#include "../source/plugin/PluginProcessor.h"

#include <cstdio>

using namespace gigabull::tuner;

namespace
{
int failures = 0;

void expect (bool condition, const juce::String& message)
{
    std::printf ("  %s %s\n", condition ? "ok  " : "FAIL", message.toRawUTF8());
    if (! condition)
        ++failures;
}

/** Plays a plucked string, or silence when frequency is 0, for the given time, in 512 sample blocks at real-time pace. */
void play (FlauxFinderProcessor& processor, double frequency, double seconds)
{
    constexpr double sampleRate = 48000.0;
    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    int64_t clock = 0;
    const auto blocks = static_cast<int> (seconds * sampleRate / buffer.getNumSamples());
    for (int block = 0; block < blocks; ++block)
    {
        for (int index = 0; index < buffer.getNumSamples(); ++index)
        {
            const auto time = static_cast<double> (clock++) / sampleRate;
            double value = 0.0;
            for (int harmonic = 1; frequency > 0.0 && harmonic <= 6; ++harmonic)
                value += std::sin (juce::MathConstants<double>::twoPi * frequency * harmonic * time) / harmonic;
            const auto sample = static_cast<float> (0.3 * value * std::exp (-0.6 * time));
            buffer.setSample (0, index, sample);
            buffer.setSample (1, index, sample);
        }
        processor.processBlock (buffer, midi);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10); // about one block of audio
    }
}

void savePicture (juce::Component& editor, const juce::File& folder, const juce::String& name)
{
    if (folder == juce::File())
        return;
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100); // let the editor's timer repaint
    const auto picture = editor.createComponentSnapshot (editor.getLocalBounds(), true, 2.0f);
    const auto file = folder.getChildFile (name);
    file.deleteFile();
    juce::FileOutputStream stream (file);
    expect (stream.openedOk() && juce::PNGImageFormat().writeImageToStream (picture, stream), "saved " + file.getFullPathName());
}
} // namespace

int main (int argumentCount, char* arguments[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = argumentCount > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (arguments[1]) : juce::File();
    if (folder != juce::File())
        folder.createDirectory();

    FlauxFinderProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorIfNeeded());
    const auto& shown = processor.analysis().published();

    savePicture (*editor, folder, "tuner-idle.png");
    expect (! shown.hasNote.load(), "shows no note before a string is played");

    play (processor, 110.0 * std::exp2 (12.0 / 1200.0), 1.2);
    expect (shown.hasNote.load() && shown.midiNote.load() == 45, "an A string 12 cents sharp shows A2");
    expect (std::abs (shown.cents.load() - 12.0f) < 1.0f && ! shown.inTune.load(),
            "and +12 cents, not in tune (shows " + juce::String (shown.cents.load(), 2) + ")");
    savePicture (*editor, folder, "tuner-sharp.png");

    play (processor, 82.41 * std::exp2 (-0.5 / 1200.0), 1.2);
    expect (shown.hasNote.load() && shown.midiNote.load() == 40 && shown.inTune.load(), "a low E half a cent flat shows E2 in tune");
    savePicture (*editor, folder, "tuner-in-tune.png");

    play (processor, 30.87 * std::exp2 (-28.0 / 1200.0), 1.5);
    expect (shown.hasNote.load() && shown.midiNote.load() == 23 && std::abs (shown.cents.load() + 28.0f) < 1.5f,
            "a 5 string bass low B 28 cents flat shows B0 -28 (shows " + juce::String (shown.cents.load(), 2) + ")");
    savePicture (*editor, folder, "tuner-flat-bass.png");

    // The A4 adjuster's + button steps the reference a whole hertz.
    auto* reference = processor.state().getParameter (ParameterIds::referencePitch.getParamID());
    juce::Button* stepUp = nullptr;
    std::function<void (juce::Component&)> findStepUp = [&] (juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* button = dynamic_cast<juce::Button*> (child); button != nullptr && button->getButtonText() == "+")
                stepUp = button;
            findStepUp (*child);
        }
    };
    findStepUp (*editor);
    expect (stepUp != nullptr, "has the A4 adjuster's + button");
    if (stepUp != nullptr)
    {
        stepUp->triggerClick();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    }
    const auto steppedPitch = reference != nullptr ? reference->convertFrom0to1 (reference->getValue()) : 0.0f;
    expect (std::abs (steppedPitch - 441.0f) < 0.01f, "+ steps A4 from 440 to 441 Hz (shows " + juce::String (steppedPitch, 2) + ")");

    if (reference != nullptr)
        reference->setValueNotifyingHost (reference->convertTo0to1 (432.0f));
    play (processor, 432.0, 1.0);
    expect (shown.hasNote.load() && shown.midiNote.load() == 69 && shown.inTune.load(), "432 Hz is A4 in tune with the reference at 432");

    play (processor, 0.0, 1.0);
    expect (! shown.hasNote.load(), "the note clears after the string stops");

    editor.reset();
    processor.releaseResources();
    std::printf ("%s\n", failures == 0 ? "Editor check passed" : "Editor check failed");
    return failures == 0 ? 0 : 1;
}
