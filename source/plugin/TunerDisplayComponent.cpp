#include "TunerDisplayComponent.h"

#include "BinaryData.h"
#include "NoteMath.h"

namespace gigabull::tuner
{
namespace
{
    constexpr float meterRange = 50.0f;     // cents each side of the centre
    constexpr float centsPerSegment = 2.5f; // the bar is cut into Auris segments this wide
    const juce::Rectangle<float> frameArea { 8.0f, 8.0f, 584.0f, 384.0f };
    const juce::Rectangle<float> notePanel { 28.0f, 96.0f, 184.0f, 112.0f };
    const juce::Rectangle<float> frequencyPanel { 224.0f, 96.0f, 168.0f, 112.0f };
    const juce::Rectangle<float> offsetPanel { 404.0f, 96.0f, 168.0f, 112.0f };
    const juce::Rectangle<float> meterPanel { 28.0f, 220.0f, 544.0f, 118.0f };
    const juce::Rectangle<float> trough { 52.0f, 272.0f, 496.0f, 28.0f };
    constexpr float panelHeaderHeight = 26.0f;

    juce::String formatCents (float cents)
    {
        const auto rounded = std::round (cents * 10.0f) / 10.0f;
        return (rounded > 0.0f ? "+" : "") + juce::String (rounded, 1);
    }

    float xForCents (float cents)
    {
        return trough.getCentreX() + juce::jlimit (-meterRange, meterRange, cents) / meterRange * trough.getWidth() * 0.5f;
    }

    void drawTinted (juce::Graphics& graphics, const juce::Image& image, juce::Rectangle<float> area, juce::Colour colour)
    {
        graphics.setColour (colour);
        graphics.drawImage (image, area, juce::RectanglePlacement::centred, true);
    }

    /** Auris's corner tick: the top edge and one side of a 7 px square. */
    void drawCornerTick (juce::Graphics& graphics, float x, float y, bool left, juce::Colour colour)
    {
        graphics.setColour (colour);
        graphics.fillRect (x, y, 7.0f, 1.5f);
        graphics.fillRect (left ? x : x + 5.5f, y, 1.5f, 7.0f);
    }

    /** Flat-top hexagons over the area, like Auris's hex ornament. */
    juce::Path makeHexOrnament (juce::Rectangle<float> area, float radius)
    {
        juce::Path path;
        const auto horizontalStep = radius * 1.5f;
        const auto verticalStep = radius * std::sqrt (3.0f);
        int column = 0;
        for (auto centreX = area.getX(); centreX - radius <= area.getRight(); centreX += horizontalStep, ++column)
        {
            for (auto centreY = area.getY() + (column % 2 == 1 ? verticalStep * 0.5f : 0.0f); centreY - radius <= area.getBottom();
                 centreY += verticalStep)
            {
                for (int corner = 0; corner < 6; ++corner)
                {
                    const auto angle = juce::MathConstants<float>::pi / 3.0f * static_cast<float> (corner);
                    const juce::Point<float> vertex (centreX + radius * std::cos (angle), centreY + radius * std::sin (angle));
                    if (corner == 0)
                        path.startNewSubPath (vertex);
                    else
                        path.lineTo (vertex);
                }
                path.closeSubPath();
            }
        }
        return path;
    }
} // namespace

TunerDisplayComponent::TunerDisplayComponent (GigabullLookAndFeel& gigabullLookAndFeel)
    : style (gigabullLookAndFeel),
      bullIcon (juce::ImageCache::getFromMemory (BinaryData::gigabull_icon_png, BinaryData::gigabull_icon_pngSize)),
      logo (juce::ImageCache::getFromMemory (BinaryData::gigabull_logo_png, BinaryData::gigabull_logo_pngSize)),
      hexOrnament (makeHexOrnament ({ 300.0f, 8.0f, 292.0f, 84.0f }, 13.0f))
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

juce::Colour TunerDisplayComponent::readingColour() const
{
    return state.hasNote ? Palette::forCents (state.cents) : Palette::textMuted.withAlpha (0.45f);
}

void TunerDisplayComponent::paint (juce::Graphics& graphics)
{
    // Pixel art stays crisp when the window is scaled.
    graphics.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    paintFrame (graphics);
    paintHeader (graphics);
    paintStatusChip (graphics);
    paintNote (graphics);
    paintFrequency (graphics);
    paintOffset (graphics);
    paintMeter (graphics);
    paintFooter (graphics);
}

void TunerDisplayComponent::paintFrame (juce::Graphics& graphics) const
{
    graphics.fillAll (Palette::background);
    const auto frame = chamferedRectangle (frameArea, 18.0f);
    graphics.setColour (Palette::panel.interpolatedWith (Palette::background, 0.5f));
    graphics.fillPath (frame);

    // The hex ornament fades in from the left across the top right corner.
    graphics.saveState();
    graphics.reduceClipRegion (frame);
    graphics.setGradientFill (juce::ColourGradient (Palette::gold.withAlpha (0.0f), 300.0f, 0.0f,
                                                    Palette::gold.withAlpha (0.09f), 592.0f, 0.0f, false));
    graphics.strokePath (hexOrnament, juce::PathStrokeType (1.0f));
    graphics.restoreState();

    graphics.setColour (Palette::gold.withAlpha (0.55f));
    graphics.strokePath (frame, juce::PathStrokeType (1.0f));
}

void TunerDisplayComponent::paintHeader (juce::Graphics& graphics) const
{
    const auto logoArea = juce::Rectangle<float> (28.0f, 26.0f, static_cast<float> (logo.getWidth()) * 1.6f,
                                                  static_cast<float> (logo.getHeight()) * 1.6f);
    drawTinted (graphics, logo, logoArea.expanded (2.0f), Palette::gold.withAlpha (0.12f)); // gb-glow
    drawTinted (graphics, logo, logoArea, Palette::gold);

    graphics.setColour (Palette::gold);
    graphics.setFont (style.displayFont (26.0f, true));
    graphics.drawText ("TUNER", juce::Rectangle<float> (logoArea.getRight() + 12.0f, 24.0f, 110.0f, 40.0f),
                       juce::Justification::centredLeft);

    graphics.setColour (Palette::cyan);
    graphics.setFont (style.monoFont (12.0f).withExtraKerningFactor (0.25f));
    graphics.drawText (juce::String (juce::CharPointer_UTF8 ("// GUITAR \xc2\xb7 BASS \xc2\xb7 CHROMATIC")), juce::Rectangle<float> (28.0f, 70.0f, 340.0f, 14.0f),
                       juce::Justification::centredLeft);
}

void TunerDisplayComponent::paintStatusChip (juce::Graphics& graphics) const
{
    const juce::Rectangle<float> chip { 392.0f, 30.0f, 180.0f, 28.0f };
    auto accent = Palette::textMuted;
    juce::String text = "NO SIGNAL";
    if (state.held)
    {
        accent = Palette::gold;
        text = "HOLD";
    }
    else if (state.hasNote)
    {
        accent = Palette::cyan;
        text = "SIGNAL LOCK";
    }

    const auto outline = chamferedRectangle (chip, 7.0f);
    graphics.setColour (accent.withAlpha (0.06f));
    graphics.fillPath (outline);
    graphics.setColour (accent.withAlpha (0.4f));
    graphics.strokePath (outline, juce::PathStrokeType (1.0f));

    // The status dot blinks like the site's live markers while a string is locked.
    const auto dotOn = ! state.hasNote || state.held || state.blinkOn;
    const juce::Rectangle<float> dot { chip.getX() + 12.0f, chip.getCentreY() - 3.5f, 7.0f, 7.0f };
    if (dotOn && accent != Palette::textMuted)
    {
        graphics.setColour (accent.withAlpha (0.3f));
        graphics.fillEllipse (dot.expanded (3.0f));
    }
    graphics.setColour (dotOn ? accent : accent.withAlpha (0.25f));
    graphics.fillEllipse (dot);

    graphics.setColour (accent);
    graphics.setFont (style.monoFont (11.0f).withExtraKerningFactor (0.2f));
    graphics.drawText (text, juce::Rectangle<float> (chip.getX() + 26.0f, chip.getY(), 100.0f, chip.getHeight()),
                       juce::Justification::centredLeft);

    // Input level: six bars rising left to right.
    for (int bar = 0; bar < 6; ++bar)
    {
        const auto height = 4.0f + 2.0f * static_cast<float> (bar);
        const juce::Rectangle<float> box { chip.getRight() - 46.0f + 6.0f * static_cast<float> (bar), chip.getCentreY() + 7.0f - height,
                                           4.0f, height };
        const auto lit = state.signalLevel * 6.0f > static_cast<float> (bar) + 0.5f;
        graphics.setColour (lit ? Palette::cyan : Palette::borderBright);
        graphics.fillRect (box);
    }
}

void TunerDisplayComponent::paintPanel (juce::Graphics& graphics, juce::Rectangle<float> area, const juce::String& title,
                                        const juce::String& code, bool accent) const
{
    const auto outline = chamferedRectangle (area, 14.0f);
    if (accent)
    {
        graphics.setColour (Palette::gold.withAlpha (0.12f));
        graphics.strokePath (outline, juce::PathStrokeType (5.0f));
    }
    graphics.setColour (Palette::panel);
    graphics.fillPath (outline);

    // The inset header strip with a corner tick either side of the title.
    graphics.saveState();
    graphics.reduceClipRegion (outline);
    graphics.setColour (Palette::inset);
    graphics.fillRect (area.withHeight (panelHeaderHeight));
    graphics.restoreState();
    graphics.setColour (Palette::border);
    graphics.fillRect (area.getX(), area.getY() + panelHeaderHeight, area.getWidth(), 1.0f);

    const auto tickColour = accent ? Palette::gold : Palette::amberDim;
    const auto titleFont = style.displayFont (14.0f, true);
    const auto titleWidth = juce::GlyphArrangement::getStringWidth (titleFont, title);
    const auto titleX = area.getX() + 30.0f;
    drawCornerTick (graphics, titleX - 13.0f, area.getY() + 9.0f, true, tickColour);
    graphics.setColour (accent ? Palette::gold : Palette::textPrimary);
    graphics.setFont (titleFont);
    graphics.drawText (title, juce::Rectangle<float> (titleX, area.getY(), titleWidth + 4.0f, panelHeaderHeight),
                       juce::Justification::centredLeft);
    drawCornerTick (graphics, titleX + titleWidth + 6.0f, area.getY() + 9.0f, false, tickColour);

    graphics.setColour (Palette::textMuted);
    graphics.setFont (style.monoFont (10.0f).withExtraKerningFactor (0.15f));
    graphics.drawText (code, juce::Rectangle<float> (area.getX(), area.getY(), area.getWidth() - 12.0f, panelHeaderHeight),
                       juce::Justification::centredRight);

    graphics.setColour (accent ? Palette::gold : Palette::borderBright);
    graphics.strokePath (outline, juce::PathStrokeType (1.0f));
}

void TunerDisplayComponent::paintNote (juce::Graphics& graphics) const
{
    paintPanel (graphics, notePanel, "NOTE", state.hasNote ? "MIDI " + juce::String (state.midiNote) : "MIDI --", false);

    const juce::Rectangle<float> bull { notePanel.getX() + 14.0f, notePanel.getY() + 46.0f, 48.0f, 48.0f };
    if (state.hasNote && state.inTune)
        for (auto grow : { 6.0f, 3.0f })
            drawTinted (graphics, bullIcon, bull.expanded (grow), Palette::cyan.withAlpha (0.15f));
    drawTinted (graphics, bullIcon, bull, state.hasNote ? readingColour() : Palette::textMuted.withAlpha (0.3f));

    const juce::Rectangle<float> area { notePanel.getX() + 70.0f, notePanel.getY() + panelHeaderHeight + 4.0f,
                                        notePanel.getWidth() - 80.0f, notePanel.getHeight() - panelHeaderHeight - 8.0f };
    graphics.setColour (readingColour());
    if (! state.hasNote)
    {
        graphics.setFont (style.accentFont (64.0f));
        graphics.drawText ("-", area, juce::Justification::centred);
        return;
    }

    const juce::String name (noteName (state.midiNote));
    const juce::String octave (noteOctave (state.midiNote));
    const auto nameFont = style.accentFont (72.0f);
    const auto octaveFont = style.accentFont (26.0f);
    const auto nameWidth = juce::GlyphArrangement::getStringWidth (nameFont, name);
    const auto octaveWidth = juce::GlyphArrangement::getStringWidth (octaveFont, octave);
    const auto left = area.getCentreX() - (nameWidth + octaveWidth + 4.0f) * 0.5f;

    graphics.setFont (nameFont);
    graphics.drawText (name, juce::Rectangle<float> (left, area.getY(), nameWidth + 4.0f, area.getHeight()), juce::Justification::centredLeft);
    graphics.setFont (octaveFont);
    graphics.drawText (octave, juce::Rectangle<float> (left + nameWidth + 4.0f, area.getBottom() - 40.0f, octaveWidth + 4.0f, 28.0f),
                       juce::Justification::centredLeft);
}

void TunerDisplayComponent::paintFrequency (juce::Graphics& graphics) const
{
    paintPanel (graphics, frequencyPanel, "FREQUENCY", "HZ", false);

    const auto body = frequencyPanel.withTrimmedTop (panelHeaderHeight);
    graphics.setColour (state.hasNote ? Palette::textPrimary : Palette::textMuted.withAlpha (0.45f));
    graphics.setFont (style.monoFont (32.0f));
    graphics.drawText (state.hasNote ? juce::String (state.frequency, 2) : "---.--", body.withHeight (54.0f).translated (0.0f, 6.0f),
                       juce::Justification::centred);

    graphics.setColour (Palette::textMuted);
    graphics.setFont (style.monoFont (10.0f).withExtraKerningFactor (0.15f));
    const auto target = state.hasNote ? "TARGET " + juce::String (noteFrequency (state.midiNote, state.referencePitch), 2) : juce::String ("TARGET --");
    graphics.drawText (target, body.withTrimmedTop (60.0f).withHeight (16.0f), juce::Justification::centred);
}

void TunerDisplayComponent::paintOffset (juce::Graphics& graphics) const
{
    paintPanel (graphics, offsetPanel, "OFFSET", "CENTS", false);

    const auto body = offsetPanel.withTrimmedTop (panelHeaderHeight);
    graphics.setColour (readingColour());
    graphics.setFont (style.monoFont (32.0f));
    graphics.drawText (state.hasNote ? formatCents (state.cents) : "--.-", body.withHeight (54.0f).translated (0.0f, 6.0f),
                       juce::Justification::centred);

    juce::String advice = "PLAY A STRING";
    if (state.hasNote)
        advice = state.inTune ? "IN TUNE" : (state.cents < 0.0f ? "FLAT // TUNE UP" : "SHARP // TUNE DOWN");
    graphics.setFont (style.monoFont (10.0f).withExtraKerningFactor (0.15f));
    graphics.drawText (advice, body.withTrimmedTop (60.0f).withHeight (16.0f), juce::Justification::centred);
}

void TunerDisplayComponent::paintMeter (juce::Graphics& graphics) const
{
    paintPanel (graphics, meterPanel, "PITCH OFFSET", "-50 / +50 CENTS", true);

    // Scale: a label every 25 cents, a tick every 5.
    graphics.setFont (style.monoFont (11.0f));
    for (int tick = -10; tick <= 10; ++tick)
    {
        const auto cents = static_cast<float> (tick) * 5.0f;
        const auto x = xForCents (cents);
        const auto major = tick % 5 == 0;
        graphics.setColour (tick == 0 ? Palette::cyan : (major ? Palette::textSecondary : Palette::textMuted.withAlpha (0.6f)));
        graphics.fillRect (x - 0.5f, trough.getY() - (major ? 8.0f : 4.0f), 1.0f, major ? 8.0f : 4.0f);
        if (major)
            graphics.drawText (tick > 0 ? "+" + juce::String (juce::roundToInt (cents)) : juce::String (juce::roundToInt (cents)),
                               juce::Rectangle<float> (x - 20.0f, trough.getY() - 22.0f, 40.0f, 12.0f), juce::Justification::centred);
    }

    // The trough, with the in-tune zone marked.
    graphics.setColour (Palette::inset);
    graphics.fillRect (trough);
    const auto inTuneLeft = xForCents (-2.0f), inTuneRight = xForCents (2.0f);
    graphics.setColour (Palette::cyan.withAlpha (0.1f));
    graphics.fillRect (juce::Rectangle<float>::leftTopRightBottom (inTuneLeft, trough.getY(), inTuneRight, trough.getBottom()));

    // Auto-Tune 8's bar: it fills from zero toward the reading. Flat fills left, sharp fills right.
    if (state.barBrightness > 0.01f)
    {
        const auto barColour = Palette::forCents (state.barCents).withMultipliedAlpha (state.barBrightness);
        const auto centre = trough.getCentreX(), end = xForCents (state.barCents);
        const auto bar = juce::Rectangle<float>::leftTopRightBottom (std::min (centre, end), trough.getY() + 3.0f, std::max (centre, end),
                                                                     trough.getBottom() - 3.0f);
        graphics.setColour (barColour.withMultipliedAlpha (0.25f));
        graphics.fillRect (bar.expanded (2.0f, 3.0f)); // Auris glow
        graphics.setColour (barColour);
        graphics.fillRect (bar);

        // Cut into segments like the Auris progress bar, with a bright leading edge.
        graphics.setColour (Palette::inset);
        for (auto cents = centsPerSegment; cents < meterRange; cents += centsPerSegment)
            for (auto side : { -1.0f, 1.0f })
            {
                const auto x = xForCents (side * cents);
                if (x > bar.getX() + 1.0f && x < bar.getRight() - 1.0f)
                    graphics.fillRect (x - 0.75f, bar.getY(), 1.5f, bar.getHeight());
            }
        graphics.setColour (Palette::bright.withMultipliedAlpha (state.barBrightness));
        graphics.fillRect (end - 1.0f, trough.getY() + 1.0f, 2.0f, trough.getHeight() - 2.0f);
    }

    graphics.setColour (Palette::cyan);
    graphics.fillRect (trough.getCentreX() - 0.5f, trough.getY() - 2.0f, 1.0f, trough.getHeight() + 4.0f);
    graphics.setColour (Palette::borderBright);
    graphics.drawRect (trough, 1.0f);

    // The Hold tab that hangs under the centre, as on Auto-Tune 8. The editor puts the button in it.
    const auto tab = holdButtonArea().toFloat().expanded (8.0f, 4.0f).withTop (trough.getBottom());
    graphics.setColour (Palette::inset);
    graphics.fillRect (tab);
    graphics.setColour (Palette::borderBright);
    graphics.fillRect (tab.getX(), tab.getY(), 1.0f, tab.getHeight());
    graphics.fillRect (tab.getRight() - 1.0f, tab.getY(), 1.0f, tab.getHeight());
    graphics.fillRect (tab.getX(), tab.getBottom() - 1.0f, tab.getWidth(), 1.0f);

    graphics.setColour (Palette::textMuted);
    graphics.setFont (style.monoFont (11.0f).withExtraKerningFactor (0.2f));
    graphics.drawText ("<< FLAT", juce::Rectangle<float> (trough.getX(), trough.getBottom() + 8.0f, 120.0f, 14.0f),
                       juce::Justification::centredLeft);
    graphics.drawText ("SHARP >>", juce::Rectangle<float> (trough.getRight() - 120.0f, trough.getBottom() + 8.0f, 120.0f, 14.0f),
                       juce::Justification::centredRight);
}

void TunerDisplayComponent::paintFooter (juce::Graphics& graphics) const
{
    const auto slider = referenceSliderArea().toFloat();
    graphics.setFont (style.monoFont (11.0f).withExtraKerningFactor (0.2f));
    graphics.setColour (Palette::textMuted);
    graphics.drawText ("A4 REF", juce::Rectangle<float> (28.0f, slider.getY(), 64.0f, slider.getHeight()), juce::Justification::centredLeft);
    graphics.setColour (Palette::textPrimary);
    graphics.setFont (style.monoFont (14.0f));
    graphics.drawText (juce::String (state.referencePitch, 1) + " HZ",
                       juce::Rectangle<float> (slider.getRight() + 12.0f, slider.getY(), 100.0f, slider.getHeight()),
                       juce::Justification::centredLeft);
}
} // namespace gigabull::tuner
