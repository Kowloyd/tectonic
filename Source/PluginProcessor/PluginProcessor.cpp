#include "PluginProcessor.h"
#include "PluginEditor/PluginEditor.h"
using namespace juce;

TectonParam::TectonParam (tecton::TectonEngine& e, int i)
    : RangedAudioParameter (ParameterID (String (tecton::paramTable()[(size_t) i].id), 1),
          (i < tecton::kEngineParamsEnd ? String (tecton::paramTable()[(size_t) i].group) + " " : i >= tecton::kFx && i < tecton::kMaster ? String ("FX ") : String()) + String (tecton::paramTable()[(size_t) i].name)),
      def (tecton::paramTable()[(size_t) i]), index (i), engine (e),
      range (def.mn, def.mx, def.type == tecton::PType::Float ? 0.0f : 1.0f, def.skew) {}

float TectonParam::getValueForText (const String& s) const
{
    if (def.type == tecton::PType::Bool) return s.equalsIgnoreCase ("on") || s.getFloatValue() > 0.5f ? 1.0f : 0.0f;
    if (def.type == tecton::PType::Choice || def.fmt == tecton::PFmt::Material)
    {
        if (def.type == tecton::PType::Choice) { for (size_t i = 0; i < def.choices.size(); ++i) if (s.trim().equalsIgnoreCase (String (def.choices[i]))) return def.toNorm ((float) i); }
        else for (int i = 0; i < 7; ++i) if (s.startsWithIgnoreCase (String (def.toText ((float) i)))) return def.toNorm ((float) i + s.fromFirstOccurrenceOf (" ", false, false).getFloatValue() * 0.01f);
        return def.toNorm (s.getFloatValue());
    }
    float v = s.replaceCharacter (',', '.').retainCharacters ("-+.0123456789").getFloatValue();
    switch (def.fmt)
    {
        case tecton::PFmt::Percent: case tecton::PFmt::Bipolar: v *= 0.01f; break;
        case tecton::PFmt::Pan: v *= s.containsIgnoreCase ("L") ? -0.01f : 0.01f; break;
        case tecton::PFmt::Seconds: if (s.containsIgnoreCase ("ms")) v *= 0.001f; break;
        case tecton::PFmt::Db: if (s.containsIgnoreCase ("inf")) v = def.mn; break;
        default: break;
    }
    return def.toNorm (def.legal (v));
}

TectonProcessor::TectonProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    std::unique_ptr<AudioProcessorParameterGroup> group; String current;
    for (int i = 0; i < tecton::kNumParams; ++i)
    {
        const String g (tecton::paramTable()[(size_t) i].group);
        if (g != current) { if (group) addParameterGroup (std::move (group)); group = std::make_unique<AudioProcessorParameterGroup> (g, g, "|"); current = g; }
        auto p = std::make_unique<TectonParam> (engine, i); params.push_back (p.get()); group->addChild (std::move (p));
    }
    addParameterGroup (std::move (group));
    if (const int i = presets.find ("Tectonic Shift", true); i >= 0) loadPreset (i);        // opens with something playable
    startTimerHz (30);
}

void TectonProcessor::prepareToPlay (double sr, int block) { engine.prepare (sr); setLatencySamples (engine.latencySamples()); monoSpare.assign ((size_t) jmax (block, 64), 0.0f); }
bool TectonProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono(); }

void TectonProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    double bpm = 0, beat = 0; bool playing = false, has = false;
    if (auto* ph = getPlayHead()) if (const auto pos = ph->getPosition()) { bpm = pos->getBpm().orFallback (0.0); playing = pos->getIsPlaying(); if (const auto q = pos->getPpqPosition()) { beat = *q; has = true; } }
    engine.setTransport (bpm, playing, beat, has);

    float* L = buf.getNumChannels() > 0 ? buf.getWritePointer (0) : nullptr; float* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : nullptr;
    if (L == nullptr) return;
    int at = 0;
    for (const auto m : midi)
    {
        const int t = jlimit (at, n, m.samplePosition);
        if (t > at) { engine.process (L + at, R ? R + at : nullptr, t - at); at = t; }
        if (m.numBytes >= 2 && m.numBytes <= 3 && m.data[0] < 0xF0) engine.handleMidi (m.data[0], m.data[1], m.numBytes > 2 ? m.data[2] : (uint8) 0);
    }
    if (at < n) engine.process (L + at, R ? R + at : nullptr, n - at);
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    midi.clear();
}

void TectonProcessor::pumpMidiChanges()          // parameters moved by MIDI are reported to the host from here
{
    tecton::TectonEngine::Change c; int guard = 0;
    while (guard++ < 512 && engine.changes.pop (c)) { auto& p = param (c.param); p.sendValueChangedMessageToListeners (p.def.toNorm (c.value)); }
}

tecton::Preset TectonProcessor::currentPreset() const { auto p = tecton::capture (engine); p.name = presetName.toStdString(); return p; }
bool TectonProcessor::isEdited() const
{
    for (int i = 0; i < tecton::kNumParams; ++i) if (! tecton::isGlobalSetting (i) && std::abs (engine.getParam (i) - reference.values[(size_t) i]) > 1.0e-4f * (param (i).def.mx - param (i).def.mn)) return true;
    return tecton::capture (engine).steps != reference.steps;
}
void TectonProcessor::applyPreset (const tecton::Preset& p, bool globals)
{
    for (int l = 0; l < tecton::kNumLanes; ++l) for (int s = 0; s < tecton::kNumSteps; ++s) for (int f = 0; f < tecton::kStepFields; ++f) engine.pattern.set (l, s, f, p.step (l, s, f));
    for (int i = 0; i < tecton::kNumParams; ++i)
        if (globals || ! tecton::isGlobalSetting (i)) { auto& q = param (i); const float n = q.def.toNorm (p.values[(size_t) i]); if (std::abs (q.getValue() - n) > 1.0e-7f) q.setValueNotifyingHost (n); engine.setParam (i, p.values[(size_t) i]); }
    reference = tecton::capture (engine);
}
void TectonProcessor::loadPreset (int i)
{
    tecton::Preset p; if (! presets.load (i, p)) return;
    presetName = presets.entries()[(size_t) i].name; presetIsFactory = presets.entries()[(size_t) i].factory; applyPreset (p, false); updateHostDisplay (ChangeDetails().withProgramChanged (true));
}
void TectonProcessor::pushUndo() { undoStack.push_back ({ currentPreset(), presetName, presetIsFactory }); if (undoStack.size() > 50) undoStack.erase (undoStack.begin()); }
void TectonProcessor::randomNew (bool heavy)
{
    pushUndo(); const auto p = tecton::makeRandomSound ((uint32_t) dice.nextInt ({ 1, 1000000 }), heavy); presetName = p.name; presetIsFactory = false; applyPreset (p, false); updateHostDisplay (ChangeDetails().withProgramChanged (true));
}
void TectonProcessor::randomVary (float amount, tecton::RandomScope scope)
{
    pushUndo(); const auto p = tecton::makeVariation (currentPreset(), (uint32_t) dice.nextInt ({ 1, 1000000 }), amount, scope); presetName = p.name; presetIsFactory = false; applyPreset (p, false); updateHostDisplay (ChangeDetails().withProgramChanged (true));
}
void TectonProcessor::undoRandom()
{
    if (undoStack.empty()) return; const auto u = undoStack.back(); undoStack.pop_back(); presetName = u.name; presetIsFactory = u.factory; applyPreset (u.preset, false);
}
void TectonProcessor::stepPreset (int d)
{
    const int n = (int) presets.entries().size(), i = presets.find (presetName, presetIsFactory); if (n > 0) loadPreset (i < 0 ? 0 : (i + d + n) % n);
}
void TectonProcessor::initPreset() { presetName = "Init"; presetIsFactory = false; applyPreset ({}, false); }
Result TectonProcessor::savePreset (const String& name, bool overwrite)
{
    auto p = currentPreset(); p.name = name.trim().toStdString(); const auto r = presets.saveUser (p, overwrite);
    if (r.wasOk()) { presetName = name.trim(); presetIsFactory = false; reference = tecton::capture (engine); } return r;
}

void TectonProcessor::getStateInformation (MemoryBlock& mb)
{
    XmlElement x ("TECTON"); x.setAttribute ("version", 1); x.setAttribute ("preset", presetName); x.setAttribute ("factory", presetIsFactory); x.setAttribute ("scale", uiScale);
    StringArray cc; for (int i = 0; i < 128; ++i) if (const int p = engine.ccMap[(size_t) i].load(); p >= 0) cc.add (String (i) + ":" + String (param (p).def.id)); x.setAttribute ("cc", cc.joinIntoString (" "));
    x.createNewChildElement ("STATE")->addTextElement (String::fromUTF8 (tecton::toText (currentPreset()).c_str())); copyXmlToBinary (x, mb);
}
void TectonProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName ("TECTON")) return;
    tecton::Preset p; const auto* st = x->getChildByName ("STATE"); if (st == nullptr || ! tecton::fromText (st->getAllSubText().toStdString(), p)) return;
    presetName = x->getStringAttribute ("preset", "Init"); presetIsFactory = x->getBoolAttribute ("factory"); uiScale = jlimit (0.75f, 1.5f, (float) x->getDoubleAttribute ("scale", 1.0));
    if (x->hasAttribute ("cc")) { for (auto& c : engine.ccMap) c.store (-1); for (auto& t : StringArray::fromTokens (x->getStringAttribute ("cc"), " ", "")) { const int c = t.getIntValue(), q = tecton::findParam (t.fromFirstOccurrenceOf (":", false, false).toStdString()); if (c >= 0 && c < 128 && q >= 0) engine.ccMap[(size_t) c].store (q); } }
    applyPreset (p, true);
}
AudioProcessorEditor* TectonProcessor::createEditor() { return new TectonEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TectonProcessor(); }
