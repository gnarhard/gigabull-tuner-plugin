#pragma once

#include "Biquad.h"

#include <cstddef>
#include <vector>

namespace gigabull::tuner
{
struct PitchReading
{
    double frequency = 0.0;        // 0 when no pitch was found
    double clarity = 0.0;          // 1 is a perfectly periodic signal
    double levelDecibels = -120.0; // RMS level of the analysed window

    bool hasPitch() const { return frequency > 0.0; }
};

struct PitchDetectorSettings
{
    double lowestFrequency = 25.0;    // under a 5 string bass low B (30.87 Hz), room for drop tunings
    double highestFrequency = 1400.0; // above the 24th fret of a guitar's high E
    double threshold = 0.15;          // YIN absolute threshold
    double unvoicedLimit = 0.35;      // when the best dip is above this, there is no pitch
    double silenceDecibels = -60.0;
    double windowSeconds = 0.085;     // over two periods of the lowest note
    double hopSeconds = 0.02;
    double analysisRate = 12000.0;    // the input is filtered and decimated to about this rate
    double lowPassFrequency = 2000.0;
    double highPassFrequency = 18.0;
};

/**
    Monophonic pitch detection for guitar and bass.

    The input is band limited and decimated, the YIN difference function finds the period at
    the low rate, and a second difference search at the full rate, in a narrow band of lags
    around it, gives the sub-cent precision a tuner needs. Not real-time safe to call from the
    audio thread at small block sizes: run it on an analysis thread.
*/
class PitchDetector
{
public:
    explicit PitchDetector (PitchDetectorSettings settings = {});

    /** Allocates every buffer. Call before push, and again when the sample rate changes. */
    void prepare (double sampleRate);
    void reset();

    /** Feeds input at the prepared rate. Returns how many new readings were made. */
    int push (const float* samples, int count);

    PitchReading latestReading() const { return latest; }
    int decimationFactor() const { return factor; }

private:
    PitchReading analyse();
    double refinePeriod (double coarsePeriodAtFullRate) const;
    static void copyLatest (const std::vector<double>& ring, size_t writeIndex, std::vector<double>& destination, size_t count);

    PitchDetectorSettings settings;
    double sampleRate = 0.0;
    double decimatedRate = 0.0;
    int factor = 1;
    int phase = 0;

    size_t window = 0;       // integration window, decimated samples
    size_t lowestLag = 0;    // shortest period searched, decimated samples
    size_t highestLag = 0;   // longest period searched, decimated samples
    size_t hop = 0;
    size_t samplesSinceAnalysis = 0;
    size_t decimatedSamplesSeen = 0;

    Biquad highPass, lowPassFirst, lowPassSecond;

    std::vector<double> fullRateRing, decimatedRing;
    size_t fullRateWrite = 0, decimatedWrite = 0;

    mutable std::vector<double> frame, fullRateFrame, difference, normalized, refinedDifference;
    PitchReading latest;
};
} // namespace gigabull::tuner
