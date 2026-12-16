#include "TunerDisplayComponent.h"

#include "BinaryData.h"
#include "NoteMath.h"

namespace gigabull::tuner
{
namespace
{
    constexpr int meterSegments = 41;          // 2.5 cents each, -50 to +50
    constexpr float centsPerSegment = 2.5f;
    const juce::Rectangle<float> meterArea { 40.0f, 240.0f, 480.0f, 34.0f };

    juce::String formatCents (float cents)
    {
        const auto rounded = std::round (cents * 10.0f) / 10.0f;
        return (rounded > 0.0f ? "+" : "") + juce::String (rounded, 1);
    }

    void drawTinted (juce::Graphics& graphics, const juce::Image& image, juce::Rectangle<float> area, juce::Colour colour)
    {
        graphics.setColour (colour);
        graphics.drawImage (image, area, juce::RectanglePlacement::centred, true);
    }
} // namespace

TunerDisplayComponent::TunerDisplayComponent (GigabullLookAndFeel& gigabullLookAndFeel)
    : style (gigabullLookAndFeel),
      bullIcon (juce::ImageCache::getFromMemory (BinaryData::gigabull_icon_png, BinaryData::gigabull_icon_pngSize)),
      logo (juce::ImageCache::getFromMemory (BinaryData::gigabull_logo_png, BinaryData::gigabull_logo_pngSize))
{
    setInterceptsMouseClicks (false, false);
    setOpaque (true);
}

void TunerDisplayComponent::setState (const DisplayState& newState)
{
    if (newState == state)
        return;
    state = newState;
    repaint();
}

juce::Colour TunerDisplayComponent::noteColour() const
{
    return state.hasNote ? Palette::forCents (state.cents) : Palette::textMuted.withAlpha (0.45f);
}

void TunerDisplayComponent::paint (juce::Graphics& graphics)
{
    // Pixel art stays crisp when the window is scaled.
    graphics.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    paintFrame (graphics);
    paintHeader (graphics);
    paintBull (graphics);
    paintNote (graphics);
    paintReadouts (graphics);
    paintMeter (graphics);
    paintStatus (graphics);
    paintFooter (graphics);
}

void TunerDisplayComponent::paintFrame (juce::Graphics& graphics) const
{
    graphics.fillAll (Palette::ink);
    const auto frame = chamferedRectangle ({ 10.0f, 10.0f, 540.0f, 360.0f }, 18.0f);
    graphics.setColour (Palette::panel);
    graphics.fillPath (frame);

    // Faint scan lines, like the game's HUD panels.
    graphics.setColour (juce::Colours::white.withAlpha (0.018f));
    for (auto y = 14.0f; y < 366.0f; y += 3.0f)
        graphics.fillRect (14.0f, y, 532.0f, 1.0f);

    graphics.setColour (Palette::amber);
    graphics.strokePath (frame, juce::PathStrokeType (2.0f));
}

void TunerDisplayComponent::paintHeader (juce::Graphics& graphics) const
{
    drawTinted (graphics, logo, { 30.0f, 30.0f, static_cast<float> (logo.getWidth() * 2), static_cast<float> (logo.getHeight() * 2) },
                Palette::bullOrange);

    graphics.setColour (Palette::amber);
    graphics.setFont (style.accentFont (34.0f));
    graphics.drawText ("TUNER", juce::Rectangle<float> (330.0f, 26.0f, 200.0f, 34.0f), juce::Justification::centredRight);
    graphics.setColour (Palette::textMuted);
    graphics.setFont (style.textFont (12.0f));
    graphics.drawText ("GUITAR AND BASS", juce::Rectangle<float> (330.0f, 60.0f, 200.0f, 14.0f), juce::Justification::centredRight);

    graphics.setColour (Palette::amber.withAlpha (0.35f));
    graphics.fillRect (30.0f, 86.0f, 500.0f, 1.0f);
}

void TunerDisplayComponent::paintBull (juce::Graphics& graphics) const
{
    const juce::Rectangle<float> area { 34.0f, 104.0f, 112.0f, 112.0f };
    if (state.inTune && state.hasNote)
    {
        // A soft cyan halo when the string is in tune.
        for (auto grow : { 10.0f, 5.0f })
            drawTinted (graphics, bullIcon, area.expanded (grow), Palette::cyan.withAlpha (0.12f));
    }
    drawTinted (graphics, bullIcon, area, state.hasNote ? noteColour() : Palette::textMuted.withAlpha (0.3f));
}

void TunerDisplayComponent::paintNote (juce::Graphics& graphics) const
{
    const juce::Rectangle<float> area { 160.0f, 96.0f, 220.0f, 126.0f };
    graphics.setColour (noteColour());

    if (! state.hasNote)
    {
        graphics.setFont (style.accentFont (110.0f));
        graphics.drawText ("-", area, juce::Justification::centred);
        return;
    }

    const juce::String name (noteName (state.midiNote));
    const juce::String octave (noteOctave (state.midiNote));
    const auto nameFont = style.accentFont (120.0f);
    const auto octaveFont = style.accentFont (38.0f);
    const auto nameWidth = juce::GlyphArrangement::getStringWidth (nameFont, name);
    const auto octaveWidth = juce::GlyphArrangement::getStringWidth (octaveFont, octave);
    const auto left = area.getCentreX() - (nameWidth + octaveWidth + 6.0f) * 0.5f;

    graphics.setFont (nameFont);
    graphics.drawText (name, juce::Rectangle<float> (left, area.getY(), nameWidth + 4.0f, area.getHeight()), juce::Justification::centredLeft);
    graphics.setFont (octaveFont);
    graphics.drawText (octave, juce::Rectangle<float> (left + nameWidth + 6.0f, area.getBottom() - 58.0f, octaveWidth + 4.0f, 40.0f),
                       juce::Justification::centredLeft);
}

void TunerDisplayComponent::paintReadouts (juce::Graphics& graphics) const
{
    const auto drawReadout = [&] (float y, const juce::String& caption, const juce::String& value, juce::Colour colour)
    {
        graphics.setColour (Palette::textMuted);
        graphics.setFont (style.textFont (12.0f));
        graphics.drawText (caption, juce::Rectangle<float> (392.0f, y, 138.0f, 14.0f), juce::Justification::centredLeft);
        graphics.setColour (colour);
        graphics.setFont (style.textFont (30.0f));
        graphics.drawText (value, juce::Rectangle<float> (392.0f, y + 16.0f, 138.0f, 32.0f), juce::Justification::centredLeft);
    };

    const auto empty = Palette::textMuted.withAlpha (0.45f);
    drawReadout (106.0f, "FREQUENCY (HZ)", state.hasNote ? juce::String (state.frequency, 2) : "--",
                 state.hasNote ? Palette::textPrimary : empty);
    drawReadout (166.0f, "OFFSET (CENTS)", state.hasNote ? formatCents (state.cents) : "--",
                 state.hasNote ? noteColour() : empty);
}

void TunerDisplayComponent::paintMeter (juce::Graphics& graphics) const
{
    constexpr float gap = 3.0f;
    const auto segmentWidth = (meterArea.getWidth() - gap * (meterSegments - 1)) / meterSegments;
    const auto cents = juce::jlimit (-50.0f, 50.0f, state.cents);
    constexpr auto centreSegment = meterSegments / 2;

    for (int segment = 0; segment < meterSegments; ++segment)
    {
        const auto segmentCents = (segment - centreSegment) * centsPerSegment;
        const auto x = meterArea.getX() + segment * (segmentWidth + gap);
        const auto isCentre = segment == centreSegment;
        auto area = juce::Rectangle<float> (x, meterArea.getY(), segmentWidth, meterArea.getHeight());
        if (isCentre)
            area = area.expanded (0.0f, 6.0f);

        // Light the gauge from the centre out to the reading, like the game's Flaux Gauge filling.
        const auto reach = cents >= 0.0f ? segmentCents >= -centsPerSegment * 0.5f && segmentCents <= cents + centsPerSegment * 0.5f
                                         : segmentCents <= centsPerSegment * 0.5f && segmentCents >= cents - centsPerSegment * 0.5f;
        const auto lit = state.hasNote && reach;

        graphics.setColour (lit ? Palette::forCents (segmentCents) : Palette::ink.brighter (0.06f));
        graphics.fillRect (area);
        graphics.setColour (isCentre ? Palette::cyan.withAlpha (lit ? 1.0f : 0.6f) : Palette::textMuted.withAlpha (lit ? 0.0f : 0.25f));
        graphics.drawRect (area, 1.0f);
    }

    if (state.hasNote)
    {
        const auto x = meterArea.getCentreX() + cents / 50.0f * (meterArea.getWidth() * 0.5f - segmentWidth * 0.5f);
        juce::Path marker;
        marker.addTriangle (x - 7.0f, meterArea.getY() - 18.0f, x + 7.0f, meterArea.getY() - 18.0f, x, meterArea.getY() - 8.0f);
        graphics.setColour (noteColour());
        graphics.fillPath (marker);
    }

    graphics.setColour (Palette::textMuted);
    graphics.setFont (style.textFont (12.0f));
    const std::pair<float, const char*> labels[] = { { -50.0f, "-50" }, { -25.0f, "-25" }, { 0.0f, "0" }, { 25.0f, "+25" }, { 50.0f, "+50" } };
    for (const auto& [labelCents, text] : labels)
    {
        const auto x = meterArea.getCentreX() + labelCents / 50.0f * (meterArea.getWidth() * 0.5f - segmentWidth * 0.5f);
        graphics.drawText (text, juce::Rectangle<float> (x - 20.0f, meterArea.getBottom() + 8.0f, 40.0f, 14.0f), juce::Justification::centred);
    }
}

void TunerDisplayComponent::paintStatus (juce::Graphics& graphics) const
{
    juce::String text = "PLAY A STRING";
    auto colour = Palette::textMuted;
    if (state.hasNote)
    {
        text = state.inTune ? "IN TUNE" : (state.cents < 0.0f ? "FLAT: TUNE UP" : "SHARP: TUNE DOWN");
        colour = noteColour();
    }
    graphics.setColour (colour);
    graphics.setFont (style.textFont (18.0f));
    graphics.drawText (text, juce::Rectangle<float> (30.0f, 302.0f, 500.0f, 20.0f), juce::Justification::centred);
}

void TunerDisplayComponent::paintFooter (juce::Graphics& graphics) const
{
    graphics.setColour (Palette::amber.withAlpha (0.35f));
    graphics.fillRect (30.0f, 324.0f, 500.0f, 1.0f);

    const auto slider = referenceSliderArea().toFloat();
    graphics.setFont (style.textFont (16.0f));
    graphics.setColour (Palette::textSecondary);
    graphics.drawText ("A4", juce::Rectangle<float> (34.0f, slider.getY(), 36.0f, slider.getHeight()), juce::Justification::centredLeft);
    graphics.setColour (Palette::textPrimary);
    graphics.drawText (juce::String (state.referencePitch, 1) + " HZ",
                       juce::Rectangle<float> (slider.getRight() + 12.0f, slider.getY(), 120.0f, slider.getHeight()),
                       juce::Justification::centredLeft);
}
} // namespace gigabull::tuner
