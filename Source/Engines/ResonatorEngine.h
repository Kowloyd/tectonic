#pragma once
#include "EngineBase.h"
namespace tecton
{
/** The melodic engine: tuned modal bodies that are struck, bowed or both. */
class ResonatorEngine final : public EngineBase
{
public:
    ResonatorEngine() : EngineBase (Resonator) {}
    void noteOn (const EngineContext& c, bool strikeIt) noexcept override
    {
        const int m = (int) p (c, C_Model);
        if (m != model || ! awake) { model = m; body.setModel (resonatorModes (m), 47u + (uint32_t) m); amp = 0; last = 0; flutter = sway = bowF = hissF = raspF = 0; }
        rng.seed (c.freeSeed + 7); pulse.seed (c.freeSeed + 3); pulse.reset(); env = 0;
        wake(); driven = strikeIt;
        if (strikeIt) strike (c, std::pow (c.vel, 1.2f) * (1.0f - 0.85f * p (c, reso::Exc)), 0);
        else body.setPosition (p (c, reso::Pos), p (c, reso::Harm), material (c, reso::Mat));
    }
    void strike (const EngineContext& c, float e, int offset) noexcept override
    {
        if (model < 0) { model = (int) p (c, C_Model); body.setModel (resonatorModes (model), 47); }
        wake();
        const auto mat = material (c, reso::Mat);
        const float hard = clamp01 (p (c, reso::Bright) * lerp (0.7f, 1.0f, mat.hardness) + c.excBias * 0.4f + 0.12f * (c.vel - 0.7f) + c.ph.elas * 0.3f);
        body.setPosition (p (c, reso::Pos), p (c, reso::Harm), mat, 0.18f);
        const float f = e * energy (c);
        pulse.trigger (f * 0.8f, contactTime (hard, 0.35f, f) * std::pow (c.ph.massK, 0.4f), 0.12f, hard, sr, offset);
        pushEvent (offset, f);
    }
    bool isSelfDriven (const EngineContext& c) const noexcept override { return driven && env > 0.01f && p (c, reso::Exc) > 0.01f; }
    void render (const EngineContext& c, const float* force, float bend, float* L, float* R) noexcept override
    {
        common (c);
        const auto mat = material (c, reso::Mat);
        const float size = p (c, reso::Size), inh = p (c, reso::Inh);
        const float hz = pitch (c, mat.speed / std::sqrt (c.ph.massK) * std::exp2 (-2.0f * (size - 0.5f))) * (1.0f + bend);
        const float warp = inh < 0.5f ? (inh - 0.5f) * 2.0f : (inh - 0.5f) * 0.45f;
        const float inst = clamp01 (p (c, reso::Inst) + c.ph.inst + c.instAdd);
        body.update (hz, ringTime (c, p (c, reso::Res) * std::exp2 (1.6f * (size - 0.5f))), mat, p (c, reso::Damp), warp,
                     p (c, reso::Geo) * std::exp2 (1.0f - c.ph.tensK), inst, sr);
        const float loss = body.fundamentalLoss();
        const float couple = 0.8f * std::pow (loss, 0.65f);
        // Bow: a bounded self-oscillation. The force saturates, so the amplitude can never run away.
        flutter += (rng.bi() - flutter) * 0.045f; sway += (rng.bi() - sway) * 0.006f;      // a hand is never perfectly even
        const float drive = faultDrive (c) * (1.0f + 1.6f * flutter + 4.0f * sway) * (driven ? env * p (c, reso::Exc) * (0.55f + 0.45f * c.vel + 0.8f * c.press + p (c, C_Fault) * (0.5f * c.stress + c.slip) * (c.stress > 0 ? 1.0f : 0.0f)) * std::sqrt (energy (c)) : 0.0f);
        const float target = 0.35f * drive;
        const float catchUp = target > 0.001f ? clampf ((target - amp) / target, 0.0f, 1.0f) : 0.0f;
        const float bow = drive > 0.0005f ? target * (loss * 1.6f + catchUp * 25.0f / sr) : 0.0f;
        const float slope = 7.0f / std::max (target, 0.02f);
        const float hiss = drive * std::sqrt (loss) * lerp (0.10f, 0.45f, p (c, reso::Bright)), bloom = body.bloom (mat), rasp = target * lerp (0.05f, 0.20f, p (c, reso::Bright));
        const float db = (bow - bowF) / kTick, dhs = (hiss - hissF) / kTick, drs = (rasp - raspF) / kTick;
        for (int i = 0; i < kTick; ++i)
        {
            float x = pulse.next() + force[i] * couple;
            float stick = 0;
            bowF += db; hissF += dhs; raspF += drs;
            if (bow > 0 || bowF > 1.0e-9f) { const float s = satTanh (last * slope), h = lp.lp (rng.bi()); x += bowF * s + hissF * h; stick = hp.hp (s * (1.0f + 1.2f * h)) * raspF; }   // the bow itself is heard, not only the body
            const float v = clampf (body.lowModes(), -1.5f, 1.5f), up = bloom * v * v;
            const float g[4] = { x, x + 0.4f * up, x + up, x + up };
            float l, r; last = body.step (g, l, r);
            amp += 0.002f * (std::fabs (last) * 1.4f - amp);
            L[i] = l + stick; R[i] = r + 0.8f * stick;
        }
        hp.setCutoff (std::min (2.2f * hz, 3000.0f), sr); lp.setCutoff (lerp (800.0f, 9000.0f, p (c, reso::Bright)), sr);
    }
private:
    ModalObject body; ContactPulse pulse; Rng rng; OnePole lp, hp; int model = -1; float flutter = 0, sway = 0, bowF = 0, hissF = 0, raspF = 0, last = 0, amp = 0; bool driven = true;
};
} // namespace tecton
