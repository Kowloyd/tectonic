#include "../Controls.h"
using namespace juce; using namespace tecton;
namespace ui
{
class MatrixPage final : public Page
{
public:
    explicit MatrixPage (TectonProcessor& p) : Page (p)
    {
        for (int r = 0; r < kNumRoutes; ++r) { const int b = kRoute + r * kRouteFields, y = 40 + r * 49; add (b + R_On, "", false).setBounds (458, y + 12, 34, 20); add (b + R_Src, "", false).setBounds (494, y + 10, 100, 24); add (b + R_Dst, "", false).setBounds (616, y + 10, 100, 24); add (b + R_Type, "", false).setBounds (722, y + 10, 98, 24); int c = 0; for (int f : { (int) R_Amt, (int) R_Couple, (int) R_Fb, (int) R_Damp }) add (b + f, "", false).setBounds (826 + c++ * 64, y - 1, 62, 47); }
    }
    void tick() override { repaint (10, 0, 430, 642); }
    void paint (Graphics& g) override
    {
        drawPanel (g, { 10, 0, 430, 642 }, "INTERACTION"); drawPanel (g, { 448, 0, 642, 642 }, ""); g.setFont (font (11.5f)); g.setColour (dim); const std::pair<const char*, int> h[] = { { "Source", 494 }, { "Target", 616 }, { "Force", 722 }, { "Send", 844 }, { "Coupling", 900 }, { "Feedback", 964 }, { "Damping", 1028 } }; for (auto& [s, x] : h) g.drawText (s, x, 12, 80, 16, Justification::centredLeft);
        for (int r = 0; r < kNumRoutes; ++r) { const int y = 40 + r * 49; if (r) { g.setColour (line); g.drawHorizontalLine (y - 2, 456, 1082); } g.setColour (dim); g.drawArrow ({ 598, (float) y + 22, 612, (float) y + 22 }, 1.5f, 6, 6); }
        for (int r = 0; r < kNumRoutes; ++r)
        {
            const int b = kRoute + r * kRouteFields; if (proc.engine.getParam (b) < 0.5f) continue; const int s = (int) proc.engine.getParam (b + R_Src), d = (int) proc.engine.getParam (b + R_Dst); const float a = proc.engine.getParam (b + R_Amt), fb = proc.engine.getParam (b + R_Fb), l = proc.engine.meter[s].load();
            g.setColour (terra.brighter (0.25f).interpolatedWith (amber, jmin (1.0f, l * 3)).withAlpha (0.45f + 0.55f * a)); if (s == d) { g.drawEllipse (Rectangle<float> (118, 74).withCentre (node (s)), 1.5f + 2 * a); continue; }
            const Line<float> ln (node (s), node (d)); const auto nrm = Point<float> (-(ln.getEndY() - ln.getStartY()), ln.getEndX() - ln.getStartX()) / ln.getLength(); const auto mid = ln.getPointAlongLineProportionally (0.5f) + nrm * 22.0f; Path p; p.startNewSubPath (ln.getStart()); p.quadraticTo (mid, ln.getPointAlongLineProportionally (jmax (0.6f, 1 - 52 / ln.getLength()))); PathStrokeType st (1.2f + 2.4f * a); Path o; st.createStrokeWithArrowheads (o, p, fb > 0.01f ? 9.0f : 0.0f, fb > 0.01f ? 9.0f : 0.0f, 12, 12); g.fillPath (o);
        }
        if (from >= 0) { g.setColour (amber); g.drawArrow ({ node (from), drag }, 2.5f, 12, 12); }
        for (int e = 0; e < 6; ++e) { const auto n = Rectangle<float> (98, 54).withCentre (node (e)); const bool on = proc.engine.getParam (ep (e, C_On)) > 0.5f; const float l = proc.engine.meter[e].load(); g.setGradientFill (ColourGradient (panelHi.brighter (0.15f), 0, n.getY(), panel.darker (0.3f), 0, n.getBottom(), false)); g.fillRoundedRectangle (n, 5); g.setColour (on ? amber.withAlpha (0.35f + jmin (0.65f, l * 3)) : line); g.drawRoundedRectangle (n, 5, 1.8f); g.setColour (on ? text : dim); g.setFont (font (13, true)); g.drawText (engineShort (e), n.withTrimmedBottom (on ? 0 : 14), Justification::centred); if (! on) { g.setFont (font (11)); g.drawText ("off", n.withTrimmedTop (26), Justification::centred); } }
        g.setColour (msg.isEmpty() ? dim : amber); g.setFont (font (12.5f)); g.drawFittedText (msg.isNotEmpty() ? msg : "Drag from one object to another to connect them. Click an object to switch it on or off. An object connected to itself hears the other voices.", { 28, 584, 394, 46 }, Justification::centredLeft, 3);
    }
    void mouseDown (const MouseEvent& e) override { from = hit (e.position); drag = e.position; msg = {}; }
    void mouseDrag (const MouseEvent& e) override { drag = e.position; }
    void mouseUp (const MouseEvent& e) override
    {
        const int to = hit (e.position), f = from; from = -1; if (f < 0 || to < 0) return;
        if (f == to && e.getDistanceFromDragStart() < 6) { change (ep (f, C_On), proc.engine.getParam (ep (f, C_On)) > 0.5f ? 0.0f : 1.0f); return; }
        for (int r = 0; r < kNumRoutes; ++r) { const int b = kRoute + r * kRouteFields; if (proc.engine.getParam (b) > 0.5f) continue; change (b + R_Src, (float) f); change (b + R_Dst, (float) to); change (b + R_On, 1); for (int x : { f, to }) if (proc.engine.getParam (ep (x, C_On)) < 0.5f) change (ep (x, C_On), 1); msg = "Connection " + String (r + 1) + ": " + engineShort (f) + " drives " + engineShort (to); return; }
        msg = "All twelve connections are in use. Switch one off first.";
    }
private:
    void change (int i, float v) { auto& p = proc.param (i); p.beginChangeGesture(); p.setValueNotifyingHost (p.def.toNorm (v)); p.endChangeGesture(); }
    static Point<float> node (int e) { const float a = MathConstants<float>::twoPi * (float) e / 6 - MathConstants<float>::halfPi; return { 225 + std::cos (a) * 150, 304 + std::sin (a) * 215 }; }
    int hit (Point<float> p) const { for (int e = 0; e < 6; ++e) if (Rectangle<float> (106, 62).withCentre (node (e)).contains (p)) return e; return -1; }
    int from = -1; Point<float> drag; String msg;
};
std::unique_ptr<Page> makeMatrixPage (TectonProcessor& p) { return std::make_unique<MatrixPage> (p); }
}
