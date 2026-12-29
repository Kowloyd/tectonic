// Loads the real JUCE processor and editor. Usage: tecton_plugin_test [folder for PNG pictures]
#include "PluginEditor/PluginEditor.h"
#include <iostream>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static int bad = 0;
#define EXPECT(c) do { if (! (c)) { ++bad; std::cout << "FAILED line " << __LINE__ << ": " #c "\n"; } } while (0)
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; using namespace tecton;
    std::unique_ptr<juce::AudioProcessor> ap (createPluginFilter()); auto& p = dynamic_cast<TectonProcessor&> (*ap);
    EXPECT (p.getParameters().size() == kNumParams);
    p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (2, 512);
    const auto play = [&] (int note, int blocks) { float pk = 0; for (int i = 0; i < blocks; ++i) { juce::MidiBuffer m; if (i == 0 && note >= 0) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 13); p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, 512)); } return pk; };
    EXPECT (play (60, 40) > 0.01f);
    // Host automation: normalised value in, same value out, for every parameter.
    for (int i = 0; i < kNumParams; ++i) { auto& q = p.param (i); const float n = q.isDiscrete() ? q.convertTo0to1 (q.convertFrom0to1 (0.7f)) : 0.7f; q.setValueNotifyingHost (n); EXPECT (std::abs (q.getValue() - n) < 0.002f); const auto t = q.getText (q.getValue(), 100); EXPECT (t.isNotEmpty()); if (q.def.fmt != PFmt::Material || true) { const float back = q.getValueForText (t); if (std::abs (back - q.getValue()) > 0.03f) { ++bad; std::cout << "text round trip " << q.def.id << " " << t << " " << back << " vs " << q.getValue() << "\n"; } } }
    // Complete state.
    p.loadPreset (p.presets.find ("Gamelan Automaton", true)); EXPECT (! p.isEdited()); p.param (ep (Resonator, reso::Geo)).setValueNotifyingHost (0.9f); p.engine.pattern.set (2, 3, St_Pitch, 9); p.engine.ccMap[20].store (5); EXPECT (p.isEdited());
    juce::MemoryBlock mb; p.getStateInformation (mb); std::unique_ptr<juce::AudioProcessor> ap2 (createPluginFilter()); auto& q = dynamic_cast<TectonProcessor&> (*ap2); q.setStateInformation (mb.getData(), (int) mb.getSize());
    for (int i = 0; i < kNumParams; ++i) EXPECT (std::abs (q.engine.getParam (i) - p.engine.getParam (i)) < 1e-5f); EXPECT (capture (q.engine).steps == capture (p.engine).steps); EXPECT (q.presetName == "Gamelan Automaton" && q.engine.ccMap[20].load() == 5); q.setStateInformation ("junk", 4);
    // User presets, in a temporary folder.
    { const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("tecton-test", ""); PresetManager m (dir); Preset x = factoryPresets()[3]; x.name = "Test One"; EXPECT (m.saveUser (x, false).wasOk()); EXPECT (m.saveUser (x, false).failed()); EXPECT (m.saveUser (x, true).wasOk()); x.name = factoryPresets()[0].name; EXPECT (m.saveUser (x, true).failed());
      EXPECT (m.rename (0, "Nope").failed() && m.remove (0).failed()); const int i = m.find ("Test One", false); Preset y; EXPECT (i >= (int) factoryPresets().size() && m.load (i, y) && y.values == factoryPresets()[3].values); EXPECT (m.rename (i, "Test Two").wasOk() && m.find ("Test One", false) < 0); EXPECT (m.filtered ("Experimental", "").size() == 25 && m.filtered ("All", "glacier").size() == 2); EXPECT (m.remove (m.find ("Test Two", false)).wasOk() && m.entries().size() == factoryPresets().size()); dir.deleteRecursively(); }
    // Randomize and undo.
    { const auto before = capture (p.engine).values; const auto nm = p.presetName; p.randomNew (true); EXPECT (capture (p.engine).values != before && p.presetName != nm); p.randomVary (0.5f); p.undoRandom(); p.undoRandom(); EXPECT (capture (p.engine).values == before && p.presetName == nm && ! p.canUndoRandom()); }
    // Mono bus and MIDI -> host notification.
    { TectonProcessor::BusesLayout l; l.outputBuses.add (juce::AudioChannelSet::mono()); EXPECT (p.checkBusesLayoutSupported (l)); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (1, 1, 100), 0); p.processBlock (b, m); p.pumpMidiChanges(); EXPECT (p.param (kPerf + F_Motion).getValue() > 0.7f); p.param (kPerf + F_Motion).setValueNotifyingHost (0); }
    // Editor: every page draws, no control lies outside its page or on top of another.
    p.setPlayConfigDetails (0, 2, 48000, 512); p.engine.reset(); p.loadPreset (p.presets.find ("Tecton", true)); p.param (kSeq + Q_On).setValueNotifyingHost (1); for (int s = 0; s < 16; s += 3) p.engine.pattern.set (0, s, St_On, 1); p.param (kSlot).setValueNotifyingHost (p.param (kSlot).def.toNorm (1)); p.param (kSlot + 1).setValueNotifyingHost (p.param (kSlot + 1).def.toNorm (30)); p.param (kSlot + 2).setValueNotifyingHost (0.7f); play (48, 30);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<TectonEditor&> (*ed); e.setUiScale (1); const juce::File out (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File()); if (argc > 1) out.createDirectory();
    for (int g = 0; g <= e.numPages() + 5; ++g)
    {
        if (g < e.numPages()) e.showPage (g); else if (g == e.numPages()) e.showBrowser (true); else { e.showBrowser (false); e.showPage (1); }
        for (int k = 0; k < 8; ++k) { play (48 + g * 3, 2); e.tickNow(); }
        for (auto* pg : e.canvas().getChildren()) if (auto* c = dynamic_cast<ui::Page*> (pg); c != nullptr && c->isVisible())
        {
            std::vector<ui::Control*> v; for (auto* k : c->getChildren()) if (auto* u = dynamic_cast<ui::Control*> (k)) { v.push_back (u); if (u->getWidth() < 20 || ! c->getLocalBounds().contains (u->getBounds())) { ++bad; std::cout << "page " << g << ": " << u->getName() << " outside " << u->getBounds().toString() << "\n"; } }
            for (size_t i = 0; i < v.size(); ++i) for (size_t j = i + 1; j < v.size(); ++j) if (v[i]->getBounds().reduced (1).intersects (v[j]->getBounds().reduced (1))) { ++bad; std::cout << "page " << g << ": " << v[i]->getName() << " overlaps " << v[j]->getName() << "\n"; }
        }
        const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f); EXPECT (img.isValid());
        if (argc > 1 && g <= e.numPages()) { juce::FileOutputStream f (out.getChildFile ("page" + juce::String (g) + ".png")); f.setPosition (0); f.truncate(); juce::PNGImageFormat().writeImageToStream (img, f); }
    }
    // The fault display with a sounding fault.
    p.engine.reset(); p.loadPreset (p.presets.find ("Grinding Plates", true)); e.showPage (2); play (45, 1); for (int k = 0; k < 330; ++k) { play (-1, 3); e.tickNow(); } EXPECT (p.engine.stressMeter.load() > 0); if (argc > 1) { juce::FileOutputStream f (out.getChildFile ("tectonics.png")); f.setPosition (0); f.truncate(); juce::PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f), f); }
    for (float s : { 0.75f, 1.5f }) { e.setUiScale (s); EXPECT (e.getWidth() == juce::roundToInt (1100 * s) && e.createComponentSnapshot (e.getLocalBounds()).isValid()); }
    ed.reset(); std::cout << (bad ? "FAILED: " : "ok: ") << bad << " problems\n"; return bad > 0;
}
