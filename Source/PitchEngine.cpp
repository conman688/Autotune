#include "PitchEngine.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace
{
constexpr float lowestPitchHz = 65.0f;
constexpr double trackingDelaySeconds = 0.008;
constexpr double spliceSeconds = 0.002;

int pitchClass(int note) noexcept
{
    return (note % 12 + 12) % 12;
}

bool isEnabled(int note, std::uint16_t mask) noexcept
{
    return (mask & (1u << pitchClass(note))) != 0;
}
}

int PitchEngine::nearestNote(float midiPitch, std::uint16_t enabledNotes) noexcept
{
    if ((enabledNotes & allNotes) == 0 || !std::isfinite(midiPitch))
        return -1;

    const int center = static_cast<int>(std::floor(midiPitch));
    int closest = -1;
    float distance = 13.0f;
    for (int note = std::max(0, center - 11); note <= std::min(127, center + 12); ++note)
    {
        const float candidate = std::abs(midiPitch - static_cast<float>(note));
        if (isEnabled(note, enabledNotes) && candidate < distance)
        {
            closest = note;
            distance = candidate;
        }
    }
    return closest;
}

void PitchEngine::prepare(double sampleRate, int channels)
{
    assert(channels == 1 || channels == 2);
    rate = sampleRate;
    channelCount = channels;
    analysisHop = static_cast<int>(std::round(rate * 0.006));
    decimation = std::max(1, static_cast<int>(std::round(rate / 8000.0)));
    detectorRate = static_cast<float>(rate / decimation);
    minimumPeriod = std::max(2, static_cast<int>(detectorRate / 1000.0f));
    maximumPeriod = static_cast<int>(std::ceil(detectorRate / lowestPitchHz));
    history.resize(2 * maximumPeriod);
    frame.resize(history.size());
    difference.resize(maximumPeriod + 1);

    latency = static_cast<int>(std::round(rate * trackingDelaySeconds));
    maximumDelay = latency + static_cast<int>(std::ceil(rate / lowestPitchHz + rate * spliceSeconds));
    int delaySize = 1;
    while (delaySize < maximumDelay + 2)
        delaySize *= 2;
    delayMask = delaySize - 1;
    for (int channel = 0; channel < channels; ++channel)
        delayLine[channel].resize(delaySize);
    mixStep = static_cast<float>(1.0 / (rate * 0.003));
    reset();
}

void PitchEngine::reset()
{
    if (channelCount == 0)
        return;
    for (auto& channel : delayLine)
        std::fill(channel.begin(), channel.end(), 0.0f);
    std::fill(history.begin(), history.end(), 0.0f);
    delayPosition = historyPosition = historyCount = decimationCount = 0;
    sampleSum = correction = wetMix = 0.0f;
    readDelay = static_cast<float>(latency);
    pitchPeriod = readDrift = spliceOffset = 0.0f;
    spliceLength = spliceRemaining = 0;
    analysisRemaining = analysisHop;
    currentDisplay = {};
}

void PitchEngine::trackSample(float sample) noexcept
{
    sampleSum += sample;
    if (++decimationCount != decimation)
        return;

    history[historyPosition] = sampleSum / static_cast<float>(decimation);
    historyPosition = (historyPosition + 1) % static_cast<int>(history.size());
    historyCount = std::min(historyCount + 1, static_cast<int>(history.size()));
    sampleSum = 0.0f;
    decimationCount = 0;
}

float PitchEngine::detectMidiPitch() noexcept
{
    if (historyCount < static_cast<int>(history.size()))
        return -1.0f;

    const auto start = history.begin() + historyPosition;
    std::copy(history.begin(), start, std::copy(start, history.end(), frame.begin()));
    const auto* recent = frame.data() + maximumPeriod;
    float energy = 0.0f;
    for (int i = 0; i < maximumPeriod; ++i)
        energy += recent[i] * recent[i];
    if (energy / static_cast<float>(maximumPeriod) < 0.00001f)
        return -1.0f;

    // YIN's cumulative mean normalized difference favors the first strong period.
    difference[0] = 1.0f;
    float cumulative = 0.0f;
    for (int period = 1; period <= maximumPeriod; ++period)
    {
        const auto* earlier = recent - period;
        float sum = 0.0f;
        for (int i = 0; i < maximumPeriod; ++i)
        {
            const float delta = recent[i] - earlier[i];
            sum += delta * delta;
        }
        cumulative += sum;
        difference[period] = cumulative > 0.0f ? sum * static_cast<float>(period) / cumulative : 1.0f;
    }

    for (int i = minimumPeriod; i < maximumPeriod; ++i)
    {
        if (difference[i] >= 0.18f)
            continue;
        while (i + 1 < maximumPeriod && difference[i + 1] < difference[i])
            ++i;
        const float previous = difference[i - 1], next = difference[i + 1];
        const float curvature = previous + next - 2.0f * difference[i];
        const float offset = curvature > 0.0f ? 0.5f * (previous - next) / curvature : 0.0f;
        const float pitchHz = detectorRate / (static_cast<float>(i) + std::clamp(offset, -0.5f, 0.5f));
        return 69.0f + 12.0f * std::log2(pitchHz / 440.0f);
    }
    return -1.0f;
}

void PitchEngine::updateCorrection(std::uint16_t enabledNotes, float amount,
                                   float retuneMilliseconds) noexcept
{
    const float pitch = detectMidiPitch();
    int target = pitch >= 0.0f && amount > 0.0f ? nearestNote(pitch, enabledNotes) : -1;
    const int previousTarget = currentDisplay.targetNote;
    if (target >= 0 && previousTarget >= 0 && isEnabled(previousTarget, enabledNotes)
        && std::abs(pitch - static_cast<float>(previousTarget))
               < std::abs(pitch - static_cast<float>(target)) + 0.10f)
        target = previousTarget;

    currentDisplay = { pitch >= 0.0f ? static_cast<int>(std::lround(pitch)) : -1, target };
    if (target >= 0)
    {
        const float desired = (static_cast<float>(target) - pitch) * amount;
        const auto time = static_cast<double>(retuneMilliseconds) * 0.001;
        const auto step = time > 0.0 ? 1.0 - std::exp(-analysisHop / (rate * time)) : 1.0;
        correction += static_cast<float>(step) * (desired - correction);
        readDrift = 1.0f - std::exp2(correction / 12.0f);
        const auto frequency = 440.0f * std::exp2((pitch - 69.0f) / 12.0f);
        pitchPeriod = static_cast<float>(rate) / std::max(lowestPitchHz, frequency);
    }
    else if (wetMix == 0.0f)
    {
        correction = 0.0f;
        readDrift = 0.0f;
    }
}

void PitchEngine::startSpliceIfNeeded() noexcept
{
    if (spliceRemaining > 0)
        return;

    // Bending the read speed changes pitch. Jump by one source period to keep the
    // read head near the monitoring delay, crossfading the phase-aligned samples.
    const auto length = std::max(2, static_cast<int>(std::min(rate * spliceSeconds,
                                                            pitchPeriod * 0.4)));
    const auto travel = std::abs(readDrift) * static_cast<float>(length);
    const auto center = static_cast<float>(latency);
    const auto halfRange = (pitchPeriod - travel) * 0.5f;
    if (readDrift < 0.0f && readDelay <= std::max(1.0f + travel, center - halfRange))
        spliceOffset = pitchPeriod;
    else if (readDrift > 0.0f && readDelay >= std::max(1.0f + pitchPeriod, center + halfRange))
        spliceOffset = -pitchPeriod;
    else
        return;

    spliceLength = spliceRemaining = length;
}

float PitchEngine::readDelayed(const std::vector<float>& channel, float delay) const noexcept
{
    const auto bounded = std::clamp(delay, 0.0f, static_cast<float>(maximumDelay));
    const auto whole = static_cast<int>(bounded);
    const auto fraction = bounded - static_cast<float>(whole);
    const auto newer = (delayPosition - whole) & delayMask;
    const auto older = (newer - 1) & delayMask;
    return channel[newer] + fraction * (channel[older] - channel[newer]);
}

void PitchEngine::process(float* const* audio, int samples, std::uint16_t enabledNotes,
                          float amount, float retuneMilliseconds)
{
    if (channelCount == 0 || samples == 0)
        return;

    for (int i = 0; i < samples; ++i)
    {
        trackSample(channelCount == 2 ? 0.5f * (audio[0][i] + audio[1][i]) : audio[0][i]);
        const bool tuning = enabledNotes != 0 && amount > 0.0f && currentDisplay.targetNote >= 0
                         && std::abs(correction) > 0.005f;
        wetMix = std::clamp(wetMix + (tuning ? mixStep : -mixStep), 0.0f, 1.0f);
        if (wetMix > 0.0f)
            startSpliceIfNeeded();

        const auto progress = spliceRemaining > 0
            ? 1.0f - static_cast<float>(spliceRemaining - 1) / static_cast<float>(spliceLength)
            : 0.0f;
        const auto fade = progress * progress * (3.0f - 2.0f * progress);
        const auto dryPosition = (delayPosition - latency) & delayMask;
        for (int channel = 0; channel < channelCount; ++channel)
        {
            auto& buffer = delayLine[channel];
            buffer[delayPosition] = audio[channel][i];
            const auto dry = buffer[dryPosition];
            auto shifted = dry;
            if (wetMix > 0.0f)
            {
                shifted = readDelayed(buffer, readDelay);
                if (spliceRemaining > 0)
                    shifted += (readDelayed(buffer, readDelay + spliceOffset) - shifted) * fade;
            }
            audio[channel][i] = dry + (shifted - dry) * wetMix;
        }
        delayPosition = (delayPosition + 1) & delayMask;
        if (wetMix > 0.0f)
        {
            readDelay += readDrift;
            if (spliceRemaining > 0 && --spliceRemaining == 0)
                readDelay += spliceOffset;
        }
        else
        {
            readDelay = static_cast<float>(latency);
            spliceRemaining = 0;
        }

        if (--analysisRemaining == 0)
        {
            updateCorrection(enabledNotes, amount, retuneMilliseconds);
            analysisRemaining = analysisHop;
        }
    }
}
