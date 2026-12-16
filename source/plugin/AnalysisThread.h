#pragma once

#include "PitchDetector.h"
#include "TunerTracker.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <vector>

namespace gigabull::tuner
{
/** What the editor shows. Written by the analysis thread, read by the editor's timer. */
struct PublishedDisplay
{
    std::atomic<bool> hasNote { false };
    std::atomic<int> midiNote { 0 };
    std::atomic<float> cents { 0.0f };
    std::atomic<float> frequency { 0.0f };
    std::atomic<bool> inTune { false };
    std::atomic<float> levelDecibels { -120.0f };
};

/**
    Runs pitch detection away from the audio thread. The audio thread only writes samples into a
    lock-free single producer, single consumer queue (pushSamples); this thread drains it every
    few milliseconds. While no editor is open the samples are dropped unanalysed.
*/
class AnalysisThread : private juce::Thread
{
public:
    AnalysisThread();
    ~AnalysisThread() override;

    /** Stops the thread, sizes every buffer for the rate, and starts it again. Not on the audio thread. */
    void prepare (double sampleRate);
    void stop();

    /** Audio thread: real-time safe. Drops samples when the queue is full. */
    void pushSamples (const float* samples, int count);

    void setAnalysing (bool shouldAnalyse) { analysing.store (shouldAnalyse); }
    void setReferencePitch (float pitch) { referencePitch.store (pitch); }

    const PublishedDisplay& published() const { return display; }

private:
    void run() override;
    void publish (const TunerDisplay& shown, const PitchReading& reading);

    juce::AbstractFifo queue { 1 };
    std::vector<float> queueStorage, drained;

    PitchDetector detector;
    TunerTracker tracker;
    double hopSeconds = 0.0;

    std::atomic<bool> analysing { false };
    std::atomic<float> referencePitch { 440.0f };
    PublishedDisplay display;
};
} // namespace gigabull::tuner
