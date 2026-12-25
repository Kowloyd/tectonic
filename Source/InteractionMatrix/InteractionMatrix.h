#pragma once
// Twelve connections that turn the movement of one object into a force on another.
// Data flow per tick (32 samples): sources are read from the previous tick, so every loop contains
// a delay, the result does not depend on engine order, and feedback is always computable.
#include "../Engines/EngineBase.h"

namespace tecton
{
class InteractionMatrix
{
public:
    enum Type { Impulse, Continuous, Noise, FrictionType, ResonantType, Collision };

    void prepare (float s) noexcept { sr = s; reset(); }
    void reset() noexcept
    {
        for (auto& r : st) r = {};
        for (auto& t : tap) t.fill (0.0f);
        for (int e = 0; e < kNumEngines; ++e) { evCount[e] = 0; tapLevel[e] = 0; }
        rng.seed (99);
    }
    /** Stores what an engine did in this tick. */
    void publish (int e, EngineBase& eng, const float* L, const float* R) noexcept
    {
        float pk = 0;
        for (int i = 0; i < kTick; ++i) { tap[(size_t) e][(size_t) i] = clampf (sane (0.5f * (L[i] + R[i])), -4.0f, 4.0f); pk = std::max (pk, std::fabs (tap[(size_t) e][(size_t) i])); }
        tapLevel[e] = pk;
        evCount[e] = eng.numEvents; ev[e] = eng.events; eng.numEvents = 0;
    }
    void publishSilence (int e) noexcept { if (tapLevel[e] > 0) { tap[(size_t) e].fill (0.0f); tapLevel[e] = 0; } evCount[e] = 0; }

    /** Fills one force buffer and one tension offset per engine and calls strike() for impulses.
        `bus` holds, for every engine, the sum of all voices: an object routed to itself listens to it. */
    template <class Ctx>
    unsigned process (const float* gp, const Ctx& c, EngineBase* const* eng, const std::array<std::array<float, kTick>, kNumEngines>& bus,
                      std::array<std::array<float, kTick>, kNumEngines>& force, float* bend) noexcept
    {
        unsigned touched = 0;
        for (int r = 0; r < kNumRoutes; ++r)
        {
            const float* q = gp + kRoute + r * kRouteFields;
            if (q[R_On] < 0.5f) continue;
            const int src = (int) q[R_Src], dst = (int) q[R_Dst];
            if (c.vp[engineBase (src) + C_On] < 0.5f && ! eng[src]->isAwake()) continue;
            if (c.vp[engineBase (dst) + C_On] < 0.5f) continue;
            const float amt = q[R_Amt], fb = q[R_Fb];
            const float* s = src == dst ? bus[(size_t) src].data() : tap[(size_t) src].data();
            touched |= connect (st[(size_t) r], s, src, dst, amt * amt * 2.0f, (int) q[R_Type], q[R_Damp], c, eng, force);
            if (fb > 0.001f && src != dst && c.vp[engineBase (src) + C_On] > 0.5f)      // way back: always the plain movement
                touched |= connect (st[(size_t) (r + kNumRoutes)], tap[(size_t) dst].data(), dst, src, fb * fb * 1.4f, Continuous, q[R_Damp], c, eng, force);
            if (fb > 0.001f && src == dst) touched |= connect (st[(size_t) (r + kNumRoutes)], tap[(size_t) src].data(), src, src, fb * fb * 1.4f, Continuous, q[R_Damp], c, eng, force);
            const float cpl = q[R_Couple];
            if (cpl > 0.001f)
            {
                auto& z = st[(size_t) r]; float m = 0;
                for (int i = 0; i < kTick; ++i) m += s[i];
                z.bend += (clampf (m / kTick * 6.0f, -1.0f, 1.0f) - z.bend) * 0.6f;
                bend[dst] = clampf (bend[dst] + z.bend * cpl * cpl * 0.35f, -0.5f, 0.5f);
            }
        }
        return touched;
    }

private:
    struct State { float lp = 0, envFast = 0, envSlow = 0, bend = 0, hold = 0, g = 0; Svf res; };

    template <class Ctx>
    unsigned connect (State& z, const float* s, int src, int dst, float amt, int type, float damp, const Ctx& c, EngineBase* const* eng,
                      std::array<std::array<float, kTick>, kNumEngines>& force) noexcept
    {
        // Energy governor: a body that is already moving strongly accepts less.
        // The force goes to zero as the level rises, so no loop can accumulate energy.
        const float lv = std::max (eng[dst]->getLevel(), tapLevel[dst]);
        const float gov = 1.0f / (1.0f + 4.0f * lv * lv + 6.0f * lv * lv * lv * lv);
        const float a = 1.0f - std::exp (-kTwoPi * std::min (14000.0f * std::exp2 (-6.0f * damp), sr * 0.4f) / sr);
        auto& f = force[(size_t) dst];
        if (type == Impulse)
        {
            bool any = false;
            if (src == Impact || src == Motion || evCount[src] > 0)
                for (int i = 0; i < evCount[src]; ++i) { eng[dst]->strike (c, std::min (1.5f, ev[src][(size_t) i].energy * amt * (1.0f - 0.5f * damp)) * gov, ev[src][(size_t) i].offset); any = true; }
            else    // continuous sources: detect attacks in the movement
            {
                for (int i = 0; i < kTick; ++i) { const float x = std::fabs (s[i]); z.envFast += (x - z.envFast) * 0.05f; z.envSlow += (x - z.envSlow) * 0.0012f; }
                z.hold -= (float) kTick / sr;
                if (z.envFast > 0.01f && z.envFast > 1.7f * z.envSlow && z.hold <= 0)
                { eng[dst]->strike (c, std::min (1.2f, 2.0f * z.envFast * amt) * gov, 0); z.hold = 0.04f; any = true; }
            }
            return any ? 1u << dst : 0u;
        }
        if (tapLevel[src] < 1.0e-5f && src != dst) return 0;
        const float g = amt * gov;
        if (type == ResonantType) z.res.set (std::min (c.noteHz, sr * 0.3f), 9.0, sr);
        float pk = 0;
        for (int i = 0; i < kTick; ++i)
        {
            float x = s[i];
            switch (type)
            {
                case Noise:        z.envFast += (std::fabs (x) - z.envFast) * 0.02f; x = rng.bi() * z.envFast * 2.5f; break;
                case FrictionType: { const float u = x * 9.0f; x = 0.6f * u * std::exp (0.5f * (1.0f - std::min (u * u, 60.0f))) * (0.7f + 0.6f * rng.uni()); break; }
                case ResonantType: x = z.res.bandpass (x) * 3.0f; break;
                case Collision:    { const float over = x - 0.12f; x = over > 0 ? 4.0f * over * std::sqrt (over) : 0.0f; break; }   // Hertzian contact across a gap
                default: break;
            }
            z.lp += a * (sane (x) - z.lp);
            z.g += (g - z.g) * 0.02f;
            const float o = satTanh (z.lp * 1.5f) * z.g * 3.0f;
            f[(size_t) i] += o; pk = std::max (pk, std::fabs (o));
        }
        return pk > 2.0e-5f ? 1u << dst : 0u;
    }

    float sr = 48000;
    std::array<State, kNumRoutes * 2> st;
    std::array<std::array<float, kTick>, kNumEngines> tap {};
    std::array<EngineEvent, 8> ev[kNumEngines];
    int evCount[kNumEngines] {}; float tapLevel[kNumEngines] {};
    Rng rng;
};
} // namespace tecton
