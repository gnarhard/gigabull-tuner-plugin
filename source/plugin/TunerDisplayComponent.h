#pragma once

#include "GigabullLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace gigabull::tuner
{
struct DisplayState
{
    bool hasNote = false;
    int midiNote = 0;
    float cents = 0.0f;
    float frequency = 0.0f;
    bool inTune = false;
    float referencePitch = 440.0f;

    float barCents = 0.0f;      // where the pitch bar reaches: negative is flat, drawn left
    float barBrightness = 0.0f; // 0 to 1
    float signalLevel = 0.0f;   // input level, 0 to 1
    bool held = false;
    bool blinkOn = true;

    bool operator== (const DisplayState&) const = default;
};

/** Everything the tuner shows, painted at the design size (designWidth by designHeight). */
class TunerDisplayComponent : public juce::Component
{
public:
    static constexpr int designWidth = 600;
    static constexpr int designHeight = 400;

    explicit TunerDisplayComponent (GigabullLookAndFeel& gigabullLookAndFeel);

    void setState (const DisplayState& newState);
    void paint (juce::Graphics& graphics) override;

    /** Where the editor puts its controls. */
    static juce::Rectangle<int> referenceSliderArea() { return { 96, 355, 196, 22 }; }
    static juce::Rectangle<int> holdButtonArea() { return { 262, 305, 76, 22 }; }
    static juce::Rectangle<int> muteButtonArea() { return { 472, 351, 100, 30 }; }

private:
    void paintFrame (juce::Graphics& graphics) const;
    void paintHeader (juce::Graphics& graphics) const;
    void paintStatusChip (juce::Graphics& graphics) const;
    void paintPanel (juce::Graphics& graphics, juce::Rectangle<float> area, const juce::String& title,
                     const juce::String& code, bool accent) const;
    void paintNote (juce::Graphics& graphics) const;
    void paintFrequency (juce::Graphics& graphics) const;
    void paintOffset (juce::Graphics& graphics) const;
    void paintMeter (juce::Graphics& graphics) const;
    void paintFooter (juce::Graphics& graphics) const;

    juce::Colour readingColour() const;

    GigabullLookAndFeel& style;
    juce::Image bullIcon, logo;
    juce::Path hexOrnament;
    DisplayState state;
};
} // namespace gigabull::tuner
