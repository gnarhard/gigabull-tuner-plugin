#pragma once

#include <string>

namespace gigabull::tuner
{
struct NoteEstimate
{
    int midiNote = 0;   // 69 is A4
    double cents = 0.0; // distance from that note, -50 to +50
};

/** The nearest equal tempered note to a frequency, with A4 tuned to referencePitch. */
NoteEstimate nearestNote (double frequency, double referencePitch);

/** "E", "F#" and so on, sharps only, as guitar and bass tuners show them. */
std::string noteName (int midiNote);

/** Scientific pitch octave: E2 is the low string of a guitar. */
int noteOctave (int midiNote);

/** The frequency of a note, with A4 tuned to referencePitch. */
double noteFrequency (int midiNote, double referencePitch);

/** Cents from frequency a to frequency b. */
double centsBetween (double fromFrequency, double toFrequency);
} // namespace gigabull::tuner
