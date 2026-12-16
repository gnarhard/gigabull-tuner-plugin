#pragma once

namespace gigabull::tuner
{
struct MeterBallisticsSettings
{
    double attackSeconds = 0.03;  // time constant while following a note: quick, like Auto-Tune 8's bar
    double releaseSeconds = 0.12; // time constant falling back to zero once the note ends
};

/**
    How the pitch bar moves between readings, frame by frame, the way Auto-Tune 8's pitch bar does:
    it fills from zero toward the reading and follows it quickly, then falls back to zero and fades
    when the note stops. Unlike Auto-Tune, which shows the correction it applies, the bar shows how
    far the string is off: flat is negative (left), sharp is positive (right).

    Each step moves a fixed share of the way for its length of time, so the motion is the same at any
    frame rate.
*/
class MeterBallistics
{
public:
    explicit MeterBallistics (MeterBallisticsSettings settings = {});

    /** The latest reading: whether a note sounds and how many cents it is off. */
    void setTarget (bool hasNote, double cents);

    /** Moves the bar on by the time since the last frame. Does nothing while held. */
    void advance (double elapsedSeconds);

    /** Freezes the bar where it is, like Auto-Tune 8's Hold. */
    void setHeld (bool shouldHold) { held = shouldHold; }
    bool isHeld() const { return held; }

    /** Where the bar reaches, in cents: negative is flat. */
    double position() const { return shownCents; }

    /** How bright the bar is, 0 to 1: full while a note sounds, fading after it ends. */
    double brightness() const { return shownBrightness; }

private:
    MeterBallisticsSettings settings;
    bool targetHasNote = false;
    double targetCents = 0.0;
    double shownCents = 0.0;
    double shownBrightness = 0.0;
    bool held = false;
};
} // namespace gigabull::tuner
