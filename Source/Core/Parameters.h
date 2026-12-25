#pragma once
// The one and only parameter table. The DSP core, the plug-in wrapper, the GUI,
// the presets and the tests are all generated from it.
#include <string>
#include <vector>
#include "../Utilities/DspUtil.h"

namespace tecton
{
enum EngineId { Impact, Spring, Friction, Resonator, Membrane, Motion, kNumEngines };

// Parameters that every engine has.
enum Common { C_On, C_Model, C_Level, C_Pan, C_Mute, C_Solo, C_Rev, C_Dly, C_Route, C_Trig, C_Tuned,
              C_Tune, C_Fine, C_Atk, C_Ring, C_LRate, C_LDepth, C_LDest, C_Body, C_BSize, C_Fault, kNumCommon };

namespace imp  { enum { Force = kNumCommon, Hard, Mass, Mat, Res, Dec, Pos, Var, Inh, Damp, Noise, End }; }
namespace spr  { enum { Tens = kNumCommon, Len, Mass, Elas, Damp, Exc, Res, Disp, Inst, Nonl, Mat, End }; }
namespace fric { enum { Amt = kNumCommon, Pres, Speed, Rough, Area, Mat, Grain, Res, Inst, Noise, Damp, End }; }
namespace reso { enum { Mat = kNumCommon, Size, Geo, Harm, Res, Damp, Inh, Exc, Bright, Inst, Pos, End }; }
namespace mem  { enum { Tens = kNumCommon, Thick, Diam, Mat, ExcType, Exc, Damp, Res, Inst, Inh, Noise, Pos, End }; }
namespace mot  { enum { Grav = kNumCommon, Mass, Vel, Rot, Energy, Fric, Rate, Rand, Size, Dens, Damp, Space, Mat, Sync, Div, Det, End }; }

constexpr int kEngineCount[kNumEngines] = { imp::End, spr::End, fric::End, reso::End, mem::End, mot::End };
constexpr int engineBase (int e) { int b = 0; for (int i = 0; i < e; ++i) b += kEngineCount[i]; return b; }
constexpr int kEngineParamsEnd = engineBase (kNumEngines);
constexpr int ep (int e, int p) { return engineBase (e) + p; }

enum PhysId { PMass, PGrav, PTens, PFric, PElas, PDamp, PInst, PEnergy, kNumPhys };
constexpr int kPhys = kEngineParamsEnd;
constexpr int kVoiceParams = kPhys + kNumPhys;              // everything up to here is modulated per voice

constexpr int kNumMacros = 4;
constexpr int kMacro = kVoiceParams;                         // 4 values, then 4 x 8 amounts
constexpr int kMacroAmt = kMacro + kNumMacros;
constexpr int kNumRoutes = 12;
enum RouteField { R_On, R_Src, R_Dst, R_Amt, R_Type, R_Couple, R_Fb, R_Damp, kRouteFields };
constexpr int kRoute = kMacroAmt + kNumMacros * kNumPhys;

enum ModGlobal { M_L1Rate, M_L1Shape, M_L1Sync, M_L1Div, M_L1Retrig, M_L2Rate, M_L2Shape, M_L2Sync, M_L2Div, M_L2Retrig,
                 M_E1A, M_E1D, M_E1S, M_E1R, M_E2A, M_E2D, M_E2S, M_E2R,
                 M_R1Rate, M_R1Smooth, M_R2Rate, M_R2Smooth, M_SHRate, M_SHSrc, kNumModGlobal };
constexpr int kMod = kRoute + kNumRoutes * kRouteFields;
constexpr int kNumSlots = 12;
enum SlotField { S_Src, S_Dst, S_Amt, S_Pol, S_Curve, kSlotFields };
constexpr int kSlot = kMod + kNumModGlobal;

enum VoiceP { V_Mode, V_Max, V_Steal, V_Uni, V_Detune, V_Spread, V_Chord, V_Glide, V_Transpose, V_VelCurve,
              V_Mpe, V_MpeCh, V_MpeBend, V_Bend, V_PressDst, V_TimbDst, V_PressAmt, V_TimbAmt, kNumVoiceP };
constexpr int kVoice = kSlot + kNumSlots * kSlotFields;
enum PerfP { F_Motion, F_Expr, F_Morph, F_Hold, kNumPerf };
constexpr int kPerf = kVoice + kNumVoiceP;

enum SeqP { Q_On, Q_Run, Q_Sync, Q_Tempo, Q_Swing, Q_Human, Q_Keys, Q_Gen, Q_GDens, Q_GProb, Q_GVar, Q_GSeed, kNumSeqP };
constexpr int kSeq = kPerf + kNumPerf;
constexpr int kNumLanes = 4, kNumSteps = 16;
enum LaneP { L_On, L_Target, L_Len, L_Dir, L_Div, L_Root, kLaneFields };
constexpr int kLane = kSeq + kNumSeqP;

enum FxP { X_RevOn, X_RevType, X_RevDecay, X_RevDamp, X_RevWidth, X_RevFreeze, X_RevMix,
           X_DlyOn, X_DlySync, X_DlyTime, X_DlyDiv, X_DlyFb, X_DlyRes, X_DlyDiff, X_DlyMod, X_DlyOffs, X_DlyMix,
           X_SatOn, X_SatType, X_SatDrive, X_SatTone, X_SatMix,
           X_SpOn, X_SpBright, X_SpHarm, X_SpInh, X_SpPeaks, X_SpWidth, X_SpMix,
           X_TrOn, X_TrAtk, X_TrSus, X_TrDec, X_TrSens, X_TrMix,
           X_SzOn, X_SzWidth, X_SzBal, X_SzPan, X_SzMove, X_SzRate, X_SzMod, kNumFx };
constexpr int kFx = kLane + kNumLanes * kLaneFields;
enum TecP { T_On, T_Plate, T_Cascade, T_Rough, T_Strain, T_Judder, T_JRate, T_JChar, T_JTone, T_JSync, T_JDiv, T_JHold, T_Ground, T_GDecay, T_Debris, T_DSize, T_Struct, T_SSize, T_SDecay, T_STone, T_Drift, T_DRate, T_Weight, T_Density, T_Level, kNumTec };
constexpr int kTec = kFx + kNumFx;
constexpr int kMaster = kTec + kNumTec;
constexpr int kNumParams = kMaster + 1;

enum class PType : uint8_t { Float, Int, Bool, Choice };
enum class PFmt : uint8_t { Percent, Bipolar, Seconds, Db, Hz, Semis, Cents, Bpm, Material, Plain, Pan };

struct ParamDef
{
    std::string id, name, group, tip;
    PType type = PType::Float;
    PFmt fmt = PFmt::Percent;
    float mn = 0, mx = 1, def = 0, skew = 1;
    std::vector<std::string> choices;
    bool modulatable = false;

    float toNorm (float v) const noexcept
    {
        const float p = clamp01 ((v - mn) / (mx - mn));
        return skew == 1.0f ? p : std::pow (p, skew);
    }
    float fromNorm (float n) const noexcept
    {
        n = clamp01 (n);
        return mn + (mx - mn) * (skew == 1.0f ? n : std::pow (n, 1.0f / skew));
    }
    float legal (float v) const noexcept
    {
        v = clampf (sane (v), mn, mx);
        return type == PType::Float ? v : std::round (v);
    }
    std::string toText (float v) const;
};

const std::vector<ParamDef>& paramTable();
int findParam (const std::string& id);                      // -1 when unknown
const std::vector<int>& modDestinations();                  // entry 0 is "None" (-1), 1 is voice pitch (-2)
const std::vector<std::string>& modDestinationNames();
const char* engineName (int e);
const std::vector<std::string>& modSourceNames();

enum ModSource { MS_None, MS_Lfo1, MS_Lfo2, MS_Env1, MS_Env2, MS_Rand1, MS_Rand2, MS_SH, MS_Motion, MS_Vel, MS_Press,
                 MS_Timbre, MS_Bend, MS_Key, MS_Wheel, MS_Expr, MS_Mac1, MS_Mac2, MS_Mac3, MS_Mac4,
                 MS_PMass, MS_PGrav, MS_PTens, MS_PFric, MS_PElas, MS_PDamp, MS_PInst, MS_PEnergy, MS_Stress, MS_Rupture, kNumModSources };

/** Note divisions in quarter notes, used by every tempo-synchronised part. */
constexpr float kDivBeats[] = { 4.0f, 2.0f, 4.0f/3.0f, 1.5f, 1.0f, 2.0f/3.0f, 0.75f, 0.5f, 1.0f/3.0f, 0.375f, 0.25f, 1.0f/6.0f, 0.125f };
constexpr int kNumDivs = 13;
} // namespace tecton
