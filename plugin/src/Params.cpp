/* SPDX-License-Identifier: MPL-2.0 */
#include "Params.hpp"
#include "engine/chp_api.hpp"
#include <cstring>
#include <mutex>

namespace chp {

const char *const PLAY_MODE_NAMES[3] = {"HOST SYNC", "KEYS ONLY", "FREE RUN"};
const char *const KEY_LAYOUT_NAMES[2] = {"FM-1 KEYS", "CHROMATIC"};
/* F F# G G# A A# B C C# D D# E | F F# G G# A A# B C C# D D# E | F F# G: white keys count up from 0, black from 16 */
const int8_t FM1_KEY_OF_SEMITONE[27] = {0, 16, 1, 17, 2, 18, 3, 4, 19, 5, 20, 6,
                                        7, 21, 8, 22, 9, 23, 10, 11, 24, 12, 25, 13,
                                        14, 26, 15};

int noteOfKey(int layout, int octave, int key)
{
    if (key < 0 || key > 26)
        return -1;
    if (layout == LAYOUT_CHROMATIC)                /* the firmware's MIDI: C3.. slices, E4.. pads */
        return key < 16 ? 48 + key : 64 + key - 16;
    for (int i = 0; i < 27; i++)
        if (FM1_KEY_OF_SEMITONE[i] == key) {
            const int n = kFm1LowestNote + 12 * octave + i;
            return n >= 0 && n < 128 ? n : -1;
        }
    return -1;
}

void noteName(int note, char *out, size_t n)
{
    static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (note < 0) { std::snprintf(out, n, "-"); return; }
    std::snprintf(out, n, "%s%d", N[note % 12], note / 12 - 1);   /* (C3 = 48) */
}
const char *const TEMPO_SRC_NAMES[2] = {"HOST", "MANUAL"};
const char *const PITCH_MODE_NAMES[2] = {"SPEED", "KEEP LENGTH"};
const char *const SNAP_NAMES[7] = {"OFF", "1/8 SLICE", "1/4 SLICE", "1/2 SLICE", "1 SLICE", "2 SLICES", "4 SLICES"};
const float SNAP_SLICES[7] = {0.0f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f};   /* app.c SNAP_SL */
const char *const PHRASE_NAMES[5] = {"OFF", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
const uint32_t PHRASE_BARS[5] = {0u, 2u, 4u, 8u, 16u};
const char *const USER_BARS_NAMES[4] = {"AUTO", "1 BAR", "2 BARS", "4 BARS"};
const char *const FXT_NAMES[15] = {"EMPTY", "FILTER", "CRUNCH", "DRIVE", "PUNCH", "FLANGER", "RING MOD", "TREMOLO",
                                   "REVERB", "DELAY", "EQ", "TAPE", "MB COMP", "CLIP", "BAND GATE"};
const char *const DUB_DIV_NAMES[4] = {"1/8", "3/16", "1/4", "3/8"};
const char *const ROLL_DIV_NAMES[8] = {"1/4", "1/8", "1/16", "1/32", "1/64", "1/8T", "1/16T", "1/32T"};
const char *const HALF_MODE_NAMES[2] = {"HALF", "DOUBLE"};
const char *const DBL_MODE_NAMES[2] = {"CHOP", "SPEED"};
const char *const DBL_RATE_NAMES[3] = {"2X", "3X", "4X"};
const char *const STOP_MODE_NAMES[2] = {"TAPE", "SCRATCH"};
const char *const GATE_DIV_NAMES[3] = {"1/8", "1/16", "1/32"};
const char *const RND_MODE_NAMES[3] = {"SHUFFLE", "DRIFT", "TWIST"};
const char *const GLT_GRID_NAMES[3] = {"1/16", "1/8", "1/4"};
const char *const GLT_BARS_NAMES[2] = {"1 BAR", "2 BARS"};
const char *const KEY_LEN_NAMES[10] = {"1/8", "1/4", "1/2", "1", "1.5", "2", "3", "4", "8", "16"};
const uint8_t KEY_LEN_ORDER[10] = {0, 1, 2, 3, 8, 4, 9, 5, 6, 7};             /* brk.c BRK_KEY_ORDER */
const char *const KEY_MODE_NAMES[4] = {"LOOP", "PINGPONG", "REVERSE", "ONESHOT"};
const char *const SLX_NAMES[8] = {"OFF", "LO-PASS", "HI-PASS", "CRUNCH", "DRIVE", "RING", "ECHO", "VERB"};
const char *const PAD_NAMES[11] = {"ROLL 1/8", "ROLL 1/16", "ROLL 1/32", "REVERSE", "GLITCH", "HALF SPEED",
                                   "TAPE STOP", "GATE", "RANDOM", "FILTER", "DUB"};
const char *const PAD_SHORT[11] = {"ROLL", "ROLL", "ROLL", "REV", "GLITCH", "HALF", "STOP", "GATE", "RAND",
                                   "FILTER", "DUB"};
const char *const FXT_PARAM_NAMES[15][4] = {
    {"-", "-", "-", "MIX"},
    {"CUTOFF", "RESO", "MODE", "MIX"},
    {"BITS", "RATE", "DRIVE", "MIX"},
    {"GAIN", "TONE", "LEVEL", "MIX"},
    {"AMOUNT", "ATTACK", "RELEASE", "MIX"},
    {"RATE", "DEPTH", "FEEDBK", "MIX"},
    {"FREQ", "SPREAD", "-", "MIX"},
    {"RATE", "DEPTH", "PAN", "MIX"},
    {"SIZE", "TONE", "PREDLY", "LEVEL"},
    {"TIME", "FEEDBK", "TONE", "SEND"},
    {"LOW", "MID", "HIGH", "MID FREQ"},
    {"DRIVE", "WARMTH", "WOW", "MIX"},
    {"LOW", "MID", "HIGH", "PARALLEL"},
    {"DRIVE", "KNEE", "CEILING", "MIX"},
    {"THRESH", "KEY", "RANGE", "MIX"},
};

static ParamInfo T[pCount];

static void set(uint32_t i, const char *sym, const char *name, const char *shortName, const char *unit, float mn,
                float mx, float def, Kind k, uint8_t g, const char *const *choices = nullptr)
{
    ParamInfo &p = T[i];
    std::snprintf(p.symbol, sizeof p.symbol, "%s", sym);
    std::snprintf(p.name, sizeof p.name, "%s", name);
    std::snprintf(p.shortName, sizeof p.shortName, "%s", shortName);
    std::snprintf(p.unit, sizeof p.unit, "%s", unit);
    p.min = mn;
    p.max = mx;
    p.def = def;
    p.kind = k;
    p.group = g;
    p.choices = choices;
}
static void choice(uint32_t i, const char *sym, const char *name, const char *shortName, const char *const *names,
                   int n, int def, uint8_t g)
{
    set(i, sym, name, shortName, "", 0.0f, (float)(n - 1), (float)def, K_CHOICE, g, names);
}
static float pct(float v) { return std::round(v * 100.0f); }

static void build()
{
    const chp_api *E = chp_engine_api(0);   /* (its *_defaults are pure: they fill a struct and touch nothing) */
    brk_fx_t fx;
    brk_padset_t ps;
    brk_keyset_t ks;
    brk_slicefx_t sx;
    E->p_brk_fx_defaults(&fx);
    E->p_brk_padset_defaults(&ps);
    E->p_brk_keyset_defaults(&ks);
    E->p_brk_slicefx_defaults(&sx);

    /* play */
    set(pBreak, "break", "Break", "BREAK", "", 0.0f, (float)(kMaxBreaks - 1), 0.0f, K_INT, G_PLAY);
    choice(pPlayMode, "play_mode", "Play Mode", "PLAY", PLAY_MODE_NAMES, 3, PLAY_HOST, G_PLAY);
    choice(pTempoSrc, "tempo_src", "Tempo Source", "TEMPO SRC", TEMPO_SRC_NAMES, 2, TEMPO_HOST, G_PLAY);
    set(pTempo, "tempo", "Manual Tempo", "TEMPO", "BPM", 40.0f, 300.0f, 160.0f, K_FLOAT, G_PLAY);
    set(pPitch, "pitch", "Pitch", "PITCH", "st", -24.0f, 24.0f, 0.0f, K_INT, G_PLAY);
    choice(pPitchMode, "pitch_mode", "Pitch Mode", "PITCH MODE", PITCH_MODE_NAMES, 2, 1, G_PLAY);
    set(pGrain, "grain", "Grain", "GRAIN", "ms", 10.0f, 80.0f, 30.0f, K_INT, G_PLAY);
    set(pSwing, "swing", "Swing", "SWING", "%", 50.0f, 75.0f, 50.0f, K_INT, G_PLAY);
    set(pGate, "gate", "Gate", "GATE", "%", 5.0f, 100.0f, 100.0f, K_INT, G_PLAY);
    choice(pSnap, "snap", "Snap", "SNAP", SNAP_NAMES, 7, 4, G_PLAY);
    set(pBreakLevel, "break_level", "Break Level", "LEVEL", "%", 0.0f, 100.0f, 100.0f, K_INT, G_PLAY);
    set(pOutput, "output", "Output", "OUTPUT", "dB", -24.0f, 12.0f, 0.0f, K_FLOAT, G_PLAY);
    choice(pUserBars, "user_bars", "User WAV Bars", "WAV BARS", USER_BARS_NAMES, 4, 0, G_PLAY);
    set(pVelocity, "velocity", "Velocity Sensitive", "VELOCITY", "", 0.0f, 1.0f, 1.0f, K_BOOL, G_PLAY);

    /* generator */
    set(pComplexity, "complexity", "Complexity", "COMPLEX", "%", 0.0f, 100.0f, 0.0f, K_INT, G_GEN);
    set(pAnchor, "anchor", "Anchor", "ANCHOR", "%", 0.0f, 100.0f, 70.0f, K_INT, G_GEN);
    set(pRoll, "gen_roll", "Rolls", "ROLLS", "%", 0.0f, 100.0f, 30.0f, K_INT, G_GEN);
    set(pFill, "gen_fill", "Fills", "FILLS", "%", 0.0f, 100.0f, 50.0f, K_INT, G_GEN);
    choice(pPhrase, "phrase", "Phrase", "PHRASE", PHRASE_NAMES, 5, 2, G_GEN);

    /* master FX */
    set(pFxWet, "fx_wet", "FX Wet", "FX WET", "%", 0.0f, 100.0f, pct(fx.wet), K_INT, G_FX);
    set(pDj, "dj_filter", "DJ Filter", "DJ FILTER", "%", -100.0f, 100.0f, pct(fx.dj), K_INT, G_FX);
    for (int s = 0; s < kSlots; s++) {
        char sym[24], name[40];
        brk_fxslot_t d;
        E->p_brk_fx_slot_defaults(&d, FXT_EMPTY);
        std::snprintf(sym, sizeof sym, "fx%d_type", s + 1);
        std::snprintf(name, sizeof name, "FX %d Type", s + 1);
        choice(slotParam(s, SL_TYPE), sym, name, "TYPE", FXT_NAMES, 15, FXT_EMPTY, G_FX);
        std::snprintf(sym, sizeof sym, "fx%d_on", s + 1);
        std::snprintf(name, sizeof name, "FX %d On", s + 1);
        set(slotParam(s, SL_ON), sym, name, "ON", "", 0.0f, 1.0f, 0.0f, K_BOOL, G_FX);
        static const char *const F[4] = {"p1", "p2", "p3", "mix"};
        static const char *const N[4] = {"Param 1", "Param 2", "Param 3", "Mix"};
        const float dv[4] = {d.p[0], d.p[1], d.p[2], d.mix};
        for (int j = 0; j < 4; j++) {
            std::snprintf(sym, sizeof sym, "fx%d_%s", s + 1, F[j]);
            std::snprintf(name, sizeof name, "FX %d %s", s + 1, N[j]);
            set(slotParam(s, SL_P1 + j), sym, name, N[j], "%", 0.0f, 100.0f, pct(dv[j]), K_FLOAT, G_FX);
        }
    }
    set(pFltTarget, "filter_target", "Filter Pad Target", "TARGET", "%", -100.0f, 100.0f, pct(fx.flt_target), K_INT,
        G_PADS);
    set(pFltRes, "filter_res", "Filter Pad Resonance", "RESO", "%", 0.0f, 95.0f, pct(fx.flt_res), K_INT, G_PADS);
    set(pFltSpeed, "filter_speed", "Filter Pad Speed", "SPEED", "%", 0.0f, 100.0f, pct(fx.flt_speed), K_INT, G_PADS);
    choice(pDubDiv, "dub_div", "Dub Pad Time", "TIME", DUB_DIV_NAMES, 4, fx.dub_div, G_PADS);
    set(pDubFb, "dub_fb", "Dub Pad Feedback", "FEEDBK", "%", 0.0f, 95.0f, pct(fx.dub_fb), K_INT, G_PADS);
    set(pDubTone, "dub_tone", "Dub Pad Tone", "TONE", "%", 0.0f, 100.0f, pct(fx.dub_tone), K_INT, G_PADS);
    set(pDubMix, "dub_mix", "Dub Pad Mix", "MIX", "%", 0.0f, 100.0f, pct(fx.dub_mix), K_INT, G_PADS);

    /* pads */
    choice(pRollDiv1, "roll1_div", "Roll Pad 1 Rate", "ROLL 1", ROLL_DIV_NAMES, 8, ps.roll_div[0], G_PADS);
    choice(pRollDiv2, "roll2_div", "Roll Pad 2 Rate", "ROLL 2", ROLL_DIV_NAMES, 8, ps.roll_div[1], G_PADS);
    choice(pRollDiv3, "roll3_div", "Roll Pad 3 Rate", "ROLL 3", ROLL_DIV_NAMES, 8, ps.roll_div[2], G_PADS);
    set(pRollLevel, "roll_level", "Roll Level", "LEVEL", "%", 5.0f, 100.0f, (float)ps.roll_level, K_INT, G_PADS);
    set(pRollDecay, "roll_decay", "Roll Decay", "DECAY", "%", -90.0f, 90.0f, pct(ps.roll_decay), K_INT, G_PADS);
    set(pRollPitch, "roll_pitch", "Roll Pitch", "PITCH", "st", -12.0f, 12.0f, ps.roll_pitch, K_INT, G_PADS);
    set(pRevSpeed, "rev_speed", "Reverse Speed", "SPEED", "x", 0.5f, 2.0f, ps.rev_speed, K_FLOAT, G_PADS);
    choice(pHalfMode, "half_mode", "Half Speed Mode", "MODE", HALF_MODE_NAMES, 2, 0, G_PADS);
    set(pHalfSpeed, "half_speed", "Half Speed", "SPEED", "x", 0.25f, 0.75f, ps.half_speed, K_FLOAT, G_PADS);
    set(pHalfPitch, "half_pitch", "Half Pitch", "PITCH", "st", -12.0f, 12.0f, 0.0f, K_INT, G_PADS);
    choice(pDblMode, "double_mode", "Double Mode", "DOUBLE", DBL_MODE_NAMES, 2, ps.dbl_mode, G_PADS);
    choice(pDblRate, "double_rate", "Double Rate", "RATE", DBL_RATE_NAMES, 3, ps.dbl_rate, G_PADS);
    set(pDblPitch, "double_pitch", "Double Pitch", "PITCH", "st", -12.0f, 12.0f, ps.dbl_pitch, K_INT, G_PADS);
    choice(pStopMode, "stop_mode", "Tape Stop Mode", "MODE", STOP_MODE_NAMES, 2, ps.stop_mode, G_PADS);
    set(pStopBeats, "stop_beats", "Tape Stop Beats", "DOWN", "beats", 0.25f, 4.0f, ps.stop_beats, K_FLOAT, G_PADS);
    set(pSpinSteps, "spin_steps", "Spin Up 16ths", "UP", "16ths", 0.25f, 8.0f, ps.spin_steps, K_FLOAT, G_PADS);
    choice(pGateDiv, "gate_div", "Gate Pad Rate", "RATE", GATE_DIV_NAMES, 3, ps.gate_div, G_PADS);
    set(pGateLen, "gate_len", "Gate Pad Length", "LENGTH", "%", 10.0f, 90.0f, pct(ps.gate_len), K_INT, G_PADS);
    choice(pRndMode, "rnd_mode", "Random Mode", "MODE", RND_MODE_NAMES, 3, RND_SHUFFLE, G_PADS);
    set(pRndAmount, "rnd_amount", "Random Amount", "AMOUNT", "%", 0.0f, 100.0f, pct(ps.rnd_amount), K_INT, G_PADS);
    set(pRndPitch, "rnd_pitch", "Random Pitch", "PITCH", "st", 0.0f, 12.0f, ps.rnd_pitch, K_INT, G_PADS);
    set(pRndRange, "rnd_range", "Random Range", "RANGE", "", 1.0f, 8.0f, 2.0f, K_INT, G_PADS);
    set(pRndTwist, "rnd_twist", "Random Twist", "TWIST", "%", 0.0f, 100.0f, 50.0f, K_INT, G_PADS);
    choice(pGltGrid, "glitch_grid", "Glitch Grid", "GRID", GLT_GRID_NAMES, 3, 1, G_PADS);
    choice(pGltBars, "glitch_bars", "Glitch Bars", "BARS", GLT_BARS_NAMES, 2, 0, G_PADS);
    set(pGltAmount, "glitch_amount", "Glitch Amount", "AMOUNT", "%", 0.0f, 100.0f, 60.0f, K_INT, G_PADS);
    set(pGltVar, "glitch_var", "Glitch Variation", "VARIATION", "", 1.0f, 99.0f, 1.0f, K_INT, G_PADS);

    /* keys and slices */
    int lenDef = 3;
    for (int j = 0; j < 10; j++)
        if (KEY_LEN_ORDER[j] == ks.len)
            lenDef = j;
    for (int k = 0; k < kKeys; k++) {
        char sym[24], name[40];
        std::snprintf(sym, sizeof sym, "key%d_len", k + 1);
        std::snprintf(name, sizeof name, "Key %d Length", k + 1);
        choice(keyParam(k, KY_LEN), sym, name, "LENGTH", KEY_LEN_NAMES, 10, lenDef, G_KEYS);
        std::snprintf(sym, sizeof sym, "key%d_pitch", k + 1);
        std::snprintf(name, sizeof name, "Key %d Pitch", k + 1);
        set(keyParam(k, KY_PITCH), sym, name, "PITCH", "st", -12.0f, 12.0f, ks.pitch, K_INT, G_KEYS);
        std::snprintf(sym, sizeof sym, "key%d_start", k + 1);
        std::snprintf(name, sizeof name, "Key %d Start", k + 1);
        set(keyParam(k, KY_START), sym, name, "START", "/16", 0.0f, 15.0f, ks.start, K_INT, G_KEYS);
        std::snprintf(sym, sizeof sym, "key%d_mode", k + 1);
        std::snprintf(name, sizeof name, "Key %d Mode", k + 1);
        choice(keyParam(k, KY_MODE), sym, name, "MODE", KEY_MODE_NAMES, 4, ks.mode, G_KEYS);

        std::snprintf(sym, sizeof sym, "slice%d_fx", k + 1);
        std::snprintf(name, sizeof name, "Slice %d FX", k + 1);
        choice(slxParam(k, SX_TYPE), sym, name, "SLICE FX", SLX_NAMES, 8, sx.type, G_SLX);
        std::snprintf(sym, sizeof sym, "slice%d_amount", k + 1);
        std::snprintf(name, sizeof name, "Slice %d FX Amount", k + 1);
        set(slxParam(k, SX_AMOUNT), sym, name, "AMOUNT", "%", 0.0f, 100.0f, sx.amount, K_INT, G_SLX);
        std::snprintf(sym, sizeof sym, "slice%d_tone", k + 1);
        std::snprintf(name, sizeof name, "Slice %d FX Tone", k + 1);
        set(slxParam(k, SX_TONE), sym, name, "TONE", "%", 0.0f, 100.0f, sx.tone, K_INT, G_SLX);
        std::snprintf(sym, sizeof sym, "slice%d_level", k + 1);
        std::snprintf(name, sizeof name, "Slice %d Level", k + 1);
        set(slxParam(k, SX_LEVEL), sym, name, "LEVEL", "%", 0.0f, 100.0f, sx.level, K_INT, G_SLX);
    }
    choice(pKeyLayout, "key_layout", "Key Layout", "KEY LAYOUT", KEY_LAYOUT_NAMES, 2, LAYOUT_FM1, G_PLAY);
    set(pOctave, "octave", "Keyboard Octave", "OCTAVE", "", -3.0f, 3.0f, 0.0f, K_INT, G_PLAY);
    set(pFreePlay, "free_play", "Free Run Playing", "PLAY", "", 0.0f, 1.0f, 1.0f, K_BOOL, G_PLAY);
}

const ParamInfo &param(uint32_t i)
{
    static std::once_flag once;
    std::call_once(once, build);
    return T[i < pCount ? i : 0];
}

void formatValue(uint32_t i, float v, char *out, size_t n)
{
    const ParamInfo &p = param(i);
    if (p.kind == K_CHOICE) {
        int c = (int)std::lround(v);
        if (c < 0) c = 0;
        if (c > (int)p.max) c = (int)p.max;
        std::snprintf(out, n, "%s", p.choices[c]);
    } else if (p.kind == K_BOOL)
        std::snprintf(out, n, "%s", v >= 0.5f ? "ON" : "OFF");
    else if (i == pOctave)
        std::snprintf(out, n, "%+d", (int)std::lround(v));
    else if (i == pPitch || i == pRollPitch || i == pHalfPitch || i == pDblPitch ||
             (i >= pKey0 && i < pSlx0 && (i - pKey0) % 4 == KY_PITCH))
        std::snprintf(out, n, "%+d st", (int)std::lround(v));
    else if (i == pDj || i == pFltTarget) {
        int x = (int)std::lround(v);
        if (x == 0) std::snprintf(out, n, "OFF");
        else std::snprintf(out, n, "%s %d", x < 0 ? "LP" : "HP", x < 0 ? -x : x);
    } else if (p.kind == K_INT && !std::strcmp(p.unit, "%"))
        std::snprintf(out, n, "%d%%", (int)std::lround(v));
    else if (p.kind == K_INT)
        std::snprintf(out, n, "%d%s%s", (int)std::lround(v), p.unit[0] && p.unit[0] != '/' ? " " : "", p.unit);
    else if (i == pTempo)
        std::snprintf(out, n, "%.1f", v);
    else if (i == pOutput)
        std::snprintf(out, n, "%+.1f dB", v);
    else if (!std::strcmp(p.unit, "%"))
        std::snprintf(out, n, "%d%%", (int)std::lround(v));
    else
        std::snprintf(out, n, "%.2f%s%s", v, p.unit[0] ? " " : "", p.unit);
}

}  // namespace chp
