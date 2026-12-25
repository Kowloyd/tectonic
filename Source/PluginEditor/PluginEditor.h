#pragma once
#include "Controls.h"
class PresetBrowser;
class TectonEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TectonEditor (TectonProcessor&);
    ~TectonEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void showPage (int); int numPages() const { return pages.size(); }
    void setUiScale (float); void showBrowser (bool);
    juce::Component& canvas() { return root; }
    void tickNow() { timerCallback(); }
    static constexpr int W = 1100, H = 760;
private:
    struct Root final : juce::Component { TectonEditor& e; explicit Root (TectonEditor& x) : e (x) {} void paint (juce::Graphics& g) override { e.paintRoot (g); } };
    void paintRoot (juce::Graphics&); void timerCallback() override; void presetMenu(); void randomMenu();
    TectonProcessor& proc; ui::Look look; Root root; juce::OwnedArray<ui::Page> pages; juce::OwnedArray<juce::TextButton> tabs; int page = 0, selectedEngine = 3;
    juce::TextButton prev { "<" }, next { ">" }, name, save { "SAVE" }, menu { "MENU" }, random { "RANDOM" }; std::unique_ptr<ui::Control> volume; std::unique_ptr<PresetBrowser> browser; std::unique_ptr<juce::TooltipWindow> tips;
    float mL = 0, mR = 0; int voices = 0, slow = 0; bool edited = false;
};
