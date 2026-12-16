#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace gigabull::tuner
{
/** The G.N.A.R. HUD colors from the Gigabull game (lib/theme.dart). */
namespace Palette
{
    inline const juce::Colour ink { 0xff0a0c0d };
    inline const juce::Colour panel { 0xff0d0f10 };
    inline const juce::Colour amber { 0xfff2b01e };
    inline const juce::Colour bullOrange { 0xfffb824e };
    inline const juce::Colour textPrimary { 0xffedeae0 };
    inline const juce::Colour textSecondary { 0xffc9c3ae };
    inline const juce::Colour textMuted { 0xff8c8a72 };
    // The difficulty accent ramp, reused for how far off the string is.
    inline const juce::Colour cyan { 0xff3fe0ce };
    inline const juce::Colour green { 0xff7ed957 };
    inline const juce::Colour orange { 0xffff8a3c };
    inline const juce::Colour red { 0xffff5a3c };

    /** Cyan in tune, then green, amber, orange and red as the string drifts. */
    juce::Colour forCents (float cents);
} // namespace Palette

/** A rectangle with its corners cut at 45 degrees: the game's panels never round a corner. */
juce::Path chamferedRectangle (juce::Rectangle<float> area, float chamfer);

class GigabullLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GigabullLookAndFeel();

    /** Gigabull Black: captions, readouts and buttons. */
    juce::Font textFont (float height) const;
    /** Gigabull Accent: the big note name and the title. */
    juce::Font accentFont (float height) const;

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& font) override;
    juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;

    void drawButtonBackground (juce::Graphics& graphics, juce::Button& button, const juce::Colour& background,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics& graphics, juce::TextButton& button, bool highlighted, bool down) override;

    void drawLinearSlider (juce::Graphics& graphics, int x, int y, int width, int height, float position,
                           float minimum, float maximum, juce::Slider::SliderStyle style, juce::Slider& slider) override;

private:
    juce::Typeface::Ptr blackTypeface, accentTypeface;
};
} // namespace gigabull::tuner
