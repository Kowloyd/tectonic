#pragma once
// A vibrating body: up to 32 damped modes in groups of eight.
// Each mode is a rotating vector; it stays stable while frequency and loss are modulated.
// The inner loops have a fixed length of eight, which compilers turn into SSE/AVX/NEON code.
#include "Materials.h"
#include "ObjectModels.h"

namespace tecton
{
class ModalObject
{
public:
    static constexpr int kGroups = kMaxModes / 8;

    void setModel (const ModeSet& s, uint32_t seed) noexcept
    {
        set = &s; groups = (s.n + 7) / 8;
        Rng r; r.seed (seed * 31 + 7);
        for (int i = 0; i < kMaxModes; ++i)
        {
            const bool on = i < s.n;
            base[i] = on ? s.ratio[i] : 0; loss[i] = on ? s.loss[i] : 1; drift[i] = 0;
            const float a = 0.5f + 0.42f * r.bi();
            sideL[i] = std::cos (a * kPi * 0.5f) * 1.2f; sideR[i] = std::sin (a * kPi * 0.5f) * 1.2f;
            in[i] = 0; w[i] = on ? s.weight[i] : 0;
        }
        rng.seed (seed); key = -1; reset();
    }
    void reset() noexcept { std::memset (re, 0, sizeof re); std::memset (im, 0, sizeof im); low = 0; }

    /** Mode amplitudes for an excitation at `pos`. brightness 0..1 tilts the modes. */
    void setPosition (float pos, float brightness, const Material& mat, float variation = 0) noexcept
    {
        float e = 1.0e-9f;
        const float tilt = (brightness - 0.5f) * 1.6f;
        for (int i = 0; i < set->n; ++i)
        {
            const float up = std::pow (std::max (base[i], 0.3f), tilt) * (base[i] > 1.5f ? mat.weight : 1.0f);
            in[i] = modeShape (*set, i, pos) * w[i] * up * (1.0f + (variation > 0 ? variation * rng.bi() : 0.0f));   // no two strikes are identical
            e += in[i] * in[i];
        }
        const float g = 1.0f / std::sqrt (e);
        for (int i = 0; i < kMaxModes; ++i) in[i] = i < set->n ? in[i] * g : 0;
    }

    /** ratioWarp: >= 0 stretches by that exponent; < 0 pulls towards whole numbers by that share. */
    void update (float hz, float ringTime, const Material& mat, float damping, float ratioWarp, float split, float inst, float sr) noexcept
    {
        const float k = ratioWarp * 17.0f + split * 291.0f + mat.stiffness * 5003.0f;
        if (k != key)
        {
            key = k;
            for (int i = 0; i < set->n; ++i)
            {
                float r = base[i];
                if (ratioWarp < 0) r = lerp (r, std::max (0.5f, std::round (r * 2.0f) * 0.5f), -ratioWarp);
                else if (r > 1) r = std::pow (r, 1.0f + ratioWarp + mat.stiffness);
                ratio[i] = r * (1.0f + split * 0.018f * ((i & 1) ? 1.0f : -1.0f) * (0.4f + 0.2f * (float) (i % 5)));
            }
        }
        if (inst > 0.001f)      // slow random walk, a few modes per tick
            for (int j = 0; j < 3; ++j) { const int i = (int) (rng.next() % (uint32_t) set->n); drift[i] = drift[i] * 0.985f + rng.bi() * 0.35f; }

        const float wBase = kTwoPi * hz / sr, depth = inst * inst * 0.022f + inst * 0.0025f;
        const float t0 = std::max (0.01f, ringTime * mat.ring) * sr, hf = mat.hfLoss + damping * damping * 4.0f, kHz = hz * 0.001f;
        const float limit = 0.92f * kPi;
        for (int i = 0; i < kMaxModes; ++i)
        {
            const float a = wBase * ratio[i] * (1.0f + depth * drift[i]);
            const float f = kHz * ratio[i];
            const float x = 6.91f * loss[i] * (1.0f + hf * f * (1.0f + 0.12f * f)) / t0;     // exp(-x), rational form
            const float r = 1.0f / (1.0f + x + 0.5f * x * x);
            const bool ok = a < limit && i < set->n;
            const float h = ok ? 0.5f * a : 0.0f, h2 = h * h;                                // half-angle sine and cosine
            const float sh = h * (1 + h2 * (-1.f / 6 + h2 * (1.f / 120 + h2 * (-1.f / 5040 + h2 * (1.f / 362880)))));
            const float ch = 1 + h2 * (-0.5f + h2 * (1.f / 24 + h2 * (-1.f / 720 + h2 * (1.f / 40320))));
            c[i] = ok ? r * (1.0f - 2.0f * sh * sh) : 0.0f;
            s[i] = ok ? r * 2.0f * sh * ch : 0.0f;
            use[i] = ok ? in[i] : 0.0f;
        }
        const float x0 = 6.91f * (1.0f + hf * kHz) / t0;
        loss0 = clampf (x0, 1.0e-6f, 0.5f);
    }

    /** One sample. x has one force per group. Returns the mono velocity. */
    inline float step (const float* x, float& L, float& R) noexcept
    {
        alignas (32) float aL[8] {}, aR[8] {};
        for (int g = 0; g < groups; ++g)
        {
            const int o = g * 8; const float xg = x[g];
            for (int k = 0; k < 8; ++k)
            {
                const float r0 = re[o + k], i0 = im[o + k];
                const float r1 = c[o + k] * r0 - s[o + k] * i0 + use[o + k] * xg;
                im[o + k] = s[o + k] * r0 + c[o + k] * i0;
                re[o + k] = r1;
                aL[k] += r1 * sideL[o + k]; aR[k] += r1 * sideR[o + k];
            }
            if (g == 0) low = ((aL[0] + aL[1]) + (aL[2] + aL[3])) + ((aL[4] + aL[5]) + (aL[6] + aL[7]));
        }
        L = ((aL[0] + aL[1]) + (aL[2] + aL[3])) + ((aL[4] + aL[5]) + (aL[6] + aL[7]));
        R = ((aR[0] + aR[1]) + (aR[2] + aR[3])) + ((aR[4] + aR[5]) + (aR[6] + aR[7]));
        return 0.5f * (L + R);
    }
    /** Strength of the quadratic spill from low to high modes: metal and glass sing on, wood does not. */
    float bloom (const Material& m) const noexcept { return 0.9f * loss0 * std::sqrt (std::min (m.ring, 1.3f)) / std::sqrt (loss0 * 4000.0f + 0.2f); }
    /** Movement of the eight lowest modes only. */
    float lowModes() const noexcept { return low; }
    /** Velocity of the surface at the contact point (for friction). */
    inline float contactVelocity() const noexcept
    {
        float a[8] {};
        for (int g = 0; g < groups; ++g) for (int k = 0; k < 8; ++k) a[k] += re[g * 8 + k] * use[g * 8 + k];
        return a[0] + a[1] + a[2] + a[3] + a[4] + a[5] + a[6] + a[7];
    }
    /** Per-sample loss of the fundamental: scales continuous forces so that level does not depend on ring time. */
    float fundamentalLoss() const noexcept { return loss0; }
    int numGroups() const noexcept { return groups; }
    float modeFrequencyRatio (int i) const noexcept { return ratio[i]; }

private:
    const ModeSet* set = nullptr;
    int groups = 0;
    float low = 0, key = -1, loss0 = 0.001f;
    alignas (32) float re[kMaxModes] {}, im[kMaxModes] {}, c[kMaxModes] {}, s[kMaxModes] {}, use[kMaxModes] {}, sideL[kMaxModes] {}, sideR[kMaxModes] {};
    alignas (32) float base[kMaxModes] {}, ratio[kMaxModes] {}, loss[kMaxModes] {}, in[kMaxModes] {}, w[kMaxModes] {}, drift[kMaxModes] {};
    Rng rng;
};
} // namespace tecton
