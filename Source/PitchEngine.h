#pragma once

#include <array>
#include <cstdint>
#include <vector>

class PitchEngine
{
public:
    static constexpr std::uint16_t allNotes = 0x0fff;

    struct Display
    {
        int inputNote = -1;
        int targetNote = -1;
    };

    static int nearestNote(float midiPitch, std::uint16_t enabledNotes) noexcept;

    void prepare(double sampleRate, int channels);
    void reset();
    void process(float* const* audio, int samples, std::uint16_t enabledNotes,
                 float amount, float retuneMilliseconds);

    int latencySamples() const noexcept { return latency; }
    int tailSamples() const noexcept { return maximumDelay; }
    Display display() const noexcept { return currentDisplay; }

private:
    void trackSample(float sample) noexcept;
    float detectMidiPitch() noexcept;
    void updateCorrection(std::uint16_t enabledNotes, float amount,
                          float retuneMilliseconds) noexcept;
    void startSpliceIfNeeded() noexcept;
    float readDelayed(const std::vector<float>& channel, float delay) const noexcept;

    std::array<std::vector<float>, 2> delayLine;
    std::vector<float> history, frame, difference;
    double rate = 48000.0;
    float detectorRate = 8000.0f;
    int channelCount = 0, latency = 0, maximumDelay = 0;
    int delayPosition = 0, delayMask = 0;
    int analysisHop = 0, analysisRemaining = 0;
    int decimation = 1, decimationCount = 0, historyPosition = 0, historyCount = 0;
    int minimumPeriod = 0, maximumPeriod = 0;
    int spliceLength = 0, spliceRemaining = 0;
    float sampleSum = 0, correction = 0, wetMix = 0, mixStep = 0;
    float readDelay = 0, pitchPeriod = 0, readDrift = 0, spliceOffset = 0;
    Display currentDisplay;
};
