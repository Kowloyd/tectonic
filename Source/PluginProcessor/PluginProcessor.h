#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Core/TectonEngine.h"
#include "PresetManager.h"
#include "Presets/Randomizer.h"

/** One host parameter, generated from the core's table. The engine holds the real value. */
class TectonParam final : public juce::RangedAudioParameter
{
public:
    TectonParam (tecton::TectonEngine&, int index);
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }
    float getValue() const override { return def.toNorm (engine.getParam (index)); }
    void setValue (float n) override { engine.setParam (index, def.fromNorm (n)); }
    float getDefaultValue() const override { return def.toNorm (def.def); }
    int getNumSteps() const override { return def.type == tecton::PType::Float ? juce::AudioProcessor::getDefaultNumParameterSteps() : (int) (def.mx - def.mn) + 1; }
    bool isDiscrete() const override { return def.type != tecton::PType::Float; }
    bool isBoolean() const override { return def.type == tecton::PType::Bool; }
    juce::String getText (float n, int) const override { return juce::String (def.toText (def.legal (def.fromNorm (n)))); }
    float getValueForText (const juce::String&) const override;
    const tecton::ParamDef& def; const int index;
private:
    tecton::TectonEngine& engine; juce::NormalisableRange<float> range;
};

class TectonProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    TectonProcessor();
    ~TectonProcessor() override { stopTimer(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TECTON"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 20.0; }
    int getNumPrograms() override { return 1; }                 // presets live in the browser, not in the host's program list
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presetName; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- message thread ---
    TectonParam& param (int i) const { return *params[(size_t) i]; }
    void loadPreset (int index);
    void stepPreset (int direction);
    void initPreset();
    juce::Result savePreset (const juce::String& name, bool overwrite);
    void randomNew (bool heavy);
    void randomVary (float amount, tecton::RandomScope scope = tecton::RandomScope::All);
    void undoRandom(); bool canUndoRandom() const noexcept { return ! undoStack.empty(); }
    tecton::Preset currentPreset() const;
    bool isEdited() const;
    void pumpMidiChanges();

    tecton::TectonEngine engine;
    PresetManager presets;
    juce::MidiKeyboardState keyboard;
    juce::String presetName { "Init" }; bool presetIsFactory = false;
    float uiScale = 1.0f;
private:
    void timerCallback() override { pumpMidiChanges(); }
    void applyPreset (const tecton::Preset&, bool globals);
    std::vector<TectonParam*> params;
    tecton::Preset reference;                                    // what was loaded, for the "edited" mark
    std::vector<float> monoSpare;
    struct Undo { tecton::Preset preset; juce::String name; bool factory; }; std::vector<Undo> undoStack; void pushUndo(); juce::Random dice;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TectonProcessor)
};
