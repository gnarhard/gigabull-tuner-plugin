#pragma once

namespace gigabull::tuner
{
/** A second order filter section (RBJ cookbook coefficients), processed in double precision. */
class Biquad
{
public:
    void setLowPass (double sampleRate, double cutoffFrequency, double quality);
    void setHighPass (double sampleRate, double cutoffFrequency, double quality);
    void reset();

    double process (double input)
    {
        const auto output = feedforward0 * input + state1;
        state1 = feedforward1 * input - feedback1 * output + state2;
        state2 = feedforward2 * input - feedback2 * output;
        return output;
    }

private:
    void setCoefficients (double b0, double b1, double b2, double a0, double a1, double a2);

    double feedforward0 = 1.0, feedforward1 = 0.0, feedforward2 = 0.0;
    double feedback1 = 0.0, feedback2 = 0.0;
    double state1 = 0.0, state2 = 0.0;
};
} // namespace gigabull::tuner
