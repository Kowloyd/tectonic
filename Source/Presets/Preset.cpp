#include "Preset.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <locale>
#include <sstream>

namespace tecton
{
Preset::Preset()
{
    for (auto& d : paramTable()) values.push_back (d.def);
    for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < kNumSteps; ++s) for (int f = 0; f < kStepFields; ++f) step (l, s, f) = stepFieldInfo (f).def;
}
bool isGlobalSetting (int i)
{
    if (i == kMaster || (i >= kPerf && i < kPerf + kNumPerf)) return true;
    const int v = i - kVoice; return v == V_Mpe || v == V_MpeCh || v == V_MpeBend || v == V_Bend || v == V_VelCurve;
}
Preset capture (const TectonEngine& e)
{
    Preset p;
    for (int i = 0; i < kNumParams; ++i) p.values[(size_t) i] = e.getParam (i);
    for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < kNumSteps; ++s) for (int f = 0; f < kStepFields; ++f) p.step (l, s, f) = e.pattern.get (l, s, f);
    return p;
}
void apply (const Preset& p, TectonEngine& e, bool globals)
{
    for (int i = 0; i < kNumParams; ++i) if (globals || ! isGlobalSetting (i)) e.setParam (i, p.values[(size_t) i]);
    for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < kNumSteps; ++s) for (int f = 0; f < kStepFields; ++f) e.pattern.set (l, s, f, p.step (l, s, f));
}

namespace
{
/** Locale-independent number parsing: hosts may switch the C locale to a decimal comma. */
bool parseNumber (const std::string& s, float& out)
{
    std::istringstream is (s); is.imbue (std::locale::classic()); double v;
    if (! (is >> v)) return false;
    out = (float) v; return true;
}
std::string num (float v) { std::ostringstream o; o.imbue (std::locale::classic()); o.precision (9); o << v; return o.str(); }
}

std::string toText (const Preset& p)
{
    std::string s = "TECTON-PRESET 1\nname=" + p.name + "\ncategory=" + p.category + "\n";
    const auto& t = paramTable();
    for (int i = 0; i < kNumParams; ++i) s += t[(size_t) i].id + "=" + num (p.values[(size_t) i]) + "\n";
    for (int l = 0; l < kNumLanes; ++l) for (int k = 0; k < kNumSteps; ++k)
    {
        s += "step." + std::to_string (l) + "." + std::to_string (k) + "=";
        for (int f = 0; f < kStepFields; ++f) s += (f ? " " : "") + num (p.step (l, k, f));
        s += "\n";
    }
    return s;
}
bool fromText (const std::string& text, Preset& out)
{
    std::istringstream in (text); std::string line;
    if (! std::getline (in, line) || line.rfind ("TECTON-PRESET", 0) != 0) return false;
    Preset p;
    while (std::getline (in, line))
    {
        if (! line.empty() && line.back() == '\r') line.pop_back();
        const auto eq = line.find ('='); if (eq == std::string::npos) continue;
        const auto k = line.substr (0, eq), v = line.substr (eq + 1);
        if (k == "name") p.name = v;
        else if (k == "category") p.category = v;
        else if (k.rfind ("step.", 0) == 0)
        {
            const int l = std::atoi (k.c_str() + 5); const auto dot = k.find ('.', 5); if (dot == std::string::npos) continue;
            const int st = std::atoi (k.c_str() + dot + 1); if (l < 0 || l >= kNumLanes || st < 0 || st >= kNumSteps) continue;
            std::istringstream vs (v); std::string tok; for (int f = 0; f < kStepFields && vs >> tok; ++f) { float x; if (parseNumber (tok, x)) p.step (l, st, f) = clampf (sane (x), stepFieldInfo (f).mn, stepFieldInfo (f).mx); }
        }
        else if (const int i = findParam (k); i >= 0) { float x; if (parseNumber (v, x)) p.values[(size_t) i] = paramTable()[(size_t) i].legal (x); }
    }
    out = std::move (p); return true;
}

const std::vector<std::string>& presetCategories()
{
    static const std::vector<std::string> c { "Metallic Percussion", "Resonant Objects", "Springs & Tension", "Glass & Ceramic", "Cinematic Textures", "Rhythmic Machines", "Experimental", "Hybrid Instruments" };
    return c;
}

namespace
{
const char* const kBank =
#include "FactoryBank.inc"
;
const float kTrim[] = {
#include "FactoryTrim.inc"
};
std::vector<std::string> split (const std::string& s, char c) { std::vector<std::string> v; std::string t; std::istringstream is (s); while (std::getline (is, t, c)) v.push_back (t); return v; }
std::vector<std::string>& errors() { static std::vector<std::string> e; return e; }

/** Reader for the compact notation of FactoryBank.inc (explained in docs/PRESETS.md). */
Preset parse (const std::string& name, const std::string& category, const std::string& body)
{
    Preset p; p.name = name; p.category = category;
    const auto fail = [&] (const std::string& t) { errors().push_back (name + ": " + t); };
    const auto put = [&] (const std::string& id, float v) { const int i = findParam (id); if (i < 0) { fail (id); return; } const auto& d = paramTable()[(size_t) i]; if (v < d.mn - 1.0e-4f || v > d.mx + 1.0e-4f) fail (id + " out of range"); p.values[(size_t) i] = d.legal (v); };
    const auto number = [&] (const std::string& s) { float x = 0; if (! parseNumber (s, x)) fail ("number " + s); return x; };
    put ("reso.on", 0);
    std::string section = "imp"; int routes = 0, slots = 0;
    static const std::string letters = "ISFRBM"; static const char* prefix[] = { "imp", "spr", "fric", "reso", "mem", "mot" };
    std::istringstream is (body); std::string t;
    while (is >> t)
    {
        const auto eq = t.find ('=');
        if (eq != std::string::npos) { put (section + "." + t.substr (0, eq), number (t.substr (eq + 1))); continue; }
        if (t == "P") { section = "phys"; continue; } if (t == "V") { section = "voice"; continue; } if (t == "X") { section = "fx"; continue; }
        if (t == "T") { section = "tec"; put ("tec.on", 1); continue; }
        if (t == "Q") { section = "seq"; put ("seq.on", 1); continue; } if (t == "O") { section = "mod"; continue; }
        if (t.size() == 2 && letters.find (t[0]) != std::string::npos) { section = prefix[letters.find (t[0])]; put (section + ".on", 1); put (section + ".model", (float) (t[1] - '0')); continue; }
        auto a = split (t, ':');
        if (a[0] == "rt" && a.size() >= 4 && routes < kNumRoutes)
        {
            const std::string r = "rt" + std::to_string (++routes) + "."; const auto src = letters.find (a[1][0]), dst = letters.find (a[1][2]), ty = std::string ("icnfrk").find (a[2][0]);
            if (src == std::string::npos || dst == std::string::npos || ty == std::string::npos) { fail (t); continue; }
            put (r + "on", 1); put (r + "src", (float) src); put (r + "dst", (float) dst); put (r + "type", (float) ty); put (r + "amt", number (a[3]));
            if (a.size() > 4) put (r + "cpl", number (a[4])); if (a.size() > 5) put (r + "fb", number (a[5])); if (a.size() > 6) put (r + "damp", number (a[6]));
        }
        else if (a[0] == "ms" && a.size() >= 3 && slots < kNumSlots)
        {
            static const std::vector<std::string> sn { "--", "L1", "L2", "E1", "E2", "R1", "R2", "SH", "MO", "VE", "PR", "TI", "BE", "KE", "WH", "EX", "m1", "m2", "m3", "m4", "p1", "p2", "p3", "p4", "p5", "p6", "p7", "p8", "ST", "RU" };
            const auto sd = split (a[1], '>'); int src = 0, dst = -1; for (int i = 0; i < (int) sn.size(); ++i) if (sn[(size_t) i] == sd[0]) src = i;
            const int want = sd[1] == "pitch" ? -2 : findParam (sd[1]); const auto& ds = modDestinations(); if (want != -1) for (int i = 1; i < (int) ds.size(); ++i) if (ds[(size_t) i] == want) dst = i;
            if (src == 0 || dst < 0) { fail (t); continue; }
            const std::string r = "ms" + std::to_string (++slots) + "."; put (r + "src", (float) src); put (r + "dst", (float) dst); put (r + "amt", number (a[2]));
            if (a.size() > 3) put (r + "pol", number (a[3])); if (a.size() > 4) put (r + "curve", number (a[4]));
        }
        else if (a[0].size() == 3 && a[0].substr (0, 2) == "ln" && a.size() >= 4)       // ln1:R:x..x:10[:dir]
        {
            const int l = a[0][2] - '1'; const std::string r = a[0] + "."; const auto e = letters.find (a[1][0]);
            if (l < 0 || l > 3 || a[2].empty() || a[2].size() > 16) { fail (t); continue; }
            put (r + "on", 1); put (r + "tgt", e == std::string::npos ? 6.0f : (float) e); put (r + "div", number (a[3])); put (r + "len", (float) a[2].size()); if (a.size() > 4) put (r + "dir", number (a[4]));
            for (int s = 0; s < (int) a[2].size(); ++s)
            {
                const char c = a[2][(size_t) s]; if (c == '.') continue;
                p.step (l, s, St_On) = 1; p.step (l, s, St_Vel) = c == 'X' ? 1.0f : c == 'o' ? 0.45f : 0.75f;
                if (c == '?') p.step (l, s, St_Prob) = 0.5f; if (c >= '2' && c <= '8') p.step (l, s, St_Ratchet) = (float) (c - '0');
            }
        }
        else if (a[0].size() == 3 && a[0].substr (0, 2) == "pt" && a.size() == 2)       // pt1:0,3,7 pitches for the active steps, in turn
        { const int l = a[0][2] - '1'; const auto v = split (a[1], ','); size_t k = 0; for (int s = 0; s < kNumSteps; ++s) if (p.step (l, s, St_On) > 0.5f) p.step (l, s, St_Pitch) = number (v[k++ % v.size()]); }
        else fail (t);
    }
    return p;
}
std::vector<Preset> build()
{
    std::vector<Preset> v; std::string cat; std::istringstream is (kBank); std::string line;
    while (std::getline (is, line))
    {
        if (line.empty()) continue;
        if (line[0] == '#') { cat = line.substr (1); continue; }
        const auto bar = line.find ('|'); if (bar == std::string::npos) { errors().push_back (line); continue; }
        auto p = parse (line.substr (0, bar), cat, line.substr (bar + 1));
        if (v.size() < std::size (kTrim)) { const auto i = (size_t) (kTec + T_Level); p.values[i] = paramTable()[i].legal (kTrim[v.size()]); }      // measured loudness correction
        v.push_back (std::move (p));
    }
    return v;
}
} // namespace
const std::vector<Preset>& factoryPresets() { static const auto v = build(); return v; }
std::vector<std::string> factoryErrors() { (void) factoryPresets(); return errors(); }
} // namespace tecton
