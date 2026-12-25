#include "Randomizer.h"

namespace tecton
{
namespace
{
float gauss (Rng& r) noexcept { return (r.uni() + r.uni() + r.uni() - 1.5f) * 1.15f; }      // roughly normal, within +-1.7
int engineOf (int i) noexcept { for (int e = 0; e < kNumEngines; ++e) if (i >= engineBase (e) && i < engineBase (e) + kEngineCount[e]) return e; return -1; }

std::string randomName (uint32_t seed)
{
    static const char* a[] = { "Deep", "Buried", "Slow", "Broken", "Heavy", "Hollow", "Restless", "Ancient", "Molten", "Silent", "Leaning", "Drowned", "Grinding", "Sleeping", "Folded", "Iron" };
    static const char* b[] = { "Fault", "Plate", "Shelf", "Mantle", "Ridge", "Trench", "Basin", "Core", "Vault", "Shaft", "Quarry", "Seam", "Bedrock", "Rift", "Slab", "Engine" };
    Rng r; r.seed (seed ^ 0x5bd1e995u); const auto x = r.next(); return std::string (a[x & 15]) + " " + b[(x >> 8) & 15] + " " + std::to_string (seed % 1000);
}

void mutate (Preset& p, Rng& r, float amount, RandomScope scope)
{
    const auto& defs = paramTable(); auto& v = p.values;
    const bool all = scope == RandomScope::All, engines = all || scope == RandomScope::Engines, tec = all || scope == RandomScope::Tectonics, fx = all || scope == RandomScope::Effects;
    const auto shift = [&] (int i, float strength) { const auto& d = defs[(size_t) i]; v[(size_t) i] = d.legal (d.fromNorm (d.toNorm (v[(size_t) i]) + strength * amount * gauss (r))); };
    const auto drift = [&] (int i, float strength, float chance) { const bool hit = r.uni() < chance; if (hit) shift (i, strength); };
    const float often = 0.35f + 0.55f * amount;

    if (engines)
    {
        for (int i = 0; i < kEngineParamsEnd; ++i)
        {
            const int e = engineOf (i), c = i - engineBase (e); const auto& d = defs[(size_t) i];
            if (v[(size_t) ep (e, C_On)] < 0.5f) continue;
            switch (c)
            {
                case C_On: case C_Mute: case C_Solo: case C_Route: case C_Trig: case C_Tuned: case C_Fine: break;
                case C_Level: v[(size_t) i] = d.legal (v[(size_t) i] + 5.0f * amount * gauss (r)); break;
                case C_Pan: drift (i, 0.25f, often); break;
                case C_Tune:            // pitch moves in intervals that fit any key
                    if (r.uni() < 0.35f * amount) { static constexpr float iv[] = { -12, -7, -5, 5, 7, 12 }; const float t = v[(size_t) i] + iv[r.next() % 6]; if (t >= -31 && t <= 24) v[(size_t) i] = t; }
                    break;
                case C_Model: if (r.uni() < 0.4f * amount * amount) v[(size_t) i] = d.legal (d.mx * r.uni()); break;
                default:
                    if (d.type == PType::Float) drift (i, c < kNumCommon ? 0.22f : 0.38f, often);
                    else if (r.uni() < 0.12f * amount) v[(size_t) i] = d.legal (d.mn + (d.mx - d.mn) * r.uni());
            }
        }
        for (int k = 0; k < kNumRoutes; ++k)
        {
            const int b = kRoute + k * kRouteFields; if (v[(size_t) (b + R_On)] < 0.5f) continue;
            for (int f : { (int) R_Amt, (int) R_Couple, (int) R_Damp }) drift (b + f, 0.3f, often);
            if (v[(size_t) (b + R_Fb)] > 0.0f) drift (b + R_Fb, 0.25f, often);
            if (r.uni() < 0.2f * amount) v[(size_t) (b + R_Type)] = (float) (r.next() % 6);
        }
        for (int s = 0; s < kNumSlots; ++s) if (v[(size_t) (kSlot + s * kSlotFields + S_Src)] > 0.5f) drift (kSlot + s * kSlotFields + S_Amt, 0.25f, often);
        for (int i = kMod; i < kSlot; ++i) if (defs[(size_t) i].type == PType::Float) drift (i, 0.25f, often);
        for (int i = 0; i < kNumPhys; ++i) drift (kPhys + i, 0.16f, often);
        if (v[(size_t) (kSeq + Q_On)] > 0.5f)
        {
            v[(size_t) (kSeq + Q_GSeed)] = (float) (1 + r.next() % 999);
            for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < kNumSteps; ++s) { if (r.uni() < 0.16f * amount) p.step (l, s, St_On) = p.step (l, s, St_On) > 0.5f ? 0.0f : 1.0f; if (r.uni() < often) p.step (l, s, St_Vel) = clamp01 (p.step (l, s, St_Vel) + 0.35f * amount * gauss (r)); }
        }
    }
    if (tec && v[(size_t) (kTec + T_On)] > 0.5f)
        for (int i = 0; i < kNumTec; ++i)
        {
            if (i == T_On || i == T_Level || i == T_JSync || i == T_JDiv || i == T_JHold || i == T_Density) continue;
            if (i == T_JChar) { if (r.uni() < 0.35f * amount) v[(size_t) (kTec + i)] = (float) (r.next() % 3); continue; }
            if (i == T_Judder) { if (v[(size_t) (kTec + i)] > 0.01f) drift (kTec + i, 0.12f, often); continue; }
            drift (kTec + i, i == T_Weight || i == T_Ground ? 0.18f : 0.32f, often);
        }
    if (fx)
        for (int i = 0; i < kNumFx; ++i)
        {
            const auto& d = defs[(size_t) (kFx + i)];
            if (i == X_RevFreeze || i == X_SzBal || i == X_SzPan) continue;
            if (i == X_RevType) { if (r.uni() < 0.35f * amount) v[(size_t) (kFx + i)] = (float) (r.next() % 3); continue; }
            if (i == X_SatDrive) { drift (kFx + i, 0.15f, often); continue; }                    // a clean low end is part of the sound
            if (d.type == PType::Float) drift (kFx + i, 0.28f, often);
            else if (d.type == PType::Choice && r.uni() < 0.2f * amount) v[(size_t) (kFx + i)] = d.legal (d.mx * r.uni());
        }
}
} // namespace

Preset randomVariation (const Preset& base, uint32_t seed, float amount, RandomScope scope)
{
    Rng r; r.seed (seed); Preset p = base; mutate (p, r, clamp01 (amount), scope); p.category = "User"; p.name = randomName (seed); return p;
}

Preset randomSound (uint32_t seed, bool heavy)
{
    Rng r; r.seed (seed); const auto& bank = factoryPresets();
    std::vector<int> pool; for (int i = 0; i < (int) bank.size(); ++i) if (! heavy || bank[(size_t) i].values[(size_t) (kTec + T_On)] > 0.5f) pool.push_back (i);
    const auto pick = [&] { return pool[r.next() % (uint32_t) pool.size()]; };
    const int a = pick(); int b = pick(); for (int k = 0; k < 8 && b == a; ++k) b = pick();
    Preset p = bank[(size_t) a]; const auto& q = bank[(size_t) b].values; auto& v = p.values;
    const auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) if (! isGlobalSetting (i)) v[(size_t) i] = q[(size_t) i]; };
    // Objects change parents one by one, at least one stays and never more than four sound together.
    int on = 0; for (int e = 0; e < kNumEngines; ++e) { if (r.uni() < 0.5f && q[(size_t) ep (e, C_On)] > 0.5f) take (engineBase (e), kEngineCount[e]); on += v[(size_t) ep (e, C_On)] > 0.5f; }
    for (int e = kNumEngines - 1; e >= 0 && on > 4; --e) if (v[(size_t) ep (e, C_On)] > 0.5f && v[(size_t) ep (e, C_Trig)] < 0.5f) { v[(size_t) ep (e, C_On)] = 0; --on; }
    if (r.uni() < 0.5f) take (kPhys, kNumPhys);
    if (r.uni() < 0.5f) take (kFx, kNumFx);
    if (r.uni() < 0.5f && q[(size_t) (kTec + T_On)] > 0.5f)          // the movement of the fault comes from one parent, ground and structure from the other
        for (int i : { (int) T_Plate, (int) T_Cascade, (int) T_Rough, (int) T_Strain, (int) T_Judder, (int) T_JRate, (int) T_JChar, (int) T_JTone, (int) T_JHold }) v[(size_t) (kTec + i)] = q[(size_t) (kTec + i)];
    mutate (p, r, 0.55f, RandomScope::All);
    p.category = "User"; p.name = randomName (seed); return p;
}

bool autoLevel (Preset& p)
{
    constexpr double sr = 24000; TectonEngine e; e.prepare (sr);
    p.values[(size_t) (kTec + T_Level)] = 0; apply (p, e, false); e.setParam (kMaster, -24); e.reset(); e.handleMidi (0x90, 48, 105);
    OnePole hp[2]; for (auto& h : hp) h.setCutoff (60, (float) sr); const bool heavy = p.values[(size_t) (kTec + T_On)] > 0.5f;
    float L[240], R[240]; double run = 0, best = 0; float peak = 0; const int blocks = heavy ? 900 : 500; std::vector<double> w ((size_t) blocks);      // 9 s: long enough to hear a rupture
    for (int b = 0; b < blocks; ++b)
    {
        e.process (L, R, 240); double s = 0; for (int i = 0; i < 240; ++i) { const float x = hp[0].hp (L[i]), y = hp[1].hp (R[i]); s += 0.5 * (x * x + y * y); peak = std::max (peak, std::max (std::fabs (L[i]), std::fabs (R[i]))); }
        w[(size_t) b] = s; run += s; if (b >= 40) run -= w[(size_t) (b - 40)]; best = std::max (best, run);
    }
    const double lu = 10 * std::log10 (best / 9600 + 1e-14) + 24, pk = 20 * std::log10 (peak + 1e-9) + 24;
    if (lu < -62) return false;
    p.values[(size_t) (kTec + T_Level)] = paramTable()[(size_t) (kTec + T_Level)].legal ((float) std::min ((heavy ? -17.0 : -20.0) - lu, (heavy ? 1.5 : -3.0) - pk)); return true;
}

Preset makeRandomSound (uint32_t seed, bool heavy) { Preset p; for (uint32_t k = 0; k < 5; ++k) { p = randomSound (seed + k * 7919u, heavy); if (autoLevel (p)) break; } return p; }
Preset makeVariation (const Preset& base, uint32_t seed, float amount, RandomScope scope)
{ for (uint32_t k = 0; k < 5; ++k) { Preset p = randomVariation (base, seed + k * 7919u, amount, scope); if (autoLevel (p)) return p; } return base; }
} // namespace tecton
