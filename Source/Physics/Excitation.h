#pragma once
// ExcitationModels and CollisionModels.
#include "Materials.h"

namespace tecton
{
/** Contact time of a Hertzian collision: grows with mass^0.4, shrinks with stiffness^0.4 and speed^0.2. */
inline float contactTime (float hardness, float mass, float speed) noexcept
{
    return 0.0040f * std::exp2 (-5.6f * hardness) * std::exp2 ((mass - 0.4f) * 2.0f) * std::pow (std::max (speed, 0.02f), -0.2f);
}

/** Force pulse of a collision, sin^1.5, plus surface noise. Eight contacts may overlap; none is ever cut short. */
class ContactPulse
{
public:
    void reset() noexcept { for (auto& p : slots) p.n = 0; noiseEnv = 0; noiseLp.reset(); microLeft = 0; active = false; }
    void seed (uint32_t s) noexcept { rng.seed (s); }
    void trigger (float energy, float seconds, float noise, float hardness, float sr, int delay = 0) noexcept
    {
        Slot* best = nullptr;
        for (auto& p : slots) if (p.n == 0) { best = &p; break; }
        const float len = clampf (seconds * sr, 2.0f, 0.03f * sr);
        if (best != nullptr) { best->n = (int) len + 1; best->i = -delay; best->inc = kPi / len;
        best->amp = energy * 1.79f / len; }      // unit area for sin^1.5
        // Two surfaces never meet cleanly: a scatter of very short micro-contacts gives the attack its edge.
        const float grit = energy * lerp (0.05f, 0.42f, hardness * hardness) * (0.45f + noise);
        for (auto& m : micro) { m.at = delay + (int) (len * rng.uni() * 1.6f); m.amp = grit * (0.25f + 0.75f * rng.uni()) * (rng.next() & 1 ? 1.0f : -0.7f) / 6.0f; }
        microW = std::max (2, (int) (sr * lerp (0.00045f, 0.00007f, hardness))); microLeft = 6; microT = 0;
        noiseAmp = energy * noise * noise * 0.06f; noiseEnv = noiseEnv > 1.0f ? noiseEnv : 1.0f;
        noiseDec = std::exp (-1.0f / (sr * lerp (0.018f, 0.004f, hardness)));
        noiseLp.setCutoff (lerp (900.0f, 14000.0f, hardness * hardness), sr);
        noiseWait = delay; active = true;
    }
    inline float next() noexcept
    {
        if (! active) return 0;
        float out = 0; bool any = false;
        for (auto& p : slots)
            if (p.n > 0)
            {
                any = true;
                if (p.i >= 0) { const float s = std::sin (p.inc * ((float) p.i + 0.5f)); if (s > 0) out += p.amp * s * std::sqrt (s); }
                if (++p.i >= p.n) p.n = 0;
            }
        if (microLeft > 0) { any = true; for (const auto& m : micro) { const int d = microT - m.at; if (d >= 0 && d < microW) { out += m.amp * (1.0f - std::cos (kTwoPi * ((float) d + 0.5f) / (float) microW)) * 1.45f / (float) microW; if (d == microW - 1) --microLeft; } } if (++microT > 20000) microLeft = 0; }
        if (noiseWait > 0) { --noiseWait; return out; }
        if (noiseEnv > 1.0e-4f) { out += noiseLp.lp (rng.bi()) * noiseEnv * noiseAmp; noiseEnv *= noiseDec; any = true; }
        active = any;
        return out;
    }
    bool isActive() const noexcept { return active; }
private:
    struct Slot { int n = 0, i = 0; float inc = 0, amp = 0; } slots[8];
    struct Micro { int at = 0; float amp = 0; } micro[6]; int microLeft = 0, microT = 0, microW = 2;
    float noiseEnv = 0, noiseDec = 0, noiseAmp = 0; int noiseWait = 0; bool active = false;
    OnePole noiseLp; Rng rng;
};

/** Rough surface under a moving contact: a stream of randomly high, randomly spaced asperities. */
class AsperityStream
{
public:
    void seed (uint32_t s) noexcept { rng.seed (s); wait = 0; z = z2 = 0; }
    /** density: contacts per second. area: smoothing by the size of the contact. */
    void set (float density, float area, float irregular, float sr) noexcept
    {
        gap = clampf (sr / std::max (density, 1.0f), 1.0f, sr); irr = irregular;
        // Slow, heavy sliding means broad contacts: they push. Only fast, fine contacts are short enough to tick.
        const float fine = lerp (15000.0f, 900.0f, area), cut = std::min (fine, 160.0f + 4.0f * density);
        a = 1.0f - std::exp (-kTwoPi * clampf (cut, 100.0f, sr * 0.45f) / sr);
        scale = std::sqrt (gap) * 0.5f * std::min (4.0f, std::pow (fine / cut, 0.42f));
    }
    inline float next() noexcept
    {
        float x = 0;
        if (--wait <= 0) { const float h = rng.uni(); x = (h * h * 2.2f + 0.2f) * scale * (rng.next() & 1 ? 1.f : -1.f); wait = 1 + (int) (gap * lerp (1.0f, 2.0f * rng.uni(), irr)); }
        z += a * (x - z); z2 += a * (z - z2);
        return z2;
    }
private:
    Rng rng; int wait = 0; float gap = 100, irr = 1, a = 0.5f, z = 0, z2 = 0, scale = 1;
};

/** Friction force against sliding speed: sticks, slips at vs, then falls to the kinetic level (Stribeck curve). */
inline float stribeck (float v, float vs, float kinetic) noexcept
{
    const float u = v / vs, u2 = u * u;
    const float stick = u2 < 40.0f ? u * std::exp (0.5f * (1.0f - u2)) : 0.0f;
    return lerp (stick, satTanh (u), kinetic);
}
} // namespace tecton
