#pragma once

#include "PitchDetector.h"

#include <array>

namespace gigabull::tuner
{
struct TunerDisplay
{
    bool hasNote = false;
    int midiNote = 0;
    double cents = 0.0;     // smoothed, relative to midiNote
    double frequency = 0.0; // median of the recent readings
    bool inTune = false;
};

struct TunerTrackerSettings
{
    double holdSeconds = 0.6;       // keep showing the note this long after the string fades
    double smoothing = 0.5;         // share of each new reading in the shown cents; the bar smooths the rest
    double inTuneCents = 2.0;
    double sameNoteCents = 60.0;    // hysteresis: a reading this close stays on the shown note
    int readingsToChangeNote = 2;   // a new note must be heard this many times in a row
};

/** Turns raw pitch readings into a steady display: median filter, hysteresis, hold and smoothing. */
class TunerTracker
{
public:
    explicit TunerTracker (TunerTrackerSettings settings = {});

    TunerDisplay update (const PitchReading& reading, double referencePitch, double elapsedSeconds);
    void reset();

    const TunerDisplay& display() const { return shown; }

private:
    void remember (double frequency);
    double medianFrequency() const;
    void showNote (int midiNote, double frequency, double referencePitch);

    TunerTrackerSettings settings;
    TunerDisplay shown;

    std::array<double, 5> recent {};
    size_t recentCount = 0, recentNext = 0;

    int candidateNote = 0;
    int candidateReadings = 0;
    double silentSeconds = 0.0;
};
} // namespace gigabull::tuner
