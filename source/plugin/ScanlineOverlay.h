#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace gigabull::tuner
{
/** gigabull.net's CRT pass over everything: dark scan lines every 3 px and a vignette. Ignores the mouse. */
class ScanlineOverlay : public juce::Component
{
public:
    ScanlineOverlay();

    void paint (juce::Graphics& graphics) override;
};
} // namespace gigabull::tuner
