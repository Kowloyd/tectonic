#include "../Controls.h"
#include "Physics/Materials.h"
#include "Physics/ObjectModels.h"
using namespace juce; using namespace tecton;
namespace ui
{
class EnginePage final : public Page
{
public:
    EnginePage (TectonProcessor& p, int& s) : Page (p), sel (s) { for (int e = 0; e < 6; ++e) { auto* b = tabs.add (new TextButton (engineShort (e))); b->setBounds (10, 6 + e * 44, 130, 38); b->onClick = [this, e] { sel = e; build(); }; addAndMakeVisible (b); } }
    void tick() override { if (shown != sel) build(); ph += 0.033f; repaint (150, 0, 640, 166); }
    void paint (Graphics& g) override
    {
        const int e = jmax (0, shown); drawPanel (g, { 150, 0, 640, 166 }, engineShort (e) + "  /  " + String (paramTable()[(size_t) ep (e, C_Model)].toText (proc.engine.getParam (ep (e, C_Model))))); drawPanel (g, { 150, 174, 640, 468 }, "PHYSICAL PARAMETERS"); drawPanel (g, { 798, 0, 292, 642 }, "VOICE OF THIS ENGINE");
        const Rectangle<float> v (162, 30, 210, 124), m (384, 30, 394, 124); g.setColour (inset); g.fillRoundedRectangle (v, 3); g.fillRoundedRectangle (m, 3); drawObject (g, v, e, proc.engine.meter[e].load(), ph); drawModes (g, m, e);
        g.setColour (dim); g.setFont (font (12)); const char* how[] = { "Struck body.\nHertzian contact\ninto modal\nresonance.", "Two coupled\nwaveguides with\ndispersion.", "Stick-slip force\nagainst the real\nsurface speed.", "Tuned modal\nbody, struck\nor bowed.", "Modal membrane\nwith rising\ntension.", "Rigid bodies.\nEvery collision\nis an event." }; g.drawFittedText (how[e], { 18, 280, 124, 90 }, Justification::topLeft, 6);
    }
private:
    void drawModes (Graphics& g, Rectangle<float> r, int e)
    {
        const auto P = [&] (int i) { return proc.engine.getParam (ep (e, i)); }; const int mdl = (int) P (C_Model); g.setFont (font (11)); g.setColour (dim);
        if (e == Spring)     // travel time of low and high partials on the wire
        { g.drawText ("Arrival of the partials after one round trip (dispersion)", r.reduced (8, 4), Justification::topLeft); Path p; const float d = P (spr::Disp), sign = mdl == 3 ? -1.0f : 1.0f; for (int i = 0; i <= 60; ++i) { const float t = (float) i / 60, x = r.getX() + 12 + t * (r.getWidth() - 24), y = r.getBottom() - 14 - (0.25f + 0.5f * (sign > 0 ? std::exp (-t * 5 * d) : 1 - std::exp (-t * 4 * d)) * (0.3f + d)) * (r.getHeight() - 34); if (i) p.lineTo (x, y); else p.startNewSubPath (x, y); } g.setColour (amber); g.strokePath (p, PathStrokeType (2)); return; }
        const auto& s = e == Impact ? impactModes (mdl) : e == Friction ? frictionModes (mdl) : e == Resonator ? resonatorModes (mdl) : e == Membrane ? membraneModes (mdl) : motionModes (mdl);
        const float pos = e == Impact ? P (imp::Pos) : e == Resonator ? P (reso::Pos) : e == Membrane ? P (mem::Pos) : 0.27f; g.drawText ("Modes: frequency ratio, strength at the contact point, loss", r.reduced (8, 4), Justification::topLeft);
        for (int i = 0; i < s.n; ++i) { const float x = r.getX() + 14 + std::log2 (s.ratio[i] / 0.5f) / 5.4f * (r.getWidth() - 28), a = jmin (1.0f, std::abs (modeShape (s, i, pos)) * s.weight[i]), h = 4 + a * (r.getHeight() - 42); if (x > r.getRight() - 6) continue; g.setColour (amber.interpolatedWith (terra, jlimit (0.0f, 1.0f, (s.loss[i] - 0.6f) * 0.5f))); g.fillRect (x - 1.5f, r.getBottom() - 16 - h, 3.0f, h); }
        g.setColour (dim.darker (0.4f)); g.setFont (font (10)); for (int o : { 1, 2, 4, 8, 16 }) { const float x = r.getX() + 14 + std::log2 ((float) o / 0.5f) / 5.4f * (r.getWidth() - 28); g.drawText (String (o), (int) x - 10, (int) r.getBottom() - 14, 20, 12, Justification::centred); }
    }
    void build()
    {
        shown = sel; for (int i = 0; i < 6; ++i) tabs[i]->setToggleState (i == sel, dontSendNotification); controls.clear(); const int e = sel; std::vector<int> v; for (int i = kNumCommon; i < kEngineCount[e]; ++i) { add (ep (e, i)); v.push_back (ep (e, i)); }
        grid (*this, v, { 166, 208, 608, 420 }, 6, v.size() > 12 ? 128 : 170);
        const int x = 814; int y = 32; const auto row = [&] (int i, int col, int w = 126, int h = 22) { add (ep (e, i)).setBounds (x + col * 132, y, w, h); };
        row (C_On, 0); row (C_Trig, 1); y += 26; row (C_Mute, 0); row (C_Solo, 1); y += 26; row (C_Tuned, 0); y += 30; row (C_Model, 0, 126, 38); row (C_Route, 1, 126, 38); y += 50;
        const auto knobs = [&] (std::vector<int> k) { int c = 0; for (int i : k) add (ep (e, i)).setBounds (x + c++ * 88, y, 84, 86); y += 92; };
        knobs ({ C_Level, C_Pan, C_Tune }); knobs ({ C_Fine, C_Atk, C_Ring }); knobs ({ C_Rev, C_Dly, C_LRate }); knobs ({ C_LDepth, C_Body, C_BSize }); add (ep (e, C_LDest)).setBounds (x, y + 14, 160, 38); add (ep (e, C_Fault)).setBounds (x + 176, y, 84, 86); repaint();
    }
    int& sel; int shown = -1; OwnedArray<TextButton> tabs; float ph = 0;
};
std::unique_ptr<Page> makeEnginePage (TectonProcessor& p, int& s) { return std::make_unique<EnginePage> (p, s); }
}
