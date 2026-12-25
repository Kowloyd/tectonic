// tecton_render: offline renderer and measuring tool. Uses the DSP core only.
//   tecton_render list
//   tecton_render wav <preset name | index> <out.wav> [note ...]
//   tecton_render phrase <preset name> <out.wav> <seconds> time:note:velocity:length ...
//   tecton_render trim  <FactoryTrim.inc>     measures all presets and writes the loudness table
//   tecton_render bench [seconds]             real-time performance measurement
#include "../Source/Presets/Randomizer.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace tecton;

static void writeWav (const std::string& f, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    std::ofstream o (f, std::ios::binary); const uint32_t n = (uint32_t) l.size(), bytes = n * 4;
    const auto u32 = [&] (uint32_t v) { for (int i = 0; i < 4; ++i) o.put ((char) (v >> (8 * i))); }; const auto u16 = [&] (uint32_t v) { o.put ((char) v); o.put ((char) (v >> 8)); };
    o << "RIFF"; u32 (36 + bytes); o << "WAVEfmt "; u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16); o << "data"; u32 (bytes);
    for (uint32_t i = 0; i < n; ++i) for (float v : { l[i], r[i] }) u16 ((uint32_t) (int16_t) std::lround (clampf (v, -1, 1) * 32767));
}
static void render (TectonEngine& e, std::vector<float>& L, std::vector<float>& R, double sec, double sr)
{
    const size_t a = L.size(), n = (size_t) (sec * sr); L.resize (a + n); R.resize (a + n);
    for (size_t i = 0; i < n; i += 256) e.process (L.data() + a + i, R.data() + a + i, (int) std::min<size_t> (256, n - i));
}
static double loudness (const std::vector<float>& L, const std::vector<float>& R, double sr)      // loudest 400 ms, high-passed at 60 Hz
{
    OnePole a, b; a.setCutoff (60, (float) sr); b.setCutoff (60, (float) sr); const size_t w = (size_t) (0.4 * sr); double acc = 0, best = 0; std::vector<float> sq (L.size());
    for (size_t i = 0; i < L.size(); ++i) { const float x = a.hp (L[i]), y = b.hp (R[i]); sq[i] = 0.5f * (x * x + y * y); acc += sq[i]; if (i >= w) acc -= sq[i - w]; best = std::max (best, acc); }
    return 10 * std::log10 (best / (double) w + 1e-12);
}

int main (int argc, char** argv)
{
    const std::string cmd = argc > 1 ? argv[1] : "list"; const double sr = 48000;
    const auto& bank = factoryPresets();
    for (auto& e : factoryErrors()) std::fprintf (stderr, "BANK: %s\n", e.c_str());
    if (cmd == "list") { for (size_t i = 0; i < bank.size(); ++i) std::printf ("%3zu  %-22s %s\n", i, bank[i].category.c_str(), bank[i].name.c_str()); return 0; }
    if (cmd == "wav" && argc > 3)
    {
        int idx = -1; for (size_t i = 0; i < bank.size(); ++i) if (bank[i].name == argv[2]) idx = (int) i;
        if (idx < 0) idx = std::atoi (argv[2]); if (idx < 0 || idx >= (int) bank.size()) return 1;
        TectonEngine e; e.prepare (sr); apply (bank[(size_t) idx], e, false); e.reset();
        std::vector<int> notes; for (int i = 4; i < argc; ++i) notes.push_back (std::atoi (argv[i])); if (notes.empty()) notes = { 60 };
        std::vector<float> L, R; const double step = notes.size() > 1 ? 0.45 : 3.0;
        for (int n : notes) { e.handleMidi (0x90, (uint8_t) n, 100); render (e, L, R, step, sr); e.handleMidi (0x80, (uint8_t) n, 0); }
        render (e, L, R, 3, sr); writeWav (argv[3], L, R, (int) sr); return 0;
    }
    if (cmd == "phrase" && argc > 5)              // phrase <preset> <out.wav> <seconds> time:note:velocity:length ...
    {
        int idx = -1; for (size_t i = 0; i < bank.size(); ++i) if (bank[i].name == argv[2]) idx = (int) i;
        Preset made; const std::string want = argv[2]; bool useMade = false;     // "random:<seed>" and "vary:<seed>:<amount>:<preset>"
        if (want.rfind ("random:", 0) == 0) { made = makeRandomSound ((uint32_t) std::atoi (want.c_str() + 7)); useMade = true; idx = 0; }
        if (want.rfind ("vary:", 0) == 0) { const auto a = want.find (':', 5), b = want.find (':', a + 1); for (auto& q : bank) if (q.name == want.substr (b + 1)) { made = makeVariation (q, (uint32_t) std::atoi (want.c_str() + 5), (float) std::atof (want.c_str() + a + 1)); useMade = true; idx = 0; } }
        if (useMade) std::printf ("%s\n", made.name.c_str());
        if (idx < 0) { std::fprintf (stderr, "unknown preset %s\n", argv[2]); return 1; }
        struct Ev { double t; int n, v; }; std::vector<Ev> ev; const double len = std::atof (argv[4]);
        // also c<number>@<time>=<value>
        for (int i = 5; i < argc; ++i) { int cn = 0, cv = 0; double ct = 0; if (std::sscanf (argv[i], "c%d@%lf=%d", &cn, &ct, &cv) == 3) { ev.push_back ({ ct, -cn, cv }); continue; } double t = 0, d = 0; int n = 0, v = 0; if (std::sscanf (argv[i], "%lf:%d:%d:%lf", &t, &n, &v, &d) == 4) { ev.push_back ({ t, n, v }); ev.push_back ({ t + d, n, 0 }); } }
        std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && a.v < b.v); });
        TectonEngine e; e.prepare (sr); apply (useMade ? made : bank[(size_t) idx], e, false); e.reset(); std::vector<float> L, R; double now = 0;
        for (auto& x : ev) { const double t = std::min (x.t, len); if (t > now) { render (e, L, R, t - now, sr); now = t; } if (x.n < 0) e.handleMidi (0xB0, (uint8_t) -x.n, (uint8_t) x.v); else e.handleMidi (0x90, (uint8_t) x.n, (uint8_t) x.v); }
        render (e, L, R, len - now, sr); writeWav (argv[3], L, R, (int) sr); return 0;
    }
    if (cmd == "trim" && argc > 2)
    {
        // Current table is part of the build, so the result is current + correction.
        std::vector<float> old; { std::ifstream f (argv[2]); std::string t; while (std::getline (f, t, ',')) old.push_back ((float) std::atof (t.c_str())); } old.resize (bank.size());
        std::ofstream o; std::string out; TectonEngine e; e.prepare (sr);
        for (size_t i = 0; i < bank.size(); ++i)
        {
            auto p = bank[i]; const float ref = -14; e.setParam (kMaster, ref); apply (p, e, false); e.reset();      // headroom, so the limiter does not hide anything
            std::vector<float> L, R; e.handleMidi (0x90, 60, 100); render (e, L, R, 4, sr); e.handleMidi (0x80, 60, 0); render (e, L, R, 1, sr);
            float pk = 0; for (size_t k = 0; k < L.size(); ++k) pk = std::max (pk, std::max (std::fabs (L[k]), std::fabs (R[k])));
            const double lu = loudness (L, R, sr) - ref, pdb = 20 * std::log10 (pk + 1e-9) - ref;
            const bool heavy = p.values[(size_t) (kTec + T_On)] > 0.5f; double c = std::min ((heavy ? -17.0 : -20.0) - lu, (heavy ? 1.5 : -3.0) - pdb);
            std::printf ("%3zu %-26s loud %6.1f peak %6.1f corr %+5.1f\n", i, p.name.c_str(), lu, pdb, c);
            c = std::max (-40.0, std::min (30.0, c + old[i])); char b[32]; std::snprintf (b, 32, "%.1ff,%s", c, i % 20 == 19 ? "\n" : ""); out += b;
        }
        o.open (argv[2]); o << out; return 0;
    }
    if (cmd == "bench")
    {
        const double sec = argc > 2 ? std::atof (argv[2]) : 4;
        const auto run = [&] (const char* name, double rate, int voices, auto setup)
        {
            TectonEngine e; e.prepare (rate); setup (e); e.reset(); float l[256], r[256]; e.process (l, r, 256);
            for (int i = 0; i < voices; ++i) e.handleMidi (0x90, (uint8_t) (40 + i * 3), 100);
            const int blocks = (int) (sec * rate / 256); double worst = 0; const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) { const auto a = std::chrono::steady_clock::now(); e.process (l, r, 256); worst = std::max (worst, std::chrono::duration<double> (std::chrono::steady_clock::now() - a).count()); }
            const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            std::printf ("| %-46s | %6.0f | %2d | %5.1f %% | %5.1f %% |\n", name, rate / 1000, voices, 100 * t / (blocks * 256 / rate), 100 * worst / (256 / rate));
        };
        const auto on = [] (TectonEngine& e, std::initializer_list<int> g) { for (int k = 0; k < kNumEngines; ++k) e.setParam (engineBase (k) + C_On, 0); for (int k : g) e.setParam (engineBase (k) + C_On, 1); };
        std::printf ("| Case | kHz | Voices | Average CPU (one core) | Worst block |\n|---|---|---|---|---|\n");
        for (int k = 0; k < kNumEngines; ++k) run ((std::string ("One engine: ") + engineName (k)).c_str(), 48000, 8, [&] (TectonEngine& e) { on (e, { k }); });
        run ("Three engines", 48000, 8, [&] (TectonEngine& e) { on (e, { Impact, Spring, Resonator }); });
        run ("Six engines", 48000, 8, [&] (TectonEngine& e) { on (e, { 0, 1, 2, 3, 4, 5 }); });
        run ("Six engines, maximum polyphony", 48000, 16, [&] (TectonEngine& e) { on (e, { 0, 1, 2, 3, 4, 5 }); });
        const auto routes = [&] (TectonEngine& e) { on (e, { 0, 1, 2, 3, 4, 5 }); for (int r = 0; r < kNumRoutes; ++r) { e.setParam (kRoute + r * kRouteFields + R_On, 1); e.setParam (kRoute + r * kRouteFields + R_Fb, 0.5f); e.setParam (kRoute + r * kRouteFields + R_Couple, 0.3f); } };
        run ("Six engines, 12 routes with feedback", 48000, 16, routes);
        const auto all = [&] (TectonEngine& e) { routes (e); e.setParam (kSeq + Q_On, 1); e.setParam (kSeq + Q_Gen, 1); for (int l = 0; l < 4; ++l) e.setParam (kLane + l * kLaneFields, 1);
            for (int s = 0; s < 12; ++s) { e.setParam (kSlot + s * kSlotFields, (float) (1 + s % 8)); e.setParam (kSlot + s * kSlotFields + 1, (float) (3 + s * 5)); e.setParam (kSlot + s * kSlotFields + 2, 0.3f); } for (int x : { X_SatOn, X_SpOn, X_TrOn }) e.setParam (kFx + x, 1); };
        run ("Everything: + sequencer, 12 mod slots, 6 effects", 48000, 16, all);
        run ("Six engines", 96000, 8, [&] (TectonEngine& e) { on (e, { 0, 1, 2, 3, 4, 5 }); });
        run ("Six engines", 192000, 8, [&] (TectonEngine& e) { on (e, { 0, 1, 2, 3, 4, 5 }); });
        return 0;
    }
    std::printf ("usage: tecton_render list | wav <preset> <out.wav> [notes] | trim <file> | bench [seconds]\n"); return 1;
}
