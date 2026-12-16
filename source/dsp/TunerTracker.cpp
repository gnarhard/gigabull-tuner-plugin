#include "TunerTracker.h"

#include "NoteMath.h"

#include <algorithm>
#include <cmath>

namespace gigabull::tuner
{
TunerTracker::TunerTracker (TunerTrackerSettings trackerSettings)
    : settings (trackerSettings)
{
}

void TunerTracker::reset()
{
    shown = {};
    recentCount = recentNext = 0;
    candidateNote = candidateReadings = 0;
    silentSeconds = 0.0;
}

TunerDisplay TunerTracker::update (const PitchReading& reading, double referencePitch, double elapsedSeconds)
{
    if (! reading.hasPitch())
    {
        silentSeconds += elapsedSeconds;
        candidateReadings = 0;
        if (silentSeconds >= settings.holdSeconds)
            reset();
        return shown;
    }

    silentSeconds = 0.0;

    if (shown.hasNote)
    {
        const auto fromShownNote = centsBetween (noteFrequency (shown.midiNote, referencePitch), reading.frequency);
        if (std::abs (fromShownNote) <= settings.sameNoteCents)
        {
            candidateReadings = 0;
            remember (reading.frequency);
            const auto median = medianFrequency();
            const auto cents = centsBetween (noteFrequency (shown.midiNote, referencePitch), median);
            shown.cents += settings.smoothing * (cents - shown.cents);
            shown.frequency = median;
            shown.inTune = std::abs (shown.cents) <= settings.inTuneCents;
            return shown;
        }
    }

    // A different note (or the first one): it must repeat before the display follows it.
    const auto estimate = nearestNote (reading.frequency, referencePitch);
    if (candidateReadings > 0 && estimate.midiNote == candidateNote)
        ++candidateReadings;
    else
    {
        candidateNote = estimate.midiNote;
        candidateReadings = 1;
    }

    if (candidateReadings >= settings.readingsToChangeNote)
        showNote (estimate.midiNote, reading.frequency, referencePitch);

    return shown;
}

void TunerTracker::showNote (int midiNote, double frequency, double referencePitch)
{
    recentCount = recentNext = 0;
    candidateReadings = 0;
    remember (frequency);
    shown.hasNote = true;
    shown.midiNote = midiNote;
    shown.frequency = frequency;
    shown.cents = centsBetween (noteFrequency (midiNote, referencePitch), frequency);
    shown.inTune = std::abs (shown.cents) <= settings.inTuneCents;
}

void TunerTracker::remember (double frequency)
{
    recent[recentNext] = frequency;
    recentNext = (recentNext + 1) % recent.size();
    recentCount = std::min (recentCount + 1, recent.size());
}

double TunerTracker::medianFrequency() const
{
    std::array<double, 5> sorted {};
    for (size_t index = 0; index < recentCount; ++index)
    {
        // Insertion sort: at most five values.
        auto position = index;
        while (position > 0 && sorted[position - 1] > recent[index])
        {
            sorted[position] = sorted[position - 1];
            --position;
        }
        sorted[position] = recent[index];
    }
    if (recentCount % 2 == 1)
        return sorted[recentCount / 2];
    return 0.5 * (sorted[recentCount / 2 - 1] + sorted[recentCount / 2]);
}
} // namespace gigabull::tuner
