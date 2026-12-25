#include "../Controls.h"
using namespace juce; using namespace tecton;
namespace ui
{
/** The fault and everything it moves. The drawing shows the measured stress and slip of the sounding voice. */
class TectonicsPage final : public Page
{
public:
    explicit TectonicsPage (TectonProcessor& p) : Page (p)
    {
        const auto row = [this] (std::vector<int> v, int x, int y, int w, int h) { for (int i : v) { add (kTec + i).setBounds (x, y, w - 6, h); x += w; } };
        add (kTec + T_On).setBounds (24, 292, 118, 24); row ({ T_Plate, T_Cascade, T_Rough, T_Strain, T_Judder, T_JRate, T_JTone }, 18, 324, 68, 138); add (kTec + T_JSync).setBounds (270, 292, 106, 24); add (kTec + T_JHold).setBounds (146, 292, 122, 24); add (kTec + T_JChar, "", false).setBounds (380, 266, 100, 22); add (kTec + T_JDiv, "", false).setBounds (380, 292, 100, 24); row ({ T_Ground, T_GDecay, T_Debris, T_DSize }, 516, 292, 140, 170); row ({ T_Struct, T_SSize, T_SDecay, T_STone }, 22, 506, 118, 126); row ({ T_Drift, T_DRate }, 516, 506, 104, 126); row ({ T_Weight, T_Density, T_Level }, 758, 506, 108, 126); hist.fill (0);
    }
    void tick() override { const float s = proc.engine.stressMeter.load(), v = proc.engine.slipMeter.load(); offset += v * 5.0f; stress += (s - stress) * 0.4f; slip = jmax (v, slip * 0.88f); hist[(size_t) at] = s; quake[(size_t) at] = v; at = (at + 1) % 400; repaint (10, 0, 1080, 254); }
    void paint (Graphics& g) override
    {
        drawPanel (g, { 10, 0, 1080, 254 }, "FAULT"); drawPanel (g, { 10, 262, 490, 206 }, "PLATES"); drawPanel (g, { 508, 262, 582, 206 }, "GROUND AND DEBRIS"); drawPanel (g, { 10, 476, 490, 166 }, "STRUCTURE"); drawPanel (g, { 508, 476, 234, 166 }, "EVOLUTION"); drawPanel (g, { 750, 476, 340, 166 }, "MASS");
        const Rectangle<float> v (24, 30, 520, 210), h (558, 30, 518, 210); g.setColour (inset); g.fillRoundedRectangle (v, 3); g.fillRoundedRectangle (h, 3); g.saveState(); g.reduceClipRegion (v.toNearestInt()); const float shake = slip * 5 * std::sin (offset * 3);
        for (int side = 0; side < 2; ++side)
        {
            Path p; const float d = side ? -std::fmod (offset, 600.0f) : std::fmod (offset, 600.0f), mid = v.getCentreY() + (side ? 1 : -1) * (3 + slip * 5); p.startNewSubPath (v.getX(), side ? v.getBottom() : v.getY());
            for (int x = 0; x <= 520; x += 8) { const float k = (float) x + d + 700; p.lineTo (v.getX() + (float) x, mid + 11 * std::sin (k * 0.031f) + 7 * std::sin (k * 0.083f + 1) + 4 * std::sin (k * 0.21f) + shake); } p.lineTo (v.getRight(), side ? v.getBottom() : v.getY()); p.closeSubPath();
            g.setGradientFill (ColourGradient (Colour (0xff3b3a39).interpolatedWith (terra, 0.55f * stress), 0, mid, Colour (0xff1f2022), 0, side ? v.getBottom() : v.getY(), false)); g.fillPath (p); g.setColour (terra.interpolatedWith (amber, jmin (1.0f, stress * 0.6f + slip)).withAlpha (0.35f + 0.65f * jmin (1.0f, stress + slip))); g.strokePath (p, PathStrokeType (1.5f + 3 * slip));
            g.setColour (Colours::black.withAlpha (0.25f)); for (int i = 0; i < 7; ++i) { const float y = mid + (side ? 1.0f : -1.0f) * (22 + 13 * (float) i); Path l; for (int x = 0; x <= 520; x += 20) { const float k = (float) x + d + 700; const float yy = y + 5 * std::sin (k * 0.02f + (float) i); if (x) l.lineTo (v.getX() + (float) x, yy); else l.startNewSubPath (v.getX(), yy); } g.strokePath (l, PathStrokeType (1)); }
        }
        g.restoreState(); Path s; for (int i = 0; i < 400; ++i) { const size_t k = (size_t) ((at + i) % 400); const float x = h.getX() + 6 + (float) i * (h.getWidth() - 12) / 400; if (quake[k] > 0.02f) { g.setColour (amber.withAlpha (jmin (0.9f, 0.15f + quake[k]))); g.drawVerticalLine ((int) x, h.getBottom() - 8 - jmin (1.0f, quake[k]) * 170, h.getBottom() - 8); } const float y = h.getBottom() - 8 - hist[k] * 170; if (i) s.lineTo (x, y); else s.startNewSubPath (x, y); }
        g.setColour (terra.brighter (0.4f)); g.strokePath (s, PathStrokeType (2)); g.setFont (font (11.5f)); g.setColour (terra.brighter (0.4f)); g.drawText ("Stress", 568, 34, 60, 16, Justification::centredLeft); g.setColour (amber); g.drawText ("Slip", 616, 34, 60, 16, Justification::centredLeft);
        g.setColour (dim); if (proc.engine.getParam (kTec + T_On) < 0.5f) g.drawText ("Tectonics is off in this sound", h, Justification::centred); else if (hist[(size_t) ((at + 399) % 400)] <= 0) g.drawText ("Hold a key", h, Justification::centred);
    }
private: std::array<float, 400> hist {}, quake {}; int at = 0; float stress = 0, slip = 0, offset = 0;
};
std::unique_ptr<Page> makeTectonicsPage (TectonProcessor& p) { return std::make_unique<TectonicsPage> (p); }
}
