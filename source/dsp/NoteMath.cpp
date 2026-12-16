#include "NoteMath.h"

#include <array>
#include <cmath>

namespace gigabull::tuner
{
NoteEstimate nearestNote (double frequency, double referencePitch)
{
    const auto exactNote = 69.0 + 12.0 * std::log2 (frequency / referencePitch);
    const auto midiNote = static_cast<int> (std::lround (exactNote));
    return { midiNote, (exactNote - midiNote) * 100.0 };
}

std::string noteName (int midiNote)
{
    static constexpr std::array<const char*, 12> names { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[static_cast<size_t> (((midiNote % 12) + 12) % 12)];
}

int noteOctave (int midiNote)
{
    return static_cast<int> (std::floor (midiNote / 12.0)) - 1;
}

double noteFrequency (int midiNote, double referencePitch)
{
    return referencePitch * std::exp2 ((midiNote - 69) / 12.0);
}

double centsBetween (double fromFrequency, double toFrequency)
{
    return 1200.0 * std::log2 (toFrequency / fromFrequency);
}
} // namespace gigabull::tuner
