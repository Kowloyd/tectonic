#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
namespace ui
{
const juce::Colour ground { 0xff1b1d20 }, panel { 0xff292c30 }, panelHi { 0xff34383d }, line { 0xff101113 }, alu { 0xffb6b8ba }, text { 0xffe9e4da }, dim { 0xffa09c94 }, terra { 0xffb4532f }, amber { 0xffffb54a }, inset { 0xff17181a };
juce::Font font (float h, bool bold = false);
void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title, bool on = true);
void drawLed (juce::Graphics&, juce::Rectangle<float>, float amount, juce::Colour = amber);
const juce::Image& brushed();                    // brushed-metal texture, generated once

class Look final : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (12.5f); }
    juce::Font getPopupMenuFont() override { return font (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (12.5f, true); }
};
}
