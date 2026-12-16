#include "ScanlineOverlay.h"

namespace gigabull::tuner
{
ScanlineOverlay::ScanlineOverlay()
{
    setInterceptsMouseClicks (false, false);
}

void ScanlineOverlay::paint (juce::Graphics& graphics)
{
    const auto area = getLocalBounds().toFloat();

    // repeating-linear-gradient(0deg, transparent 0, rgba(0,0,0,.16) 2px, transparent 3px)
    graphics.setColour (juce::Colours::black.withAlpha (0.16f));
    for (auto y = 1.0f; y < area.getHeight(); y += 3.0f)
        graphics.fillRect (area.getX(), y, area.getWidth(), 1.0f);

    // radial-gradient(ellipse at center, transparent 58%, rgba(0,0,0,.55) 100%)
    juce::ColourGradient vignette (juce::Colours::transparentBlack, area.getCentre(),
                                   juce::Colours::black.withAlpha (0.55f), area.getTopLeft(), true);
    vignette.addColour (0.58, juce::Colours::transparentBlack);
    graphics.setGradientFill (vignette);
    graphics.fillRect (area);
}
} // namespace gigabull::tuner
