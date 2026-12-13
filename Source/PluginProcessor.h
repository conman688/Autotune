#pragma once

#include "PitchEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <optional>

class VocalTuneProcessor final : public juce::AudioProcessor
{
public:
    VocalTuneProcessor();

    static constexpr auto amountId = "tuneAmount";
    static constexpr auto speedId = "retuneSpeed";

    struct TuningStyle
    {
        const char* name;
        const char* description;
        float amountPercent;
        float retuneMilliseconds;
    };

    static constexpr std::array<TuningStyle, 3> tuningStyles {{
        { "Original", "Balanced correction", 85.0f, 35.0f },
        { "Natural", "Light touch, more vocal movement", 60.0f, 80.0f },
        { "Hard Tune", "Fast, audible snaps between notes", 100.0f, 0.0f },
    }};

    void applyTuningStyle(const TuningStyle&);
    std::optional<std::size_t> currentTuningStyle() const noexcept;
    std::uint16_t noteMask() const noexcept;
    void setNoteMask(std::uint16_t);
    PitchEngine::Display pitchDisplay() const noexcept;

    juce::AudioProcessorValueTreeState parameters;

    void prepareToPlay(double sampleRate, int maxBlockSize) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Vocal Tune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

private:
    static constexpr auto notesId = "allowedNotes";
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void render(juce::AudioBuffer<float>&, std::uint16_t, float);

    std::atomic<float>* const notes;
    std::atomic<float>* const amount;
    std::atomic<float>* const speed;
    std::atomic<unsigned int> pitchStatus { 0 };
    PitchEngine engine;
};
