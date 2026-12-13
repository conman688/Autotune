#include "PitchEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
constexpr auto triad = static_cast<std::uint16_t>((1u << 0) | (1u << 4) | (1u << 7));
constexpr double tau = 6.283185307179586;

void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

double frequency(double midi)
{
    return 440.0 * std::exp2((midi - 69.0) / 12.0);
}

double measuredFrequency(const std::vector<float>& audio, double rate)
{
    double first = 0, last = 0;
    int crossings = 0;
    for (auto i = audio.size() - static_cast<std::size_t>(rate * 0.4); i < audio.size(); ++i)
    {
        if (audio[i - 1] <= 0 && audio[i] > 0)
        {
            last = static_cast<double>(i - 1) - audio[i - 1] / (audio[i] - audio[i - 1]);
            if (crossings++ == 0)
                first = last;
        }
    }
    return crossings > 1 ? rate * (crossings - 1) / (last - first) : 0.0;
}

void renderTone(double rate, int channels, double input, int target)
{
    PitchEngine engine;
    engine.prepare(rate, channels);
    const auto length = static_cast<std::size_t>(rate * 0.75);
    std::vector<float> left(length), right(length);
    for (std::size_t i = 0; i < length; ++i)
    {
        left[i] = static_cast<float>(0.3 * std::sin(tau * i * frequency(input) / rate));
        right[i] = left[i] * 0.5f;
    }
    for (std::size_t i = 0; i < length;)
    {
        const auto count = std::min<std::size_t>((i % 211) + 31, length - i);
        float* audio[] = { left.data() + i, right.data() + i };
        engine.process(audio, static_cast<int>(count), triad, 1.0f, 20.0f);
        i += count;
    }
    const auto cents = 1200.0 * std::log2(measuredFrequency(left, rate) / frequency(target));
    std::cout << rate << " Hz, " << channels << " channel(s): MIDI " << input
              << " => " << target << " (" << cents << " cents), latency "
              << 1000.0 * engine.latencySamples() / rate << " ms\n";
    require(engine.display().targetNote == target, "Wrong target note");
    require(std::abs(cents) < 12.0, "Rendered audio did not reach the selected pitch");
    if (channels == 2)
        require(std::abs(measuredFrequency(right, rate) - measuredFrequency(left, rate)) < 1.0,
                "Stereo channels differ in corrected pitch");
}

void bypassAndSilence()
{
    PitchEngine effect;
    effect.prepare(48000.0, 1);
    const auto latency = effect.latencySamples();
    std::vector<float> audio(10000);
    audio[8] = 0.25f;
    float* channels[] = { audio.data() };
    effect.process(channels, static_cast<int>(audio.size()), 0, 1.0f, 35.0f);
    require(audio[8] == 0.0f && audio[8 + latency] == 0.25f, "Empty keyboard bypass latency is wrong");
    require(effect.display().targetNote == -1, "Empty keyboard reported a target");

    effect.reset();
    std::fill(audio.begin(), audio.end(), 0.0f);
    effect.process(channels, static_cast<int>(audio.size()), triad, 1.0f, 35.0f);
    require(effect.display().inputNote == -1, "Silence was detected as a note");
    require(std::all_of(audio.begin(), audio.end(), [](float x) { return x == 0.0f; }),
            "Tuning silence created output");
}

void trackingOnset(double rate)
{
    PitchEngine engine;
    engine.prepare(rate, 1);
    std::vector<float> impulse(static_cast<std::size_t>(rate * 0.2));
    impulse[0] = 0.5f;
    float* audio[] = { impulse.data() };
    engine.process(audio, static_cast<int>(impulse.size()), triad, 1.0f, 35.0f);
    const auto hit = std::find_if(impulse.begin(), impulse.end(), [](float x) { return x != 0.0f; });
    require(hit != impulse.end(), "Tracking dropped the onset");
    const auto measured = std::distance(impulse.begin(), hit);
    std::cout << rate << " Hz: first audible sample at " << 1000.0 * measured / rate << " ms\n";
    require(measured == engine.latencySamples(), "Audible delay and reported latency disagree");
    require(measured <= static_cast<int>(rate * 0.01), "Tracking added more than 10 ms of delay");
}
}

int main()
{
    trackingOnset(44100.0);
    trackingOnset(48000.0);
    trackingOnset(96000.0);
    require(PitchEngine::nearestNote(62.0f, triad) == 60, "Tie should prefer the lower note");
    require(PitchEngine::nearestNote(71.7f, triad) == 72, "Target should cross octaves");
    require(PitchEngine::nearestNote(60.8f, 0) == -1, "Empty mask should disable tuning");
    renderTone(44100.0, 1, 60.35, 60);
    renderTone(48000.0, 2, 63.65, 64);
    renderTone(48000.0, 1, 67.29, 67);
    renderTone(96000.0, 1, 36.35, 36);
    bypassAndSilence();
}
