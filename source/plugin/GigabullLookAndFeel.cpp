#include "GigabullLookAndFeel.h"

#include "BinaryData.h"

namespace gigabull::tuner
{
namespace
{
    constexpr float displayTracking = 0.12f; // Auris letter-spaces headings by about 1.8 px at 15 px
}

juce::Colour Palette::forCents (float cents)
{
    const auto distance = std::abs (cents);
    if (distance <= 2.0f)
        return cyan;
    if (distance <= 5.0f)
        return green;
    if (distance <= 15.0f)
        return gold;
    if (distance <= 30.0f)
        return orange;
    return red;
}

juce::Path chamferedRectangle (juce::Rectangle<float> area, float chamfer)
{
    chamfer = juce::jmin (chamfer, area.getWidth() * 0.5f, area.getHeight() * 0.5f);
    juce::Path path;
    path.startNewSubPath (area.getX() + chamfer, area.getY());
    path.lineTo (area.getRight(), area.getY());
    path.lineTo (area.getRight(), area.getBottom() - chamfer);
    path.lineTo (area.getRight() - chamfer, area.getBottom());
    path.lineTo (area.getX(), area.getBottom());
    path.lineTo (area.getX(), area.getY() + chamfer);
    path.closeSubPath();
    return path;
}

GigabullLookAndFeel::GigabullLookAndFeel()
{
    semiBoldTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::RajdhaniSemiBold_ttf, BinaryData::RajdhaniSemiBold_ttfSize);
    boldTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::RajdhaniBold_ttf, BinaryData::RajdhaniBold_ttfSize);
    monoTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
    accentTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::GigabullAccent_otf, BinaryData::GigabullAccent_otfSize);

    setColour (juce::ResizableWindow::backgroundColourId, Palette::background);
    setColour (juce::TextButton::buttonColourId, Palette::inset);
    setColour (juce::TextButton::buttonOnColourId, Palette::gold);
    setColour (juce::TextButton::textColourOffId, Palette::gold);
    setColour (juce::TextButton::textColourOnId, Palette::background);
    setColour (juce::Slider::textBoxTextColourId, Palette::textPrimary);
    setColour (juce::Slider::textBoxBackgroundColourId, Palette::inset);
    setColour (juce::Slider::textBoxOutlineColourId, Palette::border);
    setColour (juce::Slider::textBoxHighlightColourId, Palette::gold.withAlpha (0.35f));
    setColour (juce::TooltipWindow::backgroundColourId, Palette::inset);
    setColour (juce::TooltipWindow::textColourId, Palette::textPrimary);
    setColour (juce::TooltipWindow::outlineColourId, Palette::borderBright);
}

juce::Font GigabullLookAndFeel::displayFont (float height, bool bold) const
{
    return juce::Font (juce::FontOptions (bold ? boldTypeface : semiBoldTypeface).withHeight (height))
        .withExtraKerningFactor (displayTracking);
}

juce::Font GigabullLookAndFeel::monoFont (float height) const
{
    return juce::Font (juce::FontOptions (monoTypeface).withHeight (height));
}

juce::Font GigabullLookAndFeel::accentFont (float height) const
{
    return juce::Font (juce::FontOptions (accentTypeface).withHeight (height));
}

juce::Typeface::Ptr GigabullLookAndFeel::getTypefaceForFont (const juce::Font&)
{
    return semiBoldTypeface;
}

juce::Font GigabullLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return displayFont (static_cast<float> (buttonHeight) * 0.6f, true);
}

void GigabullLookAndFeel::drawButtonBackground (juce::Graphics& graphics, juce::Button& button, const juce::Colour&,
                                                bool highlighted, bool down)
{
    const auto area = button.getLocalBounds().toFloat().reduced (1.0f);
    const auto path = chamferedRectangle (area, 7.0f);
    const auto on = button.getToggleState();
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);

    auto fill = on ? accent : button.findColour (juce::TextButton::buttonColourId);
    if (down)
        fill = fill.brighter (0.2f);
    else if (highlighted && ! on)
        fill = accent.withAlpha (0.07f).overlaidWith (fill); // gigabull.net's ghost button hover

    if (on)
    {
        // Auris active glow: a tight halo hugging the edge.
        graphics.setColour (accent.withAlpha (0.25f));
        graphics.strokePath (path, juce::PathStrokeType (4.0f));
    }
    graphics.setColour (fill);
    graphics.fillPath (path);
    graphics.setColour (on || highlighted ? accent : accent.withAlpha (0.55f));
    graphics.strokePath (path, juce::PathStrokeType (1.0f));
}

void GigabullLookAndFeel::drawButtonText (juce::Graphics& graphics, juce::TextButton& button, bool, bool)
{
    graphics.setFont (getTextButtonFont (button, button.getHeight()));
    graphics.setColour (button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                    : juce::TextButton::textColourOffId));
    graphics.drawText (button.getButtonText().toUpperCase(), button.getLocalBounds(), juce::Justification::centred);
}

juce::Label* GigabullLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
    label->setFont (monoFont (15.0f));
    return label;
}
} // namespace gigabull::tuner
