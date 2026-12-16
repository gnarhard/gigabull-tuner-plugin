#include "AnalysisThread.h"

namespace gigabull::tuner
{
AnalysisThread::AnalysisThread()
    : juce::Thread ("Gigabull Tuner analysis")
{
}

AnalysisThread::~AnalysisThread()
{
    stop();
}

void AnalysisThread::prepare (double sampleRate)
{
    stop();

    // Half a second of input: the thread drains every 10 ms, so this only fills if it stalls.
    const auto capacity = juce::nextPowerOfTwo (static_cast<int> (sampleRate * 0.5));
    queueStorage.assign (static_cast<size_t> (capacity), 0.0f);
    drained.assign (static_cast<size_t> (capacity), 0.0f);
    queue.setTotalSize (capacity);
    queue.reset();

    detector.prepare (sampleRate);
    tracker.reset();
    hopSeconds = PitchDetectorSettings {}.hopSeconds;
    publish (tracker.display(), {});

    startThread (juce::Thread::Priority::low);
}

void AnalysisThread::stop()
{
    stopThread (1000);
}

void AnalysisThread::pushSamples (const float* samples, int count)
{
    const auto scope = queue.write (count);
    if (scope.blockSize1 > 0)
        std::copy_n (samples, scope.blockSize1, queueStorage.data() + scope.startIndex1);
    if (scope.blockSize2 > 0)
        std::copy_n (samples + scope.blockSize1, scope.blockSize2, queueStorage.data() + scope.startIndex2);
}

void AnalysisThread::run()
{
    auto wasAnalysing = false;

    while (! threadShouldExit())
    {
        const auto ready = queue.getNumReady();
        const auto scope = queue.read (ready);
        std::copy_n (queueStorage.data() + scope.startIndex1, scope.blockSize1, drained.data());
        std::copy_n (queueStorage.data() + scope.startIndex2, scope.blockSize2, drained.data() + scope.blockSize1);

        const auto isAnalysing = analysing.load();
        if (isAnalysing && ! wasAnalysing)
        {
            detector.reset();
            tracker.reset();
            publish (tracker.display(), {});
        }
        wasAnalysing = isAnalysing;

        if (isAnalysing && ready > 0)
        {
            auto* samples = drained.data();
            auto remaining = ready;
            while (remaining > 0)
            {
                // Feed in small pieces so every reading reaches the tracker, in order.
                const auto piece = std::min (remaining, 256);
                if (detector.push (samples, piece) > 0)
                {
                    const auto reading = detector.latestReading();
                    publish (tracker.update (reading, referencePitch.load(), hopSeconds), reading);
                }
                samples += piece;
                remaining -= piece;
            }
        }

        wait (10);
    }
}

void AnalysisThread::publish (const TunerDisplay& shown, const PitchReading& reading)
{
    display.midiNote.store (shown.midiNote);
    display.cents.store (static_cast<float> (shown.cents));
    display.frequency.store (static_cast<float> (shown.frequency));
    display.inTune.store (shown.inTune);
    display.levelDecibels.store (static_cast<float> (reading.levelDecibels));
    display.hasNote.store (shown.hasNote);
}
} // namespace gigabull::tuner
