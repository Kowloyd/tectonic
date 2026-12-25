#pragma once
#include "EngineBase.h"
namespace tecton
{
/** Struck objects: Hertzian contact into eight different modal bodies. */
class ImpactEngine final : public EngineBase
{
public:
    ImpactEngine() : EngineBase (Impact) {}
    void noteOn (const EngineContext& c, bool strikeIt) noexcept override
    {
        const int m = (int) p (c, C_Model);
        if (m != model || ! awake) { model = m; body.setModel (impactModes (m), 11u + (uint32_t) m); }
        rng.seed (c.freeSeed + 101); pulse.seed (c.freeSeed); pulse.reset(); env = 0;
        wake();
        if (strikeIt) strike (c, std::pow (c.vel, 1.3f), 0);
        else body.setPosition (p (c, imp::Pos), 0.5f, material (c, imp::Mat));      // ready for the interaction matrix
    }
    void strike (const EngineContext& c, float e, int offset) noexcept override
    {
        if (model < 0) { model = (int) p (c, C_Model); body.setModel (impactModes (model), 11); }
        wake();
        const float var = p (c, imp::Var) + 0.3f * std::max (0.0f, c.ph.inst + c.instAdd);
        const auto mat = material (c, imp::Mat);
        const float pos = clamp01 (p (c, imp::Pos) + var * 0.45f * rng.bi());
        // A falling beater arrives with v = sqrt(2 g h).
        const float force = e * lerp (0.15f, 1.3f, p (c, imp::Force)) * std::sqrt (c.ph.gravK) * energy (c) * (1.0f + var * 0.5f * rng.bi());
        const float hard = clamp01 ((p (c, imp::Hard) + c.excBias * 0.4f) * lerp (0.6f, 1.0f, mat.hardness) + c.ph.elas * 0.3f);
        const float t = contactTime (hard, p (c, imp::Mass), force) * std::pow (c.ph.massK, 0.4f);
        body.setPosition (pos, 0.35f + 0.3f * hard, mat, 0.15f + 0.4f * var);
        pulse.trigger (force * lerp (0.35f, 1.1f, p (c, imp::Res)), t, p (c, imp::Noise), hard, sr, offset);
        click = force * (1.0f - p (c, imp::Res)) * 0.9f;
        pushEvent (offset, force);
    }
    void render (const EngineContext& c, const float* force, float bend, float* L, float* R) noexcept override
    {
        common (c);
        const auto mat = material (c, imp::Mat);
        const float hz = pitch (c, mat.speed / std::sqrt (c.ph.massK)) * (1.0f + bend);
        const float damp = p (c, imp::Damp), dec = ringTime (c, p (c, imp::Dec));
        body.update (hz, dec, mat, damp, p (c, imp::Inh) * 0.3f, 0, clamp01 (c.ph.inst + c.instAdd), sr);
        const float bloom = body.bloom (mat), couple = 0.6f * std::pow (body.fundamentalLoss(), 0.65f);
        for (int i = 0; i < kTick; ++i)
        {
            const float f = pulse.next(), x = f + force[i] * couple;
            const float v = clampf (body.lowModes(), -1.5f, 1.5f), up = bloom * v * v;     // strong vibration spills into the upper modes
            const float g[4] = { x, x + 0.4f * up, x + up, x + up };
            float l, r; body.step (g, l, r);
            const float direct = f * click * 6.0f;
            L[i] = l + direct; R[i] = r + direct;
        }
    }
private:
    ModalObject body; ContactPulse pulse; Rng rng; int model = -1; float click = 0;
};
} // namespace tecton
