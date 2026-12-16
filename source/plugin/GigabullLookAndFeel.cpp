#include "GigabullLookAndFeel.h"

#include "BinaryData.h"

namespace gigabull::tuner
{
juce::Colour Palette::forCents (float cents)
{
    const auto distance = std::abs (cents);
    if (distance <= 2.0f)
        return cyan;
    if (distance <= 5.0f)
        return green;
    if (distance <= 15.0f)
        return amber;
    if (distance <= 30.0f)
        return orange;
    return red;
}

juce::Path chamferedRectangle (juce::Rectangle<float> area, float chamfer)
{
    chamfer = juce::jmin (chamfer, area.getWidth() * 0.5f, area.getHeight() * 0.5f);
    juce::Path path;
    path.startNewSubPath (area.getX() + chamfer, area.getY());
    path.lineTo (area.getRight() - chamfer, area.getY());
    path.lineTo (area.getRight(), area.getY() + chamfer);
    path.lineTo (area.getRight(), area.getBottom() - chamfer);
    path.lineTo (area.getRight() - chamfer, area.getBottom());
    path.lineTo (area.getX() + chamfer, area.getBottom());
    path.lineTo (area.getX(), area.getBottom() - chamfer);
    path.lineTo (area.getX(), area.getY() + chamfer);
    path.closeSubPath();
    return path;
}

GigabullLookAndFeel::GigabullLookAndFeel()
{
    blackTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::GigabullBlack_otf, BinaryData::GigabullBlack_otfSize);
    accentTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::GigabullAccent_otf, BinaryData::GigabullAccent_otfSize);

    setColour (juce::ResizableWindow::backgroundColourId, Palette::ink);
    setColour (juce::TextButton::buttonColourId, Palette::panel);
    setColour (juce::TextButton::buttonOnColourId, Palette::red);
    setColour (juce::TextButton::textColourOffId, Palette::amber);
    setColour (juce::TextButton::textColourOnId, Palette::ink);
    setColour (juce::Slider::trackColourId, Palette::amber);
    setColour (juce::Slider::backgroundColourId, Palette::panel);
    setColour (juce::Slider::thumbColourId, Palette::textPrimary);
    setColour (juce::Slider::textBoxTextColourId, Palette::textPrimary);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Palette::textSecondary);
}

juce::Font GigabullLookAndFeel::textFont (float height) const
{
    return juce::Font (juce::FontOptions (blackTypeface).withHeight (height));
}

juce::Font GigabullLookAndFeel::accentFont (float height) const
{
    return juce::Font (juce::FontOptions (accentTypeface).withHeight (height));
}

juce::Typeface::Ptr GigabullLookAndFeel::getTypefaceForFont (const juce::Font&)
{
    return blackTypeface;
}

juce::Font GigabullLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return textFont (static_cast<float> (buttonHeight) * 0.5f);
}

void GigabullLookAndFeel::drawButtonBackground (juce::Graphics& graphics, juce::Button& button, const juce::Colour&,
                                                bool highlighted, bool down)
{
    const auto area = button.getLocalBounds().toFloat().reduced (1.0f);
    const auto path = chamferedRectangle (area, area.getHeight() * 0.25f);
    const auto on = button.getToggleState();

    auto fill = button.findColour (on ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
    if (down)
        fill = fill.brighter (0.2f);
    else if (highlighted)
        fill = fill.brighter (0.08f);

    graphics.setColour (fill);
    graphics.fillPath (path);
    graphics.setColour (on ? Palette::red.brighter (0.3f) : Palette::amber.withAlpha (highlighted ? 1.0f : 0.7f));
    graphics.strokePath (path, juce::PathStrokeType (1.5f));
}

void GigabullLookAndFeel::drawButtonText (juce::Graphics& graphics, juce::TextButton& button, bool, bool)
{
    graphics.setFont (getTextButtonFont (button, button.getHeight()));
    graphics.setColour (button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                    : juce::TextButton::textColourOffId));
    graphics.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
}

void GigabullLookAndFeel::drawLinearSlider (juce::Graphics& graphics, int x, int y, int width, int height, float position,
                                            float, float, juce::Slider::SliderStyle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                              static_cast<float> (width), static_cast<float> (height))
                          .withSizeKeepingCentre (static_cast<float> (width), 12.0f);
    const auto track = chamferedRectangle (area, 4.0f);

    graphics.setColour (Palette::panel);
    graphics.fillPath (track);

    graphics.saveState();
    graphics.reduceClipRegion (area.withRight (position).toNearestInt());
    graphics.setColour (slider.findColour (juce::Slider::trackColourId).withAlpha (slider.isMouseOverOrDragging() ? 1.0f : 0.8f));
    graphics.fillPath (track);
    graphics.restoreState();

    graphics.setColour (Palette::amber.withAlpha (0.7f));
    graphics.strokePath (track, juce::PathStrokeType (1.0f));

    graphics.setColour (slider.findColour (juce::Slider::thumbColourId));
    graphics.fillRect (juce::Rectangle<float> (position - 2.0f, area.getY() - 4.0f, 4.0f, area.getHeight() + 8.0f));
}
} // namespace gigabull::tuner
