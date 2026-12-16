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

    bool operator== (const DisplayState&) const = default;
};

/** Everything the tuner shows, painted at the design size (designWidth by designHeight). */
class TunerDisplayComponent : public juce::Component
{
public:
    static constexpr int designWidth = 560;
    static constexpr int designHeight = 380;

    explicit TunerDisplayComponent (GigabullLookAndFeel& gigabullLookAndFeel);

    void setState (const DisplayState& newState);
    void paint (juce::Graphics& graphics) override;

    /** Where the editor puts the reference pitch slider and the mute button. */
    static juce::Rectangle<int> referenceSliderArea() { return { 74, 328, 200, 28 }; }
    static juce::Rectangle<int> muteButtonArea() { return { 420, 326, 106, 32 }; }

private:
    void paintFrame (juce::Graphics& graphics) const;
    void paintHeader (juce::Graphics& graphics) const;
    void paintBull (juce::Graphics& graphics) const;
    void paintNote (juce::Graphics& graphics) const;
    void paintReadouts (juce::Graphics& graphics) const;
    void paintMeter (juce::Graphics& graphics) const;
    void paintStatus (juce::Graphics& graphics) const;
    void paintFooter (juce::Graphics& graphics) const;

    juce::Colour noteColour() const;

    GigabullLookAndFeel& style;
    juce::Image bullIcon, logo;
    DisplayState state;
};
} // namespace gigabull::tuner
