#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
void setParameterValue(juce::RangedAudioParameter& parameter, float value)
{
    const auto normalised = parameter.convertTo0to1(value);
    if (parameter.getValue() == normalised)
        return;

    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(normalised);
    parameter.endChangeGesture();
}
}

VocalTuneProcessor::VocalTuneProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "VocalTune", layout()),
      notes(parameters.getRawParameterValue(notesId)),
      amount(parameters.getRawParameterValue(amountId)),
      speed(parameters.getRawParameterValue(speedId))
{
}

juce::AudioProcessorValueTreeState::ParameterLayout VocalTuneProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout result;
    result.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { amountId, 1 }, "Tune Amount",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), tuningStyles.front().amountPercent));
    result.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { speedId, 1 }, "Retune Time",
        juce::NormalisableRange<float>(0.0f, 160.0f, 1.0f, 0.65f), tuningStyles.front().retuneMilliseconds));
    result.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { notesId, 1 }, "Allowed Notes", 0, PitchEngine::allNotes,
        PitchEngine::allNotes, juce::AudioParameterIntAttributes().withAutomatable(false)));
    return result;
}

void VocalTuneProcessor::applyTuningStyle(const TuningStyle& style)
{
    setParameterValue(*parameters.getParameter(amountId), style.amountPercent);
    setParameterValue(*parameters.getParameter(speedId), style.retuneMilliseconds);
}

std::optional<std::size_t> VocalTuneProcessor::currentTuningStyle() const noexcept
{
    const auto amountPercent = std::lround(amount->load(std::memory_order_relaxed));
    const auto retuneMilliseconds = std::lround(speed->load(std::memory_order_relaxed));
    for (std::size_t i = 0; i < tuningStyles.size(); ++i)
        if (tuningStyles[i].amountPercent == amountPercent
            && tuningStyles[i].retuneMilliseconds == retuneMilliseconds)
            return i;

    return std::nullopt;
}

std::uint16_t VocalTuneProcessor::noteMask() const noexcept
{
    return static_cast<std::uint16_t>(std::lround(notes->load(std::memory_order_relaxed)));
}

void VocalTuneProcessor::setNoteMask(std::uint16_t mask)
{
    mask &= PitchEngine::allNotes;
    setParameterValue(*parameters.getParameter(notesId), static_cast<float>(mask));
}

PitchEngine::Display VocalTuneProcessor::pitchDisplay() const noexcept
{
    const auto packed = pitchStatus.load(std::memory_order_relaxed);
    return { static_cast<int>(packed >> 8) - 1, static_cast<int>(packed & 0xff) - 1 };
}

void VocalTuneProcessor::prepareToPlay(double sampleRate, int)
{
    engine.prepare(sampleRate, getTotalNumOutputChannels());
    setLatencySamples(engine.latencySamples());
    pitchStatus.store(0, std::memory_order_relaxed);
}

void VocalTuneProcessor::releaseResources()
{
    reset();
}

void VocalTuneProcessor::reset()
{
    engine.reset();
    pitchStatus.store(0, std::memory_order_relaxed);
}

bool VocalTuneProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto& output = layout.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
        && layout.getMainInputChannelSet() == output;
}

void VocalTuneProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    render(audio, noteMask(), amount->load(std::memory_order_relaxed) * 0.01f);
}

void VocalTuneProcessor::processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    render(audio, 0, 0.0f);
}

void VocalTuneProcessor::render(juce::AudioBuffer<float>& audio, std::uint16_t mask, float tuneAmount)
{
    juce::ScopedNoDenormals noDenormals;
    engine.process(audio.getArrayOfWritePointers(), audio.getNumSamples(), mask,
                   tuneAmount, speed->load(std::memory_order_relaxed));
    const auto display = engine.display();
    const auto packed = (static_cast<unsigned int>(display.inputNote + 1) << 8)
        | static_cast<unsigned int>(display.targetNote + 1);
    pitchStatus.store(packed, std::memory_order_relaxed);
}

double VocalTuneProcessor::getTailLengthSeconds() const
{
    const auto sampleRate = getSampleRate();
    return sampleRate > 0.0 ? static_cast<double>(engine.tailSamples()) / sampleRate : 0.0;
}

juce::AudioProcessorEditor* VocalTuneProcessor::createEditor()
{
    return new VocalTuneEditor(*this);
}

void VocalTuneProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary(*xml, destination);
}

void VocalTuneProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size); xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalTuneProcessor();
}
