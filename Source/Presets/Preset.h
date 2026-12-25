#pragma once
// Presets as plain data and plain text. No framework, no file access.
#include <string>
#include <vector>
#include "../Core/TectonEngine.h"

namespace tecton
{
struct Preset
{
    std::string name = "Init", category = "User";
    std::vector<float> values;                                   // kNumParams, real units
    std::array<float, kNumLanes * kNumSteps * kStepFields> steps {};
    Preset();                                                    // the init sound
    float& step (int l, int s, int f) { return steps[(size_t) ((l * kNumSteps + s) * kStepFields + f)]; }
    float step (int l, int s, int f) const { return steps[(size_t) ((l * kNumSteps + s) * kStepFields + f)]; }
};

/** Settings that belong to the player and the controller, not to a sound: MPE, bend ranges, master volume. */
bool isGlobalSetting (int param);

Preset capture (const TectonEngine&);
void apply (const Preset&, TectonEngine&, bool includeGlobals);
std::string toText (const Preset&);
bool fromText (const std::string&, Preset&);                     // false if it is not a TECTON preset; unknown lines are ignored

const std::vector<std::string>& presetCategories();              // the eight factory categories
const std::vector<Preset>& factoryPresets();                     // 200, built once from FactoryBank.inc
std::vector<std::string> factoryErrors();                        // problems found while reading the bank; empty in a healthy build
} // namespace tecton
