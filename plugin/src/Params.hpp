/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH VST3: the parameters, shared by the DSP and the UI. Every one is a plain value in its own units (semitones,
 * %, a choice's index); Choppah::applyX() turns them into the engine's words. Defaults are the firmware's
 * (app.c settings_defaults() and the engine's *_defaults()). */
#pragma once
#include <cstdint>
#include <cstdio>
#include <cmath>

namespace chp {

constexpr int kSlots = 6;     /* the FX chain (PRD A-49i) */
constexpr int kKeys = 16;     /* white keys = slices 1..16 */
constexpr int kMaxBreaks = 128;

enum : uint32_t {
    /* play */
    pBreak, pPlayMode, pTempoSrc, pTempo, pPitch, pPitchMode, pGrain, pSwing, pGate, pSnap, pBreakLevel, pOutput,
    pUserBars, pVelocity,
    /* generator (PRD A-10) */
    pComplexity, pAnchor, pRoll, pFill, pPhrase,
    /* master FX */
    pFxWet, pDj,
    pSlot0,                                                 /* kSlots x {type, on, p1, p2, p3, mix} */
    pFltTarget = pSlot0 + kSlots * 6, pFltRes, pFltSpeed,   /* the FILTER pad */
    pDubDiv, pDubFb, pDubTone, pDubMix,                     /* the DUB pad */
    /* the pads' own settings (brk_padset_t and friends) */
    pRollDiv1, pRollDiv2, pRollDiv3, pRollLevel, pRollDecay, pRollPitch,
    pRevSpeed,
    pHalfMode, pHalfSpeed, pHalfPitch, pDblMode, pDblRate, pDblPitch,
    pStopMode, pStopBeats, pSpinSteps,
    pGateDiv, pGateLen,
    pRndMode, pRndAmount, pRndPitch, pRndRange, pRndTwist,
    pGltGrid, pGltBars, pGltAmount, pGltVar,
    /* the white keys (brk_keyset_t) and the slices' own effects (brk_slicefx_t) */
    pKey0,                                                  /* kKeys x {length, pitch, start, mode} */
    pSlx0 = pKey0 + kKeys * 4,                              /* kKeys x {type, amount, tone, level} */
    /* (appended in 0.1.1: the IDs before them stay) */
    pKeyLayout = pSlx0 + kKeys * 4, pOctave,
    pFreePlay,                                              /* (0.1.3) FREE RUN's PLAY / STOP */
    pCount
};

enum { SL_TYPE, SL_ON, SL_P1, SL_P2, SL_P3, SL_MIX };
enum { KY_LEN, KY_PITCH, KY_START, KY_MODE };
enum { SX_TYPE, SX_AMOUNT, SX_TONE, SX_LEVEL };
inline uint32_t slotParam(int s, int f) { return pSlot0 + (uint32_t)(s * 6 + f); }
inline uint32_t keyParam(int k, int f) { return pKey0 + (uint32_t)(k * 4 + f); }
inline uint32_t slxParam(int k, int f) { return pSlx0 + (uint32_t)(k * 4 + f); }

enum { PLAY_HOST, PLAY_KEYS, PLAY_FREE };
enum { LAYOUT_FM1, LAYOUT_CHROMATIC };
enum { TEMPO_HOST, TEMPO_MANUAL };

enum Kind : uint8_t { K_FLOAT, K_INT, K_BOOL, K_CHOICE };

struct ParamInfo {
    char symbol[24];
    char name[40];
    char shortName[16];
    char unit[8];
    float min, max, def;
    Kind kind;
    const char *const *choices;    /* K_CHOICE: max + 1 names */
    uint8_t group;                 /* the UI page */
};

enum { G_PLAY, G_GEN, G_FX, G_PADS, G_KEYS, G_SLX };

/* the names the engine's tables give (its own words, as the FM-1's screen shows them) */
extern const char *const PLAY_MODE_NAMES[3];
extern const char *const KEY_LAYOUT_NAMES[2];
extern const char *const TEMPO_SRC_NAMES[2];
extern const char *const PITCH_MODE_NAMES[2];
extern const char *const SNAP_NAMES[7];
extern const float SNAP_SLICES[7];
extern const char *const PHRASE_NAMES[5];
extern const uint32_t PHRASE_BARS[5];
extern const char *const USER_BARS_NAMES[4];
extern const char *const FXT_NAMES[15];
extern const char *const DUB_DIV_NAMES[4];
extern const char *const ROLL_DIV_NAMES[8];
extern const char *const HALF_MODE_NAMES[2];
extern const char *const DBL_MODE_NAMES[2];
extern const char *const DBL_RATE_NAMES[3];
extern const char *const STOP_MODE_NAMES[2];
extern const char *const GATE_DIV_NAMES[3];
extern const char *const RND_MODE_NAMES[3];
extern const char *const GLT_GRID_NAMES[3];
extern const char *const GLT_BARS_NAMES[2];
extern const char *const KEY_LEN_NAMES[10];    /* in turning order (BRK_KEY_ORDER): shortest first */
extern const uint8_t KEY_LEN_ORDER[10];
extern const char *const KEY_MODE_NAMES[4];
extern const char *const SLX_NAMES[8];
extern const char *const PAD_NAMES[11];
extern const char *const PAD_SHORT[11];
/* each FX type's three settings, as brk_fx.h documents them */
extern const char *const FXT_PARAM_NAMES[15][4];

/* the FM-1's keyboard, F3..G5 (27 keys): for each semitone from its lowest F, the white key (0..15, a slice) or the
 * black key (16..26: pad k - 16) it is */
extern const int8_t FM1_KEY_OF_SEMITONE[27];
constexpr int kFm1LowestNote = 53;    /* F3 (C3 = 48, the firmware's numbering) */
/* the MIDI note that plays key k (0..15 white, 16..26 black) in a layout, at an octave; -1 none */
int noteOfKey(int layout, int octave, int key);
void noteName(int note, char *out, size_t n);

const ParamInfo &param(uint32_t i);
void formatValue(uint32_t i, float v, char *out, size_t n);

inline float clampParam(uint32_t i, float v)
{
    const ParamInfo &p = param(i);
    if (v < p.min) v = p.min;
    if (v > p.max) v = p.max;
    if (p.kind != K_FLOAT) v = std::round(v);
    return v;
}

}  // namespace chp
