#include "Parameters.h"
#include "../Physics/Materials.h"
#include <cstdio>
#include <unordered_map>

namespace tecton
{
const char* engineName (int e)
{
    static const char* n[] = { "IMPACT", "SPRING", "FRICTION", "RESONATOR", "MEMBRANE", "MOTION" };
    return n[e];
}

const std::vector<std::string>& modSourceNames()
{
    static const std::vector<std::string> n { "None", "LFO 1", "LFO 2", "Env 1", "Env 2", "Random 1", "Random 2", "Sample & Hold",
        "Physics Motion", "Velocity", "Pressure", "Timbre", "Pitch Bend", "Key Track", "Motion Wheel", "Expression",
        "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Mass", "Gravity", "Tension", "Friction", "Elasticity", "Damping", "Instability", "Energy", "Fault Stress", "Fault Rupture" };
    return n;
}

namespace
{
using Strs = std::vector<std::string>;
const Strs kDivNames { "1/1", "1/2", "1/2T", "1/4D", "1/4", "1/4T", "1/8D", "1/8", "1/8T", "1/16D", "1/16", "1/16T", "1/32" };
const char* kPrefix[] = { "imp", "spr", "fric", "reso", "mem", "mot" };
const char* kPhysIds[] = { "mass", "grav", "tens", "fric", "elas", "damp", "inst", "energy" };
// Macro 1 heavier, 2 tighter and livelier, 3 rougher and unstable, 4 dry and damped
const float kMacroDefaults[kNumMacros][kNumPhys] = { { 0.5f, 0.2f, 0, 0, -0.15f, 0, 0, 0.25f }, { -0.2f, 0, 0.5f, 0, 0.4f, -0.2f, 0, 0 },
                                                     { 0, 0.15f, 0, 0.5f, 0, 0, 0.5f, 0.15f }, { 0, 0, 0, 0, -0.3f, 0.5f, 0, 0 } };
const char* kPhysNames[] = { "Mass", "Gravity", "Tension", "Friction", "Elasticity", "Damping", "Instability", "Energy" };

struct Builder
{
    std::vector<ParamDef> t;
    std::string prefix, group;
    ParamDef& f (const char* id, const char* name, float def, const char* tip, PFmt fmt = PFmt::Percent, float mn = 0, float mx = 1, float skew = 1)
    {
        ParamDef d; d.id = prefix + "." + id; d.name = name; d.group = group; d.tip = tip; d.fmt = fmt;
        d.mn = mn; d.mx = mx; d.def = def; d.skew = skew; t.push_back (d); return t.back();
    }
    void b (const char* id, const char* name, bool def, const char* tip)
    { auto& d = f (id, name, def ? 1.f : 0.f, tip, PFmt::Plain); d.type = PType::Bool; }
    void c (const char* id, const char* name, int def, const Strs& ch, const char* tip)
    { auto& d = f (id, name, (float) def, tip, PFmt::Plain, 0, (float) ch.size() - 1.f); d.type = PType::Choice; d.choices = ch; }
    void i (const char* id, const char* name, int def, int mn, int mx, const char* tip, PFmt fmt = PFmt::Plain)
    { auto& d = f (id, name, (float) def, tip, fmt, (float) mn, (float) mx); d.type = PType::Int; }
    void m (const char* id, const char* name, float def, const char* tip) { f (id, name, def, tip).modulatable = true; }
};

const Strs kModels[] = {
    { "Metal Plate", "Metal Bar", "Bell", "Anvil", "Hollow Metal Block", "Metallic Cluster", "Wooden Block", "Ceramic Object" },
    { "Steel Spring", "Long Tension Spring", "Short Spring", "Coiled Metal", "Elastic Wire", "Resonant Tension Cable" },
    { "Metal Scraping", "Glass Rubbing", "Bowed Metal", "Granular Surface", "Rough Wood", "Metallic Grinding" },
    { "Glass Resonator", "Metal Bowl", "Hollow Metal Tube", "Wooden Resonator", "Ceramic Resonator", "Composite Resonator" },
    { "Large Drum Membrane", "Metal Sheet", "Thin Steel Membrane", "Tensioned Surface", "Composite Membrane" },
    { "Rolling Objects", "Swinging Metal", "Rotating Resonators", "Bouncing Objects", "Repeated Collisions", "Mechanical Assembly" } };

std::vector<ParamDef> build()
{
    Builder B;
    const float defMat[] = { 0, 0, 0, 3, 6, 0 };
    for (int e = 0; e < kNumEngines; ++e)
    {
        B.prefix = kPrefix[e]; B.group = engineName (e);
        B.b ("on", "Enable", e == Resonator, "Switches the engine on. A bypassed engine uses no CPU.");
        B.c ("model", "Object", 0, kModels[e], "The physical object that is simulated.");
        { auto& d = B.f ("level", "Level", -6.0f, "Output level of this engine.", PFmt::Db, -60, 12, 2.0f); d.modulatable = true; }
        { auto& d = B.f ("pan", "Pan", 0, "Stereo position of the object.", PFmt::Pan, -1, 1); d.modulatable = true; }
        B.b ("mute", "Mute", false, "Mutes the channel. The object still feeds the interaction matrix.");
        B.b ("solo", "Solo", false, "Only soloed channels are heard.");
        B.f ("rev", "Reverb Send", 0.2f, "Amount sent to the Resonance Reverb.");
        B.f ("dly", "Delay Send", 0.0f, "Amount sent to the Metallic Delay.");
        B.c ("route", "Output", 0, { "FX Chain", "Direct" }, "FX Chain runs through saturation, spectral shaper and transient designer. Direct goes straight to the spatializer.");
        B.b ("trig", "Note Trigger", true, "Off: notes do not strike this object; only the interaction matrix can excite it.");
        B.b ("tuned", "Tuned Mode", true, "On: pitch follows the played note. Off: the object keeps its own fixed pitch.");
        { auto& d = B.f ("tune", "Pitch", 0, "Fundamental pitch offset.", PFmt::Semis, -36, 36); d.modulatable = true; }
        B.f ("fine", "Fine Tune", 0, "Fine tuning.", PFmt::Cents, -100, 100);
        B.f ("atk", "Attack", e == Friction || e == Resonator ? 0.005f : 0.001f, "Build-up time: of the bow or rubbing force, or of the sound of a struck object. 1 ms leaves a strike untouched.", PFmt::Seconds, 0.001f, 5, 0.25f);
        B.f ("ring", "Ring After Release", e == Friction ? 0.55f : 0.8f, "100%: the object rings out naturally after Note Off. 0%: it is damped by hand.");
        B.f ("lrate", "Wobble Rate", 4.0f, "Speed of the engine's own internal modulation.", PFmt::Hz, 0.05f, 30, 0.35f);
        B.m ("ldepth", "Wobble Depth", 0, "Depth of the engine's own internal modulation.");
        B.c ("ldest", "Wobble Target", 0, { "Pitch", "Excitation", "Damping", "Pan" }, "What the internal modulation moves.");
        const float bodyDef[] = { 0.4f, 0.45f, 0.35f, 0.4f, 0.35f, 0.4f }, sizeDef[] = { 0.45f, 0.55f, 0.4f, 0.5f, 0.6f, 0.35f };
        { auto& d = B.f ("body", "Body", bodyDef[e], "The case, frame or soundboard the object is mounted on. Its fixed resonances colour every note differently."); (void) d; }
        B.f ("bsize", "Body Size", sizeDef[e], "Small box to large frame.");
        B.f ("fault", "Fault Drive", 0.6f, "How strongly the ruptures of the TECTONICS page strike or press this object.");
        const char* matTip = "Morphs continuously: steel, bronze, aluminium, glass, ceramic, wood, composite.";
        auto mat = [&] { auto& d = B.f ("mat", "Material", defMat[e], matTip, PFmt::Material, 0, 6); d.modulatable = true; };
        auto dec = [&] (const char* id, const char* n, float def, const char* tip) { auto& d = B.f (id, n, def, tip, PFmt::Seconds, 0.05f, 30, 0.3f); d.modulatable = true; };
        switch (e)
        {
            case Impact:
                B.m ("force", "Impact Force", 0.7f, "Energy of the strike. Harder strikes shorten the contact and brighten the sound.");
                B.m ("hard", "Hardness", 0.6f, "Hardness of the beater: felt to steel.");
                B.m ("mass", "Mass", 0.4f, "Mass of the beater. Heavy beaters stay in contact longer.");
                mat();
                B.m ("res", "Resonance", 0.6f, "Balance between the attack and the ringing modes.");
                dec ("dec", "Decay", 2.5f, "Ring time of the lowest mode.");
                B.m ("pos", "Strike Position", 0.3f, "Where the object is hit. Modes with a node at that point stay silent.");
                B.m ("var", "Strike Variation", 0.15f, "Random change of position and force from strike to strike.");
                B.m ("inh", "Inharmonicity", 0.0f, "Stretches the modes of the object apart.");
                B.m ("damp", "Damping", 0.3f, "Extra loss that grows with frequency.");
                B.m ("noise", "Noise Component", 0.2f, "Noise from the surface at the moment of contact.");
                break;
            case Spring:
                B.m ("tens", "Tension", 0.5f, "Pitch rises with the square root of tension.");
                B.m ("len", "Length", 0.5f, "Pitch falls in proportion to length; long springs also ring longer.");
                B.m ("mass", "Mass", 0.5f, "Mass per length. Heavy springs are lower and slower.");
                B.m ("elas", "Elasticity", 0.6f, "How much energy returns from each end of the spring.");
                B.m ("damp", "Damping", 0.3f, "Loss of high frequencies on every round trip.");
                B.m ("exc", "Excitation", 0.7f, "Strength of the pluck.");
                dec ("res", "Resonance", 4.0f, "Ring time.");
                B.m ("disp", "Dispersion", 0.5f, "High and low frequencies travel at different speeds: the source of the boing.");
                B.m ("inst", "Instability", 0.1f, "Slow random drift of the tension.");
                B.m ("nonl", "Nonlinearity", 0.2f, "Large movements stretch the spring and bend the pitch.");
                mat();
                break;
            case Friction:
                B.m ("amt", "Friction Amount", 0.6f, "Friction coefficient between the two surfaces.");
                B.m ("pres", "Pressure", 0.5f, "Contact force. Aftertouch adds to it.");
                B.m ("speed", "Movement Speed", 0.4f, "Speed of the surfaces relative to each other.");
                B.m ("rough", "Surface Roughness", 0.4f, "Height of the surface irregularities.");
                B.m ("area", "Contact Area", 0.4f, "A larger contact smears out fine detail.");
                mat();
                B.m ("grain", "Grain", 0.5f, "Spacing of the surface irregularities.");
                dec ("res", "Resonance", 1.5f, "Ring time of the rubbed body.");
                B.m ("inst", "Instability", 0.2f, "Irregular pressure and speed.");
                B.m ("noise", "Noise Character", 0.3f, "From tonal stick-slip to scattered micro-impacts.");
                B.m ("damp", "Damping", 0.3f, "Loss of high frequencies in the body.");
                break;
            case Resonator:
                mat();
                B.m ("size", "Size", 0.5f, "Larger objects ring longer. In free mode they are also lower.");
                B.m ("geo", "Geometry", 0.3f, "Departure from perfect symmetry: splits modes into beating pairs.");
                B.m ("harm", "Harmonic Balance", 0.5f, "Weight of upper against lower modes.");
                dec ("res", "Resonance", 5.0f, "Ring time of the fundamental.");
                B.m ("damp", "Damping", 0.3f, "Extra loss that grows with frequency.");
                B.m ("inh", "Inharmonicity", 0.5f, "0%: exact harmonics. 50%: the natural modes. 100%: stretched.");
                B.m ("exc", "Excitation", 0.0f, "0%: struck. 100%: bowed for as long as the note is held.");
                B.m ("bright", "Brightness", 0.5f, "Hardness of the exciter.");
                B.m ("inst", "Instability", 0.05f, "Slow random detuning of each mode.");
                B.m ("pos", "Strike Position", 0.35f, "Where the resonator is excited.");
                break;
            case Membrane:
                B.m ("tens", "Tension", 0.5f, "Pitch rises with the square root of tension.");
                B.m ("thick", "Thickness", 0.3f, "Adds stiffness: a skin turns into a plate.");
                B.m ("diam", "Diameter", 0.5f, "Larger surfaces are lower and ring longer.");
                mat();
                B.c ("etype", "Exciter", 0, { "Mallet", "Stick", "Brush", "Rubbed" }, "What touches the surface.");
                B.m ("exc", "Excitation", 0.7f, "Strength of the excitation.");
                B.m ("damp", "Damping", 0.35f, "Loss that grows with frequency.");
                dec ("res", "Resonance", 1.5f, "Ring time.");
                B.m ("inst", "Surface Instability", 0.1f, "Rippling of the surface: modes drift and exchange energy.");
                B.m ("inh", "Inharmonicity", 0.5f, "0%: pulled towards harmonics. 50%: natural. 100%: stretched.");
                B.m ("noise", "Noise Component", 0.25f, "Noise at the contact.");
                B.m ("pos", "Strike Position", 0.35f, "Centre to rim.");
                break;
            case Motion:
                B.m ("grav", "Gravity", 0.5f, "Pull that drives the falling, rolling and swinging.");
                B.m ("mass", "Mass", 0.4f, "Heavy objects hit harder and duller.");
                B.m ("vel", "Velocity", 0.6f, "Starting speed.");
                B.m ("rot", "Rotation", 0.4f, "Spin of the object.");
                B.m ("energy", "Collision Energy", 0.6f, "Share of the kinetic energy that becomes sound.");
                B.m ("fric", "Friction", 0.25f, "Takes speed away and adds rubbing noise.");
                { auto& d = B.f ("rate", "Motion Rate", 2.0f, "Basic speed of the movement in free mode.", PFmt::Hz, 0.1f, 30, 0.35f); d.modulatable = true; }
                B.m ("rand", "Randomness", 0.2f, "Irregularity of timing and force.");
                B.m ("size", "Object Size", 0.4f, "Small objects are higher and shorter.");
                B.m ("dens", "Collision Density", 0.4f, "Number of objects or contact points.");
                B.m ("damp", "Damping", 0.35f, "Ring time of the colliding objects.");
                B.m ("space", "Spatial Movement", 0.5f, "How far the object travels across the stereo field.");
                mat();
                B.b ("sync", "Tempo Sync", false, "Locks the motion rate to the host tempo.");
                B.c ("div", "Division", 7, kDivNames, "Motion rate when synchronised.");
                B.b ("det", "Deterministic", true, "On: the same note always gives the same movement. Off: every note differs, within Randomness.");
                break;
            default: break;
        }
    }

    B.prefix = "phys"; B.group = "PHYSICS";
    const char* physTip[] = {
        "Heavier: longer beater contact, lower free pitch, slower springs.", "Faster falls, harder hits, quicker swings and bounces.",
        "Raises springs and membranes; tightens the splitting of modes.", "Friction coefficient of rubbed surfaces and losses of moving objects.",
        "Stiffer contacts, springier returns and livelier bounces.", "Loss in every material: shortens all ring times.",
        "Random drift of tension, modes and contact.", "Total energy put into every strike, bow and collision." };
    for (int p = 0; p < kNumPhys; ++p) B.m (kPhysIds[p], kPhysNames[p], 0.5f, physTip[p]);

    static std::vector<std::string> keep; keep.reserve (4096);          // names built at run time
    auto S = [&] (std::string s) { keep.push_back (std::move (s)); return keep.back().c_str(); };
    B.prefix = "macro"; B.group = "MACROS";
    for (int m = 0; m < kNumMacros; ++m) B.f (S (std::to_string (m + 1)), S ("Macro " + std::to_string (m + 1)), 0, "Moves every physical property it is assigned to.");
    for (int m = 0; m < kNumMacros; ++m) for (int p = 0; p < kNumPhys; ++p)
        B.f (S (std::to_string (m + 1) + kPhysIds[p]), S ("M" + std::to_string (m + 1) + " " + kPhysNames[p]), kMacroDefaults[m][p], "How far, and in which direction, this macro moves the property.", PFmt::Bipolar, -1, 1);

    Strs eng; for (int e = 0; e < kNumEngines; ++e) eng.push_back (engineName (e));
    const int rs[kNumRoutes][3] = { {0,3,0},{0,1,2},{2,4,3},{5,0,0},{5,3,0},{1,3,1},{3,3,4},{4,1,1},{2,3,1},{1,4,5},{0,4,2},{3,1,4} };
    B.group = "MATRIX";
    for (int r = 0; r < kNumRoutes; ++r)
    {
        const auto n = std::to_string (r + 1); B.prefix = "rt" + n; const std::string g = "Route " + n + " ";
        B.b ("on", S (g + "On"), false, "Enables this connection.");
        B.c ("src", S (g + "Source"), rs[r][0], eng, "The object that gives energy.");
        B.c ("dst", S (g + "Target"), rs[r][1], eng, "The object that receives energy. An object routed to itself hears the other voices.");
        B.f ("amt", S (g + "Send"), 0.5f, "How much energy is sent.");
        B.c ("type", S (g + "Type"), rs[r][2], { "Impulse", "Continuous", "Noise", "Friction", "Resonant", "Collision" }, "How the movement of the source becomes a force on the target.");
        B.f ("cpl", S (g + "Coupling"), 0.0f, "Mechanical coupling: the source movement bends the tension of the target.");
        B.f ("fb", S (g + "Feedback"), 0.0f, "Energy returned from target to source. Always bounded.");
        B.f ("damp", S (g + "Damping"), 0.3f, "Loss of high frequencies in the connection.");
    }

    B.prefix = "mod"; B.group = "MODULATION";
    for (int l = 1; l <= 2; ++l)
    {
        const auto n = std::to_string (l); const std::string g = "LFO " + n + " ";
        B.f (S ("l" + n + "rate"), S (g + "Rate"), l == 1 ? 1.0f : 0.3f, "Speed in free mode.", PFmt::Hz, 0.02f, 30, 0.3f);
        B.c (S ("l" + n + "shape"), S (g + "Shape"), 0, { "Sine", "Triangle", "Saw", "Square", "Drift" }, "Waveform.");
        B.b (S ("l" + n + "sync"), S (g + "Sync"), false, "Locks to the tempo.");
        B.c (S ("l" + n + "div"), S (g + "Division"), 4, kDivNames, "Speed when synchronised.");
        B.b (S ("l" + n + "trig"), S (g + "Retrigger"), true, "Restarts with every note.");
    }
    for (int l = 1; l <= 2; ++l)
    {
        const auto n = std::to_string (l); const std::string g = "Env " + n + " ";
        B.f (S ("e" + n + "a"), S (g + "Attack"), 0.01f, "Attack time.", PFmt::Seconds, 0.001f, 10, 0.25f);
        B.f (S ("e" + n + "d"), S (g + "Decay"), 0.5f, "Decay time.", PFmt::Seconds, 0.001f, 10, 0.25f);
        B.f (S ("e" + n + "s"), S (g + "Sustain"), 0.0f, "Sustain level.");
        B.f (S ("e" + n + "r"), S (g + "Release"), 0.5f, "Release time.", PFmt::Seconds, 0.001f, 10, 0.25f);
    }
    for (int l = 1; l <= 2; ++l)
    {
        const auto n = std::to_string (l); const std::string g = "Random " + n + " ";
        B.f (S ("r" + n + "rate"), S (g + "Rate"), l == 1 ? 3.0f : 0.5f, "New values per second.", PFmt::Hz, 0.02f, 30, 0.3f);
        B.f (S ("r" + n + "smooth"), S (g + "Smooth"), 0.7f, "Steps to glides.");
    }
    B.f ("shrate", "S&H Rate", 4.0f, "Sampling speed.", PFmt::Hz, 0.02f, 30, 0.3f);
    B.c ("shsrc", "S&H Source", 0, { "Noise", "LFO 1", "LFO 2", "Physics Motion" }, "What is sampled.");

    // Destinations are every modulatable parameter built so far; the slot choice lists need them now.
    Strs dst { "None", "Voice Pitch" };
    for (auto& d : B.t) if (d.modulatable) dst.push_back (d.group + ": " + d.name);
    for (const char* x : { "FX: Reverb Mix", "FX: Reverb Decay", "FX: Delay Feedback", "FX: Delay Mix", "FX: Drive", "FX: Spectral Brightness", "FX: Spectral Peaks", "FX: Stereo Width", "TECTONICS: Judder Rate", "TECTONICS: Plate Speed" }) dst.push_back (x);
    for (int s = 0; s < kNumSlots; ++s)
    {
        const auto n = std::to_string (s + 1); B.prefix = "ms" + n; const std::string g = "Slot " + n + " ";
        B.c ("src", S (g + "Source"), 0, modSourceNames(), "Modulation source.");
        B.c ("dst", S (g + "Target"), 0, dst, "Modulated parameter.");
        B.f ("amt", S (g + "Amount"), 0.0f, "Depth and direction.", PFmt::Bipolar, -1, 1);
        B.c ("pol", S (g + "Polarity"), 0, { "As source", "Unipolar", "Bipolar" }, "Unipolar only adds. Bipolar swings around the setting.");
        B.c ("curve", S (g + "Curve"), 0, { "Linear", "Exponential", "Logarithmic", "S-Curve", "Steps" }, "Response curve.");
    }

    B.prefix = "voice"; B.group = "VOICE";
    B.c ("mode", "Play Mode", 0, { "Poly", "Mono", "Legato", "Unison", "Chord" }, "How notes are assigned to voices.");
    B.i ("max", "Max Voices", 16, 1, 16, "Voice limit.");
    B.c ("steal", "Voice Stealing", 0, { "Quietest", "Oldest", "Lowest Note", "Never" }, "Which voice gives way when all are busy.");
    B.i ("uni", "Unison Voices", 3, 2, 8, "Voices per note in Unison mode.");
    B.f ("detune", "Unison Detune", 12, "Detuning in Unison mode.", PFmt::Cents, 0, 100);
    B.f ("spread", "Voice Spread", 0.3f, "Stereo spread of the voices.");
    B.c ("chord", "Chord", 0, { "Octave", "Fifth", "Major", "Minor", "Sus4", "Major 7", "Minor 7", "Minor 9" }, "Chord played by one key in Chord mode.");
    B.f ("glide", "Glide", 0, "Pitch glide in Mono and Legato mode.", PFmt::Seconds, 0, 3, 0.35f);
    B.i ("trans", "Transpose", 0, -24, 24, "Transposes every note.", PFmt::Semis);
    B.f ("velc", "Velocity Curve", 0.5f, "Soft to hard response.");
    B.b ("mpe", "MPE", false, "MPE lower zone: every note has its own channel. Also switched on by an MPE Configuration Message.");
    B.i ("mpech", "MPE Channels", 15, 1, 15, "Number of member channels, starting at channel 2.");
    B.i ("mpebend", "MPE Bend Range", 48, 1, 96, "Bend range per note. Must match the controller.", PFmt::Semis);
    B.i ("bend", "Bend Range", 2, 0, 48, "Bend range of the wheel.", PFmt::Semis);
    const Strs dims { "Off", "Physical Pressure", "Friction", "Material Morph", "Instability", "Energy" };
    B.c ("pdst", "Pressure To", 1, dims, "What aftertouch and MPE pressure control.");
    B.c ("tdst", "Timbre To", 2, dims, "What the MPE timbre dimension (CC74 per note) controls.");
    B.f ("pamt", "Pressure Depth", 0.7f, "Depth of the pressure response.");
    B.f ("tamt", "Timbre Depth", 0.7f, "Depth of the timbre response.");

    B.prefix = "perf"; B.group = "PERFORMANCE";
    B.f ("motion", "Motion Wheel", 0, "Speeds up the MOTION engine. CC1 by default.");
    B.f ("expr", "Expression", 1, "Overall expression. CC11 by default.");
    B.f ("morph", "Material Morph", 0.5f, "Shifts the material of every object. CC74 by default.");
    B.b ("hold", "Resonance Hold", false, "Holds notes and lets everything ring. CC64 by default.");

    B.prefix = "seq"; B.group = "SEQUENCER";
    B.b ("on", "Sequencer", false, "Switches the sequencer on.");
    B.c ("run", "Run", 2, { "Always", "With Host", "While Key Held" }, "When the sequencer plays.");
    B.b ("sync", "Host Tempo", true, "Uses the host tempo. Off: uses the internal tempo.");
    B.f ("tempo", "Tempo", 110, "Internal tempo.", PFmt::Bpm, 40, 240);
    B.f ("swing", "Swing", 0, "Delays every second step.");
    B.f ("human", "Humanize", 0.1f, "Small random timing and velocity changes.");
    B.b ("keys", "Keys Sound", true, "Off: played keys only transpose the sequencer.");
    B.b ("gen", "Generative Mode", false, "Builds the pattern from the four controls below instead of the steps.");
    B.f ("gdens", "Density", 0.45f, "How many steps are filled.");
    B.f ("gprob", "Probability", 0.9f, "Chance that a generated step plays.");
    B.f ("gvar", "Variation", 0.25f, "How much the pattern changes from one round to the next.");
    B.i ("gseed", "Seed", 1, 1, 999, "The same seed always gives the same pattern.");
    Strs tgt = eng; tgt.push_back ("ALL ENABLED");
    const int laneT[] = { 0, 3, 4, 5 };
    for (int l = 0; l < kNumLanes; ++l)
    {
        const auto n = std::to_string (l + 1); B.prefix = "ln" + n; const std::string g = "Lane " + n + " ";
        B.b ("on", S (g + "On"), l == 0, "Enables the lane.");
        B.c ("tgt", S (g + "Engine"), laneT[l], tgt, "The engine that this lane plays. It sounds even if the engine is off for the keys.");
        B.i ("len", S (g + "Length"), 16, 1, 16, "Number of steps. Different lengths give polymetric patterns.");
        B.c ("dir", S (g + "Direction"), 0, { "Forward", "Reverse", "Ping-Pong", "Random" }, "Playing order.");
        B.c ("div", S (g + "Step"), 10, kDivNames, "Length of one step.");
        B.i ("root", S (g + "Pitch"), 0, -36, 36, "Transposes the lane.", PFmt::Semis);
    }

    B.prefix = "fx"; B.group = "EFFECTS";
    B.b ("rev", "Reverb On", true, "Resonance Reverb.");
    B.c ("revtype", "Space", 0, { "Room", "Hall", "Large Metal Space", "Infinite Resonance" }, "Kind of space.");
    B.f ("revdec", "Decay", 2.0f, "Reverb time.", PFmt::Seconds, 0.1f, 30, 0.35f);
    B.f ("revdamp", "Damping", 0.4f, "Absorption of high frequencies.");
    B.f ("revwid", "Width", 1.0f, "Stereo width of the reverb.");
    B.b ("revfrz", "Freeze", false, "Holds the current sound in the reverb.");
    B.f ("revmix", "Mix", 0.8f, "Level of the reverb return.");
    B.b ("dly", "Delay On", true, "Metallic Delay.");
    B.b ("dlysync", "Sync", true, "Locks to the tempo.");
    B.f ("dlytime", "Delay Time", 0.3f, "Time in free mode.", PFmt::Seconds, 0.001f, 2, 0.4f);
    B.c ("dlydiv", "Division", 6, kDivNames, "Time when synchronised.");
    B.f ("dlyfb", "Feedback", 0.4f, "Repeats.");
    B.f ("dlyres", "Resonance", 0.2f, "Metallic ringing in the repeats.");
    B.f ("dlydiff", "Diffusion", 0.3f, "Smears the repeats.");
    B.f ("dlymod", "Modulation", 0.15f, "Wobble of the delay time.");
    B.f ("dlyoff", "Stereo Offset", 0.3f, "Time difference between left and right.");
    B.f ("dlymix", "Mix", 0.8f, "Level of the delay return.");
    B.b ("sat", "Saturation On", false, "Saturation, 2x oversampled.");
    B.c ("sattype", "Type", 0, { "Analog", "Soft Clip", "Hard Clip", "Tube-like" }, "Shape of the curve.");
    B.f ("satdrv", "Drive", 0.3f, "Input gain.");
    B.f ("sattone", "Tone", 0.6f, "Low-pass after the saturation.");
    B.f ("satmix", "Mix", 1.0f, "Dry to wet.");
    B.b ("sp", "Spectral On", false, "Spectral Shaper: a bank of peaks that follows the played note.");
    B.f ("spbri", "Brightness", 0, "Tilts the spectrum.", PFmt::Bipolar, -1, 1);
    B.f ("spharm", "Harmonic Emphasis", 0.4f, "Boosts the partials of the played note.");
    B.f ("spinh", "Inharmonicity", 0, "Stretches the emphasised partials.");
    B.f ("sppk", "Resonant Peaks", 0.4f, "Sharpness of the peaks.");
    B.f ("spwid", "Spectral Width", 0.3f, "Shifts the peaks apart in left and right.");
    B.f ("spmix", "Mix", 0.7f, "Dry to wet.");
    B.b ("tr", "Transient On", false, "Transient Designer.");
    B.f ("tratk", "Attack", 0.3f, "Raises or lowers the attack.", PFmt::Bipolar, -1, 1);
    B.f ("trsus", "Sustain", 0, "Raises or lowers the body.", PFmt::Bipolar, -1, 1);
    B.f ("trdec", "Decay", 0.15f, "Time in which the attack passes into the body.", PFmt::Seconds, 0.01f, 1, 0.4f);
    B.f ("trsens", "Sensitivity", 0.5f, "How easily an attack is detected.");
    B.f ("trmix", "Mix", 1.0f, "Dry to wet.");
    B.b ("sz", "Spatializer On", true, "Spatializer.");
    B.f ("szwid", "Stereo Width", 1.0f, "0%: mono. 100%: unchanged. 200%: wide.", PFmt::Percent, 0, 2);
    B.f ("szbal", "Balance", 0, "Left/right level.", PFmt::Pan, -1, 1);
    B.f ("szpan", "Pan", 0, "Moves the whole image.", PFmt::Pan, -1, 1);
    B.f ("szmove", "Movement", 0, "Slow travel through the stereo field.");
    B.f ("szrate", "Movement Rate", 0.2f, "Speed of the travel.", PFmt::Hz, 0.02f, 10, 0.35f);
    B.f ("szmod", "Stereo Modulation", 0, "Slowly shifting time difference between the sides.");
    B.prefix = "tec"; B.group = "TECTONICS";
    B.b ("on", "Tectonics", false, "A simulated fault drives all enabled engines for as long as a key is held.");
    B.f ("plate", "Plate Speed", 0.35f, "How fast stress builds up. Slow plates rupture rarely. Aftertouch speeds them up.");
    B.f ("casc", "Cascade", 0.7f, "How much stress a slipping block hands on. High values let small slips grow into long ruptures.");
    B.f ("rough", "Fault Roughness", 0.5f, "Uneven strength of the fault: regular or unpredictable.");
    B.f ("strain", "Strain", 0.4f, "Stress stretches everything: pitch climbs under load and falls when the fault gives way.");
    B.f ("judder", "Judder", 0.0f, "The plate tears loose in heavy, almost even jerks instead of one slide, and ends with a last blow after a pause.");
    B.f ("jrate", "Judder Rate", 7.4f, "Speed of the pulses. The motion wheel (CC1) speeds them up to four times.", PFmt::Hz, 0.5f, 20, 0.4f);
    B.c ("jchar", "Judder Character", 0, { "Round", "Gritty", "Raw" }, "Round: deep, with adjustable tone. Gritty and Raw: the two earlier, rougher voices.");
    B.f ("jtone", "Judder Tone", 0.25f, "For the Round character. 0%: deep and round. 100%: rough and grinding.");
    B.b ("jsync", "Pulse Sync", false, "Locks the pulses to the tempo.");
    B.c ("jdiv", "Pulse Division", 10, kDivNames, "Length of one pulse when synchronised.");
    B.b ("jhold", "Keep Pulsing", false, "On: once torn loose, the plate goes on pulsing for as long as the key is held.");
    B.f ("ground", "Ground", 0.6f, "Level of the ground itself, a huge body from about 27 Hz.");
    B.f ("gdec", "Ground Decay", 4.0f, "How long the ground keeps shaking.", PFmt::Seconds, 0.2f, 20, 0.4f);
    B.f ("debris", "Debris", 0.5f, "Rock and metal that crack, crush and fall with every rupture.");
    B.f ("dsize", "Debris Size", 0.5f, "Gravel to boulders.");
    B.f ("struct", "Structure", 0.0f, "Hull, mine or cavern that carries all engines. Works without the fault as well.");
    B.f ("ssize", "Structure Size", 0.6f, "Length of the resonant paths.");
    B.f ("sdec", "Structure Decay", 5.0f, "How long the structure rings.", PFmt::Seconds, 0.2f, 30, 0.4f);
    B.f ("stone", "Structure Tone", 0.45f, "Rock to bright steel.");
    B.f ("drift", "Drift", 0.0f, "Slow, endless change of material, position, tension and place of every object.");
    B.f ("drate", "Drift Rate", 0.12f, "Speed of the drift.", PFmt::Hz, 0.01f, 2, 0.35f);
    B.f ("weight", "Weight", 0.0f, "Low end: louder, centred and overdriven.");
    B.f ("dens", "Density", 0.0f, "Slow compression that welds everything into one mass.");
    B.f ("level", "Preset Level", 0, "Output level of this sound.", PFmt::Db, -30, 30);
    B.prefix = "master"; B.group = "MASTER";
    B.f ("vol", "Master Volume", 0, "Output level. A safety limiter follows.", PFmt::Db, -60, 6, 2.0f);
    return B.t;
}
} // namespace

const std::vector<ParamDef>& paramTable() { static const auto t = build(); return t; }

int findParam (const std::string& id)
{
    static const auto map = [] { std::unordered_map<std::string, int> m; int i = 0; for (auto& d : paramTable()) m[d.id] = i++; return m; }();
    const auto it = map.find (id);
    return it == map.end() ? -1 : it->second;
}

const std::vector<int>& modDestinations()
{
    static const auto v = [] {
        std::vector<int> d { -1, -2 };
        for (int i = 0; i < kVoiceParams; ++i) if (paramTable()[(size_t) i].modulatable) d.push_back (i);
        for (int x : { X_RevMix, X_RevDecay, X_DlyFb, X_DlyMix, X_SatDrive, X_SpBright, X_SpPeaks, X_SzWidth }) d.push_back (kFx + x);
        d.push_back (kTec + T_JRate); d.push_back (kTec + T_Plate);
        return d; }();
    return v;
}
const std::vector<std::string>& modDestinationNames() { return paramTable()[(size_t) (kSlot + S_Dst)].choices; }

std::string ParamDef::toText (float v) const
{
    char b[64];
    if (type == PType::Choice) return choices[(size_t) clampf (std::round (v), 0, (float) choices.size() - 1)];
    if (type == PType::Bool) return v > 0.5f ? "On" : "Off";
    switch (fmt)
    {
        case PFmt::Percent: std::snprintf (b, 64, "%.0f %%", v * 100); break;
        case PFmt::Bipolar: std::snprintf (b, 64, "%+.0f %%", v * 100); break;
        case PFmt::Seconds: if (v < 0.9995f) std::snprintf (b, 64, "%.0f ms", v * 1000); else std::snprintf (b, 64, "%.2f s", v); break;
        case PFmt::Db: if (v <= mn) return "-inf"; std::snprintf (b, 64, "%.1f dB", v); break;
        case PFmt::Hz: std::snprintf (b, 64, "%.2f Hz", v); break;
        case PFmt::Semis: std::snprintf (b, 64, type == PType::Int ? "%+.0f st" : "%+.1f st", v); break;
        case PFmt::Cents: std::snprintf (b, 64, "%+.0f ct", v); break;
        case PFmt::Bpm: std::snprintf (b, 64, "%.1f BPM", v); break;
        case PFmt::Pan: { const int p = (int) std::lround (v * 100); if (p == 0) return "Centre"; std::snprintf (b, 64, "%d %s", std::abs (p), p < 0 ? "L" : "R"); break; }
        case PFmt::Material: { const int i = (int) std::lround (v); const float d = v - (float) i; if (std::fabs (d) < 0.05f) return materialName (i);
                               std::snprintf (b, 64, "%s %+.0f%%", materialName (i), d * 100); break; }
        case PFmt::Plain: std::snprintf (b, 64, "%.0f", v); break;
    }
    return b;
}
} // namespace tecton
