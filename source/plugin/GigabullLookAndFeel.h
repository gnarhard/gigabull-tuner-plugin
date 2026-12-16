#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace gigabull::tuner
{
/**
    The Gigabull HUD colors: the game's Auris kit (amber on near-black) as gigabull.net uses it,
    with the game's cyan, green, orange and red for how far a string is off.
*/
namespace Palette
{
    inline const juce::Colour background { 0xff0a0b07 };   // gigabull.net page
    inline const juce::Colour panel { 0xff111115 };        // Auris panel
    inline const juce::Colour inset { 0xff16161c };        // Auris inset strip and controls
    inline const juce::Colour border { 0xff2a2510 };       // Auris resting border
    inline const juce::Colour borderBright { 0xff4a4020 }; // Auris hover border
    inline const juce::Colour amberDim { 0xffc8860a };
    inline const juce::Colour gold { 0xfff2b01e };         // gigabull.net gold
    inline const juce::Colour bright { 0xffffd060 };
    inline const juce::Colour textPrimary { 0xffe9e3d0 };
    inline const juce::Colour textSecondary { 0xffc7c4a6 };
    inline const juce::Colour textMuted { 0xff8c8a72 };
    inline const juce::Colour cyan { 0xff3fe0ce };
    inline const juce::Colour green { 0xff7ed957 };
    inline const juce::Colour orange { 0xffff8a3c };
    inline const juce::Colour red { 0xffff5a3c };

    /** Cyan in tune, then green, gold, orange and red as the string drifts. */
    juce::Colour forCents (float cents);
} // namespace Palette

/** A rectangle with two corners cut at 45 degrees, top left and bottom right, like every Auris box. */
juce::Path chamferedRectangle (juce::Rectangle<float> area, float chamfer);

class GigabullLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GigabullLookAndFeel();

    /** Rajdhani, letter-spaced: titles, captions and buttons. Always draw it in capitals. */
    juce::Font displayFont (float height, bool bold = false) const;
    /** Share Tech Mono: numbers and HUD codes. */
    juce::Font monoFont (float height) const;
    /** Gigabull Accent: the big note name. */
    juce::Font accentFont (float height) const;

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& font) override;
    juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;

    void drawButtonBackground (juce::Graphics& graphics, juce::Button& button, const juce::Colour& background,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics& graphics, juce::TextButton& button, bool highlighted, bool down) override;

    void drawLinearSlider (juce::Graphics& graphics, int x, int y, int width, int height, float position,
                           float minimum, float maximum, juce::Slider::SliderStyle style, juce::Slider& slider) override;

private:
    juce::Typeface::Ptr semiBoldTypeface, boldTypeface, monoTypeface, accentTypeface;
};
} // namespace gigabull::tuner
