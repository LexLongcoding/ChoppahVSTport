/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH VST3: the DSP side. One engine copy per instance (engine/chp_api.hpp), driven as the firmware's app.c
 * drives it: the parameters into its setters, MIDI notes onto its keys and pads, the host's transport onto its clock
 * (brk_sync: the firmware's own MIDI-clock follower), its 44.1 kHz render resampled to the host's rate. */
#pragma once
#include "DistrhoPlugin.hpp"
#include "Breaks.hpp"
#include "Params.hpp"
#include "Resampler.hpp"
#include "engine/chp_api.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <cstring>
#include <thread>
#include <vector>

START_NAMESPACE_DISTRHO

/* what the UI shows: copied out under a lock, any time */
struct ChoppahStatus {
    brk_status_t st{};
    bool engineOk = false;
    bool hasBreak = false;
    uint32_t breakId = 0;
    int factoryIndex = -1;
    char name[16]{}, category[24]{};
    float bpm = 0.0f;                  /* the break's own */
    int bars = 0;
    uint32_t len = 0, nslices = 0;
    uint32_t slices[BRK_MAX_SLICES + 1]{};
    uint8_t roles[BRK_MAX_SLICES]{};
    float tempo = 0.0f;                /* the engine's now */
    bool hostPlaying = false;
    uint32_t heldKeys = 0, heldPads = 0;   /* what MIDI and the UI hold */
    bool loading = false;
    char error[160]{};
};

class ChoppahPlugin : public Plugin {
public:
    ChoppahPlugin();
    ~ChoppahPlugin() override;

    /* the UI's side (its thread; direct access) */
    void uiStatus(ChoppahStatus &s);
    bool uiPeaks(uint32_t id, float (*peaks)[2]);      /* kOverview x {min, max}; false: not this break's */
    void uiMidi(uint8_t status, uint8_t d1, uint8_t d2);   /* as if it came in over MIDI, at the next block */
    void uiKey(int key, bool down);                        /* the editor's keyboard: key 0..15 a slice, 16..26 a pad */
    /* MIDI learn: the next CC that comes in moves parameter p (-1: stop learning) */
    void uiLearn(int p) { learnParam_.store(p); }
    int uiLearning() const { return learnParam_.load(); }
    int uiCcOf(uint32_t p) const;                           /* the CC that moves p, -1 none */
    int uiParamOfCc(int cc) const { return cc >= 0 && cc < 128 ? ccParam_[cc].load(std::memory_order_relaxed) : -1; }
    void uiForget(uint32_t p);                              /* p's CC let go */
    uint32_t uiLearnSeq() const { return learnSeq_.load(); }   /* moves on each change to the map */
    std::string midiMapString() const;                      /* "cc:symbol,..." (the "midimap" state) */
    float uiParamValue(uint32_t i) const { return i < chp::pCount ? pv(i) : 0.0f; }

protected:
    const char *getLabel() const override { return "CHOPPAH"; }
    const char *getDescription() const override
    {
        return "The CHOPPAH breakbeat instrument (M-VAVE FM-1 firmware) as a plugin: breaks cut into 16 slices on "
               "the white keys, 11 performance pads, a live generator and a six-slot FX chain.";
    }
    const char *getMaker() const override { return "CHOPPAH"; }
    const char *getHomePage() const override { return "https://choppah.app/"; }
    const char *getLicense() const override { return "MPL-2.0"; }
    uint32_t getVersion() const override { return d_version(0, 1, 4); }

    void initAudioPort(bool input, uint32_t index, AudioPort &port) override;
    void initParameter(uint32_t index, Parameter &parameter) override;
    void initState(uint32_t index, State &state) override;
    float getParameterValue(uint32_t index) const override;
    void setParameterValue(uint32_t index, float value) override;
    void setState(const char *key, const char *value) override;

    void activate() override;
    void run(const float **, float **outputs, uint32_t frames, const MidiEvent *midiEvents,
             uint32_t midiEventCount) override;
    void sampleRateChanged(double newSampleRate) override;

private:
    enum : uint32_t { D_MAIN = 1, D_FX = 2, D_PADS = 4, D_KEYS = 8, D_SLX = 16, D_OUT = 32, D_ALL = 63 };
    static uint32_t dirtyBit(uint32_t index);
    float pv(uint32_t i) const { return values_[i].load(std::memory_order_relaxed); }

    void setupRates();
    void applyMain();
    void applyFx();
    void applyPads();
    void applyKeys();
    void applySlx();
    void applyOut();
    void installBreaks(bool idle);
    void applyDirty();
    void handleMidi(uint8_t status, uint8_t d1, uint8_t d2);
    void releaseAll();
    void pressKey(int key, bool down, uint32_t vel16);
    void renderOut(float *l, float *r, uint32_t n);
    void renderEngine(float *l, float *r, uint32_t n);
    void loaderMain();
    void loadOnce();

    /* the engine */
    int copy_ = -1;
    const chp_api *E = nullptr;
    std::vector<int16_t> dubLine_;
    std::vector<uint32_t> padMem_;
    uint8_t lastType_[chp::kSlots]{};

    /* parameters */
    std::atomic<float> values_[chp::pCount];
    std::atomic<uint32_t> dirty_{D_ALL};

    /* breaks: the loader thread makes them, the audio thread swaps them in and hands back the ones let go */
    std::thread loader_;
    std::mutex loaderLock_;
    std::condition_variable loaderWake_;
    bool quit_ = false;
    std::string userPath_;                         /* (loaderLock_) */
    std::mutex loadOnceLock_;
    std::string loadedKey_, triedKey_;             /* (loadOnceLock_) */
    std::atomic<int> midiBreak_{-1};               /* a break picked by MIDI note (24..35), -1 none */
    std::atomic<chp::BreakData *> ready_{nullptr};
    static constexpr int kTrash = 32;
    chp::BreakData *trash_[kTrash]{};
    std::atomic<uint32_t> trashW_{0}, trashR_{0};
    static constexpr int kLive = 8;
    chp::BreakData *live_[kLive]{};
    uint32_t liveAt_[kLive]{};
    chp::BreakData *want_ = nullptr;               /* the break asked for last (audio thread) */
    std::atomic<chp::BreakData *> uiCur_{nullptr};
    mutable std::mutex uiLock_;                    /* the UI reading uiCur_, the loader deleting */
    std::string error_;                            /* (uiLock_) */
    std::atomic<bool> loading_{false};
    std::mutex engineLock_;                        /* run() holds it; the loader, only while run() isn't called */
    std::atomic<int64_t> lastRunMs_{0};

    /* UI -> DSP events */
    static constexpr int kQueue = 256;
    uint32_t queue_[kQueue]{};
    std::atomic<uint32_t> qW_{0}, qR_{0};

    /* playing */
    bool enginePlaying_ = false;
    float tempo_ = 0.0f;
    float brkLevel_ = 1.0f;
    uint32_t heldKeys_ = 0, heldPads_ = 0;
    std::atomic<uint32_t> uiHeldKeys_{0}, uiHeldPads_{0};
    int lastCC1_ = -1;
    int8_t noteKey_[128];
    std::atomic<int16_t> ccParam_[128];            /* MIDI learn: the parameter each CC moves, -1 none */
    std::atomic<int> learnParam_{-1};
    std::atomic<uint32_t> learnSeq_{0};
    void setMidiMap(const char *s);
    void applyCc(uint32_t p, uint8_t value);                          /* the key each held note pressed (-1 none): its note-off lets that go */
    bool hostPlaying_ = false;
    std::atomic<bool> uiHostPlaying_{false};
    bool syncOn_ = false;
    double syncQ0_ = 0.0;                          /* the host's position at the block's start, quarter notes */
    uint32_t syncDone_ = 0;                        /* engine frames rendered since */
    int64_t lastTick_ = -1;                        /* the last 24-PPQN tick given to brk_sync */

    /* rates */
    bool resample_ = false;
    chp::Resampler rs_;
    std::vector<float> eL_, eR_;                   /* the engine's output before the resampler */
    std::vector<float> mono_, echo_, verb_, fxL_, fxR_;
    uint32_t maxEngine_ = 0;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChoppahPlugin)
};

END_NAMESPACE_DISTRHO
