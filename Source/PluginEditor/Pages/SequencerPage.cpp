#include "../Controls.h"
using namespace juce; using namespace tecton;
namespace ui
{
class SequencerPage final : public Page
{
public:
    explicit SequencerPage (TectonProcessor& p) : Page (p)
    {
        add (kSeq + Q_On).setBounds (22, 32, 104, 22); add (kSeq + Q_Sync).setBounds (22, 58, 104, 22); add (kSeq + Q_Keys).setBounds (22, 84, 104, 22); add (kSeq + Q_Run).setBounds (132, 32, 128, 38);
        int x = 270; for (int i : { (int) Q_Tempo, (int) Q_Swing, (int) Q_Human }) { add (kSeq + i).setBounds (x, 26, 78, 86); x += 82; }
        add (kSeq + Q_Gen).setBounds (548, 32, 140, 22); x = 690; for (int i : { (int) Q_GDens, (int) Q_GProb, (int) Q_GVar, (int) Q_GSeed }) { add (kSeq + i).setBounds (x, 26, 78, 86); x += 80; }
        write.setBounds (548, 62, 132, 24); write.setTooltip ("Copies the generated pattern into the steps, where it can be edited"); write.onClick = [this] { capture(); }; clear.setBounds (548, 90, 132, 20); clear.setTooltip ("Switches all steps of all lanes off"); clear.onClick = [this] { for (int l = 0; l < 4; ++l) for (int s = 0; s < 16; ++s) proc.engine.pattern.set (l, s, St_On, 0); repaint(); }; addAndMakeVisible (write); addAndMakeVisible (clear);
        for (int f = 0; f < kStepFields; ++f) { auto* b = fields.add (new TextButton (stepFieldInfo (f).name)); b->setBounds (238 + f * 106, 126, 103, 24); b->onClick = [this, f] { field = f; mark(); }; b->setTooltip (f == St_On ? "Click steps on and off" : "Drag in a step to change this value; double click for the default"); addAndMakeVisible (b); } field = St_Vel; mark();
        for (int l = 0; l < 4; ++l) { const int b = kLane + l * kLaneFields, y = laneY (l); add (b + L_On, "Lane " + String (l + 1)).setBounds (20, y + 8, 94, 20); add (b + L_Target, "", false).setBounds (116, y + 7, 112, 22); add (b + L_Div, "", false).setBounds (20, y + 34, 62, 22); add (b + L_Dir, "", false).setBounds (86, y + 34, 84, 22); add (b + L_Len).setBounds (22, y + 58, 66, 58); add (b + L_Root).setBounds (92, y + 58, 66, 58); }
    }
    void tick() override { repaint (236, 152, 860, 490); }
    void paint (Graphics& g) override
    {
        drawPanel (g, { 10, 0, 520, 118 }, "SEQUENCER"); drawPanel (g, { 538, 0, 552, 118 }, "GENERATIVE MODE"); const bool gen = proc.engine.getParam (kSeq + Q_Gen) > 0.5f;
        for (int l = 0; l < 4; ++l)
        {
            drawPanel (g, { 10, laneY (l), 1080, 117 }, ""); const int len = (int) proc.engine.getParam (kLane + l * kLaneFields + L_Len), play = proc.engine.sequencer.playing[l].load();
            for (int s = 0; s < 16; ++s)
            {
                const auto r = cell (l, s).toFloat(); const bool in = s < len, on = value (l, s, St_On, gen) > 0.5f; g.setColour (s % 4 == 0 ? inset.brighter (0.06f) : inset); g.fillRoundedRectangle (r, 3);
                if (in) { const auto& i = stepFieldInfo (field); const float v = value (l, s, field, gen), n = (v - i.mn) / (i.mx - i.mn), z = i.mn < 0 ? -i.mn / (i.mx - i.mn) : 0; auto a = r.reduced (3).withTrimmedBottom (13); if (field == St_On) { if (on) { g.setColour (amber); g.fillRoundedRectangle (a, 2); } } else { const float y0 = a.getBottom() - z * a.getHeight(), y1 = a.getBottom() - n * a.getHeight(); g.setColour (on ? amber.withAlpha (0.85f) : alu.withAlpha (0.18f)); g.fillRect (a.getX(), jmin (y0, y1), a.getWidth(), jmax (1.5f, std::abs (y1 - y0))); }
                    g.setColour (on ? text : dim.darker (0.3f)); g.setFont (font (10)); g.drawText (label (field, v), r.withTrimmedTop (r.getHeight() - 14), Justification::centred); }
                else { g.setColour (ground.withAlpha (0.6f)); g.fillRoundedRectangle (r, 3); }
                if (play == s) { g.setColour (terra.brighter (0.4f)); g.drawRoundedRectangle (r, 3, 2); }
            }
        }
        if (gen) { g.setColour (dim); g.setFont (font (11)); g.drawText ("Generated pattern shown", 552, 6, 520, 14, Justification::centredRight); }
    }
    void mouseDown (const MouseEvent& e) override { const auto h = hit (e.getPosition()); lane = h.first; if (lane < 0) return; const bool quick = field == St_On || e.mods.isPopupMenu(); paintOn = proc.engine.pattern.get (h.first, h.second, St_On) < 0.5f; toggle = quick; edit (e); }
    void mouseDrag (const MouseEvent& e) override { if (lane >= 0) edit (e); }
    void mouseDoubleClick (const MouseEvent& e) override { const auto h = hit (e.getPosition()); if (h.first >= 0 && field != St_On) { proc.engine.pattern.set (h.first, h.second, field, stepFieldInfo (field).def); repaint(); } }
private:
    static int laneY (int l) { return 156 + l * 122; }
    static Rectangle<int> cell (int l, int s) { return { 238 + s * 53, laneY (l) + 8, 50, 101 }; }
    std::pair<int, int> hit (Point<int> p) const { for (int l = 0; l < 4; ++l) for (int s = 0; s < 16; ++s) if (cell (l, s).contains (p)) return { l, s }; return { -1, -1 }; }
    float value (int l, int s, int f, bool gen) const
    {
        if (! gen) return proc.engine.pattern.get (l, s, f);
        float gp[kNumParams]; for (int i = 0; i < kNumParams; ++i) gp[i] = (i >= kSeq && i < kLane) || (i >= kPhys && i < kPhys + 8) ? proc.engine.getParam (i) : 0; const auto v = PatternGenerator::step (gp, l, s, (int) proc.engine.getParam (kLane + l * kLaneFields + L_Len), 0); const float a[] = { v.on ? 1.0f : 0.0f, v.vel, v.dur, v.prob, (float) v.ratchet, v.pitch, v.exc, v.offset }; return a[f];
    }
    static String label (int f, float v) { switch (f) { case St_On: return v > 0.5f ? "on" : "-"; case St_Ratchet: return "x" + String ((int) v); case St_Pitch: return (v > 0 ? "+" : "") + String ((int) v); case St_Dur: return String (v, 2); default: return String (roundToInt (v * 100)) + "%"; } }
    void edit (const MouseEvent& e)
    {
        for (int s = 0; s < 16; ++s) { const auto c = cell (lane, s); if (e.x < c.getX() || e.x >= c.getX() + 53) continue; auto& p = proc.engine.pattern; if (toggle) p.set (lane, s, St_On, paintOn ? 1.0f : 0.0f); else { const auto a = c.toFloat().reduced (3).withTrimmedBottom (13); const auto& i = stepFieldInfo (field); p.set (lane, s, field, i.mn + jlimit (0.0f, 1.0f, (a.getBottom() - (float) e.y) / a.getHeight()) * (i.mx - i.mn)); if (e.getDistanceFromDragStart() < 3) p.set (lane, s, St_On, 1); } } repaint();
    }
    void capture() { for (int l = 0; l < 4; ++l) for (int s = 0; s < 16; ++s) { float v[kStepFields]; for (int f = 0; f < kStepFields; ++f) v[f] = value (l, s, f, true); for (int f = 0; f < kStepFields; ++f) proc.engine.pattern.set (l, s, f, v[f]); } auto& p = proc.param (kSeq + Q_Gen); p.beginChangeGesture(); p.setValueNotifyingHost (0); p.endChangeGesture(); }
    void mark() { for (int f = 0; f < fields.size(); ++f) fields[f]->setToggleState (f == field, dontSendNotification); repaint(); }
    TextButton write { "WRITE TO STEPS" }, clear { "CLEAR STEPS" }; OwnedArray<TextButton> fields; int field = St_Vel, lane = -1; bool paintOn = true, toggle = false;
};
std::unique_ptr<Page> makeSequencerPage (TectonProcessor& p) { return std::make_unique<SequencerPage> (p); }
}
