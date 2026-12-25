#include "ObjectModels.h"
#include <vector>

namespace tecton
{
namespace
{
struct Raw { float r, m, k; };
void addSorted (ModeSet& s, std::vector<Raw> v, int count, Shape sh, float wPow, float lossPow)
{
    std::sort (v.begin(), v.end(), [] (const Raw& a, const Raw& b) { return a.r < b.r; });
    const float f0 = v[0].r;
    for (int i = 0; i < count && i < (int) v.size(); ++i)
    {
        const float r = v[(size_t) i].r / f0;
        s.add (r, std::pow (r, -wPow), std::pow (r, lossPow), sh, v[(size_t) i].m, v[(size_t) i].k);
    }
}
/** Simply supported rectangular plate: f ~ m^2 + (a n)^2. */
void plate (ModeSet& s, float aspect, int count, float wPow, float lossPow)
{
    std::vector<Raw> v;
    for (int m = 1; m <= 8; ++m) for (int n = 1; n <= 8; ++n) v.push_back ({ (float) (m * m) + aspect * aspect * (float) (n * n), (float) m, (float) n });
    addSorted (s, v, count, Shape::Rect, wPow, lossPow);
}
/** Free-free beam: f ~ (2n+1)^2. */
void beam (ModeSet& s, float f0, int count, float wPow, float lossPow, float w0 = 1)
{
    const float b[] = { 3.0112f, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25 };
    for (int i = 0; i < count; ++i) { const float r = b[i] * b[i] / (b[0] * b[0]); s.add (f0 * r, w0 * std::pow (r, -wPow), std::pow (r, lossPow), Shape::Beam, (float) i + 1); }
}
/** Thin ring or shell, f ~ m(m^2-1)/sqrt(m^2+1), each mode a slightly split pair. */
void shell (ModeSet& s, int count, float split, float wPow, float lossPow)
{
    const float f0 = 2.0f * 3.0f / std::sqrt (5.0f);
    for (int i = 0; i < count; ++i)
    {
        const float m = (float) i + 2, r = m * (m * m - 1) / std::sqrt (m * m + 1) / f0;
        const float w = std::pow (r, -wPow), l = std::pow (r, lossPow);
        s.add (r * (1 - split), w, l, Shape::Shell, m, 0);
        s.add (r * (1 + split), w * 0.8f, l * 1.05f, Shape::Shell, m, 1);
    }
}
/** Elastic block (closed box): f ~ sqrt((l/a)^2 + (m/b)^2 + (n/c)^2). */
void block (ModeSet& s, float a, float b, float c, int count, float wPow, float lossPow, float f0 = 1)
{
    std::vector<Raw> v;
    for (int l = 0; l <= 5; ++l) for (int m = 0; m <= 5; ++m) for (int n = 0; n <= 4; ++n)
        if (l + m + n > 0) v.push_back ({ std::sqrt (std::pow ((float) l / a, 2.f) + std::pow ((float) m / b, 2.f) + std::pow ((float) n / c, 2.f)), (float) l + 1, (float) (m + n) + 1 });
    const int first = s.n;
    addSorted (s, v, count, Shape::Rect, wPow, lossPow);
    for (int i = first; i < s.n; ++i) s.ratio[i] *= f0;
}
/** Ideal circular membrane. (m, zero of J_m) */
void membrane (ModeSet& s, int count, float wPow, float lossPow)
{
    const float z[][2] = { {0,2.4048f},{1,3.8317f},{2,5.1356f},{0,5.5201f},{3,6.3802f},{1,7.0156f},{4,7.5883f},{2,8.4172f},{0,8.6537f},{5,8.7715f},
        {3,9.7610f},{6,9.9361f},{1,10.1735f},{4,11.0647f},{7,11.0864f},{2,11.6198f},{0,11.7915f},{5,12.3386f},{3,13.0152f},{1,13.3237f},{6,13.5893f},{4,14.3725f},{2,14.7960f},{0,14.9309f} };
    for (int i = 0; i < count && i < 24; ++i) { const float r = z[i][1] / z[0][1]; s.add (r, std::pow (r, -wPow), std::pow (r, lossPow), Shape::Circular, z[i][0], z[i][1]); }
}
float besselJ (int m, float x) noexcept
{
    float a = 0; const int N = 32;
    for (int i = 0; i < N; ++i) { const float t = kPi * ((float) i + 0.5f) / N; a += std::cos ((float) m * t - x * std::sin (t)); }
    return a / N;
}
/** Three small bars per group of eight modes: three separate objects in one bank. */
void trio (ModeSet& s, const float (&offs)[3], const float (&stretch)[3], const float (&r)[8], Shape sh, float wPow, float lossPow)
{
    for (int g = 0; g < 3; ++g) for (int i = 0; i < 8; ++i)
    { const float q = std::pow (r[i], stretch[g]); s.add (offs[g] * q, std::pow (q, -wPow), std::pow (q, lossPow), sh, (float) i + 1, (float) (g + 1)); }
}

/** Real bodies have far more modes than the textbook list. Fills a set up to `limit`:
    first a weak, longer-ringing partner next to each mode (beating and a two-stage decay), then a dense, irregular upper range. */
void enrich (ModeSet& s, int limit, float partner, float upper)
{
    const int n = s.n; if (n >= limit) return;
    const int pairs = std::min ((limit - n) / 2 + 1, n);
    for (int i = 0; i < pairs && s.n < limit; ++i)
    {
        const float h = hash01 ((uint32_t) i, (uint32_t) n, 17, 3), d = (0.0007f + 0.0032f * h) * (i & 1 ? -1.0f : 1.0f) * (i == 0 ? 0.15f : 1.0f);
        s.add (s.ratio[i] * (1 + d), s.weight[i] * partner * (0.6f + 0.5f * h), s.loss[i] * (0.38f + 0.25f * h), s.shape[i], s.m[i], s.k[i]);
    }
    float top = 0; for (int i = 0; i < n; ++i) top = std::max (top, s.ratio[i]);
    float r = std::max (3.0f, top * 0.55f); const float step = std::pow (std::max (1.5f, 34.0f / r), 1.0f / (float) std::max (1, limit - s.n));
    for (int j = 0; s.n < limit; ++j)
    {
        const float h = hash01 ((uint32_t) j, (uint32_t) n, 29, 5); r *= lerp (1.0f, step, 0.55f + 0.9f * h);
        s.add (r, upper * (0.5f + h), std::pow (r, 0.38f), s.shape[j % n], (float) (3 + j % 9), (float) (j % 4));
    }
}

struct Tables { ModeSet i[8], r[6], m[5], f[6], o[6]; Tables(); };
Tables::Tables()
{
    // IMPACT ---------------------------------------------------------------
    plate (i[0], 1.37f, 32, 0.25f, 0.15f);
    beam (i[1], 1, 10, 0.35f, 0.25f);
    { // Church-bell partials with split pairs: hum, prime, tierce, quint, nominal ...
        const float b[][3] = { {0.5f,0.42f,0.6f},{1,1,0.8f},{1.19f,0.95f,0.9f},{1.5f,0.45f,1.2f},{2,1.1f,1},{2.51f,0.5f,1.6f},{2.66f,0.45f,1.7f},{3.01f,0.6f,1.7f},{4.17f,0.5f,2.2f},{5.43f,0.4f,2.8f},{6.8f,0.3f,3.4f},{8.21f,0.25f,4},{9.7f,0.18f,5} };
        for (int j = 0; j < 13; ++j) { const float sp = 0.0008f + 0.0004f * (float) (j % 3); i[2].add (b[j][0] * (1 - sp), b[j][1], b[j][2], Shape::Shell, 2 + (float) (j / 2), 0); i[2].add (b[j][0] * (1 + sp), b[j][1] * 0.7f, b[j][2] * 1.1f, Shape::Shell, 2 + (float) (j / 2), 1); }
    }
    block (i[3], 1.0f, 0.62f, 0.41f, 32, -0.05f, 0.35f);                         // anvil: dense, bright, high-loss
    i[4].add (0.52f, 1.6f, 6.0f, Shape::Pipe, 1); i[4].add (1.0f, 1.0f, 2.0f, Shape::Pipe, 1); // air cavity, then walls
    { ModeSet w; plate (w, 1.9f, 20, 0.4f, 0.4f); for (int j = 0; j < w.n; ++j) i[4].add (1.48f * w.ratio[j], 0.7f * w.weight[j], 1.6f * w.loss[j], Shape::Rect, w.m[j], w.k[j]); }
    { const float o[] = { 1, 1.127f, 1.341f, 1.583f }; for (int g = 0; g < 4; ++g) for (int j = 0; j < 8; ++j) { const float q = std::pow (2 * (float) j + 3.0112f, 2.f) / 9.067f; i[5].add (o[g] * std::pow (q, 0.72f), std::pow (q, -0.2f), std::pow (q, 0.2f), Shape::Beam, (float) j + 1, (float) g); } }
    { const float b[] = { 1, 2.42f, 3.05f, 4.6f, 5.9f, 7.8f, 9.6f, 12.1f }; for (int j = 0; j < 8; ++j) i[6].add (b[j], std::pow (b[j], -0.55f), std::pow (b[j], 0.7f), Shape::Beam, (float) j + 1); }
    shell (i[7], 9, 0.014f, 0.0f, 0.3f);

    // RESONATOR ------------------------------------------------------------
    { const float b[] = { 1, 2.32f, 4.25f, 6.63f, 9.38f, 12.2f, 15.6f }; for (int j = 0; j < 7; ++j) { r[0].add (b[j] * 0.9994f, std::pow (b[j], -0.75f), std::pow (b[j], 0.3f), Shape::Shell, (float) j + 2, 0); r[0].add (b[j] * 1.0006f, 0.6f * std::pow (b[j], -0.75f), std::pow (b[j], 0.3f), Shape::Shell, (float) j + 2, 1); } }
    { const float b[] = { 1, 2.77f, 5.18f, 8.16f, 11.66f, 15.64f, 19.99f }; for (int j = 0; j < 7; ++j) { r[1].add (b[j] * 0.9982f, std::pow (b[j], -0.45f), std::pow (b[j], 0.45f), Shape::Shell, (float) j + 2, 0); r[1].add (b[j] * 1.0018f, 0.9f * std::pow (b[j], -0.45f), std::pow (b[j], 0.45f), Shape::Shell, (float) j + 2, 1); } }
    for (int j = 1; j <= 16; ++j) r[2].add ((float) j, std::pow ((float) j, -0.7f) * (j % 2 ? 1.f : 0.6f), std::pow ((float) j, 0.35f), Shape::Pipe, (float) j);
    { const float b[] = { 1, 3.93f, 9.22f, 16.3f, 2.0f, 5.1f, 6.9f, 12.4f }; const float w[] = { 1, 0.5f, 0.28f, 0.12f, 0.1f, 0.12f, 0.08f, 0.08f }; for (int j = 0; j < 8; ++j) r[3].add (b[j], w[j], std::pow (b[j], 0.5f), Shape::Beam, (float) (j % 4) + 1); }
    { const float b[] = { 1, 1.72f, 2.63f, 3.35f, 4.48f, 5.9f, 7.2f, 9.1f, 11.4f, 14.0f }; for (int j = 0; j < 10; ++j) r[4].add (b[j], std::pow (b[j], -0.3f), std::pow (b[j], 0.4f), Shape::Shell, 2 + (float) (j / 2), (float) (j % 2)); }
    for (int j = 1; j <= 10; ++j) r[5].add ((float) j * std::sqrt (1 + 0.0009f * (float) (j * j)), std::pow ((float) j, -0.6f), std::pow ((float) j, 0.3f), Shape::Pipe, (float) j);
    beam (r[5], 1.006f, 6, 0.4f, 0.4f, 0.6f);

    // MEMBRANE -------------------------------------------------------------
    membrane (m[0], 24, 0.45f, 0.75f);
    plate (m[1], 0.73f, 32, 0.0f, 0.05f);
    { ModeSet a; membrane (a, 24, 0.2f, 0.3f); m[2] = a; for (int j = 0; j < a.n; ++j) m[2].ratio[j] = std::sqrt (0.75f * a.ratio[j] * a.ratio[j] + 0.25f * std::pow (a.ratio[j], 4.f)); }
    { std::vector<Raw> v; for (int a = 1; a <= 6; ++a) for (int b = 1; b <= 6; ++b) v.push_back ({ std::sqrt ((float) (a * a) + 2.4f * (float) (b * b)), (float) a, (float) b }); addSorted (m[3], v, 24, Shape::Rect, 0.4f, 0.5f); }
    { const float b[][3] = { {1,1,1},{2,0.9f,1.1f},{3.01f,0.7f,1.2f},{4.02f,0.45f,1.4f},{5.05f,0.4f,1.6f},{2.03f,0.4f,1.3f},{3.05f,0.35f,1.6f},{4.09f,0.3f,1.9f},{6.2f,0.25f,2.3f},{7.3f,0.2f,2.7f},{8.6f,0.18f,3.1f},{9.9f,0.15f,3.5f} }; const float z[] = { 2.4f,3.83f,5.13f,6.38f,7.58f,5.52f,7.01f,8.41f,8.77f,9.93f,11.08f,12.2f }; const float mm[] = { 0,1,2,3,4,0,1,2,5,6,7,8 }; for (int j = 0; j < 12; ++j) m[4].add (b[j][0], b[j][1], b[j][2], Shape::Circular, mm[j], z[j]); }

    // FRICTION (rubbed bodies, 16 modes at most) ----------------------------
    plate (f[0], 1.61f, 16, 0.1f, 0.2f);
    { const float b[] = { 1, 2.32f, 4.25f, 6.63f, 9.38f, 12.2f }; for (int j = 0; j < 6; ++j) f[1].add (b[j], std::pow (b[j], -0.9f), std::pow (b[j], 0.5f), Shape::Shell, (float) j + 2, 0); }
    beam (f[2], 1, 8, 0.3f, 0.2f);
    { ModeSet a; plate (a, 1.13f, 16, 0.2f, 0.4f); f[3] = a; }
    { const float b[] = { 1, 1.7f, 2.42f, 3.4f, 4.6f, 6.1f, 7.7f, 9.4f }; for (int j = 0; j < 8; ++j) f[4].add (b[j], std::pow (b[j], -0.5f), std::pow (b[j], 0.6f), Shape::Beam, (float) j + 1); }
    { const float o[] = { 1, 1.19f }; for (int g = 0; g < 2; ++g) for (int j = 0; j < 8; ++j) { const float q = 1 + 0.83f * (float) j + 0.11f * (float) (j * j); f[5].add (o[g] * q, 1, std::pow (q, 0.1f), Shape::Beam, (float) j + 1); } }

    for (auto& q : i) enrich (q, 32, 0.55f, 0.42f);
    enrich (r[0], 32, 0.5f, 0.16f); enrich (r[1], 32, 0.6f, 0.30f); enrich (r[2], 32, 0.45f, 0.20f); enrich (r[3], 32, 0.35f, 0.20f); enrich (r[4], 32, 0.45f, 0.26f); enrich (r[5], 32, 0.5f, 0.26f);
    for (auto& q : m) enrich (q, 32, 0.4f, 0.22f);
    for (auto& q : f) enrich (q, 16, 0.4f, 0.35f);

    // MOTION: three separate objects of eight modes each -------------------
    const float ball[8] = { 1, 1.51f, 2.13f, 2.9f, 3.6f, 4.4f, 5.7f, 7.1f }, bar[8] = { 1, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f, 1.006f, 2.77f },
                bowl[8] = { 1, 1.003f, 2.77f, 2.78f, 5.18f, 5.2f, 8.16f, 11.66f }, plt[8] = { 1, 1.58f, 2.24f, 2.92f, 3.83f, 4.6f, 5.9f, 7.4f }, can[8] = { 0.6f, 1, 1.42f, 2.2f, 2.9f, 3.7f, 5.2f, 6.6f };
    trio (o[0], { 1, 1.26f, 1.59f }, { 1, 1, 1 }, ball, Shape::Shell, 0.2f, 0.3f);
    trio (o[1], { 1, 1.5f, 2.02f }, { 1, 1, 1 }, bar, Shape::Beam, 0.35f, 0.25f);
    trio (o[2], { 1, 1.335f, 1.782f }, { 1, 1, 1 }, bowl, Shape::Shell, 0.4f, 0.4f);
    trio (o[3], { 1, 1.34f, 1.83f }, { 1, 1.05f, 0.95f }, plt, Shape::Rect, 0.25f, 0.3f);
    trio (o[4], { 1, 1.13f, 1.41f }, { 1, 1, 1 }, can, Shape::Rect, 0.2f, 0.3f);
    trio (o[5], { 1, 1.68f, 0.5f }, { 0.9f, 1, 1.1f }, plt, Shape::Beam, 0.3f, 0.5f);
}
const Tables& tables() { static const Tables t; return t; }
} // namespace

float modeShape (const ModeSet& s, int i, float p) noexcept
{
    switch (s.shape[i])
    {
        case Shape::Rect:     return std::sin (s.m[i] * kPi * lerp (0.04f, 0.5f, p)) * std::sin (s.k[i] * kPi * lerp (0.08f, 0.44f, p));
        case Shape::Beam:     return std::cos ((s.m[i] + 1.0f) * kPi * p * 0.5f) * 0.95f + 0.05f;
        case Shape::Shell:    return s.k[i] > 0.5f ? std::sin (s.m[i] * (p * 1.3f + 0.35f)) : std::cos (s.m[i] * p * 1.3f);
        case Shape::Circular: return besselJ ((int) s.m[i], s.k[i] * p * 0.96f) * (s.m[i] > 0.5f ? 1.6f : 1.0f);
        case Shape::Pipe:     return std::sin (s.m[i] * kPi * lerp (0.04f, 0.5f, p));
    }
    return 1;
}
const ModeSet& impactModes (int i) { return tables().i[i]; }
const ModeSet& resonatorModes (int i) { return tables().r[i]; }
const ModeSet& membraneModes (int i) { return tables().m[i]; }
const ModeSet& frictionModes (int i) { return tables().f[i]; }
const ModeSet& motionModes (int i) { return tables().o[i]; }
void warmUpModeTables() { (void) tables(); }
} // namespace tecton
