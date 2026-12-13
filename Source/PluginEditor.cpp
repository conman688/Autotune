#include "PluginEditor.h"

namespace
{
const juce::Colour background { 0xff10121a };
const juce::Colour panel { 0xff191d29 };
const juce::Colour border { 0xff31384a };
const juce::Colour bright { 0xfff2f4fa };
const juce::Colour subdued { 0xffa2abc1 };
const juce::Colour mint { 0xff69edcd };
const juce::Colour violet { 0xffbcabff };
const juce::Colour ink { 0xff101722 };
constexpr int styleCount = static_cast<int>(VocalTuneProcessor::tuningStyles.size());

constexpr std::array<const char*, 12> noteNames {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};
constexpr std::array<int, 7> whiteNotes { 0, 2, 4, 5, 7, 9, 11 };
constexpr std::array<int, 5> blackNotes { 1, 3, 6, 8, 10 };
constexpr std::array<int, 5> blackAfter { 1, 2, 4, 5, 6 };

void drawLabel(juce::Graphics& g, const juce::String& label, juce::Rectangle<int> bounds,
          float size, juce::Colour colour, bool bold = false,
          juce::Justification justification = juce::Justification::centredLeft)
{
    g.setFont(juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain)));
    g.setColour(colour);
    g.drawText(label, bounds, justification, false);
}

juce::String noteLabel(int note)
{
    if (note < 0)
        return "--";
    return juce::String(noteNames[static_cast<std::size_t>(note % 12)]) + juce::String(note / 12 - 1);
}

void surface(juce::Graphics& g, juce::Rectangle<float> bounds, float radius)
{
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, radius);
    g.setColour(border);
    g.drawRoundedRectangle(bounds.reduced(0.5f), radius, 1.0f);
}
}

VocalTuneEditor::PianoKey::PianoKey(int pitchClass, bool isBlack)
    : TextButton(noteNames[static_cast<std::size_t>(pitchClass)]), black(isBlack)
{
    setTitle(getButtonText() + " allowed");
    setClickingTogglesState(true);
    setWantsKeyboardFocus(true);
    setExplicitFocusOrder(styleCount + pitchClass + 1);
}

void VocalTuneEditor::PianoKey::setPitchIndicators(bool input, bool target)
{
    if (inputNote == input && targetNote == target)
        return;
    inputNote = input;
    targetNote = target;
    repaint();
}

void VocalTuneEditor::PianoKey::paintButton(juce::Graphics& g, bool hovered, bool pressed)
{
    const auto area = getLocalBounds().toFloat().reduced(1.0f);
    const bool selected = getToggleState();
    auto top = black ? juce::Colour(0xff31354b) : juce::Colour(0xffe0e5ef);
    auto bottom = black ? juce::Colour(0xff1d2030) : juce::Colour(0xffb0b9cb);
    if (selected)
    {
        top = black ? juce::Colour(0xff247d70) : juce::Colour(0xffaaf2dc);
        bottom = black ? juce::Colour(0xff14423f) : juce::Colour(0xff76d4bc);
    }
    if (hovered)
        top = top.brighter(0.12f);
    if (pressed)
        bottom = bottom.darker(0.18f);

    g.setColour(background);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
    g.setGradientFill(juce::ColourGradient(top, area.getCentreX(), area.getY(),
                                           bottom, area.getCentreX(), area.getBottom(), false));
    g.fillRoundedRectangle(area, 7.0f);

    if (targetNote)
    {
        g.setColour(black ? violet : juce::Colour(0xff5635a3));
        g.drawRoundedRectangle(area.reduced(3.0f), 5.0f, 2.5f);
    }
    if (hasKeyboardFocus(true))
    {
        g.setColour(black ? bright : ink);
        g.drawRoundedRectangle(area.reduced(6.0f), 4.0f, 2.0f);
    }
    if (inputNote)
    {
        g.setColour(black ? violet : juce::Colour(0xff5635a3));
        g.fillEllipse(area.getCentreX() - 4.0f, area.getBottom() - 53.0f, 8.0f, 8.0f);
    }

    drawLabel(g, getButtonText(), getLocalBounds().removeFromBottom(35),
         black ? 13.0f : 15.0f, black ? bright : ink, true, juce::Justification::centred);
    if (selected)
    {
        g.setColour(black ? mint : ink.withAlpha(0.8f));
        g.fillRoundedRectangle(area.getCentreX() - 7.0f, area.getBottom() - 8.0f,
                               14.0f, 2.5f, 1.25f);
    }
}

VocalTuneEditor::VocalTuneEditor(VocalTuneProcessor& owner)
    : AudioProcessorEditor(owner), processor(owner),
      amountBinding(owner.parameters, VocalTuneProcessor::amountId, amount),
      speedBinding(owner.parameters, VocalTuneProcessor::speedId, speed)
{
    theme.setColour(juce::TextButton::buttonColourId, panel);
    theme.setColour(juce::TextButton::textColourOffId, bright);
    theme.setColour(juce::Slider::trackColourId, mint);
    theme.setColour(juce::Slider::backgroundColourId, border);
    theme.setColour(juce::Slider::thumbColourId, bright);
    theme.setColour(juce::Slider::textBoxTextColourId, bright);
    theme.setColour(juce::Slider::textBoxBackgroundColourId, background);
    theme.setColour(juce::Slider::textBoxOutlineColourId, border);
    setLookAndFeel(&theme);

    for (std::size_t i = 0; i < styles.size(); ++i)
    {
        const auto& style = VocalTuneProcessor::tuningStyles[i];
        auto& button = styles[i];
        button.setButtonText(style.name);
        button.setTitle(style.name);
        button.setDescription(style.description);
        button.setToggleable(true);
        button.setWantsKeyboardFocus(true);
        button.setExplicitFocusOrder(static_cast<int>(i) + 1);
        button.setColour(juce::TextButton::buttonColourId, background);
        button.setColour(juce::TextButton::buttonOnColourId, violet);
        button.setColour(juce::TextButton::textColourOnId, ink);
        button.onClick = [this, i] {
            processor.applyTuningStyle(VocalTuneProcessor::tuningStyles[i]);
            refresh();
        };
        addAndMakeVisible(button);
    }
    styleDescription.setFont(juce::Font(juce::FontOptions(13.0f)));
    styleDescription.setColour(juce::Label::textColourId, subdued);
    styleDescription.setText("Custom settings", juce::dontSendNotification);
    addAndMakeVisible(styleDescription);

    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        const auto pitchClass = static_cast<int>(i);
        const bool black = std::find(blackNotes.begin(), blackNotes.end(), pitchClass) != blackNotes.end();
        auto& key = keys[i];
        key = std::make_unique<PianoKey>(pitchClass, black);
        key->onClick = [this, pitchClass] {
            processor.setNoteMask(static_cast<std::uint16_t>(processor.noteMask() ^ (1u << pitchClass)));
            refresh();
        };
        addAndMakeVisible(*key);
    }
    for (const auto note : blackNotes)
        keys[static_cast<std::size_t>(note)]->toFront(false);

    all.onClick = [this] { processor.setNoteMask(PitchEngine::allNotes); refresh(); };
    clear.onClick = [this] { processor.setNoteMask(0); refresh(); };
    all.setTitle("Enable all notes");
    clear.setTitle("Clear selection");
    all.setExplicitFocusOrder(styleCount + 13);
    clear.setExplicitFocusOrder(styleCount + 14);
    addAndMakeVisible(all);
    addAndMakeVisible(clear);

    for (auto* slider : { &amount, &speed })
    {
        slider->setSliderStyle(juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 62, 26);
        slider->setWantsKeyboardFocus(true);
        addAndMakeVisible(*slider);
    }
    amount.setTitle("Tune Amount");
    amount.setTextValueSuffix(" %");
    amount.setExplicitFocusOrder(styleCount + 15);
    speed.setTitle("Retune Time");
    speed.setTextValueSuffix(" ms");
    speed.setExplicitFocusOrder(styleCount + 16);

    setSize(736, 498);
    refresh();
    startTimerHz(30);
}

VocalTuneEditor::~VocalTuneEditor()
{
    setLookAndFeel(nullptr);
}

void VocalTuneEditor::resized()
{
    constexpr int x = 36, y = 223, keyWidth = 95;
    for (std::size_t i = 0; i < styles.size(); ++i)
        styles[i].setBounds(104 + static_cast<int>(i) * 115, 110, 107, 31);
    styleDescription.setBounds(457, 110, 235, 31);

    for (std::size_t i = 0; i < whiteNotes.size(); ++i)
        keys[static_cast<std::size_t>(whiteNotes[i])]->setBounds(
            x + static_cast<int>(i) * keyWidth, y, keyWidth - 3, 151);
    for (std::size_t i = 0; i < blackNotes.size(); ++i)
        keys[static_cast<std::size_t>(blackNotes[i])]->setBounds(
            x + blackAfter[i] * keyWidth - 30, y, 57, 96);

    all.setBounds(531, 174, 92, 29);
    clear.setBounds(631, 174, 64, 29);
    amount.setBounds(43, 433, 305, 40);
    speed.setBounds(389, 433, 304, 40);
}

void VocalTuneEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);
    drawLabel(g, "Vocal Tune", { 28, 23, 315, 43 }, 39.0f, bright, true);
    drawLabel(g, "Choose the notes your vocal can land on.", { 30, 67, 420, 22 }, 15.0f, subdued);

    surface(g, { 485.0f, 25.0f, 107.0f, 62.0f }, 10.0f);
    surface(g, { 602.0f, 25.0f, 106.0f, 62.0f }, 10.0f);
    drawLabel(g, "Sung note", { 497, 31, 84, 18 }, 13.0f, subdued);
    drawLabel(g, "Target", { 614, 31, 82, 18 }, 13.0f, subdued);
    drawLabel(g, noteLabel(pitch.inputNote), { 497, 49, 84, 30 }, 25.0f, violet, true);
    drawLabel(g, noteLabel(pitch.targetNote), { 614, 49, 82, 30 }, 25.0f, mint, true);

    surface(g, { 26.0f, 101.0f, 684.0f, 49.0f }, 12.0f);
    drawLabel(g, "Style", { 42, 110, 57, 31 }, 15.0f, bright, true);

    surface(g, { 26.0f, 165.0f, 684.0f, 223.0f }, 13.0f);
    drawLabel(g, enabled == 0 ? "No notes selected. Tuning is off." : "Allowed notes",
         { 42, 175, 470, 28 }, 16.0f, bright, true);

    surface(g, { 26.0f, 403.0f, 333.0f, 77.0f }, 12.0f);
    surface(g, { 375.0f, 403.0f, 335.0f, 77.0f }, 12.0f);
    drawLabel(g, "Tune Amount", { 44, 409, 265, 24 }, 15.0f, bright, true);
    drawLabel(g, "Retune Time", { 393, 409, 265, 24 }, 15.0f, bright, true);
}

void VocalTuneEditor::timerCallback()
{
    refresh();
}

void VocalTuneEditor::refresh()
{
    const auto style = processor.currentTuningStyle();
    for (std::size_t i = 0; i < styles.size(); ++i)
        styles[i].setToggleState(style == i, juce::dontSendNotification);
    if (style != activeStyle)
    {
        activeStyle = style;
        styleDescription.setText(style ? VocalTuneProcessor::tuningStyles[*style].description : "Custom settings",
                                 juce::dontSendNotification);
    }

    const auto updated = processor.pitchDisplay();
    const auto mask = processor.noteMask();
    if (updated.inputNote == pitch.inputNote && updated.targetNote == pitch.targetNote && mask == enabled)
        return;

    enabled = mask;
    pitch = updated;
    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        keys[i]->setToggleState((enabled & (1u << i)) != 0, juce::dontSendNotification);
        keys[i]->setPitchIndicators(pitch.inputNote >= 0 && pitch.inputNote % 12 == static_cast<int>(i),
                                   pitch.targetNote >= 0 && pitch.targetNote % 12 == static_cast<int>(i));
    }
    repaint();
}
