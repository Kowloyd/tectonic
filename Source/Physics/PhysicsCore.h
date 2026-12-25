#pragma once
// The eight global physical properties, turned into factors that the models use directly.
#include "../Core/Parameters.h"

namespace tecton
{
struct PhysicsState
{
    float massK = 1, gravK = 1, tensK = 1, fricK = 1, elas = 0, ringK = 1, inst = 0, energyK = 1;

    static PhysicsState from (const float* p) noexcept
    {
        PhysicsState s;
        s.massK = bipolarScale (p[PMass], 1.5f);        // beater mass, free pitch, inertia
        s.gravK = bipolarScale (p[PGrav], 1.6f);        // m/s^2 relative to earth
        s.tensK = bipolarScale (p[PTens], 1.0f);        // tension; pitch follows its square root
        s.fricK = bipolarScale (p[PFric], 1.6f);        // friction coefficient
        s.elas = p[PElas] - 0.5f;                       // added to stiffness and restitution
        s.ringK = bipolarScale (1.0f - p[PDamp], 2.4f); // ring time
        s.inst = (p[PInst] - 0.5f) * 1.2f;              // added to every instability
        s.energyK = bipolarScale (p[PEnergy], 1.2f);    // excitation energy
        return s;
    }
};

/** Everything an engine may know about the voice that plays it. */
struct EngineContext
{
    const float* vp = nullptr;      // modulated voice parameters
    PhysicsState ph;
    float sr = 48000, noteHz = 261.63f, fixedHz = 261.63f;
    float vel = 0.8f, press = 0, frictionAdd = 0, matAdd = 0, instAdd = 0;
    float excBias = 0;              // sequencer excitation: softer or harder contact
    float bpm = 120, motionMul = 1;
    float stress = 0, slip = 0;     // state of the fault
    bool gate = false, hold = false;
    uint32_t seed = 1;              // fixed per note, used by deterministic models
    uint32_t freeSeed = 1;          // different for every note
    float dt() const noexcept { return (float) kTick / sr; }
};
} // namespace tecton
