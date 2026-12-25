#include "LookAndFeel.h"
using namespace juce;
namespace ui
{
Font font (float h, bool b) { return Font (FontOptions (h, b ? Font::bold : Font::plain)); }
const Image& brushed()
{
    static const Image img = [] {
        Image i (Image::ARGB, 512, 256, true, SoftwareImageType()); Random r (7); Image::BitmapData d (i, Image::BitmapData::writeOnly);
        for (int y = 0; y < 256; ++y) { float v = 0; const float row = r.nextFloat() - 0.5f; for (int x = 0; x < 512; ++x) { v = v * 0.965f + (r.nextFloat() - 0.5f) * 0.18f; const float a = jlimit (-1.0f, 1.0f, v + row * 0.6f); d.setPixelColour (x, y, (a > 0 ? Colours::white : Colours::black).withAlpha (std::abs (a) * 0.075f)); } }
        return i; }();
    return img;
}
void drawPanel (Graphics& g, Rectangle<int> r, const String& title, bool on)
{
    const auto f = r.toFloat().reduced (0.5f);
    g.setGradientFill (ColourGradient (panelHi, f.getX(), f.getY(), panel, f.getX(), f.getY() + 60, false)); g.fillRoundedRectangle (f, 5);
    g.setColour (Colours::white.withAlpha (0.06f)); g.drawLine (f.getX() + 5, f.getY() + 1, f.getRight() - 5, f.getY() + 1);
    g.setColour (line); g.drawRoundedRectangle (f, 5, 1);
    for (auto p : { f.getTopLeft().translated (7, 7), f.getTopRight().translated (-7, 7), f.getBottomLeft().translated (7, -7), f.getBottomRight().translated (-7, -7) }) { g.setColour (Colours::black.withAlpha (0.45f)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (p)); g.setColour (alu.withAlpha (0.25f)); g.drawEllipse (Rectangle<float> (4, 4).withCentre (p), 0.7f); }
    if (title.isNotEmpty()) { g.setColour (on ? terra.brighter (0.35f) : dim); g.setFont (font (13, true)); g.drawText (title, r.reduced (16, 0).withHeight (26), Justification::centredLeft); }
}
void drawLed (Graphics& g, Rectangle<float> r, float a, Colour c)
{
    a = jlimit (0.0f, 1.0f, a); g.setColour (Colours::black.withAlpha (0.6f)); g.fillEllipse (r.expanded (1.5f)); g.setColour (c.darker (1.6f).interpolatedWith (c, a)); g.fillEllipse (r);
    if (a > 0.1f) { g.setColour (c.withAlpha (0.18f * a)); g.fillEllipse (r.expanded (4)); }
}
Look::Look()
{
    setColour (ResizableWindow::backgroundColourId, ground); setColour (Label::textColourId, text); setColour (ComboBox::textColourId, text); setColour (ComboBox::backgroundColourId, inset);
    setColour (PopupMenu::backgroundColourId, Colour (0xff25282c)); setColour (PopupMenu::textColourId, text); setColour (PopupMenu::highlightedBackgroundColourId, terra); setColour (PopupMenu::highlightedTextColourId, Colours::white); setColour (PopupMenu::headerTextColourId, amber);
    setColour (TextEditor::backgroundColourId, inset); setColour (TextEditor::textColourId, text); setColour (TextEditor::outlineColourId, line); setColour (TextEditor::focusedOutlineColourId, terra); setColour (TextEditor::highlightColourId, terra.withAlpha (0.6f)); setColour (CaretComponent::caretColourId, amber);
    setColour (ListBox::backgroundColourId, inset); setColour (ScrollBar::thumbColourId, Colour (0xff5b6066)); setColour (TooltipWindow::backgroundColourId, Colour (0xff101113)); setColour (TooltipWindow::textColourId, text); setColour (TooltipWindow::outlineColourId, terra);
    setColour (TextButton::buttonColourId, panelHi); setColour (TextButton::buttonOnColourId, terra); setColour (TextButton::textColourOffId, text); setColour (TextButton::textColourOnId, Colours::white);
}
void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const float d = (float) jmin (w, h), r = d * 0.5f; const auto c = Rectangle<int> (x, y, w, h).toFloat().getCentre(); const float a = a0 + pos * (a1 - a0), arc = r - 2.0f;
    const bool bip = s.getMinimum() < 0 && std::abs (s.getMinimum() + s.getMaximum()) < 1.0e-3; const float from = bip ? a0 + 0.5f * (a1 - a0) : a0;
    Path t; t.addCentredArc (c.x, c.y, arc, arc, 0, a0, a1, true); g.setColour (inset); g.strokePath (t, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
    Path v; v.addCentredArc (c.x, c.y, arc, arc, 0, jmin (from, a), jmax (from, a), true); g.setColour (s.isEnabled() ? amber : dim.darker()); g.strokePath (v, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));
    const float k = r - 6.5f; const auto kr = Rectangle<float> (2 * k, 2 * k).withCentre (c);
    g.setColour (Colours::black.withAlpha (0.4f)); g.fillEllipse (kr.translated (0, 2));
    g.setGradientFill (ColourGradient (Colour (0xff4a4d52), c.x - k * 0.5f, c.y - k, Colour (0xff0d0e0f), c.x + k * 0.4f, c.y + k, false)); g.fillEllipse (kr);
    g.setGradientFill (ColourGradient (Colour (0xff2b2d31), c.x, c.y - k, Colour (0xff18191b), c.x, c.y + k, false)); g.fillEllipse (kr.reduced (k * 0.16f));
    const auto p0 = c.getPointOnCircumference (k * 0.38f, a), p1 = c.getPointOnCircumference (k * 0.9f, a); g.setColour (s.isMouseOverOrDragging() ? amber.brighter (0.3f) : text); g.drawLine ({ p0, p1 }, jmax (1.6f, k * 0.11f));
}
void Look::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat(); const bool on = b.getToggleState(); auto sw = r.removeFromLeft (30).withSizeKeepingCentre (28, 15);     // mechanical slide switch
    g.setColour (inset); g.fillRoundedRectangle (sw, 3); g.setColour (line.brighter (0.2f)); g.drawRoundedRectangle (sw, 3, 1); if (on) { g.setColour (amber.withAlpha (0.85f)); g.fillRoundedRectangle (sw.withWidth (12).reduced (3, 4.5f), 1.5f); }
    const auto th = Rectangle<float> (sw.getX() + (on ? 14.0f : 1.5f), sw.getY() + 1.5f, 12.5f, 12); g.setGradientFill (ColourGradient (alu.brighter (over ? 0.3f : 0.1f), th.getX(), th.getY(), alu.darker (0.8f), th.getX(), th.getBottom(), false)); g.fillRoundedRectangle (th, 2);
    g.setColour (Colours::black.withAlpha (0.35f)); for (float i : { 4.f, 6.25f, 8.5f }) g.drawVerticalLine ((int) (th.getX() + i), th.getY() + 3, th.getBottom() - 3);
    g.setColour (on ? text : dim); g.setFont (font (12)); g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (5).toNearestInt(), Justification::centredLeft, 2, 0.8f);
}
void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f); auto c = b.getToggleState() ? terra : panelHi; if (over) c = c.brighter (0.12f); if (down) c = c.darker (0.2f);
    g.setGradientFill (ColourGradient (c.brighter (0.08f), 0, 0, c.darker (0.15f), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 3); g.setColour (line); g.drawRoundedRectangle (r, 3, 1);
}
void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool) { g.setFont (font (12.5f, true)); g.setColour (b.isEnabled() ? (b.getToggleState() ? Colours::white : text) : dim.darker()); g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), Justification::centred, 1, 0.8f); }
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& b)
{
    const auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f); g.setColour (inset); g.fillRoundedRectangle (r, 3); g.setColour (b.isMouseOver (true) ? terra : line.brighter (0.15f)); g.drawRoundedRectangle (r, 3, 1);
    Path p; const float cx = (float) w - 9, cy = (float) h * 0.5f; p.addTriangle (cx - 3.5f, cy - 2, cx + 3.5f, cy - 2, cx, cy + 3); g.setColour (amber); g.fillPath (p);
}
void Look::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (4, 1, b.getWidth() - 18, b.getHeight() - 2); l.setFont (getComboBoxFont (b)); l.setMinimumHorizontalScale (0.75f); }
}
