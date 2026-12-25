#pragma once
// MaterialModels: seven materials, interpolated continuously.
#include "../Utilities/DspUtil.h"

namespace tecton
{
constexpr int kNumMaterials = 7;
inline const char* materialName (int i)
{
    static const char* n[] = { "Steel", "Bronze", "Aluminium", "Glass", "Ceramic", "Wood", "Composite" };
    return n[i < 0 ? 0 : (i > 6 ? 6 : i)];
}

struct Material
{
    float speed;      // relative speed of sound: free pitch of an untuned object
    float ring;       // ring time relative to steel
    float hfLoss;     // how fast loss grows with frequency
    float weight;     // level of the upper modes
    float hardness;   // hardness of its surface in a contact
    float stiffness;  // extra stretching of the modes
};

inline Material materialAt (float m) noexcept
{
    static constexpr Material t[kNumMaterials] = {
        { 1.00f, 1.00f, 0.10f, 1.00f, 0.90f, 0.010f },   // steel
        { 0.72f, 1.25f, 0.16f, 0.85f, 0.78f, 0.000f },   // bronze
        { 1.02f, 0.75f, 0.07f, 1.10f, 0.70f, 0.015f },   // aluminium
        { 1.08f, 0.55f, 0.30f, 0.90f, 1.00f, 0.004f },   // glass
        { 0.95f, 0.26f, 0.55f, 0.95f, 0.95f, 0.020f },   // ceramic
        { 0.78f, 0.090f, 1.60f, 0.70f, 0.45f, 0.030f },  // wood
        { 0.62f, 0.17f, 0.90f, 0.60f, 0.30f, 0.050f } }; // composite
    m = clampf (m, 0.0f, 6.0f);
    const int i = std::min ((int) m, kNumMaterials - 2);
    const float f = m - (float) i;
    const auto& a = t[i]; const auto& b = t[i + 1];
    return { lerp (a.speed, b.speed, f), a.ring * std::pow (b.ring / a.ring, f), lerp (a.hfLoss, b.hfLoss, f),
             lerp (a.weight, b.weight, f), lerp (a.hardness, b.hardness, f), lerp (a.stiffness, b.stiffness, f) };
}

/** Rayleigh-type damping: ring time of a mode at `hz` for a fundamental ring time t0. */
inline float modeRingTime (float t0, const Material& m, float damping, float hz) noexcept
{
    const float k = hz * 0.001f;
    return t0 * m.ring / (1.0f + (m.hfLoss + damping * damping * 4.0f) * k * (1.0f + 0.12f * k));
}
} // namespace tecton
