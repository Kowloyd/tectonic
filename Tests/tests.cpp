// Automated tests of the DSP core. No framework, deterministic, exit code = number of failures.
#include "../Source/Presets/Randomizer.h"
#include <cstdio>
#include <cstdlib>
#include <new>
#include <map>
#include <set>
#include <string>
using namespace tecton;

// Counts every heap allocation while `watching` is set.
static bool watching = false; static long allocations = 0;
void* operator new (std::size_t n) { if (watching) ++allocations; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

static int failures = 0, checks = 0;
#define CHECK(c, ...) do { ++checks; if (! (c)) { ++failures; std::printf ("    FAILED %s:%d  %s  ", __FILE__, __LINE__, #c); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

struct Rig
{
    TectonEngine e; double sr; std::vector<float> L, R;
    explicit Rig (double s = 48000) : sr (s) { e.prepare (s); for (int x : { X_RevOn, X_DlyOn }) e.setParam (kFx + x, 0); only ({}); e.reset(); }
    void only (std::initializer_list<int> g) { for (int k = 0; k < kNumEngines; ++k) e.setParam (engineBase (k) + C_On, 0); for (int k : g) e.setParam (engineBase (k) + C_On, 1); }
    Rig& set (const char* id, float v) { const int i = findParam (id); CHECK (i >= 0, "unknown %s", id); if (i >= 0) e.setParam (i, v); return *this; }
    void on (int n, int v = 100, int ch = 0) { e.handleMidi ((uint8_t) (0x90 | ch), (uint8_t) n, (uint8_t) v); }
    void off (int n, int ch = 0) { e.handleMidi ((uint8_t) (0x80 | ch), (uint8_t) n, 0); }
    void cc (int c, int v, int ch = 0) { e.handleMidi ((uint8_t) (0xB0 | ch), (uint8_t) c, (uint8_t) v); }
    void bend (int v14, int ch = 0) { e.handleMidi ((uint8_t) (0xE0 | ch), (uint8_t) (v14 & 127), (uint8_t) (v14 >> 7)); }
    void run (double sec, int block = 256) { const size_t a = L.size(), n = (size_t) (sec * sr); L.resize (a + n); R.resize (a + n); for (size_t i = 0; i < n; i += (size_t) block) e.process (L.data() + a + i, R.data() + a + i, (int) std::min<size_t> ((size_t) block, n - i)); }
    void clear() { L.clear(); R.clear(); }
    double rms (double from, double to) const { double s = 0; const size_t a = (size_t) (from * sr), b = std::min (L.size(), (size_t) (to * sr)); for (size_t i = a; i < b; ++i) s += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]); return std::sqrt (s / (double) std::max<size_t> (1, b - a)); }
    float peak() const { float p = 0; for (size_t i = 0; i < L.size(); ++i) p = std::max (p, std::max (std::fabs (L[i]), std::fabs (R[i]))); return p; }
    bool finite() const { for (size_t i = 0; i < L.size(); ++i) if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) return false; return true; }
};
static double goertzel (const std::vector<float>& x, size_t a, size_t n, double hz, double sr)
{
    double re = 0, im = 0; const double w = 2 * 3.14159265358979 * hz / sr;
    for (size_t i = 0; i < n && a + i < x.size(); ++i) { const double h = 0.5 - 0.5 * std::cos (2 * 3.14159265358979 * (double) i / (double) n); re += h * x[a + i] * std::cos (w * (double) i); im += h * x[a + i] * std::sin (w * (double) i); }
    return std::sqrt (re * re + im * im) / (double) n * 4;
}
/** Frequency of the strongest partial within +-60 cents of `hz`, in cents relative to it. */
static double centsOff (const std::vector<float>& x, size_t a, size_t n, double hz, double sr) { double best = -1, bc = 0; for (double c = -60; c <= 60; c += 1) { const double m = goertzel (x, a, n, hz * std::pow (2.0, c / 1200), sr); if (m > best) { best = m; bc = c; } } return bc; }
static double centroid (const std::vector<float>& x, double sr) { double a = 0, b = 0; for (double f = 60; f < 16000; f *= 1.12) { const double m = goertzel (x, 0, std::min<size_t> (x.size(), 12000), f, sr); a += m * std::log2 (f); b += m; } return std::exp2 (a / std::max (b, 1e-12)); }

static void testParameters()
{
    const auto& t = paramTable(); CHECK ((int) t.size() == kNumParams, "%d vs %d", (int) t.size(), kNumParams);
    std::set<std::string> ids;
    for (auto& d : t) { ids.insert (d.id); CHECK (d.mn < d.mx && d.def >= d.mn && d.def <= d.mx, "%s", d.id.c_str()); CHECK (! d.tip.empty(), "%s has no tooltip", d.id.c_str());
        for (float n : { 0.f, 0.25f, 0.5f, 1.f }) CHECK (std::fabs (d.toNorm (d.fromNorm (n)) - n) < 1e-3f, "%s", d.id.c_str()); }
    CHECK (ids.size() == t.size(), "duplicate ids");
    // Enum positions must match the table.
    const std::map<int, const char*> m { { ep (Impact, imp::Noise), "imp.noise" }, { ep (Spring, spr::Mat), "spr.mat" }, { ep (Friction, fric::Damp), "fric.damp" }, { ep (Resonator, reso::Pos), "reso.pos" }, { ep (Membrane, mem::Pos), "mem.pos" },
        { ep (Motion, mot::Det), "mot.det" }, { kPhys + PEnergy, "phys.energy" }, { kMacroAmt + 31, "macro.4energy" }, { kRoute + 95, "rt12.damp" }, { kMod + M_SHSrc, "mod.shsrc" }, { kSlot + 59, "ms12.curve" }, { kVoice + V_TimbAmt, "voice.tamt" },
        { kPerf + F_Hold, "perf.hold" }, { kSeq + Q_GSeed, "seq.gseed" }, { kLane + 23, "ln4.root" }, { kFx + X_SzMod, "fx.szmod" }, { kFx + X_TrOn, "fx.tr" }, { kFx + X_SatOn, "fx.sat" }, { kFx + X_DlyMix, "fx.dlymix" }, { kTec + T_Level, "tec.level" }, { kMaster, "master.vol" } };
    for (auto& [i, id] : m) CHECK (t[(size_t) i].id == id, "%d is %s, expected %s", i, t[(size_t) i].id.c_str(), id);
}
static void testTuning()
{
    const int eng[] = { Impact, Spring, Resonator, Membrane }; const char* nm[] = { "imp", "spr", "reso", "mem" }; const int md[] = { 1, 4, 0, 0 };
    for (int k = 0; k < 4; ++k) for (int note : { 48, 60, 72 }) for (double sr : { 44100.0, 96000.0 })
    {
        Rig r (sr); r.only ({ eng[k] }); const std::string p = nm[k]; r.set ((p + ".model").c_str(), (float) md[k]);
        if (k == 0) r.set ("imp.dec", 6); if (k == 1) r.set ("spr.nonl", 0).set ("spr.inst", 0).set ("spr.mat", 0); if (k == 2) r.set ("reso.inst", 0).set ("reso.geo", 0);
        if (k == 3) r.set ("mem.inst", 0).set ("mem.res", 8).set ("mem.mat", 0).set ("mem.pos", 0.1f);
        r.on (note, k == 3 ? 25 : 60); r.run (1.6);       // soft: a strongly moving skin is meant to be sharp
        const double hz = 440 * std::pow (2.0, (note - 69) / 12.0) , c = centsOff (r.L, (size_t) (0.5 * sr), (size_t) sr, hz, sr);
        CHECK (std::fabs (c) <= (k == 1 || k == 3 ? 8 : 5), "%s note %d at %.0f Hz is %.0f cents off", nm[k], note, sr, c);
    }
    { Rig r; r.only ({ Resonator }); r.set ("reso.geo", 0).set ("reso.inst", 0); r.bend (16383); r.on (60); r.run (1.6); CHECK (std::fabs (centsOff (r.L, 24000, 48000, 293.66, 48000)) <= 4, "pitch bend"); }
    { Rig r; r.only ({ Resonator }); r.set ("reso.geo", 0).set ("reso.inst", 0).set ("reso.inh", 0); for (int n : { 60, 64, 67 }) r.on (n); r.run (1.6); for (double f : { 261.63, 329.63, 392.0 }) CHECK (goertzel (r.L, 24000, 48000, f, 48000) > 4 * goertzel (r.L, 24000, 48000, f * 1.03, 48000), "chord tone %.0f", f); }
}
static void testDecay()
{
    for (int k : { (int) Impact, (int) Spring, (int) Resonator, (int) Membrane })
    { Rig r; r.only ({ k }); r.set ("mem.mat", 0); r.on (55); r.run (0.3); const double held = r.rms (0.1, 0.3); r.off (55); r.run (0.3);
      CHECK (r.rms (0.35, 0.6) > held * 0.05, "%s was cut off by Note Off", engineName (k)); r.run (45); CHECK (r.rms (40, 45) < 1e-4, "%s never ends", engineName (k)); CHECK (r.e.activeVoices.load() == 0, "%s voice not freed", engineName (k)); }
    { Rig a, b; a.only ({ Resonator }); b.only ({ Resonator }); b.set ("phys.damp", 0.9f); a.on (60); b.on (60); a.run (2); b.run (2); CHECK (b.rms (1, 2) < a.rms (1, 2) * 0.6, "global damping"); }
    { Rig r; r.only ({ Friction }); r.on (55); r.run (4); CHECK (r.rms (3, 4) > 0.3 * r.rms (1, 2) && r.rms (3, 4) > 1e-3, "friction must sustain: %.5f", r.rms (3, 4)); r.off (55); r.run (6); CHECK (r.rms (9, 10) < 1e-3, "friction must stop"); }
}
static void testObjects()
{
    // Every object of every engine must sound, and differ from its siblings in spectrum.
    for (int k = 0; k < kNumEngines; ++k)
    {
        const int n = (int) paramTable()[(size_t) (engineBase (k) + C_Model)].choices.size(); std::vector<std::vector<double>> spec;
        for (int m = 0; m < n; ++m)
        {
            Rig r; r.only ({ k }); r.e.setParam (engineBase (k) + C_Model, (float) m); r.on (57); r.run (1.5); CHECK (r.rms (0, 1.5) > 5e-4, "%s model %d silent", engineName (k), m);
            std::vector<double> s; double t = 0; for (double f = 80; f < 12000; f *= 1.06) { s.push_back (goertzel (r.L, 1000, 40000, f, 48000)); t += s.back(); } for (auto& v : s) v /= t; spec.push_back (s);
        }
        for (int a = 0; a < n; ++a) for (int b = a + 1; b < n; ++b) { double d = 0; for (size_t i = 0; i < spec[0].size(); ++i) d += std::fabs (spec[(size_t) a][i] - spec[(size_t) b][i]); CHECK (d > 0.25, "%s models %d and %d sound alike (%.2f)", engineName (k), a, b, d); }
    }
    // Strike position changes the spectrum; velocity brightens; tension raises the pitch.
    { double c[2]; int i = 0; for (float p : { 0.0f, 0.5f }) { Rig r; r.only ({ Impact }); r.set ("imp.var", 0).set ("imp.model", 1).set ("imp.pos", p).set ("imp.noise", 0); r.on (60); r.run (0.5); c[i++] = goertzel (r.L, 2000, 20000, 261.63, 48000) / goertzel (r.L, 2000, 20000, 261.63 * 2.756, 48000); } CHECK (std::fabs (std::log (c[0] / c[1])) > 0.7, "strike position: %.3f %.3f", c[0], c[1]); }
    { double c[2], l[2]; int i = 0; for (int v : { 20, 127 }) { Rig r; r.only ({ Impact }); r.set ("imp.var", 0); r.on (60, v); r.run (0.5); l[i] = r.rms (0, 0.5); c[i++] = centroid (r.L, 48000); } CHECK (l[1] > 3 * l[0], "velocity"); CHECK (c[1] > c[0], "velocity brightness %.0f %.0f", c[0], c[1]); }
    { Rig r; r.only ({ Spring }); r.set ("spr.model", 4).set ("spr.nonl", 0).set ("spr.inst", 0).set ("phys.tens", 1).set ("spr.mat", 0); r.on (60, 60); r.run (1.6); CHECK (std::fabs (centsOff (r.L, 24000, 48000, 261.63 * std::sqrt (2.0), 48000)) < 12, "pitch ~ sqrt(tension)"); }
}
static void testMotion()
{
    std::vector<float> a; for (int i = 0; i < 2; ++i) { Rig r; r.only ({ Motion }); if (i) { r.on (40); r.run (0.2); r.e.reset(); r.clear(); } r.on (60); r.run (2); if (i == 0) a = r.L; else CHECK (a == r.L, "deterministic mode must repeat exactly"); }
    { Rig r; r.only ({ Motion }); r.set ("mot.det", 0).set ("mot.rand", 0.8f).set ("reso.on", 0); r.on (62); r.run (0.5); r.off (62); r.e.allNotesOff (true); r.clear(); r.on (60); r.run (2); CHECK (a != r.L, "random mode must vary"); }
    // Synchronised gears: strongest onsets on the 1/16 grid at 120 BPM (125 ms).
    { Rig r; r.only ({ Motion }); r.set ("mot.model", 5).set ("mot.sync", 1).set ("mot.div", 10).set ("mot.dens", 0).set ("mot.rand", 0).set ("mot.damp", 1).set ("mot.fric", 0); r.on (60); r.run (4); int on = 0, bad = 0; float pv = 0; size_t last = 0;
      for (size_t i = 0; i + 240 < r.L.size(); i += 240) { float p = 0; for (size_t k = 0; k < 240; ++k) p = std::max (p, std::fabs (r.L[i + k])); if (p > 0.01f && p > 3 * pv && i - last > 2400) { ++on; const double g = (double) i / 6000.0; if (std::fabs (g - std::round (g)) > 0.09) ++bad; last = i; } pv = p; } CHECK (on >= 6 && bad == 0, "%d onsets, %d off the grid", on, bad); }
}
static void testVoices()
{
    { Rig r; r.only ({ Resonator }); for (int i = 0; i < 24; ++i) r.on (40 + i); r.run (0.1); CHECK (r.e.activeVoices.load() == 16, "%d voices", r.e.activeVoices.load()); CHECK (r.finite() && r.peak() <= 0.981f, "peak %.2f", r.peak()); }
    { Rig r; r.only ({ Resonator }); r.set ("voice.max", 4); for (int i = 0; i < 9; ++i) { r.on (40 + i); r.run (0.02); } CHECK (r.e.activeVoices.load() == 4, "limit"); }
    { Rig r; r.only ({ Resonator }); r.set ("voice.max", 1).set ("voice.steal", 3); r.on (60); r.run (0.05); r.on (72); r.run (0.05); CHECK (r.e.voice (0).info.note == 60, "never steal"); }
    { Rig r; r.only ({ Resonator }); r.set ("voice.mode", 2); r.on (60); r.run (0.1); r.on (64); r.run (0.1); CHECK (r.e.activeVoices.load() == 1 && r.e.voice (0).info.note == 64, "legato"); r.off (64); r.run (0.05); CHECK (r.e.voice (0).info.note == 60 && r.e.voice (0).gate, "back to held note"); r.off (60); r.run (0.05); CHECK (! r.e.voice (0).gate, "released"); }
    { Rig r; r.only ({ Resonator }); r.set ("voice.mode", 3).set ("voice.uni", 5); r.on (60); r.run (0.05); CHECK (r.e.activeVoices.load() == 5, "unison"); r.off (60); r.run (0.05); for (int i = 0; i < 5; ++i) CHECK (! r.e.voice (i).gate, "unison release"); }
    { Rig r; r.only ({ Resonator }); r.set ("voice.mode", 4).set ("voice.chord", 5); r.on (60); r.run (0.05); CHECK (r.e.activeVoices.load() == 4, "chord"); r.off (60); r.run (0.05); for (int i = 0; i < 4; ++i) CHECK (! r.e.voice (i).gate, "chord release"); }
    { Rig r; r.only ({ Resonator }); r.cc (64, 127); r.on (60); r.run (0.05); r.off (60); r.run (0.05); CHECK (r.e.voice (0).gate, "hold"); r.cc (64, 0); r.run (0.05); CHECK (! r.e.voice (0).gate, "hold released"); }
    { Rig r; r.only ({ Resonator }); r.set ("voice.max", 1); r.on (60); r.run (0.05); r.on (62); r.off (62); r.off (60); r.run (0.1); CHECK (! r.e.voice (0).gate, "note off during a steal must not hang"); }
    // Stealing must not click: no jump larger than the signal itself makes.
    { Rig r; r.only ({ Resonator }); r.set ("reso.bright", 0).set ("voice.max", 1); r.on (48); r.run (0.3); float a = 0, b = 0; for (size_t i = 10000; i < r.L.size(); ++i) a = std::max (a, std::fabs (r.L[i] - r.L[i - 1])); const size_t n = r.L.size(); r.on (55, 60); r.run (0.008); for (size_t i = n; i < r.L.size(); ++i) b = std::max (b, std::fabs (r.L[i] - r.L[i - 1])); CHECK (b < a * 4 + 0.01f, "click %.4f vs %.4f", b, a); }
}
static void testMidi()
{
    // MPE: two notes with separate bends.
    { Rig r; r.only ({ Resonator }); r.set ("voice.mpe", 1).set ("reso.geo", 0).set ("reso.inst", 0).set ("voice.spread", 0); r.on (60, 100, 1); r.on (67, 100, 2); r.bend (8192 + 8191 * 2 / 48, 1); r.run (1.8);
      CHECK (std::fabs (centsOff (r.L, 36000, 40000, 293.66, 48000)) <= 5, "bent note"); CHECK (std::fabs (centsOff (r.L, 36000, 40000, 392.0, 48000)) <= 5, "other note stays"); }
    { Rig r; r.cc (101, 0); r.cc (100, 6); r.cc (6, 8); CHECK (r.e.getParam (kVoice + V_Mpe) == 1 && r.e.getParam (kVoice + V_MpeCh) == 8, "MPE configuration message"); r.cc (101, 0, 1); r.cc (100, 0, 1); r.cc (6, 24, 1); CHECK (r.e.getParam (kVoice + V_MpeBend) == 24, "MPE bend range"); }
    { double l[2]; for (int i = 0; i < 2; ++i) { Rig r; r.only ({ Friction }); r.set ("voice.mpe", 1).set ("fric.pres", 0.1f); r.on (60, 100, 3); r.e.handleMidi (0xD3, i ? 127 : 0, 0); r.run (1.5); l[i] = r.rms (0.8, 1.5); } CHECK (l[1] > 1.3 * l[0], "pressure drives friction: %.4f %.4f", l[0], l[1]); }
    { Rig r; r.set ("voice.mpe", 1); r.only ({ Resonator }); r.on (60, 100, 1); r.on (62, 100, 2); r.cc (74, 127, 1); r.run (0.2); CHECK (r.e.voice (0).timbreTarget > 0.99f && r.e.voice (1).timbreTarget == 0.5f, "timbre per note"); }
    { Rig r; const int p = findParam ("imp.dec"); r.e.learnTarget = p; r.cc (21, 127); CHECK (r.e.getParam (p) == 30 && r.e.ccMap[21] == p, "MIDI learn"); TectonEngine::Change c; CHECK (r.e.changes.pop (c) && c.param == p, "host is notified"); r.cc (1, 64); CHECK (r.e.getParam (kPerf + F_Motion) > 0.4f, "mod wheel"); }
}
static void testMatrix()
{
    const char* ty[] = { "impulse", "continuous", "noise", "friction", "resonant", "collision" };
    for (int t = 0; t < 6; ++t)          // the target has no note trigger, so it can only sound through the route
    {
        Rig r; r.only ({ Impact, Resonator }); r.set ("imp.level", -60).set ("imp.dec", 3).set ("reso.trig", 0).set ("rt1.type", (float) t).set ("rt1.amt", 0.8f); r.on (60); r.run (0.6); CHECK (r.rms (0, 0.6) < 1e-6, "must be silent without a route");
        r.e.allNotesOff (true); r.clear(); r.set ("rt1.on", 1); r.on (60); r.run (0.6); CHECK (r.rms (0, 0.6) > 1e-3, "%s: %.6f", ty[t], r.rms (0, 0.6));
    }
    { Rig r; r.only ({ Motion, Impact }); r.set ("mot.level", -60).set ("imp.trig", 0).set ("rt4.on", 1); r.on (60); r.run (1.5); CHECK (r.rms (0, 1.5) > 1e-3, "MOTION triggers IMPACT"); }
    { Rig a, b; for (auto* r : { &a, &b }) { r->only ({ Spring, Resonator }); r->set ("rt6.on", 1).set ("rt6.amt", 0); } b.set ("rt6.cpl", 1); a.on (60); b.on (60); a.run (0.5); b.run (0.5); CHECK (a.L != b.L, "coupling"); }
    { Rig a, b; for (auto* r : { &a, &b }) { r->only ({ Resonator }); r->set ("rt7.on", 1); } b.set ("rt7.amt", 1); a.set ("rt7.amt", 0); for (auto* r : { &a, &b }) { r->on (48); r->on (60); r->run (0.5); } CHECK (a.L != b.L, "voices hear each other"); }
}
static void testFeedback()
{
    // All routes at full strength and full feedback, no damping, extreme physics, 20 s, several sample rates.
    for (double sr : { 44100.0, 192000.0 }) for (float inst : { 0.0f, 1.0f })
    {
        Rig r (sr); r.only ({ 0, 1, 2, 3, 4, 5 }); r.set ("phys.damp", 0).set ("phys.energy", 1).set ("phys.inst", inst).set ("phys.elas", 1).set ("spr.nonl", 1).set ("master.vol", -40);
        for (int k = 0; k < kNumRoutes; ++k) { const int b = kRoute + k * kRouteFields; for (int f : { (int) R_On, (int) R_Amt, (int) R_Couple, (int) R_Fb }) r.e.setParam (b + f, 1); r.e.setParam (b + R_Damp, 0); r.e.setParam (b + R_Type, (float) (k % 6)); }
        r.on (36, 127); r.on (60, 127); r.on (84, 127); r.run (3); const double early = r.rms (1, 3); r.run (sr > 1e5 ? 5 : 17); const double late = r.rms (sr > 1e5 ? 6 : 15, sr > 1e5 ? 8 : 20);
        CHECK (r.finite(), "not finite"); CHECK (late < early * 3 + 1e-4, "energy grows: %.5f -> %.5f at %.0f", early, late, sr); for (int i = 0; i < 3; ++i) CHECK (r.e.voice (i).loud < 60, "voice level %.1f", r.e.voice (i).loud);
    }
}
static void testRandomised()
{
    // 120 random settings of every parameter: always finite, always limited.
    Rng q; q.seed (2024); const double rates[] = { 44100, 48000, 88200, 96000, 176400, 192000 };
    for (int t = 0; t < 120; ++t)
    {
        Rig r (rates[t % 6]); for (int i = 0; i < kNumParams; ++i) if (i != kMaster && i != kVoice + V_Max) r.e.setParam (i, paramTable()[(size_t) i].fromNorm (q.uni()));
        for (int l = 0; l < 4; ++l) for (int s = 0; s < 16; ++s) for (int f = 0; f < kStepFields; ++f) r.e.pattern.set (l, s, f, lerp (stepFieldInfo (f).mn, stepFieldInfo (f).mx, q.uni()));
        r.e.setTransport (60 + 100 * q.uni(), true, 0, false); for (int k = 0; k < 4; ++k) { r.on (30 + (int) (q.uni() * 60), 1 + (int) (q.uni() * 126)); r.run (0.12, 1 + (int) (q.uni() * 700)); }
        CHECK (r.finite() && r.peak() <= 0.981f, "setting %d: peak %.2f", t, r.peak());
    }
}
static void testTectonics()
{
    // The fault behaves like one: many small ruptures, few large ones, and more of the large ones with more cascade.
    int small[2] = { 0, 0 }, large[2] = { 0, 0 };
    for (int k = 0; k < 2; ++k) { Fault f; f.start (5); for (int i = 0; i < 1500 * 120; ++i) { f.tick (0.25f, k ? 0.88f : 0.5f, 0.5f, 0, 7, 32 / 48000.0f); for (int e = 0; e < f.numEvents; ++e) ++(f.events[(size_t) e].main ? large : small)[k]; } }
    CHECK (small[1] > 5 * large[1] && large[1] >= 3 && large[1] > large[0] + 5, "small %d %d, large %d %d", small[0], small[1], large[0], large[1]);
    { Fault f; f.start (9); int n = 0; float t = 0, prev = 0; std::vector<float> gaps; for (int i = 0; i < 1500 * 40; ++i) { f.tick (0.2f, 0.7f, 0.5f, 1, 7.4f, 32 / 48000.0f); t += 32 / 48000.0f; for (int e = 0; e < f.numEvents; ++e) if (f.events[(size_t) e].main) { ++n; gaps.push_back (t - prev); prev = t; } }
      int even = 0; for (float g : gaps) even += g > 0.1f && g < 0.17f; CHECK (n > 20 && even > n / 2 && even < n, "judder: %d jerks, %d at the set rate", n, even); }
    { int n[2]; for (int k = 0; k < 2; ++k) { Fault f; f.start (9); n[k] = 0; for (int i = 0; i < 1500 * 60; ++i) { f.tick (0.2f, 0.7f, 0.5f, 1, k ? 12.0f : 3.0f, 32 / 48000.0f); } f.start (9); float gap = 0, best = 0; int c = 0; for (int i = 0; i < 1500 * 60; ++i) { f.tick (0.2f, 0.7f, 0.5f, 1, k ? 12.0f : 3.0f, 32 / 48000.0f); gap += 32 / 48000.0f; for (int e = 0; e < f.numEvents; ++e) if (f.events[(size_t) e].main) { if (gap < 0.5f) { best += gap; ++c; } gap = 0; } } n[k] = (int) (1000 * best / std::max (1, c)); } CHECK (n[0] > 280 && n[0] < 370 && n[1] > 70 && n[1] < 100, "pulse speed: %d ms at 3 Hz, %d ms at 12 Hz", n[0], n[1]); }
    { Fault f; f.start (9); int late = 0; for (int i = 0; i < 1500 * 60; ++i) { f.tick (0.2f, 0.7f, 0.5f, 1, 7, 32 / 48000.0f, true); if (i > 1500 * 50) for (int e = 0; e < f.numEvents; ++e) late += f.events[(size_t) e].main; } CHECK (late > 55 && late < 85, "endless pulse: %d jerks in the last 10 s", late); }
    // One held key keeps changing: no two seconds have the same spectrum. After release it comes to rest.
    Rig r; r.only ({ Impact, Friction }); r.set ("tec.on", 1).set ("tec.struct", 0.6f).set ("tec.weight", 0.6f).set ("tec.dens", 0.5f).set ("tec.drift", 0.6f); r.on (36); r.run (24); CHECK (r.finite() && r.peak() <= 0.981f, "level");
    std::vector<std::vector<double>> sp; for (int w = 2; w < 23; w += 3) { std::vector<double> v; double t = 0; for (double hz = 30; hz < 8000; hz *= 1.15) { v.push_back (goertzel (r.L, (size_t) (w * 48000), 40000, hz, 48000)); t += v.back(); } for (auto& x : v) x /= t; sp.push_back (v); }
    for (size_t a = 1; a < sp.size(); ++a) { double d = 0; for (size_t i = 0; i < sp[a].size(); ++i) d += std::fabs (sp[a][i] - sp[a - 1][i]); CHECK (d > 0.15, "stands still at %d s (%.2f)", (int) a * 3, d); }
    r.off (36); r.run (60); CHECK (r.rms (80, 84) < 1e-3 && r.e.activeVoices.load() == 0, "never comes to rest: %.5f, %d", r.rms (80, 84), r.e.activeVoices.load());
}
static void testRealtime()
{
    // Everything on, notes, controllers, sequencer, stealing: the audio path must never touch the heap.
    Rig r; r.only ({ 0, 1, 2, 3, 4, 5 }); for (int k = 0; k < kNumRoutes; ++k) r.e.setParam (kRoute + k * kRouteFields, 1); for (int x : { X_RevOn, X_DlyOn, X_SatOn, X_SpOn, X_TrOn }) r.e.setParam (kFx + x, 1);
    r.set ("tec.on", 1).set ("tec.judder", 0.6f).set ("tec.struct", 1).set ("tec.drift", 1).set ("tec.weight", 1); r.set ("seq.on", 1).set ("seq.gen", 1).set ("ms1.src", 1).set ("ms1.dst", 5).set ("ms1.amt", 0.4f); float a[512], b[512]; watching = true;
    for (int i = 0; i < 200; ++i) { r.on (36 + i % 40, 90); if (i % 3 == 0) r.off (36 + i % 40); r.cc (1, i % 128); r.bend (i * 40); r.e.process (a, b, 512); if (i == 150) r.e.requestReset(); } watching = false;
    CHECK (allocations == 0, "%ld allocations in the audio callback", allocations);
}
static void testBlocks()
{
    std::vector<float> ref; for (int b : { 32, 1, 7, 64, 441, 2048 }) { Rig r; apply (factoryPresets()[199], r.e, false); r.e.reset(); r.on (60); r.run (0.7, b); if (ref.empty()) ref = r.L; else CHECK (ref == r.L, "block size %d changes the sound", b); }
    { Rig r; for (double sr : { 44100.0, 192000.0, 48000.0 }) { r.sr = sr; r.e.prepare (sr); r.only ({ Resonator }); r.on (60); r.clear(); r.run (0.3); CHECK (r.finite() && r.rms (0, 0.3) > 1e-3, "after a change to %.0f Hz", sr); } }
    { Rig r; r.only ({ Resonator }); r.on (60); std::vector<float> m (4800); r.e.process (m.data(), nullptr, 4800); double s = 0; for (float v : m) s += v * v; CHECK (s > 1e-3, "mono output"); }
}
static void testModulation()
{
    for (int src = 1; src < kNumModSources; ++src)
    {
        Rig r; r.only ({ Resonator, Motion }); r.set ("tec.on", src >= MS_Stress).set ("tec.plate", 0.8f).set ("mot.level", -60).set ("ms1.dst", 1).set ("ms1.amt", 0.5f).set ("ms1.src", (float) src).set ("macro.1", 0.5f).set ("macro.2", 0.5f).set ("macro.3", 0.5f).set ("macro.4", 0.5f).set ("perf.motion", 0.5f);
        for (int p = 0; p < 32; ++p) r.e.setParam (kMacroAmt + p, 0); for (int p = 0; p < 8; ++p) r.e.setParam (kPhys + p, 0.6f);
        r.bend (12000); r.e.handleMidi (0xD0, 90, 0); r.on (67); if (src == MS_Timbre) { r.set ("voice.mpe", 1); r.e.allNotesOff (true); r.run (0.01); r.cc (74, 120, 1); r.on (67, 100, 1); }
        Rig z; z.only ({ Resonator, Motion }); z.set ("ms1.amt", 0); (void) z; r.run (0.8); bool any = false; for (int i = 0; i < 16; ++i) if (r.e.voice (i).isActive()) any |= std::fabs (r.e.voice (i).src[src]) > 0.001f; CHECK (any, "source %s is dead", modSourceNames()[(size_t) src].c_str());
    }
    // Every destination changes the output.
    const auto& ds = modDestinations(); const auto& nm = modDestinationNames(); CHECK (ds.size() == nm.size(), "names");
    for (size_t d = 1; d < ds.size(); ++d)
    {
        std::vector<float> out[2]; int e = -1; for (int k = 0; k < kNumEngines; ++k) if (ds[d] >= engineBase (k) && ds[d] < engineBase (k) + kEngineCount[k]) e = k;
        for (int i = 0; i < 2; ++i)
        {
            Rig r; if (e >= 0) r.only ({ e }); else r.only ({ 0, 1, 2, 3, 4, 5 }); r.set ("fx.rev", 1).set ("fx.dly", 1).set ("fx.sat", 1).set ("fx.sp", 1).set ("mem.etype", 0).set ("fx.dlysync", 0).set ("fx.dlytime", 0.05f).set ("tec.on", ds[d] >= kTec).set ("tec.judder", 1).set ("tec.plate", 0.8f); for (int k = 0; k < 6; ++k) { r.e.setParam (engineBase (k) + C_Dly, 0.5f); r.e.setParam (engineBase (k) + C_LDepth, 0.2f); }
            r.set ("voice.trans", 0).set ("reso.exc", 0.3f).set ("mot.sync", 0).set ("ms1.src", MS_Vel).set ("ms1.dst", (float) d).set ("ms1.amt", i ? (ds[d] >= 0 && paramTable()[(size_t) ds[d]].toNorm (paramTable()[(size_t) ds[d]].def) < 0.5f ? 0.45f : -0.45f) : 0).set ("imp.var", 0.3f); r.on (60); r.run (ds[d] >= kTec ? 3 : 0.7); out[i] = r.L;
        }
        CHECK (out[0] != out[1], "target %s has no effect", nm[d].c_str());
    }
}
static void testEveryParameter()
{
    // No decorative controls: changing any sound parameter must change the output.
    std::vector<std::string> dead;
    const auto play = [] (int idx, float v, int e)
    {
        Rig r; if (e >= 0) r.only ({ e }); else r.only ({ 0, 1, 2, 3, 4, 5 }); if (e >= 0) r.e.setParam (engineBase (3) + C_On, e == 3 || idx == engineBase (e) + C_Solo);
        for (int x : { X_RevOn, X_DlyOn, X_SatOn, X_SpOn, X_TrOn, X_SzOn }) r.e.setParam (kFx + x, 1); r.set ("fx.szmove", 0.3f).set ("fx.szmod", 0.3f).set ("fx.dlysync", 0).set ("fx.dlytime", 0.06f).set ("mot.rand", 0.5f).set ("fx.trsus", 0.3f);
        for (int k = 0; k < 6; ++k) { const int b = engineBase (k); r.e.setParam (b + C_LDepth, 0.4f); r.e.setParam (b + C_Dly, 0.3f); r.e.setParam (b + C_Atk, 0.02f); } r.set ("reso.exc", 0.5f);
        for (int k = 0; k < kNumRoutes; ++k) r.e.setParam (kRoute + k * kRouteFields, e < 0 ? 1.0f : 0.0f);
        r.set ("macro.1", 0.5f).set ("macro.2", 0.5f).set ("macro.3", 0.5f).set ("macro.4", 0.5f).set ("seq.on", e < 0).set ("seq.gprob", 0.8f).set ("seq.swing", 0.2f); for (int l = 0; l < 4; ++l) r.e.setParam (kLane + l * kLaneFields, 1);
        const auto& id = paramTable()[(size_t) idx].id; const bool gen = id.rfind ("seq.g", 0) == 0; r.set ("seq.gen", gen);
        if (id == "reso.solo") r.e.setParam (engineBase (Impact) + C_On, 1);
        r.set ("perf.motion", 0.4f);
        if (id == "seq.tempo") r.set ("seq.sync", 0); if (id == "seq.sync") r.set ("seq.tempo", 200);
        const auto has = [&] (const char* s) { return id.find (s) != std::string::npos; };
        if (has ("tec.") || has (".fault")) r.set ("tec.on", 1).set ("tec.judder", 0.5f).set ("tec.plate", 0.8f).set ("tec.struct", 0.4f).set ("tec.drift", 0.5f).set ("tec.weight", 0.3f).set ("tec.dens", 0.3f);
        const int slotSrc[] = { MS_Lfo1, MS_Lfo2, MS_Env1, MS_Env2, MS_Rand1, MS_Rand2, MS_SH, MS_Vel, MS_Press, MS_Key, MS_Wheel, MS_Motion }; for (int s = 0; s < 12; ++s) { const int b = kSlot + s * kSlotFields; r.e.setParam (b + S_Src, (float) slotSrc[s]); r.e.setParam (b + S_Dst, 1); r.e.setParam (b + S_Amt, 0.12f); }
        if (has ("div") && has ("mod.l")) { r.set ("mod.l1sync", 1).set ("mod.l2sync", 1); } if (has ("trig") && has ("mod.l")) { r.set ("mod.l1sync", 0); } if (id == "fx.dlydiv") { r.set ("fx.dlysync", 1); r.e.setTransport (240, false, 0, false); }
        if (id == "tec.jhold") { r.set ("tec.judder", 1).set ("tec.plate", 1).set ("tec.jrate", 20); }
        if (id == "tec.jdiv") r.set ("tec.jsync", 1);
        if (id == "mot.div") r.set ("mot.sync", 1); if (has ("voice.uni") || has ("detune")) r.set ("voice.mode", 3); if (has ("chord")) r.set ("voice.mode", 4); if (has ("glide")) r.set ("voice.mode", 1); if (has ("steal")) r.set ("voice.max", 2);
        const bool mpe = has ("mpe") || has ("timb") || has ("tdst") || has ("tamt"); if (mpe) r.set ("voice.mpe", 1);
        r.e.setParam (idx, v); r.e.reset(); r.run (0.05);
        for (int s = 0; s < 16; s += id == "seq.swing" ? 1 : 2) for (int l = 0; l < 4; ++l) { r.e.pattern.set (l, s, St_On, 1); r.e.pattern.set (l, s, St_Pitch, (float) (s % 7)); }
        const int ch = mpe ? 15 : 0; r.on (60, 90, ch); r.bend (10000, ch); r.e.handleMidi ((uint8_t) (0xD0 | ch), 80, 0); if (mpe) r.cc (74, 110, ch); r.run (0.25); r.on (64, 110, ch); r.run (0.2); r.on (67, 70, ch); r.run (0.15); r.off (60, ch); r.off (64, ch); r.off (67, ch); r.run (0.5);
        r.L.insert (r.L.end(), r.R.begin(), r.R.end()); return r.L;
    };
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& d = paramTable()[(size_t) i]; int e = -1; for (int k = 0; k < kNumEngines; ++k) if (i >= engineBase (k) && i < engineBase (k) + kEngineCount[k]) e = k;
        const float a = d.type == PType::Float ? d.fromNorm (0.2f) : d.mn, b = d.type == PType::Float ? d.fromNorm (0.85f) : d.mx;
        if (d.id == "voice.mpech") continue;            // covered by the configuration message test
        if (play (i, a, e) == play (i, b, e)) { bool any = false; if (d.type != PType::Float) for (float v = d.mn; v <= d.mx && ! any; v += 1) any = play (i, a, e) != play (i, v, e); if (! any) dead.push_back (d.id); }
    }
    std::string s; for (auto& x : dead) s += x + " "; CHECK (dead.empty(), "no audible effect: %s", s.c_str());
}
static void testSequencer()
{
    const auto count = [] (Rig& r, double sec) { int n = 0; uint32_t last[16] {}; for (int i = 0; i < 16; ++i) last[i] = r.e.voice (i).serial; for (int b = 0; b < (int) (sec * 48000 / 32); ++b) { r.run (32 / 48000.0, 32); for (int i = 0; i < 16; ++i) { if (r.e.voice (i).serial != last[i]) ++n; last[i] = r.e.voice (i).serial; } } return n; };
    const auto base = [] (Rig& r) { r.only ({ Impact }); r.set ("imp.dec", 0.05f).set ("seq.on", 1).set ("seq.run", 0).set ("seq.human", 0).set ("seq.sync", 0).set ("seq.tempo", 120); };
    { Rig r; base (r); for (int s = 0; s < 16; s += 4) r.e.pattern.set (0, s, St_On, 1); CHECK (count (r, 1.95) == 4, "4 beats per bar"); }
    { Rig r; base (r); r.e.pattern.set (0, 0, St_On, 1); r.e.pattern.set (0, 0, St_Ratchet, 8); CHECK (count (r, 1.9) == 8, "ratchet"); }
    { Rig r; base (r); for (int s = 0; s < 16; ++s) { r.e.pattern.set (0, s, St_On, 1); r.e.pattern.set (0, s, St_Prob, 0); } CHECK (count (r, 1.9) == 0, "probability 0"); }
    { Rig r; base (r); r.set ("ln1.len", 3).set ("ln2.on", 1).set ("ln2.len", 4).set ("ln2.tgt", 0); r.e.pattern.set (0, 0, St_On, 1); r.e.pattern.set (1, 0, St_On, 1); CHECK (count (r, 1.49) == 7, "polymeter 3 against 4"); }
    { std::vector<float> a; for (int i = 0; i < 2; ++i) { Rig r; base (r); r.set ("seq.gen", 1).set ("seq.gvar", 0.8f).set ("ln2.on", 1).set ("imp.var", 0); r.run (6); if (i) CHECK (a == r.L, "generative patterns repeat"); a = r.L; CHECK (r.rms (0, 6) > 1e-4, "generative mode plays"); } Rig r; base (r); r.set ("seq.gen", 1).set ("seq.gvar", 0.8f).set ("ln2.on", 1).set ("imp.var", 0).set ("seq.gseed", 5); r.run (6); CHECK (a != r.L, "seed matters"); }
    { Rig r; base (r); r.set ("seq.run", 1).set ("seq.sync", 1); r.e.pattern.set (0, 4, St_On, 1); r.e.setTransport (120, false, 0, true); CHECK (count (r, 1) == 0, "waits for the host"); int n = 0; for (int b = 0; b < 190; ++b) { r.e.setTransport (120, true, b * 512 / 48000.0 * 2, true); n += count (r, 512 / 48000.0); } CHECK (n == 1, "follows the host position (%d)", n); }
}
static void testRandomize()
{
    const auto& bank = factoryPresets(); std::vector<std::vector<float>> all; double lo = 0, hi = -100;
    for (uint32_t s = 1; s <= 24; ++s)
    {
        const auto p = makeRandomSound (s * 101, s % 4 != 0), again = makeRandomSound (s * 101, s % 4 != 0); CHECK (p.values == again.values && p.steps == again.steps && p.name == again.name, "a seed must repeat");
        for (auto& o : all) CHECK (o != p.values, "two seeds, one sound"); all.push_back (p.values);
        for (int i = 0; i < kNumParams; ++i) { const auto& d = paramTable()[(size_t) i]; CHECK (p.values[(size_t) i] >= d.mn && p.values[(size_t) i] <= d.mx, "%s", d.id.c_str()); if (isGlobalSetting (i)) CHECK (p.values[(size_t) i] == bank[0].values[(size_t) i], "%s belongs to the player", d.id.c_str()); }
        Rig r; apply (p, r.e, false); r.e.reset(); r.on (45); r.run (9); double best = 0; for (double t = 0; t < 8.5; t += 0.2) best = std::max (best, r.rms (t, t + 0.4)); const double db = 20 * std::log10 (best + 1e-9); lo = std::min (lo, db); hi = std::max (hi, db); CHECK (r.finite() && r.peak() <= 0.981f && db > -38 && db < -7, "%s (seed %d): %.1f dB", p.name.c_str(), (int) s * 101, db);
    }
    std::printf ("    random sounds, loudest 400 ms: %.1f to %.1f dBFS\n", lo, hi);
    const auto dist = [] (const Preset& a, const Preset& b, int from, int to) { double d = 0; for (int i = from; i < to; ++i) { const auto& q = paramTable()[(size_t) i]; d += std::fabs (q.toNorm (a.values[(size_t) i]) - q.toNorm (b.values[(size_t) i])); } return d; };
    const Preset& base = bank[95]; const auto little = randomVariation (base, 5, 0.2f), lot = randomVariation (base, 5, 1.0f); CHECK (dist (base, little, 0, kNumParams) > 0.1 && dist (base, lot, 0, kNumParams) > 3 * dist (base, little, 0, kNumParams), "amount");
    const auto t = randomVariation (base, 7, 0.8f, RandomScope::Tectonics), f = randomVariation (base, 7, 0.8f, RandomScope::Effects), e = randomVariation (base, 7, 0.8f, RandomScope::Engines);
    CHECK (dist (base, t, 0, kTec) == 0 && dist (base, t, kTec, kMaster) > 0, "scope tectonics"); CHECK (dist (base, f, 0, kFx) == 0 && dist (base, f, kTec, kMaster) == 0 && dist (base, f, kFx, kTec) > 0, "scope effects"); CHECK (dist (base, e, kFx, kMaster) == 0 && dist (base, e, 0, kFx) > 0, "scope engines");
}
static void testPresets()
{
    for (auto& e : factoryErrors()) CHECK (false, "%s", e.c_str());
    const auto& bank = factoryPresets(); CHECK (bank.size() == 225, "%d presets", (int) bank.size());
    std::map<std::string, int> n; std::set<std::string> names; for (auto& p : bank) { ++n[p.category]; names.insert (p.name); } CHECK (names.size() == 225, "names repeat");
    const int want[] = { 30, 25, 20, 20, 55, 25, 25, 25 }; for (size_t i = 0; i < 8; ++i) CHECK (n[presetCategories()[i]] == want[i], "%s", presetCategories()[i].c_str());
    { Preset a = bank[42], b; a.step (2, 5, St_Pitch) = 7; CHECK (fromText (toText (a), b) && a.values == b.values && a.steps == b.steps && a.name == b.name && a.category == b.category, "text round trip"); Preset c; CHECK (! fromText ("rubbish", c) && ! fromText ("", c), "rejects foreign files"); CHECK (fromText ("TECTON-PRESET 1\nimp.dec=nan\nimp.force=99\nstep.9.9=1\nfoo", c) && c.values[(size_t) findParam ("imp.force")] == 1, "survives bad values"); }
    { TectonEngine e; apply (bank[7], e, false); auto c = capture (e); for (int i = 0; i < kNumParams; ++i) if (! isGlobalSetting (i)) CHECK (c.values[(size_t) i] == bank[7].values[(size_t) i], "%s", paramTable()[(size_t) i].id.c_str()); }
    // Render every preset: audible, not overloaded, and measurably different from all others.
    std::vector<std::vector<double>> f; double lo = 0, hi = -100;
    for (auto& p : bank)
    {
        Rig r; apply (p, r.e, false); r.e.reset(); r.on (60); r.run (3); r.off (60); r.run (0.7);
        double best = 0; for (double t = 0; t < 3.2; t += 0.2) best = std::max (best, r.rms (t, t + 0.4)); const double db = 20 * std::log10 (best + 1e-9); lo = std::min (lo, db); hi = std::max (hi, db);
        CHECK (r.finite() && db > -40 && db < -8, "%s: %.1f dB", p.name.c_str(), db);
        std::vector<double> v; double tot = 0; for (int w = 0; w < 3; ++w) for (double hz = 60; hz < 14000; hz *= 1.19) { const double m = std::sqrt (goertzel (r.L, (size_t) (w * 43200 + 200), 12000, hz, 48000)); v.push_back (m); tot += m * m; } for (auto& x : v) x /= std::sqrt (tot); f.push_back (v);
    }
    double worst = 1; size_t wa = 0, wb = 0; for (size_t a = 0; a < f.size(); ++a) for (size_t b = a + 1; b < f.size(); ++b) { const auto stem = [&] (size_t i) { auto n = bank[i].name; for (const char* x : { " Gritty", " Raw" }) if (const auto q = n.find (x); q != std::string::npos) n.resize (q); return n; }; if (stem (a) == stem (b)) continue;      // deliberate variants of one sound
        double dot = 0; for (size_t i = 0; i < f[a].size(); ++i) dot += f[a][i] * f[b][i]; const double d = 1 - dot; if (d < worst) { worst = d; wa = a; wb = b; } CHECK (d > 0.02, "%s and %s are nearly the same (%.4f)", bank[a].name.c_str(), bank[b].name.c_str(), d); }
    std::printf ("    loudest 400 ms per preset: %.1f to %.1f dBFS; closest pair %s / %s, distance %.3f\n", lo, hi, bank[wa].name.c_str(), bank[wb].name.c_str(), worst);
}

int main (int argc, char** argv)
{
    const std::pair<const char*, void (*)()> all[] = { { "parameters", testParameters }, { "tuning", testTuning }, { "decay", testDecay }, { "objects", testObjects }, { "motion", testMotion }, { "voices", testVoices }, { "midi", testMidi },
        { "matrix", testMatrix }, { "feedback", testFeedback }, { "tectonics", testTectonics }, { "realtime", testRealtime }, { "blocks", testBlocks }, { "modulation", testModulation }, { "sequencer", testSequencer }, { "randomize", testRandomize }, { "presets", testPresets }, { "randomised", testRandomised }, { "everyparameter", testEveryParameter } };
    for (auto& [n, fn] : all) { if (argc > 1 && std::string (argv[1]) != n) continue; const int before = failures; std::printf ("%-16s\n", n); fn(); std::printf ("  %s\n", failures == before ? "ok" : "FAILED"); }
    std::printf ("%d checks, %d failures\n", checks, failures); return failures > 125 ? 125 : failures;
}
