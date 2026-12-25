#pragma once
// One of the 16 voices. Holds one instance of every engine and its own interaction and modulation matrix.
#include <memory>
#include "../Engines/ImpactEngine.h"
#include "../Engines/FrictionEngine.h"
#include "../Engines/MembraneEngine.h"
#include "../Engines/MotionEngine.h"
#include "../Engines/ResonatorEngine.h"
#include "../Engines/SpringEngine.h"
#include "../InteractionMatrix/InteractionMatrix.h"
#include "../Modulation/Modulation.h"
#include "../Physics/Tectonics.h"

namespace tecton
{
using Block = std::array<float, kTick>;
struct NoteStart
{
    int note = 60, channel = -1; float vel = 0.8f; float detune = 0, pan = 0; unsigned mask = 0; float excBias = 0; bool fromSeq = false; int gateTicks = -1; float glideFrom = -1; int key = -1;
};
/** State shared by all voices for the current tick. */
struct Shared
{
    const float* gp = nullptr;              // global parameter snapshot, macros already applied to the physics
    float bpm = 120, sr = 48000, wheel = 0, expr = 1, glide = 0, lfoFree[2] {};
    std::array<Block, kNumEngines>* outL = nullptr; std::array<Block, kNumEngines>* outR = nullptr;
    Block* groundL = nullptr; Block* groundR = nullptr; Block* debrisL = nullptr; Block* debrisR = nullptr;
    const std::array<Block, kNumEngines>* bus = nullptr; std::array<Block, kNumEngines>* busNext = nullptr;
    const std::vector<int>* dests = nullptr; const std::vector<ParamDef>* defs = nullptr;
};

class Voice
{
public:
    Voice()
    {
        eng[Impact] = &i; eng[Spring] = &s; eng[Friction] = &f; eng[Resonator] = &r; eng[Membrane] = &m; eng[Motion] = &o;
    }
    void prepare (float sampleRate) { sr = sampleRate; for (auto* e : eng) e->prepare (sr); matrix.prepare (sr); active = false; kill = false; hasPending = false; }

    void start (const NoteStart& n, const Shared& g, uint32_t count) noexcept
    {
        if (active && loud > 0.002f)
        {
            pending = n; hasPending = true; kill = true; fade = 1; serial = count; info = n; gate = true; held = true;
            return;                              // short fade, then the new note
        }
        begin (n, g, count);
    }
    /** Mono and legato: the same voice moves to a new note. */
    void moveTo (int note, float vel, bool retrigger, const Shared& g, uint32_t count) noexcept
    {
        info.note = info.key = note; if (hasPending) pending.note = pending.key = note;
        if (retrigger && ! hasPending) { info.vel = vel; trigger (g, count); }
        gate = held = true; serial = count;
    }
    void release() noexcept { held = false; }
    void setGate (bool g) noexcept { gate = g; }
    void stopNow() noexcept { ground.level = 0; tecOn = false; active = false; hasPending = false; kill = false; for (auto* e : eng) e->reset(); matrix.reset(); }

    void render (const Shared& g) noexcept
    {
        if (! active) return;
        if (kill && fade <= 0)
        {
            for (auto* e : eng) e->reset(); matrix.reset(); kill = false; active = false;
            if (! hasPending) return;
            hasPending = false; const bool h = held, gt = gate; begin (pending, g, serial); held = h; gate = gt;   // the key may already be up
        }
        if (info.gateTicks > 0 && --info.gateTicks == 0) held = gate = false;
        const float dt = (float) kTick / sr;
        const float* gp = g.gp;

        // Expression
        const auto smooth = [] (float& v, float t) { v += (t - v) * 0.15f; };
        smooth (press, pressTarget); smooth (timbre, timbreTarget); smooth (bend, bendTarget);
        const float goal = (float) info.note + gp[kVoice + V_Transpose];
        if (kill) {}                              // a fading voice keeps its old pitch
        else if (g.glide > 0.0005f) gliding += (goal - gliding) * (1 - std::exp (-dt * 3.5f / g.glide)); else gliding = goal;

        // Modulation
        src[MS_Vel] = vel; src[MS_Press] = press; src[MS_Timbre] = timbre * 2 - 1; src[MS_Bend] = clampf (bend / 12, -1, 1);
        src[MS_Key] = clampf (((float) info.note - 60) / 36, -1, 1); src[MS_Wheel] = g.wheel; src[MS_Expr] = g.expr; src[MS_Motion] = eng[Motion]->motionSignal();
        for (int k = 0; k < kNumMacros; ++k) src[MS_Mac1 + k] = gp[kMacro + k];
        for (int k = 0; k < kNumPhys; ++k) src[MS_PMass + k] = gp[kPhys + k] * 2 - 1;
        std::memcpy (tec, gp + kTec, sizeof tec); ModulationMatrix::apply (gp, src, tec, kTec, kTec + kNumTec, *g.dests, *g.defs);
        const float* tp = tec; const bool wantTec = tp[T_On] > 0.5f && ! info.fromSeq;
        if (wantTec && tecOn)
        {
            const bool moving = gate || gp[kPerf + F_Hold] > 0.5f; plate += ((moving ? 1.0f : 0.0f) - plate) * std::min (1.0f, dt * (moving ? 4.0f : 0.7f));
            fault.tick (plate * 0.012f * std::exp2 (6.0f * tp[T_Plate] + 1.5f * press) * (0.55f + 0.6f * vel), 0.40f + 0.53f * tp[T_Cascade], tp[T_Rough], tp[T_Judder], pulseRate (tp, g), dt, tp[T_JHold] > 0.5f && moving, (int) tp[T_JChar]);
        }
        else { fault.numEvents = 0; fault.slip *= 0.99f; }
        src[MS_Stress] = tecOn ? clamp01 (fault.stress) * 2 - 1 : 0; src[MS_Rupture] = tecOn ? fault.rupture : 0;
        mod.tickSources (gp, src, gate, g.bpm, dt);
        std::memcpy (vp, gp, sizeof vp);
        const float pitchMod = ModulationMatrix::apply (gp, src, vp, 0, kVoiceParams, *g.dests, *g.defs);

        if (tp[T_Drift] > 0.001f) applyDrift (tp[T_Drift], tp[T_DRate], dt);
        EngineContext c; fillContext (c, g, pitchMod);
        for (int k = 0; k < fault.numEvents; ++k) rupture (fault.events[(size_t) k], c, tp);

        // Interaction
        for (auto& b : force) b.fill (0.0f);

        float bendE[kNumEngines] {};
        const unsigned touched = matrix.process (gp, c, eng, *g.bus, force, bendE);
        for (int e = 0; e < kNumEngines; ++e) if (touched & (1u << e)) eng[e]->wake();

        // Engines
        float peak = 0; bool alive = false;
        const float fadeStep = kill ? 1.0f / std::max (1.0f, std::round (0.003f * sr / kTick)) : 0.0f, fade0 = fade, fade1 = std::max (0.0f, fade - fadeStep);
        for (int e = 0; e < kNumEngines; ++e)
        {
            auto& en = *eng[e];
            const float* q = vp + engineBase (e);
            const bool allowed = q[C_On] > 0.5f || (info.mask & (1u << e) && info.fromSeq);
            if (! en.isAwake() || ! allowed) { matrix.publishSilence (e); en.numEvents = 0; if (! allowed && en.isAwake()) en.reset(); continue; }
            alignas (32) float L[kTick], R[kTick];
            en.render (c, force[(size_t) e].data(), bendE[e], L, R);
            matrix.publish (e, en, L, R);
            const float at = q[C_Atk];
            rise[e] = e == Friction || e == Resonator || at < 0.0015f ? 1.0f : std::min (1.0f, rise[e] + dt / at);       // these two shape their own force
            const float lv = levelGain (q[C_Level], g.expr) * rise[e] * rise[e];
            const float pn = clampf (q[C_Pan] + info.pan + (q[C_LDest] == 3 ? std::sin (kTwoPi * wobPan (e, q, dt)) * q[C_LDepth] : 0.0f), -1, 1);
            const float gl = lv * std::sqrt (1 - pn), gr = lv * std::sqrt (1 + pn);
            const float dl = (gl - lastL[e]) / kTick, dr = (gr - lastR[e]) / kTick; float a = lastL[e], b = lastR[e], pk = 0, raw = 0;
            auto& oL = (*g.outL)[(size_t) e]; auto& oR = (*g.outR)[(size_t) e]; auto& bn = (*g.busNext)[(size_t) e];
            for (int k = 0; k < kTick; ++k)
            {
                a += dl; b += dr;
                const float fd = lerp (fade0, fade1, (float) k / kTick);
                const float x = clampf (sane (L[k]), -6, 6) * fd, y = clampf (sane (R[k]), -6, 6) * fd;
                raw = std::max (raw, std::max (std::fabs (x), std::fabs (y)));
                oL[(size_t) k] += x * a; oR[(size_t) k] += y * b; bn[(size_t) k] += 0.5f * (x + y);
                pk = std::max (pk, std::fabs (x * a) + std::fabs (y * b));
            }
            lastL[e] = gl; lastR[e] = gr;
            en.updateLevel (raw, en.isSelfDriven (c));
            peak = std::max (peak, pk); alive |= en.isAwake();
        }
        if (tecOn && g.groundL && (tp[T_Ground] > 0.001f || ground.level > 1.0e-4f))
        {
            const float gg = tp[T_Ground] * tp[T_Ground] * 0.19f * (kill ? fade1 : 1.0f) * g.expr;
            ground.render (c.noteHz, tp[T_GDecay] * c.ph.ringK * (gate ? 1.0f : 0.7f), fault.slip * (0.4f + 0.6f * vel) * c.ph.energyK, fault.stress * plate * (0.4f + 0.6f * vel), gg, sr, g.groundL->data(), g.groundR->data());
            peak = std::max (peak, ground.level * gg); alive |= ground.level > 2.0e-4f || plate > 0.02f;
        }
        if (tecOn && g.debrisL && tp[T_Judder] > 0.001f) { grind.render ((int) tp[T_JChar], fault.jerk * (0.4f + 0.6f * vel), fault.fall, tp[T_JTone], 440.0f * semis (gliding - 69 + bend), 0.8f * (kill ? fade1 : 1.0f) * g.expr, sr, g.debrisL->data(), g.debrisR->data()); alive |= grind.level > 2.0e-4f; }
        if (tecOn && g.debrisL && (tp[T_Debris] > 0.001f || debris.level > 1.0e-4f)) { debris.render (fault.slip * (0.4f + 0.6f * vel), tp[T_Debris] * tp[T_Debris] * 2.2f * (kill ? fade1 : 1.0f) * g.expr, tp[T_DSize], sr, g.debrisL->data(), g.debrisR->data()); alive |= debris.level > 2.0e-4f; }
        if (kill) fade = fade1;
        loud = std::max (peak, loud * 0.9f);
        ++age;
        if (! alive && ! kill && ! gate) active = false;       // the tail has ended
    }

    bool active = false, held = false, gate = false, sustained = false;
    uint32_t serial = 0; int age = 0; float loud = 0; NoteStart info;
    float pressTarget = 0, timbreTarget = 0.5f, bendTarget = 0;
    float press = 0, timbre = 0.5f, bend = 0;
    float src[kNumModSources] {};
    const Fault& getFault() const noexcept { return fault; }
    bool isActive() const noexcept { return active; }

private:
    void fillContext (EngineContext& c, const Shared& g, float pitchMod) noexcept
    {
        const float* v = g.gp + kVoice;
        c.vp = vp; c.sr = sr; c.bpm = g.bpm; c.gate = gate; c.hold = g.gp[kPerf + F_Hold] > 0.5f && ! info.fromSeq; c.vel = vel;
        c.ph = PhysicsState::from (vp + kPhys);
        c.noteHz = 440.0f * semis (gliding - 69 + bend + info.detune + pitchMod); c.fixedHz = 261.6256f * semis (pitchMod + info.detune);
        if (tecOn) { c.stress = fault.stress; c.slip = fault.slip; c.noteHz *= semis ((fault.stress - 0.62f) * 14.0f * g.gp[kTec + T_Strain]); c.fixedHz *= semis ((fault.stress - 0.62f) * 14.0f * g.gp[kTec + T_Strain]); }
        c.matAdd = (g.gp[kPerf + F_Morph] - 0.5f) * 6.0f; c.motionMul = 1 + 5 * g.wheel; c.excBias = info.excBias;
        c.seed = 1000u + (uint32_t) info.note; c.freeSeed = serial * 7919u + 17u;
        const auto dim = [&] (int to, float x) { switch (to) { case 1: c.press += std::max (0.0f, x); break; case 2: c.frictionAdd += x * 0.8f; break; case 3: c.matAdd += x * 3; break;
                                                               case 4: c.instAdd += std::max (0.0f, x); break; case 5: c.ph.energyK *= std::exp2 (x * 1.5f); break; default: break; } };
        dim ((int) v[V_PressDst], press * v[V_PressAmt]); dim ((int) v[V_TimbDst], (timbre * 2 - 1) * v[V_TimbAmt]);
    }
    void begin (const NoteStart& n, const Shared& g, uint32_t count) noexcept
    {
        info = n; active = true; held = gate = true; kill = false; fade = 1; loud = 0; serial = count;
        if (info.gateTicks == 0) info.gateTicks = 1;
        gliding = n.glideFrom >= 0 ? n.glideFrom : (float) n.note + g.gp[kVoice + V_Transpose];
        press = pressTarget; timbre = timbreTarget; bend = bendTarget;
        for (int e = 0; e < kNumEngines; ++e) lastL[e] = lastR[e] = -1;
        trigger (g, count);
    }
    void trigger (const Shared& g, uint32_t count) noexcept
    {
        serial = count; age = 0;
        vel = clampf (std::pow (info.vel, std::exp2 ((g.gp[kVoice + V_VelCurve] - 0.5f) * 3)), 0.02f, 1.0f);
        const float* m = g.gp + kMod; const uint32_t ts = count * 131u + (uint32_t) info.note;
        tecOn = g.gp[kTec + T_On] > 0.5f && ! info.fromSeq; plate = 0.35f; fault.start (ts); if (tecOn) { ground.start (ts); grind.start (ts); debris.start (ts); }
        for (int e = 0; e < kNumEngines; ++e) for (int k = 0; k < 5; ++k) walk[e][k].start (ts + (uint32_t) (e * 5 + k) * 77u);
        mod.start (count * 31u + 5u, m[M_L1Retrig] > 0.5f, m[M_L2Retrig] > 0.5f, g.lfoFree[0], g.lfoFree[1]);
        std::memcpy (vp, g.gp, sizeof vp);
        src[MS_Vel] = vel; src[MS_Press] = press; src[MS_Key] = clampf (((float) info.note - 60) / 36, -1, 1);
        for (int k = 0; k < kNumMacros; ++k) src[MS_Mac1 + k] = g.gp[kMacro + k];
        const float pm = ModulationMatrix::apply (g.gp, src, vp, 0, kVoiceParams, *g.dests, *g.defs);
        EngineContext c; fillContext (c, g, pm);
        for (int e = 0; e < kNumEngines; ++e)
        {
            const float* q = vp + engineBase (e);
            const bool lane = info.fromSeq && (info.mask & (1u << e)), on = q[C_On] > 0.5f;
            if (info.fromSeq ? (lane || on) : on)
            {
                rise[e] = e == Friction || e == Resonator || q[C_Atk] < 0.0015f ? 1.0f : 0.0f;
                eng[e]->noteOn (c, info.fromSeq ? lane : q[C_Trig] > 0.5f);
                if (lastL[e] < 0) { const float lv = rise[e] > 0 ? levelGain (q[C_Level], g.expr) : 0.0f, pn = clampf (q[C_Pan] + info.pan, -1, 1); lastL[e] = lv * std::sqrt (1 - pn); lastR[e] = lv * std::sqrt (1 + pn); }
            }
            else { eng[e]->reset(); if (lastL[e] < 0) lastL[e] = lastR[e] = 0; }
        }
    }
    static float levelGain (float db, float expr) noexcept { return db <= -59.9f ? 0.0f : dbToGain (db) * (0.35f + 0.65f * expr) * expr; }
    void rupture (const Fault::Event& ev, const EngineContext& c, const float* tp) noexcept
    {
        const float power = ev.energy * (0.35f + 0.65f * vel);
        if (ev.main) ground.hit (power * c.ph.energyK, 0.6f, sr);
        debris.shatter (power * std::sqrt (c.ph.energyK), ev.pos, ev.main, tp[T_DSize], sr);
        int on[kNumEngines], n = 0; for (int e = 0; e < kNumEngines; ++e) if (vp[engineBase (e) + C_On] > 0.5f && vp[engineBase (e) + C_Fault] > 0.001f) on[n++] = e;
        if (n == 0) return;
        const int first = std::min (n - 1, (int) (ev.pos * (float) n));       // every part of the fault carries another object
        for (int k = 0; k < n; ++k) if (ev.main || k == first) { const float f = vp[engineBase (on[k]) + C_Fault]; eng[on[k]]->strike (c, power * f * f * 1.8f, (k * 5) % kTick); }
    }
    void applyDrift (float amount, float rate, float dt) noexcept
    {
        static constexpr int what[kNumEngines][5] = { { imp::Mat, imp::Pos, imp::Hard, imp::Damp, C_Pan }, { spr::Mat, spr::Disp, spr::Tens, spr::Damp, C_Pan }, { fric::Mat, fric::Pres, fric::Speed, fric::Grain, C_Pan },
                                                      { reso::Mat, reso::Harm, reso::Bright, reso::Geo, C_Pan }, { mem::Mat, mem::Pos, mem::Tens, mem::Damp, C_Pan }, { mot::Mat, mot::Size, mot::Dens, mot::Rate, C_Pan } };
        static constexpr float depth[5] = { 0.30f, 0.55f, 0.35f, 0.40f, 0.40f };
        for (int e = 0; e < kNumEngines; ++e)
        {
            if (vp[engineBase (e) + C_On] < 0.5f) continue;
            for (int k = 0; k < 5; ++k)
            {
                const float w = walk[e][k].tick (rate * (0.7f + 0.13f * (float) k + 0.07f * (float) e), 1.0f, dt); const int i = engineBase (e) + what[e][k]; const auto& d = paramTable()[(size_t) i];
                const bool tension = (e == Spring && k == 2) || (e == Membrane && k == 2); vp[i] = d.fromNorm (d.toNorm (vp[i]) + amount * w * (tension ? 0.12f : depth[k]));
            }
        }
    }
    static float pulseRate (const float* tp, const Shared& g) noexcept
    {
        return tp[T_JSync] > 0.5f ? g.bpm / 60.0f / kDivBeats[(int) tp[T_JDiv]] : std::min (40.0f, tp[T_JRate] * std::exp2 (2.0f * g.wheel));
    }
    float wobPan (int e, const float* q, float dt) noexcept { panPh[e] += q[C_LRate] * dt; panPh[e] -= std::floor (panPh[e]); return panPh[e]; }

    ImpactEngine i; SpringEngine s; FrictionEngine f; ResonatorEngine r; MembraneEngine m; MotionEngine o;
    EngineBase* eng[kNumEngines];
    InteractionMatrix matrix; ModulationMatrix mod; Fault fault; GroundBody ground; Grind grind; Debris debris; RandomGen walk[kNumEngines][5]; float plate = 0, tec[kNumTec] {}; bool tecOn = false;
    std::array<Block, kNumEngines> force;
    float vp[kVoiceParams] {}, lastL[kNumEngines] {}, lastR[kNumEngines] {}, panPh[kNumEngines] {}, rise[kNumEngines] {};
    float sr = 48000, vel = 0.8f, gliding = 60, fade = 1; bool kill = false, hasPending = false; NoteStart pending;
};
} // namespace tecton
