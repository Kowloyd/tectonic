#pragma once
#include <vector>
#include "EngineBase.h"
namespace tecton
{
/** Two coupled digital waveguides (transverse and torsional) with dispersion, loss and amplitude-dependent tension. */
class SpringEngine final : public EngineBase
{
    static constexpr int kMaxAp = 14;
    struct Line
    {
        std::vector<float> buf; int w = 0, mask = 0; float lp = 0, apX[kMaxAp] {}, apY[kMaxAp] {};
        float d = 100, dTarget = 100;
        void clear() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); lp = 0; std::memset (apX, 0, sizeof apX); std::memset (apY, 0, sizeof apY); }
        inline float read (float delay) const noexcept      // third-order Lagrange
        {
            const int i = (int) delay; const float f = delay - (float) i;
            const float a = buf[(size_t) ((w - i + 1) & mask)], b = buf[(size_t) ((w - i) & mask)], c = buf[(size_t) ((w - i - 1) & mask)], e = buf[(size_t) ((w - i - 2) & mask)];
            return -f * (f - 1) * (f - 2) * (1.f / 6) * a + (f + 1) * (f - 1) * (f - 2) * 0.5f * b - (f + 1) * f * (f - 2) * 0.5f * c + (f + 1) * f * (f - 1) * (1.f / 6) * e;
        }
    };
    struct Model { int ap; float disp, detune, couple, ring, bright; };
    static const Model& modelOf (int i) noexcept
    {
        static constexpr Model m[] = { { 8, -0.55f, 1.503f, 0.10f, 1.0f, 0.5f },     // steel spring
                                       { 14, -0.80f, 0.747f, 0.22f, 1.6f, 0.35f },   // long tension spring
                                       { 9, -0.62f, 2.31f, 0.26f, 0.45f, 0.8f },     // short spring
                                       { 12, 0.62f, 1.118f, 0.34f, 0.8f, 0.6f },     // coiled metal: chirps the other way
                                       { 2, -0.25f, 1.004f, 0.05f, 1.1f, 0.6f },     // elastic wire: nearly a string
                                       { 5, -0.70f, 1.997f, 0.13f, 2.2f, 0.85f } };  // tension cable
        return m[i];
    }
public:
    SpringEngine() : EngineBase (Spring) {}
    void prepare (float s) override
    {
        int n = 4096; while ((float) n < s / 12.0f) n *= 2;
        for (auto& l : ln) { l.buf.assign ((size_t) n, 0.0f); l.mask = n - 1; l.w = 0; }
        EngineBase::prepare (s);
    }
    void reset() noexcept override { EngineBase::reset(); if (dirty) for (auto& l : ln) l.clear(); dirty = false; stretch = 0; pulse.reset(); }
    void noteOn (const EngineContext& c, bool strikeIt) noexcept override
    {
        if (! awake && dirty) { for (auto& l : ln) l.clear(); dirty = false; }
        rng.seed (c.freeSeed + 23); pulse.seed (c.freeSeed + 5); pulse.reset(); env = 0; drift = 0; stretch = 0; snap = true;
        wake();
        if (strikeIt) strike (c, std::pow (c.vel, 1.2f), 0);
    }
    void strike (const EngineContext& c, float e, int offset) noexcept override
    {
        wake(); dirty = true;
        const auto mat = material (c, spr::Mat);
        const float hard = clamp01 (0.12f + 0.55f * modelOf ((int) p (c, C_Model)).bright * mat.hardness + c.excBias * 0.4f + 0.2f * (c.vel - 0.5f) + c.ph.elas * 0.3f);
        const float f = e * lerp (0.1f, 1.4f, p (c, spr::Exc)) * energy (c);
        const float period = sr / std::max (20.0f, pitch (c, 1));
        pulse.trigger (f * clampf (period * 0.09f, 3.0f, 40.0f), contactTime (hard, 0.5f, f) * std::pow (c.ph.massK, 0.4f), 0.35f, hard, sr, offset);
        pushEvent (offset, f);
    }
    void render (const EngineContext& c, const float* force, float bend, float* L, float* R) noexcept override
    {
        common (c);
        const auto& m = modelOf ((int) p (c, C_Model));
        const auto mat = material (c, spr::Mat);
        const float inst = clamp01 (p (c, spr::Inst) + c.ph.inst + c.instAdd), nonl = p (c, spr::Nonl);
        drift += (rng.bi() * 0.7f - drift) * 0.03f;
        // f = 1/(2L) * sqrt(T / mass per length)
        const float f = std::sqrt (bipolarScale (p (c, spr::Tens), 1.6f) * c.ph.tensK / (bipolarScale (p (c, spr::Mass), 1.0f) * c.ph.massK)) * std::exp2 (-1.6f * (p (c, spr::Len) - 0.5f));
        const float hz = clampf (pitch (c, mat.speed) * f * (1.0f + bend + inst * 0.12f * drift) * (1.0f + nonl * 0.45f * std::min (stretch, 1.5f)), 18.0f, sr * 0.2f);
        const float t60 = ringTime (c, p (c, spr::Res) * m.ring * std::exp2 (1.2f * (p (c, spr::Len) - 0.5f)) * std::exp2 (3.0f * (p (c, spr::Elas) - 0.6f + c.ph.elas * 0.6f))) * std::pow (mat.ring, 0.7f);
        // Loss acts per second, not per round trip: a low spring makes fewer trips, so each one must lose more.
        const float b = clampf ((0.03f + 0.45f * p (c, spr::Damp) * p (c, spr::Damp) + 0.10f * std::min (mat.hfLoss, 2.0f)) * clampf (sr / hz / (sr * 0.0038f), 0.6f, 4.0f), 0.01f, 0.48f);
        const float a0 = clampf (m.disp * (0.25f + 1.0f * p (c, spr::Disp)), -0.93f, 0.93f);
        float gain[2], ap[2];
        for (int k = 0; k < 2; ++k)
        {
            const float fk = std::min (k == 0 ? hz : hz * m.detune, sr * 0.2f), w = kTwoPi * fk / sr, period = sr / fk;
            float a = a0, d = 0;
            for (int tries = 0; tries < 8; ++tries)           // exact phase delay of filters at the fundamental
            {
                const float s = std::sin (w), co = std::cos (w);
                const float pa = (w + 2.0f * std::atan2 (-a * s, 1.0f + a * co)) / w;
                const float pl = std::atan2 (b * s, (1.0f - b) + b * co) / w;
                d = period - 1.0f - (float) m.ap * pa - pl;      // writing and reading back takes one sample
                if (d >= 3.0f) break;
                a *= 0.7f;
            }
            ap[k] = a; ln[k].dTarget = clampf (d, 2.0f, (float) ln[k].mask - 4.0f);
            if (snap) ln[k].d = ln[k].dTarget;
            const float mag = std::sqrt ((1 - b) * (1 - b) + b * b + 2 * b * (1 - b) * std::cos (w));
            gain[k] = std::min (std::pow (10.0f, -3.0f * period / (sr * std::max (t60, 0.02f))) / std::max (mag, 0.5f), 0.99995f);
        }
        snap = false; dirty = true;
        const float th = m.couple * (0.4f + 1.2f * nonl), cs = std::cos (th), sn = std::sin (th);
        const float couple = 0.35f * std::sqrt (std::max (1.0f - gain[0], 1.0e-4f));
        const float step0 = (ln[0].dTarget - ln[0].d) / kTick, step1 = (ln[1].dTarget - ln[1].d) / kTick;
        const float cube = nonl * 0.25f;
        float peak = 0;
        for (int i = 0; i < kTick; ++i)
        {
            const float x = pulse.next() + force[i] * couple;
            float y[2];
            for (int k = 0; k < 2; ++k)
            {
                auto& l = ln[k];
                l.d += k == 0 ? step0 : step1;
                float v = l.read (l.d);
                const float o = (1.0f - b) * v + b * l.lp; l.lp = v; v = o;
                const float a = ap[k];
                for (int j = 0; j < m.ap; ++j) { const float z = a * (v - l.apY[j]) + l.apX[j]; l.apX[j] = v; l.apY[j] = z; v = z; }
                y[k] = v * gain[k];
            }
            float u = cs * y[0] - sn * y[1], q = sn * y[0] + cs * y[1];     // lossless exchange between the two motions
            if (cube > 0.001f) { u = lerp (u, satTanh (u), cube); q = lerp (q, satTanh (q), cube); }
            u = clampf (sane (u + x), -8.0f, 8.0f); q = clampf (sane (q + x * 0.45f), -8.0f, 8.0f);
            ln[0].w = (ln[0].w + 1) & ln[0].mask; ln[0].buf[(size_t) ln[0].w] = u;
            ln[1].w = (ln[1].w + 1) & ln[1].mask; ln[1].buf[(size_t) ln[1].w] = q;
            peak = std::max (peak, std::fabs (u));
            L[i] = (u + 0.55f * q) * 0.75f; R[i] = (u - 0.55f * q) * 0.75f;
        }
        stretch += (std::min (peak * peak * 2.0f, 2.0f) - stretch) * 0.08f;
    }
private:
    Line ln[2]; ContactPulse pulse; Rng rng; float drift = 0, stretch = 0; bool snap = true, dirty = false;
};
} // namespace tecton
