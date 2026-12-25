#pragma once
// The complete instrument without any framework. It knows nothing about JUCE, files or windows.
#include <memory>
#include "../Effects/Effects.h"
#include "../Sequencer/StepSequencer.h"
#include "Voice.h"

namespace tecton
{
constexpr int kMaxVoices = 16;

/** Single-producer single-consumer queue: MIDI-controlled parameter changes travel from audio to message thread. */
template <class T, int N> class SpscQueue
{
public:
    bool push (const T& v) noexcept { const int h = head.load (std::memory_order_relaxed), n = (h + 1) % N; if (n == tail.load (std::memory_order_acquire)) return false; buf[(size_t) h] = v; head.store (n, std::memory_order_release); return true; }
    bool pop (T& v) noexcept { const int t = tail.load (std::memory_order_relaxed); if (t == head.load (std::memory_order_acquire)) return false; v = buf[(size_t) t]; tail.store ((t + 1) % N, std::memory_order_release); return true; }
private: std::array<T, N> buf {}; std::atomic<int> head { 0 }, tail { 0 };
};

class TectonEngine
{
public:
    TectonEngine();
    void prepare (double sampleRate);           // allocates; not for the audio thread
    void reset() noexcept;                       // audio thread
    void requestReset() noexcept { resetFlag.store (true); }

    // --- parameters (any thread) ---
    void setParam (int i, float v) noexcept { params[(size_t) i].store (paramTable()[(size_t) i].legal (v), std::memory_order_relaxed); }
    float getParam (int i) const noexcept { return params[(size_t) i].load (std::memory_order_relaxed); }
    PatternData pattern;

    // --- audio thread ---
    void setTransport (double bpm, bool playing, double beat, bool hostHasPosition) noexcept;
    void handleMidi (uint8_t status, uint8_t d1, uint8_t d2) noexcept;
    void process (float* L, float* R, int n) noexcept;

    // --- MIDI learn and mapping (any thread) ---
    std::array<std::atomic<int>, 128> ccMap;    // controller -> parameter, -1 = free
    std::atomic<int> learnTarget { -1 };
    void setDefaultCcMap() noexcept;
    struct Change { int param; float value; };
    SpscQueue<Change, 512> changes;

    // --- displays ---
    std::atomic<float> meter[kNumEngines] {}, outMeter[2] {}, limiterGain { 1 };
    std::atomic<int> activeVoices { 0 };
    std::atomic<unsigned> modActivity { 0 };
    std::atomic<float> stressMeter { 0 }, slipMeter { 0 };
    StepSequencer sequencer;
    const Voice& voice (int i) const noexcept { return *voices[(size_t) i]; }

    void allNotesOff (bool hard) noexcept;
    int latencySamples() const noexcept { return limiter.latency(); }

private:
    void renderTick() noexcept;
    void noteOn (int ch, int note, float vel) noexcept;
    void noteOff (int ch, int note) noexcept;
    void startNote (const NoteStart&) noexcept;
    Voice* allocate (int note) noexcept;
    void releaseVoice (Voice&) noexcept;
    void controller (int ch, int cc, float v) noexcept;
    bool mpe() const noexcept { return gp[kVoice + V_Mpe] > 0.5f; }
    void applyChannel (Voice&) noexcept;
    void snapshot() noexcept;
    Shared sharedForStart() noexcept;
    float P (int i) const noexcept { return gp[i]; }

    std::array<std::atomic<float>, kNumParams> params;
    alignas (32) float gp[kNumParams] {};
    std::vector<std::unique_ptr<Voice>> voices;
    std::array<Block, kNumEngines> outL, outR, busA, busB; bool busFlip = false;
    GiantStructure structure; MasterWeight weight; Block groundL {}, groundR {}, debrisL {}, debrisR {};
    OnePole rumble[4];
    BodyResonator bodies[kNumEngines]; ResonanceReverb reverb; MetallicDelay delay; Saturation sat; SpectralShaper spectral; TransientDesigner transient; Spatializer spatial; Limiter limiter; DcBlock dc[2];
    float muteG[kNumEngines] {}, master = 1;
    Block tickL {}, tickR {}; int avail = 0;
    float sr = 48000; double hostBpm = 120, hostBeat = 0; bool hostPlaying = false, hostPos = false;
    uint32_t counter = 0; float lastHz = 261.6f, lastNote = -1; int seqRoot = 60; Lfo freeLfo[2];
    struct Held { int8_t note; int8_t ch; float vel; }; std::array<Held, 64> stack {}; int stackN = 0;
    float chBend[16] {}, chPress[16] {}, chTimb[16] {}; int rpn[16] {}; bool lastHold = false;
    int fxIdleRev = 0, fxIdleDly = 0; std::atomic<bool> resetFlag { false };
};
} // namespace tecton
