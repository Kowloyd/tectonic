#pragma once
#include "EngineBase.h"
namespace tecton
{
/** Two rubbing surfaces: stick-slip force against the real surface velocity of a modal body, plus asperity impacts. */
class FrictionEngine final : public EngineBase
{
    struct Surface { float vs, kinetic, rough, density, irregular, direct, force; };
    static const Surface& surfaceOf (int i) noexcept
    {
        static constexpr Surface s[] = { { 0.10f, 0.35f, 0.9f, 900, 1.0f, 0.35f, 1.0f },    // metal scraping
                                         { 0.22f, 0.05f, 0.08f, 300, 0.6f, 0.03f, 0.7f },   // glass rubbing
                                         { 0.14f, 0.12f, 0.15f, 500, 0.7f, 0.06f, 1.2f },   // bowed metal
                                         { 0.08f, 0.70f, 1.3f, 160, 1.0f, 0.8f, 0.5f },     // granular
                                         { 0.12f, 0.45f, 1.0f, 380, 0.8f, 0.6f, 0.9f },     // rough wood
                                         { 0.06f, 0.30f, 1.2f, 1800, 0.35f, 0.5f, 1.6f } }; // grinding: regular teeth
        return s[i];
    }
public:
    FrictionEngine() : EngineBase (Friction) {}
    void noteOn (const EngineContext& c, bool strikeIt) noexcept override
    {
        const int m = (int) p (c, C_Model);
        if (m != model || ! awake) { model = m; body.setModel (frictionModes (m), 83u + (uint32_t) m); env = 0; kF = hF = sF = 0; fresh = false; }
        rng.seed (c.freeSeed + 57); asp.seed (c.freeSeed + 9); wander = 0;
        wake(); driven = strikeIt;
        body.setPosition (0.27f, 0.5f, material (c, fric::Mat));
    }
    void strike (const EngineContext& c, float e, int offset) noexcept override   // a short scrape
    {
        if (model < 0) { model = (int) p (c, C_Model); body.setModel (frictionModes (model), 83); body.setPosition (0.27f, 0.5f, material (c, fric::Mat)); }
        wake(); burst = std::min (1.5f, burst + e * energy (c)); pushEvent (offset, e);
    }
    bool isSelfDriven (const EngineContext&) const noexcept override { return (driven && env > 0.01f) || burst > 0.01f; }
    void render (const EngineContext& c, const float* force, float bend, float* L, float* R) noexcept override
    {
        common (c);
        const auto& s = surfaceOf (std::max (model, 0));
        const auto mat = material (c, fric::Mat);
        const float inst = clamp01 (p (c, fric::Inst) + c.ph.inst + c.instAdd);
        wander += (rng.bi() - wander) * 0.02f;
        burst *= std::exp (-c.dt() / 0.09f);
        const float drive = (driven ? env : 0.0f) + burst;
        const float load = p (c, C_Fault) * (0.7f * c.stress * c.stress + 1.4f * c.slip) * (c.stress > 0 ? 1.0f : 0.0f);      // the fault presses and drags the surfaces
        const float speed = (1.0f + 0.9f * c.slip * p (c, C_Fault)) * (0.04f + p (c, fric::Speed)) * (0.5f + 0.5f * c.vel) * (1.0f + 2.5f * inst * wander);
        const float normal = (0.08f + p (c, fric::Pres) + 0.9f * c.press + load) * faultDrive (c) * (1.0f + 2.0f * inst * wander) * drive * energy (c);
        const float mu = (0.15f + p (c, fric::Amt) + c.frictionAdd) * c.ph.fricK * s.force;
        const float nc = p (c, fric::Noise), rough = p (c, fric::Rough) * s.rough * (0.35f + 1.3f * nc);
        // Speed / grain spacing = contacts per second.
        asp.set (s.density * std::exp2 (4.0f * (p (c, fric::Grain) - 0.5f)) * (0.1f + 2.2f * std::fabs (speed)), p (c, fric::Area), s.irregular * (0.4f + 0.6f * nc) + inst * 0.2f, sr);
        const float hz = pitch (c, mat.speed / std::sqrt (c.ph.massK)) * (1.0f + bend);
        body.update (hz, ringTime (c, p (c, fric::Res)), mat, p (c, fric::Damp), 0.0f, 0.0f, inst * 0.6f, sr);
        const float loss = body.fundamentalLoss(), couple = 0.6f * std::pow (loss, 0.65f);
        const float vb = 0.12f + 0.75f * std::fabs (speed), vs = s.vs * (0.5f + vb);
        const float kin = clamp01 (s.kinetic + 0.35f * nc), stick = 1.0f - 0.8f * nc;
        // Limit of the explicit integration: slope of the friction curve times gain must stay below one.
        const float K = std::min (0.02f * normal * mu * (1.0f + 60.0f * loss) * 48000.0f / sr, 0.55f * vs), srk = std::sqrt (48000.0f / sr);
        const float base = rough * normal * (0.25f + std::fabs (speed)) * 0.16f, hit = base * std::min (srk, 55.0f * std::sqrt (loss));
        const float surf = s.direct * base * 1.4f;
        const float outG = 0.75f / std::sqrt (vb) * lerp (1.0f, 1.35f, nc);
        if (fresh) { kF = K; hF = hit; sF = surf; fresh = false; } const float dk = (K - kF) / kTick, dh = (hit - hF) / kTick, ds = (surf - sF) / kTick;
        for (int i = 0; i < kTick; ++i)
        {
            kF += dk; hF += dh; sF += ds; const float a = asp.next();
            const float vRel = vb - body.contactVelocity() * 2.0f;
            const float n = std::max (0.0f, 1.0f + rough * a * 0.8f);                 // asperities lift the contact
            const float f = kF * n * stick * stribeck (vRel, vs, kin);
            const float x = clampf (f + hF * a, -0.8f, 0.8f) + force[i] * couple;
            const float g[4] = { x, x, x, x };
            float l, r; body.step (g, l, r);
            const float d = hp.hp (a) * sF;
            L[i] = (l + d) * outG; R[i] = (r + d) * outG;
        }
        hp.setCutoff (350.0f, sr);
    }
private:
    ModalObject body; AsperityStream asp; OnePole hp; Rng rng; int model = -1; float wander = 0, burst = 0, kF = 0, hF = 0, sF = 0; bool fresh = true; bool driven = true;
};
} // namespace tecton
