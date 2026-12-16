#include "Biquad.h"

#include <cmath>
#include <numbers>

namespace gigabull::tuner
{
void Biquad::setLowPass (double sampleRate, double cutoffFrequency, double quality)
{
    const auto omega = 2.0 * std::numbers::pi * cutoffFrequency / sampleRate;
    const auto alpha = std::sin (omega) / (2.0 * quality);
    const auto cosine = std::cos (omega);
    setCoefficients ((1.0 - cosine) / 2.0, 1.0 - cosine, (1.0 - cosine) / 2.0, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
}

void Biquad::setHighPass (double sampleRate, double cutoffFrequency, double quality)
{
    const auto omega = 2.0 * std::numbers::pi * cutoffFrequency / sampleRate;
    const auto alpha = std::sin (omega) / (2.0 * quality);
    const auto cosine = std::cos (omega);
    setCoefficients ((1.0 + cosine) / 2.0, -(1.0 + cosine), (1.0 + cosine) / 2.0, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
}

void Biquad::reset()
{
    state1 = 0.0;
    state2 = 0.0;
}

void Biquad::setCoefficients (double b0, double b1, double b2, double a0, double a1, double a2)
{
    feedforward0 = b0 / a0;
    feedforward1 = b1 / a0;
    feedforward2 = b2 / a0;
    feedback1 = a1 / a0;
    feedback2 = a2 / a0;
    reset();
}
} // namespace gigabull::tuner
