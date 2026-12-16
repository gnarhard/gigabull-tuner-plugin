// Tests for the tuner's pitch detection and display logic. Each test names the bug it guards.
// Runs without JUCE: cmake --build build --target GigabullTunerTests && ctest --test-dir build

#include "../source/dsp/NoteMath.h"
#include "../source/dsp/PitchDetector.h"
#include "../source/dsp/MeterBallistics.h"
#include "../source/dsp/TunerTracker.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <numbers>
#include <random>
#include <string>
#include <vector>

using namespace gigabull::tuner;

namespace
{
int failures = 0;

void expect (bool condition, const std::string& message)
{
    if (! condition)
    {
        ++failures;
        std::printf ("  FAIL: %s\n", message.c_str());
    }
}

using Signal = std::function<double (double time)>;

/** Harmonic tone: amplitudes per harmonic, with an optional exponential decay like a plucked string. */
Signal harmonicTone (double frequency, std::vector<double> amplitudes, double decayPerSecond = 0.0)
{
    return [=] (double time)
    {
        double value = 0.0;
        for (size_t harmonic = 0; harmonic < amplitudes.size(); ++harmonic)
            value += amplitudes[harmonic] * std::sin (2.0 * std::numbers::pi * frequency * static_cast<double> (harmonic + 1) * time);
        return 0.25 * value * std::exp (-decayPerSecond * time);
    };
}

Signal sawtooth (double frequency)
{
    std::vector<double> amplitudes;
    for (int harmonic = 1; harmonic <= 20; ++harmonic)
        amplitudes.push_back (1.0 / harmonic);
    return harmonicTone (frequency, amplitudes);
}

/** Runs a signal through the detector in 512 sample blocks; returns every reading after settleSeconds. */
std::vector<PitchReading> detect (const Signal& signal, double sampleRate, double seconds, double settleSeconds = 0.25)
{
    PitchDetector detector;
    detector.prepare (sampleRate);
    std::vector<float> block (512);
    std::vector<PitchReading> readings;
    const auto total = static_cast<int> (seconds * sampleRate);
    for (int start = 0; start < total; start += static_cast<int> (block.size()))
    {
        for (size_t index = 0; index < block.size(); ++index)
            block[index] = static_cast<float> (signal ((start + static_cast<double> (index)) / sampleRate));
        if (detector.push (block.data(), static_cast<int> (block.size())) > 0 && start / sampleRate >= settleSeconds)
            readings.push_back (detector.latestReading());
    }
    return readings;
}

/** Worst cents error against the expected frequency, or 1000 when any reading has no pitch. */
double worstCentsError (const std::vector<PitchReading>& readings, double expectedFrequency)
{
    if (readings.empty())
        return 1000.0;
    double worst = 0.0;
    for (const auto& reading : readings)
        worst = std::max (worst, reading.hasPitch() ? std::abs (centsBetween (expectedFrequency, reading.frequency)) : 1000.0);
    return worst;
}

char label[160];

// Bug: a period off by a fraction of a sample at the decimated rate shows a high string several cents off.
void testGuitarStringsAreWithinOneCentAtCommonSampleRates()
{
    const double strings[] = { 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 659.26, 1318.5 };
    for (const auto sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const auto frequency : strings)
        {
            const auto error = worstCentsError (detect (harmonicTone (frequency, { 1.0 }), sampleRate, 0.8), frequency);
            std::snprintf (label, sizeof label, "sine %.2f Hz at %.0f Hz is within 1 cent (worst %.3f)", frequency, sampleRate, error);
            expect (error < 1.0, label);
        }
}

// Bug: harmonic-rich bass notes read an octave off, or the window is too short for a 5 string low B.
void testBassStringsWithRichHarmonicsKeepTheirOctave()
{
    const double strings[] = { 30.87, 41.20, 55.0, 73.42, 98.0 };
    for (const auto sampleRate : { 44100.0, 48000.0 })
        for (const auto frequency : strings)
        {
            const auto error = worstCentsError (detect (sawtooth (frequency), sampleRate, 1.0, 0.4), frequency);
            std::snprintf (label, sizeof label, "sawtooth %.2f Hz at %.0f Hz is within 1 cent (worst %.3f)", frequency, sampleRate, error);
            expect (error < 1.0, label);
        }
}

// Bug: a strong second harmonic over a weak fundamental (bass through a small speaker) reads an octave high.
void testWeakFundamentalUnderStrongSecondHarmonicReadsTheFundamental()
{
    const auto error = worstCentsError (detect (harmonicTone (55.0, { 0.3, 1.0, 0.6, 0.3 }), 48000.0, 1.0, 0.4), 55.0);
    std::snprintf (label, sizeof label, "weak fundamental 55 Hz reads 55 Hz (worst %.3f cents)", error);
    expect (error < 1.0, label);
}

// Bug: the decay of a plucked string biases the period and the shown cents drift while it rings.
void testDecayingDetunedPluckReadsItsDetune()
{
    const auto frequency = 82.41 * std::exp2 (7.0 / 1200.0); // low E, 7 cents sharp
    const auto readings = detect (harmonicTone (frequency, { 1.0, 0.7, 0.5, 0.35, 0.2 }, 1.5), 48000.0, 2.0, 0.2);
    expect (! readings.empty(), "pluck produced readings");
    for (const auto& reading : readings)
    {
        if (reading.levelDecibels < -50.0)
            continue;
        const auto estimate = nearestNote (reading.frequency, 440.0);
        std::snprintf (label, sizeof label, "pluck reads E2 +7 cents (got midi %d %+.2f)", estimate.midiNote, estimate.cents);
        const auto correct = reading.hasPitch() && estimate.midiNote == 40 && std::abs (estimate.cents - 7.0) < 1.0;
        expect (correct, label);
        if (! correct)
            return;
    }
}

// Bug: hum, hiss or silence shows a note.
void testSilenceAndNoiseShowNoPitch()
{
    const auto silent = detect ([] (double) { return 0.0; }, 48000.0, 0.5, 0.0);
    bool anyPitch = false;
    for (const auto& reading : silent)
        anyPitch = anyPitch || reading.hasPitch();
    expect (! silent.empty() && ! anyPitch, "silence has no pitch");

    std::mt19937 generator (7);
    std::normal_distribution<double> noise (0.0, 0.2);
    const auto noisy = detect ([&] (double) { return noise (generator); }, 48000.0, 1.0, 0.0);
    size_t pitched = 0;
    for (const auto& reading : noisy)
        pitched += reading.hasPitch() ? 1 : 0;
    std::snprintf (label, sizeof label, "white noise is pitched in under 10%% of readings (%zu of %zu)", pitched, noisy.size());
    expect (pitched * 10 < noisy.size(), label);
}

// Bug: the note name or octave is wrong at the octave boundary, or the reference pitch is ignored.
void testNoteMathNamesNotesAndHonoursTheReference()
{
    expect (noteName (69) == "A" && noteOctave (69) == 4, "midi 69 is A4");
    expect (noteName (40) == "E" && noteOctave (40) == 2, "midi 40 is E2");
    expect (noteName (59) == "B" && noteOctave (59) == 3 && noteName (60) == "C" && noteOctave (60) == 4, "B3 then C4");
    expect (noteName (23) == "B" && noteOctave (23) == 0, "midi 23 is B0, a 5 string bass");
    const auto at440 = nearestNote (446.0, 440.0);
    expect (at440.midiNote == 69 && std::abs (at440.cents - 23.44) < 0.05, "446 Hz is A4 +23.4 cents at A440");
    const auto at432 = nearestNote (432.0, 432.0);
    expect (at432.midiNote == 69 && std::abs (at432.cents) < 1.0e-9, "432 Hz is A4 in tune at A432");
}

PitchReading pitched (double frequency) { return { frequency, 0.95, -20.0 }; }

// Bug: one stray reading flips the shown note, the note vanishes the instant a string fades, or cents jump.
void testTrackerHysteresisHoldAndSmoothing()
{
    TunerTracker tracker;
    const auto step = 0.02;
    tracker.update (pitched (82.41), 440.0, step);
    expect (! tracker.display().hasNote, "one reading does not show a note yet");
    tracker.update (pitched (82.41), 440.0, step);
    expect (tracker.display().hasNote && tracker.display().midiNote == 40 && tracker.display().inTune, "two readings show E2 in tune");

    tracker.update (pitched (164.82), 440.0, step); // one octave glitch
    expect (tracker.display().midiNote == 40, "a single octave glitch keeps E2");
    tracker.update (pitched (110.0), 440.0, step);
    tracker.update (pitched (110.0), 440.0, step);
    expect (tracker.display().midiNote == 45, "two A2 readings move to A2");

    const auto sharp = 110.0 * std::exp2 (30.0 / 1200.0);
    tracker.update (pitched (sharp), 440.0, step);
    expect (tracker.display().midiNote == 45 && tracker.display().cents > 0.0 && tracker.display().cents < 30.0,
            "a sharp reading moves the cents part of the way, on the same note");

    for (int index = 0; index < 20; ++index)
        tracker.update (pitched (sharp), 440.0, step);
    expect (std::abs (tracker.display().cents - 30.0) < 0.5 && ! tracker.display().inTune, "held sharp settles at +30 cents");

    tracker.update ({}, 440.0, 0.3);
    expect (tracker.display().hasNote, "the note holds while the string fades");
    tracker.update ({}, 440.0, 0.4);
    expect (! tracker.display().hasNote, "the note clears after the hold time");
}

// Bug: the bar points the wrong way, moves differently at another frame rate, ignores Hold, or never falls back.
void testMeterBallisticsFollowFallBackAndHold()
{
    MeterBallistics at60, at240;
    at60.setTarget (true, -20.0);
    at240.setTarget (true, -20.0);
    for (int frame = 0; frame < 6; ++frame)
        at60.advance (1.0 / 60.0);
    for (int frame = 0; frame < 24; ++frame)
        at240.advance (1.0 / 240.0);
    expect (at60.position() < 0.0 && at60.position() > -20.0, "a flat string moves the bar left, part of the way after 0.1 s");
    expect (std::abs (at60.position() - at240.position()) < 1.0e-9, "the bar moves the same at 60 and 240 frames a second");
    expect (at60.position() < -19.0 && at60.brightness() > 0.95, "within 0.1 s it is nearly there and fully lit");

    at60.setTarget (true, 15.0);
    at60.advance (0.25);
    expect (std::abs (at60.position() - 15.0) < 0.01, "a sharp string moves it right, to the reading");

    const auto beforeHold = at60.position();
    at60.setHeld (true);
    at60.setTarget (false, 0.0);
    at60.advance (1.0);
    expect (at60.position() == beforeHold && at60.brightness() > 0.95, "Hold freezes the bar");

    at60.setHeld (false);
    at60.advance (0.12);
    expect (at60.position() > 0.0 && at60.position() < 15.0 && at60.brightness() < 0.5, "after the note it falls back and fades");
    at60.advance (1.0);
    expect (std::abs (at60.position()) < 0.01 && at60.brightness() < 0.01, "and rests at zero, dark");
}
} // namespace

int main()
{
    const std::pair<const char*, void (*)()> tests[] = {
        { "guitar strings within one cent", testGuitarStringsAreWithinOneCentAtCommonSampleRates },
        { "bass strings keep their octave", testBassStringsWithRichHarmonicsKeepTheirOctave },
        { "weak fundamental", testWeakFundamentalUnderStrongSecondHarmonicReadsTheFundamental },
        { "decaying detuned pluck", testDecayingDetunedPluckReadsItsDetune },
        { "silence and noise", testSilenceAndNoiseShowNoPitch },
        { "note math", testNoteMathNamesNotesAndHonoursTheReference },
        { "tracker", testTrackerHysteresisHoldAndSmoothing },
        { "meter ballistics", testMeterBallisticsFollowFallBackAndHold },
    };

    for (const auto& [name, test] : tests)
    {
        const auto before = failures;
        test();
        std::printf ("%s %s\n", failures == before ? "PASS" : "FAIL", name);
    }

    std::printf ("%s\n", failures == 0 ? "All tuner tests passed" : "Tuner tests failed");
    return failures == 0 ? 0 : 1;
}
