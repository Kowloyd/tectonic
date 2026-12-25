#pragma once
#include "EngineBase.h"
namespace tecton
{
/** Moving bodies. A small rigid-body simulation creates collision events; each collision strikes one of three objects. */
class MotionEngine final : public EngineBase
{
public:
    MotionEngine() : EngineBase (Motion) {}
    void reset() noexcept override { EngineBase::reset(); for (auto& q : pulse) q.reset(); running = false; roll = 0; }
    void noteOn (const EngineContext& c, bool strikeIt) noexcept override
    {
        const int m = (int) p (c, C_Model);
        if (m != model || ! awake) { model = m; body.setModel (motionModes (m), 211u + (uint32_t) m); }
        // Deterministic: the note alone decides everything. Otherwise every note has its own seed.
        const uint32_t seed = p (c, mot::Det) > 0.5f ? c.seed : c.freeSeed;
        rng.seed (seed + 1); asp.seed (seed + 2);
        for (int i = 0; i < 3; ++i) { pulse[i].reset(); pulse[i].seed (seed + 3 + (uint32_t) i); }
        if (! awake) { signal = 0; rubF = 0; panL = panR = 1; }
        env = 0; wake(); running = strikeIt; hot = c.vel; launch (c);
    }
    void strike (const EngineContext& c, float e, int offset) noexcept override   // a push from outside
    {
        if (model < 0) { model = (int) p (c, C_Model); body.setModel (motionModes (model), 211); launch (c); }
        wake(); hit (c, e, offset, rng.next() % 3); speed = std::min (1.6f, speed + 0.5f * e);
        for (auto& b : ball) b.v += 0.4f * e;
    }
    bool isSelfDriven (const EngineContext&) const noexcept override { return running; }
    float motionSignal() const noexcept override { return clampf (signal, -1.0f, 1.0f); }

    void render (const EngineContext& c, const float* force, float bend, float* L, float* R) noexcept override
    {
        common (c);
        roll = 0;
        if (running) simulate (c);
        const auto mat = material (c, mot::Mat);
        const float size = p (c, mot::Size);
        const float hz = pitch (c, mat.speed / std::sqrt (c.ph.massK)) * std::exp2 (1.3f * (0.4f - size)) * (1.0f + bend) * (1.0f + 0.04f * p (c, mot::Rot) * signal);
        body.update (hz, ringTime (c, 5.0f * std::exp2 (-6.0f * p (c, mot::Damp)) * std::exp2 (2.0f * (size - 0.4f))), mat, 0.25f + 0.4f * p (c, mot::Damp), 0, 0,
                     clamp01 (c.ph.inst + c.instAdd), sr);
        const float couple = 0.6f * std::pow (body.fundamentalLoss(), 0.65f);
        const float space = p (c, mot::Space) * 0.8f, pan = clampf (signal * space, -0.9f, 0.9f);
        const float gl = std::sqrt (1.0f - pan), gr = std::sqrt (1.0f + pan), srk = std::sqrt (48000.0f / sr);
        const float sl = (gl - panL) / kTick, sg = (gr - panR) / kTick;
        const float rub = roll * 0.05f * srk;
        for (int i = 0; i < kTick; ++i)
        {
            const float a = rub > 1.0e-5f || rubF > 1.0e-5f ? asp.next() * (rubF += (rub - rubF) * 0.03f) : 0.0f, f = force[i] * couple + a;
            const float g[4] = { pulse[0].next() + f, pulse[1].next() + f * 0.7f, pulse[2].next() + f * 0.5f, 0 };
            float l, r; body.step (g, l, r);
            panL += sl; panR += sg;
            L[i] = (l + a * 0.6f) * panL; R[i] = (r + a * 0.6f) * panR;
        }
    }

private:
    struct Ball { float x = 0, v = 0; int obj = 0; bool rest = false; };

    float rateHz (const EngineContext& c) const noexcept
    {
        if (p (c, mot::Sync) > 0.5f) return c.bpm / 60.0f / kDivBeats[(int) p (c, mot::Div)];
        return p (c, mot::Rate) * c.motionMul;
    }
    void launch (const EngineContext& c) noexcept
    {
        phase = 0; speed = 0.3f + p (c, mot::Vel); tooth = -1; clock = 0; spin = 0; angle = 1.0f; omega = 0; rattle = 0;
        const int n = 1 + (int) std::lround (p (c, mot::Dens) * 5.0f);
        for (int i = 0; i < 6; ++i)
        {
            ball[i].obj = i % 3; ball[i].rest = i >= n;
            ball[i].x = model == 4 ? ((float) i + 0.5f) / (float) n : 0.0f;
            ball[i].v = (model == 4 ? (i & 1 ? -1.0f : 1.0f) : 1.0f) * (0.6f + 0.4f * rng.uni());
        }
        next = 0;
    }
    /** Converts kinetic energy (0..1) into a contact pulse on one object. */
    void hit (const EngineContext& c, float kinetic, int offset, uint32_t obj) noexcept
    {
        const float rnd = p (c, mot::Rand), m = p (c, mot::Mass);
        const float e = std::sqrt (std::max (kinetic, 0.0f)) * lerp (0.15f, 1.3f, p (c, mot::Energy)) * energy (c) * (1.0f + rnd * 0.8f * rng.bi()) * lerp (0.7f, 1.2f, m);
        if (e < 0.004f) return;
        const auto mat = material (c, mot::Mat);
        const float hard = clamp01 (0.35f + 0.5f * mat.hardness - 0.3f * m + c.ph.elas * 0.3f + c.excBias * 0.4f + 0.12f * (float) obj);
        body.setPosition (clamp01 (0.25f + 0.17f * (float) obj + 0.3f * rnd * rng.bi()), 0.5f, mat);
        pulse[obj % 3].trigger (e * 0.9f, contactTime (hard, m, e) * std::pow (c.ph.massK, 0.4f), 0.15f, hard, sr, offset);
        pushEvent (offset, e);
    }
    int off (float share) const noexcept { return clampOff ((int) (share * kTick)); }
    static int clampOff (int o) noexcept { return o < 0 ? 0 : (o > kTick - 1 ? kTick - 1 : o); }

    void simulate (const EngineContext& c) noexcept
    {
        const bool on = c.gate || c.hold;
        const float dt = c.dt(), rate = rateHz (c), rnd = p (c, mot::Rand), fr = clampf (p (c, mot::Fric) * c.ph.fricK, 0.0f, 2.5f);
        const float g = 2.0f * p (c, mot::Grav) * c.ph.gravK, dens = p (c, mot::Dens), rot = p (c, mot::Rot), vel = 0.3f + p (c, mot::Vel);
        const bool sync = p (c, mot::Sync) > 0.5f;
        const float inertia = 0.3f + 1.4f * p (c, mot::Mass) * c.ph.massK;
        switch (model)
        {
            case 0: // rolling: gravity drives, friction brakes, bumps on the ball hit the floor
            {
                const float goal = on ? vel * std::sqrt (std::max (g, 0.05f)) : 0.0f;
                speed += (goal - speed) * dt * (on ? 2.5f : 0.25f + 1.6f * fr) / inertia;
                const float bumps = 1.0f + std::floor (dens * 9.0f);
                const float turn = sync ? rate / bumps * (on ? 1.0f : speed) : rate * speed;
                const float before = phase * bumps;
                phase += turn * dt * (1.0f + rnd * 0.7f * rng.bi());
                const float after = phase * bumps;
                if (std::floor (after) > std::floor (before))
                {
                    const uint32_t k = (uint32_t) std::floor (after) % (uint32_t) bumps;
                    if (rng.uni() > rnd * 0.35f) hit (c, speed * speed * hot * (0.25f + 0.75f * hash01 (k, 5, c.seed, 1)), off ((std::floor (after) - before) / (after - before)), k % 3);
                }
                roll = speed * (0.15f + fr) * hot * (0.55f + 0.45f * rot * std::sin (kTwoPi * phase));
                asp.set (300.0f + 2500.0f * speed, 0.5f, 1.0f, sr);
                signal = std::sin (kTwoPi * phase * 0.25f);
                if (! on && speed < 0.03f) running = false;
                break;
            }
            case 1: // pendulum that strikes at its lowest point, then rattles
            {
                const float w = kPi * rate * (sync ? 1.0f : std::sqrt (std::max (g, 0.04f)));
                const float before = angle;
                omega += (-w * w * (sync ? angle : std::sin (angle)) - (on ? 0.0f : 0.5f + fr) * omega) * dt;
                angle += omega * dt * (1.0f + rnd * 0.2f * rng.bi());
                if ((before > 0) != (angle > 0))
                {
                    const float v = clampf (std::fabs (omega) / std::max (w, 0.01f), 0.0f, 1.5f);
                    hit (c, v * v * hot * vel, off (std::fabs (before) / std::max (std::fabs (before - angle), 1.0e-6f)), angle > 0 ? 0 : 1);
                    rattle = (int) std::lround (dens * 6.0f); rattleE = v * v * hot * vel * 0.4f; next = 0.09f / (0.5f + rot);
                    if (on) omega *= clampf (w / std::max (std::fabs (omega), 0.01f), 0.5f, 1.4f);   // keep the swing alive
                    else if (v < 0.04f) running = false;
                }
                if (rattle > 0 && (next -= dt) <= 0) { hit (c, rattleE, 0, 2); rattleE *= 0.55f; next = 0.045f / (0.5f + rot) * (1.0f + rnd * rng.bi()); --rattle; }
                signal = clampf (angle, -1.0f, 1.0f);
                break;
            }
            case 2: // rotating wheel with unevenly spaced lugs
            {
                spin += ((on ? 1.0f : 0.0f) - spin) * dt * (on ? 1.0f + 5.0f * vel : 0.3f + 1.5f * fr) / inertia;
                const int lugs = 1 + (int) std::lround (dens * 7.0f);
                const float turn = sync ? rate / (float) lugs * (on ? 1.0f : spin) : rate * spin * (0.4f + rot);
                const float before = phase; phase += turn * dt;
                for (int i = 0; i < lugs; ++i)
                {
                    const float at = ((float) i + (sync ? 0.0f : 0.8f * rnd * hash01 ((uint32_t) i, c.seed, 3, 4))) / (float) lugs;
                    if (std::floor (after01 (phase, at)) > std::floor (after01 (before, at)) || (before == 0 && i == 0))
                        hit (c, spin01() * hot * vel * (0.4f + 0.6f * hash01 ((uint32_t) i, 9, 9, c.seed)), 0, (uint32_t) i % 3);
                }
                if (phase > 1024) phase -= 1024;
                roll = 0.35f * fr * spin * hot; asp.set (900, 0.7f, 0.4f, sr);
                signal = std::sin (kTwoPi * phase);
                if (! on && spin < 0.04f) running = false;
                break;
            }
            case 3: // balls bouncing with loss; thrown again while the note is held
            {
                const float restitution = clampf (0.86f - 0.35f * fr * 0.4f + 0.18f * c.ph.elas, 0.3f, 0.96f);
                const float G = 2.0f * rate * (sync ? 1.0f : std::max (g, 0.1f));    // first flight lasts one period
                bool any = false; float top = 0;
                clock += dt * rate * 0.25f;
                const bool again = on && clock >= 1.0f; if (again) clock -= 1.0f;
                for (auto& b : ball)
                {
                    if (&b - ball > (int) std::lround (dens * 5.0f)) break;
                    if (again) { b.v = 0.7f + (sync ? 0.3f : 0.6f * rng.uni()); b.x = std::max (b.x, 0.0f); b.rest = false; }
                    if (b.rest) continue;
                    any = true;
                    b.v -= G * dt; b.x += b.v * dt;
                    if (b.x < 0)
                    {
                        const float v = std::fabs (b.v); b.x = 0;
                        hit (c, v * v * hot * vel, 0, (uint32_t) b.obj);
                        b.v = v * restitution * (1.0f + rnd * 0.25f * rng.bi());
                        if (b.v < 0.05f) b.rest = true;
                    }
                    top = std::max (top, b.x * 4.0f * rate);
                }
                signal = clampf (top * 2.0f - 1.0f, -1.0f, 1.0f);
                if (! on && ! any) running = false;
                break;
            }
            case 4: // bodies in a box: they hit each other and the walls
            {
                const int n = 2 + (int) std::lround (dens * 4.0f);
                const float s = rate * vel * 0.8f, loss = std::exp (-dt * (on ? 0.0f : 0.5f + 1.5f * fr)); float mean = 0;
                for (int i = 0; i < n; ++i) { auto& b = ball[i]; b.v *= loss; b.x += b.v * s * dt * (1.0f + rnd * 0.6f * rng.bi()); mean += b.v * b.v; }
                for (int i = 0; i < n; ++i)
                {
                    auto& b = ball[i];
                    const bool lo = i == 0 && b.x < 0, hi = i == n - 1 && b.x > 1;
                    if (lo || hi)
                    {
                        hit (c, b.v * b.v * hot * vel, 0, lo ? 0u : 2u);
                        b.x = lo ? 0.0f : 1.0f; b.v = (lo ? 1.0f : -1.0f) * (on ? lerp (std::fabs (b.v), 0.7f + 0.6f * rng.uni(), 0.5f) : std::fabs (b.v) * 0.85f);
                    }
                    if (i + 1 < n && ball[i + 1].x < b.x)
                    {
                        const float dv = b.v - ball[i + 1].v; hit (c, 0.35f * dv * dv * hot * vel, 0, 1);
                        std::swap (b.v, ball[i + 1].v); const float mid = 0.5f * (b.x + ball[i + 1].x); b.x = mid; ball[i + 1].x = mid;
                    }
                }
                signal = ball[0].x * 2.0f - 1.0f;
                if (! on && mean < 0.004f) running = false;
                break;
            }
            default: // gears with different numbers of teeth on one shaft
            {
                static constexpr int teeth[4] = { 4, 7, 5, 11 };
                spin += ((on ? 1.0f : 0.0f) - spin) * dt * (on ? 30.0f : 1.0f + 3.0f * fr);
                phase += rate * (on ? 1.0f : spin) * (sync ? 1.0f : 1.0f + rnd * 0.4f * rng.bi()) * dt;
                const int t = (int) std::floor (phase);
                if (t != tooth)
                {
                    tooth = t; const int s = t & 15;
                    const int gears = 1 + (int) std::lround (dens * 3.0f);
                    for (int k = 0; k < gears; ++k)
                        if ((s * teeth[k]) % 16 < teeth[k] && rng.uni() > rnd * 0.5f)
                            hit (c, hot * vel * (k == 0 ? 1.0f : 0.55f) * (s == 0 ? 1.3f : 0.8f), k * 2, (uint32_t) (k + (rot > 0.5f ? s / 8 : 0)) % 3);
                }
                roll = 0.12f * fr * spin * hot; asp.set (1400, 0.6f, 0.2f, sr);
                signal = std::sin (kTwoPi * phase / 16.0f);
                if (! on && spin < 0.1f) running = false;
                break;
            }
        }
    }
    static float after01 (float ph, float at) noexcept { return ph - at + 1.0f; }
    float spin01() const noexcept { return clampf (0.1f + spin * spin, 0.0f, 1.2f); }

    ModalObject body; ContactPulse pulse[3]; AsperityStream asp; Rng rng; Ball ball[6];
    int model = -1, tooth = -1, rattle = 0; bool running = false;
    float phase = 0, speed = 0, spin = 0, angle = 0, omega = 0, next = 0, rattleE = 0, clock = 0, roll = 0, rubF = 0, signal = 0, hot = 1, panL = 1, panR = 1;
};
} // namespace tecton
