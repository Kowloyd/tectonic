#pragma once
// The six master effects. All buffers are allocated in prepare().
#include <vector>
#include "../Core/Parameters.h"

namespace tecton
{
struct DelayBuf
{
    std::vector<float> b; int w = 0, mask = 0;
    void prepare (int n) { int s = 16; while (s < n + 8) s *= 2; b.assign ((size_t) s, 0.0f); mask = s - 1; w = 0; }
    void clear() noexcept { std::fill (b.begin(), b.end(), 0.0f); }
    inline void push (float x) noexcept { w = (w + 1) & mask; b[(size_t) w] = x; }
    inline float at (int d) const noexcept { return b[(size_t) ((w - d) & mask)]; }
    inline float read (float d) const noexcept { d = clampf (d, 0.0f, (float) mask - 2.0f); const int i = (int) d; const float f = d - (float) i; return lerp (at (i), at (i + 1), f); }
    /** Schroeder all-pass of d samples. */
    inline float allpass (float x, int d, float g) noexcept { const float z = at (d - 1); const float v = x - g * z; push (v); return z + g * v; }
};

/** The mounting of an object: a short, dense network with hundreds of fixed resonances, different on the left and right.
    Fixed resonances are what separates an object in a room from a row of pure partials. */
class BodyResonator
{
public:
    void prepare (float s, int engine)
    {
        sr = s; static constexpr float ms[8] = { 1.31f, 1.97f, 2.83f, 3.71f, 4.93f, 6.47f, 8.33f, 10.61f };
        for (int i = 0; i < 8; ++i) { base[i] = ms[i] * (1.0f + 0.023f * (float) ((engine * 5 + i * 3) % 7)) * 0.001f * s; line[i].prepare ((int) (base[i] * 2.6f) + 16); } reset();
    }
    void reset() noexcept { for (int i = 0; i < 8; ++i) { line[i].clear(); lp[i] = 0; } hpL.reset(); hpR.reset(); size = -1; amt = 0; idle = 1 << 20; }
    /** Adds the body to L and R. Sleeps when nothing vibrates. */
    void process (float amount, float sz, float material, float* L, float* R, int n) noexcept
    {
        float pk = 0; for (int s = 0; s < n; ++s) pk = std::max (pk, std::max (std::fabs (L[s]), std::fabs (R[s])));
        idle = pk > 1.0e-5f ? 0 : idle + n; if (idle > (int) (1.2f * sr) || amount < 0.001f) { amt = amount; return; }
        const float want = std::exp2 ((sz - 0.5f) * 2.4f); if (size < 0) size = want; size += (want - size) * 0.05f;
        const float hard = 1.0f - clamp01 (material / 6.0f), t60 = lerp (0.09f, 0.42f, sz) * lerp (0.55f, 1.25f, hard), a = 1 - std::exp (-kTwoPi * lerp (2600.0f, 9500.0f, hard) / sr);
        float g[8]; for (int i = 0; i < 8; ++i) g[i] = std::pow (10.0f, -3 * base[i] * size / (sr * t60));
        hpL.setCutoff (110, sr); hpR.setCutoff (110, sr); const float da = (amount - amt) / (float) n;
        for (int s = 0; s < n; ++s)
        {
            amt += da; float y[8], sum = 0;
            for (int i = 0; i < 8; ++i) { const float v = line[i].read (base[i] * size); lp[i] += a * (v - lp[i]); y[i] = lp[i] * g[i]; sum += y[i]; }
            sum *= 0.25f; const float l = hpL.hp (L[s]), r = hpR.hp (R[s]);
            for (int i = 0; i < 8; ++i) line[i].push (sane (y[i] - sum + (i & 1 ? r : l) * (i & 2 ? -0.5f : 0.5f)));
            const float wl = y[0] - y[3] + y[4] - y[7] + 0.4f * (y[1] - y[6]), wr = y[1] - y[2] + y[5] - y[6] + 0.4f * (y[3] - y[4]);
            L[s] = L[s] * (1.0f - 0.35f * amt) + wl * amt * 1.1f; R[s] = R[s] * (1.0f - 0.35f * amt) + wr * amt * 1.1f;
        }
    }
private: float sr = 48000, base[8] {}, lp[8] {}, size = -1, amt = 0; int idle = 1 << 20; DelayBuf line[8]; OnePole hpL, hpR;
};

/** 1. RESONANCE REVERB: eight-line feedback delay network with a Householder matrix. */
class ResonanceReverb
{
public:
    void prepare (float s)
    {
        sr = s; const float k = s / 48000.0f;
        static constexpr float len[8] = { 1433, 1777, 2039, 2357, 2683, 3011, 3413, 3851 };
        for (int i = 0; i < 8; ++i) { base[i] = len[i] * k; line[i].prepare ((int) (base[i] * 2.0f) + 64); }
        static constexpr float ap[4] = { 223, 337, 521, 797 };
        for (int i = 0; i < 8; ++i) { apLen[i] = std::max (2, (int) (ap[i & 3] * k * (i < 4 ? 1.0f : 1.07f))); diff[i].prepare (apLen[i] + 4); }
        static constexpr float ml[8] = { 97, 131, 173, 211, 269, 313, 367, 431 };
        for (int i = 0; i < 8; ++i) { metalLen[i] = std::max (2, (int) (ml[i] * k)); metal[i].prepare (metalLen[i] + 4); }
        for (auto& e : early) e.prepare ((int) (0.12f * s)); reset();
    }
    void reset() noexcept { for (int c = 0; c < 2; ++c) { early[c].clear(); cut[c].reset(); } for (int i = 0; i < 8; ++i) { line[i].clear(); diff[i].clear(); metal[i].clear(); lp[i] = 0; } size = 0.5f; gIn = 1; }
    void process (const float* p, const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const int type = (int) p[X_RevType]; const bool freeze = p[X_RevFreeze] > 0.5f;
        const float sizeT[] = { 0.42f, 1.0f, 1.35f, 1.7f }; const float dt = (float) n / sr;
        size += (sizeT[type] - size) * std::min (1.0f, dt * 4);
        float t = p[X_RevDecay] * (type == 2 ? 1.6f : 1.0f); if (type == 3) t = std::max (t * 8, 30.0f);
        const float damp = freeze ? 0.0f : p[X_RevDamp] * (type == 2 ? 0.45f : type == 3 ? 0.35f : 1.0f);
        const float a = 1 - std::exp (-kTwoPi * lerp (17000.0f, 1400.0f, std::sqrt (damp)) / sr) ;
        float g[8]; for (int i = 0; i < 8; ++i) g[i] = freeze ? 0.99999f : std::pow (10.0f, -3 * base[i] * size / (sr * t));
        cut[0].setCutoff (140, sr); cut[1].setCutoff (140, sr);
        static constexpr float tap[6] = { 7.1f, 11.3f, 17.9f, 23.7f, 31.1f, 41.9f }, tapG[6] = { 0.62f, -0.5f, 0.44f, 0.36f, -0.3f, 0.24f };
        const float inT = freeze ? 0.0f : 1.0f, wid = p[X_RevWidth], apG = type == 2 ? 0.0f : 0.62f, mg = type == 2 ? 0.78f : type == 3 ? 0.35f : 0.0f;
        for (int s = 0; s < n; ++s)
        {
            gIn += (inT - gIn) * 0.002f;
            float x[2] = { cut[0].hp (inL[s]) * gIn, cut[1].hp (inR[s]) * gIn };
            early[0].push (x[0]); early[1].push (x[1]); float er[2] = { 0, 0 };         // first reflections: walls, floor, ceiling
            for (int k = 0; k < 6; ++k) { const float d = tap[k] * size * 0.001f * sr; er[0] += tapG[k] * early[k & 1].read (d); er[1] += tapG[k] * early[1 - (k & 1)].read (d * 1.13f); }
            for (int c = 0; c < 2; ++c) x[c] = 0.75f * early[c].read (0.022f * size * sr) + 0.25f * er[c];
            for (int c = 0; c < 2; ++c) for (int j = 0; j < 4; ++j) { auto& d = diff[c * 4 + j]; const float z = d.allpass (x[c], apLen[c * 4 + j], apG); x[c] = z; }
            float y[8], sum = 0;
            phase += 0.6f / sr; if (phase > 1) phase -= 1;
            const float wob = freeze ? 0.0f : 3.0f * std::sin (kTwoPi * phase);
            for (int i = 0; i < 8; ++i)
            {
                float v = line[i].read (base[i] * size + (i & 1 ? wob : -wob) - 1 + 4);
                lp[i] += (freeze ? 1.0f : a) * (v - lp[i]); v = lp[i] * g[i];
                if (mg > 0) v = metal[i].allpass (v, metalLen[i], mg);       // dispersion: the ringing of large plates
                y[i] = v; sum += v;
            }
            sum *= 0.25f;
            for (int i = 0; i < 8; ++i) line[i].push (clampf (sane (y[i] - sum + (i & 1 ? x[1] : x[0]) * 0.35f), -8, 8));
            const float l = y[0] - y[2] + y[4] - y[6], r = y[1] - y[3] + y[5] - y[7], m = 0.5f * (l + r), sd = 0.5f * (l - r) * wid;
            const float em = 0.5f * (er[0] + er[1]), es = 0.5f * (er[0] - er[1]) * wid; outL[s] = (m + sd) * 0.7f + (em + es) * 0.45f; outR[s] = (m - sd) * 0.7f + (em - es) * 0.45f;
        }
    }
private:
    float sr = 48000, base[8] {}, lp[8] {}, size = 0.5f, phase = 0, gIn = 1; int apLen[8] {}, metalLen[8] {};
    DelayBuf line[8], diff[8], metal[8], early[2]; OnePole cut[2];
};

/** 2. METALLIC DELAY: every repeat passes a diffuser and a short tuned comb. */
class MetallicDelay
{
public:
    void prepare (float s)
    {
        sr = s;
        for (int c = 0; c < 2; ++c) { buf[c].prepare ((int) (s * 4.3f)); comb[c].prepare ((int) (s * 0.02f) + 8); for (int j = 0; j < 3; ++j) { al[j] = std::max (2, (int) (s * (0.0037f + 0.0041f * (float) j))); ap[c][j].prepare (al[j] + 4); } }
        reset();
    }
    void reset() noexcept { for (int c = 0; c < 2; ++c) { buf[c].clear(); comb[c].clear(); for (auto& a : ap[c]) a.clear(); dc[c].reset(); lp[c].reset(); time[c] = 0; } }
    void process (const float* p, float bpm, float noteHz, const float* inL, const float* inR, float* oL, float* oR, int n) noexcept
    {
        const float t = p[X_DlySync] > 0.5f ? 60.0f / std::max (bpm, 20.0f) * kDivBeats[(int) p[X_DlyDiv]] : p[X_DlyTime];
        const float target[2] = { clampf (t, 0.001f, 4.0f) * sr, clampf (t * (1 + 0.12f * p[X_DlyOffs]), 0.001f, 4.2f) * sr };
        const float fb = p[X_DlyFb] * 0.92f, res = p[X_DlyRes], g = p[X_DlyDiff] * 0.7f, md = p[X_DlyMod] * p[X_DlyMod] * 0.004f * sr;
        const float combLen = clampf (sr / clampf (noteHz * 2, 90.0f, 3000.0f), 4.0f, 0.02f * sr), cg = 0.88f * res;
        for (int c = 0; c < 2; ++c) { lp[c].setCutoff (9000, sr); if (time[c] <= 0) time[c] = target[c]; }
        for (int s = 0; s < n; ++s)
        {
            ph += 0.45f / sr; if (ph > 1) ph -= 1;
            for (int c = 0; c < 2; ++c)
            {
                time[c] += (target[c] - time[c]) * 0.00025f * (48000.0f / sr);
                const float d = time[c] + md * (1 + std::sin (kTwoPi * (ph + 0.25f * (float) c)));
                float y = buf[c].read (d);
                const float in = c == 0 ? inL[s] : inR[s];
                (c == 0 ? oL : oR)[s] = y;
                y = lp[c].lp (y);
                for (int j = 0; j < 3; ++j) y = lerp (y, ap[c][j].allpass (y, al[j], g), clamp01 (g * 3));
                const float k = y + cg * comb[c].read (combLen); comb[c].push (clampf (sane (k), -6, 6));
                y = lerp (y, k * (1 - cg) * 1.6f, res);
                buf[c].push (satTanh (dc[c].process (in + fb * y)));               // bounded even at full feedback
            }
        }
    }
private:
    float sr = 48000, time[2] {}, ph = 0; int al[3] {}; DelayBuf buf[2], comb[2], ap[2][3]; DcBlock dc[2]; OnePole lp[2];
};

/** Half-band FIR used for 2x oversampling. */
class HalfBand
{
    static constexpr int N = 31;
    static const std::array<float, N>& h() noexcept
    {
        static const auto t = [] { std::array<float, N> a {}; float sum = 0; for (int i = 0; i < N; ++i) { const float x = (float) (i - 15); const float s = x == 0 ? 0.5f : std::sin (kPi * x * 0.5f) / (kPi * x);
            const float w = 0.42f - 0.5f * std::cos (kTwoPi * (float) (i + 1) / (N + 1)) + 0.08f * std::cos (2 * kTwoPi * (float) (i + 1) / (N + 1)); a[(size_t) i] = s * w; sum += s * w; } for (auto& v : a) v /= sum; return a; }();
        return t;
    }
public:
    void reset() noexcept { z.fill (0); w = 0; (void) h(); }
    inline float run (float x) noexcept { z[(size_t) w] = z[(size_t) (w + N)] = x; const float* q = z.data() + w + N; const auto& c = h(); float y = c[15] * q[-15]; for (int i = 0; i < 15; i += 2) y += c[(size_t) i] * (q[-i] + q[-(N - 1 - i)]); w = (w + 1) % N; return y; }
private: std::array<float, 2 * N> z {}; int w = 0;
};

/** 3. SATURATION, 2x oversampled. */
class Saturation
{
public:
    void prepare (float s) { sr = s; reset(); }
    void reset() noexcept { for (int c = 0; c < 2; ++c) { up[c].reset(); dn[c].reset(); lp[c].reset(); dc[c].reset(); } dry.fill (0); w = 0; }
    static float curve (int type, float x) noexcept
    {
        switch (type)
        {
            case 0: return x / std::sqrt (1 + x * x) + 0.04f * satTanh (x * x);                              // analogue: gentle knee, a little even harmonics
            case 1: return satTanh (x);
            case 2: return clampf (x, -0.8f, 0.8f);
            default: return x >= 0 ? 1 - std::exp (-x) : -0.6f * (1 - std::exp (x * 1.6667f)) ;                // tube-like: one half limits sooner
        }
    }
    void process (const float* p, float* L, float* R, int n) noexcept
    {
        const int type = (int) p[X_SatType]; const float d = std::exp2 (6.0f * p[X_SatDrive]), mk = 1.0f / std::pow (d, 0.62f), mix = p[X_SatMix];
        for (auto& f : lp) f.setCutoff (800.0f * std::exp2 (4.6f * p[X_SatTone]), sr);
        for (int s = 0; s < n; ++s)
        {
            for (int c = 0; c < 2; ++c)
            {
                float& io = c == 0 ? L[s] : R[s];
                const float a = curve (type, up[c].run (2 * io) * d), b = curve (type, up[c].run (0) * d);
                dn[c].run (a); const float y = lp[c].lp (dc[c].process (dn[c].run (b))) * mk;
                const size_t k = (size_t) (w * 2 + c); const float dl = dry[k]; dry[k] = io;             // aligns dry with the 15-sample filter delay
                io = lerp (dl, y, mix);
            }
            w = (w + 1) % 15;
        }
    }
private: float sr = 48000; HalfBand up[2], dn[2]; OnePole lp[2]; DcBlock dc[2]; std::array<float, 30> dry {}; int w = 0;
};

/** 4. SPECTRAL SHAPER: ten resonant peaks on the partials of the played note, plus a tilt. */
class SpectralShaper
{
public:
    void prepare (float s) { sr = s; reset(); }
    void reset() noexcept { for (auto& c : f) for (auto& x : c) x.reset(); for (auto& t : tilt) t.reset(); hz = 200; }
    void process (const float* p, float noteHz, float* L, float* R, int n) noexcept
    {
        hz += (clampf (noteHz, 40, 2000) - hz) * 0.08f;
        const float st = p[X_SpInh], w = p[X_SpWidth] * 0.06f, q = 2 + 38 * p[X_SpPeaks] * p[X_SpPeaks], mix = p[X_SpMix], tl = p[X_SpBright] * 9.0f;
        float g[10];
        for (int i = 0; i < 10; ++i)
        {
            const float k = (float) i + 1, r = k * std::sqrt (1 + st * st * 0.05f * k * k);
            for (int c = 0; c < 2; ++c) f[c][i].set (std::min (hz * r * (1 + (c ? w : -w) * (i & 1 ? 1.f : -1.f)), sr * 0.42f), q, sr);
            g[i] = p[X_SpHarm] * (1.2f + 3.0f * p[X_SpPeaks]) * std::pow (k, -0.15f);
        }
        const float lo = dbToGain (-tl), hi = dbToGain (tl);
        for (auto& t : tilt) t.setCutoff (900, sr);
        for (int c = 0; c < 2; ++c)
        {
            float* d = c ? R : L;
            for (int s = 0; s < n; ++s) { const float x = d[s]; float y = 0; for (int i = 0; i < 10; ++i) y += g[i] * f[c][i].bandpass (x); const float z = x + y, l = tilt[c].lp (z); d[s] = lerp (x, l * lo + (z - l) * hi, mix); }
        }
    }
private: float sr = 48000, hz = 200; Svf f[2][10]; OnePole tilt[2];
};

/** 5. TRANSIENT DESIGNER: difference between a fast and a slow envelope. */
class TransientDesigner
{
public:
    void prepare (float s) { sr = s; reset(); }
    void reset() noexcept { fast = slow = 0; g = 1; }
    void process (const float* p, float* L, float* R, int n) noexcept
    {
        const float af = 1 - std::exp (-1 / (0.0006f * sr)), rf = 1 - std::exp (-1 / (0.03f * sr)), as = 1 - std::exp (-1 / (0.025f * sr)), rs = 1 - std::exp (-1 / (p[X_TrDec] * 1.6f * sr));
        const float sens = 0.4f + 2.6f * p[X_TrSens], mix = p[X_TrMix], ga = 1 - std::exp (-1 / (0.0008f * sr));
        for (int s = 0; s < n; ++s)
        {
            const float x = std::max (std::fabs (L[s]), std::fabs (R[s]));
            fast += (x - fast) * (x > fast ? af : rf); slow += (x - slow) * (x > slow ? as : rs);
            const float d = (fast - slow) / (std::max (fast, slow) + 1.0e-5f);
            const float at = clamp01 (d * sens), su = clamp01 (-d * sens);
            const float db = 14 * p[X_TrAtk] * at + 14 * p[X_TrSus] * su;
            g += (std::exp2 (db * 0.16610f) - g) * ga;
            const float k = lerp (1, g, mix); L[s] *= k; R[s] *= k;
        }
    }
private: float sr = 48000, fast = 0, slow = 0, g = 1;
};

/** 6. SPATIALIZER. */
class Spatializer
{
public:
    void prepare (float s) { sr = s; d[0].prepare ((int) (s * 0.03f)); d[1].prepare ((int) (s * 0.03f)); reset(); }
    void reset() noexcept { d[0].clear(); d[1].clear(); wid = 1; gl = gr = 1; }
    void process (const float* p, float* L, float* R, int n) noexcept
    {
        const float mv = p[X_SzMove], hz = p[X_SzRate], md = p[X_SzMod];
        for (int s = 0; s < n; ++s)
        {
            ph += hz / sr; if (ph > 1) ph -= 1; ph2 += hz * 0.618f / sr; if (ph2 > 1) ph2 -= 1;
            wid += (p[X_SzWidth] - wid) * 0.002f;
            const float m = 0.5f * (L[s] + R[s]), sd = 0.5f * (L[s] - R[s]) * wid; float l = m + sd, r = m - sd;
            const float pan = clampf (p[X_SzPan] + mv * std::sin (kTwoPi * ph), -1, 1), bal = p[X_SzBal];
            gl += (std::sqrt (1 - pan) * std::min (1.0f, 1 - bal) - gl) * 0.005f; gr += (std::sqrt (1 + pan) * std::min (1.0f, 1 + bal) - gr) * 0.005f;
            d[0].push (l); d[1].push (r);
            if (md > 0.001f) { const float q = 0.006f * sr * md; l = lerp (l, d[0].read (q * (1 + std::sin (kTwoPi * ph2))), 0.5f * md); r = lerp (r, d[1].read (q * (1 - std::sin (kTwoPi * ph2))), 0.5f * md); }
            L[s] = l * gl; R[s] = r * gr;
        }
    }
private: float sr = 48000, ph = 0, ph2 = 0, wid = 1, gl = 1, gr = 1; DelayBuf d[2];
};

/** Safety limiter with 3 ms of look-ahead. The gain is already down when a peak arrives and it moves in a smooth ramp,
    so a rupture is held back instead of cut off. Output never above 0.98. */
class Limiter
{
public:
    void prepare (float s)
    {
        len = std::max (8, (int) (0.003f * s)); rel = 1 - std::exp (-1 / (0.16f * s)); dl.assign ((size_t) len, 0.0f); dr = dl; box.assign ((size_t) len, 1.0f); need.assign ((size_t) len + 1, 1.0f); when.assign ((size_t) len + 1, 0); reset();
    }
    void reset() noexcept { std::fill (dl.begin(), dl.end(), 0.0f); std::fill (dr.begin(), dr.end(), 0.0f); std::fill (box.begin(), box.end(), 1.0f); w = 0; head = tail = 0; now = 0; held = g = 1; sum = (double) len; }
    int latency() const noexcept { return len; }
    void process (float* L, float* R, int n) noexcept
    {
        const int cap = len + 1;
        for (int s = 0; s < n; ++s, ++now)
        {
            const float l = sane (L[s]), r = sane (R[s]), x = std::max (std::fabs (l), std::fabs (r)), want = x > 0.89f ? 0.89f / x : 1.0f;
            while (head != tail && need[(size_t) ((tail + cap - 1) % cap)] >= want) tail = (tail + cap - 1) % cap;      // running minimum over the window
            need[(size_t) tail] = want; when[(size_t) tail] = now; tail = (tail + 1) % cap;
            if (now - when[(size_t) head] >= len) head = (head + 1) % cap;
            const float m = need[(size_t) head]; held = m < held ? m : held + (m - held) * rel;
            sum += held - box[(size_t) w]; box[(size_t) w] = held; g = std::min (1.0f, (float) (sum / len));             // moving average: a ramp as long as the look-ahead
            const float ol = dl[(size_t) w], or_ = dr[(size_t) w]; dl[(size_t) w] = l; dr[(size_t) w] = r; w = (w + 1) % len;
            L[s] = clampf (ol * g, -0.98f, 0.98f); R[s] = clampf (or_ * g, -0.98f, 0.98f);
        }
    }
    float gain() const noexcept { return g; }
private: std::vector<float> dl, dr, box, need; std::vector<int64_t> when; int len = 144, w = 0, head = 0, tail = 0; int64_t now = 0; float held = 1, g = 1, rel = 0.001f; double sum = 144;
};
} // namespace tecton
