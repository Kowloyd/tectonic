#pragma once
// Small dependency-free DSP helpers shared by every module.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__SSE__) || defined(_M_X64)
 #include <xmmintrin.h>
 #include <pmmintrin.h>
#endif

namespace tecton
{
constexpr int   kTick = 32;             // control tick / internal block, in samples
constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clamp01 (float v) noexcept { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
inline float clampf (float v, float a, float b) noexcept { return v < a ? a : (v > b ? b : v); }
inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float semis (float s) noexcept { return std::exp2 (s / 12.0f); }
/** Maps 0..1 (0.5 = neutral) onto 2^(-range)..2^(+range). */
inline float bipolarScale (float v, float octaves) noexcept { return std::exp2 ((v - 0.5f) * 2.0f * octaves); }
inline float satTanh (float x) noexcept
{
    x = clampf (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
/** Any non-finite value becomes zero, so that one bad sample can never poison a feedback path. */
inline float sane (float v) noexcept { return (v > -1.0e6f && v < 1.0e6f) ? v : 0.0f; }

/** xorshift32: deterministic, allocation-free, identical on every platform. */
struct Rng
{
    uint32_t s = 0x12345678u;
    void seed (uint32_t v) noexcept { s = v * 2654435761u ^ 0x9E3779B9u; if (s == 0) s = 1; next(); next(); }
    uint32_t next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() noexcept { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float bi() noexcept { return uni() * 2.0f - 1.0f; }
};

inline float hash01 (uint32_t a, uint32_t b, uint32_t c, uint32_t d) noexcept
{
    uint32_t h = a * 374761393u + b * 668265263u + c * 2246822519u + d * 3266489917u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; h ^= h >> 15;
    return (float) (h >> 8) * (1.0f / 16777216.0f);
}

struct OnePole
{
    float z = 0, a = 1;
    void setCutoff (float hz, float sr) noexcept { a = 1.0f - std::exp (-kTwoPi * clampf (hz, 1.0f, sr * 0.49f) / sr); }
    float lp (float x) noexcept { z += a * (x - z); return z; }
    float hp (float x) noexcept { return x - lp (x); }
    void reset() noexcept { z = 0; }
};

/** Trapezoidal state-variable filter (stable under fast modulation), 64-bit state. */
struct Svf
{
    double ic1 = 0, ic2 = 0, g = 0.1, k = 1, a1 = 1, a2 = 0, a3 = 0;
    double low = 0, band = 0;
    void set (double hz, double q, double sr) noexcept
    {
        g = std::tan (3.14159265358979 * std::min (hz, sr * 0.45) / sr);
        k = 1.0 / std::max (q, 0.1);
        a1 = 1.0 / (1.0 + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick (double x) noexcept
    {
        const double v3 = x - ic2;
        band = a1 * ic1 + a2 * v3;
        low = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * band - ic1; ic2 = 2.0 * low - ic2;
    }
    float bandpass (float x) noexcept { tick (x); return (float) (k * band); }   // unity peak gain
    void reset() noexcept { ic1 = ic2 = 0; }
};

struct DcBlock
{
    double x1 = 0, y1 = 0;
    float process (float x) noexcept { const double y = x - x1 + 0.9995 * y1; x1 = x; y1 = y; return (float) y; }
    void reset() noexcept { x1 = y1 = 0; }
};

/** Flush-to-zero for the lifetime of the object. */
struct ScopedNoDenormals
{
   #if defined(__SSE__) || defined(_M_X64)
    unsigned int old;
    ScopedNoDenormals() noexcept : old (_mm_getcsr()) { _mm_setcsr (old | 0x8040u); }
    ~ScopedNoDenormals() noexcept { _mm_setcsr (old); }
   #elif defined(__aarch64__) && ! defined(_MSC_VER)
    uint64_t old;
    ScopedNoDenormals() noexcept { asm volatile ("mrs %0, fpcr" : "=r" (old)); const uint64_t v = old | (1ull << 24); asm volatile ("msr fpcr, %0" : : "r" (v)); }
    ~ScopedNoDenormals() noexcept { asm volatile ("msr fpcr, %0" : : "r" (old)); }
   #endif
};
} // namespace tecton
