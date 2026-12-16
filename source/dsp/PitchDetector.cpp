#include "PitchDetector.h"

#include <algorithm>
#include <cmath>

namespace gigabull::tuner
{
namespace
{
    size_t nextPowerOfTwo (size_t value)
    {
        size_t power = 1;
        while (power < value)
            power <<= 1;
        return power;
    }

    /** Offset of the true minimum from the middle of three samples, -1 to 1. */
    double parabolicOffset (double before, double middle, double after)
    {
        const auto curvature = before - 2.0 * middle + after;
        if (curvature <= 0.0)
            return 0.0;
        return std::clamp (0.5 * (before - after) / curvature, -1.0, 1.0);
    }
} // namespace

PitchDetector::PitchDetector (PitchDetectorSettings detectorSettings)
    : settings (detectorSettings)
{
}

void PitchDetector::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    factor = std::max (1, static_cast<int> (std::lround (sampleRate / settings.analysisRate)));
    decimatedRate = sampleRate / factor;

    window = static_cast<size_t> (std::ceil (settings.windowSeconds * decimatedRate));
    lowestLag = std::max<size_t> (2, static_cast<size_t> (std::floor (decimatedRate / settings.highestFrequency)));
    highestLag = static_cast<size_t> (std::ceil (decimatedRate / settings.lowestFrequency));
    hop = std::max<size_t> (1, static_cast<size_t> (std::lround (settings.hopSeconds * decimatedRate)));

    const auto frameLength = window + highestLag + 2;
    frame.assign (frameLength, 0.0);
    difference.assign (highestLag + 2, 0.0);
    normalized.assign (highestLag + 2, 0.0);
    decimatedRing.assign (nextPowerOfTwo (frameLength), 0.0);

    const auto fullRateFrameLength = (window + highestLag + 4) * static_cast<size_t> (factor);
    fullRateFrame.assign (fullRateFrameLength, 0.0);
    refinedDifference.assign (static_cast<size_t> (4 * factor + 8), 0.0);
    fullRateRing.assign (nextPowerOfTwo (fullRateFrameLength), 0.0);

    const auto lowPassCutoff = std::min (settings.lowPassFrequency, 0.3 * sampleRate);
    highPass.setHighPass (sampleRate, settings.highPassFrequency, 0.7071);
    lowPassFirst.setLowPass (sampleRate, lowPassCutoff, 0.5412); // 4th order Butterworth
    lowPassSecond.setLowPass (sampleRate, lowPassCutoff, 1.3066);
    reset();
}

void PitchDetector::reset()
{
    highPass.reset();
    lowPassFirst.reset();
    lowPassSecond.reset();
    std::fill (fullRateRing.begin(), fullRateRing.end(), 0.0);
    std::fill (decimatedRing.begin(), decimatedRing.end(), 0.0);
    fullRateWrite = decimatedWrite = 0;
    phase = 0;
    samplesSinceAnalysis = decimatedSamplesSeen = 0;
    latest = {};
}

int PitchDetector::push (const float* samples, int count)
{
    int readings = 0;
    const auto fullRateMask = fullRateRing.size() - 1;
    const auto decimatedMask = decimatedRing.size() - 1;

    for (int index = 0; index < count; ++index)
    {
        const auto filtered = lowPassSecond.process (lowPassFirst.process (highPass.process (samples[index])));
        fullRateRing[fullRateWrite] = filtered;
        fullRateWrite = (fullRateWrite + 1) & fullRateMask;

        if (++phase < factor)
            continue;

        phase = 0;
        decimatedRing[decimatedWrite] = filtered;
        decimatedWrite = (decimatedWrite + 1) & decimatedMask;
        ++decimatedSamplesSeen;

        if (++samplesSinceAnalysis >= hop && decimatedSamplesSeen >= frame.size())
        {
            samplesSinceAnalysis = 0;
            latest = analyse();
            ++readings;
        }
    }

    return readings;
}

void PitchDetector::copyLatest (const std::vector<double>& ring, size_t writeIndex, std::vector<double>& destination, size_t count)
{
    const auto mask = ring.size() - 1;
    const auto start = writeIndex + ring.size() - count;
    for (size_t index = 0; index < count; ++index)
        destination[index] = ring[(start + index) & mask];
}

PitchReading PitchDetector::analyse()
{
    copyLatest (decimatedRing, decimatedWrite, frame, frame.size());

    PitchReading reading;
    double energy = 0.0;
    for (size_t index = frame.size() - window; index < frame.size(); ++index)
        energy += frame[index] * frame[index];
    reading.levelDecibels = 10.0 * std::log10 (energy / static_cast<double> (window) + 1.0e-12);

    if (reading.levelDecibels < settings.silenceDecibels)
        return reading;

    // YIN: difference function, then the cumulative mean normalized difference.
    for (size_t lag = 1; lag <= highestLag; ++lag)
    {
        double sum = 0.0;
        for (size_t index = 0; index < window; ++index)
        {
            const auto delta = frame[index] - frame[index + lag];
            sum += delta * delta;
        }
        difference[lag] = sum;
    }

    normalized[0] = 1.0;
    double runningSum = 0.0;
    for (size_t lag = 1; lag <= highestLag; ++lag)
    {
        runningSum += difference[lag];
        normalized[lag] = runningSum > 0.0 ? difference[lag] * static_cast<double> (lag) / runningSum : 1.0;
    }

    size_t bestLag = 0;
    for (size_t lag = lowestLag; lag < highestLag; ++lag)
    {
        if (normalized[lag] < settings.threshold)
        {
            while (lag + 1 < highestLag && normalized[lag + 1] < normalized[lag])
                ++lag;
            bestLag = lag;
            break;
        }
    }

    if (bestLag == 0)
    {
        bestLag = lowestLag;
        for (size_t lag = lowestLag; lag < highestLag; ++lag)
            if (normalized[lag] < normalized[bestLag])
                bestLag = lag;

        if (normalized[bestLag] > settings.unvoicedLimit)
            return reading;
    }

    const auto coarsePeriod = static_cast<double> (bestLag)
                              + parabolicOffset (normalized[bestLag - 1], normalized[bestLag], normalized[bestLag + 1]);
    const auto period = factor > 1 ? refinePeriod (coarsePeriod * factor) : coarsePeriod;

    reading.clarity = std::clamp (1.0 - normalized[bestLag], 0.0, 1.0);
    reading.frequency = sampleRate / period;
    if (reading.frequency < settings.lowestFrequency * 0.97 || reading.frequency > settings.highestFrequency * 1.03)
        reading.frequency = 0.0;
    return reading;
}

double PitchDetector::refinePeriod (double coarsePeriod) const
{
    const auto lowLag = static_cast<size_t> (std::max (1.0, std::floor (coarsePeriod - factor - 1.0)));
    const auto highLag = static_cast<size_t> (std::ceil (coarsePeriod + factor + 1.0));
    const auto fullRateWindow = window * static_cast<size_t> (factor);
    const auto needed = fullRateWindow + highLag + 1;
    if (needed > fullRateFrame.size() || highLag - lowLag + 1 > refinedDifference.size())
        return coarsePeriod;

    copyLatest (fullRateRing, fullRateWrite, fullRateFrame, needed);

    size_t bestIndex = 0;
    auto bestSum = -1.0;
    for (size_t lag = lowLag; lag <= highLag; ++lag)
    {
        double sum = 0.0;
        for (size_t index = 0; index < fullRateWindow; ++index)
        {
            const auto delta = fullRateFrame[index] - fullRateFrame[index + lag];
            sum += delta * delta;
        }
        refinedDifference[lag - lowLag] = sum;
        if (bestSum < 0.0 || sum < bestSum)
        {
            bestSum = sum;
            bestIndex = lag - lowLag;
        }
    }

    // A minimum on the edge of the band means the coarse estimate was off: keep it.
    if (bestIndex == 0 || bestIndex == highLag - lowLag)
        return coarsePeriod;

    return static_cast<double> (lowLag + bestIndex)
           + parabolicOffset (refinedDifference[bestIndex - 1], refinedDifference[bestIndex], refinedDifference[bestIndex + 1]);
}
} // namespace gigabull::tuner
