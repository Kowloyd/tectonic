#pragma once
// Modal structure of every object: frequency ratios, mode shapes and relative loss.
#include "../Core/Parameters.h"

namespace tecton
{
constexpr int kMaxModes = 32;
enum class Shape : uint8_t { Rect, Beam, Shell, Circular, Pipe };

struct ModeSet
{
    int n = 0;
    float ratio[kMaxModes] {}, weight[kMaxModes] {}, loss[kMaxModes] {};
    float m[kMaxModes] {}, k[kMaxModes] {};       // mode numbers, meaning depends on the shape
    Shape shape[kMaxModes] {};
    void add (float r, float w, float l, Shape s, float mm, float kk = 0) noexcept
    {
        if (n >= kMaxModes) return;
        ratio[n] = r; weight[n] = w; loss[n] = l; shape[n] = s; m[n] = mm; k[n] = kk; ++n;
    }
};

/** Displacement of mode i at position pos (0..1). This is what makes Strike Position physical. */
float modeShape (const ModeSet&, int i, float pos) noexcept;

const ModeSet& impactModes (int model);
const ModeSet& resonatorModes (int model);
const ModeSet& membraneModes (int model);
const ModeSet& frictionModes (int model);
const ModeSet& motionModes (int model);
/** Builds all tables. Called from prepare(), never from the audio callback. */
void warmUpModeTables();
} // namespace tecton
