/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the FX page: the master chain's slots, their settings and the chain drawn. (Part of app.c's unity:
 * included there in order.) */

/* -------------------------------------------------- the slots the views edit --- */
/* The FX views edit a slot of the chain (the FX page: 0..3) or a black key's effect on the ARP page (PRD B-55:
 * BRK_FX_SLOTS + the key; its settings in set.pfx, set.pfxx). The ARP page's state lives here, for the views (arp.c
 * plays it) */
static uint16_t pfx_held, pfx_latched;   /* bit i: black key i held (pressed on ARP); latched (SEL + the key) */
static uint8_t pfx_sel, pfx_part;        /* the key the ARP page shows (K1-K4 edit it), its part (MAIN MORE MOD) */
static uint8_t pfx_vox[NPFX];            /* each key's voice in the engine + 1 (0: none) */
static uint8_t pfx_owner[BRK_PAD_V];     /* each voice's key + 1 (0: free) */
static uint32_t pfx_age[BRK_PAD_V];      /* when it was given (a fifth key takes the oldest) */
static uint32_t pfx_on(void) { return (uint32_t)(pfx_held | pfx_latched); }
static uint32_t fxk(void)
{
    return ui.page == PG_ARP || (ui.page == PG_GLOBAL && ui.gpage == GP_PACK) ?
           BRK_FX_SLOTS + pfx_sel % NPFX : ui.fx_focus % BRK_FX_SLOTS;
}
static brk_fxslot_t *usl(uint32_t k) { return k < BRK_FX_SLOTS ? chs(k) : pfx_at(k - BRK_FX_SLOTS); }
static brk_fxx_t *uxx(uint32_t k) { return k < BRK_FX_SLOTS ? chx(k) : pfxx_at(k - BRK_FX_SLOTS); }
static uint32_t eng_slot(uint32_t k)     /* the engine's slot for k: the chain's own, a key's voice (BRK_FX_ALL: none) */
{
    if (k < BRK_FX_SLOTS)
        return k;
    k = pfx_vox[(k - BRK_FX_SLOTS) % NPFX];
    return k ? BRK_FX_SLOTS + k - 1u : BRK_FX_ALL;
}
static uint8_t *fx_pg(void) { return ui.page == PG_ARP ? &pfx_part : &ui.fx_page; }
#define FXPG (*fx_pg())                  /* the shown slot's part: the FX page's, or the ARP page's own */

/* each effect's settings, as the foot names them (K1-K3; K4 is MIX) */
static const char *const FXP_NAME[BRK_NFXT][3] = {
    {"", "", ""}, {"CUTOFF", "RESO", "MODE"}, {"BITS", "RATE", "DRIVE"}, {"GAIN", "TONE", "LEVEL"},
    {"AMOUNT", "ATTACK", "RELEASE"}, {"RATE", "DEPTH", "FEEDBK"}, {"FREQ", "SPREAD", ""}, {"RATE", "DEPTH", "PAN"},
    {"SIZE", "TONE", "PRE"}, {"TIME", "FEEDBK", "TONE"}, {"LOW", "MID", "HIGH"}, {"DRIVE", "WARMTH", "WOW"},
    {"LOW", "MID", "HIGH"}, {"DRIVE", "KNEE", "CEILING"}, {"THRESH", "KEY", "GATES"}};
enum { DUB_PRESET_PAGE, DUB_CORE, DUB_COLOR, DUB_MOTION, DUB_UTILITY, DUB_NPAGES };
static const char *const DUB_PAGE_NAME[DUB_NPAGES] = {"PRESET", "CORE", "COLOR", "MOTION", "UTILITY"};
static const char *const DUB_FILTER_NAME[3] = {"OFF", "LOW-PASS", "HIGH-PASS"};
#define DUB_ICE RGB(150, 220, 255)
static const char *fx_type_name(uint32_t t) { return t == FXT_DELAY ? "DUB" : BRK_FXT_NAME[t % BRK_NFXT]; }
static int dub_chain(uint32_t slot) { return slot < BRK_FX_SLOTS && chs(slot)->type == FXT_DELAY; }
static int dub_inst(uint32_t slot)      /* the engine's DUB a slot plays (the pad at BRK_FX_SLOTS), -1: none */
{
    return slot == BRK_FX_SLOTS ? (int)BRK_DUB_PAD : dub_chain(slot) && (int)slot == dub_live_slot() ? (int)BRK_DUB_CHAIN : -1;
}
static void dub_time_text(uint32_t slot, char *t)   /* its division / ms choice, or its capped time */
{
    uint32_t d = set.dub_snap[slot].division;
    float ms = dub_inst(slot) >= 0 ? brk_fx_dub_capped_ms((uint32_t)dub_inst(slot)) : 0.0f;
    t[0] = 0;
    if (ms > 0.0f) {
        int_text((int32_t)(ms + 0.5f), t);
        text_cat(t, "MS");
    } else if (d < BRK_DLY_DIVS)
        text_cat(t, BRK_DLY_DIV_NAME[d]);
    else if (d < BRK_DUB_DIV_CHOICES) {
        int_text(BRK_DUB_MS[d - BRK_DLY_DIVS], t);
        text_cat(t, "MS");
    } else
        text_cat(t, BRK_DLY_DIV_NAME[0]);
}
static void dub_value(uint32_t slot, int i, char *t)
{
    brk_dub_params_t dp;
    const brk_dub_params_t *p = dub_at(slot, &dp);
    float v;
    t[0] = 0;
    switch (FXPG) {
    case DUB_CORE:
        if (i == 0) dub_time_text(slot, t);
        else pct_text(i == 1 ? p->feedback : i == 2 ? p->tone : p->mix, t);
        break;
    case DUB_COLOR:
        if (i == 0) pct_text(p->drive, t);
        else if (i == 1) pct_text(p->width, t);
        else if (i == 2) text_cat(t, DUB_FILTER_NAME[p->filter_mode <= 2u ? p->filter_mode : 0u]);
        else hz_text(40.0f * brk_exp2f(p->cutoff * 7.6439f), t);
        break;
    case DUB_MOTION:
        if (i == 0) { v = 0.05f * brk_exp2f(p->mod_rate * 7.3219f); hundredths_text(v, t); text_cat(t, "HZ"); }
        else if (i == 1) pct_text(p->mod_depth, t);
        else if (i == 2) { int32_t pan = (int32_t)((p->feedback_pan - 0.5f) * 200.0f); if (pan > 0) text_cat(t, "R+"); else if (pan < 0) text_cat(t, "L+"); int_text(pan < 0 ? -pan : pan, t + (pan != 0 ? 2 : 0)); text_cat(t, "%"); }
        else text_cat(t, p->freeze ? "HOLD" : "OFF");
        break;
    case DUB_PRESET_PAGE:
        if (i == 0)
            text_cat(t, BRK_DUB_PRESET_NAME[set.dub_preset[slot] % BRK_DUB_PRESETS]);
        break;
    case DUB_UTILITY:
        if (i == 0) text_cat(t, p->safe ? "ON" : "OFF");
        else if (i == 1) times_text(2.0f * p->input, t);
        else if (i == 2) times_text(2.0f * p->output, t);
        else pct_text(p->duck, t);
        break;
    default:
        break;
    }
}
static const char *dub_knob_name(int i)
{
    static const char *const N[DUB_NPAGES][4] = {
        {"PRESET", "", "", ""}, {"TIME", "FEEDBACK", "TONE", "MIX"},
        {"DRIVE", "WIDTH", "FILTER", "CUTOFF"}, {"MOD RATE", "MOD DEPTH", "FB PAN", "FREEZE"},
        {"SAFE", "INPUT", "OUTPUT", "DUCK"}};
    return N[FXPG < DUB_NPAGES ? FXPG : DUB_CORE][i & 3];
}

/* ------------------------------------------------------- MB COMP's detail --- */
/* (PRD A-49a) an MB COMP focused has six parts: AMOUNT (the slot's own knobs: each band's amount, MIX), each band's
 * THRESH RATIO ATTACK RELEASE, GAIN (each band's level after it, SOLO) and X-OVER (the splits, KNEE, OUTPUT). FX
 * again steps them, then on to the next slot; SELECT still picks the slot (and starts at AMOUNT) */
enum { MBP_AMOUNT, MBP_LOW, MBP_MID, MBP_HIGH, MBP_GAIN, MBP_XOVER, NMBP };
static const char *const MBP_NAME[NMBP] = {"AMOUNT", "LOW", "MID", "HIGH", "GAIN", "X-OVER"};
static const char *const MBP_TAB[NMBP] = {"AMT", "LOW", "MID", "HIGH", "GAIN", "XOVER"};
static const char *const MB_BAND_NAME[MB_BANDS] = {"LOW", "MID", "HIGH"};
static const char *const MBK_BAND[4] = {"THRESH", "RATIO", "ATTACK", "RELEASE"};
static const char *const MBK_GAIN[4] = {"LOW", "MID", "HIGH", "SOLO"};
static const char *const MBK_XOVER[4] = {"LOW X", "HIGH X", "KNEE", "OUTPUT"};
/* each knob's step a detent: 1 dB of threshold, a ratio, 0.5 dB of gain, knee and output */
static const float MB_STEP[NMBP][4] = {{0.0f, 0.0f, 0.0f, 0.0f},
                                       {1.0f / 48.0f, 1.0f / 14.0f, 0.02f, 0.02f},
                                       {1.0f / 48.0f, 1.0f / 14.0f, 0.02f, 0.02f},
                                       {1.0f / 48.0f, 1.0f / 14.0f, 0.02f, 0.02f},
                                       {1.0f / 48.0f, 1.0f / 48.0f, 1.0f / 48.0f, 0.0f},
                                       {0.02f, 0.02f, 1.0f / 24.0f, 1.0f / 48.0f}};
/* the bands' colours: the low warm, the mid amber, the high ice; dim for fills, a darker tint for the bands not
 * focused */
/* Band identity remains LOW / MID / HIGH; only intensity changes. These are expressions rather than
 * static colour tables so pack themes can supply their own active amber/highlight colours. */
/* the bands' colours: CHOPPAH's own three, from the pack's theme (its warn, its mid, its hi: the factory's red-orange,
 * orange and gold), so LOW sits warm and deep, HIGH bright; each band's fill a tint of it on the ground, its meter a
 * darker shade. A reduction runs gold, orange, red as it deepens (mb_heat) */
#define MB_COL(b) ((b) == 0u ? th_warn : (b) == 1u ? C_AMB : C_HI)
#define MB_DIM(b) rgb_mix(MB_COL(b), C_BLACK, 120u)
#define MB_TINT_HI(b) rgb_mix(MB_COL(b), C_BLACK, 200u)
static uint16_t mb_heat(float db)        /* a reduction's colour: up to 3 dB gold, 3..9 orange, past 9 the warn */
{
    return db < 3.0f ? C_HI : db < 9.0f ? C_AMB : th_warn;
}

static int mb_detail(uint32_t slot)      /* the focused MB COMP past AMOUNT: K1-K4 edit its detail */
{
    return slot == fxk() && usl(slot)->type == FXT_MBCOMP &&
           FXPG != MBP_AMOUNT && FXPG < NMBP;
}
static const char *mb_knob_name(int i)
{
    return FXPG == MBP_GAIN ? MBK_GAIN[i & 3] : FXPG == MBP_XOVER ? MBK_XOVER[i & 3] : MBK_BAND[i & 3];
}
static float *mb_knob_val(brk_mbc_t *m, int i)   /* the setting knob i turns (0: SOLO, not a float) */
{
    uint32_t b = (uint32_t)(FXPG - MBP_LOW) % MB_BANDS;
    i &= 3;
    if (FXPG == MBP_GAIN)
        return i < 3 ? &m->gain[i] : 0;
    if (FXPG == MBP_XOVER)
        return i == 0 ? &m->xlo : i == 1 ? &m->xhi : i == 2 ? &m->knee : &m->out;
    return i == 0 ? &m->thr[b] : i == 1 ? &m->ratio[b] : i == 2 ? &m->att[b] : &m->rel[b];
}
static void db_text(float db, char *t)   /* "+3.5DB", "-30.0DB", "0 DB" */
{
    t[0] = 0;
    if (db > -0.05f && db < 0.05f)
        text_cat(t, "0 DB");
    else
        signed_tenths(db, "DB", t);
}
static void ms_text(float ms, char *t)   /* "0.4MS", "150MS" */
{
    t[0] = 0;
    if (ms < 9.95f)
        tenths_text((int32_t)(ms * 10.0f + 0.5f), t);
    else
        int_text((int32_t)(ms + 0.5f), t);
    text_cat(t, "MS");
}
static void ratio_text(float r, char *t) /* "OFF", "2.5:1", "8:1", "LIMIT" */
{
    int32_t r10 = (int32_t)(r * 10.0f + 0.5f);
    t[0] = 0;
    if (r >= 999.0f)
        text_cat(t, "LIMIT");
    else if (r10 <= 10)
        text_cat(t, "OFF");
    else {
        if (r10 % 10)
            tenths_text(r10, t);
        else
            int_text(r10 / 10, t);
        text_cat(t, ":1");
    }
}
static void mb_value(int i, char *t)
{
    brk_mbc_t *m = chm(ui.fx_focus % BRK_FX_SLOTS);
    float *v;
    i &= 3;
    t[0] = 0;
    if (FXPG == MBP_GAIN && i == 3) {
        text_cat(t, m->solo && m->solo <= MB_BANDS ? MB_BAND_NAME[m->solo - 1u] : "OFF");
        return;
    }
    v = mb_knob_val(m, i);
    if (FXPG == MBP_GAIN)
        db_text(brk_mb_db24(*v), t);
    else if (FXPG == MBP_XOVER) {
        if (i == 0)
            hz_text(brk_mb_xlo_hz(*v), t);
        else if (i == 1)
            hz_text(brk_mb_xhi_hz(*v), t);
        else if (i == 2) {               /* (a width: no sign) */
            if (*v < 0.01f)
                text_cat(t, "HARD");
            else {
                tenths_text((int32_t)(brk_mb_knee_db(*v) * 10.0f + 0.5f), t);
                text_cat(t, "DB");
            }
        } else
            db_text(brk_mb_db24(*v), t);
    } else if (i == 0)
        db_text(brk_mb_thr_db(*v), t);
    else if (i == 1)
        ratio_text(brk_mb_ratio(*v), t);
    else
        ms_text(i == 2 ? brk_mb_att_ms(*v) : brk_mb_rel_ms(*v), t);
}
static void mb_knob_turn(int i, int32_t d)
{
    brk_mbc_t *m = chm(ui.fx_focus % BRK_FX_SLOTS);
    char t[16], n[24];
    i &= 3;
    if (FXPG == MBP_GAIN && i == 3)
        m->solo = (uint8_t)clamp((int32_t)m->solo + (d > 0 ? 1 : -1), 0, MB_BANDS);
    else {
        float *v = mb_knob_val(m, i);
        *v = knob_f(*v, d, MB_STEP[FXPG % NMBP][i], 0.0f, 1.0f);
    }
    mb_value(i, t);
    n[0] = 0;
    if (FXPG >= MBP_LOW && FXPG <= MBP_HIGH) {   /* "LOW RATIO" */
        text_cat(n, MB_BAND_NAME[FXPG - MBP_LOW]);
        text_cat(n, " ");
    } else if (FXPG == MBP_GAIN && i < 3)
        text_cat(n, "GAIN ");
    text_cat(n, mb_knob_name(i));
    app_say(n, t);
    ui.redraw |= RG_BLOCKS;
    changed();
}
/* ------------------------------------------- the other effects' MORE and MOD --- */
/* (PRD A-49b) every other effect has three parts: MAIN (its settings, as always), MORE (brk_fxx_t x[0..3]: XK) and
 * MOD (x[4..7]: a modulator on one of its settings). SELECT walks them, then on to the next slot (A-49c) */
enum { XP_MAIN, XP_MORE, XP_MOD, NXP };
static const char *const XP_NAME[NXP] = {"MAIN", "MORE", "MOD"};
enum { XU_PCT, XU_HZ, XU_DB, XU_CH, XU_MS, XU_DEG, XU_Q, XU_HZF, XU_MSL };
/* each effect's MORE knobs, one after another (XK_AT: where each effect's start; the next one's start ends it): a
 * name, its unit, the choices' count, OFF at an end (1: at 0, 2: at 1), then its range (lo, hi) or its choices */
typedef struct {
    const char *name;
    uint8_t unit, n, off;
    union { float r[2]; const char *const *ch; } u;
} xk_t;
static const char *const CH_SLOPE[2] = {"12 DB", "24 DB"}, *const CH_DSHAPE[4] = {"SOFT", "TUBE", "HARD", "FOLD"};
static const char *const CH_RATIO[8] = {"1.5:1", "2:1", "3:1", "4:1", "6:1", "8:1", "12:1", "20:1"};
static const char *const CH_WAVE[3] = {"SINE", "TRI", "SQUARE"}, *const CH_RMODE[2] = {"RING", "AM"};
static const char *const CH_TAPE[4] = {"VINTAGE", "WARM", "CRUNCH", "DUST"};
static const char *const CH_TSHAPE[4] = {"SINE", "TRI", "SQUARE", "SAW"};
static const char *const CH_BGTRIG[BG_TRIGS] = {"LEVEL", "DUCK", "STEP", "SLICE"};
static const char *const CH_BGSCOPE[BG_SCOPES] = {"ALL", "BAND", "BELOW", "ABOVE"};
static const xk_t XK[] = {
    {"DRIVE", XU_PCT, 0, 0, {{0}}},
    {"SLOPE", XU_CH, 2, 0, {.ch = CH_SLOPE}},
    {"SPREAD", XU_PCT, 0, 0, {{0}}},
    {"TONE", XU_HZ, 0, 2, {.r = {1000.0f, 20000.0f}}},
    {"DITHER", XU_PCT, 0, 0, {{0}}},
    {"SHAPE", XU_CH, 4, 0, {.ch = CH_DSHAPE}},
    {"BIAS", XU_PCT, 0, 0, {{0}}},
    {"LOW CUT", XU_HZ, 0, 1, {.r = {20.0f, 800.0f}}},
    {"RATIO", XU_CH, 8, 0, {.ch = CH_RATIO}},
    {"MAKE-UP", XU_DB, 0, 0, {.r = {0.0f, 12.0f}}},
    {"SC HPF", XU_HZ, 0, 1, {.r = {20.0f, 300.0f}}},
    {"DELAY", XU_MS, 0, 0, {.r = {0.2f, 2.7f}}},
    {"SPREAD", XU_DEG, 0, 0, {.r = {0.0f, 180.0f}}},
    {"SYNC", XU_CH, BRK_FLSYNCS, 0, {.ch = BRK_FLSYNC_NAME}},
    {"WAVE", XU_CH, 3, 0, {.ch = CH_WAVE}},
    {"MODE", XU_CH, 2, 0, {.ch = CH_RMODE}},
    {"SHAPE", XU_CH, 4, 0, {.ch = CH_TSHAPE}},
    {"SMOOTH", XU_PCT, 0, 0, {{0}}},
    {"WIDTH", XU_PCT, 0, 0, {{0}}},
    {"LOW CUT", XU_HZ, 0, 1, {.r = {20.0f, 600.0f}}},
    {"MOD", XU_PCT, 0, 0, {{0}}},
    {"DIFFUSE", XU_PCT, 0, 0, {{0}}},
    {"WIDTH", XU_PCT, 0, 0, {{0}}},
    {"LOW CUT", XU_HZ, 0, 1, {.r = {20.0f, 1000.0f}}},
    {"DUCK", XU_PCT, 0, 0, {{0}}},
    {"LOW F", XU_HZ, 0, 0, {.r = {40.0f, 400.0f}}},
    {"MID Q", XU_Q, 0, 0, {.r = {0.3f, 4.0f}}},
    {"HIGH F", XU_HZ, 0, 0, {.r = {2000.0f, 16000.0f}}},
    {"LEVEL", XU_DB, 0, 0, {.r = {-12.0f, 12.0f}}},
    {"FLUTTER", XU_PCT, 0, 0, {{0}}},
    {"WOW RATE", XU_HZF, 0, 0, {.r = {0.1f, 3.0f}}},
    {"HISS", XU_PCT, 0, 0, {{0}}},
    {"CHARACTER", XU_CH, 4, 0, {.ch = CH_TAPE}},
    {"BIAS", XU_PCT, 0, 0, {{0}}},
    {"OUTPUT", XU_DB, 0, 0, {.r = {-12.0f, 0.0f}}},
    {"RANGE", XU_DB, 0, 0, {.r = {0.0f, -60.0f}}},
    {"ATTACK", XU_MSL, 0, 0, {.r = {0.1f, 30.0f}}},
    {"RELEASE", XU_MSL, 0, 0, {.r = {5.0f, 1000.0f}}},
    {"TRIGGER", XU_CH, BG_TRIGS, 0, {.ch = CH_BGTRIG}},
};
static const uint8_t XK_AT[BRK_NFXT + 1] = {0, 0, 3, 5, 8, 11, 14, 16, 18, 22, 25, 29, 33, 33, 35, 39};
static const xk_t *xk(uint32_t ty, int i)   /* effect ty's MORE knob i, 0 for none */
{
    uint32_t a = XK_AT[ty % BRK_NFXT] + (uint32_t)(i & 3);
    return a < XK_AT[ty % BRK_NFXT + 1u] ? &XK[a] : 0;
}
/* MOD's knobs: RATE, DEPTH, TARGET (K4 stays the slot's MIX; PRESETS turns the SHAPE: PRD A-49c) */
static const char *const MODK[3] = {"RATE", "DEPTH", "TARGET"};
static uint32_t x_idx(int i)             /* knob i's extra on MORE (x[0..3]) or MOD (RATE, DEPTH, TARGET) */
{
    i &= 3;
    if (FXPG == XP_MORE && usl(fxk())->type == FXT_BGATE)
        return i ? (uint32_t)i - 1u : 0u;   /* RANGE is p[2]; MAIN owns GATES, so MORE uses attack/release/trigger */
    return FXPG != XP_MOD ? (uint32_t)i : i == 2 ? FXX_TARGET : FXX_RATE + (uint32_t)i;
}
/* K4 on MORE or MOD: the slot's MIX (as on MAIN), but for the two effects with a fourth MORE setting (REVERB
 * DIFFUSE, EQ LEVEL) on MORE */
static int x_mixk(int i)
{
    return (i & 3) == 3 && (FXPG == XP_MOD || !xk(usl(fxk())->type, 3));
}

static uint32_t fx_npages(uint32_t t) { return t == FXT_EMPTY || t == FXT_DELAY ? 1u : t == FXT_MBCOMP ? NMBP : NXP; }
static brk_fxx_t *fxx_of(uint32_t k)     /* slot k's extras, its effect's defaults if they were another's */
{
    brk_fxx_t *x = uxx(k);
    if (x->type != usl(k)->type)
        brk_fxx_defaults(x, usl(k)->type);
    return x;
}
static int x_detail(uint32_t slot)       /* the focused slot (not an MB COMP) on MORE or MOD */
{
    uint32_t t = usl(slot)->type;
    return slot == fxk() && t != FXT_MBCOMP && t != FXT_EMPTY && FXPG && FXPG < NXP;
}
static const char *fx_part_name(void)    /* the focused slot's part past its first, for the tabs ("" on the first) */
{
    uint32_t t = usl(fxk())->type;
    if (dub_chain(fxk()))
        return DUB_PAGE_NAME[FXPG < DUB_NPAGES ? FXPG : DUB_CORE];
    return !FXPG ? "" : t == FXT_MBCOMP ? MBP_NAME[FXPG % NMBP] : XP_NAME[FXPG % NXP];
}
static const char *base_param_name(uint32_t slot, int i);
static const char *x_name(int i)
{
    const xk_t *k = xk(usl(fxk())->type, i);
    return FXPG == XP_MOD ? (i & 3) < 3 ? MODK[i & 3] : "" : k ? k->name : "";
}
static void x_value(int i, char *t)
{
    uint32_t ty = usl(fxk())->type % BRK_NFXT;
    const brk_fxslot_t *sl = usl(fxk());
    const brk_fxx_t *x = fxx_of(fxk());
    const xk_t *k = xk(ty, i);
    float v = x->x[x_idx(i)], f, lo, hi;
    t[0] = 0;
    if (FXPG == XP_MOD) {
        i &= 3;
        if (i == 0)
            text_cat(t, BRK_MOD_DIV_NAME[brk_idx(v, BRK_MOD_DIVS)]);
        else if (i == 2)
            text_cat(t, base_param_name(fxk(), (int)brk_idx(v, 4u)));
        else if (v > 0.49f && v < 0.51f)
            text_cat(t, "OFF");
        else {
            if (v > 0.5f)
                text_cat(t, "+");
            pct_text((v - 0.5f) * 2.0f, t + (v > 0.5f));
        }
        return;
    }
    if (ty == FXT_BGATE && FXPG == XP_MORE && i == 0) {
        db_text((float)(int32_t)(brk_bg_range_db(sl->p[2]) - 0.5f), t);
        return;
    }
    if (!k)
        return;
    if ((k->off == 1u && v < 0.005f) || (k->off == 2u && v > 0.99f)) {
        text_cat(t, "OFF");
        return;
    }
    lo = k->u.r[0];
    hi = k->u.r[1];
    f = lo + (hi - lo) * v;              /* (linear; the log ones below) */
    switch (k->unit) {
    case XU_HZ: hz_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t); break;
    case XU_HZF: hundredths_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t); text_cat(t, "HZ"); break;
    case XU_Q: text_cat(t, "Q "); hundredths_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t + 2); break;
    case XU_DB: db_text(f, t); break;
    case XU_CH: text_cat(t, k->u.ch[brk_idx(v, k->n)]); break;
    case XU_MS: ms_text(f, t); break;
    case XU_MSL: ms_text(lo * brk_exp2f(v * brk_log2f(hi / lo)), t); break;
    case XU_DEG: int_text((int32_t)(f + 0.5f), t); text_cat(t, " DEG"); break;
    default: pct_text(v, t); break;
    }
}
static void x_knob_turn(int i, int32_t d)
{
    uint32_t ty = usl(fxk())->type % BRK_NFXT, j = x_idx(i);
    brk_fxslot_t *sl = usl(fxk());
    brk_fxx_t *x = fxx_of(fxk());
    const xk_t *k = xk(ty, i);
    static const uint8_t MODN[4] = {BRK_MOD_DIVS, 0, 4, 0};
    uint32_t n = FXPG == XP_MOD ? MODN[i & 3] : k && k->unit == XU_CH ? k->n : 0u;
    char t[16];
    if (FXPG == XP_MORE && !k)
        return;
    if (ty == FXT_BGATE && FXPG == XP_MORE && i == 0) {
        sl->p[2] = knob_f(sl->p[2], d, 1.0f / 60.0f, 0.0f, 1.0f);
        x_value(i, t);
        app_say(x_name(i), t);
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    x->x[j] = knob_f(x->x[j], d, n ? 1.0f / (float)(n - 1u) : 0.02f, 0.0f, 1.0f);
    x_value(i, t);
    app_say(x_name(i), t);
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* ------------------------------------------- the FX page as one list (A-49c) --- */
/* The FX page is an accordion of the chain's four slots: a slot on is open (its parts: MAIN MORE MOD, an MB COMP's
 * six), a slot bypassed or empty is folded to one line. SELECT walks one list: CHAIN (K1-K4: each slot's MIX),
 * then each slot and, when it is open, its parts; the list stops at its ends. FX again: the next slot */
static uint32_t fx_open(uint32_t k)      /* chain slot k on (and an effect in it): open */
{
    const brk_fxslot_t *sl = chs(k);
    return sl->on && sl->type != FXT_EMPTY;
}
static uint32_t chain_k(uint32_t i)      /* CHAIN's knob i: slot i; SEL held, K1 and K2 are slots 5 and 6 (A-49i) */
{
    return ui.btn & 1u << B_SEL && i < BRK_FX_SLOTS - BRK_FX_SAVED ? BRK_FX_SAVED + i : i & 3u;
}
static uint32_t fx_nstops(uint32_t k)
{
    return fx_open(k) ? (*chs(k)).type == FXT_DELAY ? DUB_NPAGES : fx_npages((*chs(k)).type) : 1u;
}
static void fx_walk(int32_t d)           /* SELECT on the FX page: d stops along the list */
{
    int32_t n = d < 0 ? -d : d;
    while (n--) {
        if (ui.fx_chain) {
            if (d < 0)
                break;
            ui.fx_chain = 0u;
            ui.fx_focus = 0u;
            ui.fx_page = 0u;
        } else if (d > 0) {
            if (ui.fx_page + 1u < fx_nstops(ui.fx_focus))
                ui.fx_page++;
            else if ((ui.fx_focus % BRK_FX_SLOTS) < BRK_FX_SLOTS - 1u) {
                ui.fx_focus = (uint8_t)((ui.fx_focus % BRK_FX_SLOTS) + 1u);
                ui.fx_page = 0u;
            } else
                break;
        } else if (ui.fx_page)
            ui.fx_page--;
        else if (ui.fx_focus % BRK_FX_SLOTS) {
            ui.fx_focus = (uint8_t)((ui.fx_focus % BRK_FX_SLOTS) - 1u);
            ui.fx_page = (uint8_t)(fx_nstops(ui.fx_focus) - 1u);
        } else
            ui.fx_chain = 1u;
    }
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void fx_next_slot(void)           /* FX again on the FX page: the next slot (from CHAIN the first), its head */
{
    ui.fx_focus = (uint8_t)(ui.fx_chain ? 0u : (ui.fx_focus + 1u) % BRK_FX_SLOTS);
    ui.fx_chain = 0u;
    ui.fx_page = 0u;
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

static const char *fx_param_name(uint32_t slot, int i)
{
    if (dub_chain(slot) && i >= 0 && i < 4)
        return dub_knob_name(i);
    if (mb_detail(slot))
        return mb_knob_name(i);
    if (x_detail(slot) && !x_mixk(i))
        return x_name(i);
    return base_param_name(slot, i);
}
static uint32_t bg_trig(uint32_t slot)   /* a BAND GATE's trigger (BG_*) */
{
    return brk_idx(fxx_of(slot)->x[2], BG_TRIGS);
}
static const char *base_param_name(uint32_t slot, int i)   /* its MAIN part's */
{
    const brk_fxslot_t *sl = usl(slot);
    if (sl->type == FXT_BGATE && i == 0 && bg_trig(slot) >= BG_STEP)   /* (STEP: its pattern; SLICE: the role) */
        return bg_trig(slot) == BG_STEP ? "PATTERN" : "ROLE";
    if (i == 3)
        return sl->type == FXT_EMPTY ? "" : sl->type == FXT_DELAY ? "SEND" : sl->type == FXT_EQ ? "FREQ" : "MIX";
    if (sl->type == FXT_BGATE && i == 2)
        return "GATES";
    if (sl->type == FXT_DELAY && slot >= BRK_FX_SLOTS)   /* (a black key's DELAY: a send into the DUB) */
        return "";
    return FXP_NAME[sl->type < BRK_NFXT ? sl->type : 0][i & 3];
}

static void fx_value(uint32_t slot, int i, char *t)
{
    const brk_fxslot_t *sl = usl(slot);
    float v = i == 3 ? sl->mix : sl->p[i & 3];
    t[0] = 0;
    if (dub_chain(slot) && i >= 0 && i < 4) {
        dub_value(slot, i, t);
        return;
    }
    if (mb_detail(slot)) {
        mb_value(i, t);
        return;
    }
    if (x_detail(slot) && !x_mixk(i)) {
        x_value(i, t);
        return;
    }
    if (sl->type == FXT_EMPTY || !fx_param_name(slot, i)[0])
        return;
    if (i == 3) {
        if (sl->type == FXT_EQ)          /* the EQ's K4: the mid's frequency */
            hz_text(200.0f * brk_exp2f(v * 4.64f), t);
        else
            pct_text(v, t);
        return;
    }
    if (sl->type == FXT_BGATE && i == 2) {
        text_cat(t, CH_BGSCOPE[brk_idx(fxx_of(slot)->x[3], BG_SCOPES)]);
        return;
    }
    switch (sl->type * 4 + i) {
    case FXT_EQ * 4 + 0:
    case FXT_EQ * 4 + 1:
    case FXT_EQ * 4 + 2: {               /* -12 .. +12 dB, flat in the middle */
        float db = (v - 0.5f) * 24.0f;
        if (db > -0.25f && db < 0.25f)
            text_cat(t, "0 DB");
        else
            signed_tenths(db, "DB", t);
        return;
    }
    case FXT_TAPE * 4 + 0: int_text((int32_t)(v * 24.0f + 0.5f), t); text_cat(t, " DB"); return;
    case FXT_CLIP * 4 + 0: text_cat(t, "+"); int_text((int32_t)(v * 24.0f + 0.5f), t + 1); text_cat(t, " DB"); return;
    case FXT_CLIP * 4 + 1: text_cat(t, v < 0.34f ? "SOFT " : v < 0.67f ? "MID " : "HARD ");
        {
            char d[8];
            pct_text(v, d);
            text_cat(t, d);
        }
        return;
    case FXT_CLIP * 4 + 2:
        if (v < 0.005f)
            text_cat(t, "0 DB");
        else
            signed_tenths(-v * 12.0f, "DB", t);
        return;
    case FXT_MBCOMP * 4 + 0:
    case FXT_MBCOMP * 4 + 1:
    case FXT_MBCOMP * 4 + 2: {           /* its amount as the band's ratio */
        int32_t r10 = (int32_t)((1.0f + 7.0f * v) * 10.0f + 0.5f);
        if (r10 <= 10)
            text_cat(t, "OFF");
        else {
            tenths_text(r10, t);
            text_cat(t, ":1");
        }
        return;
    }
    case FXT_BGATE * 4 + 0:
        if (bg_trig(slot) == BG_STEP)
            text_cat(t, BRK_BG_PAT_NAME[brk_idx(v, BRK_BG_PATS)]);
        else if (bg_trig(slot) == BG_SLICE)
            text_cat(t, BRK_BG_ROLE_NAME[brk_idx(v, BRK_BG_ROLES)]);
        else
            db_text((float)(int32_t)(brk_bg_thr_db(v) - 0.5f), t);
        return;
    case FXT_BGATE * 4 + 1: hz_text(brk_bg_key_hz(v), t); return;
    case FXT_BGATE * 4 + 2: db_text((float)(int32_t)(brk_bg_range_db(v) - 0.5f), t); return;
    case FXT_FILTER * 4 + 0: hz_text(30.0f * brk_exp2f(v * 9.06f), t); return;
    case FXT_FILTER * 4 + 2: text_cat(t, v < 0.33f ? "LP" : v < 0.67f ? "BP" : "HP"); return;
    case FXT_CRUNCH * 4 + 0: int_text((int32_t)(16.0f - 14.0f * v + 0.5f), t); text_cat(t, " BIT"); return;
    case FXT_CRUNCH * 4 + 1: hz_text(44100.0f * brk_exp2f(-v * 5.46f), t); return;
    case FXT_DRIVE * 4 + 0: times_text(1.0f + 29.0f * v * v, t); return;
    case FXT_PUNCH * 4 + 1: tenths_text((int32_t)((0.1f + 29.9f * v * v) * 10.0f + 0.5f), t); text_cat(t, "MS"); return;
    case FXT_PUNCH * 4 + 2: int_text((int32_t)(20.0f + 480.0f * v + 0.5f), t); text_cat(t, "MS"); return;
    case FXT_FLANGER * 4 + 0: hundredths_text(0.02f * brk_exp2f(v * 9.0f), t); text_cat(t, "HZ"); return;
    case FXT_FLANGER * 4 + 2: {
        int32_t x = (int32_t)((2.0f * v - 1.0f) * 90.0f + (v < 0.5f ? -0.5f : 0.5f));
        t[0] = x > 0 ? '+' : x < 0 ? '-' : 0;
        t[1] = 0;
        int_text(x < 0 ? -x : x, t + (x != 0));
        text_cat(t, "%");
        return;
    }
    case FXT_RING * 4 + 0: hz_text(20.0f * brk_exp2f(v * 6.64f), t); return;
    case FXT_REVERB * 4 + 1: text_cat(t, v < 0.34f ? "BRIGHT " : v < 0.67f ? "WARM " : "DARK ");
        {
            char d[8];
            pct_text(v, d);
            text_cat(t, d);
        }
        return;
    case FXT_REVERB * 4 + 2: int_text((int32_t)(v * 60.0f + 0.5f), t); text_cat(t, "MS"); return;
    case FXT_DELAY * 4 + 0: {
        uint32_t d = (uint32_t)(v * (float)(BRK_DLY_DIVS - 1u) + 0.5f);
        text_cat(t, BRK_DLY_DIV_NAME[d < BRK_DLY_DIVS ? d : 0u]);
        return;
    }
    case FXT_DELAY * 4 + 1: pct_text(v * 0.95f, t); return;
    case FXT_TREMOLO * 4 + 0: {
        uint32_t d = (uint32_t)(v * (float)(BRK_TREM_DIVS - 1u) + 0.5f);
        text_cat(t, BRK_TREM_DIV_NAME[d < BRK_TREM_DIVS ? d : 0u]);
        return;
    }
    default:
        pct_text(v, t);
        return;
    }
}

static uint8_t cc_sent;                  /* this turn went out as a chain slot's CC */
static void fx_knob_turn(uint32_t slot, int i, int32_t d)
{
    brk_fxslot_t *sl = usl(slot);
    char t[16];
    float step = 0.02f;
    if (dub_chain(slot)) {
        brk_dub_params_t dp, *p = &dp;
        if (i < 0 || i > 3)
            return;
        if (FXPG == DUB_PRESET_PAGE) {
            int32_t id;
            if (i)
                return;
            undo_mark_fx(UNDO_FX_EDIT, slot);
            id = ((int32_t)set.dub_preset[slot] + d) % (int32_t)BRK_DUB_PRESETS;
            if (id < 0)
                id += BRK_DUB_PRESETS;
            dub_load_preset(slot, (uint32_t)id);
            app_say("PRESET", BRK_DUB_PRESET_NAME[id]);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            changed();
            return;
        }
        undo_mark_fx(UNDO_FX_EDIT, slot);
        dub_get(slot, p);
        switch (FXPG) {
        case DUB_CORE:
            if (i == 0) {
                int32_t pos = p->division < BRK_DLY_DIVS ? (int32_t)BRK_DUB_MS_COUNT + p->division :
                              p->division < BRK_DUB_DIV_CHOICES ? (int32_t)p->division - BRK_DLY_DIVS :
                              (int32_t)BRK_DUB_MS_COUNT;
                pos = clamp(pos + d, 0, (int32_t)BRK_DUB_DIV_CHOICES - 1);
                p->division = (uint8_t)(pos < (int32_t)BRK_DUB_MS_COUNT ? (int32_t)BRK_DLY_DIVS + pos :
                                        pos - (int32_t)BRK_DUB_MS_COUNT);
            }
            else if (i == 1) p->feedback = knob_f(p->feedback, d, 0.02f, 0.0f, 0.98f);
            else if (i == 2) p->tone = knob_f(p->tone, d, 0.02f, 0.0f, 1.0f);
            else p->mix = knob_f(p->mix, d, 0.02f, 0.0f, 1.0f);
            break;
        case DUB_COLOR:
            if (i == 0) p->drive = knob_f(p->drive, d, 0.02f, 0.0f, 1.0f);
            else if (i == 1) p->width = knob_f(p->width, d, 0.02f, 0.0f, 1.0f);
            else if (i == 2) p->filter_mode = (uint8_t)clamp((int32_t)p->filter_mode + d, 0, 2);
            else p->cutoff = knob_f(p->cutoff, d, 0.02f, 0.0f, 1.0f);
            break;
        case DUB_MOTION:
            if (i == 0) p->mod_rate = knob_f(p->mod_rate, d, 0.02f, 0.0f, 1.0f);
            else if (i == 1) p->mod_depth = knob_f(p->mod_depth, d, 0.02f, 0.0f, 1.0f);
            else if (i == 2) p->feedback_pan = knob_f(p->feedback_pan, d, 0.02f, 0.0f, 1.0f);
            else p->freeze = (uint8_t)!p->freeze;
            break;
        default:
            if (i == 0) p->safe = (uint8_t)!p->safe;
            else if (i == 1) p->input = knob_f(p->input, d, 0.02f, 0.0f, 1.0f);
            else if (i == 2) p->output = knob_f(p->output, d, 0.02f, 0.0f, 1.0f);
            else p->duck = knob_f(p->duck, d, 0.02f, 0.0f, 1.0f);
            break;
        }
        dub_put(slot, p);
        if (FXPG == DUB_CORE) {          /* (CORE: the legacy CC, as any chain slot's) */
            midi_send3(0xB0u, fx_cc_num(slot, (uint32_t)i),
                       (uint32_t)((i == 3 ? sl->mix : sl->p[i]) * 127.0f + 0.5f), MO_CC);
            cc_sent = 1u;
        }
        dub_value(slot, i, t);
        app_say(dub_knob_name(i), t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    if (i >= 0 && i <= 3 && mb_detail(slot)) {
        if (slot < BRK_FX_SLOTS) undo_mark_fx(UNDO_FX_EDIT, slot);
        mb_knob_turn(i, d);
        return;
    }
    if (i >= 0 && i <= 3 && x_detail(slot) && !x_mixk(i)) {
        if (slot < BRK_FX_SLOTS) undo_mark_fx(UNDO_FX_EDIT, slot);
        x_knob_turn(i, d);
        return;
    }
    if (sl->type == FXT_EMPTY || i < 0 || i > 3 || !fx_param_name(slot, i)[0])
        return;
    if (slot < BRK_FX_SLOTS) undo_mark_fx(UNDO_FX_EDIT, slot);
    if (i == 3)
        sl->mix = knob_f(sl->mix, d, 0.02f, 0.0f, 1.0f);
    else {
        if (sl->type == FXT_FILTER && i == 2)
            step = 0.5f;                 /* LP, BP, HP */
        else if (sl->type == FXT_TREMOLO && i == 0)
            step = 1.0f / (float)(BRK_TREM_DIVS - 1u);
        else if (sl->type == FXT_DELAY && i == 0)
            step = 1.0f / (float)(BRK_DLY_DIVS - 1u);
        else if (sl->type == FXT_BGATE && i == 2)   /* GATES: ALL, BAND, BELOW, ABOVE */
            step = 1.0f / (float)(BG_SCOPES - 1u);
        else if (sl->type == FXT_BGATE && i == 0)   /* 1 dB; or the next pattern, the next role */
            step = i == 0 && bg_trig(slot) == BG_STEP ? 1.0f / (float)(BRK_BG_PATS - 1u)
                   : bg_trig(slot) == BG_SLICE ? 1.0f / (float)(BRK_BG_ROLES - 1u) : 1.0f / 60.0f;
        if (sl->type == FXT_BGATE && i == 2)
            fxx_of(slot)->x[3] = knob_f(fxx_of(slot)->x[3], d, step, 0.0f, 1.0f);
        else
            sl->p[i] = knob_f(sl->p[i], d, step, 0.0f, 1.0f);
    }
    if (slot < BRK_FX_SLOTS) {           /* a chain slot's: its CC out (24 + 4 x slot + knob; 5, 6: 102 + ...), not K's */
        midi_send3(0xB0u, fx_cc_num(slot, (uint32_t)i),
                   (uint32_t)((i == 3 ? sl->mix : sl->type == FXT_BGATE && i == 2 ? fxx_of(slot)->x[3] : sl->p[i]) *
                              127.0f + 0.5f), MO_CC);
        cc_sent = 1u;
    }
    fx_value(slot, i, t);
    app_say(fx_param_name(slot, i), t);
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* CC 24..39 (102..109: 16 + ...) in: chain slot i / 4's setting i % 4 (SET 1..3, MIX) to v / 127; applied and shown at
 * the next frame */
static uint8_t fx_cc_at;                 /* 1 + the last one come in (0: none since the frame) */
static void midi_fx_cc(uint32_t i, uint32_t v)
{
    brk_fxslot_t *sl = chs(i / 4u);
    uint32_t k = i % 4u;
    float f = (float)v * (1.0f / 127.0f);
    if (sl->type == FXT_EMPTY)
        return;
    undo_mark_fx(UNDO_FX_EDIT, i / 4u);
    if (k == 3u)
        sl->mix = f;
    else if (sl->type == FXT_BGATE && k == 2u)
        chx(i / 4u)->x[3] = f;
    else
        sl->p[k] = f;
    fx_cc_at = (uint8_t)(i + 1u);
}
static void fx_cc_frame(void)            /* (input, each frame) */
{
    char t[16];
    uint32_t i = fx_cc_at - 1u;
    if (!fx_cc_at)
        return;
    fx_cc_at = 0u;
    pct_text(i % 4u == 3u ? (*chs(i / 4u)).mix : (*chs(i / 4u)).p[i % 4u], t);
    app_say(base_param_name(i / 4u, (int)(i % 4u)), t);
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* PRESETS on the FX page: the focused slot's effect, through the library (EMPTY first), with its own starting
 * settings, on at once; a DUB's preset is on its PRESET part, K1 */
static void fx_type_turn(int32_t d, int sel)
{
    uint32_t k = fxk(), pad = k >= BRK_FX_SLOTS;
    brk_fxslot_t *sl = usl(k);
    int32_t t = clamp((int32_t)sl->type + (d > 0 ? 1 : -1), 0, BRK_NFXT - 1);
    char n[16];
    if (!dub_chain(k) && x_detail(k) && FXPG == XP_MOD) { /* MOD: PRESETS turns its SHAPE */
        brk_fxx_t *x = fxx_of(k);
        uint32_t s = brk_idx(x->x[FXX_SHAPE], BRK_MOD_SHAPES);
        s = (uint32_t)clamp((int32_t)s + (d > 0 ? 1 : -1), 0, BRK_MOD_SHAPES - 1);
        if (!pad) undo_mark_fx(UNDO_FX_EDIT, k);
        x->x[FXX_SHAPE] = (float)s * (1.0f / (float)(BRK_MOD_SHAPES - 1u));
        app_say("SHAPE", BRK_MOD_SHAPE_NAME[s]);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        changed();
        return;
    }
    if (ui.page == PG_FX && ui.fx_chain) {   /* CHAIN: SELECT into a slot first */
        app_say("FX", "CHAIN");
        return;
    }
    if (pad && t == FXT_MBCOMP)          /* (MB COMP is the chain's alone) */
        t = clamp(t + (d > 0 ? 1 : -1), 0, BRK_NFXT - 1);
    if (!pad && t == FXT_DELAY && dub_live_slot() >= 0 && (uint32_t)dub_live_slot() != k) {
        app_warn("SECOND DUB OFF", "CLEAR FIRST DUB"); /* clear or change the existing chain DUB */
        t = clamp(t + (d > 0 ? 1 : -1), 0, BRK_NFXT - 1);
    }
    if ((uint32_t)t == sl->type)
        return;
    if (!pad) undo_mark_fx(UNDO_FX_EDIT, k);
    brk_fx_slot_defaults(sl, (int)t);
    if (!pad && t == FXT_DELAY)
        dub_mirror_legacy(k);            /* (the slot's own DUB snapshot, as it was left) */
    sl->on = (uint8_t)(t != FXT_EMPTY);
    if (t == FXT_MBCOMP)                 /* an MB COMP put in: its detail from the start, at its AMOUNT */
        brk_mbc_defaults(chm(k));
    brk_fxx_defaults(uxx(k), (int)t);    /* its extras: the new effect's */
    FXPG = 0u;
    n[0] = 0;
    text_cat(n, pad ? "PAD " : "SLOT ");
    int_text((int32_t)(pad ? k - BRK_FX_SLOTS : k) + 1, n + (pad ? 4 : 5));
    app_say(n, fx_type_name((uint32_t)t));
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}

/* FX held + SELECT on the FX page: the focused slot moves along the chain (sel 0: the next or previous slot) */
static void fx_algo(int32_t d, uint32_t sel)
{
    uint32_t a = ui.fx_focus % BRK_FX_SLOTS, b = (a + (d > 0 ? 1u : BRK_FX_SLOTS - 1u)) % BRK_FX_SLOTS;
    char n[8];
    if (sel && ui.fx_chain)
        return;                          /* (CHAIN: no slot to move) */
    if (sel) {
        brk_fxslot_t tmp = (*chs(a));
        brk_mbc_t tm = (*chm(a));
        dub_q_t td = set.dub_snap[a];
        uint8_t tp = set.dub_preset[a];
        if ((d > 0 && a == BRK_FX_SLOTS - 1u) || (d < 0 && a == 0u))
            return;                      /* (the ends stay the ends) */
        ab_invalidate();               /* moving slots changes the A/B target; do not restore into the wrong slot */
        (*chs(a)) = (*chs(b));
        (*chs(b)) = tmp;
        (*chm(a)) = (*chm(b));         /* (an MB COMP's detail goes with it, and the extras) */
        (*chm(b)) = tm;
        {
            brk_fxx_t tx = (*chx(a));
            (*chx(a)) = (*chx(b));
            (*chx(b)) = tx;
        }
        set.dub_snap[a] = set.dub_snap[b];
        set.dub_snap[b] = td;
        set.dub_preset[a] = set.dub_preset[b];
        set.dub_preset[b] = tp;
        changed();
    } else
        FXPG = 0u;                 /* another slot: from its first part */
    ui.fx_focus = (uint8_t)b;
    int_text((int32_t)b + 1, n);
    if (sel)
        app_say("MOVED TO", n);
    else
        page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* an MB COMP band as it acts now (its amount of the detail's threshold and ratio): the threshold (dB), the slope
 * (1 - 1/ratio), the ratio, the knee (dB) */
typedef struct { float thr, slope, ratio, knee; } mb_eff_t;
static mb_eff_t mb_eff(uint32_t slot, uint32_t b)
{
    const brk_fxslot_t *sl = usl(slot);
    const brk_mbc_t *m = chm(slot);
    float amt = brk_clampf(sl->p[b % MB_BANDS], 0.0f, 1.0f);
    mb_eff_t e;
    e.thr = brk_mb_thr_db(m->thr[b]) * amt;
    e.ratio = 1.0f + (brk_mb_ratio(m->ratio[b]) - 1.0f) * amt;
    e.slope = 1.0f - 1.0f / e.ratio;
    e.knee = brk_mb_knee_db(m->knee);
    return e;
}

/* the bands' response at f Hz, each at its gain g[] now: the low's 2-pole low-pass and the high's 2-pole high-pass
 * (as the engine's SVFs at Q 0.5, analog), the mid what is left; the dry under it by the mix; in dB. *band: the band
 * giving most of it there */
static float mb_resp_db(float f, float flo, float fhi, const float *g, uint32_t solo, float mix, uint32_t *band)
{
    float w = f / flo, a = 1.0f - w * w, b = 2.0f * w, n = a * a + b * b;
    float v = f / fhi, c = 1.0f - v * v, e = 2.0f * v, m = c * c + e * e;
    float hr[3], hi[3], tr = 0.0f, ti = 0.0f, best = -1.0f;
    uint32_t k;
    hr[0] = a / n;                       /* 1 / (1 + jw)^2 */
    hi[0] = -b / n;
    hr[2] = -v * v * c / m;              /* (jv)^2 / (1 + jv)^2 */
    hi[2] = v * v * e / m;
    hr[1] = 1.0f - hr[0] - hr[2];        /* the mid: what the two leave */
    hi[1] = -hi[0] - hi[2];
    for (k = 0; k < MB_BANDS; k++) {
        float p = (hr[k] * hr[k] + hi[k] * hi[k]) * g[k] * g[k];
        if (solo && solo != k + 1u)
            continue;
        tr += g[k] * hr[k];
        ti += g[k] * hi[k];
        if (p > best) {
            best = p;
            *band = k;
        }
    }
    if (!solo) {                         /* the parallel mix */
        tr = 1.0f + (tr - 1.0f) * mix;
        ti *= mix;
    }
    return 3.0103f * brk_log2f(tr * tr + ti * ti + 1e-9f);
}

/* a row of chips along the top of a strip (the one chosen lit), and a word at the right */
static void fx_chips(const char *const *nm, uint32_t n, uint32_t sel, int32_t w, const char *st, uint16_t stc)
{
    uint32_t b;
    for (b = 0; b < n; b++) {
        int32_t cx = 2 + (int32_t)b * (w + 2), on = b == sel;
        cv_rect(cx, 0, w, 11, on ? C_HI : C_BLOCK);
        cv_text(cx + (w - text_w(&FONT_T, nm[b])) / 2, 0, &FONT_T, nm[b], on ? C_BLACK : C_GRAY);
    }
    if (st)
        cv_text(237 - text_w(&FONT_T, st), 0, &FONT_T, st, stc);
}

static const char *const PAD_TO_NAME[PAD_TO_N] = {"MIX", "LAYER", "BREAK"};   /* an effect pad's TARGET (LY-035) */
static const char *const SLOT_NUM[BRK_FX_SLOTS] = {"1", "2", "3", "4", "5", "6"};   /* (the FX page's chain, the tabs: main.c) */

static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

/* the FX page with an MB COMP focused (PRD A-49a). Above: its parts as tabs, then the spectrum 20 Hz .. 20 kHz split
 * in its three bands, the curve the sound goes through right now (each band at its reduction: it dips as the band is
 * pressed), the splits marked. Below: each band's in / out curve (threshold, ratio, knee) with its level riding it as
 * a dot, its level in, its reduction (a peak held a second), its ratio, threshold and gain */
#define MB_X(f) ((int32_t)(brk_log2f((f) * 0.05f) * (239.0f / 9.9658f) + 0.5f))   /* 20 Hz .. 20 kHz on 0..239 */
static void draw_mbcomp(uint32_t now)
{
    uint32_t k = ui.fx_focus % BRK_FX_SLOTS, b, solo;
    const brk_fxslot_t *sl = chs(k);
    const brk_mbc_t *m = chm(k);
    float gr[MB_BANDS], lvl[MB_BANDS], g[MB_BANDS], g_rest[MB_BANDS], grdb[MB_BANDS], flo, fhi;
    mb_eff_t e[MB_BANDS];
    int32_t x, xlo, xhi, py = 0, focus = FXPG >= MBP_LOW && FXPG <= MBP_HIGH ? FXPG - MBP_LOW : -1;
    char t[16];
    solo = m->solo <= MB_BANDS ? m->solo : 0u;
    brk_fx_mb_meter(k, gr, lvl);
    flo = brk_mb_xlo_hz(m->xlo);
    fhi = brk_mb_xhi_hz(m->xhi);
    xlo = MB_X(flo);
    xhi = MB_X(fhi);
    for (b = 0; b < MB_BANDS; b++) {
        e[b] = mb_eff(k, b);
        g_rest[b] = brk_exp2f((brk_mb_db24(m->gain[b]) + brk_mb_db24(m->out)) * 0.16610f);
        g[b] = gr[b] * g_rest[b];
        grdb[b] = gr[b] < 0.9995f ? -6.0206f * brk_log2f(gr[b] > 0.001f ? gr[b] : 0.001f) : 0.0f;
        if (grdb[b] >= ui.mb_hold[b] || now - ui.mb_hold_t[b] > 1000u) {   /* the peak, held a second */
            ui.mb_hold[b] = grdb[b];
            ui.mb_hold_t[b] = now;
        }
    }

    /* ---- above: the parts, the spectrum */
    cv_begin(240, 52, C_BLACK);
    fx_chips(MBP_TAB, NMBP, FXPG, 30, !sl->on ? "BYPASS" : solo ? "SOLO" : "ON",
             !sl->on ? C_DIM : solo ? MB_COL(solo - 1u) : C_HI);
    for (b = 0; b < MB_BANDS; b++)       /* LOW MID HIGH: each its colour under it (the chosen one filled in it) */
        if (sl->on) {
            int32_t cx = 2 + (int32_t)(MBP_LOW + b) * 32;
            if (FXPG == (int)(MBP_LOW + b)) {
                cv_rect(cx, 0, 30, 11, MB_COL(b));
                cv_text(cx + (30 - text_w(&FONT_T, MBP_TAB[MBP_LOW + b])) / 2, 0, &FONT_T, MBP_TAB[MBP_LOW + b], C_BLACK);
            } else
                cv_rect(cx, 10, 30, 1, MB_COL(b));
        }
    for (x = 0; x < 3; x++) {            /* 100 Hz, 1 kHz, 10 kHz: faint marks */
        int32_t gx = MB_X(x == 0 ? 100.0f : x == 1 ? 1000.0f : 10000.0f), y;
        for (y = 13; y < 41; y += 3)
            cv_rect(gx, y, 1, 1, C_LINE);
    }
    for (x = 0; x < 240; x++) {          /* 1 px a dB, +4 .. -23 (0 dB on row 17): where it rests (dotted: each band's
                                          * GAIN and the OUTPUT), and now, filled under in its band's colour (its
                                          * reduction a dip; the make-up left out, it would hide the dip) */
        uint32_t zb = MB_MID, zr = MB_MID;
        float f = 20.0f * brk_exp2f((float)x * (9.9658f / 239.0f)), mix = brk_clampf(sl->mix, 0.0f, 1.0f);
        float db = mb_resp_db(f, flo, fhi, g, solo, sl->on ? mix : 0.0f, &zb);
        float rdb = mb_resp_db(f, flo, fhi, g_rest, solo, sl->on ? mix : 0.0f, &zr);
        int32_t y = 17 - (int32_t)(db + (db < 0.0f ? -0.5f : 0.5f)), ry = 17 - (int32_t)(rdb + (rdb < 0.0f ? -0.5f : 0.5f));
        int lit = focus < 0 ? !solo : (int32_t)zb == focus;
        y = y < 13 ? 13 : y > 40 ? 40 : y;
        ry = ry < 13 ? 13 : ry > 39 ? 39 : ry;
        if (y < 40)
            cv_rect(x, y, 1, 40 - y, !sl->on ? C_BLOCK : lit || (solo && solo == zb + 1u) ? MB_DIM(zb) : MB_TINT_HI(zb));
        if (!(x & 1) && ry < y)          /* where it would be: what the reduction takes away shows between */
            cv_rect(x, ry, 1, 1, C_GRAY);
        if (x && y < 40)
            cv_line(x - 1, py, x, y, sl->on ? MB_COL(zb) : C_GRAY);
        py = y < 40 ? y : 39;
    }
    for (x = 0; x < 240; x += 4)         /* 0 dB */
        cv_rect(x, 17, 2, 1, C_DIM);
    for (b = 0; b < 2u; b++) {           /* the splits, their frequencies under them (lit on X-OVER) */
        int32_t sx = b ? xhi : xlo, y, w;
        uint16_t c = FXPG == MBP_XOVER ? C_WHITE : C_GRAY;
        for (y = 13; y < 41; y += 2)
            cv_rect(sx, y, 1, 1, c);
        hz_text(b ? fhi : flo, t);
        w = text_w(&FONT_T, t);
        x = sx - w / 2;
        x = x < 1 ? 1 : x + w > 239 ? 239 - w : x;
        cv_text(x, 40, &FONT_T, t, c);
    }
    cv_blit(0, 88);

    /* ---- below: each band */
    cv_begin(240, 52, C_BLACK);
    for (b = 0; b < MB_BANDS; b++) {
        int32_t x0 = (int32_t)b * 80, bx = x0 + 3, by = 14, i, cy = 0;
        int dim = !sl->on || (solo && solo != b + 1u);
        uint16_t col = dim ? C_GRAY : MB_COL(b);
        float in_db = lvl[b] > 0.0039f ? 6.0206f * brk_log2f(lvl[b]) : -48.0f;   /* (-48 dB and under: the floor) */
        if ((int32_t)b == focus)
            cv_frame(x0 + 1, 0, 78, 52, C_WHITE);
        cv_rect(x0 + 4, 0, 3, 11, col);  /* its colour, a block beside its name */
        cv_text(x0 + 9, 1, &FONT_T, MB_BAND_NAME[b], col);
        if (grdb[b] >= 0.1f) {           /* its reduction now */
            signed_tenths(-grdb[b], "DB", t);
            cv_text(x0 + 76 - text_w(&FONT_T, t), 1, &FONT_T, t, C_WHITE);
        }
        /* its curve: in -48 .. 0 dB across 34 px, out the same up */
        cv_rect(bx, by, 34, 34, C_BLOCK);
        for (i = 0; i < 34; i += 2)      /* in = out */
            cv_rect(bx + i, by + 33 - i, 1, 1, C_LINE);
        if (e[b].ratio > 1.001f) {       /* the threshold */
            int32_t tx = bx + (int32_t)((e[b].thr + 48.0f) * (33.0f / 48.0f) + 0.5f);
            for (i = 0; i < 34; i += 3)
                cv_rect(tx, by + i, 1, 1, C_DIM);
        }
        for (i = 0; i < 34; i++) {
            float idb = -48.0f + (float)i * (48.0f / 33.0f), odb = idb - brk_mb_reduce(idb - e[b].thr, e[b].slope, e[b].knee);
            int32_t y = by + 33 - (int32_t)((odb + 48.0f) * (33.0f / 48.0f) + 0.5f);
            y = y < by ? by : y > by + 33 ? by + 33 : y;
            if (i)
                cv_line(bx + i - 1, cy, bx + i, y, col);
            cy = y;
        }
        if (lvl[b] > 0.0039f && sl->on) {   /* its level, riding the curve */
            float odb = in_db - brk_mb_reduce(in_db - e[b].thr, e[b].slope, e[b].knee);
            int32_t dx = bx + (int32_t)((in_db + 48.0f) * (33.0f / 48.0f) + 0.5f);
            int32_t dy = by + 33 - (int32_t)((odb + 48.0f) * (33.0f / 48.0f) + 0.5f);
            dx = dx > bx + 33 ? bx + 33 : dx;
            dy = dy < by ? by : dy;
            cv_rect(dx - 1, dy - 1, 3, 3, C_WHITE);
        }
        {                                /* its level in (up from the floor), the threshold marked */
            int32_t h = (int32_t)((in_db + 48.0f) * (34.0f / 48.0f) + 0.5f), ty;
            cv_rect(x0 + 40, by, 4, 34, C_BLOCK);
            if (h > 0)
                cv_rect(x0 + 40, by + 34 - h, 4, h, dim ? C_DIM : MB_DIM(b));
            ty = by + 33 - (int32_t)((e[b].thr + 48.0f) * (33.0f / 48.0f) + 0.5f);
            if (e[b].ratio > 1.001f)
                cv_rect(x0 + 39, ty, 6, 1, C_WHITE);
        }
        {                                /* its reduction (down from the top, 0 .. 24 dB), the peak held */
            int32_t h = (int32_t)(brk_clampf(grdb[b], 0.0f, 24.0f) * (34.0f / 24.0f) + 0.5f);
            int32_t hh = (int32_t)(brk_clampf(ui.mb_hold[b], 0.0f, 24.0f) * (34.0f / 24.0f) + 0.5f);
            cv_rect(x0 + 46, by, 5, 34, C_BLOCK);
            for (i = 0; i < h; i++)      /* (each dB its heat: gold, orange, red as it deepens) */
                cv_rect(x0 + 46, by + i, 5, 1, mb_heat((float)i * (24.0f / 34.0f)));
            if (hh > 1)
                cv_rect(x0 + 46, by + hh - 1, 5, 1, C_WHITE);
        }
        ratio_text(e[b].ratio, t);       /* its ratio, threshold and gain as they act */
        cv_text(x0 + 54, by - 1, &FONT_T, t, e[b].ratio > 1.001f ? col : C_DIM);
        if (e[b].ratio > 1.001f) {
            int_text((int32_t)(e[b].thr - 0.5f), t);
            cv_text(x0 + 54, by + 11, &FONT_T, t, C_GRAY);
        }
        {
            float gdb = brk_mb_db24(m->gain[b]);
            if (gdb > 0.05f || gdb < -0.05f) {
                signed_tenths(gdb, "", t);
                cv_text(x0 + 54, by + 23, &FONT_T, t, C_GRAY);
            }
        }
    }
    cv_blit(0, 140);
}

/* the focused effect's picture (PRD A-49b), column x of 240: what comes out (-1..1, up), *in what went in (a test tone,
 * dim; below -1.5: none), *base where the fill starts. p: its settings as modulated now, xx its extras. The shapers
 * (DRIVE CLIP TAPE CRUNCH PUNCH) and RING / TREMOLO show a tone through them; FILTER FLANGER their response, 20 Hz ..
 * 20 kHz, +12 .. -36 dB (EQ +-12 dB about the middle); REVERB its decay over 3 s; DELAY its echoes (left up, right
 * down, each its feedback quieter) */
static float x_plot(uint32_t t, int32_t x, const float *p, const float *xx, uint32_t now, float *in, float *base)
{
    float u = (float)x * (1.0f / 240.0f), w = brk_sin_turns(2.0f * u), f = 20.0f * brk_exp2f(u * 9.9658f), g, r, db;
    *in = 0.7f * w;
    *base = 0.0f;
    switch (t) {
    case FXT_FILTER: {                   /* the SVF's |H|^2 (analog): LP 1, BP (k w)^2, HP w^4 over the denominator */
        float wf = f / (30.0f * brk_exp2f(p[0] * 9.06f)), k = 2.0f - 1.9f * p[1], w2 = wf * wf;
        uint32_t mode = p[2] < 0.33f ? 0u : p[2] < 0.67f ? 1u : 2u;
        r = (mode == 0u ? 1.0f : mode == 1u ? k * k * w2 : w2 * w2) / ((1.0f - w2) * (1.0f - w2) + k * k * w2);
        if (xx[1] >= 0.5f)
            r *= r;
        db = 3.0103f * brk_log2f(r + 1e-9f);
        break;
    }
    case FXT_EQ: {                       /* (drawn as smooth bands: shelves and a bell in dB) */
        float fl = 40.0f * brk_exp2f(xx[0] * 3.3219f), fh = 2000.0f * brk_exp2f(xx[2] * 3.0f);
        float fm = 200.0f * brk_exp2f(p[3] * 4.64f), q = 0.3f * brk_exp2f(xx[1] * 3.737f), b = f / fm - fm / f;
        db = (p[0] - 0.5f) * 24.0f / (1.0f + f * f / (fl * fl)) + (p[2] - 0.5f) * 24.0f / (1.0f + fh * fh / (f * f)) +
             (p[1] - 0.5f) * 24.0f / (1.0f + q * q * b * b) + (xx[3] - 0.5f) * 24.0f;
        *in = -2.0f;
        return db * (1.0f / 12.0f);      /* (+-12 dB about the middle) */
    }
    case FXT_FLANGER: {                  /* 0.5 (1 + its comb) at the delay now (the sweep: its rate, on the clock) */
        float d = 9.0f + 111.0f * xx[0] + (0.2f + 4.8f * p[1]) * 44.1f * (0.5f + 0.5f *
                  brk_sin_turns((float)now * 0.001f * 0.02f * brk_exp2f(p[0] * 9.0f)));
        float ph = f * d / (float)BRK_SR, c = brk_sin_turns(ph + 0.25f), sn = brk_sin_turns(ph);
        float fb = (2.0f * p[2] - 1.0f) * 0.9f, dd = 1.0f - 2.0f * fb * c + fb * fb;
        float re = 1.0f + 0.5f * ((1.0f + (c - fb) / dd) - 2.0f) * p[3], im = -0.5f * sn / dd * p[3];
        db = 3.0103f * brk_log2f(re * re + im * im + 1e-9f);
        break;
    }
    case FXT_REVERB: {                   /* silence for the pre-delay, then the tank's loop (~0.52 s) by its decay:
                                          * 0 .. -60 dB, top to bottom */
        float tt = u * 3.0f - p[2] * 0.06f;
        *in = -2.0f;
        *base = -1.0f;
        return tt < 0.0f ? -1.0f : 1.0f + 6.0206f * brk_log2f(0.25f + 0.72f * p[0]) * tt * 1.923f * (1.0f / 30.0f);
    }
    case FXT_DELAY: {                    /* eight echoes, each its feedback quieter: left, right, left ... */
        int32_t n = x / 26;
        *in = -2.0f;
        if (x % 26 > 3 || n < 1)
            return 0.0f;
        r = 0.95f * brk_exp2f(brk_log2f(p[1] * 0.95f + 0.001f) * (float)(n - 1));
        return n & 1 ? r : -r * xx[0];
    }
    case FXT_RING:                       /* the tone times the carrier (its wave; AM lifted) */
        g = brk_mod_wave(brk_idx(xx[0], 3u) == 1u ? MOD_TRI : brk_idx(xx[0], 3u) ? MOD_SQUARE : MOD_SINE,
                         u * (2.0f + 30.0f * p[0]));
        return *in * (xx[1] >= 0.5f ? 0.5f + 0.5f * g : g);
    case FXT_TREMOLO: {                  /* a tone under two of its cycles */
        static const uint8_t SH[4] = {MOD_SINE, MOD_TRI, MOD_SQUARE, MOD_SAW};
        *in = 0.9f * brk_sin_turns(24.0f * u);
        return *in * (1.0f - p[1] * (0.5f + 0.5f * brk_mod_wave(SH[brk_idx(xx[0], 4u)], 2.0f * u)));
    }
    case FXT_DRIVE:
        return brk_drive_curve(brk_idx(xx[0], 4u), *in * (1.0f + 29.0f * p[0] * p[0]), 0.6f * xx[1]) *
               (0.25f + 0.75f * p[2]) * (1.0f + 0.3f * p[0]);
    case FXT_CLIP:
        g = brk_exp2f(-p[2] * 1.993f);   /* the ceiling */
        return (brk_clip_curve(*in * brk_exp2f(p[0] * 3.986f) / g + 0.5f * xx[0], p[1]) -
                brk_clip_curve(0.5f * xx[0], p[1])) * g * brk_exp2f((xx[1] - 1.0f) * 1.993f);
    case FXT_TAPE:
        g = 0.3f * brk_exp2f(p[0] * 3.986f);
        return (brk_soft(*in * g + 0.12f) - brk_soft(0.12f)) * 0.9f / (brk_soft(g * 0.9f + 0.12f) - brk_soft(0.12f));
    case FXT_CRUNCH: {                   /* held at its rate (the steps drawn 8x wider), fewer bits */
        float lv = brk_exp2f(15.0f - 14.0f * p[0]), st = 8.0f * brk_exp2f(p[1] * 5.46f) / 240.0f;
        *in = 0.7f * brk_sin_turns(2.0f * (float)(int32_t)(u / st) * st);
        return (float)(int32_t)(brk_soft(*in * (1.0f + 8.0f * p[2])) * lv) / lv;
    }
    case FXT_BGATE: {                    /* what passes with it shut: the band (an octave, the SVF at k 1) gated to its
                                          * range, or what is below or above it, or all of it (+12 .. -36 dB) */
        float w = f / brk_bg_key_hz(p[1]), a = 1.0f - w * w, d = a * a + w * w, cut = 1.0f - brk_exp2f(-p[2] * 9.966f);
        float hr, hi;                    /* the gated part's response (re, im): band jw / (1 - w^2 + jw), low 1 / ..,
                                          * high -w^2 / .. */
        uint32_t sc = brk_idx(xx[3], BG_SCOPES);
        if (sc == BG_BAND) {
            hr = w * w / d;
            hi = w * a / d;
        } else if (sc == BG_BELOW) {
            hr = a / d;
            hi = -w / d;
        } else if (sc == BG_ABOVE) {
            hr = -w * w * a / d;
            hi = w * w * w / d;
        } else {
            hr = 1.0f;
            hi = 0.0f;
        }
        hr = 1.0f - cut * hr;
        hi = -cut * hi;
        db = 3.0103f * brk_log2f(hr * hr + hi * hi + 1e-9f);
        break;
    }
    case FXT_PUNCH: {                    /* two hits: the peaks over its threshold held down */
        float e = 1.0f - (float)(x % 120) * (1.0f / 120.0f), th = brk_exp2f(-p[0] * 5.0f);
        e = e * e * e * 0.95f;
        *in = e * brk_sin_turns(6.0f * u);
        g = BRK_PUNCH_RATIO[brk_idx(xx[0], BRK_PUNCH_RATIOS)];
        return *in * (e > th ? (th + (e - th) / g) / e : 1.0f) / (th + (1.0f - th) / g) * 0.7f;
    }
    default:
        return 0.0f;
    }
    *in = -2.0f;                         /* (the responses: dB from the floor) */
    *base = -1.0f;
    return (db + 12.0f) * (1.0f / 24.0f);
}
static void bgate_picture(uint32_t slot, int32_t top, int32_t height, const float *p, const float *xx, uint32_t active);

/* ARP's shown key (an effect pad, B-55): above, its parts and its picture; below, which key, its modulator's cycle
 * (where it is now, what it moves) and its level in and out. (The FX page's chain is the accordion below, A-49c) */
static void draw_xview(uint32_t now)
{
    uint32_t k = fxk(), t = usl(k)->type, i, shape, live;
    const brk_fxslot_t *sl = usl(k);
    const float *xx = fxx_of(k)->x;
    brk_fx_meter_t m;
    float p[4], depth = (xx[FXX_DEPTH] - 0.5f) * 2.0f;
    int32_t x, py = 0, y, yb;
    uint16_t col = sl->on ? MB_COL(1u) : C_GRAY;
    char nm[16];
    brk_fx_meter(eng_slot(k), &m);
    live = eng_slot(k) < BRK_FX_ALL;     /* (while its voice sounds) */
    for (i = 0; i < 4u; i++)             /* the settings as the modulator leaves them (as set while it is off) */
        p[i] = live ? m.p[i] : i < 3u ? sl->p[i] : sl->mix;
    cv_begin(240, 52, C_BLACK);
    {                                    /* held, latched or waiting */
        uint32_t b = pfx_on() >> (k - BRK_FX_SLOTS) & 1u, h = pfx_latched >> (k - BRK_FX_SLOTS) & 1u;
        fx_chips(XP_NAME, NXP, FXPG, 40, h ? "HOLD" : b ? "ON" : "OFF", h ? C_AMB : b ? C_HI : C_DIM);
        if (sl->rsv[0] && sl->rsv[0] < PAD_TO_N) {   /* its TARGET, when not the whole mix (SEL + FX, LY-035) */
            char tt[12] = "TO ";
            text_cat(tt, PAD_TO_NAME[sl->rsv[0]]);
            cv_text(132, 0, &FONT_T, tt, C_AMB);
        }
    }
    for (x = 0; x < 240; x += 4)         /* the middle (the tones), 0 dB (the responses) */
        cv_rect(x, 32, 2, 1, C_LINE);
    if (t == FXT_EMPTY)
        cv_text(6, 26, &FONT_T, "EMPTY: PRESETS PUTS AN EFFECT HERE", C_GRAY);
    if (t == FXT_BGATE && FXPG != XP_MOD)
        bgate_picture(k, 14, 36, p, xx, sl->on);
    else
        for (x = 0; t != FXT_EMPTY && x < 240; x++) {
            float in, base, v = x_plot(t, x, p, xx, now, &in, &base);
            y = 32 - (int32_t)(brk_clampf(v, -1.0f, 1.0f) * 19.0f);
            yb = 32 - (int32_t)(base * 19.0f);
            cv_rect(x, y < yb ? y : yb, 1, y < yb ? yb - y : y - yb, sl->on ? MB_DIM(1u) : C_BLOCK);
            if (in > -1.5f)
                cv_rect(x, 32 - (int32_t)(brk_clampf(in, -1.0f, 1.0f) * 19.0f), 1, 1, C_GRAY);
            if (x)
                cv_line(x - 1, py, x, y, col);
            py = y;
        }
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    {                                    /* which key, and how it holds */
        nm[0] = 0;
        text_cat(nm, "PAD ");
        int_text((int32_t)(k - BRK_FX_SLOTS) + 1, nm + 4);
        cv_rect(2, 0, 56, 11, C_HI);
        cv_text(5, 0, &FONT_T, nm, C_BLACK);
        cv_text(66, 0, &FONT_T, "SEL + KEY: HOLD", C_GRAY);
    }
    cv_rect(0, 14, 176, 38, C_BLOCK);    /* the modulator: its cycle, where it is, what it moves */
    shape = brk_idx(xx[FXX_SHAPE], BRK_MOD_SHAPES);
    if (t == FXT_EMPTY || (depth > -0.01f && depth < 0.01f))
        cv_text(6, 26, &FONT_T, "MOD OFF  (ARP AGAIN: MOD)", C_DIM);
    else {
        for (x = 0; shape < MOD_SH && x < 176; x++) {
            y = 33 - (int32_t)(brk_mod_wave(shape, (float)x * (1.0f / 176.0f)) * 14.0f);
            if (x)
                cv_line(x - 1, py, x, y, MB_DIM(1u));
            py = y;
        }
        x = shape < MOD_SH ? (int32_t)(m.ph * 176.0f) : 88;
        y = 33 - (int32_t)((shape == MOD_ENV ? 2.0f * m.mod - 1.0f : m.mod) * 14.0f);
        cv_rect(x, 14, 1, 38, C_GRAY);
        cv_rect(x - 2, y - 2, 5, 5, C_WHITE);
        nm[0] = 0;
        text_cat(nm, "> ");
        text_cat(nm, base_param_name(k, (int)brk_idx(xx[FXX_TARGET], 4u)));
        cv_text(4, 14, &FONT_T, nm, MB_COL(1u));
    }
    for (i = 0; i < 2u; i++) {           /* its level in and out (-48 .. 0 dB) */
        float lv = i ? m.out : m.in;
        int32_t h = lv > 0.0039f ? (int32_t)((6.0206f * brk_log2f(lv) + 48.0f) * (26.0f / 48.0f)) : 0;
        h = h > 26 ? 26 : h;             /* (over 0 dB: full) */
        cv_rect(186 + (int32_t)i * 28, 14, 12, 26, C_BLOCK);
        cv_rect(186 + (int32_t)i * 28, 40 - h, 12, h, i ? col : C_GRAY);
        cv_text(184 + (int32_t)i * 26, 40, &FONT_T, i ? "OUT" : "IN", C_GRAY);
    }
    cv_blit(0, 140);
}

/* ------------------------------------------------ the FX page's accordion --- */
/* (PRD A-49c) The chain's six slots (A-49i) one under another in the rows 44..191 (where other pages have the
 * waveform and the blocks), in three strips (52, 52, 44). With one open the others are slim lines (12 rows), so all
 * six still fit. A slot's line: its number (amber: the cursor's; grey: on; an
 * outline: bypassed or empty), its effect, a small picture of it while it is on (BYPASS when not), its MIX as a ring
 * of dots and a number. The slot under the cursor, when on, is open: its line, its picture (as modulated now; its
 * modulator's cycle on MOD), its level in and out, and its parts. An MB COMP or BAND GATE open under the cursor keeps
 * its own view (88..191): the slots are then six short lines above it, in two columns */
#define ST_TOP 44
#define ST_ROW 18                        /* a slot's line */
#define ST_SLIM 12                       /* a slot's line while another is open */
static int32_t st_x0, st_w = 240;        /* (the mini lines' column: two of 120 under an MB COMP's view) */
#define ST_OPEN 70                       /* the open slot: its line, its picture (36), its parts */
static void mix_text(uint32_t k, char *t)   /* chain slot k's K4 on its line: its MIX (DELAY: its SEND; EQ: the mid's
                                             * frequency, an EQ has no dry) */
{
    const brk_fxslot_t *sl = chs(k);
    t[0] = 0;
    if (sl->type == FXT_EQ)
        hz_text(200.0f * brk_exp2f(sl->mix * 4.64f), t);
    else if (sl->type != FXT_EMPTY)
        pct_text(sl->mix, t);
}
static void dub_machine(uint32_t slot, int32_t y, uint32_t now)
{
    brk_dub_params_t dp;
    const brk_dub_params_t *p = dub_at(slot, &dp);
    int inst = dub_inst(slot);
    float level = inst >= 0 ? brk_clampf(brk_fx_dub_level((uint32_t)inst), 0.0f, 1.0f) : 0.0f;
    float phase = (float)now * (0.00005f + p->mod_rate * 0.00025f);
    uint32_t i;
    cv_rect(4, y, 232, 36, C_BLACK);
    if (inst < 0 || !brk_fx_dub_available((uint32_t)inst)) {
        char t[24] = "ONE DUB: SLOT ";
        if (inst < 0 && dub_live_slot() >= 0)
            int_text(dub_live_slot() + 1, t + 14);
        cv_text(10, y + 12, &FONT_T, inst < 0 ? t : "DUB MEMORY UNAVAILABLE", th_warn);
        return;
    }
    cv_rect(10, y + 18, 220, 1, C_LINE);
    cv_rect(10, y + 3, 2, 30, C_BLOCK);
    cv_text(10, y + 1, &FONT_T, p->freeze ? "FREEZE" : "IN", p->freeze ? C_WHITE : C_GRAY);
    cv_text(42, y + 1, &FONT_T, BRK_DUB_PRESET_NAME[set.dub_preset[slot] % BRK_DUB_PRESETS], C_AMB);
    for (i = 0; i < 5u; i++) {
        float amp = 1.0f, tone = p->tone + (1.0f - p->tone) * (1.0f - (float)i / 5.0f);
        float motion = brk_sin_turns(phase + (float)i * 0.13f) * p->mod_depth * 5.0f;
        int32_t x = 27 + (int32_t)i * 39, h, yy;
        uint16_t col = i & 1u ? DUB_ICE : C_AMB;
        uint32_t j;
        for (j = 0; j < i; j++) amp *= p->feedback;
        h = 2 + (int32_t)(amp * tone * 11.0f);
        yy = y + 18 + (i & 1u ? -1 : 1) * (int32_t)(motion + 1.0f);
        col = rgb_mix(C_BLACK, col, (uint32_t)(brk_clampf(amp * tone, 0.0f, 1.0f) * 230.0f));
        cv_rect(x, yy - h, 8, h * 2, col);
        if (i)
            cv_line(x - 12, y + 18, x - 4, yy, col);
    }
    cv_rect(222, y + 5, 8, 26, C_BLOCK);
    cv_rect(222, y + 31 - (int32_t)(level * 26.0f), 8, (int32_t)(level * 26.0f), p->freeze ? C_WHITE : C_AMB);
    cv_text(190, y + 1, &FONT_T, p->freeze ? "HELD" : "ECHO", p->freeze ? C_WHITE : C_GRAY);
}
static void dub_preset_list(uint32_t slot, int32_t y)
{
    uint32_t i, selected = set.dub_preset[slot] % BRK_DUB_PRESETS;
    for (i = 0; i < BRK_DUB_PRESETS; i++) {
        int32_t col = (int32_t)(i % 3u), row = (int32_t)(i / 3u);
        int32_t x = 4 + col * 77, cy = y + row * 9;
        const char *name = BRK_DUB_PRESET_NAME[i];
        int active = i == selected;
        int32_t w = text_w(&FONT_T, name), tx;
        cv_rect(x, cy, 76, 9, active ? C_HI : C_BLACK);
        tx = x + (76 - w) / 2;
        if (tx < x + 1)
            tx = x + 1;
        cv_text(tx, cy, &FONT_T, name, active ? C_BLACK : C_GRAY);
    }
}
static int32_t st_round(float v) { return (int32_t)(v + 64.5f) - 64; }
static void st_ring(int32_t cx, int32_t cy, float v, uint16_t c)   /* a mix: 40 dots round from the top, v of them lit */
{
    uint32_t j, n = (uint32_t)(brk_clampf(v, 0.0f, 1.0f) * 40.0f + 0.5f);
    for (j = 0; j < 40u; j++) {
        float a = (float)j * (1.0f / 40.0f);
        cv_rect(cx + st_round(brk_sin_turns(a) * 6.0f), cy - st_round(brk_sin_turns(a + 0.25f) * 6.0f), 1, 1,
                j < n ? c : C_LINE);
    }
}
/* effect t's picture across w pixels from x0 about row ym, amp rows a side: its line (col); full: filled to its
 * base, the tone going in dotted */
static void st_plot(uint32_t t, int32_t x0, int32_t w, int32_t ym, float amp, const float *p, const float *xx,
                    uint32_t now, uint32_t full, uint16_t col)
{
    int32_t i, y, yb, py = 0;
    for (i = 0; i < w; i++) {
        float in, base, v = x_plot(t, i * 240 / w, p, xx, now, &in, &base);
        y = ym - (int32_t)(brk_clampf(v, -1.0f, 1.0f) * amp);
        if (full) {
            yb = ym - (int32_t)(base * amp);
            cv_rect(x0 + i, y < yb ? y : yb, 1, y < yb ? yb - y : y - yb, col == C_HI ? C_DIM : C_BLOCK);
            if (in > -1.5f)
                cv_rect(x0 + i, ym - (int32_t)(brk_clampf(in, -1.0f, 1.0f) * amp), 1, 1, C_GRAY);
        }
        if (i)
            cv_line(x0 + i - 1, py, x0 + i, y, col);
        py = y;
    }
}
static int32_t bg_plot_x(float hz, int32_t x0, int32_t w)
{
    float u = brk_clampf(brk_log2f(hz * 0.05f) * (1.0f / 9.9658f), 0.0f, 1.0f);
    return x0 + (int32_t)(u * (float)w + 0.5f);
}
static int32_t bg_level_y(float db, int32_t top, int32_t height)
{
    float v = brk_clampf(db, -60.0f, 0.0f);
    return top + height - (int32_t)((v + 60.0f) * ((float)height / 60.0f) + 0.5f);
}
static int32_t bg_level_x(float db, int32_t left, int32_t width)
{
    float v = brk_clampf(db, -60.0f, 0.0f);
    return left + (int32_t)((v + 60.0f) * ((float)width / 60.0f) + 0.5f);
}
/* BAND GATE: the upper lane shows the closed frequency response with its keyed octave marked. The lower lane shows
 * the threshold against a sample level and the gate's attack / release curve down to RANGE's closed floor. */
static void bgate_picture(uint32_t slot, int32_t top, int32_t height, const float *p, const float *xx, uint32_t active)
{
    uint32_t trig = bg_trig(slot), scope = brk_idx(xx[3], BG_SCOPES), i;
    int32_t gx = 4, gw = 220, lower = height / 2, center = top + lower - 7, bottom = top + lower - 2;
    int32_t px = 0, x, y, left, right;
    float key = brk_bg_key_hz(p[1]), band_lo = key * 0.70710678f, band_hi = key * 1.41421356f;
    float thr = brk_bg_thr_db(p[0]), floor = brk_bg_range_db(p[2]);
    uint16_t col = active ? C_HI : C_DIM;
    char val[16];

    cv_rect(gx, top, 232, height, C_BLACK);
    cv_rect(gx, top + 4, gw, height / 2 - 2, C_BLOCK);
    left = bg_plot_x(band_lo, gx, gw - 1);
    right = bg_plot_x(band_hi, gx, gw - 1);
    if (right <= left) right = left + 1;
    cv_rect(left, top + 5, right - left + 1, height / 2 - 5, rgb_mix(C_BLACK, C_HI, active ? 36u : 18u));
    for (i = 0; i < 3u; i++) {          /* 100 Hz, 1 kHz, 10 kHz */
        static const float F[3] = {100.0f, 1000.0f, 10000.0f};
        x = bg_plot_x(F[i], gx, gw - 1);
        for (y = top + 6; y < bottom; y += 3)
            cv_rect(x, y, 1, 1, C_LINE);
    }
    cv_rect(gx, center, gw, 1, C_LINE);
    for (i = 0; i < (uint32_t)gw; i++) {
        float in, base, v = x_plot(FXT_BGATE, (int32_t)i * 240 / gw, p, xx, 0u, &in, &base);
        y = center - (int32_t)(brk_clampf(v, -1.0f, 1.0f) * 5.0f);
        y = y < top + 5 ? top + 5 : y > bottom ? bottom : y;
        if (y < bottom)
            cv_rect(gx + (int32_t)i, y, 1, bottom - y, active ? MB_DIM(1u) : C_BLOCK);
        if (i)
            cv_line(gx + (int32_t)i - 1, px, gx + (int32_t)i, y, col);
        px = y;
    }
    for (y = top + 6; y < bottom; y += 2) {
        cv_rect(left, y, 1, 1, C_WHITE);
        cv_rect(right, y, 1, 1, C_WHITE);
    }
    x = bg_plot_x(key, gx, gw - 1);
    cv_rect(x, top + 5, 1, bottom - top - 4, C_WHITE);

    if (trig == BG_STEP) {
        uint32_t pat = BRK_BG_PAT[brk_idx(p[0], BRK_BG_PATS)], j;
        cv_text(5, top, &FONT_T, "STEP", C_AMB);
        for (j = 0; j < 16u; j++)
            cv_rect(37 + (int32_t)j * 11, top + 1, 8, 3, pat >> j & 1u ? C_HI : C_LINE);
    } else if (trig == BG_SLICE) {
        cv_text(5, top, &FONT_T, "SLICE", C_AMB);
        cv_text(36, top, &FONT_T, BRK_BG_ROLE_NAME[brk_idx(p[0], BRK_BG_ROLES)], C_WHITE);
        cv_text(150, top, &FONT_T, "GATE", C_GRAY);
        cv_text(174, top, &FONT_T, CH_BGSCOPE[scope], C_HI);
    } else {
        cv_text(5, top, &FONT_T, trig == BG_DUCK ? "DUCK" : "LEVEL", C_AMB);
        cv_text(35, top, &FONT_T, "KEY", C_GRAY);
        hz_text(key, val);
        cv_text(54, top, &FONT_T, val, C_WHITE);
        cv_text(113, top, &FONT_T, "GATE", C_GRAY);
        cv_text(137, top, &FONT_T, CH_BGSCOPE[scope], C_HI);
    }

    cv_rect(4, top + lower, 232, height - lower, C_BLOCK);
    if (trig < BG_STEP) {
        cv_text(6, top + lower + 1, &FONT_T, "THR", C_GRAY);
        int_text((int32_t)(thr - 0.5f), val);
        text_cat(val, "DB");
        cv_text(23, top + lower + 1, &FONT_T, val, C_WHITE);
    } else {
        cv_text(6, top + lower + 1, &FONT_T, "TRIG", C_GRAY);
        cv_text(28, top + lower + 1, &FONT_T, CH_BGTRIG[trig], C_WHITE);
    }
    cv_text(67, top + lower + 1, &FONT_T, "REL", C_GRAY);
    ms_text(brk_bg_rel_ms(xx[1]), val);
    cv_text(84, top + lower + 1, &FONT_T, val, C_WHITE);

    {                                       /* a pulse crossing THR, then the gate's release toward RANGE */
        int32_t sx = 129, sw = 94, sy = top + lower + 6, sh = height - lower - 7;
        int32_t y0 = bg_level_y(0.0f, sy, sh), yt = bg_level_y(thr, sy, sh), p0 = sx + 6, p1 = sx + 31;
        float att_ms = brk_bg_att_ms(xx[0]), rel_ms = brk_bg_rel_ms(xx[1]);
        int32_t att = 2 + (int32_t)(att_ms * (12.0f / 30.0f) + 0.5f);
        int32_t rel = 4 + (int32_t)((rel_ms - 5.0f) * (42.0f / 995.0f) + 0.5f);
        int32_t prev = 0;
        cv_rect(sx, sy, sw, sh + 1, C_BLACK);
        if (trig < BG_STEP)
            for (i = 0; i < (uint32_t)sw; i += 3u)
                cv_rect(sx + (int32_t)i, yt, 1, 1, C_HI);
        cv_line(sx + 2, bg_level_y(-60.0f, sy, sh), sx + 10, y0, C_GRAY);
        cv_line(sx + 10, y0, sx + 29, y0, C_GRAY);
        cv_line(sx + 29, y0, sx + 37, bg_level_y(trig < BG_STEP ? thr - 8.0f : -60.0f, sy, sh), C_GRAY);
        for (i = 0; i < (uint32_t)sw; i++) {
            int32_t now_x = sx + (int32_t)i;
            float level;
            if (trig == BG_DUCK) {
                if (now_x < p0) level = 0.0f;
                else if (now_x < p0 + att) level = (float)(now_x - p0) / (float)att * floor;
                else if (now_x < p1) level = floor;
                else if (now_x < p1 + rel) level = floor * (1.0f - (float)(now_x - p1) / (float)rel);
                else level = 0.0f;
            } else {
                if (now_x < p0) level = floor;
                else if (now_x < p0 + att) level = floor * (1.0f - (float)(now_x - p0) / (float)att);
                else if (now_x < p1) level = 0.0f;
                else if (now_x < p1 + rel) level = floor * (float)(now_x - p1) / (float)rel;
                else level = floor;
            }
            y = bg_level_y(level, sy, sh);
            if (i)
                cv_line(now_x - 1, prev, now_x, y, active ? C_AMB : C_DIM);
            prev = y;
        }
    }
}
/* Band Gate's focused FX view follows the MB COMP layout: a full-width response above three status panels. The slots
 * stay visible in the compact two-column strip, while THRESH, GATES, ATTACK, RELEASE and RANGE all get a clear visual. */
static void draw_bgate(uint32_t now)
{
    uint32_t k = ui.fx_focus % BRK_FX_SLOTS, i, scope, trig;
    const brk_fxslot_t *sl = chs(k);
    const float *xx = fxx_of(k)->x;
    brk_fx_meter_t m;
    float p[4], key, thr, floor, in_db, att_ms, rel_ms;
    int32_t left, right, x, y, py = 0, gw = 232, zero_y, gtop = 14, gbottom = 38;
    uint16_t line = sl->on ? C_HI : C_GRAY;
    char val[16];

    for (i = 0; i < 3u; i++) p[i] = sl->p[i];
    p[3] = sl->mix;
    key = brk_bg_key_hz(p[1]);
    thr = brk_bg_thr_db(p[0]);
    floor = brk_bg_range_db(p[2]);
    scope = brk_idx(xx[3], BG_SCOPES);
    trig = bg_trig(k);
    att_ms = brk_bg_att_ms(xx[0]);
    rel_ms = brk_bg_rel_ms(xx[1]);
    brk_fx_meter(k, &m);
    in_db = m.in > 0.0039f ? 6.0206f * brk_log2f(m.in) : -60.0f;

    /* The MB COMP's upper panel: mode tabs, then the response at the gate's current key and scope. */
    cv_begin(240, 52, C_BLACK);
    fx_chips(XP_NAME, NXP, FXPG, 40, sl->on ? "ON" : "BYPASS", sl->on ? C_HI : C_DIM);
    cv_rect(4, 13, gw, 27, C_BLOCK);
    left = bg_plot_x(key * 0.70710678f, 4, gw - 1);
    right = bg_plot_x(key * 1.41421356f, 4, gw - 1);
    if (right <= left) right = left + 1;
    cv_rect(left, gtop, right - left + 1, gbottom - gtop + 1, rgb_mix(C_BLACK, C_HI, sl->on ? 34u : 16u));
    for (i = 0; i < 3u; i++) {          /* 100 Hz, 1 kHz, 10 kHz */
        static const float F[3] = {100.0f, 1000.0f, 10000.0f};
        int32_t gx = bg_plot_x(F[i], 4, gw - 1), gy;
        for (gy = gtop; gy <= gbottom; gy += 3)
            cv_rect(gx, gy, 1, 1, C_LINE);
    }
    zero_y = gtop + (gbottom - gtop) / 2;
    for (x = 0; x < gw; x += 4)
        cv_rect(4 + x, zero_y, 2, 1, C_DIM);
    for (x = 0; x < gw; x++) {
        float in, base, response = x_plot(FXT_BGATE, x * 240 / gw, p, xx, now, &in, &base);
        y = gbottom - (int32_t)(brk_clampf(response, 0.0f, 1.0f) * (float)(gbottom - gtop) + 0.5f);
        if (sl->on && y != zero_y)
            cv_rect(4 + x, y < zero_y ? y : zero_y, 1, y < zero_y ? zero_y - y : y - zero_y, MB_DIM(1u));
        if (x)
            cv_line(3 + x, py, 4 + x, y, line);
        py = y;
    }
    for (y = gtop; y <= gbottom; y += 2) {
        cv_rect(left, y, 1, 1, C_WHITE);
        cv_rect(right, y, 1, 1, C_WHITE);
    }
    x = bg_plot_x(key, 4, gw - 1);
    cv_rect(x, gtop, 1, gbottom - gtop + 1, C_WHITE);
    cv_text(4, 41, &FONT_T, "100", C_GRAY);
    cv_text(bg_plot_x(1000.0f, 4, gw - 1) - 7, 41, &FONT_T, "1K", C_GRAY);
    cv_text(222 - text_w(&FONT_T, "10K"), 41, &FONT_T, "10K", C_GRAY);
    hz_text(key, val);
    cv_blit(0, 88);

    /* Three compact readouts, like the MB COMP's three band cards. */
    cv_begin(240, 52, C_BLACK);
    for (i = 0; i < 3u; i++)
        cv_frame((int32_t)i * 80 + 1, 0, 78, 52, C_LINE);

    /* LEVEL / DUCK: threshold and the live input. STEP / SLICE: show the pattern or role instead. */
    if (trig < BG_STEP) {
        cv_text(5, 1, &FONT_T, "THRESH", C_GRAY);
        int_text((int32_t)(thr - 0.5f), val);
        text_cat(val, "DB");
        cv_text(76 - text_w(&FONT_T, val), 1, &FONT_T, val, C_WHITE);
        {
            int32_t bx = 6, by = 17, bw = 67, meter = bg_level_x(in_db, bx, bw) - bx;
            int32_t mark = bg_level_x(thr, bx, bw);
            cv_rect(bx, by, bw, 8, C_BLOCK);
            if (sl->on && meter > 0)
                cv_rect(bx, by, meter, 8, MB_DIM(1u));
            cv_rect(mark - 1, by - 3, 2, 14, C_WHITE);
            cv_text(5, 32, &FONT_T, "IN", C_GRAY);
            int_text((int32_t)(in_db - 0.5f), val);
            text_cat(val, "DB");
            cv_text(76 - text_w(&FONT_T, val), 32, &FONT_T, val, sl->on ? C_HI : C_GRAY);
            cv_text(5, 42, &FONT_T, "-60", C_DIM);
            cv_text(31, 42, &FONT_T, "-30", C_DIM);
            cv_text(60, 42, &FONT_T, "0", C_DIM);
        }
    } else if (trig == BG_STEP) {
        uint32_t pat = brk_idx(p[0], BRK_BG_PATS), bits = BRK_BG_PAT[pat], j;
        cv_text(5, 1, &FONT_T, "PATTERN", C_GRAY);
        cv_text(76 - text_w(&FONT_T, BRK_BG_PAT_NAME[pat]), 1, &FONT_T, BRK_BG_PAT_NAME[pat], C_WHITE);
        for (j = 0; j < 16u; j++)
            cv_rect(6 + (int32_t)j * 4, 20, 3, 12, bits >> j & 1u ? C_HI : C_BLOCK);
        cv_text(5, 39, &FONT_T, "16 STEPS", C_GRAY);
    } else {
        uint32_t role = brk_idx(p[0], BRK_BG_ROLES), mask = BRK_BG_ROLE[role], j;
        static const char *const R[4] = {"K", "S", "H", "P"};
        cv_text(5, 1, &FONT_T, "ROLE", C_GRAY);
        cv_text(76 - text_w(&FONT_T, BRK_BG_ROLE_NAME[role]), 1, &FONT_T, BRK_BG_ROLE_NAME[role], C_WHITE);
        for (j = 0; j < 4u; j++) {
            int32_t x0 = 6 + (int32_t)j * 17;
            uint32_t lit = mask >> j & 1u;
            cv_rect(x0, 18, 14, 12, lit ? C_HI : C_BLOCK);
            cv_text(x0 + 5, 32, &FONT_T, R[j], lit ? C_WHITE : C_GRAY);
        }
        cv_text(5, 42, &FONT_T, "K  S  H  P", C_DIM);
    }

    /* Scope: make it obvious which frequency region is gated; the keyed octave is already shown above. */
    cv_text(85, 1, &FONT_T, "GATES", C_GRAY);
    cv_text(156 - text_w(&FONT_T, CH_BGSCOPE[scope]), 1, &FONT_T, CH_BGSCOPE[scope], C_WHITE);
    {
        static const char *const BAND[3] = {"LOW", "KEY", "HIGH"};
        int32_t bx = 85, by = 18, bw = 22, gap = 2;
        uint32_t lit[3] = {scope == BG_ALL || scope == BG_BELOW, scope == BG_ALL || scope == BG_BAND,
                           scope == BG_ALL || scope == BG_ABOVE};
        for (i = 0; i < 3u; i++) {
            int32_t sx = bx + (int32_t)i * (bw + gap);
            cv_rect(sx, by, bw, 9, lit[i] ? (sl->on ? C_HI : C_DIM) : C_BLOCK);
            cv_text(sx + (bw - text_w(&FONT_T, BAND[i])) / 2, by + 13, &FONT_T, BAND[i], lit[i] ? C_WHITE : C_GRAY);
        }
    }

    /* Envelope: the opened gate's release down to RANGE, with attack and release times underneath. */
    cv_text(165, 1, &FONT_T, "RANGE", C_GRAY);
    int_text((int32_t)(floor - 0.5f), val);
    text_cat(val, "DB");
    cv_text(236 - text_w(&FONT_T, val), 1, &FONT_T, val, C_WHITE);
    {
        int32_t sx = 165, sy = 16, sw = 68, sh = 20, start = sx + 5;
        int32_t yfloor = bg_level_y(floor, sy, sh);
        int32_t attack = 2 + (int32_t)(att_ms * (10.0f / 30.0f) + 0.5f);
        int32_t release = 4 + (int32_t)((rel_ms - 5.0f) * (30.0f / 995.0f) + 0.5f);
        int32_t prev = yfloor;
        cv_rect(sx, sy, sw, sh + 1, C_BLOCK);
        for (i = 0; i < (uint32_t)sw; i += 3u)
            cv_rect(sx + (int32_t)i, yfloor, 1, 1, C_LINE);
        for (i = 0; i < (uint32_t)sw; i++) {
            int32_t px = sx + (int32_t)i;
            float level;
            if (px < start) level = floor;
            else if (px < start + attack) level = floor + (0.0f - floor) * (float)(px - start) / (float)attack;
            else if (px < start + attack + 7) level = 0.0f;
            else if (px < start + attack + 7 + release)
                level = (0.0f - floor) * (float)(px - start - attack - 7) / (float)release + floor;
            else level = floor;
            y = bg_level_y(level, sy, sh);
            if (i)
                cv_line(px - 1, prev, px, y, sl->on ? C_AMB : C_DIM);
            prev = y;
        }
        cv_text(165, 42, &FONT_T, "A", C_GRAY);
        ms_text(att_ms, val);
        cv_text(171, 42, &FONT_T, val, C_WHITE);
        cv_text(198, 42, &FONT_T, "R", C_GRAY);
        ms_text(rel_ms, val);
        cv_text(204, 42, &FONT_T, val, C_WHITE);
    }
    cv_blit(0, 140);
}
/* chain slot k at row y (of the strip), h rows: here, the cursor's; full, open under the cursor; mini, a short
 * line (an MB COMP's or BAND GATE's view below) */
static void st_slot(uint32_t k, int32_t y, int32_t h, uint32_t here, uint32_t full, uint32_t mini, uint32_t now,
                    const brk_fx_meter_t *m)
{
    const brk_fxslot_t *sl = chs(k);
    uint32_t t = sl->type % BRK_NFXT, op = fx_open(k), i;
    const float *xx = fxx_of(k)->x;
    float p[4];
    char v[20];
    int32_t b = mini ? 10 : 14, top = y + 19, x0 = mini ? st_x0 : 0, w = mini ? st_w : 240;
    if (here) {
        cv_rect(x0, y, w, h, C_BLOCK);
        cv_rect(x0, y, 2, h, C_HI);
    }
    if (here)                            /* its number */
        cv_rect(x0 + 5, y + (mini ? 0 : 2), b, b, C_HI);
    else if (op)
        cv_rect(x0 + 5, y + (mini ? 0 : 2), b, b, C_LINE);
    else
        cv_frame(x0 + 5, y + (mini ? 0 : 2), b, b, t ? C_GRAY : C_LINE);
    cv_text(x0 + 5 + (b - text_w(&FONT_T, SLOT_NUM[k])) / 2, y + (mini ? -1 : 3), &FONT_T, SLOT_NUM[k],
            here ? C_BLACK : op ? C_WHITE : C_GRAY);
    cv_text(x0 + (mini ? 20 : 24), y + (mini ? -1 : 1), mini ? &FONT_T : &FONT_XS, t ? fx_type_name(t) : "EMPTY",
            op ? C_WHITE : C_GRAY);
    if (t == FXT_DELAY && !full && !mini) {
        char preset[8] = "P";
        int_text((int32_t)set.dub_preset[k] + 1, preset + 1);
        cv_text(50, y + 2, &FONT_T, preset, op ? C_AMB : C_DIM);
        if (dub_is_edited(k)) cv_text(72, y + 2, &FONT_T, "*", C_AMB);
        if (set.dub_snap[k].freeze) cv_text(82, y + 2, &FONT_T, "HOLD", C_WHITE);
        if (dub_inst(k) < 0) cv_text(120, y + 2, &FONT_T, "OFF: ONE DUB", th_warn);
    }
    for (i = 0; i < 3u; i++)
        p[i] = sl->p[i];
    p[3] = sl->mix;
    if (!op && t && w > 200)
        cv_text(mini ? 96 : 96, y + (mini ? -1 : 3), &FONT_T, "BYPASS", C_DIM);
    else if (op && !full && !mini) {     /* a small picture, kept clear of the route letters */
        cv_rect(92, y + 3, 1, 12, C_LINE);
        st_plot(t, 98, 52, y + 9, 5.0f, p, xx, now, 0u, C_HI);
        cv_rect(154, y + 3, 1, 12, C_LINE);
    }
    if (t && t != FXT_EQ && !mini)       /* its mix, round */
        st_ring(204, y + 9, sl->mix, op ? C_HI : C_GRAY);
    mix_text(k, v);
    cv_text(x0 + w - 2 - text_w(&FONT_T, v), y + (mini ? -1 : 3), &FONT_T, v, op ? C_WHITE : C_GRAY);
    if (w > 200)                         /* ROUTE (PRD 8.5): B L S, in a dedicated column clear of the picture */
        for (i = 0; i < BRK_SRC; i++) {
            static const char *const SRC[BRK_SRC] = {"B", "", "L", "S"};   /* (source 1, FILLS: gone) */
            uint32_t pass = k >= set.rt_at[i] && set.rt_wet[i];
            if (i == 1u)
                continue;
            cv_text((mini ? 168 : 158) + (int32_t)(i ? i - 1u : 0u) * 8, y + (mini ? -1 : 3), &FONT_T, SRC[i],
                    pass && op ? C_HI : pass && t ? C_GRAY : C_BLOCK);
        }
    if (!full)
        return;
    cv_rect(4, top, 232, 36, C_BLACK);   /* the picture: the settings as the modulator leaves them now */
    if (dub_chain(k)) {
        if (FXPG == DUB_PRESET_PAGE)
            dub_preset_list(k, top);
        else
            dub_machine(k, top, now);
        for (i = 0; i < DUB_NPAGES; i++) {
            int32_t cx = 6 + (int32_t)i * 46;
            cv_rect(cx, top + 38, 44, 11, i == FXPG ? C_HI : C_BLACK);
            cv_text(cx + (44 - text_w(&FONT_T, DUB_PAGE_NAME[i])) / 2, top + 38, &FONT_T, DUB_PAGE_NAME[i],
                    i == FXPG ? C_BLACK : C_GRAY);
        }
        return;
    }
    for (i = 0; i < 4u; i++)
        p[i] = m->p[i];
    if (FXPG == XP_MOD) {                /* MOD: its cycle, where it is, what it moves */
        float depth = (xx[FXX_DEPTH] - 0.5f) * 2.0f;
        uint32_t shape = brk_idx(xx[FXX_SHAPE], BRK_MOD_SHAPES), mo = depth < -0.01f || depth > 0.01f;
        int32_t x, py = 0, yy;
        for (x = 0; shape < MOD_SH && x < 222; x++) {
            yy = top + 18 - (int32_t)(brk_mod_wave(shape, (float)x * (1.0f / 222.0f)) * 14.0f);
            if (x)
                cv_line(3 + x, py, 4 + x, yy, mo ? C_DIM : C_LINE);
            py = yy;
        }
        if (mo) {
            x = shape < MOD_SH ? (int32_t)(m->ph * 222.0f) : 111;
            yy = top + 18 - (int32_t)((shape == MOD_ENV ? 2.0f * m->mod - 1.0f : m->mod) * 14.0f);
            cv_rect(4 + x, top, 1, 36, C_GRAY);
            cv_rect(2 + x, yy - 2, 5, 5, C_WHITE);
        }
        v[0] = 0;
        text_cat(v, "> ");
        text_cat(v, base_param_name(k, (int)brk_idx(xx[FXX_TARGET], 4u)));
        cv_text(8, top, &FONT_T, v, mo ? C_HI : C_DIM);
        cv_text(222 - text_w(&FONT_T, BRK_MOD_SHAPE_NAME[shape]), top, &FONT_T, BRK_MOD_SHAPE_NAME[shape], C_GRAY);
    } else if (t == FXT_BGATE && FXPG != XP_MOD) {
        bgate_picture(k, top, 36, p, xx, sl->on);
    } else {
        st_plot(t, 4, 222, top + 18, 16.0f, p, xx, now, 1u, C_HI);
    }
    for (i = 0; i < 2u; i++) {           /* its level in and out (-48 .. 0 dB) */
        float lv = i ? m->out : m->in;
        int32_t lh = lv > 0.0039f ? (int32_t)((6.0206f * brk_log2f(lv) + 48.0f) * (36.0f / 48.0f)) : 0;
        lh = lh > 36 ? 36 : lh;
        cv_rect(228 + (int32_t)i * 4, top + 36 - lh, 3, lh, i ? C_HI : C_GRAY);
    }
    for (i = 0; i < NXP; i++) {          /* its parts */
        int32_t cx = 6 + (int32_t)i * 78;
        cv_rect(cx, top + 38, 72, 11, i == FXPG ? C_HI : C_BLACK);
        cv_text(cx + (72 - text_w(&FONT_T, XP_NAME[i])) / 2, top + 38, &FONT_T, XP_NAME[i],
                i == FXPG ? C_BLACK : C_GRAY);
    }
}
static void draw_stack(uint32_t now, uint32_t mini)
{
    uint32_t k, s, f = ui.fx_focus % BRK_FX_SLOTS, here, full, open = !ui.fx_chain && fx_open(f) && !mini;
    int32_t y, oy, sh, h;
    brk_fx_meter_t m;
    brk_fx_meter(f, &m);
    for (s = 0; s < (mini ? 1u : 3u); s++) {
        oy = (int32_t)s * 52;
        sh = mini || s == 2u ? 44 : 52;
        cv_begin(240, (uint32_t)sh, C_BLACK);
        y = mini ? 1 : 2;
        for (k = 0; k < BRK_FX_SLOTS; k++) {
            here = !ui.fx_chain && k == f;
            full = here && open;
            if (mini) {                  /* two columns of three */
                st_x0 = k < 3u ? 0 : 120;
                st_w = 120;
                y = 1 + (int32_t)(k % 3u) * 11;
                st_slot(k, y, 10, here, 0u, 1u, now, &m);
                continue;
            }
            st_x0 = 0;
            st_w = 240;
            if (open && !here) {         /* a slim line beside the open one */
                h = ST_SLIM;
                if (y + h > oy && y < oy + sh)
                    st_slot(k, y + 1 - oy, 10, 0u, 0u, 1u, now, &m);
                y += h + 1;
                continue;
            }
            h = full ? ST_OPEN : ST_ROW;
            if (y + h > oy && y < oy + sh)
                st_slot(k, y - oy, h, here, full, 0u, now, &m);
            y += h + 2;
        }
        st_x0 = 0;
        st_w = 240;
        if (!mini && (ui.fx_chain || !fx_open(f))) {   /* nothing open: what the knobs do here */
            const char *hint = ui.fx_chain ? "K1-K4 EFFECT MIX; SEL + K1/K2: SLOTS 5/6" : (*chs(f)).type == FXT_EMPTY
                               ? "PRESETS PUTS AN EFFECT IN" : "SEL + FX SWITCHES IT ON";
            cv_text(6, y + 8 - oy, &FONT_T, hint, C_DIM);
        }
        cv_blit(0, (uint32_t)(ST_TOP + oy));
    }
}

/* the FX page: the accordion, or a full detail view with the six slots above (MB COMP / BAND GATE); ARP: the shown
 * key's effect */
static void draw_chain(void)
{
    uint32_t now = plat_ms(), f = ui.fx_focus % BRK_FX_SLOTS, mb, bg;
    if (ui.page != PG_FX) {
        draw_xview(now);
        return;
    }
    mb = !ui.fx_chain && (*chs(f)).type == FXT_MBCOMP && fx_open(f);
    bg = !ui.fx_chain && (*chs(f)).type == FXT_BGATE && fx_open(f) && FXPG != XP_MOD;
    draw_stack(now, mb || bg);
    if (mb)
        draw_mbcomp(now);
    else if (bg)
        draw_bgate(now);
}
