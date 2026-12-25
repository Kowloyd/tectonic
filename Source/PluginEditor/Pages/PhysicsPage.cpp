#include "../Controls.h"
using namespace juce; using namespace tecton;
namespace ui
{
/** Eight properties with a map of what they reach, and the macro assignment table. */
class PhysicsPage final : public Page
{
public:
    explicit PhysicsPage (TectonProcessor& p) : Page (p) { for (int i = 0; i < 8; ++i) add (kPhys + i).setBounds (124 + i * 120, 30, 110, 108); for (int m = 0; m < 4; ++m) { add (kMacro + m, "Macro " + String (m + 1)).setBounds (18, 352 + m * 71, 92, 70); for (int i = 0; i < 8; ++i) add (kMacroAmt + m * 8 + i, "", false).setBounds (134 + i * 120, 356 + m * 71, 90, 64); } }
    void tick() override { if (++n % 8 == 0) repaint (0, 140, 1100, 170); }
    void paint (Graphics& g) override
    {
        drawPanel (g, { 10, 0, 1080, 310 }, "PHYSICS"); drawPanel (g, { 10, 318, 1080, 324 }, "PHYSICS MACROS: how far each macro moves each property"); g.setFont (font (12)); g.setColour (dim); g.drawFittedText ("Centre is\nneutral. The\nbars show how\nstrongly each\nengine reacts.", { 20, 40, 98, 90 }, Justification::topLeft, 5);
        // Strength of each property in each model (0 = no influence): rows are engines, columns are properties.
        static const char reach[6][9] = { "33002333", "30303333", "10030333", "20102333", "23302333", "33032333" };
        for (int e = 0; e < 6; ++e) { g.setColour (text); g.setFont (font (11.5f, true)); g.drawText (engineShort (e), 22, 146 + e * 26, 100, 20, Justification::centredLeft);
            for (int i = 0; i < 8; ++i) { const int s = reach[e][i] - '0'; const float v = proc.engine.getParam (kPhys + i) - 0.5f; const Rectangle<float> r (134.0f + (float) i * 120, 152.0f + (float) e * 26, 90, 7); g.setColour (inset); g.fillRoundedRectangle (r, 2); if (s) { const float w = v * 90 * (float) s / 3; g.setColour (v >= 0 ? amber : terra.brighter (0.2f)); g.fillRoundedRectangle (r.getCentreX() + jmin (0.0f, w), r.getY(), jmax (1.5f, std::abs (w)), 7, 1.5f); } else { g.setColour (dim.darker (0.6f)); g.setFont (font (10)); g.drawText ("-", r, Justification::centred); } } }
        g.setColour (dim); g.setFont (font (11.5f)); for (int i = 0; i < 8; ++i) g.drawText (String (paramTable()[(size_t) (kPhys + i)].name), 124 + i * 120, 339, 110, 15, Justification::centred);
    }
private: int n = 0;
};
std::unique_ptr<Page> makePhysicsPage (TectonProcessor& p) { return std::make_unique<PhysicsPage> (p); }
}
