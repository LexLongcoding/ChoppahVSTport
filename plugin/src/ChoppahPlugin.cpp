/* SPDX-License-Identifier: MPL-2.0 */
#include "ChoppahPlugin.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>
#include <chrono>

START_NAMESPACE_DISTRHO

using namespace chp;

static constexpr uint32_t kDubLine = 30720u;      /* app.c CH_DUB_LEN: the dub delay's line */
static constexpr uint32_t kBlock = 256u;          /* app.h APP_BLOCK: the engine renders at most this at once */

static int64_t nowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

/* MIDI notes: only the keyboard's 27 keys, by layout (Params noteOfKey: the FM-1's keyboard, or the firmware's
 * chromatic MIDI_SLICE0 / MIDI_PAD0); nothing else plays */

ChoppahPlugin::ChoppahPlugin() : Plugin(pCount, 0, 2)
{
    for (uint32_t i = 0; i < pCount; i++)
        values_[i].store(param(i).def, std::memory_order_relaxed);
    std::memset(noteKey_, -1, sizeof noteKey_);
    for (auto &c : ccParam_)
        c.store(-1, std::memory_order_relaxed);

    Library::get().load(findLibraryDir(getBundlePath()));

    copy_ = chp_engine_acquire();
    E = chp_engine_api(copy_);
    if (E) {
        dubLine_.assign(kDubLine, 0);
        padMem_.assign(BRK_FX_POOL_ST * BRK_PAD_ST_BYTES / 4u, 0u);
        E->p_brk_init();
        E->p_brk_fx_init();
        E->p_brk_fx_delay_buffer(dubLine_.data(), kDubLine);
        E->p_brk_fx_pad_buffer(padMem_.data());
        E->p_brk_seed(std::random_device{}());
        for (uint32_t k = 0; k < kSlots; k++) {
            brk_mbc_t m;
            brk_fxx_t x;
            E->p_brk_mbc_defaults(&m);
            E->p_brk_fx_set_mbc(k, &m);
            E->p_brk_fxx_defaults(&x, FXT_EMPTY);
            E->p_brk_fx_set_fxx(k, &x);
        }
        E->p_brk_tempo(160.0f);
        E->p_brk_fx_tempo(160.0f);
        tempo_ = 160.0f;
    }
    setupRates();
    loader_ = std::thread([this] { loaderMain(); });
}

ChoppahPlugin::~ChoppahPlugin()
{
    {
        std::lock_guard<std::mutex> g(loaderLock_);
        quit_ = true;
    }
    loaderWake_.notify_all();
    if (loader_.joinable())
        loader_.join();
    if (E)
        E->p_brk_set_break(nullptr);
    delete ready_.exchange(nullptr);
    for (auto *&d : live_) {
        delete d;
        d = nullptr;
    }
    while (trashR_ != trashW_)
        delete trash_[trashR_++ % kTrash];
    chp_engine_release(copy_);
}

/* ------------------------------------------------------------------------------------------------- description --- */
void ChoppahPlugin::initAudioPort(bool input, uint32_t index, AudioPort &port)
{
    port.groupId = kPortGroupStereo;
    Plugin::initAudioPort(input, index, port);
}

void ChoppahPlugin::initParameter(uint32_t index, Parameter &p)
{
    const ParamInfo &pi = param(index);
    p.name = pi.name;
    p.shortName = pi.shortName;
    p.symbol = pi.symbol;
    p.unit = pi.unit;
    p.ranges.min = pi.min;
    p.ranges.max = pi.max;
    p.ranges.def = pi.def;
    p.hints = kParameterIsAutomatable;
    if (pi.kind == K_INT || pi.kind == K_CHOICE)
        p.hints |= kParameterIsInteger;
    if (pi.kind == K_BOOL)
        p.hints |= kParameterIsBoolean | kParameterIsInteger;
    if (pi.kind == K_CHOICE) {
        int n = (int)pi.max + 1;
        auto *v = new ParameterEnumerationValue[n];
        for (int i = 0; i < n; i++) {
            v[i].value = (float)i;
            v[i].label = pi.choices[i];
        }
        p.enumValues.count = (uint8_t)n;
        p.enumValues.restrictedMode = true;
        p.enumValues.values = v;
    }
    if (index == pBreak) {                     /* the library's breaks by name, then the user's WAV */
        const Library &lib = Library::get();
        int n = lib.count() + 1;
        p.ranges.max = (float)std::max(1, n - 1);
        auto *v = new ParameterEnumerationValue[n];
        for (int i = 0; i < lib.count(); i++) {
            v[i].value = (float)i;
            v[i].label = lib.entries()[i].name.c_str();
        }
        v[n - 1].value = (float)(n - 1);
        v[n - 1].label = "USER WAV";
        p.enumValues.count = (uint8_t)n;
        p.enumValues.restrictedMode = true;
        p.enumValues.values = v;
    }
}

void ChoppahPlugin::initState(uint32_t index, State &state)
{
    if (index == 1) {                          /* MIDI learn's map, by parameter symbol (stable across versions) */
        state.key = "midimap";
        state.label = "MIDI Learn";
        state.defaultValue = "";
        state.hints = 0;
        return;
    }
    state.key = "userwav";
    state.label = "User WAV";
    state.defaultValue = "";
    state.hints = kStateIsFilenamePath;
}

/* ---------------------------------------------------------------------------------------------------- MIDI learn --- */
std::string ChoppahPlugin::midiMapString() const
{
    std::string out;
    for (int cc = 0; cc < 128; cc++) {
        const int p = ccParam_[cc].load(std::memory_order_relaxed);
        if (p < 0 || p >= (int)pCount)
            continue;
        if (!out.empty())
            out += ",";
        out += std::to_string(cc) + ":" + param((uint32_t)p).symbol;
    }
    return out;
}

void ChoppahPlugin::setMidiMap(const char *s)
{
    int16_t map[128];
    for (auto &m : map)
        m = -1;
    std::string str = s ? s : "";
    size_t i = 0;
    while (i < str.size()) {
        size_t e = str.find(',', i);
        if (e == std::string::npos)
            e = str.size();
        const std::string item = str.substr(i, e - i);
        const size_t c = item.find(':');
        if (c != std::string::npos) {
            const int cc = std::atoi(item.substr(0, c).c_str());
            const std::string sym = item.substr(c + 1);
            for (uint32_t p = 0; p < pCount; p++)
                if (sym == param(p).symbol && cc >= 0 && cc < 120) {
                    map[cc] = (int16_t)p;
                    break;
                }
        }
        i = e + 1;
    }
    for (int cc = 0; cc < 128; cc++)
        ccParam_[cc].store(map[cc], std::memory_order_relaxed);
}

int ChoppahPlugin::uiCcOf(uint32_t p) const
{
    for (int cc = 0; cc < 128; cc++)
        if (ccParam_[cc].load(std::memory_order_relaxed) == (int)p)
            return cc;
    return -1;
}

void ChoppahPlugin::uiForget(uint32_t p)
{
    for (auto &c : ccParam_)
        if (c.load(std::memory_order_relaxed) == (int)p)
            c.store(-1, std::memory_order_relaxed);
    learnSeq_.fetch_add(1);
}

/* a learnt CC's value onto its parameter's range (the audio thread), and the host told */
void ChoppahPlugin::applyCc(uint32_t p, uint8_t value)
{
    const ParamInfo &pi = param(p);
    float mx = pi.max;
    if (p == pBreak)
        mx = (float)Library::get().count();    /* (the breaks, then USER WAV) */
    const float v = pi.min + (mx - pi.min) * (float)value / 127.0f;
    setParameterValue(p, p == pBreak ? std::round(v) : v);
    requestParameterValueChange(p, pv(p));
}

float ChoppahPlugin::getParameterValue(uint32_t index) const { return index < pCount ? pv(index) : 0.0f; }

uint32_t ChoppahPlugin::dirtyBit(uint32_t i)
{
    if (i == pOutput) return D_OUT;
    if (i == pTempo || i == pTempoSrc || i == pPlayMode || i == pBreak || i == pUserBars || i == pVelocity ||
        i == pKeyLayout || i == pOctave || i == pFreePlay)
        return 0;
    if (i == pFxWet || i == pDj || (i >= pSlot0 && i < pFltTarget) || i == pFltTarget || i == pFltRes ||
        i == pFltSpeed || i == pDubDiv || i == pDubFb || i == pDubTone || i == pDubMix)
        return D_FX;
    if (i >= pRollDiv1 && i < pKey0) return D_PADS;
    if (i >= pKey0 && i < pSlx0) return D_KEYS;
    if (i >= pSlx0 && i < pCount) return D_SLX;
    return D_MAIN;
}

void ChoppahPlugin::setParameterValue(uint32_t index, float value)
{
    if (index >= pCount)
        return;
    float v = index == pBreak ? std::round(value) : clampParam(index, value);
    float old = values_[index].exchange(v, std::memory_order_relaxed);
    if (old == v)
        return;
    dirty_.fetch_or(dirtyBit(index), std::memory_order_relaxed);
    if (index == pBreak || index == pUserBars) {
        if (index == pBreak)
            midiBreak_.store(-1);              /* (the knob wins again over a break picked by MIDI note) */
        loaderWake_.notify_one();
    }
}

void ChoppahPlugin::setState(const char *key, const char *value)
{
    if (std::strcmp(key, "midimap") == 0) {
        setMidiMap(value);
        return;
    }
    if (std::strcmp(key, "userwav") != 0)
        return;
    {
        std::lock_guard<std::mutex> g(loaderLock_);
        userPath_ = value ? value : "";
    }
    loaderWake_.notify_one();
}

/* ------------------------------------------------------------------------------------------- the loader thread --- */
void ChoppahPlugin::loaderMain()
{
    for (;;) {
        {
            std::unique_lock<std::mutex> g(loaderLock_);
            loaderWake_.wait_for(g, std::chrono::milliseconds(15));
            if (quit_)
                return;
        }
        /* the breaks the audio thread let go */
        {
            std::lock_guard<std::mutex> g(uiLock_);
            while (trashR_.load(std::memory_order_acquire) != trashW_.load(std::memory_order_acquire)) {
                uint32_t r = trashR_.load(std::memory_order_relaxed);
                delete trash_[r % kTrash];
                trash_[r % kTrash] = nullptr;
                trashR_.store(r + 1, std::memory_order_release);
            }
        }
        loadOnce();
        /* a host that has stopped calling run (many do while the transport is stopped): the settings and the new
         * break go into the engine from here, so the editor's changes still take, and show, at once */
        if (E && nowMs() - lastRunMs_.load(std::memory_order_relaxed) > 150) {
            std::lock_guard<std::mutex> own(engineLock_);
            if (nowMs() - lastRunMs_.load(std::memory_order_relaxed) > 150) {
                applyDirty();
                installBreaks(true);
            }
        }
    }
}

/* the break the parameters (or a MIDI note) ask for, if it isn't the one loaded: made, and left in ready_ for the
 * audio thread. The loader thread's, and activate()'s (so a render straight after a project loads has its break) */
void ChoppahPlugin::loadOnce()
{
    if (!E)
        return;
    std::lock_guard<std::mutex> once(loadOnceLock_);
    std::string path;
    {
        std::lock_guard<std::mutex> g(loaderLock_);
        path = userPath_;
    }
    const int count = Library::get().count();
    int idx = midiBreak_.load();
    if (idx < 0)
        idx = (int)std::lround(pv(pBreak));
    const bool user = idx >= count;
    const int bars = (int)pv(pUserBars);
    std::string key = user ? (path.empty() ? std::string() : "U:" + path + ":" + std::to_string(bars))
                           : "F:" + std::to_string(idx);
    if (key.empty() || key == loadedKey_ || key == triedKey_)
        return;
    loading_ = true;
    std::string err;
    std::unique_ptr<BreakData> d = user ? loadUserWav(path, bars, &err) : loadFactory(idx, &err);
    triedKey_ = key;                           /* (a failed load isn't retried until something changes) */
    if (!d) {
        std::lock_guard<std::mutex> g(uiLock_);
        error_ = err;
        loading_ = false;
        return;
    }
    E->p_roles_hear(&d->b, d->roles);          /* the Slice Map, heard from the audio (pure: no engine state) */
    {
        std::lock_guard<std::mutex> g(uiLock_);
        error_.clear();
    }
    loadedKey_ = key;
    delete ready_.exchange(d.release());       /* (one the audio thread never took: never played) */
    loading_ = false;
}

/* the audio thread: a break ready from the loader goes in (at the next step while playing), the ones let go are
 * handed back two renders after the engine stopped reading them (brk.h brk_renders) */
void ChoppahPlugin::installBreaks(bool idle)
{
    if (BreakData *d = ready_.exchange(nullptr)) {
        int slot = -1;
        for (int i = 0; i < kLive; i++)
            if (!live_[i]) {
                slot = i;
                break;
            }
        if (slot < 0) {                        /* (every place taken: back for the next block, unless a newer one came) */
            BreakData *none = nullptr;
            if (!ready_.compare_exchange_strong(none, d))
                delete d;
        } else {
            live_[slot] = d;
            liveAt_[slot] = 0;
            E->p_brk_roles(d->roles, d->b.nslices);
            if (enginePlaying_ && !idle)
                E->p_brk_swap_break(&d->b);
            else
                E->p_brk_set_break(&d->b);
            want_ = d;
            uiCur_.store(d);
        }
    }
    const brk_break_t *now = E->p_brk_get_break();
    const uint32_t renders = E->p_brk_renders();
    for (int i = 0; i < kLive; i++) {
        BreakData *d = live_[i];
        if (!d || d == want_)
            continue;
        if (now == &d->b) {
            liveAt_[i] = 0;
            continue;
        }
        if (!liveAt_[i] && !idle)
            liveAt_[i] = renders + 2u;
        else if (idle || (int32_t)(renders - liveAt_[i]) >= 0) {   /* (idle: nothing renders, nothing reads it) */
            uint32_t w = trashW_.load(std::memory_order_relaxed);
            if (w - trashR_.load(std::memory_order_acquire) < (uint32_t)kTrash) {
                trash_[w % kTrash] = d;
                trashW_.store(w + 1, std::memory_order_release);
                live_[i] = nullptr;
            }
        }
    }
}

/* ------------------------------------------------------------------------------- parameters into the engine --- */
void ChoppahPlugin::applyMain()
{
    E->p_brk_pitch(pv(pPitch));
    E->p_brk_pitch_mode(pv(pPitchMode) >= 0.5f, pv(pGrain));
    E->p_brk_swing(pv(pSwing) * 0.01f);
    E->p_brk_gate(pv(pGate) * 0.01f);
    E->p_brk_snap(SNAP_SLICES[(int)pv(pSnap)]);
    brk_gen_t g;
    g.complexity = pv(pComplexity) * 0.01f;
    g.anchor = pv(pAnchor) * 0.01f;
    g.roll = pv(pRoll) * 0.01f;
    g.fill = pv(pFill) * 0.01f;
    g.phrase_bars = PHRASE_BARS[(int)pv(pPhrase)];
    E->p_brk_gen(&g);
}

static void slotFromParams(const std::atomic<float> *v, int s, brk_fxslot_t *o)
{
    std::memset(o, 0, sizeof *o);
    o->type = (uint8_t)v[slotParam(s, SL_TYPE)].load(std::memory_order_relaxed);
    o->on = v[slotParam(s, SL_ON)].load(std::memory_order_relaxed) >= 0.5f && o->type != FXT_EMPTY;
    for (int j = 0; j < 3; j++)
        o->p[j] = v[slotParam(s, SL_P1 + j)].load(std::memory_order_relaxed) * 0.01f;
    o->mix = v[slotParam(s, SL_MIX)].load(std::memory_order_relaxed) * 0.01f;
}

void ChoppahPlugin::applyFx()
{
    brk_fx_t fx;
    brk_fxslot_t slot[kSlots];
    E->p_brk_fx_defaults(&fx);
    for (int s = 0; s < kSlots; s++) {
        slotFromParams(values_, s, &slot[s]);
        if (slot[s].type != lastType_[s]) {    /* a new effect in the slot: its MORE page as it starts (fxx) */
            brk_fxx_t x;
            E->p_brk_fxx_defaults(&x, slot[s].type);
            E->p_brk_fx_set_fxx((uint32_t)s, &x);
            lastType_[s] = slot[s].type;
        }
    }
    for (uint32_t s = 0; s < BRK_FX_SAVED; s++)
        fx.slot[s] = slot[s];
    fx.wet = pv(pFxWet) * 0.01f;
    fx.dj = pv(pDj) * 0.01f;
    fx.flt_target = pv(pFltTarget) * 0.01f;
    fx.flt_res = pv(pFltRes) * 0.01f;
    fx.flt_speed = pv(pFltSpeed) * 0.01f;
    fx.dub_div = (uint8_t)pv(pDubDiv);
    fx.dub_fb = pv(pDubFb) * 0.01f;
    fx.dub_tone = pv(pDubTone) * 0.01f;
    fx.dub_mix = pv(pDubMix) * 0.01f;
    E->p_brk_fx_set(&fx);
    for (uint32_t s = BRK_FX_SAVED; s < kSlots; s++)
        E->p_brk_fx_set_ext(s, &slot[s]);

    /* the DUB delay's two instances, as app.c dub_slot_from_legacy() makes them from a DELAY slot's settings and the
     * DUB pad's (the CLASSIC DUB preset, the slot's or the pad's time, feedback, tone and mix on it) */
    for (int s = 0; s < kSlots; s++)
        if (slot[s].type == FXT_DELAY) {
            brk_dub_params_t p;
            brk_fxx_t x;
            E->p_brk_fx_dub_preset(0u, &p);
            E->p_brk_fxx_defaults(&x, FXT_DELAY);
            p.drive = 0.0f;
            p.input = p.output = 0.5f;
            p.feedback_pan = 0.5f;
            p.division = (uint8_t)(std::min(1.0f, std::max(0.0f, slot[s].p[0])) * (float)(BRK_DLY_DIVS - 1u) + 0.5f);
            p.feedback = std::sqrt(std::min(1.0f, std::max(0.0f, slot[s].p[1])) * 0.95f);
            p.tone = slot[s].p[2];
            p.mix = slot[s].mix;
            p.width = x.x[0];
            p.cutoff = std::min(1.0f, std::max(0.0f, (x.x[1] * 5.644f - 1.0f) / 7.6439f));
            p.filter_mode = x.x[1] > 0.005f ? 2u : 0u;
            p.duck = x.x[2];
            p.mod_rate = x.x[FXX_RATE];
            p.mod_depth = x.x[FXX_DEPTH] > 0.5f ? 2.0f * (x.x[FXX_DEPTH] - 0.5f) : 0.0f;
            if (p.feedback > 0.95f)
                p.safe = 0u;
            E->p_brk_fx_set_dub(BRK_DUB_CHAIN, &p);
            break;
        }
    {
        static const uint8_t PAD_DIV[BRK_DUB_DIVS] = {1u, 2u, 3u, 4u};
        brk_dub_params_t p;
        E->p_brk_fx_dub_preset(0u, &p);
        p.drive = 0.0f;
        p.width = 1.0f;
        p.input = p.output = 0.5f;
        p.mod_rate = p.mod_depth = 0.0f;
        p.feedback_pan = 0.5f;
        p.filter_mode = 0u;
        p.duck = 0.0f;
        p.division = PAD_DIV[fx.dub_div < BRK_DUB_DIVS ? fx.dub_div : 0u];
        p.feedback = std::sqrt(fx.dub_fb);
        p.tone = fx.dub_tone;
        p.mix = fx.dub_mix;
        if (p.feedback > 0.95f)
            p.safe = 0u;
        E->p_brk_fx_set_dub(BRK_DUB_PAD, &p);
    }
}

void ChoppahPlugin::applyPads()
{
    brk_padset_t p;
    E->p_brk_padset_defaults(&p);
    p.roll_div[0] = (uint8_t)pv(pRollDiv1);
    p.roll_div[1] = (uint8_t)pv(pRollDiv2);
    p.roll_div[2] = (uint8_t)pv(pRollDiv3);
    p.roll_level = (uint8_t)pv(pRollLevel);
    p.roll_decay = pv(pRollDecay) * 0.01f;
    p.roll_pitch = pv(pRollPitch);
    p.rev_speed = pv(pRevSpeed);
    p.half_speed = pv(pHalfSpeed);
    p.dbl_mode = (uint8_t)pv(pDblMode);
    p.dbl_rate = (uint8_t)pv(pDblRate);
    p.dbl_pitch = pv(pDblPitch);
    p.stop_mode = (uint8_t)pv(pStopMode);
    p.stop_beats = pv(pStopBeats);
    p.spin_steps = pv(pSpinSteps);
    p.gate_div = (uint8_t)pv(pGateDiv);
    p.gate_len = pv(pGateLen) * 0.01f;
    p.rnd_amount = pv(pRndAmount) * 0.01f;
    p.rnd_pitch = pv(pRndPitch);
    E->p_brk_padset(&p);
    E->p_brk_half_mode(pv(pHalfMode) >= 0.5f);
    E->p_brk_half_pitch((int)pv(pHalfPitch));
    /* app.c glt_word() and rnd_word() */
    E->p_brk_glitch((uint32_t)pv(pGltGrid) % BRK_GLT_GRIDS | (uint32_t)pv(pGltBars) << 8 |
                    (uint32_t)pv(pGltAmount) << 16 | (uint32_t)std::max(1.0f, pv(pGltVar)) << 24);
    E->p_brk_random((uint32_t)pv(pRndMode) % BRK_RND_MODES | (uint32_t)pv(pRndRange) << 8 |
                    (uint32_t)pv(pRndTwist) << 16);
}

void ChoppahPlugin::applyKeys()
{
    for (int k = 0; k < kKeys; k++) {
        brk_keyset_t ks;
        ks.len = KEY_LEN_ORDER[(int)pv(keyParam(k, KY_LEN)) % 10];
        ks.pitch = (int8_t)pv(keyParam(k, KY_PITCH));
        ks.start = (uint8_t)pv(keyParam(k, KY_START));
        ks.mode = (uint8_t)pv(keyParam(k, KY_MODE));
        E->p_brk_keyset((uint32_t)k, &ks);
    }
}

void ChoppahPlugin::applySlx()
{
    for (int k = 0; k < kKeys; k++) {
        brk_slicefx_t f;
        f.type = (uint8_t)pv(slxParam(k, SX_TYPE));
        f.amount = (uint8_t)pv(slxParam(k, SX_AMOUNT));
        f.tone = (uint8_t)pv(slxParam(k, SX_TONE));
        f.level = (uint8_t)pv(slxParam(k, SX_LEVEL));
        E->p_brk_slicefx((uint32_t)k, &f);
    }
}

void ChoppahPlugin::applyOut()
{
    /* ROUTE as the firmware's defaults (mixer.c route_push with settings_defaults: every source in at slot 1, all
     * through, the DJ filter on the break and its fills), the output level its OUT stage (0..4: up to +12 dB) */
    static const uint8_t at[BRK_SRC] = {0, 0, 0, 0};
    static const float wet[BRK_SRC] = {1.0f, 1.0f, 1.0f, 1.0f};
    E->p_brk_fx_route(at, wet, 3u, 1.0f, std::pow(10.0f, pv(pOutput) / 20.0f));
}

/* ------------------------------------------------------------------------------------------------------ MIDI --- */
void ChoppahPlugin::pressKey(int key, bool down, uint32_t vel16)
{
    if (key < 16) {                            /* a white key: its slice */
        if (down) {
            E->p_brk_key_vel(key, 1, vel16 < 1u ? 1u : vel16);
            heldKeys_ |= 1u << key;
        } else if (heldKeys_ >> key & 1u) {
            E->p_brk_key_vel(key, 0, 16u);
            heldKeys_ &= ~(1u << key);
        }
    } else if (key < 16 + (int)BRK_NPADS) {    /* a black key: its pad */
        const int p = key - 16;
        if (down && !(heldPads_ >> p & 1u)) {
            E->p_brk_pad(p, 1);
            heldPads_ |= 1u << p;
        } else if (!down && heldPads_ >> p & 1u) {
            E->p_brk_pad(p, 0);
            heldPads_ &= ~(1u << p);
        }
    }
}

void ChoppahPlugin::handleMidi(uint8_t status, uint8_t d1, uint8_t d2)
{
    const uint8_t type = status & 0xF0u;
    if (type == 0x90u || type == 0x80u) {
        const bool on = type == 0x90u && d2;
        d1 &= 0x7Fu;
        if (!on) {                             /* a note-off lets go of what its note-on pressed */
            if (noteKey_[d1] >= 0) {
                pressKey(noteKey_[d1], false, 16u);
                noteKey_[d1] = -1;
            }
            return;
        }
        int key = -1;
        const int layout = (int)pv(pKeyLayout);
        if (layout == LAYOUT_CHROMATIC) {      /* the firmware's MIDI notes: C3..D#4 slices, E4..D5 pads */
            if (d1 >= 48u && d1 < 64u)
                key = d1 - 48;
            else if (d1 >= 64u && d1 < 64u + BRK_NPADS)
                key = 16 + d1 - 64;
        } else {                               /* the FM-1's keyboard: white keys slices, black keys pads */
            const int rel = (int)d1 - (kFm1LowestNote + 12 * (int)pv(pOctave));
            if (rel >= 0 && rel < 27)
                key = FM1_KEY_OF_SEMITONE[rel];
        }
        if (key >= 0) {
            const uint32_t vel = pv(pVelocity) >= 0.5f ? (d2 * 16u + 126u) / 127u : 16u;   /* (app.c's) */
            if (noteKey_[d1] >= 0 && noteKey_[d1] != key)
                pressKey(noteKey_[d1], false, 16u);
            noteKey_[d1] = (int8_t)key;
            pressKey(key, true, vel);
        }                                      /* (a note off the keyboard does nothing) */
    } else if (type == 0xB0u) {
        d1 &= 0x7Fu;
        const int learn = learnParam_.load(std::memory_order_relaxed);
        if (learn >= 0 && d1 < 120u) {         /* MIDI learn: this CC is the parameter's now (and only this one) */
            for (auto &c : ccParam_)
                if (c.load(std::memory_order_relaxed) == learn)
                    c.store(-1, std::memory_order_relaxed);
            ccParam_[d1].store((int16_t)learn, std::memory_order_relaxed);
            learnParam_.store(-1);
            learnSeq_.fetch_add(1);
        }
        const int mapped = d1 < 120u ? ccParam_[d1].load(std::memory_order_relaxed) : -1;
        if (mapped >= 0 && mapped < (int)pCount) {
            applyCc((uint32_t)mapped, d2);
            if (d1 == 1u)
                lastCC1_ = d2;
            return;
        }
        if (d1 == 1u) {                        /* the mod wheel: the record under TAPE STOP's SCRATCH (ALGORITHM) */
            if (lastCC1_ >= 0 && d2 != lastCC1_)
                E->p_brk_jog((int32_t)d2 - lastCC1_);
            lastCC1_ = d2;
        } else if (d1 == 120u || d1 == 123u)
            releaseAll();
    }
}

void ChoppahPlugin::releaseAll()
{
    for (int s = 0; s < 16; s++)
        if (heldKeys_ >> s & 1u)
            E->p_brk_key_vel(s, 0, 16u);
    for (int p = 0; p < (int)BRK_NPADS; p++)
        if (heldPads_ >> p & 1u)
            E->p_brk_pad(p, 0);
    heldKeys_ = heldPads_ = 0u;
    std::memset(noteKey_, -1, sizeof noteKey_);
}

void ChoppahPlugin::uiKey(int key, bool down)
{
    uint32_t w = qW_.load(std::memory_order_relaxed);
    if (key < 0 || key > 26 || w - qR_.load(std::memory_order_acquire) >= (uint32_t)kQueue)
        return;
    queue_[w % kQueue] = 0x80000000u | (down ? 0x100u : 0u) | (uint32_t)key;
    qW_.store(w + 1, std::memory_order_release);
}

void ChoppahPlugin::uiMidi(uint8_t status, uint8_t d1, uint8_t d2)
{
    uint32_t w = qW_.load(std::memory_order_relaxed);
    if (w - qR_.load(std::memory_order_acquire) >= (uint32_t)kQueue)
        return;
    queue_[w % kQueue] = (uint32_t)status | (uint32_t)d1 << 8 | (uint32_t)d2 << 16;
    qW_.store(w + 1, std::memory_order_release);
}

/* ---------------------------------------------------------------------------------------------------- render --- */
void ChoppahPlugin::sampleRateChanged(double) { setupRates(); }
void ChoppahPlugin::activate()
{
    std::lock_guard<std::mutex> own(engineLock_);   /* (the loader may be serving an idle engine) */
    setupRates();
    if (E) {                                   /* (not running: the audio thread's work is ours here) */
        loadOnce();
        installBreaks(true);
    }
}

/* the parameters changed since last time, into the engine */
void ChoppahPlugin::applyDirty()
{
    const uint32_t d = dirty_.exchange(0u, std::memory_order_relaxed);
    if (d & D_MAIN) applyMain();
    if (d & D_FX) applyFx();
    if (d & D_PADS) applyPads();
    if (d & D_KEYS) applyKeys();
    if (d & D_SLX) applySlx();
    if (d & D_OUT) applyOut();
}

void ChoppahPlugin::setupRates()
{
    const double sr = getSampleRate() > 0.0 ? getSampleRate() : (double)BRK_SR;
    const uint32_t maxOut = std::max<uint32_t>(getBufferSize(), 4096u);
    resample_ = std::fabs(sr - (double)BRK_SR) > 0.5;
    maxEngine_ = (uint32_t)std::ceil(maxOut * (double)BRK_SR / sr) + 2u * Resampler::kTaps + 8u;
    eL_.assign(maxEngine_, 0.0f);
    eR_.assign(maxEngine_, 0.0f);
    mono_.assign(kBlock, 0.0f);
    echo_.assign(kBlock, 0.0f);
    verb_.assign(kBlock, 0.0f);
    fxL_.assign(kBlock, 0.0f);
    fxR_.assign(kBlock, 0.0f);
    if (resample_) {
        rs_.setup((double)BRK_SR, sr, (int)maxOut);
        setLatency((uint32_t)std::lround(Resampler::kHalf / rs_.step()));
    } else
        setLatency(0);
}

/* app.c app_render(), less what the plugin doesn't have (the pack's layer, the metronome, clock out, meters) */
void ChoppahPlugin::renderEngine(float *l, float *r, uint32_t n)
{
    while (n) {
        const uint32_t m = n < kBlock ? n : kBlock;
        if (syncOn_ && enginePlaying_ && tempo_ > 0.0f) {   /* the host's beat as a MIDI clock: at each 24-PPQN tick
                                          * begun, its number and how long ago (the firmware's clock follower, tuned
                                          * for one correction a tick: a jump when far off, a PLL after) */
            const double q = syncQ0_ + (double)syncDone_ / (double)BRK_SR * (double)tempo_ / 60.0;
            if (q >= 0.0) {
                const double t24 = std::floor(q * 24.0);
                if ((int64_t)t24 != lastTick_) {
                    lastTick_ = (int64_t)t24;
                    const float age = (float)((q * 24.0 - t24) / 24.0 * 60.0 / (double)tempo_ * (double)BRK_SR);
                    E->p_brk_sync((uint32_t)t24, age);
                }
            }
        }
        E->p_brk_sends(echo_.data(), verb_.data());   /* the slices' throws into the delay and the reverb */
        E->p_brk_overlay_out(nullptr);
        E->p_brk_shots_out(nullptr);
        E->p_brk_render(mono_.data(), m);
        {
            const float want = pv(pBreakLevel) * 0.01f;   /* the MIXER's BREAK fader, eased */
            for (uint32_t i = 0; i < m; i++) {
                brkLevel_ += (want - brkLevel_) * 0.002f;
                mono_[i] *= brkLevel_;
                echo_[i] *= brkLevel_;
                verb_[i] *= brkLevel_;
            }
        }
        {                                      /* BAND GATE's hits: this block's 16ths and the slices begun */
            uint16_t so[8], ro[8];
            uint8_t si[8], rb[8];
            const uint32_t ns = E->p_brk_step_events(so, si, 8u), nr = E->p_brk_role_events(ro, rb, 8u);
            E->p_brk_fx_hits(so, si, ns, ro, rb, nr);
        }
        brk_status_t st;
        E->p_brk_status(&st);
        E->p_brk_fx_sources(nullptr, nullptr, nullptr);
        E->p_brk_fx_process(mono_.data(), nullptr, echo_.data(), verb_.data(), nullptr, l, r, m, st.pads);
        syncDone_ += m;
        l += m;
        r += m;
        n -= m;
    }
}

void ChoppahPlugin::renderOut(float *l, float *r, uint32_t n)
{
    if (!resample_) {
        renderEngine(l, r, n);
        return;
    }
    while (n) {                                /* (in pieces the engine's buffers hold) */
        uint32_t m = n;
        int need = rs_.needed((int)m);
        while (((uint32_t)need > maxEngine_ || need > rs_.room()) && m > 1) {   /* (a piece the buffers hold) */
            m /= 2;
            need = rs_.needed((int)m);
        }
        if (need > 0) {
            renderEngine(eL_.data(), eR_.data(), (uint32_t)need);
            rs_.push(eL_.data(), eR_.data(), need);
        }
        rs_.pull(l, r, (int)m);
        l += m;
        r += m;
        n -= m;
    }
}

void ChoppahPlugin::run(const float **, float **outputs, uint32_t frames, const MidiEvent *midiEvents,
                        uint32_t midiEventCount)
{
    float *outL = outputs[0], *outR = outputs[1];
    std::unique_lock<std::mutex> own(engineLock_, std::try_to_lock);   /* (held by the loader only while the host
                                          * wasn't calling run: then this one block is silent) */
    if (!E || !own.owns_lock()) {
        std::memset(outL, 0, sizeof(float) * frames);
        std::memset(outR, 0, sizeof(float) * frames);
        return;
    }
    lastRunMs_.store(nowMs(), std::memory_order_relaxed);

    installBreaks(false);
    applyDirty();

    /* the transport and the tempo */
    const TimePosition &tp = getTimePosition();
    const int mode = (int)pv(pPlayMode);
    float bpm = pv(pTempo);
    if ((int)pv(pTempoSrc) == TEMPO_HOST && tp.bbt.beatsPerMinute > 0.0)
        bpm = (float)tp.bbt.beatsPerMinute;
    bpm = std::min(300.0f, std::max(40.0f, bpm));
    if (std::fabs(bpm - tempo_) > 1e-4f) {
        E->p_brk_tempo(bpm);
        E->p_brk_fx_tempo(bpm);
        tempo_ = bpm;
    }
    hostPlaying_ = tp.playing;
    uiHostPlaying_.store(hostPlaying_, std::memory_order_relaxed);
    const bool wantPlay = mode == PLAY_HOST ? tp.playing : mode == PLAY_FREE && pv(pFreePlay) >= 0.5f;
    if (wantPlay && !enginePlaying_) {
        lastTick_ = -1;
        E->p_brk_seed(0x43484F50u);            /* (the same fills and rolls every time the song plays from here: a
                                          * bounce sounds as the playback did) */
        E->p_brk_reset();
        E->p_brk_play(1);
        enginePlaying_ = true;
    } else if (!wantPlay && enginePlaying_) {
        E->p_brk_play(0);
        enginePlaying_ = false;
    }
    syncOn_ = mode == PLAY_HOST && tp.playing && tp.bbt.valid;
    if (syncOn_) {                             /* quarter notes from the song's start */
        syncQ0_ = ((double)(tp.bbt.bar - 1) * tp.bbt.beatsPerBar + (double)(tp.bbt.beat - 1) +
                   tp.bbt.tick / tp.bbt.ticksPerBeat) * 4.0 / tp.bbt.beatType;
        syncDone_ = 0;
    }

    /* the UI's presses, then the block in pieces between the MIDI events (each at its frame) */
    while (qR_.load(std::memory_order_relaxed) != qW_.load(std::memory_order_acquire)) {
        const uint32_t r = qR_.load(std::memory_order_relaxed);
        const uint32_t e = queue_[r % kQueue];
        qR_.store(r + 1, std::memory_order_release);
        if (e & 0x80000000u)
            pressKey((int)(e & 0xFFu), (e & 0x100u) != 0, 13u);   /* (the editor's: velocity ~100) */
        else
            handleMidi((uint8_t)e, (uint8_t)(e >> 8), (uint8_t)(e >> 16));
    }
    uint32_t done = 0, ev = 0;
    while (done < frames) {
        uint32_t next = frames;
        if (ev < midiEventCount)
            next = std::min(frames, midiEvents[ev].frame);
        if (next > done) {
            renderOut(outL + done, outR + done, next - done);
            done = next;
        }
        while (ev < midiEventCount && midiEvents[ev].frame <= done) {
            const MidiEvent &m = midiEvents[ev++];
            if (m.size >= 2 && m.size <= 3)
                handleMidi(m.data[0], m.data[1], m.size == 3 ? m.data[2] : 0u);
        }
        if (ev >= midiEventCount && done < frames) {
            renderOut(outL + done, outR + done, frames - done);
            done = frames;
        }
    }
    uiHeldKeys_.store(heldKeys_, std::memory_order_relaxed);
    uiHeldPads_.store(heldPads_, std::memory_order_relaxed);
}

/* ---------------------------------------------------------------------------------------------- the UI's side --- */
void ChoppahPlugin::uiStatus(ChoppahStatus &s)
{
    s.engineOk = E != nullptr;
    if (!E)
        return;
    E->p_brk_status(&s.st);
    s.tempo = tempo_;
    s.hostPlaying = uiHostPlaying_.load(std::memory_order_relaxed);
    s.heldKeys = uiHeldKeys_.load(std::memory_order_relaxed);
    s.heldPads = uiHeldPads_.load(std::memory_order_relaxed);
    s.loading = loading_.load();
    std::lock_guard<std::mutex> g(uiLock_);
    std::snprintf(s.error, sizeof s.error, "%s", error_.c_str());
    const BreakData *d = uiCur_.load();
    s.hasBreak = d != nullptr;
    if (!d)
        return;
    s.breakId = d->id;
    s.factoryIndex = d->factoryIndex;
    std::snprintf(s.name, sizeof s.name, "%s", d->name.c_str());
    std::snprintf(s.category, sizeof s.category, "%s", d->category.c_str());
    s.bpm = d->bpm;
    s.bars = d->bars;
    s.len = d->b.len;
    s.nslices = d->b.nslices;
    std::memcpy(s.slices, d->b.slice, sizeof s.slices);
    std::memcpy(s.roles, d->roles, sizeof s.roles);
}

bool ChoppahPlugin::uiPeaks(uint32_t id, float (*peaks)[2])
{
    std::lock_guard<std::mutex> g(uiLock_);
    const BreakData *d = uiCur_.load();
    if (!d || d->id != id)
        return false;
    std::memcpy(peaks, d->peaks, sizeof d->peaks);
    return true;
}

/* ------------------------------------------------------------------------------------------------------------ */
Plugin *createPlugin() { return new ChoppahPlugin(); }

END_NAMESPACE_DISTRHO
