#include "../Controls.h"
using namespace juce; using namespace tecton;
namespace ui
{
class MainPage final : public Page
{
    static std::vector<int> mainParams (int e)
    {
        switch (e) { case 0: return { ep (0, imp::Force), ep (0, imp::Hard), ep (0, imp::Dec), ep (0, imp::Mat) }; case 1: return { ep (1, spr::Tens), ep (1, spr::Disp), ep (1, spr::Res), ep (1, spr::Mat) }; case 2: return { ep (2, fric::Pres), ep (2, fric::Speed), ep (2, fric::Rough), ep (2, fric::Mat) };
            case 3: return { ep (3, reso::Exc), ep (3, reso::Bright), ep (3, reso::Res), ep (3, reso::Mat) }; case 4: return { ep (4, mem::Tens), ep (4, mem::Exc), ep (4, mem::Res), ep (4, mem::Mat) }; default: return { ep (5, mot::Rate), ep (5, mot::Dens), ep (5, mot::Size), ep (5, mot::Mat) }; }
    }
public:
    MainPage (TectonProcessor& p, std::function<void (int)> o) : Page (p), open (std::move (o)), keys (p.keyboard, MidiKeyboardComponent::horizontalKeyboard)
    {
        for (int e = 0; e < 6; ++e)
        {
            const int x = 10 + e * 181; add (ep (e, C_On), "", false).setBounds (x + 138, 6, 32, 20); add (ep (e, C_Model), "", false).setBounds (x + 10, 104, 155, 22);
            int k = 0; for (int i : mainParams (e)) { add (i).setBounds (x + 12 + (k % 2) * 78, 134 + (k / 2) * 80, 74, 76); ++k; }
            add (ep (e, C_Level)).setBounds (x + 12, 296, 74, 74); add (ep (e, C_Mute)).setBounds (x + 94, 308, 74, 22); add (ep (e, C_Solo)).setBounds (x + 94, 334, 74, 22);
        }
        for (int m = 0; m < 4; ++m) { add (kMacro + m).setBounds (22 + m * 92, 412, 86, 104); }
        keys.setBounds (10, 538, 1080, 104); keys.setAvailableRange (24, 108); keys.setKeyWidth (22.0f); keys.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xffd8d3c8)); keys.setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff1a1b1d)); keys.setColour (MidiKeyboardComponent::keyDownOverlayColourId, amber.withAlpha (0.8f)); keys.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, amber.withAlpha (0.3f)); keys.setWantsKeyboardFocus (false); addAndMakeVisible (keys);
    }
    void tick() override { ph += 0.033f; for (int e = 0; e < 6; ++e) { lv[e] = proc.engine.meter[e].load(); on[e] = proc.engine.getParam (ep (e, C_On)) > 0.5f; repaint (10 + e * 181, 0, 176, 104); } act = proc.engine.modActivity.load(); if (++n % 6 == 0) repaint (400, 384, 700, 150); }
    void mouseDown (const MouseEvent& e) override { for (int k = 0; k < 6; ++k) if (Rectangle<int> (10 + k * 181, 0, 130, 100).contains (e.getPosition())) open (k); }
    void paint (Graphics& g) override
    {
        for (int e = 0; e < 6; ++e)
        {
            const Rectangle<int> r (10 + e * 181, 0, 176, 376); drawPanel (g, r, engineShort (e), on[e]); drawLed (g, { (float) r.getRight() - 52, 12, 8, 8 }, on[e] ? 0.25f + lv[e] * 3 : 0);
            const auto v = Rectangle<int> (r.getX() + 10, 28, 156, 70).toFloat(); g.setColour (inset); g.fillRoundedRectangle (v, 3); g.saveState(); g.reduceClipRegion (v.toNearestInt()); if (! on[e]) g.setOpacity (0.35f); drawObject (g, v, e, on[e] ? lv[e] : 0, on[e] ? ph : 0); g.restoreState();
            if (! on[e]) { g.setColour (inset.withAlpha (0.6f)); g.fillRoundedRectangle (v, 3); }
        }
        drawPanel (g, { 10, 384, 384, 146 }, "PHYSICS MACROS"); drawPanel (g, { 402, 384, 340, 146 }, "SIGNAL FLOW"); drawPanel (g, { 750, 384, 340, 146 }, "MODULATION");
        // Signal flow: engines, active connections, effects
        const char* sh[] = { "IMP", "SPR", "FRI", "RES", "MEM", "MOT" }; const auto pos = [] (int e) { return Point<float> (432.0f + (float) (e % 3) * 62, 436.0f + (float) (e / 3) * 58); };
        for (int k = 0; k < kNumRoutes; ++k) { const int b = kRoute + k * kRouteFields; if (proc.engine.getParam (b + R_On) < 0.5f) continue; const int s = (int) proc.engine.getParam (b + R_Src), d = (int) proc.engine.getParam (b + R_Dst); g.setColour (terra.brighter (0.3f).withAlpha (0.4f + 0.6f * proc.engine.getParam (b + R_Amt))); if (s == d) g.drawEllipse (Rectangle<float> (46, 34).withCentre (pos (s)), 1.5f); else g.drawArrow ({ pos (s), pos (d) }, 1.6f, 7, 7); }
        for (int e = 0; e < 6; ++e) { const auto b = Rectangle<float> (42, 22).withCentre (pos (e)); g.setColour (on[e] ? panelHi.brighter (0.15f) : inset); g.fillRoundedRectangle (b, 3); g.setColour (on[e] ? amber.withAlpha (jmin (1.0f, 0.4f + lv[e] * 3)) : line); g.drawRoundedRectangle (b, 3, 1.2f); g.setColour (on[e] ? text : dim.darker()); g.setFont (font (11, true)); g.drawText (sh[e], b, Justification::centred); }
        const std::pair<const char*, int> fx[] = { { "SATURATION", X_SatOn }, { "SPECTRAL", X_SpOn }, { "TRANSIENT", X_TrOn }, { "DELAY", X_DlyOn }, { "REVERB", X_RevOn }, { "SPATIAL", X_SzOn } }; g.setColour (alu); g.drawArrow ({ 586, 466, 616, 466 }, 2, 8, 8);
        for (int i = 0; i < 6; ++i) { const bool o = proc.engine.getParam (kFx + fx[i].second) > 0.5f; const float y = 415.0f + (float) i * 18; drawLed (g, { 624, y + 4, 6, 6 }, o ? 1.0f : 0); g.setColour (o ? text : dim.darker()); g.setFont (font (11.5f)); g.drawText (fx[i].first, 638, (int) y, 96, 15, Justification::centredLeft); }
        int row = 0; g.setFont (font (12));
        for (int s = 0; s < kNumSlots && row < 6; ++s) { const int b = kSlot + s * kSlotFields; const auto& t = paramTable(); if (proc.engine.getParam (b) < 0.5f || proc.engine.getParam (b + S_Dst) < 0.5f) continue; const int y = 413 + row * 18; drawLed (g, { 766, (float) y + 4, 6, 6 }, act >> s & 1 ? 1.0f : 0.1f); g.setColour (text); g.drawText (String (t[(size_t) b].toText (proc.engine.getParam (b))) + "  >  " + String (t[(size_t) b + 1].toText (proc.engine.getParam (b + 1))), 780, y, 246, 15, Justification::centredLeft); g.setColour (amber); g.drawText (String (t[(size_t) b + 2].toText (proc.engine.getParam (b + 2))), 1026, y, 50, 15, Justification::centredRight); ++row; }
        if (row == 0) { g.setColour (dim); g.drawText ("No modulation in this sound.", 766, 413, 300, 18, Justification::centredLeft); }
    }
private: std::function<void (int)> open; MidiKeyboardComponent keys; float ph = 0, lv[6] {}; bool on[6] {}; unsigned act = 0; int n = 0;
};
std::unique_ptr<Page> makeMainPage (TectonProcessor& p, std::function<void (int)> o) { return std::make_unique<MainPage> (p, std::move (o)); }
}
