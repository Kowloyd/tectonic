#include "Controls.h"
using namespace juce;
namespace ui
{
Control::Control (TectonProcessor& p, int i, const String& l, bool show) : index (i), proc (p), par (p.param (i)), label (l.isEmpty() ? String (p.param (i).def.name) : l), showLabel (show)
{
    const auto& d = par.def; const String tip = String (d.name) + ": " + String (d.tip); setName (d.id);
    if (d.type == tecton::PType::Bool)
    {
        button = std::make_unique<ToggleButton> (showLabel ? label : String()); button->setTooltip (tip); addAndMakeVisible (*button); button->addMouseListener (this, false); ba = std::make_unique<ButtonParameterAttachment> (par, *button);
    }
    else if (d.type == tecton::PType::Choice)
    {
        combo = std::make_unique<ComboBox>(); combo->setTooltip (tip); addAndMakeVisible (*combo); combo->addMouseListener (this, true);
        if (d.choices.size() > 40)               // long target list: one submenu per engine
        {
            PopupMenu sub; String cur; auto* root = combo->getRootMenu();
            for (size_t k = 0; k < d.choices.size(); ++k)
            {
                const String c (d.choices[k]), g = c.contains (": ") ? c.upToFirstOccurrenceOf (": ", false, false) : String();
                if (g != cur) { if (cur.isNotEmpty()) root->addSubMenu (cur, sub); sub.clear(); cur = g; }
                if (g.isEmpty()) root->addItem ((int) k + 1, c); else sub.addItem ((int) k + 1, c);
            }
            if (cur.isNotEmpty()) root->addSubMenu (cur, sub);
        }
        else for (size_t k = 0; k < d.choices.size(); ++k) combo->addItem (String (d.choices[k]), (int) k + 1);
        ca = std::make_unique<ComboBoxParameterAttachment> (par, *combo);
    }
    else
    {
        slider = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox); slider->setTooltip (tip); slider->setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true); slider->setMouseDragSensitivity (180);
        slider->setPopupMenuEnabled (false); addAndMakeVisible (*slider); slider->addMouseListener (this, false); sa = std::make_unique<SliderParameterAttachment> (par, *slider); slider->setDoubleClickReturnValue (true, d.def); slider->onValueChange = [this] { repaint(); };
    }
    startTimerHz (5);
}
void Control::timerCallback()
{
    int c = -1; for (int i = 0; i < 128; ++i) if (proc.engine.ccMap[(size_t) i].load() == index) c = i;
    const bool l = proc.engine.learnTarget.load() == index; if (c != cc || l != learning) { cc = c; learning = l; repaint(); }
}
void Control::resized()
{
    auto r = getLocalBounds();
    if (button) { button->setBounds (r); return; }
    if (combo) { if (showLabel) r.removeFromTop (14); combo->setBounds (r.withSizeKeepingCentre (r.getWidth(), jmin (22, r.getHeight()))); return; }
    if (showLabel) r.removeFromTop (14); r.removeFromBottom (14); slider->setBounds (r.withSizeKeepingCentre (jmin (r.getWidth(), r.getHeight()), jmin (r.getWidth(), r.getHeight())));
    if (editor) editor->setBounds (getLocalBounds().removeFromBottom (18));
}
void Control::paint (Graphics& g)
{
    auto r = getLocalBounds(); if (learning) { g.setColour (amber.withAlpha (0.18f)); g.fillRoundedRectangle (r.toFloat(), 4); }
    if (button) return;
    g.setFont (font (11.5f)); g.setColour (cc >= 0 ? amber : dim); if (showLabel) g.drawFittedText (label, r.removeFromTop (14), combo ? Justification::centredLeft : Justification::centred, 1, 0.75f);
    if (slider) { g.setColour (text); g.setFont (font (11.5f)); g.drawFittedText (learning ? "move a CC" : String (par.def.toText (par.def.legal ((float) slider->getValue()))), r.removeFromBottom (14), Justification::centred, 1, 0.75f); }
}
void Control::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return;
    if (combo) combo->hidePopup();
    PopupMenu m; m.addSectionHeader (String (par.def.name)); if (slider) m.addItem (1, "Enter value..."); m.addItem (2, "Reset to default"); m.addSeparator(); m.addItem (3, learning ? "Cancel MIDI Learn" : "MIDI Learn"); if (cc >= 0) m.addItem (4, "Remove CC " + String (cc));
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Control> (this)] (int r)
    {
        if (safe == nullptr) return; auto& c = *safe;
        if (r == 1) c.editValue(); else if (r == 2) { c.par.beginChangeGesture(); c.par.setValueNotifyingHost (c.par.getDefaultValue()); c.par.endChangeGesture(); }
        else if (r == 3) c.proc.engine.learnTarget.store (c.learning ? -1 : c.index); else if (r == 4) for (auto& x : c.proc.engine.ccMap) if (x.load() == c.index) x.store (-1);
        c.timerCallback();
    });
}
void Control::editValue()
{
    editor = std::make_unique<TextEditor>(); editor->setFont (font (12)); editor->setJustification (Justification::centred); editor->setText (String (par.def.toText (par.def.legal ((float) slider->getValue()))), false); editor->selectAll(); addAndMakeVisible (*editor); resized(); editor->grabKeyboardFocus();
    const auto close = [safe = SafePointer<Control> (this)] (bool ok) { MessageManager::callAsync ([safe, ok] { if (safe == nullptr || ! safe->editor) return; auto& c = *safe; const auto t = c.editor->getText(); c.editor.reset(); if (ok && t.isNotEmpty()) { c.par.beginChangeGesture(); c.par.setValueNotifyingHost (c.par.getValueForText (t)); c.par.endChangeGesture(); } c.repaint(); }); };
    editor->onReturnKey = [close] { close (true); }; editor->onEscapeKey = [close] { close (false); }; editor->onFocusLost = [close] { close (true); };
}

Control& Page::add (int i, const String& l, bool s) { auto* c = controls.add (new Control (proc, i, l, s)); addAndMakeVisible (c); return *c; }
void Page::place (int i, int x, int y, int w, int h) { for (auto* c : controls) if (c->index == i) c->setBounds (x, y, w, h); }
void grid (Page& p, const std::vector<int>& ids, Rectangle<int> r, int cols, int ch) { const int w = r.getWidth() / cols; for (int i = 0; i < (int) ids.size(); ++i) p.place (ids[(size_t) i], r.getX() + (i % cols) * w + 2, r.getY() + (i / cols) * ch, w - 4, ch - 6); }
String engineShort (int e) { return String (tecton::engineName (e)); }

/** Schematic drawing of each object; the drawing moves with the measured level. */
void drawObject (Graphics& g, Rectangle<float> r, int e, float lv, float ph)
{
    const float a = jmin (1.0f, std::sqrt (lv) * 1.4f), cx = r.getCentreX(), cy = r.getCentreY(), w = r.getWidth(), h = r.getHeight(); const auto metal = alu.withAlpha (0.8f), hot = amber.withAlpha (0.25f + 0.75f * a); Path p;
    const float s = std::sin (ph * 9.0f) * a;
    switch (e)
    {
        case 0: { const Rectangle<float> pl (cx - w * 0.3f, cy + h * 0.12f, w * 0.6f, h * 0.12f); g.setColour (metal); g.fillRoundedRectangle (pl.translated (0, s * 2), 2); g.setColour (hot); const float d = h * 0.3f * (1 - a); p.startNewSubPath (cx + w * 0.22f, cy - h * 0.38f - d * 0.2f); p.lineTo (cx + 4, cy + h * 0.02f - d); g.strokePath (p, PathStrokeType (3)); g.fillEllipse (Rectangle<float> (13, 13).withCentre ({ cx + 2, cy + h * 0.05f - d })); break; }
        case 1: { for (int i = 0; i <= 90; ++i) { const float t = (float) i / 90, x = cx - w * 0.36f + w * 0.72f * t + s * 9 * std::sin (t * 3.14159f), y = cy + std::sin (t * 56.0f) * h * 0.22f; if (i) p.lineTo (x, y); else p.startNewSubPath (x, y); } g.setColour (metal.interpolatedWith (amber, a)); g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved)); break; }
        case 2: { g.setColour (metal); for (int i = 0; i < 26; ++i) p.addTriangle (cx - w * 0.36f + (float) i * w * 0.028f, cy + h * 0.2f, cx - w * 0.35f + (float) i * w * 0.028f, cy + h * (0.08f - 0.05f * (float) ((i * 7) % 3)), cx - w * 0.33f + (float) i * w * 0.028f, cy + h * 0.2f); g.fillPath (p); g.setColour (hot); g.fillRoundedRectangle (cx - w * 0.14f + std::sin (ph * 2) * w * 0.16f * (0.3f + a), cy - h * 0.2f, w * 0.28f, h * 0.2f, 3); break; }
        case 3: { for (int i = 3; i >= 0; --i) { const float k = 0.24f + 0.13f * (float) i + s * 0.012f * (float) (i + 1); g.setColour (i == 0 ? hot : metal.withAlpha (0.75f - 0.17f * (float) i)); g.drawEllipse (Rectangle<float> (h * k * 2.1f, h * k * 1.5f).withCentre ({ cx, cy }), i == 0 ? 2.5f : 1.5f); } break; }
        case 4: { g.setColour (metal); g.drawEllipse (cx - w * 0.32f, cy - h * 0.22f, w * 0.64f, h * 0.44f, 2); g.setColour (hot); for (int i = 0; i <= 40; ++i) { const float t = (float) i / 40, x = cx - w * 0.31f + w * 0.62f * t, y = cy + std::sin (t * 3.14159f * 3) * h * 0.14f * (0.35f + s); if (i) p.lineTo (x, y); else p.startNewSubPath (x, y); } g.strokePath (p, PathStrokeType (1.8f)); break; }
        default: { g.setColour (metal); const float rr = h * 0.3f; for (int i = 0; i < 9; ++i) { const float t = ph * (0.4f + 1.5f * a) + (float) i * 0.698f; p.addLineSegment ({ cx + std::cos (t) * rr * 0.8f, cy + std::sin (t) * rr * 0.8f, cx + std::cos (t) * rr * 1.18f, cy + std::sin (t) * rr * 1.18f }, 4); } g.fillPath (p); g.drawEllipse (Rectangle<float> (rr * 1.6f, rr * 1.6f).withCentre ({ cx, cy }), 2.5f); g.setColour (hot); g.fillEllipse (Rectangle<float> (10, 10).withCentre ({ cx + std::cos (ph * 3) * rr * 0.42f, cy + std::sin (ph * 3) * rr * 0.42f })); break; }
    }
}
}
