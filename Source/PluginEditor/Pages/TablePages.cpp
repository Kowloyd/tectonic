#include "../Controls.h"
using namespace juce; using namespace tecton;
namespace ui
{
class ModPage final : public Page
{
public:
    explicit ModPage (TectonProcessor& p) : Page (p)
    {
        for (int l = 0; l < 2; ++l)
        {
            const int y = l * 118, b = kMod + l * 5; add (b + M_L1Rate, "Rate").setBounds (18, y + 28, 78, 82); add (b + M_L1Shape, "Shape").setBounds (102, y + 28, 96, 38); add (b + M_L1Div, "Division").setBounds (204, y + 28, 76, 38); add (b + M_L1Sync, "Sync").setBounds (102, y + 78, 84, 22); add (b + M_L1Retrig, "Retrigger").setBounds (190, y + 78, 110, 22);
            const int e = kMod + M_E1A + l * 4, ye = 236 + l * 118; const char* n[] = { "Attack", "Decay", "Sustain", "Release" }; for (int i = 0; i < 4; ++i) add (e + i, n[i]).setBounds (18 + i * 72, ye + 28, 70, 82);
            add (kMod + M_R1Rate + l * 2, "Rate " + String (l + 1)).setBounds (16 + l * 98, 500, 48, 74); add (kMod + M_R1Smooth + l * 2, "Smooth").setBounds (64 + l * 98, 500, 48, 74);
        }
        add (kMod + M_SHRate, "S&H Rate").setBounds (222, 500, 78, 74); add (kMod + M_SHSrc, "S&H Source").setBounds (18, 588, 120, 38);
        for (int s = 0; s < kNumSlots; ++s) { const int b = kSlot + s * kSlotFields, y = 38 + s * 50; add (b + S_Src, "", false).setBounds (372, y + 11, 148, 24); add (b + S_Dst, "", false).setBounds (544, y + 11, 222, 24); add (b + S_Amt, "", false).setBounds (776, y - 1, 72, 48); add (b + S_Pol, "", false).setBounds (856, y + 11, 102, 24); add (b + S_Curve, "", false).setBounds (964, y + 11, 112, 24); }
    }
    void tick() override { act = proc.engine.modActivity.load(); repaint (330, 34, 38, 606); }
    void paint (Graphics& g) override
    {
        for (int l = 0; l < 2; ++l) { drawPanel (g, { 10, l * 118, 302, 113 }, "LFO " + String (l + 1)); drawPanel (g, { 10, 236 + l * 118, 302, 113 }, "ENVELOPE " + String (l + 1)); } drawPanel (g, { 10, 472, 302, 170 }, "RANDOM  /  SAMPLE & HOLD"); drawPanel (g, { 320, 0, 770, 642 }, "");
        g.setColour (dim); g.setFont (font (11.5f)); const std::pair<const char*, int> h[] = { { "Source", 372 }, { "Target", 544 }, { "Amount", 792 }, { "Polarity", 856 }, { "Curve", 964 } }; for (auto& [s, x] : h) g.drawText (s, x, 12, 100, 16, Justification::centredLeft);
        for (int s = 0; s < kNumSlots; ++s) { const int y = 38 + s * 50; if (s) { g.setColour (line); g.drawHorizontalLine (y - 2, 330, 1080); } drawLed (g, { 336, (float) y + 19, 7, 7 }, act >> s & 1 ? 1.0f : 0.05f); g.setColour (dim); g.setFont (font (11.5f)); g.drawText (String (s + 1), 348, y + 14, 20, 18, Justification::centredLeft); g.drawArrow ({ 524, (float) y + 23, 540, (float) y + 23 }, 1.5f, 6, 6); }
    }
private: unsigned act = 0;
};

class FxPage final : public Page
{
    struct Box { const char* name; int on; std::vector<int> ids; };
    static const std::vector<Box>& boxes() { static const std::vector<Box> b { { "RESONANCE REVERB", X_RevOn, { X_RevType, X_RevFreeze, X_RevDecay, X_RevDamp, X_RevWidth, X_RevMix } }, { "METALLIC DELAY", X_DlyOn, { X_DlyDiv, X_DlySync, X_DlyTime, X_DlyFb, X_DlyRes, X_DlyDiff, X_DlyMod, X_DlyOffs, X_DlyMix } }, { "SATURATION", X_SatOn, { X_SatType, X_SatDrive, X_SatTone, X_SatMix } },
        { "SPECTRAL SHAPER", X_SpOn, { X_SpBright, X_SpHarm, X_SpInh, X_SpPeaks, X_SpWidth, X_SpMix } }, { "TRANSIENT DESIGNER", X_TrOn, { X_TrAtk, X_TrSus, X_TrDec, X_TrSens, X_TrMix } }, { "SPATIALIZER", X_SzOn, { X_SzWidth, X_SzBal, X_SzPan, X_SzMove, X_SzRate, X_SzMod } } }; return b; }
    static Rectangle<int> area (int i) { return { 10 + (i % 3) * 363, (i / 3) * 325, 354, 317 }; }
public:
    explicit FxPage (TectonProcessor& p) : Page (p)
    {
        for (int i = 0; i < 6; ++i)
        {
            const auto a = area (i); auto& b = boxes()[(size_t) i]; add (kFx + b.on, "", false).setBounds (a.getRight() - 50, a.getY() + 4, 34, 20); int y = a.getY() + 34, x = a.getX() + 18; std::vector<int> k;
            for (int id : b.ids) { const auto t = paramTable()[(size_t) (kFx + id)].type; add (kFx + id); if (t == PType::Choice) { place (kFx + id, x, y, 176, 38); x += 190; } else if (t == PType::Bool) { place (kFx + id, x, y + 15, 110, 22); } else k.push_back (kFx + id); } if (k.size() != b.ids.size()) y += 46;
            const int cols = k.size() > 6 ? 4 : 3; grid (*this, k, { a.getX() + 12, y, a.getWidth() - 24, 230 }, cols, 112);
        }
    }
    void paint (Graphics& g) override { for (int i = 0; i < 6; ++i) drawPanel (g, area (i), boxes()[(size_t) i].name); }
};

/** Mixer, voice allocation and everything about MIDI. */
class AdvancedPage final : public Page
{
public:
    explicit AdvancedPage (TectonProcessor& p) : Page (p)
    {
        for (int e = 0; e < 6; ++e) { const int x = 18 + e * 108; add (ep (e, C_Level)).setBounds (x, 46, 60, 74); add (ep (e, C_Pan)).setBounds (x, 124, 60, 70); add (ep (e, C_Rev), "Reverb").setBounds (x, 198, 50, 66); add (ep (e, C_Dly), "Delay").setBounds (x + 50, 198, 50, 66); add (ep (e, C_On), "On").setBounds (x + 2, 268, 96, 20); add (ep (e, C_Mute)).setBounds (x + 2, 289, 96, 20); add (ep (e, C_Solo)).setBounds (x + 2, 310, 96, 20); add (ep (e, C_Route), "", false).setBounds (x, 334, 98, 22); }
        const int v = kVoice; add (v + V_Mode).setBounds (690, 32, 122, 38); add (v + V_Chord).setBounds (820, 32, 122, 38); add (v + V_Steal).setBounds (950, 32, 126, 38); int k = 0; for (int i : { (int) V_Max, (int) V_Uni, (int) V_Detune, (int) V_Spread, (int) V_Glide, (int) V_Transpose, (int) V_VelCurve, (int) V_Bend }) { add (v + i).setBounds (690 + (k % 4) * 97, 82 + (k / 4) * 90, 92, 84); ++k; }
        add (v + V_Mpe).setBounds (690, 304, 90, 22); add (v + V_PressDst).setBounds (690, 330, 140, 38); add (v + V_TimbDst).setBounds (690, 372, 140, 38); k = 0; for (int i : { (int) V_MpeCh, (int) V_MpeBend, (int) V_PressAmt, (int) V_TimbAmt }) { add (v + i).setBounds (842 + (k % 3) * 80, 300 + (k / 3) * 58, 78, k < 3 ? 70 : 54); ++k; }
        place (v + V_TimbAmt, 842, 372, 78, 70); place (v + V_PressAmt, 1002, 300, 78, 70); k = 0; for (int i : { (int) F_Motion, (int) F_Expr, (int) F_Morph }) add (kPerf + i).setBounds (690 + k++ * 97, 482, 92, 90); add (kPerf + F_Hold).setBounds (984, 510, 100, 28);
    }
    void tick() override { for (int e = 0; e < 6; ++e) repaint (18 + e * 108 + 64, 50, 12, 140); if (++n % 10 == 0) repaint (10, 376, 664, 266); }
    void paint (Graphics& g) override
    {
        drawPanel (g, { 10, 0, 664, 368 }, "MIXER"); drawPanel (g, { 682, 0, 408, 270 }, "VOICES"); drawPanel (g, { 682, 278, 408, 172 }, "MPE AND PRESSURE"); drawPanel (g, { 682, 458, 408, 184 }, "PERFORMANCE"); drawPanel (g, { 10, 376, 664, 266 }, "MIDI CONTROLLERS");
        for (int e = 0; e < 6; ++e) { const int x = 18 + e * 108; if (e) { g.setColour (line); g.drawVerticalLine (x - 5, 34, 356); } g.setColour (text); g.setFont (font (11.5f, true)); g.drawText (engineShort (e), x, 28, 100, 16, Justification::centredLeft); const Rectangle<float> m ((float) x + 66, 52, 7, 136); g.setColour (inset); g.fillRect (m); const float k = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (proc.engine.meter[e].load(), -60.0f) + 60) / 60); g.setColour (amber); g.fillRect (m.withTop (m.getBottom() - k * m.getHeight())); }
        g.setFont (font (12.5f)); int r = 0; for (int c = 0; c < 128 && r < 20; ++c) { const int p = proc.engine.ccMap[(size_t) c].load(); if (p < 0) continue; const int x = 26 + (r / 10) * 320, y = 404 + (r % 10) * 20; g.setColour (amber); g.drawText ("CC " + String (c), x, y, 54, 18, Justification::centredLeft); g.setColour (text); const auto& d = paramTable()[(size_t) p]; g.drawText (String (d.group) + ": " + String (d.name), x + 56, y, 250, 18, Justification::centredLeft); ++r; }
        const int l = proc.engine.learnTarget.load(); g.setColour (l >= 0 ? amber : dim); g.setFont (font (12)); g.drawFittedText (l >= 0 ? "Waiting for a controller for " + String (paramTable()[(size_t) l].name) + "..." : "Right click any control and choose MIDI Learn, then move a controller. The same menu removes the assignment.", { 26, 608, 632, 28 }, Justification::centredLeft, 2);
        g.setColour (dim); g.setFont (font (11.5f)); g.drawFittedText ("Moved by CC1, CC11, CC74 and CC64 unless you assign other controllers.", { 698, 580, 376, 50 }, Justification::topLeft, 2);
    }
private: int n = 0;
};
std::unique_ptr<Page> makeModPage (TectonProcessor& p) { return std::make_unique<ModPage> (p); }
std::unique_ptr<Page> makeFxPage (TectonProcessor& p) { return std::make_unique<FxPage> (p); }
std::unique_ptr<Page> makeAdvancedPage (TectonProcessor& p) { return std::make_unique<AdvancedPage> (p); }
}
