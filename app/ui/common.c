/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the UI's state, its text helpers, messages, tap tempo, the screen's colours and big text. (Part of
 * app.c's unity: included there in order.) */

/* the screen's maths: the engine's shared copies (brk_math.c), not an inline copy at every call (the flash is full) */
#define brk_exp2f brk_exp2f_c
#define brk_log2f brk_log2f_c

/* the pages (their numbers kept: the scenarios' "expect page"). PG_EDIT: EDIT's own (MATHCORE until 6 Dec 2026; the
 * session editor next, PRD_TAKE_EDITOR), where the drums' design was; page 7 was the snare and hat's, gone with them (22 Nov 2026); since 1.7 it is HOME's LOOP */
enum { PG_HOME, PG_GEN, PG_FX, PG_GLOBAL, PG_EDIT, PG_MIX, PG_SEQ, PG_LOOP, PG_TAP, PG_ARP, PG_SPLIT, NPAGES };
/* GLOBAL's sections and parts are shared with the earlier FX helpers for its embedded PACK editor. */
enum { GP_MIDI, GP_PITCH, GP_CHAN, GP_VOICES, GP_SYS, GP_LINK, GP_PACK };
static const char *const PAD_NAME[BRK_NPADS] = {"R8", "R16", "R32", "REV", "GLT", "HLF", "STP", "GAT", "RND",
                                                "FLT", "DUB"};
static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;

#define TAPS 8u                          /* tap tempo: the last eight taps (seven intervals) average */
static struct {
    uint32_t keys, btn;
    uint8_t page, fx_focus;              /* fx_focus: the FX chain's slot the FX page tunes (0..3) */
    char msg[2][24];
    uint32_t msg_until;
    uint32_t taps[TAPS], ntaps;          /* tap tempo on SEL: the taps' times, how many in this run */
    uint32_t oct_t, oct_rep;             /* OCT- / OCT+ held: repeats that speed up */
    int32_t last_step, last_slice, last_layer;
    int8_t last_half;
    uint32_t last_pads, last_keys, last_hdr;
    uint32_t intro_t0;                   /* the start screen: when it began (0: over) */
    uint8_t intro, intro_drawn;          /* showing it; blocks drawn so far */
    uint8_t touched;                     /* a key, button or encoder moved since app_frame last looked */
    uint32_t panel_drawn;                /* the GLOBAL panel's, the MB COMP meter's last frame */
    int8_t pad_focus;                    /* the pad held last (its animation, K1-K4 tune it); -1 none */
    int8_t key_focus;                    /* the white key held that loops (its view, K1-K4 tune it); -1 none */
    uint8_t key_layer;                   /* K1-K4 on a key held: 0 its loop, 1 its slice's effect (FX flips) */
    uint8_t key_turned;                  /* a knob turned while it is held: its view at once */
    uint32_t key_since;                  /* when it was pressed */
    int16_t shown;                       /* the strip shows: -1 the blocks, 0..10 a pad, 100 + k white key k */
    uint8_t gpage;                       /* the GLOBAL page's part (GP_*, ui/global.c) */
    uint8_t mpage;                       /* the MIXER's part: 0 LEVELS (break, loops, shots, FX), 1 ROUTE, 2 GROOVE */
    uint8_t rt_row;                      /* ROUTE's row: its source, BREAK 0, LOOPS 2, SHOTS 3, MASTER 4 (1: FILLS, gone) */
    uint8_t seq_lane, seq_step;          /* the SEQ page: the lane (SL_*) and the break step (0..31) it edits */
    uint8_t shot_pen, shot_half;         /* its SHOTS lane: the event the keys put (BRK_EV_* - 1), the half shown */
    uint8_t rec;                         /* REC: white keys and MIDI notes write into the pattern as it plays */
    uint8_t help;                        /* SEL held: full-screen combinations for the current page */
    uint8_t guide, guide_redraw;          /* contextual page help overlay */
    uint32_t tap_last;                   /* the last tap (TAP's flash) */
    uint8_t drawn_page;                  /* the page last drawn (TAP takes the whole screen: leaving it redraws all) */
    uint32_t idle_t;                     /* the last key, button or knob touched (the demo: demo.c) */
    uint32_t lobo_t;                     /* RESET ALL done: the lobotomy screen, since then (0: not showing) */
    uint8_t home_hold, home_combo;       /* HOME held on its page (up alone: its other part); PLAY pressed meanwhile */
    uint8_t fx_hold, fx_turned;          /* FX held on the FX page (up alone: the next slot); a knob turned meanwhile */
    uint8_t fx_page;                     /* the focused slot's part: MAIN, MORE, MOD (an MB COMP: MBP_*) */
    uint8_t fx_chain;                    /* the FX page's cursor on CHAIN (K1-K4: the slots' mixes), above slot 1 */
    float mb_hold[3];                    /* its bands' reduction peaks held (dB), and since when */
    uint32_t mb_hold_t[3];
    uint32_t reset_t;                    /* GLOBAL's RESET ALL: when it was first turned (it asks twice) */
    uint32_t mix_drawn;                  /* its faders' meters: when last drawn */
    uint32_t pad_since, fx_drawn;        /* when it was pressed; the animation's last frame */
    float reel;                          /* the tape stop's reels, turns */
    uint8_t redraw;                      /* RG_* bits: the regions to draw again */
} ui;
/* the white keys play slices (or, on SEQ, steps; on TAP, taps) */
static void page_say(void);              /* the header: the page's button and part, as its tabs (main.c) */
/* GLO's PACK section keeps its controls beside the pack pages while ARP remains the live performance view. */
static void arp_pack_enter(int32_t d);
static void arp_pack_select(int32_t d);
static void arp_pack_next_part(void);
static const char *arp_pack_knob_name(uint32_t i);
static void arp_pack_knob_value(uint32_t i, char *t);
static void arp_pack_knob_turn(uint32_t i, int32_t d);
static void arp_pack_label(char *t);
static void arp_pack_draw(void);
static int slices_page(void) { return ui.page != PG_SEQ && ui.page != PG_TAP; }
static int pads_page(void) { return ui.page != PG_ARP; }   /* the black keys are the pads (not ARP's) */
static int home_loop_available(void) { return sset_of(set.brk) != 0; }
static int home_page(void) { return ui.page == PG_HOME || ui.page == PG_GEN || ui.page == PG_SPLIT ||
                                    (ui.page == PG_LOOP && home_loop_available()); }
enum { RG_HEAD = 1, RG_WAVE = 2, RG_BLOCKS = 4, RG_FOOT = 8, RG_ALL = 15, RG_FX = 16 };
#define RG_BREAK (RG_WAVE | RG_BLOCKS)   /* a break lands: its waveform and Slice Map rows redraw in EDIT and HOME */
/* Edit recovery declarations: implementations live in seq.c, which is included after FX and the shared pages. */
enum { UNDO_RANDOM = 1, UNDO_CLEAR = 2, UNDO_LANE = 16, UNDO_STEP = 32,
       UNDO_FX_EDIT = 49, UNDO_LANE_TOGGLE = 64 };
enum { SNAP_PATTERN = 1, SNAP_FX = 5 };
static void undo_mark(uint32_t what);
static void undo_mark_target(uint32_t what, uint8_t kind, uint8_t index, const void *src, uint32_t size);
static void undo_mark_fx(uint32_t what, uint32_t slot);
static int ab_swap_target(uint8_t kind, uint8_t index, void *target, uint32_t size);
/* the recorder's stand-ins for the engine's calls (ui/rec.c): the call, and with a take recording, its event */
static void rc_key(int s, int down);
static void rc_key_vel(int s, int down, uint32_t vel);
static void rc_pad(int i, int down);
static void rc_ly_hit(uint32_t i, int down);
static void rc_ly_want(uint32_t i, int on, uint32_t q);
static void rc_half(int h);
static void rc_jog(int32_t d);
static void rc_role(uint32_t r);
static int ab_swap_fx(uint32_t slot);
static void ab_invalidate(void);


/* Shared CHOPPAH waveform renderer: each column the peak's silhouette in one flat colour over a quiet centre guide
 * (the low / mid / high envelopes are still passed, only to keep the silhouette at least as tall as any band). What sounds
 * is the brand amber (C_HI), the rest grey (C_DIM), WV_INK dark on a lit block (C_BLOCK_HI). A pack's theme recolours
 * the palette. orange: WV_LIT mixed towards C_AMB, t of 256. */
#define WV_LIT 0
#define WV_DIM 1
#define WV_INK 2
#define WV_GRAY 3
static uint16_t rgb_mix(uint16_t a, uint16_t b, uint32_t t)   /* RGB565: a to b, t of 256 */
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8;
    uint32_t g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8;
    uint32_t bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}
static void wave_draw_col_tint(int32_t x, int32_t cy, int32_t scale, uint32_t peak,
                               uint32_t low, uint32_t mid, uint32_t high, uint32_t maxv, int mode, uint32_t orange)
{
    int32_t p;
    uint16_t c;
    if (!maxv) return;
    cv_rect(x, cy, 1, 1, C_LINE);        /* a quiet centre guide, under the waveform (as in SPLIT) */
    if (low > peak) peak = low;
    if (mid > peak) peak = mid;
    if (high > peak) peak = high;
    p = (int32_t)(peak * (uint32_t)scale / maxv);
    if (p < 1 && peak) p = 1;
    if (p <= 0) return;
    c = mode == WV_LIT ? (orange ? rgb_mix(C_HI, C_AMB, orange) : C_HI)
        : mode == WV_INK ? rgb_mix(th_block_hi, C_BLACK, 200u) : C_DIM;
    cv_rect(x, cy - p, 1, 2 * p + 1, c);
}
static void wave_draw_col(int32_t x, int32_t cy, int32_t scale, uint32_t peak,
                          uint32_t low, uint32_t mid, uint32_t high, uint32_t maxv, int mode)
{
    wave_draw_col_tint(x, cy, scale, peak, low, mid, high, maxv, mode, 0u);
}

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static uint32_t text_len(const char *t)
{
    uint32_t n = 0;
    while (t[n])
        n++;
    return n;
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void tenths_text(int32_t v, char *b)   /* 1700 -> "170.0" */
{
    char t[12];
    int_text(v / 10, b);
    t[0] = '.';
    t[1] = (char)('0' + (v < 0 ? -v : v) % 10);
    t[2] = 0;
    text_cat(b, t);
}

static uint32_t say_keep;                 /* the next app_say is a warning (app_warn) */
void app_say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw |= 1u;               /* RG_HEAD: the message */
    if (ann_on() && a && a[0]) {   /* and to a screen reader: a run (a knob turning) said once it settles */
        char t[48];
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        if (ui.help)               /* SEL + an action: speak it before the temporary help view */
            ann_say(t, 0, ANN_NOW);
        else if (say_keep)         /* a warning: at once, heard whole */
            ann_say(t, 0, ANN_NOW | ANN_KEEP);
        else
            ann_later(t, ANN_NOW, 120u, plat_ms());
    }
    say_keep = 0u;
}
static void app_warn(const char *a, const char *b)   /* a warning: heard whole (ANN_KEEP) */
{
    say_keep = ANN_KEEP;
    app_say(a, b);
}

static void say_int(const char *what, int32_t v, const char *unit)
{
    char t[24];
    int_text(v, t);
    text_cat(t, unit);
    app_say(what, t);
}

static float knob_f(float v, int32_t d, float step, float lo, float hi)
{
    v += (float)d * step;
    return v < lo ? lo : v > hi ? hi : v;
}

/* tap tempo (PRD A-38): taps on TAP's ENV button or white keys. The tempo follows from the second tap on, the mean
 * of the last eight taps; a pause of 2 s starts a new run, and a tap far off the run's pace starts one from the tap
 * before. */
static void tap_tempo(uint32_t t)
{
    char a[12], v[16];
    uint32_t n, span;
    if (ui.ntaps && t - ui.taps[(ui.ntaps - 1u) % TAPS] > 2000u)
        ui.ntaps = 0u;                   /* a pause starts a new run */
    if (ui.ntaps >= 3u) {                /* far off the run's pace: a new run from the last tap */
        uint32_t last = ui.taps[(ui.ntaps - 1u) % TAPS], m = ui.ntaps < TAPS ? ui.ntaps : TAPS;
        uint32_t avg = (last - ui.taps[(ui.ntaps - m) % TAPS]) / (m - 1u), iv = t - last;
        if (iv * 10u < avg * 7u || iv * 10u > avg * 14u) {
            ui.taps[0] = last;
            ui.ntaps = 1u;
        }
    }
    ui.taps[ui.ntaps % TAPS] = t;
    ui.ntaps++;
    ui.tap_last = t | 1u;
    ui.redraw |= 4u;                     /* (RG_BLOCKS: the TAP page) */
    a[0] = 0;
    text_cat(a, "TAP ");
    int_text((int32_t)(ui.ntaps < 99u ? ui.ntaps : 99u), a + 4);
    if (ui.ntaps < 2u) {
        app_say(a, "AGAIN IN TIME");
        return;
    }
    n = ui.ntaps < TAPS ? ui.ntaps : TAPS;
    span = t - ui.taps[(ui.ntaps - n) % TAPS];
    if (!span)
        return;
    n = (n - 1u) * 600000u / span;       /* BPM x 10 */
    set.tempo_x10 = (uint16_t)(n < 400u ? 400u : n > 3000u ? 3000u : n);
    changed();
    tenths_text(set.tempo_x10, v);
    text_cat(v, " BPM");
    app_say(a, v);
}

/* ------------------------------------------------------------- the FX chain --- */

static void hz_text(float hz, char *t)   /* 340 -> "340HZ", 1234 -> "1.2K" */
{
    t[0] = 0;
    if (hz >= 1000.0f) {
        tenths_text((int32_t)(hz / 100.0f + 0.5f), t);
        text_cat(t, "K");
    } else {
        int_text((int32_t)(hz + 0.5f), t);
        text_cat(t, "HZ");
    }
}

static void hundredths_text(float v, char *t)   /* 0.25 -> "0.25" (0..99.99) */
{
    int32_t c = (int32_t)(v * 100.0f + 0.5f);
    char d[4];
    int_text(c / 100, t);
    text_cat(t, ".");
    d[0] = (char)('0' + c / 10 % 10);
    d[1] = (char)('0' + c % 10);
    d[2] = 0;
    text_cat(t, d);
}

static void pct_text(float v, char *t)   /* 0.42 -> "42%" */
{
    int_text((int32_t)(v * 100.0f + (v < 0.0f ? -0.5f : 0.5f)), t);
    text_cat(t, "%");
}
static void signed_tenths(float v, const char *unit, char *t)   /* -1.5 -> "-1.5ST" */
{
    int32_t x = (int32_t)(v * 10.0f + (v < 0.0f ? -0.5f : 0.5f));
    t[0] = x > 0 ? '+' : 0;
    t[1] = 0;
    tenths_text(x, t + (x > 0));
    if (x < 0 && x > -10) {              /* tenths_text drops the sign of -0.x */
        t[0] = '-';
        tenths_text(-x, t + 1);
    }
    text_cat(t, unit);
}
static void times_text(float v, char *t) /* 0.5 -> "x0.50" */
{
    int32_t x = (int32_t)(v * 100.0f + 0.5f);
    char d[8];
    t[0] = 'x';
    int_text(x / 100, t + 1);
    text_cat(t, ".");
    d[0] = (char)('0' + x / 10 % 10);
    d[1] = (char)('0' + x % 10);
    d[2] = 0;
    text_cat(t, d);
}

/* ------------------------------------------------------------- start screen --- */
#define C_BLOCK th_block                 /* a slice block's ground (RGB(24, 24, 30); a pack's theme: its panel) */
#define C_BLOCK_HI th_block_hi           /* the block sounding (RGB(255, 184, 70); a pack's theme: its wave) */

/* big text: a font at twice its size, each of its pixels a 2 x 2 block (blended as cv_text blends). It stands in for
 * a 31-pixel font: that one costs 20 KB of flash, which Bluetooth audio needed */
static int32_t text2_w(const felucca_font_t *f, const char *s) { return 2 * text_w(f, s); }
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n);
static int32_t cv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    return cv_textn(x, y, f, s, c, 2u);
}
/* a font at n times its size (TAP's tempo: 3) */
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n)
{
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t a = gd[gy * bpr + gx / 2u], k;
                a = (gx & 1u) ? (a & 15u) : (a >> 4);
                if (!a)
                    continue;
                for (k = 0; k < n * n; k++) {
                    int32_t px = x + (int32_t)n * ((int32_t)gx - f->pad) + (int32_t)(k % n),
                            py = y + (int32_t)n * (int32_t)gy + (int32_t)(k / n) + cv_oy;
                    uint32_t at, bg;
                    if ((uint32_t)px >= cv_w || py < cv_y0 || py >= cv_y1)
                        continue;
                    at = (uint32_t)py * cv_w + (uint32_t)px;
                    bg = swap16(cv_px[at]);
                    cv_px[at] = swap16((((r * a + (bg >> 11) * (15u - a)) / 15u) << 11) |
                                       (((g * a + ((bg >> 5) & 63u) * (15u - a)) / 15u) << 5) |
                                       ((b * a + (bg & 31u) * (15u - a)) / 15u));
                }
            }
        x += (int32_t)n * f->adv[gi];
    }
    return x;
}
