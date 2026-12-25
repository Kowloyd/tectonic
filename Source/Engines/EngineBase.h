#pragma once
// Interface shared by the six engines. One instance lives in each of the 16 voices.
#include "../Physics/Excitation.h"
#include "../Physics/ModalObject.h"
#include "../Physics/PhysicsCore.h"

namespace tecton
{
struct EngineEvent { int offset; float energy; };

class EngineBase
{
public:
    explicit EngineBase (int engineId) : id (engineId) {}
    virtual ~EngineBase() = default;

    virtual void prepare (float sampleRate) { sr = sampleRate; reset(); }
    virtual void reset() noexcept { wobPhase = 0; env = 0; numEvents = 0; awake = false; quiet = 0; level = 0; wob = 0; }
    /** A note begins. `strikeIt` is false when Note Trigger is off. */
    virtual void noteOn (const EngineContext&, bool strikeIt) noexcept = 0;
    /** One more impulse on the same object, from the matrix or the sequencer. */
    virtual void strike (const EngineContext&, float energy, int offset) noexcept = 0;
    /** Renders kTick samples. `force` is what the interaction matrix delivers; `bend` is its mechanical coupling. */
    virtual void render (const EngineContext&, const float* force, float bend, float* L, float* R) noexcept = 0;
    /** True while the engine creates its own energy, even if it is silent at this moment. */
    virtual bool isSelfDriven (const EngineContext&) const noexcept { return false; }
    virtual float motionSignal() const noexcept { return 0; }

    bool isAwake() const noexcept { return awake; }
    void wake() noexcept { awake = true; quiet = 0; }
    /** Puts silent engines to sleep, so that they cost nothing until something excites them. */
    void updateLevel (float peak, bool selfDriven) noexcept
    {
        level = std::max (peak, level * 0.93f);
        if (peak > 2.0e-5f || selfDriven) quiet = 0; else if (++quiet > 60) awake = false;
    }
    float getLevel() const noexcept { return level; }

    /** Impulses of this tick. The voice reads and clears them for the interaction matrix. */
    std::array<EngineEvent, 8> events {};
    int numEvents = 0;

protected:
    float p (const EngineContext& c, int i) const noexcept { return c.vp[engineBase (id) + i]; }
    void pushEvent (int offset, float energy) noexcept { if (numEvents < 8) events[(size_t) numEvents++] = { offset, energy }; }

    /** Internal modulation and excitation envelope; call once per tick. */
    void common (const EngineContext& c) noexcept
    {
        wobPhase += p (c, C_LRate) * c.dt(); wobPhase -= std::floor (wobPhase);
        wob = std::sin (kTwoPi * wobPhase) * p (c, C_LDepth); wobDest = (int) p (c, C_LDest);
        const bool on = c.gate || c.hold;
        const float t = on ? p (c, C_Atk) : 0.02f + 0.5f * p (c, C_Ring) * p (c, C_Ring);
        env += ((on ? 1.0f : 0.0f) - env) * (1.0f - std::exp (-c.dt() / std::max (0.3f * t, 0.0003f)));
    }
    float wobble (int dest) const noexcept { return wobDest == dest ? wob : 0.0f; }
    float pitch (const EngineContext& c, float freeFactor) const noexcept
    {
        const float b = p (c, C_Tuned) > 0.5f ? c.noteHz : c.fixedHz * freeFactor;
        return clampf (b * semis (p (c, C_Tune) + p (c, C_Fine) * 0.01f + 2.0f * wobble (0)), 8.0f, 0.42f * sr);
    }
    Material material (const EngineContext& c, int idx) const noexcept { return materialAt (p (c, idx) + c.matAdd); }
    /** Ring time including global damping and what is left of it after Note Off. */
    float ringTime (const EngineContext& c, float t) const noexcept
    {
        t *= c.ph.ringK * std::exp2 (-2.0f * wobble (2));
        if (! c.gate && ! c.hold) { const float r = p (c, C_Ring); t = std::max (0.03f, t * r * r); }
        return clampf (t, 0.02f, 90.0f);
    }
    /** Continuous engines follow the fault: nearly still after a rupture, straining before the next, violent while it slips. */
    float faultDrive (const EngineContext& c) const noexcept { return c.stress <= 0 ? 1.0f : lerp (1.0f, 0.10f + 0.95f * c.stress * c.stress + 1.1f * std::min (c.slip, 1.2f), clamp01 (p (c, C_Fault))); }
    float energy (const EngineContext& c) const noexcept { return c.ph.energyK * (1.0f + wobble (1)); }

    int id;
    float sr = 48000, wobPhase = 0, wob = 0, env = 0, level = 0;
    int wobDest = 0, quiet = 0;
    bool awake = false;
};
} // namespace tecton
