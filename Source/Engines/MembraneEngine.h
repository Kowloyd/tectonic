#pragma once
#include "EngineBase.h"
namespace tecton
{
/** Reduced-order modal membrane. Large movements raise the tension (falling pitch) and feed energy to upper modes (crash). */
class MembraneEngine final : public EngineBase
{
    struct Model { float glide, cascade, ring; };
    static const Model& modelOf (int i) noexcept
    {
        static constexpr Model m[] = { { 0.25f, 0.00f, 0.8f }, { 0.04f, 0.9f, 2.6f }, { 0.12f, 0.35f, 1.6f }, { 0.55f, 0.1f, 1.0f }, { 0.18f, 0.0f, 1.1f } };
        return m[i];
    }
public:
    MembraneEngine() : EngineBase (Membrane) {}
    void noteOn (const EngineContext& c, bool strikeIt) noexcept override
    {
        const int m = (int) p (c, C_Model);
        if (m != model || ! awake) { model = m; body.setModel (membraneModes (m), 131u + (uint32_t) m); move = 0; last = 0; rubF = 0; }
        rng.seed (c.freeSeed + 77); pulse.seed (c.freeSeed + 13); pulse.reset(); asp.seed (c.freeSeed + 15); env = 0;
        wake(); driven = strikeIt;
        if (strikeIt) strike (c, std::pow (c.vel, 1.3f), 0); else place (c);
    }
    void strike (const EngineContext& c, float e, int offset) noexcept override
    {
        if (model < 0) { model = (int) p (c, C_Model); body.setModel (membraneModes (model), 131); }
        wake(); place (c);
        const int type = (int) p (c, mem::ExcType);
        const float f = e * lerp (0.1f, 1.3f, p (c, mem::Exc)) * std::sqrt (c.ph.gravK) * energy (c), nz = p (c, mem::Noise);
        const float bias = c.excBias * 0.4f + c.ph.elas * 0.3f + 0.15f * (c.vel - 0.6f), mk = std::pow (c.ph.massK, 0.4f);
        switch (type)
        {
            case 0: pulse.trigger (f, contactTime (clamp01 (0.22f + bias), 0.6f, f) * mk, nz * 0.7f, 0.25f, sr, offset); break;
            case 1: pulse.trigger (f * 0.8f, contactTime (clamp01 (0.75f + bias), 0.25f, f) * mk, nz, 0.8f, sr, offset); break;
            case 2: brush = std::min (1.5f, brush + f); break;
            default: brush = std::min (1.0f, brush + 0.25f * f); break;
        }
        pushEvent (offset, f);
    }
    bool isSelfDriven (const EngineContext& c) const noexcept override { return brush > 0.01f || (driven && env > 0.01f && (int) p (c, mem::ExcType) == 3); }
    void render (const EngineContext& c, const float* force, float bend, float* L, float* R) noexcept override
    {
        common (c);
        const auto& m = modelOf (std::max (model, 0));
        const auto mat = material (c, mem::Mat);
        const float inst = clamp01 (p (c, mem::Inst) + c.ph.inst + c.instAdd), thick = p (c, mem::Thick), inh = p (c, mem::Inh);
        // f = c / diameter, c = sqrt(T / area density); a moving skin is a tighter skin.
        const float t = std::sqrt (bipolarScale (p (c, mem::Tens), 1.4f) * c.ph.tensK / std::sqrt (c.ph.massK)) * std::exp2 (-1.4f * (p (c, mem::Diam) - 0.5f));
        const float hz = pitch (c, 0.5f * mat.speed) * t * (1.0f + bend) * (1.0f + m.glide * std::min (move, 1.2f));
        const float warp = inh < 0.5f ? (inh - 0.5f) * 2.0f : (inh - 0.5f) * 0.5f + thick * 0.12f;
        body.update (hz, ringTime (c, p (c, mem::Res) * m.ring * std::exp2 (1.0f * (p (c, mem::Diam) - 0.5f)) * (1.0f + thick * 0.5f)) * std::pow (mat.ring, -0.35f), mat,
                     p (c, mem::Damp), warp, inst * 0.6f, inst, sr);
        const float couple = 0.7f * std::pow (body.fundamentalLoss(), 0.65f);
        const bool rubbed = (int) p (c, mem::ExcType) == 3;
        brush *= std::exp (-c.dt() / 0.055f);
        const float rub = (rubbed && driven ? faultDrive (c) * env * p (c, mem::Exc) * (0.4f + 0.6f * c.vel + c.press) * energy (c) : 0.0f) + brush;
        asp.set (lerp (250.0f, 2600.0f, p (c, mem::Noise)), 0.95f, 1.0f, sr);
        const float cas = clamp01 (m.cascade * (0.4f + inst)) * 0.09f, rubG = 1.2f * std::sqrt (body.fundamentalLoss());
        float peak = 0;
        for (int i = 0; i < kTick; ++i)
        {
            const float a = rub > 0.0005f || rubF > 0.0005f ? asp.next() * (rubF += (rub - rubF) * 0.03f) * rubG : 0.0f;
            float x = pulse.next() + a + force[i] * couple;
            const float g0 = x;
            // Cubic exchange. Only the lowest modes give and only the upper ones receive, so there is no loop that could sustain itself.
            const float v = clampf (body.lowModes(), -1.2f, 1.2f), up = cas * v * v * v;
            const float g[4] = { g0 - 0.02f * up, x + up * 0.7f, x + up, x + up };
            float l, r; last = sane (body.step (g, l, r));
            peak = std::max (peak, std::fabs (last));
            L[i] = l + a * 0.5f; R[i] = r + a * 0.5f;
        }
        move += (std::min (peak * peak * 2.5f, 2.0f) - move) * (peak * peak * 2.5f > move ? 0.3f : 0.03f);
    }
private:
    void place (const EngineContext& c) noexcept { body.setPosition (clamp01 (p (c, mem::Pos) + 0.1f * p (c, mem::Inst) * rng.bi()), 0.45f, material (c, mem::Mat), 0.15f); }
    ModalObject body; ContactPulse pulse; AsperityStream asp; Rng rng; int model = -1; float move = 0, last = 0, brush = 0, rubF = 0; bool driven = true;
};
} // namespace tecton
