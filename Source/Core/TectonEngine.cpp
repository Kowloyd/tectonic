#include "TectonEngine.h"

namespace tecton
{
TectonEngine::TectonEngine()
{
    const auto& t = paramTable();
    for (int i = 0; i < kNumParams; ++i) params[(size_t) i].store (t[(size_t) i].def);
    for (int i = 0; i < kMaxVoices; ++i) voices.push_back (std::make_unique<Voice>());
    setDefaultCcMap();
    warmUpModeTables(); (void) modDestinations(); (void) modSourceNames();
}

void TectonEngine::setDefaultCcMap() noexcept
{
    for (auto& c : ccMap) c.store (-1);
    ccMap[1].store (kPerf + F_Motion); ccMap[11].store (kPerf + F_Expr); ccMap[74].store (kPerf + F_Morph); ccMap[64].store (kPerf + F_Hold);
}

void TectonEngine::prepare (double sampleRate)
{
    sr = clampf ((float) sampleRate, 8000.0f, 384000.0f);
    for (auto& v : voices) v->prepare (sr);
    for (int e = 0; e < kNumEngines; ++e) bodies[e].prepare (sr, e);
    structure.prepare (sr); weight.prepare (sr); (void) GroundBody::modes();
    reverb.prepare (sr); delay.prepare (sr); sat.prepare (sr); spectral.prepare (sr); transient.prepare (sr); spatial.prepare (sr); limiter.prepare (sr);
    freeLfo[0].start (0, 1); freeLfo[1].start (0, 2);
    reset();
}

void TectonEngine::reset() noexcept
{
    for (auto& v : voices) v->stopNow();
    for (auto* b : { &outL, &outR, &busA, &busB }) for (auto& x : *b) x.fill (0.0f);
    for (auto& b : bodies) b.reset();
    structure.reset(); weight.reset();
    limiter.reset(); reverb.reset(); delay.reset(); sat.reset(); spectral.reset(); transient.reset(); spatial.reset(); dc[0].reset(); dc[1].reset(); sequencer.reset();
    avail = 0; stackN = 0; counter = 0; lastNote = -1; snapshot(); fxIdleRev = fxIdleDly = 1 << 20;
    for (int e = 0; e < kNumEngines; ++e) muteG[e] = 1;
    for (int i = 0; i < 16; ++i) { chBend[i] = chPress[i] = 0; chTimb[i] = 0.5f; rpn[i] = -1; }
    master = dbToGain (P (kMaster) + gp[kTec + T_Level]); for (auto& f : rumble) { f.reset(); f.setCutoff (58, sr); }
}

void TectonEngine::snapshot() noexcept
{
    for (int i = 0; i < kNumParams; ++i) gp[i] = params[(size_t) i].load (std::memory_order_relaxed);
    for (int m = 0; m < kNumMacros; ++m)            // PHYSICS MACROS
        if (gp[kMacro + m] > 0) for (int p = 0; p < kNumPhys; ++p) gp[kPhys + p] = clamp01 (gp[kPhys + p] + gp[kMacro + m] * gp[kMacroAmt + m * kNumPhys + p]);
}

void TectonEngine::setTransport (double bpm, bool playing, double beat, bool has) noexcept
{
    if (bpm > 1) hostBpm = bpm;
    hostPlaying = playing; hostPos = has && playing;
    if (hostPos) hostBeat = beat + (double) avail / sr * hostBpm / 60.0;      // position of the next tick
}

// --------------------------------------------------------------- MIDI

void TectonEngine::handleMidi (uint8_t status, uint8_t d1, uint8_t d2) noexcept
{
    const int ch = status & 15; d1 &= 127; d2 &= 127;
    if ((status & 0xF0) == 0x90) snapshot();        // a note that arrives right after a preset change must use the new sound
    switch (status & 0xF0)
    {
        case 0x90: if (d2 > 0) { noteOn (ch, d1, (float) d2 / 127.0f); break; } [[fallthrough]];
        case 0x80: noteOff (ch, d1); break;
        case 0xE0:
        {
            const float b = clampf ((float) (((int) d2 << 7 | d1) - 8192) / 8191.0f, -1, 1);
            const bool member = mpe() && ch >= 1 && ch <= (int) P (kVoice + V_MpeCh);
            chBend[ch] = b * (member ? P (kVoice + V_MpeBend) : P (kVoice + V_Bend));
            for (auto& v : voices) if (v->isActive()) applyChannel (*v);
            break;
        }
        case 0xD0: chPress[ch] = (float) d1 / 127.0f; for (auto& v : voices) if (v->isActive()) applyChannel (*v); break;
        case 0xA0: for (auto& v : voices) if (v->isActive() && v->held && v->info.note == d1 && v->info.channel == ch) v->pressTarget = (float) d2 / 127.0f; break;
        case 0xB0: controller (ch, d1, (float) d2 / 127.0f); break;
        default: break;
    }
}

void TectonEngine::controller (int ch, int cc, float v) noexcept
{
    const bool member = mpe() && ch >= 1 && ch <= (int) P (kVoice + V_MpeCh);
    if (cc == 101) { rpn[ch] = (int) std::lround (v * 127) << 7; return; }
    if (cc == 100) { rpn[ch] = (std::max (rpn[ch], 0) & 0x3F80) | (int) std::lround (v * 127); return; }
    if (cc == 6 && rpn[ch] >= 0)
    {
        const int n = (int) std::lround (v * 127);
        const auto set = [this] (int p, float x) { setParam (p, x); gp[p] = getParam (p); changes.push ({ p, gp[p] }); };
        if (rpn[ch] == 6 && ch == 0) { set (kVoice + V_Mpe, n > 0 ? 1.0f : 0.0f); if (n > 0) set (kVoice + V_MpeCh, (float) std::min (n, 15)); }     // MPE Configuration Message
        else if (rpn[ch] == 0) set (kVoice + (member ? V_MpeBend : V_Bend), (float) n);
        return;
    }
    if (cc == 120) { allNotesOff (true); return; }
    if (cc == 123) { allNotesOff (false); return; }
    if (cc == 121) { chBend[ch] = chPress[ch] = 0; chTimb[ch] = 0.5f; for (auto& x : voices) if (x->isActive()) applyChannel (*x); return; }
    if (cc == 74 && member) { chTimb[ch] = v; for (auto& x : voices) if (x->isActive()) applyChannel (*x); return; }
    if (const int l = learnTarget.load(); l >= 0)
    {
        for (auto& c : ccMap) if (c.load() == l) c.store (-1);
        ccMap[(size_t) cc].store (l); learnTarget.store (-1);
    }
    const int p = ccMap[(size_t) cc].load (std::memory_order_relaxed);
    if (p >= 0 && p < kNumParams)
    {
        setParam (p, paramTable()[(size_t) p].fromNorm (v)); gp[p] = getParam (p);
        changes.push ({ p, gp[p] });
    }
}

void TectonEngine::applyChannel (Voice& v) noexcept
{
    const int ch = v.info.channel;
    if (ch < 0) { v.bendTarget = chBend[0]; v.pressTarget = 0; v.timbreTarget = 0.5f; return; }
    const bool member = mpe() && ch >= 1;
    if (member && ! v.held) { return; }       // a released note keeps its last expression
    v.bendTarget = chBend[ch] + (member ? chBend[0] : 0.0f);
    v.pressTarget = std::max (chPress[ch], member ? chPress[0] : 0.0f);
    v.timbreTarget = member ? chTimb[ch] : 0.5f;
}

void TectonEngine::releaseVoice (Voice& v) noexcept
{
    v.release();
    if (P (kPerf + F_Hold) > 0.5f) v.sustained = true; else v.setGate (false);
}

void TectonEngine::noteOn (int ch, int note, float vel) noexcept
{
    if (stackN < (int) stack.size()) stack[(size_t) stackN++] = { (int8_t) note, (int8_t) ch, vel };
    seqRoot = note;
    if (P (kSeq + Q_On) > 0.5f && P (kSeq + Q_Keys) < 0.5f) return;
    const int mode = (int) P (kVoice + V_Mode);
    NoteStart n; n.note = note; n.channel = ch; n.vel = vel;
    if (mode == 1 || mode == 2)
    {
        for (auto& v : voices)
            if (v->isActive() && ! v->info.fromSeq && v->gate) { v->info.channel = ch; applyChannel (*v); v->sustained = false; v->moveTo (note, vel, mode == 1 || ! v->held, sharedForStart(), ++counter); lastNote = (float) note; return; }
        n.glideFrom = P (kVoice + V_Glide) > 0.001f && lastNote >= 0 ? lastNote + P (kVoice + V_Transpose) : -1.0f;
        for (auto& v : voices) if (v->isActive() && ! v->info.fromSeq) v->setGate (false);
        startNote (n);
    }
    else if (mode == 3)
    {
        const int u = std::min ((int) P (kVoice + V_Uni), (int) P (kVoice + V_Max));
        for (int i = 0; i < u; ++i)
        {
            const float k = u > 1 ? 2.0f * (float) i / (float) (u - 1) - 1 : 0;
            n.detune = k * P (kVoice + V_Detune) * 0.01f; n.pan = k * P (kVoice + V_Spread); n.vel = vel * (1 - 0.35f * (1 - 1 / std::sqrt ((float) u))); startNote (n);
        }
    }
    else if (mode == 4)
    {
        static constexpr int chords[8][4] = { {0,12,-1,-1},{0,7,12,-1},{0,4,7,-1},{0,3,7,-1},{0,5,7,-1},{0,4,7,11},{0,3,7,10},{0,3,10,14} };
        const auto& c = chords[(int) P (kVoice + V_Chord)];
        for (int i = 0; i < 4; ++i) if (c[i] >= 0 && note + c[i] < 128) { n.note = note + c[i]; n.key = note; n.pan = (i & 1 ? 1.f : -1.f) * 0.5f * P (kVoice + V_Spread) * (float) i / 3; n.vel = vel * (i ? 0.85f : 1.0f); startNote (n); }   // members remember their key
    }
    else
    {
        n.pan = P (kVoice + V_Spread) * 0.6f * (hash01 ((uint32_t) note, 3, 1, 4) * 2 - 1);
        startNote (n);
    }
    lastNote = (float) note;
}

Shared TectonEngine::sharedForStart() noexcept
{
    Shared g; g.gp = gp; g.sr = sr; g.bpm = (float) hostBpm; g.wheel = gp[kPerf + F_Motion]; g.expr = gp[kPerf + F_Expr];
    g.lfoFree[0] = freeLfo[0].phase; g.lfoFree[1] = freeLfo[1].phase; g.dests = &modDestinations(); g.defs = &paramTable();
    return g;
}

void TectonEngine::startNote (const NoteStart& s) noexcept
{
    auto* v = allocate (s.note);
    if (v == nullptr) return;
    NoteStart n = s; if (n.key < 0) n.key = n.note;
    v->sustained = false;
    v->info.channel = n.channel; v->held = true; applyChannel (*v);
    v->start (n, sharedForStart(), ++counter);
    lastHz = 440.0f * semis ((float) n.note - 69 + P (kVoice + V_Transpose));
}

Voice* TectonEngine::allocate (int) noexcept
{
    const int limit = (int) P (kVoice + V_Max); int used = 0; Voice* free = nullptr;
    for (auto& v : voices) { if (v->isActive()) ++used; else if (! free) free = v.get(); }
    if (free && used < limit) return free;
    const int policy = (int) P (kVoice + V_Steal);
    if (policy == 3) return nullptr;
    Voice* best = nullptr; float bestScore = 1.0e30f;
    for (auto& v : voices)
    {
        if (! v->isActive()) continue;
        const float age = (float) (counter - v->serial);
        float s = policy == 0 ? v->loud * 100 - age * 0.01f : policy == 1 ? -age : (float) v->info.note;
        if (v->gate) s += 1000;                  // released voices go first
        if (s < bestScore) { bestScore = s; best = v.get(); }
    }
    return best;
}

void TectonEngine::noteOff (int ch, int note) noexcept
{
    for (int i = stackN - 1; i >= 0; --i) if (stack[(size_t) i].note == note && stack[(size_t) i].ch == ch) { for (int j = i; j + 1 < stackN; ++j) stack[(size_t) j] = stack[(size_t) j + 1]; --stackN; break; }
    const int mode = (int) P (kVoice + V_Mode);
    if ((mode == 1 || mode == 2) && stackN > 0)
    {
        const auto& h = stack[(size_t) stackN - 1];
        for (auto& v : voices) if (v->isActive() && v->held && ! v->info.fromSeq) { if (v->info.note != h.note) { v->info.channel = h.ch; v->moveTo (h.note, h.vel, false, sharedForStart(), ++counter); lastNote = h.note; } return; }
    }
    if (stackN > 0) seqRoot = stack[(size_t) stackN - 1].note;
    for (auto& v : voices)
        if (v->isActive() && v->held && ! v->info.fromSeq && v->info.channel == ch && v->info.key == note) releaseVoice (*v);
}

void TectonEngine::allNotesOff (bool hard) noexcept
{
    stackN = 0;
    for (auto& v : voices) if (v->isActive()) { if (hard) v->stopNow(); else { v->release(); v->sustained = false; v->setGate (false); } }
}

// --------------------------------------------------------------- audio

void TectonEngine::process (float* L, float* R, int n) noexcept
{
    ScopedNoDenormals nd;
    if (resetFlag.exchange (false)) reset();
    int done = 0;
    while (done < n)
    {
        if (avail == 0) { renderTick(); avail = kTick; }
        const int k = std::min (avail, n - done), from = kTick - avail;
        std::memcpy (L + done, tickL.data() + from, sizeof (float) * (size_t) k);
        if (R != nullptr) std::memcpy (R + done, tickR.data() + from, sizeof (float) * (size_t) k);
        else for (int i = 0; i < k; ++i) L[done + i] = 0.5f * (L[done + i] + tickR[(size_t) (from + i)]);
        done += k; avail -= k;
    }
}

void TectonEngine::renderTick() noexcept
{
    snapshot();
    const float dt = (float) kTick / sr;
    const float* q = gp + kSeq;

    // Resonance Hold
    const bool hold = P (kPerf + F_Hold) > 0.5f;
    if (lastHold && ! hold) for (auto& v : voices) if (v->sustained) { v->sustained = false; v->setGate (false); }
    lastHold = hold;
    for (int l = 0; l < 2; ++l) { const float* m = gp + kMod + M_L1Rate + l * 5; freeLfo[l].tick (m[2] > 0.5f ? (float) hostBpm / 60 / kDivBeats[(int) m[3]] : m[0], 0, dt); }

    // Sequencer
    const float bpm = q[Q_Sync] > 0.5f ? (float) hostBpm : q[Q_Tempo];
    const int run = (int) q[Q_Run];
    const bool go = q[Q_On] > 0.5f && (run == 0 || (run == 1 && hostPlaying) || (run == 2 && stackN > 0));
    const bool follow = hostPos && q[Q_Sync] > 0.5f && run != 2;
    sequencer.tick (gp, pattern, go, follow, hostBeat, (double) dt * bpm / 60.0, [&] (const SeqEvent& e)
    {
        const int tgt = (int) gp[kLane + e.lane * kLaneFields + L_Target];
        NoteStart n; n.fromSeq = true; n.vel = e.vel; n.excBias = e.exc; n.note = std::max (0, std::min (127, seqRoot + (int) e.pitch));
        n.mask = tgt < kNumEngines ? 1u << tgt : 0u;
        if (tgt == kNumEngines) for (int k = 0; k < kNumEngines; ++k) if (gp[engineBase (k) + C_On] > 0.5f) n.mask |= 1u << k;
        n.gateTicks = std::max (1, (int) (e.durBeats * 60.0f / bpm / dt)); n.channel = -1;
        if (n.mask) startNote (n);
    });
    if (hostPos) hostBeat += (double) dt * hostBpm / 60.0;

    // Voices
    for (auto& b : outL) b.fill (0.0f);
    for (auto& b : outR) b.fill (0.0f);
    auto& now = busFlip ? busA : busB; auto& next = busFlip ? busB : busA; busFlip = ! busFlip;
    for (auto& b : next) b.fill (0.0f);
    groundL.fill (0.0f); groundR.fill (0.0f);
    Shared g = sharedForStart(); debrisL.fill (0.0f); debrisR.fill (0.0f); g.groundL = &groundL; g.groundR = &groundR; g.debrisL = &debrisL; g.debrisR = &debrisR; g.bpm = q[Q_On] > 0.5f && q[Q_Sync] < 0.5f ? q[Q_Tempo] : (float) hostBpm; g.glide = P (kVoice + V_Glide); g.outL = &outL; g.outR = &outR; g.bus = &now; g.busNext = &next;
    int n = 0; const Voice* newest = nullptr;
    for (auto& v : voices) if (v->isActive()) { v->render (g); ++n; if (! newest || v->serial > newest->serial) newest = v.get(); }
    activeVoices.store (n, std::memory_order_relaxed);

    // Effects can be modulated too; the most recent voice supplies the sources.
    if (newest)
    {
        ModulationMatrix::apply (gp, newest->src, gp + kFx, kFx, kFx + kNumFx, *g.dests, *g.defs);
        unsigned act = 0; for (int s = 0; s < kNumSlots; ++s) { const int from = (int) gp[kSlot + s * kSlotFields + S_Src]; if (from && std::fabs (newest->src[from] * gp[kSlot + s * kSlotFields + S_Amt]) > 0.02f) act |= 1u << s; }
        modActivity.store (act, std::memory_order_relaxed);
    }

    // Mixer
    bool solo = false; for (int e = 0; e < kNumEngines; ++e) solo |= gp[engineBase (e) + C_Solo] > 0.5f;
    Block mL {}, mR {}, dL {}, dR {}, rsL {}, rsR {}, dsL {}, dsR {};
    for (int e = 0; e < kNumEngines; ++e)
    {
        const float* c = gp + engineBase (e);
        const float tg = c[C_Mute] > 0.5f || (solo && c[C_Solo] < 0.5f) ? 0.0f : 1.0f, st = (tg - muteG[e]) / kTick;
        static constexpr int matIdx[kNumEngines] = { imp::Mat, spr::Mat, fric::Mat, reso::Mat, mem::Mat, mot::Mat };
        bodies[e].process (c[C_Body], c[C_BSize], c[matIdx[e]], outL[(size_t) e].data(), outR[(size_t) e].data(), kTick);
        const bool direct = c[C_Route] > 0.5f; auto& bL = direct ? dL : mL; auto& bR = direct ? dR : mR; float pk = 0;
        for (int i = 0; i < kTick; ++i)
        {
            const size_t k = (size_t) i;
            muteG[e] += st; const float l = outL[(size_t) e][k] * muteG[e], r = outR[(size_t) e][k] * muteG[e];
            bL[k] += l; bR[k] += r; rsL[k] += l * c[C_Rev]; rsR[k] += r * c[C_Rev]; dsL[k] += l * c[C_Dly]; dsR[k] += r * c[C_Dly];
            pk = std::max (pk, std::max (std::fabs (l), std::fabs (r)));
        }
        muteG[e] = tg;
        meter[e].store (std::max (pk, meter[e].load (std::memory_order_relaxed) * 0.985f), std::memory_order_relaxed);
    }

    // Structure: carries everything, bends with the strain of the newest fault
    const float* tc = gp + kTec; const float load = newest ? newest->getFault().stress : 0.62f;
    stressMeter.store (newest && tc[T_On] > 0.5f ? load : 0.0f, std::memory_order_relaxed); slipMeter.store (newest && tc[T_On] > 0.5f ? newest->getFault().slip : 0.0f, std::memory_order_relaxed);
    if (tc[T_On] > 0.5f)           // the ground owns the lowest octave; the engines stay out of its way
        for (size_t i = 0; i < kTick; ++i) { mL[i] = rumble[1].hp (rumble[0].hp (mL[i])); mR[i] = rumble[3].hp (rumble[2].hp (mR[i])); }
    for (size_t i = 0; i < kTick; ++i) { mL[i] += 0.35f * groundL[i] + debrisL[i]; mR[i] += 0.35f * groundR[i] + debrisR[i]; rsL[i] += 0.25f * debrisL[i]; rsR[i] += 0.25f * debrisR[i]; }
    structure.process (tc[T_Struct], tc[T_SSize], tc[T_SDecay], tc[T_STone], tc[T_On] > 0.5f ? (load - 0.62f) * 16.0f * tc[T_Strain] : 0.0f, mL.data(), mR.data(), kTick);
    for (size_t i = 0; i < kTick; ++i) { rsL[i] += 0.25f * tc[T_Struct] * mL[i]; rsR[i] += 0.25f * tc[T_Struct] * mR[i]; }

    // Effects
    const float* x = gp + kFx;
    if (x[X_SatOn] > 0.5f) sat.process (x, mL.data(), mR.data(), kTick);
    if (x[X_SpOn] > 0.5f) spectral.process (x, lastHz, mL.data(), mR.data(), kTick);
    if (x[X_TrOn] > 0.5f) transient.process (x, mL.data(), mR.data(), kTick);
    Block wL, wR;
    const auto loud = [] (const Block& a, const Block& b) { float m = 0; for (size_t i = 0; i < kTick; ++i) m = std::max (m, std::max (std::fabs (a[i]), std::fabs (b[i]))); return m > 1.0e-5f; };
    if (x[X_DlyOn] > 0.5f)
    {
        fxIdleDly = loud (dsL, dsR) ? 0 : fxIdleDly + 1;
        if (fxIdleDly < (int) (4.3f / dt) )      // sleeps when nothing has come back for longer than the longest delay
        {
            delay.process (x, g.bpm, lastHz, dsL.data(), dsR.data(), wL.data(), wR.data(), kTick);
            if (loud (wL, wR)) fxIdleDly = 0;
            for (size_t i = 0; i < kTick; ++i) { const float l = wL[i] * x[X_DlyMix], r = wR[i] * x[X_DlyMix]; mL[i] += l; mR[i] += r; rsL[i] += l * 0.2f; rsR[i] += r * 0.2f; }
        }
    }
    if (x[X_RevOn] > 0.5f)
    {
        fxIdleRev = loud (rsL, rsR) ? 0 : fxIdleRev + 1;
        if (fxIdleRev < (int) (0.5f / dt))
        {
            reverb.process (x, rsL.data(), rsR.data(), wL.data(), wR.data(), kTick);
            if (loud (wL, wR)) fxIdleRev = 0;
            for (size_t i = 0; i < kTick; ++i) { mL[i] += wL[i] * x[X_RevMix]; mR[i] += wR[i] * x[X_RevMix]; }
        }
    }
    for (size_t i = 0; i < kTick; ++i) { mL[i] += dL[i]; mR[i] += dR[i]; }
    if (x[X_SzOn] > 0.5f) spatial.process (x, mL.data(), mR.data(), kTick);

    for (size_t i = 0; i < kTick; ++i) { mL[i] += groundL[i]; mR[i] += groundR[i]; }
    weight.process (tc[T_Weight], tc[T_Density], mL.data(), mR.data(), kTick);
    const float vol = P (kMaster) <= -59.9f ? 0.0f : dbToGain (P (kMaster) + gp[kTec + T_Level]), st = (vol - master) / kTick;
    for (size_t i = 0; i < kTick; ++i) { master += st; mL[i] = dc[0].process (mL[i] * master); mR[i] = dc[1].process (mR[i] * master); }
    master = vol;
    limiter.process (mL.data(), mR.data(), kTick);
    limiterGain.store (limiter.gain(), std::memory_order_relaxed);
    for (int c = 0; c < 2; ++c) { float pk = 0; for (float v : c ? mR : mL) pk = std::max (pk, std::fabs (v)); outMeter[c].store (std::max (pk, outMeter[c].load (std::memory_order_relaxed) * 0.985f), std::memory_order_relaxed); }
    tickL = mL; tickR = mR;
}
} // namespace tecton
