#pragma once
#include "LookAndFeel.h"
#include "PluginProcessor/PluginProcessor.h"
namespace ui
{
/** A knob, switch or list, chosen by the type of the parameter. Right click: MIDI learn, exact value, default. */
class Control final : public juce::Component, private juce::Timer
{
public:
    Control (TectonProcessor&, int index, const juce::String& label = {}, bool showLabel = true);
    void resized() override; void paint (juce::Graphics&) override;
    void setLabel (const juce::String& s) { label = s; if (button) button->setButtonText (s); repaint(); }
    const int index;
private:
    void mouseDown (const juce::MouseEvent&) override; void timerCallback() override; void editValue();
    TectonProcessor& proc; TectonParam& par; juce::String label; bool showLabel; bool learning = false; int cc = -1;
    std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::ToggleButton> button; std::unique_ptr<juce::ComboBox> combo; std::unique_ptr<juce::TextEditor> editor;
    std::unique_ptr<juce::SliderParameterAttachment> sa; std::unique_ptr<juce::ButtonParameterAttachment> ba; std::unique_ptr<juce::ComboBoxParameterAttachment> ca;
};
class Page : public juce::Component
{
public:
    explicit Page (TectonProcessor& p) : proc (p) {}
    virtual void tick() {}                      // about 30 times per second while visible
    Control& add (int index, const juce::String& label = {}, bool showLabel = true);
    void place (int index, int x, int y, int w, int h);
protected:
    TectonProcessor& proc; juce::OwnedArray<Control> controls;
};
/** Bounds a row of controls: knobs of equal size next to each other. */
void grid (Page&, const std::vector<int>&, juce::Rectangle<int>, int columns, int cellHeight);
juce::String engineShort (int);
void drawObject (juce::Graphics&, juce::Rectangle<float>, int engine, float level, float phase);

std::unique_ptr<Page> makeMainPage (TectonProcessor&, std::function<void (int)> openEngine);
std::unique_ptr<Page> makeEnginePage (TectonProcessor&, int& selected);
std::unique_ptr<Page> makeTectonicsPage (TectonProcessor&);
std::unique_ptr<Page> makePhysicsPage (TectonProcessor&);
std::unique_ptr<Page> makeMatrixPage (TectonProcessor&);
std::unique_ptr<Page> makeSequencerPage (TectonProcessor&);
std::unique_ptr<Page> makeModPage (TectonProcessor&);
std::unique_ptr<Page> makeFxPage (TectonProcessor&);
std::unique_ptr<Page> makeAdvancedPage (TectonProcessor&);
}
