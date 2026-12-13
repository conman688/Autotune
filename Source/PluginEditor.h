#pragma once

#include "PluginProcessor.h"

class VocalTuneEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalTuneEditor(VocalTuneProcessor&);
    ~VocalTuneEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class PianoKey final : public juce::TextButton
    {
    public:
        PianoKey(int pitchClass, bool isBlack);
        void setPitchIndicators(bool input, bool target);
        void paintButton(juce::Graphics&, bool hovered, bool pressed) override;

    private:
        bool black;
        bool inputNote = false;
        bool targetNote = false;
    };

    void timerCallback() override;
    void refresh();

    VocalTuneProcessor& processor;
    juce::LookAndFeel_V4 theme;
    std::array<juce::TextButton, VocalTuneProcessor::tuningStyles.size()> styles;
    juce::Label styleDescription;
    std::optional<std::size_t> activeStyle;
    std::array<std::unique_ptr<PianoKey>, 12> keys;
    juce::TextButton all { "All notes" }, clear { "Clear" };
    juce::Slider amount, speed;
    juce::AudioProcessorValueTreeState::SliderAttachment amountBinding, speedBinding;
    PitchEngine::Display pitch;
    std::uint16_t enabled = 0;
};
