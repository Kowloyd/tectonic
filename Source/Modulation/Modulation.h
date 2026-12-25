#pragma once
// PHYSICS MODULATION SYSTEM: 2 LFOs, 2 envelopes, 2 random generators, S&H, the motion signal and a 12-slot matrix.
#include "../Core/Parameters.h"

namespace tecton
{
class Lfo
{
public:
    void start (float ph, uint32_t seed) noexcept { phase = ph; rng.seed (seed); a = rng.bi(); b = rng.bi(); }
    float tick (float hz, int shape, float dt) noexcept
    {
        phase += hz * dt;
        if (phase >= 1) { phase -= std::floor (phase); a = b; b = rng.bi(); }
        switch (shape)
        {
            case 0: return std::sin (kTwoPi * phase);
            case 1: return 1.0f - 4.0f * std::fabs (phase - 0.5f);
            case 2: return 1.0f - 2.0f * phase;
            case 3: return phase < 0.5f ? 1.0f : -1.0f;
            default: { const float s = phase * phase * (3 - 2 * phase); return lerp (a, b, s); }
        }
    }
    float phase = 0;
private: Rng rng; float a = 0, b = 0;
};

class Adsr
{
public:
    void start() noexcept { stage = 1; }
    void reset() noexcept { stage = 0; v = 0; }
    float tick (bool gate, float at, float de, float su, float re, float dt) noexcept
    {
        if (! gate && stage != 0) stage = 3;
        if (stage == 1) { v += dt / at; if (v >= 1) { v = 1; stage = 2; } }
        else if (stage == 2) v += (su - v) * (1 - std::exp (-dt * 4.0f / de));
        else if (stage == 3) { v += (0 - v) * (1 - std::exp (-dt * 4.0f / re)); if (v < 1.0e-4f) { v = 0; stage = 0; } }
        return v;
    }
private: int stage = 0; float v = 0;
};

class RandomGen
{
public:
    void start (uint32_t s) noexcept { rng.seed (s); target = rng.bi(); v = 0; ph = 0; }
    float tick (float hz, float smooth, float dt) noexcept
    {
        ph += hz * dt; if (ph >= 1) { ph -= std::floor (ph); target = rng.bi(); }
        v += (target - v) * (1 - std::exp (-dt * hz * lerp (60.0f, 2.0f, smooth)));
        return v;
    }
private: Rng rng; float target = 0, v = 0, ph = 0;
};

inline bool isUnipolar (int s) noexcept
{ return s == MS_Env1 || s == MS_Env2 || s == MS_Vel || s == MS_Press || s == MS_Wheel || s == MS_Expr || (s >= MS_Mac1 && s <= MS_Mac4); }

inline float shapeCurve (float x, int curve) noexcept
{
    const float a = std::fabs (x), s = x < 0 ? -1.0f : 1.0f;
    switch (curve)
    {
        case 1: return s * a * a;
        case 2: return s * std::sqrt (a);
        case 3: return s * a * a * (3 - 2 * a);
        case 4: return s * std::round (a * 4) * 0.25f;
        default: return x;
    }
}

class ModulationMatrix
{
public:
    void start (uint32_t seed, bool retrig1, bool retrig2, float free1, float free2) noexcept
    {
        lfo[0].start (retrig1 ? 0 : free1, seed); lfo[1].start (retrig2 ? 0 : free2, seed + 1);
        env[0].start(); env[1].start(); rnd[0].start (seed + 2); rnd[1].start (seed + 3); shRng.seed (seed + 4); shPhase = 1; sh = 0;
    }
    /** Fills the voice's own sources; the caller has already set velocity, pressure and so on. */
    void tickSources (const float* gp, float* src, bool gate, float bpm, float dt) noexcept
    {
        const float* m = gp + kMod;
        for (int l = 0; l < 2; ++l)
        {
            const float* q = m + M_L1Rate + l * 5;
            const float hz = q[2] > 0.5f ? bpm / 60.0f / kDivBeats[(int) q[3]] : q[0];
            src[MS_Lfo1 + l] = lfo[l].tick (hz, (int) q[1], dt);
            const float* e = m + M_E1A + l * 4;
            src[MS_Env1 + l] = env[l].tick (gate, e[0], e[1], e[2], e[3], dt);
            const float* r = m + M_R1Rate + l * 2;
            src[MS_Rand1 + l] = rnd[l].tick (r[0], r[1], dt);
        }
        shPhase += m[M_SHRate] * dt;
        if (shPhase >= 1)
        {
            shPhase -= std::floor (shPhase);
            const int s = (int) m[M_SHSrc];
            sh = s == 0 ? shRng.bi() : s == 1 ? src[MS_Lfo1] : s == 2 ? src[MS_Lfo2] : src[MS_Motion];
        }
        src[MS_SH] = sh;
    }
    /** Applies all slots to `params` within [first, last). Returns pitch modulation in semitones. */
    static float apply (const float* gp, const float* src, float* params, int first, int last, const std::vector<int>& dests, const std::vector<ParamDef>& defs) noexcept
    {
        float pitch = 0;
        for (int s = 0; s < kNumSlots; ++s)
        {
            const float* q = gp + kSlot + s * kSlotFields;
            const int from = (int) q[S_Src], d = dests[(size_t) q[S_Dst]];
            if (from == 0 || d == -1 || q[S_Amt] == 0.0f) continue;
            float x = src[from]; const int pol = (int) q[S_Pol];
            if (pol == 1 && ! isUnipolar (from)) x = 0.5f * (x + 1);
            if (pol == 2 && isUnipolar (from)) x = 2 * x - 1;
            x = shapeCurve (clampf (x, -1, 1), (int) q[S_Curve]) * q[S_Amt];
            if (d == -2) { pitch += 24.0f * x * std::fabs (q[S_Amt]); continue; }
            if (d < first || d >= last) continue;
            const auto& def = defs[(size_t) d]; float& v = params[d - first];
            v = def.fromNorm (def.toNorm (v) + x);
        }
        return pitch;
    }
    Lfo lfo[2];
private:
    Adsr env[2]; RandomGen rnd[2]; Rng shRng; float shPhase = 0, sh = 0;
};
} // namespace tecton
