#include "PluginEditor.h"
using namespace juce;

/** Preset browser: categories, search, load, save, rename, delete. */
class PresetBrowser final : public Component, private ListBoxModel
{
public:
    PresetBrowser (TectonProcessor& p, std::function<void()> c) : proc (p), close (std::move (c))
    {
        for (auto& s : proc.presets.categories()) { auto* b = cats.add (new TextButton (s)); b->setClickingTogglesState (true); b->setRadioGroupId (77); b->onClick = [this, b] { if (b->getToggleState()) { category = b->getButtonText(); refresh(); } }; addAndMakeVisible (b); } cats[0]->setToggleState (true, dontSendNotification);
        search.setTextToShowWhenEmpty ("Search", ui::dim); search.setFont (ui::font (15)); search.onTextChange = [this] { refresh(); }; addAndMakeVisible (search);
        list.setModel (this); list.setRowHeight (24); addAndMakeVisible (list); nameEd.setFont (ui::font (15)); nameEd.setTextToShowWhenEmpty ("Preset name", ui::dim); addAndMakeVisible (nameEd);
        const auto b = [this] (TextButton& t, std::function<void()> f) { t.onClick = std::move (f); addAndMakeVisible (t); };
        b (saveB, [this] { const auto n = nameEd.getText().trim(); const bool confirm = armed == "s" + n; const auto r = proc.savePreset (n, confirm); if (r.failed() && proc.presets.find (n, false) >= 0 && ! confirm) { armed = "s" + n; say ("This user preset exists. Press SAVE again to replace it."); } else { armed = {}; say (r.wasOk() ? "Saved." : r.getErrorMessage()); refresh(); } });
        b (renameB, [this] { const int i = current(); const bool cur = i >= 0 && proc.presets.entries()[(size_t) i].name == proc.presetName && ! proc.presetIsFactory; const auto n = nameEd.getText().trim(); const auto r = proc.presets.rename (i, n); if (r.wasOk() && cur) proc.presetName = n; say (r.wasOk() ? "Renamed." : r.getErrorMessage()); refresh(); });
        b (deleteB, [this] { const int i = current(); if (i < 0) return; const auto key = "d" + proc.presets.entries()[(size_t) i].name; if (armed != key && ! proc.presets.entries()[(size_t) i].factory) { armed = key; say ("Press DELETE again to delete this user preset."); return; } armed = {}; const auto r = proc.presets.remove (i); say (r.wasOk() ? "Deleted." : r.getErrorMessage()); refresh(); });
        b (closeB, [this] { close(); }); refresh();
    }
    void refresh() { rows = proc.presets.filtered (category, search.getText()); list.updateContent(); list.repaint(); for (int i = 0; i < (int) rows.size(); ++i) { auto& e = proc.presets.entries()[(size_t) rows[(size_t) i]]; if (e.name == proc.presetName && e.factory == proc.presetIsFactory) { quiet = true; list.selectRow (i); list.scrollToEnsureRowIsOnscreen (i); quiet = false; } } if (nameEd.getText().isEmpty()) nameEd.setText (proc.presetName, false); }
    void open() { proc.presets.rescan(); nameEd.setText (proc.presetName, false); message = "Click a preset to load it. Factory presets cannot be changed."; refresh(); }
    void paint (Graphics& g) override { g.fillAll (Colours::black.withAlpha (0.6f)); ui::drawPanel (g, box(), "PRESET BROWSER"); g.setColour (ui::dim); g.setFont (ui::font (13)); g.drawText (String (rows.size()) + " presets", box().removeFromTop (26).reduced (16, 0), Justification::centredRight); g.setColour (ui::amber); g.drawText (message, box().removeFromBottom (30).reduced (16, 0), Justification::centredLeft); }
    void mouseDown (const MouseEvent& e) override { if (! box().contains (e.getPosition())) close(); }
    void resized() override { auto r = box().reduced (14).withTrimmedTop (20).withTrimmedBottom (18); auto l = r.removeFromLeft (190); for (auto* c : cats) c->setBounds (l.removeFromTop (34).withTrimmedBottom (5)); r.removeFromLeft (12); auto b = r.removeFromBottom (32).withTrimmedTop (4); nameEd.setBounds (b.removeFromLeft (230)); for (auto* t : { &saveB, &renameB, &deleteB, &closeB }) { b.removeFromLeft (6); t->setBounds (b.removeFromLeft (84)); } search.setBounds (r.removeFromTop (28)); r.removeFromTop (6); list.setBounds (r); }
private:
    Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (830, 560); }
    int current() const { const int r = list.getSelectedRow(); return r >= 0 && r < (int) rows.size() ? rows[(size_t) r] : -1; }
    void say (const String& s) { message = s; repaint(); }
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int r, Graphics& g, int w, int h, bool sel) override { if (r >= (int) rows.size()) return; auto& e = proc.presets.entries()[(size_t) rows[(size_t) r]]; if (sel) { g.setColour (ui::terra); g.fillRect (0, 0, w, h); } g.setFont (ui::font (14)); g.setColour (ui::text); g.drawText (e.name, 10, 0, w / 2, h, Justification::centredLeft); g.setColour (sel ? ui::text : ui::dim); g.setFont (ui::font (12)); g.drawText (e.category, w / 2, 0, w / 2 - 14, h, Justification::centredRight); }
    void selectedRowsChanged (int) override { if (quiet) return; if (const int i = current(); i >= 0) { proc.loadPreset (i); nameEd.setText (proc.presetName, false); armed = {}; say ("Loaded: " + proc.presetName); } }
    TectonProcessor& proc; std::function<void()> close; OwnedArray<TextButton> cats; TextEditor search, nameEd; ListBox list; TextButton saveB { "SAVE" }, renameB { "RENAME" }, deleteB { "DELETE" }, closeB { "CLOSE" }; std::vector<int> rows; String category { "All" }, message, armed; bool quiet = false;
};

TectonEditor::TectonEditor (TectonProcessor& p) : AudioProcessorEditor (p), proc (p), root (*this)
{
    setLookAndFeel (&look); addAndMakeVisible (root); root.setBounds (0, 0, W, H);
    pages.add (ui::makeMainPage (proc, [this] (int e) { selectedEngine = e; showPage (1); }).release()); pages.add (ui::makeEnginePage (proc, selectedEngine).release()); pages.add (ui::makeTectonicsPage (proc).release()); pages.add (ui::makePhysicsPage (proc).release()); pages.add (ui::makeMatrixPage (proc).release());
    pages.add (ui::makeSequencerPage (proc).release()); pages.add (ui::makeModPage (proc).release()); pages.add (ui::makeFxPage (proc).release()); pages.add (ui::makeAdvancedPage (proc).release());
    const char* names[] = { "MAIN", "ENGINES", "TECTONICS", "PHYSICS", "INTERACTION", "SEQUENCER", "MODULATION", "EFFECTS", "ADVANCED" };
    for (int i = 0; i < pages.size(); ++i) { root.addChildComponent (pages[i]); pages[i]->setBounds (0, 108, W, H - 108); auto* t = tabs.add (new TextButton (names[i])); t->setBounds (10 + i * 120, 74, 117, 28); t->onClick = [this, i] { showPage (i); }; root.addAndMakeVisible (t); }
    prev.setBounds (300, 20, 28, 34); name.setBounds (332, 20, 240, 34); next.setBounds (576, 20, 28, 34); random.setBounds (612, 20, 76, 34); save.setBounds (692, 20, 58, 34); menu.setBounds (754, 20, 58, 34);
    for (auto* b : { &prev, &name, &next, &random, &save, &menu }) root.addAndMakeVisible (b);
    prev.setTooltip ("Previous preset"); next.setTooltip ("Next preset"); name.setTooltip ("Opens the preset browser"); save.setTooltip ("Saves a user preset"); menu.setTooltip ("Init, window size, panic");
    prev.onClick = [this] { proc.stepPreset (-1); slow = 0; }; next.onClick = [this] { proc.stepPreset (1); slow = 0; }; name.onClick = [this] { showBrowser (true); }; save.onClick = [this] { showBrowser (true); }; menu.onClick = [this] { presetMenu(); }; random.setTooltip ("New sounds and variations. Every step can be undone."); random.onClick = [this] { randomMenu(); };
    volume = std::make_unique<ui::Control> (proc, tecton::kMaster, "Master"); volume->setBounds (1020, 3, 70, 68); root.addAndMakeVisible (*volume);
    browser = std::make_unique<PresetBrowser> (proc, [this] { showBrowser (false); }); browser->setBounds (0, 0, W, H); root.addChildComponent (*browser); tips = std::make_unique<TooltipWindow> (this, 600);
    showPage (0); setUiScale (proc.uiScale); startTimerHz (30);
}
TectonEditor::~TectonEditor() { stopTimer(); tips.reset(); setLookAndFeel (nullptr); }
void TectonEditor::setUiScale (float s) { proc.uiScale = jlimit (0.75f, 1.5f, s); root.setTransform (AffineTransform::scale (proc.uiScale)); setSize (roundToInt (W * proc.uiScale), roundToInt (H * proc.uiScale)); }
void TectonEditor::resized() { root.setBounds (0, 0, W, H); }
void TectonEditor::showPage (int i) { page = i; for (int k = 0; k < pages.size(); ++k) { pages[k]->setVisible (k == i); tabs[k]->setToggleState (k == i, dontSendNotification); } pages[i]->tick(); }
void TectonEditor::showBrowser (bool b) { if (b) browser->open(); browser->setVisible (b); browser->toFront (b); }
void TectonEditor::presetMenu()
{
    PopupMenu m, z; for (int s : { 75, 90, 100, 110, 125, 150 }) z.addItem (100 + s, String (s) + " %", true, roundToInt (proc.uiScale * 100) == s); m.addItem (1, "Init preset"); m.addItem (2, "Save as..."); m.addItem (3, "Show user preset folder"); m.addSeparator(); m.addSubMenu ("Window size", z); m.addItem (4, "All sound off"); m.addItem (5, "Reset MIDI assignments");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (menu), [safe = SafePointer<TectonEditor> (this)] (int r) { if (safe == nullptr) return; auto& e = *safe; if (r == 1) e.proc.initPreset(); else if (r == 2) e.showBrowser (true); else if (r == 3) { auto f = PresetManager::defaultFolder(); f.createDirectory(); f.revealToUser(); } else if (r == 4) e.proc.engine.requestReset(); else if (r == 5) e.proc.engine.setDefaultCcMap(); else if (r > 100) e.setUiScale ((float) (r - 100) * 0.01f); });
}
void TectonEditor::randomMenu()
{
    PopupMenu m; m.addItem (1, "New massive sound"); m.addItem (2, "New sound from all presets"); m.addSeparator(); m.addSectionHeader ("Vary this sound"); m.addItem (3, "A little"); m.addItem (4, "Clearly"); m.addItem (5, "Wildly"); m.addSeparator();
    m.addItem (6, "Only the engines"); m.addItem (7, "Only the tectonics"); m.addItem (8, "Only the effects"); m.addSeparator(); m.addItem (9, "Undo", proc.canUndoRandom());
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (random), [safe = SafePointer<TectonEditor> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return; auto& p = safe->proc; using S = tecton::RandomScope;
        switch (r) { case 1: p.randomNew (true); break; case 2: p.randomNew (false); break; case 3: p.randomVary (0.25f); break; case 4: p.randomVary (0.55f); break; case 5: p.randomVary (1.0f); break; case 6: p.randomVary (0.6f, S::Engines); break; case 7: p.randomVary (0.6f, S::Tectonics); break; case 8: p.randomVary (0.6f, S::Effects); break; default: p.undoRandom(); break; }
        safe->slow = 0;
    });
}
void TectonEditor::timerCallback()
{
    mL = proc.engine.outMeter[0].load(); mR = proc.engine.outMeter[1].load(); voices = proc.engine.activeVoices.load();
    if (--slow <= 0) { slow = 10; edited = proc.isEdited(); name.setButtonText (proc.presetName + (edited ? " *" : "")); }
    pages[page]->tick(); root.repaint (820, 0, 200, 72);
}
void TectonEditor::paintRoot (Graphics& g)
{
    g.fillAll (ui::ground); g.setTiledImageFill (ui::brushed(), 0, 0, 1.0f); g.fillAll();
    g.setGradientFill (ColourGradient (Colour (0xff44484d), 0, 0, Colour (0xff2a2d31), 0, 70, false)); g.fillRect (0, 0, W, 70); g.setTiledImageFill (ui::brushed(), 0, 0, 1.0f); g.fillRect (0, 0, W, 70); g.setColour (ui::terra); g.fillRect (0, 70, W, 2);
    g.setColour (ui::text); g.setFont (ui::font (33, true).withExtraKerningFactor (0.16f)); g.drawText ("TECTON", 20, 9, 240, 36, Justification::centredLeft); g.setColour (ui::amber); g.setFont (ui::font (11).withExtraKerningFactor (0.1f)); g.drawText ("KINETIC RESONANCE INSTRUMENT", 21, 43, 270, 16, Justification::centredLeft);
    for (int c = 0; c < 2; ++c) { const Rectangle<float> r (880, (float) (24 + c * 11), 134, 7); g.setColour (ui::inset); g.fillRoundedRectangle (r, 2); const float db = Decibels::gainToDecibels (c ? mR : mL, -60.0f), k = jlimit (0.0f, 1.0f, (db + 60) / 60); g.setColour (db > -1.5f ? ui::terra.brighter (0.4f) : ui::amber); g.fillRoundedRectangle (r.withWidth (r.getWidth() * k), 2); }
    g.setColour (ui::dim); g.setFont (ui::font (12)); g.drawText ("Voices " + String (voices), 822, 20, 56, 26, Justification::centredLeft); if (proc.engine.limiterGain.load() < 0.98f) { g.setColour (ui::terra.brighter (0.5f)); g.drawText ("LIMIT", 960, 48, 54, 14, Justification::centredRight); }
}
