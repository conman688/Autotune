#include "PluginProcessor.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
constexpr std::uint16_t triad = (1u << 0) | (1u << 4) | (1u << 7);
constexpr int blockSize = 64;

void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

float parameterValue(VocalTuneProcessor& processor, const char* id)
{
    return processor.parameters.getRawParameterValue(id)->load();
}

bool matches(float value, float expected)
{
    return std::abs(value - expected) < 0.001f;
}

juce::Button& findButton(juce::Component& parent, const char* name)
{
    for (auto* child : parent.getChildren())
        if (auto* button = dynamic_cast<juce::Button*>(child); button && button->getButtonText() == name)
            return *button;

    std::cerr << "Missing button: " << name << '\n';
    std::exit(1);
}

void select(juce::Button& button)
{
    // Exercise the synchronous click callback without opening a window.
    button.setToggleState(!button.getToggleState(), juce::sendNotificationSync);
}

void verifyRecall(const juce::MemoryBlock& state, float amount, float speed,
                  std::optional<std::size_t> style)
{
    VocalTuneProcessor restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    require(restored.noteMask() == triad, "Saved piano notes did not return");
    require(matches(parameterValue(restored, VocalTuneProcessor::amountId), amount), "Saved amount did not return");
    require(matches(parameterValue(restored, VocalTuneProcessor::speedId), speed), "Saved speed did not return");

    const std::unique_ptr<juce::AudioProcessorEditor> editor(restored.createEditorAndMakeActive());
    for (std::size_t i = 0; i < VocalTuneProcessor::tuningStyles.size(); ++i)
        require(findButton(*editor, VocalTuneProcessor::tuningStyles[i].name).getToggleState() == (style == i),
                "Incorrect style shown after reopening");
    require(findButton(*editor, "E").getToggleState() && !findButton(*editor, "F").getToggleState(),
            "Saved piano selection did not return to the editor");
}

void verifyStyleSwitches(double sampleRate)
{
    VocalTuneProcessor processor;
    processor.setPlayConfigDetails(1, 1, sampleRate, blockSize);
    processor.prepareToPlay(sampleRate, blockSize);
    const std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditorAndMakeActive());
    for (const auto* note : { "C#", "D", "D#", "F", "F#", "G#", "A", "A#", "B" })
        select(findButton(*editor, note));
    require(processor.noteMask() == triad, "Could not select C, E, and G");
    require(findButton(*editor, "Original").getToggleState(), "Original should be selected initially");

    const auto expectedLatency = static_cast<int>(std::lround(sampleRate * 0.008));
    require(processor.getLatencySamples() == expectedLatency, "Incorrect initial latency");
    constexpr std::array expectedAmounts { 85.0f, 60.0f, 100.0f };
    constexpr std::array expectedSpeeds { 35.0f, 80.0f, 0.0f };
    constexpr std::array names { "Original", "Natural", "Hard Tune" };
    juce::AudioBuffer<float> audio(1, blockSize);
    juce::MidiBuffer midi;
    juce::MemoryBlock state;

    for (const auto style : { 1, 2, 0, 2, 1, 0 })
    {
        // Switch with an impulse in flight and send another one after switching.
        // A flush, added delay or skipped sample changes their output positions.
        for (int offset = 0; offset < 2048; offset += blockSize)
        {
            if (offset == blockSize)
            {
                select(findButton(*editor, names[style]));
                require(processor.getLatencySamples() == expectedLatency, "Switch changed reported latency");
                require(processor.noteMask() == triad, "Switch changed selected notes");
                require(matches(parameterValue(processor, VocalTuneProcessor::amountId), expectedAmounts[style]),
                        "Unexpected style amount");
                require(matches(parameterValue(processor, VocalTuneProcessor::speedId), expectedSpeeds[style]),
                        "Unexpected style speed");
                for (int i = 0; i < static_cast<int>(names.size()); ++i)
                    require(findButton(*editor, names[i]).getToggleState() == (i == style),
                            "Wrong style highlighted after switch");
            }

            audio.clear();
            if (offset == 0 || offset == blockSize)
                audio.setSample(0, 0, 0.25f);
            processor.processBlock(audio, midi);
            for (int i = 0; i < blockSize; ++i)
            {
                const auto sample = offset + i;
                const bool impulse = sample == expectedLatency || sample == expectedLatency + blockSize;
                require(audio.getSample(0, i) == (impulse ? 0.25f : 0.0f), "Switch changed rendered latency");
            }
        }

        processor.getStateInformation(state);
        verifyRecall(state, expectedAmounts[style], expectedSpeeds[style], style);
    }
    std::cout << sampleRate << " Hz: all style switches held latency at " << expectedLatency << " samples\n";
}

void verifyLegacyState()
{
    // State layout shared by v0.1.0 and v0.1.1, with custom slider settings.
    const auto xml = juce::parseXML(R"(<VocalTune>
        <PARAM id="tuneAmount" value="73.0"/>
        <PARAM id="retuneSpeed" value="48.0"/>
        <PARAM id="allowedNotes" value="145.0"/>
    </VocalTune>)");
    juce::MemoryBlock state;
    juce::AudioProcessor::copyXmlToBinary(*xml, state);
    verifyRecall(state, 73.0f, 48.0f, std::nullopt);
}
}

int main()
{
    const juce::ScopedJuceInitialiser_GUI juce;
    verifyLegacyState();
    for (const double sampleRate : { 44100.0, 48000.0, 96000.0 })
        verifyStyleSwitches(sampleRate);
}
