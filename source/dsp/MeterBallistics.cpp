#include "MeterBallistics.h"

#include <cmath>

namespace gigabull::tuner
{
MeterBallistics::MeterBallistics (MeterBallisticsSettings ballisticsSettings)
    : settings (ballisticsSettings)
{
}

void MeterBallistics::setTarget (bool hasNote, double cents)
{
    targetHasNote = hasNote;
    targetCents = hasNote ? cents : 0.0;
}

void MeterBallistics::advance (double elapsedSeconds)
{
    if (held || elapsedSeconds <= 0.0)
        return;

    const auto timeConstant = targetHasNote ? settings.attackSeconds : settings.releaseSeconds;
    const auto share = 1.0 - std::exp (-elapsedSeconds / timeConstant);
    shownCents += share * (targetCents - shownCents);
    shownBrightness += share * ((targetHasNote ? 1.0 : 0.0) - shownBrightness);
}
} // namespace gigabull::tuner
