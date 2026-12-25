#pragma once
// Four independent lanes of 16 steps, plus the generative PatternGenerator.
#include "../Core/Parameters.h"

namespace tecton
{
enum StepField { St_On, St_Vel, St_Dur, St_Prob, St_Ratchet, St_Pitch, St_Exc, St_Offset, kStepFields };
struct StepFieldInfo { const char* name; float mn, mx, def; };
inline const StepFieldInfo& stepFieldInfo (int f)
{
    static const StepFieldInfo i[] = { { "Active", 0, 1, 0 }, { "Velocity", 0, 1, 0.8f }, { "Duration", 0.05f, 4, 0.8f }, { "Probability", 0, 1, 1 },
                                       { "Ratchet", 1, 8, 1 }, { "Pitch", -24, 24, 0 }, { "Excitation", -1, 1, 0 }, { "Timing Offset", -0.5f, 0.5f, 0 } };
    return i[f];
}
/** Pattern memory. The GUI writes, the audio thread reads; every cell is atomic, so no lock is needed. */
struct PatternData
{
    std::atomic<float> cell[kNumLanes][kNumSteps][kStepFields];
    PatternData() { clear(); }
    void clear() noexcept { for (auto& l : cell) for (auto& s : l) for (int f = 0; f < kStepFields; ++f) s[f].store (stepFieldInfo (f).def, std::memory_order_relaxed); }
    float get (int l, int s, int f) const noexcept { return cell[l][s][f].load (std::memory_order_relaxed); }
    void set (int l, int s, int f, float v) noexcept
    {
        const auto& i = stepFieldInfo (f); v = clampf (sane (v), i.mn, i.mx);
        if (f == St_On || f == St_Ratchet || f == St_Pitch) v = std::round (v);
        cell[l][s][f].store (v, std::memory_order_relaxed);
    }
};
struct StepValues { bool on = false; float vel = 0.8f, dur = 0.8f, prob = 1; int ratchet = 1; float pitch = 0, exc = 0, offset = 0; };

/** PatternGenerator: Euclidean rhythms varied by a hash. The same seed and round always give the same result. */
class PatternGenerator
{
public:
    static StepValues step (const float* gp, int lane, int step, int length, int64_t round) noexcept
    {
        const float* q = gp + kSeq; const float* ph = gp + kPhys;
        const uint32_t seed = (uint32_t) q[Q_GSeed] * 101u + (uint32_t) lane * 13u;
        const float dens = q[Q_GDens] * (1.15f - 0.22f * (float) lane), var = q[Q_GVar];
        // Every fourth round may change by "variation"; the phrase in between repeats.
        const uint32_t phrase = (uint32_t) (round / 4);
        int pulses = (int) std::lround (dens * (float) length);
        if (hash01 (seed, 1, phrase, 0) < var) pulses += hash01 (seed, 2, phrase, 0) < 0.5f ? -1 : 1;
        pulses = std::max (0, std::min (length, pulses));
        int rot = (int) (hash01 (seed, 3, 0, 0) * (float) length); if (lane == 0) rot = 0;
        if (hash01 (seed, 4, phrase, 1) < var * 0.5f) ++rot;
        const int s = (step + rot) % length;
        StepValues v;
        v.on = pulses > 0 && (s * pulses) % length < pulses;
        if (hash01 (seed, 50u + (uint32_t) step, (uint32_t) round, 2) < var * 0.18f) v.on = ! v.on;
        const float a = hash01 (seed, 100u + (uint32_t) step, phrase, 3), b = hash01 (seed, 200u + (uint32_t) step, 0, 4);
        v.vel = clampf (0.45f + 0.3f * ph[PEnergy] + (step % 4 == 0 ? 0.18f : 0.0f) + 0.3f * (a - 0.5f), 0.1f, 1);
        v.prob = q[Q_GProb];
        v.ratchet = b > 1.0f - 0.18f * var - 0.12f * ph[PElas] ? 2 + (int) (a * 3) : 1;      // springy objects bounce
        static constexpr int scale[] = { 0, 0, 7, 12, 3, 5, 10, -5 };
        v.pitch = (float) scale[(int) (b * (2.0f + 5.99f * var))];
        v.exc = (a - 0.5f) * 2 * var; v.dur = lerp (1.2f, 0.4f, ph[PDamp]);
        v.offset = (b - 0.5f) * 0.12f * ph[PInst];
        return v;
    }
};

struct SeqEvent { double beat; int lane; float vel, pitch, exc, durBeats; };

class StepSequencer
{
public:
    void reset() noexcept { for (auto& l : lanes) l = {}; count = 0; beat = 0; running = false; rng.seed (4711); }
    /** Advances by one tick and calls play(event) for all events that are due. */
    template <class Play>
    void tick (const float* gp, const PatternData& pat, bool run, bool useHostPos, double hostBeat, double beatsPerTick, Play&& play) noexcept
    {
        if (! run) { if (running) { count = 0; running = false; for (auto& a : playing) a.store (-1, std::memory_order_relaxed); } return; }
        if (! running) { running = true; beat = useHostPos ? hostBeat : 0; restart (gp); }
        else if (useHostPos && std::fabs (hostBeat - beat) > 0.05) { beat = hostBeat; count = 0; restart (gp); }   // the host jumped or looped
        else if (useHostPos) beat = hostBeat;
        for (int l = 0; l < kNumLanes; ++l)
        {
            const float* q = gp + kLane + l * kLaneFields;
            auto& s = lanes[l];
            const double len = kDivBeats[(int) q[L_Div]];
            if (s.div != (int) q[L_Div]) { s.div = (int) q[L_Div]; s.next = (int64_t) std::ceil (beat / len - 1.0e-6); }
            // Steps are planned half a step ahead, so that a negative timing offset is possible.
            for (int guard = 0; guard < 4 && beat >= ((double) s.next - 0.5) * len; ++guard) { if (q[L_On] > 0.5f) plan (gp, pat, l, s.next, len); ++s.next; }
            const int64_t now = (int64_t) std::floor (beat / len);
            playing[l].store (q[L_On] > 0.5f ? stepIndex (q, now, l) : -1, std::memory_order_relaxed);
        }
        for (int i = 0; i < count;)
        {
            if (queue[i].beat <= beat + beatsPerTick * 0.5) { const auto e = queue[i]; queue[i] = queue[--count]; play (e); }
            else ++i;
        }
        beat += beatsPerTick;
    }
    std::atomic<int> playing[kNumLanes] { -1, -1, -1, -1 };

private:
    struct LaneState { int64_t next = 0; int div = -1; };
    void restart (const float* gp) noexcept
    {
        for (int l = 0; l < kNumLanes; ++l) { const int d = (int) gp[kLane + l * kLaneFields + L_Div]; lanes[l].div = d; lanes[l].next = (int64_t) std::ceil (beat / kDivBeats[d] - 1.0e-6); }
    }
    static int64_t mod (int64_t a, int64_t b) noexcept { const int64_t r = a % b; return r < 0 ? r + b : r; }
    int stepIndex (const float* q, int64_t k, int lane) const noexcept
    {
        const int len = (int) q[L_Len];
        switch ((int) q[L_Dir])
        {
            case 1: return len - 1 - (int) mod (k, len);
            case 2: { if (len < 2) return 0; const int p = (int) mod (k, 2 * len - 2); return p < len ? p : 2 * len - 2 - p; }
            case 3: return (int) (hash01 ((uint32_t) k, (uint32_t) lane, 77, 1) * (float) len);
            default: return (int) mod (k, len);
        }
    }
    void plan (const float* gp, const PatternData& pat, int lane, int64_t k, double len) noexcept
    {
        const float* q = gp + kSeq; const float* lq = gp + kLane + lane * kLaneFields;
        const int idx = stepIndex (lq, k, lane), length = (int) lq[L_Len];
        StepValues v;
        if (q[Q_Gen] > 0.5f) v = PatternGenerator::step (gp, lane, idx, length, (int64_t) std::floor ((double) k / length));
        else
        {
            v.on = pat.get (lane, idx, St_On) > 0.5f; v.vel = pat.get (lane, idx, St_Vel); v.dur = pat.get (lane, idx, St_Dur); v.prob = pat.get (lane, idx, St_Prob);
            v.ratchet = (int) pat.get (lane, idx, St_Ratchet); v.pitch = pat.get (lane, idx, St_Pitch); v.exc = pat.get (lane, idx, St_Exc); v.offset = pat.get (lane, idx, St_Offset);
        }
        if (! v.on) return;
        const uint32_t kk = (uint32_t) k;
        if (hash01 (kk, (uint32_t) lane, 5, 9) >= v.prob) return;            // repeatable, not a free-running generator
        const float hum = q[Q_Human];
        double at = (double) k + (mod (k, 2) ? q[Q_Swing] * 0.5 : 0.0) + v.offset + hum * 0.12 * (hash01 (kk, (uint32_t) lane, 6, 9) - 0.5);
        const float vel = clampf (v.vel * (1 + hum * 0.5f * (hash01 (kk, (uint32_t) lane, 7, 9) - 0.5f)), 0.02f, 1);
        const int n = std::max (1, std::min (8, v.ratchet));
        for (int i = 0; i < n && count < (int) queue.size(); ++i)
            queue[(size_t) count++] = { (at + (double) i / n) * len, lane, vel * (1 - 0.07f * (float) i), v.pitch + lq[L_Root], v.exc, (float) (v.dur * len / n) };
    }
    LaneState lanes[kNumLanes]; std::array<SeqEvent, 96> queue {}; int count = 0; double beat = 0; bool running = false; Rng rng;
};
} // namespace tecton
