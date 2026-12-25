#pragma once
// TECTONICS: the slow, heavy process underneath the six engines.
//   Fault      a row of blocks dragged by a moving plate (Burridge-Knopoff / Olami-Feder-Christensen model).
//              Stress builds, a block slips, loads its neighbours, and the rupture runs along the fault.
//              Small slips are frequent, large ones rare: the event statistics of real earthquakes.
//   Ground     a huge low body (modes from about 27 Hz) shaken by the slip.
//   Structure  a shared network of long resonant paths, a hull or cavern, whose pitch follows the strain.
//   Weight     low-end enhancement and glue on the master.
#include <vector>
#include "../Effects/Effects.h"
#include "Excitation.h"
#include "ModalObject.h"

namespace tecton
{
class Fault
{
public:
    static constexpr int N = 64;
    struct Event { float energy = 0, pos = 0; bool main = false; };
    std::array<Event, 2> events {}; int numEvents = 0;
    float slip = 0, stress = 0.5f, rupture = 0, jerk = 0, fall = 0;     // jerk: 0..1 force of the present jerk; fall: progress of the train

    void start (uint32_t seed) noexcept
    {
        rng.seed (seed); numEvents = 0; slip = rupture = 0; moment = size = 0; gap = 0; quiet = 1000; big = false;
        jerk = fall = swell = 0; jAge = 9; last = false; train = 0; locked = true; charge = 0.45f; limit = 0.9f + 0.3f * rng.uni(); burst = 0; mood = 1;
        for (int i = 0; i < N; ++i) { weak[i] = rng.uni() < 0.14f; th[i] = 0.8f + 0.4f * rng.uni(); s[i] = th[i] * (0.35f + 0.62f * rng.uni()); }
        stress = 0.5f;
    }
    /** load: stress per second. alpha: share handed to the neighbours (1 = nothing is lost). */
    void tick (float load, float alpha, float rough, float judder, float jrate, float dt, bool endless = false, int character = 0) noexcept
    {
        numEvents = 0; float m = 0, where = 0;
        // Seismic cycle. Locked: only weak spots creak while the charge grows. Then the whole fault lets go for a while.
        mood += (0.35f + 1.5f * rng.uni() - mood) * std::min (1.0f, dt * 0.35f); load *= mood;
        bool release = false;
        if (locked) { charge += load * 1.9f * dt; if (charge >= limit) { locked = false; release = true; burst = 0.7f + 2.6f * rng.uni(); if (judder > 0.01f) { { const float u = rng.uni(); const bool more = rng.uni() < 0.25f; burst = character > 0 ? 1.0f + 1.3f * u + (more ? 1.2f : 0.0f) : std::min (16.0f, (8.0f + 9.0f * u + (more ? 8.0f : 0.0f)) / jrate); } train = burst; jWait = 0; jAge = 9; last = rng.uni() < 0.85f; } } }
        else { charge *= 1.0f - std::min (1.0f, dt * 1.6f); if (! (endless && judder > 0.01f)) burst -= dt; else { swell += dt * 0.055f; swell -= std::floor (swell); burst = train * (0.62f + 0.33f * std::cos (kTwoPi * swell)); } if (burst <= 0) { locked = true; limit = 0.75f + 0.5f * rng.uni(); charge = std::max (charge, 0.08f); } } float add[N] {};
        for (int i = 0; i < N; ++i)
        {
            s[i] += load * dt * (0.6f + 0.8f * hash01 ((uint32_t) i, 7, 7, 7));
            const float hold = locked && ! weak[i] ? 1.0f + 1.6f * limit : 1.0f;
            if (s[i] >= th[i] * hold && (locked || judder < 0.99f || weak[i]))
            {
                const float rest = 0.12f * rng.uni(), drop = s[i] - rest; s[i] = rest;
                th[i] = 1.0f + rough * 0.75f * rng.bi();                                  // the new contact is not the old one
                if (i > 0) add[i - 1] += 0.5f * alpha * drop; if (i < N - 1) add[i + 1] += 0.5f * alpha * drop;
                m += drop; where += drop * (float) i;
            }
        }
        for (int i = 0; i < N; ++i) { s[i] += add[i]; if (locked) s[i] = std::min (s[i], 2.4f * th[i]); }
        stress += (0.12f + 0.88f * std::min (1.0f, charge / limit) - stress) * std::min (1.0f, dt * (locked ? 6.0f : 3.0f));
        if (m > 0) { size += m; moment += m; pos = where / (m * (float) N); quiet = 0; } else if (++quiet > 6) { size = 0; big = false; }
        const float want = std::min (1.6f, m * 0.45f * (1.0f - 0.85f * judder)); slip += (want - slip) * std::min (1.0f, dt * (want > slip ? 160.0f : 7.0f));
        rupture += (std::min (1.0f, size / 16.0f) - rupture) * std::min (1.0f, dt * (size > 0 ? 60.0f : 1.2f));
        gap -= dt;
        if (locked && moment > 0) moment *= 1.0f - 0.6f * judder;
        if (moment > 0 && gap <= 0 && (locked || judder < 0.5f)) { events[(size_t) numEvents++] = { std::min (1.3f, 0.22f * std::sqrt (moment) + 0.05f * size), pos, false }; moment = 0; gap = 0.004f + 0.05f * rng.uni() * rng.uni(); }
        if (judder > 0.01f) { jerks (judder, jrate, dt, character); if (! locked) return; }
        if (release) { events[0] = { 1.3f, 0.3f + 0.4f * rng.uni(), true }; numEvents = 1; slip = 1.4f; rupture = 1; big = true; next = 14; }
        else if (! big && size > 9.0f) { big = true; events[(size_t) numEvents++] = { 1.0f, pos, true }; }
        else if (big && size > next) { events[(size_t) std::min (numEvents, 1)] = { 0.8f, pos, true }; numEvents = std::min (2, numEvents + 1); next = size * 1.9f; }
        if (! big) next = 20.0f;
    }
private:
    /** Macroscopic stick-slip. The intervals tighten a little towards the middle, no two are equal, the force swells and dies away. */
    void jerks (float amount, float rate, float dt, int character) noexcept
    {
        jAge += dt; const float width = character > 0 ? 0.095f * std::pow (7.4f / rate, 0.6f) : 0.125f * std::pow (7.4f / rate, 0.75f);
        if (! locked && train > 0)
        {
            fall = 1.0f - std::max (0.0f, burst) / train; jWait -= dt;
            if (jWait <= 0 && burst > 0.05f)
            {
                const float arc = std::sin (kPi * clampf (0.18f + 0.72f * fall, 0, 1)); jForce = amount * (0.5f + 0.5f * arc) * (0.8f + 0.2f * rng.uni()); jAge = 0;
                jWait = (1.0f - 0.10f * arc + 0.10f * rng.bi()) / rate + (rng.uni() < 0.06f ? 0.6f / rate : 0.0f);
                numEvents = 1; events[0] = { 0.75f * jForce, 0.2f + 0.6f * rng.uni(), true }; endWait = (3.2f + 1.2f * rng.uni()) / rate;
            }
        }
        else if (last && locked) { endWait -= dt; if (endWait <= 0) { last = false; jForce = 0.8f * amount; jAge = 0; numEvents = 1; events[0] = { 1.0f * amount, 0.5f, true }; } }
        const float ph = jAge / width; jerk = ph < 1 ? jForce * 0.5f * (1 - std::cos (kTwoPi * std::pow (ph, character > 0 ? 0.5f : 0.72f))) : 0.0f;      // fast bite, slower let-go
        slip = std::max (slip * (1 - std::min (1.0f, dt * 22.0f * amount)), jerk * 1.3f); rupture = std::max (rupture, jerk);
    }
    float swell = 0, jWait = 0, jAge = 9, jForce = 0, endWait = 0, train = 0; bool last = false;
    float s[N] {}, th[N] {}, moment = 0, size = 0, gap = 0, pos = 0.5f, next = 20; int quiet = 0; bool big = false, locked = true, weak[N] {}; float charge = 0, limit = 1, burst = 0, mood = 1; Rng rng;
};

/** The voice of a jerk: crushed rock forced through a narrow gap. Rough pulses and noise, strongest between 100 and 500 Hz,
    falling in pitch as the plate comes to rest, with the same movement an octave below for the mass. */
class Grind
{
public:
    void start (uint32_t seed) noexcept { rng.seed (seed + 5); for (auto& b : f) for (auto& q : b) q.reset(); env = ph = ph2 = 0; per = 1; lp[0] = lp[1] = 0; level = 0; }
    void render (int character, float jerk, float fall, float tone, float noteHz, float gain, float sr, float* L, float* R) noexcept
    {
        if (jerk < 1.0e-5f && env < 1.0e-5f) { level *= 0.95f; return; }
        float hz = noteHz; while (hz > 98.0f) hz *= 0.5f; while (hz < 49.0f) hz *= 2.0f; 
        // What the three characters are made of: pulse level, noise, noise inside the pulse, unevenness, sub, three bands, opening.
        struct Recipe { float pulse, noise, puffNoise, spread, dip, sub, b0, b1, b2, cut, cutJerk, f1, f2, top, drop; };
        const float open = std::exp2 (1.5f * (tone - 0.5f)), nz = lerp (0.35f, 1.9f, tone), lpHz = lerp (260.0f, 1100.0f, tone);
        const Recipe q = character == 1 ? Recipe { 0.60f, 1.1f, 1.1f, 0.20f, 0.2f, 0.42f, 0.40f, 8.5f, 7.0f, 600, 700, 285, 520, 1.55f, 0.9f }
                       : character == 2 ? Recipe { 0.45f, 1.0f, 3.4f, 0.44f, 0.4f, 0.15f, 0.40f, 6.5f, 7.0f, 900, 1300, 285, 520, 1.55f, 0.9f }
                       : Recipe { 1.1f, nz, nz, 0.20f, 0.2f, lerp (0.50f, 0.25f, tone), 1.1f, lerp (4.5f, 8.0f, tone), lerp (3.0f, 8.0f, tone), lpHz, lpHz, 230.0f * open, 430.0f * open, lerp (1.55f, 1.7f, tone), 0.7f };
        hz *= q.top * std::exp2 (-q.drop * fall);
        for (int c = 0; c < 2; ++c) { const float d = c ? 1.06f : 0.95f; f[c][0].set (hz * 1.25f * d, 0.9, sr); f[c][1].set (q.f1 * d * (1.0f - 0.25f * fall), 0.9, sr); f[c][2].set (q.f2 * d * (1.0f - 0.2f * fall), 1.1, sr); }
        const float step = (jerk - env) / kTick, k = std::sqrt (sr / 48000.0f), a = 1 - std::exp (-kTwoPi * (q.cut + q.cutJerk * jerk) / sr); float pk = 0;
        for (int i = 0; i < kTick; ++i)
        {
            env += step; ph += hz * per / sr; if (ph >= 1) { ph -= 1; per = 1.0f - 0.5f * q.spread + q.spread * rng.uni(); amp = 1.0f - q.dip + q.dip * rng.uni(); } ph2 += 0.5f * hz / sr; if (ph2 >= 1) ph2 -= 1;
            const float puff = amp * (ph < 0.55f ? std::sin (kPi * ph / 0.55f) : 0.0f), sub = std::sin (kTwoPi * ph2), n0 = rng.bi() * k, n1 = rng.bi() * k; float o[2];
            for (int c = 0; c < 2; ++c)
            {
                const float x = (puff - 0.35f) * q.pulse + (q.noise + q.puffNoise * puff) * (c ? 0.88f * n0 + 0.47f * n1 : 0.88f * n0 - 0.47f * n1);
                lp[c] += a * (x - lp[c]); o[c] = (q.b0 * f[c][0].bandpass (lp[c]) + q.b1 * f[c][1].bandpass (lp[c]) + q.b2 * f[c][2].bandpass (lp[c]) + q.sub * sub) * env;
            }
            L[i] += o[0] * gain; R[i] += o[1] * gain; pk = std::max (pk, std::fabs (o[0]));
        }
        level = std::max (pk, level * 0.95f);
    }
    float level = 0;
private: Rng rng; Svf f[2][3]; float env = 0, ph = 0, ph2 = 0, per = 1, amp = 1, lp[2] {};
};

class GroundBody
{
public:
    static const ModeSet& modes()
    {
        static const ModeSet m = [] { ModeSet s; float r = 1; for (int i = 0; i < 32; ++i) { s.add (r, std::pow (r, -0.35f) * (i == 1 ? 0.6f : 1.0f), std::pow (r, 0.45f), i & 1 ? Shape::Shell : Shape::Rect, (float) (1 + i % 5), (float) (1 + i % 3)); r *= i == 0 ? 1.006f : 1.045f + 0.11f * hash01 ((uint32_t) i, 3, 9, 2); } return s; }();
        return m;
    }
    void start (uint32_t seed) noexcept { body.setModel (modes(), 401); body.setPosition (0.4f, 0.5f, materialAt (1.5f), 0.2f); for (auto& p : pulse) { p.reset(); p.seed (seed); } rng.seed (seed + 9); brown = 0; shk = 0; level = 0; hop = 0; }
    void hit (float e, float weight, float sr) noexcept
    {
        body.setPosition (0.25f + 0.4f * rng.uni(), 0.45f, materialAt (1.5f), 0.3f);
        // The blow of a mass of rock: a long push with a rough front.
        pulse[(size_t) hop].trigger (e * 1.5f, lerp (0.009f, 0.022f, weight), 0.0f, 0.12f, sr); hop ^= 1;
    }
    void render (float noteHz, float t60, float slip, float stress, float gain, float sr, float* L, float* R) noexcept
    {
        float hz = noteHz; while (hz > 54.0f) hz *= 0.5f; while (hz < 27.0f) hz *= 2.0f;
        body.update (hz, t60, materialAt (1.5f), 0.35f, 0, 0.5f, 0.35f, sr);
        const float loss = body.fundamentalLoss(), shake = (slip * 1.5f + 0.10f * stress * stress * stress) * std::pow (loss, 0.62f) * 9.0f;
        const float a = 1.0f - std::exp (-kTwoPi * (70.0f + 420.0f * std::min (1.0f, slip)) / sr), k = std::sqrt (sr / 48000.0f); float pk = 0;
        for (int i = 0; i < kTick; ++i)
        {
            brown += a * (rng.bi() * k - brown); const float x = pulse[0].next() + pulse[1].next() + brown * shk, g[4] = { x, x, 0.8f * x, 0.6f * x };
            shk += (shake - shk) * 0.004f; float l, r; const float m = body.step (g, l, r);
            const float mid = 1.25f * m, sd = 0.3f * (l - r);          // clean: the overtones are added once, in MasterWeight
            L[i] += (mid + sd) * gain; R[i] += (mid - sd) * gain; pk = std::max (pk, std::fabs (m));
        }
        level = std::max (pk, level * 0.95f);
    }
    float level = 0;
private: ModalObject body; ContactPulse pulse[2]; Rng rng; float brown = 0, shk = 0; int hop = 0;
};

/** Fracture: every slip breaks off fragments. Each fragment is a short, strongly damped body of its own,
    and between them the crushed material grinds with the speed of the slip. */
class Debris
{
public:
    void start (uint32_t seed) noexcept { rng.seed (seed + 77); for (auto& f : frag) f = {}; crush = 0; for (auto& b : band) b.reset(); level = 0; next = 0; }
    void shatter (float power, float pos, bool main, float size, float sr) noexcept
    {
        const int n = main ? 9 : rng.uni() < 0.45f ? 1 + (int) (rng.uni() * 2.5f) : 0;      // few and large rather than a constant crackle
        for (int k = 0; k < n; ++k)
        {
            int tries = 0; while (tries < kMax && frag[(size_t) next].on) { next = (next + 1) % kMax; ++tries; } if (tries == kMax) return;      // a sounding fragment is never cut off
            auto& f = frag[(size_t) next];
            const float big = 0.12f + 0.88f * rng.uni() * std::sqrt (rng.uni()), hz = lerp (5200.0f, 420.0f, size) * std::exp2 (-3.2f * big + 1.1f * rng.uni()), t = lerp (0.010f, 0.16f, big) * lerp (0.6f, 1.6f, size);
            const float w = kTwoPi * std::min (hz, 0.4f * sr) / sr, r = std::exp (-6.91f / (t * sr)); f.c = r * std::cos (w); f.s = r * std::sin (w); f.re = f.im = 0;
            f.wait = (int) (sr * (main ? 0.35f : 0.06f) * rng.uni() * rng.uni()); f.len = (int) (sr * lerp (0.0006f, 0.005f, big)); f.amp = power * lerp (0.25f, 1.0f, big) * (0.3f + 0.7f * rng.uni()) * std::sqrt (1.0f - r) * 2.6f;
            const float pan = clampf (pos * 1.6f - 0.8f + 0.5f * rng.bi(), -1, 1); f.l = std::sqrt (0.5f * (1 - pan)); f.r = std::sqrt (0.5f * (1 + pan)); f.on = true;
        }
    }
    void render (float slip, float gain, float size, float sr, float* L, float* R) noexcept
    {
        const float hz = lerp (2600.0f, 380.0f, size) * (0.6f + 1.2f * std::min (slip, 1.2f)); band[0].set (hz, 0.8, sr); band[1].set (hz * 1.37f, 0.8, sr);
        const float target = slip * slip * 0.9f, k = std::sqrt (sr / 48000.0f), density = (40.0f + 900.0f * slip) / sr; float pk = 0;
        for (int i = 0; i < kTick; ++i)
        {
            crush += (target - crush) * 0.002f; float l = 0, r = 0;
            if (crush > 1.0e-4f) { const float g = rng.uni() < density ? rng.bi() * 3.2f : 0.5f * rng.bi(); l = band[0].bandpass (g * k) * crush; r = band[1].bandpass ((0.5f * g + (rng.uni() < density ? rng.bi() * 2.2f : 0.25f * rng.bi())) * k) * crush; }
            for (auto& f : frag)
            {
                if (! f.on) continue; if (f.wait > 0) { --f.wait; continue; }
                const float x = f.len > 0 ? (--f.len, f.amp * rng.bi()) : 0.0f, a = f.c * f.re - f.s * f.im + x; f.im = f.s * f.re + f.c * f.im; f.re = a; l += a * f.l; r += a * f.r;
                if (f.len <= 0 && std::fabs (f.re) + std::fabs (f.im) < 1.0e-5f) f.on = false;
            }
            l = 1.4f * l; r = 1.4f * r; L[i] += l * gain; R[i] += r * gain; pk = std::max (pk, std::fabs (l) + std::fabs (r));
        }
        level = std::max (pk, level * 0.95f);
    }
    float level = 0;
private:
    static constexpr int kMax = 28; struct Fragment { float re = 0, im = 0, c = 0, s = 0, amp = 0, l = 0, r = 0; int wait = 0, len = 0; bool on = false; };
    std::array<Fragment, kMax> frag {}; int next = 0; float crush = 0; Svf band[2]; Rng rng;
};

class GiantStructure
{
    static constexpr int K = 12;
public:
    void prepare (float s)
    {
        sr = s; static constexpr float ms[K] = { 9.7f, 13.1f, 17.9f, 22.3f, 28.7f, 34.1f, 41.9f, 49.3f, 57.7f, 66.1f, 77.3f, 89.9f };
        for (int i = 0; i < K; ++i) { base[i] = ms[i] * 0.001f * s; line[i].prepare ((int) (base[i] * 2.6f) + 64); apl[i] = std::max (3, (int) (s * 0.001f * (1.13f + 0.71f * (float) i))); ap[i].prepare (apl[i] + 8); } reset();
    }
    void reset() noexcept { for (int i = 0; i < K; ++i) { line[i].clear(); ap[i].clear(); lo[i] = hi[i] = 0; } size = -1; lastK = 0; strain = 0; amt = 0; idle = 1 << 20; ph = 0; }
    /** Adds the structure to L and R. strainSemis bends all paths together: the groan of a loaded hull. */
    void process (float amount, float sz, float t60, float tone, float strainSemis, float* L, float* R, int n) noexcept
    {
        float pk = 0; for (int s = 0; s < n; ++s) pk = std::max (pk, std::max (std::fabs (L[s]), std::fabs (R[s])));
        idle = pk > 1.0e-5f ? 0 : idle + n; if (amount < 0.001f && amt < 0.001f) return; if (idle > (int) ((t60 + 1) * sr)) { amt = amount; return; }
        const float dt = (float) n / sr, want = std::exp2 ((sz - 0.5f) * 2.4f); if (size < 0) size = want; size += (want - size) * std::min (1.0f, dt * 2.0f);
        const float s0 = strain; strain += (strainSemis - strain) * std::min (1.0f, dt * 5.0f);
        const float k0 = lastK > 0 ? lastK : size * std::exp2 (-s0 / 12), k1 = size * std::exp2 (-strain / 12), a = 1 - std::exp (-kTwoPi * 900.0f * std::exp2 (3.4f * tone) / sr), h = 1 - std::exp (-kTwoPi * 28.0f / sr), da = (amount - amt) / (float) n;
        lastK = k1; float g[K]; for (int i = 0; i < K; ++i) g[i] = std::pow (10.0f, -3 * base[i] * size / (sr * t60));
        for (int s = 0; s < n; ++s)
        {
            amt += da; ph += 0.11f / sr; if (ph >= 1) ph -= 1; const float k = lerp (k0, k1, (float) s / (float) n); float y[K], sum = 0;
            const float wob = std::sin (kTwoPi * ph) * 0.0011f;
            for (int i = 0; i < K; ++i)
            {
                float v = line[i].read (base[i] * k * (1 + (i & 1 ? wob : -wob)));
                lo[i] += a * (v - lo[i]); hi[i] += h * (lo[i] - hi[i]); v = (lo[i] - hi[i]) * g[i];
                y[i] = ap[i].allpass (v, apl[i], 0.55f); sum += y[i];
            }
            sum *= 2.0f / (float) K;
            for (int i = 0; i < K; ++i) line[i].push (satTanh (sane (y[i] - sum + (i & 1 ? R[s] : L[s]) * (i & 2 ? -0.42f : 0.42f)) * 0.25f) * 4.0f);      // yields only under extreme load: bounded
            float l = 0, r = 0; for (int i = 0; i < K; ++i) { const float q = i % 3 == 0 ? -y[i] : y[i]; if (i & 1) { r += q; l += 0.25f * q; } else { l += q; r -= 0.25f * q; } }
            L[s] = L[s] * (1 - 0.45f * amt) + l * amt * 0.62f; R[s] = R[s] * (1 - 0.45f * amt) + r * amt * 0.62f;
        }
    }
private: float sr = 48000, base[K] {}, lo[K] {}, hi[K] {}, size = -1, lastK = 0, strain = 0, amt = 0, ph = 0; int apl[K] {}, idle = 1 << 20; DelayBuf line[K], ap[K];
};

class MasterWeight
{
public:
    void prepare (float s) noexcept { sr = s; reset(); }
    void reset() noexcept { for (auto& c : lp) for (auto& f : c) f.reset(); for (auto& f : tone) f.reset(); env = lowEnv = 0; gain = 1; }
    void process (float weight, float density, float* L, float* R, int n) noexcept
    {
        if (weight < 0.001f && density < 0.001f) return;
        for (auto& c : lp) for (auto& f : c) f.setCutoff (125, sr); for (auto& f : tone) f.setCutoff (420, sr);
        const float lowG = dbToGain (4.0f * weight), thr = lerp (0.5f, 0.12f, density), ratio = 1 - 1 / lerp (1.0f, 3.0f, density);
        const float at = 1 - std::exp (-1 / (0.07f * sr)), re = 1 - std::exp (-1 / (0.45f * sr)), mk = std::pow (0.5f / thr, 0.55f * ratio);
        for (int s = 0; s < n; ++s)
        {
            const float l0 = lp[0][1].lp (lp[0][0].lp (L[s])), r0 = lp[1][1].lp (lp[1][0].lp (R[s])), hl = L[s] - l0, hr = R[s] - r0;
            const float low = 0.5f * (l0 + r0) * lowG;                                                         // one solid centre
            // Overtones in constant proportion to the low end, whatever its level: audible on small speakers, never overloaded.
            lowEnv += (low * low - lowEnv) * at; const float over = tone[0].lp (low * std::fabs (low) / (std::sqrt (lowEnv) * 1.6f + 0.02f)) * 0.45f * weight;
            float l = lerp (l0, low, std::min (1.0f, weight * 4)) + hl + over, r = lerp (r0, low, std::min (1.0f, weight * 4)) + hr + over;
            const float x = std::max (std::fabs (l), std::fabs (r)); const float x2 = x * x; env += (x2 - env) * (x2 > env ? at : re); const float lv = std::sqrt (env) * 1.4f;
            const float want = lv > thr ? std::pow (lv / thr, -ratio) : 1.0f; gain += (want - gain) * 0.004f;
            L[s] = l * gain * mk; R[s] = r * gain * mk;
        }
    }
private: float sr = 48000, env = 0, lowEnv = 0, gain = 1; OnePole lp[2][2], tone[2];
};
} // namespace tecton
