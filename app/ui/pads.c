/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the black-key pads: their own settings (K1-K4 while held) and their animations. (Part of app.c's unity:
 * included there in order.) */

/* -------------------------------------------------- the pads' own settings --- */
/* what K1-K4 tune while a pad is held, by pad (brk.h PAD_*); 0: that knob does nothing for it */
static const char *const PAD_KNOB[BRK_NPADS][4] = {
    {"RATE", "DECAY", "PITCH", "LEVEL"}, {"RATE", "DECAY", "PITCH", "LEVEL"}, {"RATE", "DECAY", "PITCH", "LEVEL"},
    {"SPEED", 0, 0, 0}, {"GRID", "LENGTH", "AMOUNT", "PATTERN"}, {"MODE", "SPEED", 0, "PITCH"}, {"MODE", "STOP", "SPIN UP", 0},
    {"RATE", "LENGTH", 0, 0}, {"MODE", "AMOUNT", "PITCH", 0}, {"TARGET", "RESO", "SPEED", 0},
    {"PRESET", "FEEDBACK", "TONE", "MIX"}};
static const char *const PAD_TITLE[BRK_NPADS] = {"ROLL", "ROLL", "ROLL", "REVERSE", "GLITCH", "HALF SPEED",
                                                  "TAPE STOP", "GATE", "RANDOM", "FILTER", "DUB"};
/* The DUB preset is also shown beside its full name in the pad visual. Keep K1's value inside one knob column. */
static const char *const DUB_PAD_PRESET_SHORT[BRK_DUB_PRESETS] = {
    "CLASSIC", "TAPE", "SPRING", "AMEN", "JUNGLE", "SLAP", "TRIPLET", "DOTTED", "GHOST", "RIDE", "FROZEN", "BROKEN"};
static const char *const DBL_MODE_NAME[BRK_DBL_MODES] = {"CHOP", "SPEED"};   /* DOUBLE: the pitch kept, or higher */
static const char *const STOP_MODE_NAME[BRK_STOP_MODES] = {"TAPE", "SCRATCH"};
static const char *const RND_MODE_NAME[BRK_RND_MODES] = {"SHUFFLE", "DRIFT", "TWIST"};
static const char *const RND_K4[BRK_RND_MODES] = {0, "RANGE", "TWIST"};   /* RANDOM's K4, by its MODE */
static const char *const RND_TWIST_TAG[BRK_RT] = {"-", "REV", "RPT", "X2"};
static const char *const HALF_MODE_NAME[2] = {"HALF", "DOUBLE"};
static const char *const DBL_KNOB[4] = {"MODE", "RATE", "STYLE", "PITCH"};   /* HALF SPEED in DOUBLE */
static const char *const GLT_GRID_NAME[BRK_GLT_GRIDS] = {"1/16", "1/8", "1/4"};
static const char *const GLT_KIND_TAG[BRK_GK] = {"", "STUT", "BUZZ", "CRSH", "DOWN", "UP", "REV"};
static int scratching(void) { return set.pads.stop_mode == STOP_SCRATCH; }   /* TAPE STOP is the record */
static int doubling(void) { return set.half_mode == 1u; }                    /* HALF SPEED is DOUBLE */
static const char *pad_knob_name(int pad, int k)   /* what K1-K4 tune (HALF SPEED's: by its MODE) */
{
    if (pad < 0 || pad >= BRK_NPADS || k < 0 || k > 3)
        return 0;
    if (pad == PAD_RANDOM && k == 3)
        return RND_K4[set.rnd_mode % BRK_RND_MODES];
    return pad == PAD_HALF && doubling() ? DBL_KNOB[k] : PAD_KNOB[pad][k];
}

/* -1..1 as the DJ filter's frequency: "LP 340HZ" / "HP 1.2K" */
static void dj_text(float dj, char *t)
{
    float hz;
    t[0] = 0;
    if (dj > -0.01f && dj < 0.01f) {
        text_cat(t, "OFF");
        return;
    }
    hz = dj > 0.0f ? 20.0f * brk_exp2f(dj * 8.2f) : 18000.0f * brk_exp2f(dj * 7.8f);
    text_cat(t, dj > 0.0f ? "HP " : "LP ");
    if (hz >= 1000.0f) {
        tenths_text((int32_t)(hz / 100.0f), t + 3);
        text_cat(t, "K");
    } else {
        int_text((int32_t)hz, t + 3);
        text_cat(t, "HZ");
    }
}

/* the roll's decay: "DOWN 20%" each repeat quieter, "UP 20%" a swell, "OFF" */
static void roll_decay_text(float dc, char *t)
{
    char v[8];
    t[0] = 0;
    if (dc > -0.01f && dc < 0.01f) {
        text_cat(t, "OFF");
        return;
    }
    text_cat(t, dc > 0.0f ? "DOWN " : "UP ");
    pct_text(dc > 0.0f ? dc : -dc, v);
    text_cat(t, v);
}

static void pad_knob_value(int pad, int k, char *t)
{
    const brk_padset_t *p = &set.pads;
    const brk_fx_t *f = &set.fx;
    t[0] = 0;
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0:
        if (k == 0) text_cat(t, BRK_ROLL_DIV_NAME[p->roll_div[pad] % BRK_ROLL_DIVS]);
        else if (k == 1) roll_decay_text(p->roll_decay, t);
        else if (k == 2) signed_tenths(p->roll_pitch, "ST", t);
        else pct_text((float)(p->roll_level ? p->roll_level : 100u) * 0.01f, t);
        break;
    case PAD_REVERSE: times_text(p->rev_speed, t); break;
    case PAD_GLITCH:
        if (k == 0) text_cat(t, GLT_GRID_NAME[set.glt_grid % BRK_GLT_GRIDS]);
        else if (k == 1) text_cat(t, set.glt_bars ? "2 BARS" : "1 BAR");
        else if (k == 2) pct_text((float)set.glt_amount * 0.01f, t);
        else int_text((int32_t)(set.glt_var ? set.glt_var : 1u), t);
        break;
    case PAD_HALF:
        if (k == 0) text_cat(t, HALF_MODE_NAME[doubling()]);
        else if (!doubling() && k == 1) times_text(p->half_speed, t);
        else if (!doubling()) signed_tenths((float)set.half_pitch, "ST", t);
        else if (k == 1) { t[0] = 'x'; int_text((int32_t)(2u + p->dbl_rate % BRK_DBL_RATES), t + 1); }
        else if (k == 2) text_cat(t, DBL_MODE_NAME[p->dbl_mode % BRK_DBL_MODES]);
        else signed_tenths(p->dbl_pitch, "ST", t);
        break;
    case PAD_TAPESTOP:
        if (k == 0) {
            text_cat(t, STOP_MODE_NAME[p->stop_mode % BRK_STOP_MODES]);
            break;
        }
        if (k == 1)
            signed_tenths(p->stop_beats, " BT", t);
        else
            signed_tenths(p->spin_steps, " ST", t);
        if (t[0] == '+') {               /* (no sign: always positive) */
            uint32_t j = 0;
            do
                t[j] = t[j + 1];
            while (t[j++]);
        }
        break;
    case PAD_GATE:
        if (k == 0) text_cat(t, BRK_GATE_DIV_NAME[p->gate_div % BRK_GATE_DIVS]);
        else pct_text(p->gate_len, t);
        break;
    case PAD_RANDOM:
        if (k == 0) text_cat(t, RND_MODE_NAME[set.rnd_mode % BRK_RND_MODES]);
        else if (k == 1) pct_text(p->rnd_amount, t);
        else if (k == 2) { int_text((int32_t)p->rnd_pitch, t); text_cat(t, "ST"); }
        else if (set.rnd_mode % BRK_RND_MODES == RND_DRIFT) {
            int_text((int32_t)(set.rnd_range ? set.rnd_range : 1u), t);
            text_cat(t, " SLICES");
        } else pct_text((float)set.rnd_twist * 0.01f, t);
        break;
    case PAD_FILTER:
        if (k == 0) dj_text(f->flt_target, t);
        else if (k == 1) pct_text(f->flt_res, t);
        else pct_text(f->flt_speed, t);
        break;
    case PAD_DUB: {
        brk_dub_params_t dp;
        const brk_dub_params_t *d = dub_at(BRK_FX_SLOTS, &dp);
        if (k == 0) {
            text_cat(t, DUB_PAD_PRESET_SHORT[set.dub_preset[BRK_FX_SLOTS] % BRK_DUB_PRESETS]);
            if (dub_is_edited(BRK_FX_SLOTS)) text_cat(t, " *");
        } else
            pct_text(k == 1 ? d->feedback : k == 2 ? d->tone : d->mix, t);
        break;
    }
    default: break;
    }
}

static void pad_knob_turn(int pad, int k, int32_t d)
{
    brk_padset_t *p = &set.pads;
    brk_fx_t *f = &set.fx;
    char t[16];
    if (!pad_knob_name(pad, k))
        return;
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0:
        if (k == 0) p->roll_div[pad] = (uint8_t)clamp((int32_t)p->roll_div[pad] + d, 0, BRK_ROLL_DIVS - 1);
        else if (k == 1) p->roll_decay = knob_f(p->roll_decay, d, 0.02f, -0.9f, 0.9f);
        else if (k == 2) {               /* 0.1 a detent, 0.5 turned fast (a run of detents < 40 ms apart) */
            static uint32_t last, run;
            uint32_t now = plat_ms();
            float v;
            run = now - last < 40u ? run + 1u : 0u;
            last = now;
            v = knob_f(p->roll_pitch, d, run >= 3u || d > 2 || d < -2 ? 0.5f : 0.1f, -12.0f, 12.0f);
            p->roll_pitch = (float)(int32_t)(v * 10.0f + (v < 0.0f ? -0.5f : 0.5f)) * 0.1f;   /* (on the tenth) */
        }
        else p->roll_level = (uint8_t)clamp((int32_t)(p->roll_level ? p->roll_level : 100u) + d * 5, 5, 100);
        break;
    case PAD_REVERSE: p->rev_speed = knob_f(p->rev_speed, d, 0.05f, 0.5f, 2.0f); break;
    case PAD_GLITCH:                     /* (the next part plays the new pattern) */
        if (k == 0) set.glt_grid = (uint8_t)clamp((int32_t)(set.glt_grid % BRK_GLT_GRIDS) + d, 0, BRK_GLT_GRIDS - 1);
        else if (k == 1) set.glt_bars = d > 0 ? 1u : 0u;
        else if (k == 2) set.glt_amount = (uint8_t)clamp((int32_t)set.glt_amount + d * 5, 0, 100);
        else set.glt_var = (uint8_t)clamp((int32_t)(set.glt_var ? set.glt_var : 1u) + d, 1, 99);
        break;
    case PAD_HALF:                       /* (MODE: the next press is the new mode's) */
        if (k == 0) set.half_mode = d > 0 ? 1u : 0u;
        else if (!doubling() && k == 1) p->half_speed = knob_f(p->half_speed, d, 0.05f, 0.25f, 0.75f);
        else if (!doubling()) set.half_pitch = (int8_t)clamp((int32_t)set.half_pitch + d, -12, 12);
        else if (k == 1) p->dbl_rate = (uint8_t)clamp((int32_t)(p->dbl_rate % BRK_DBL_RATES) + d, 0, BRK_DBL_RATES - 1);
        else if (k == 2) p->dbl_mode = (uint8_t)clamp((int32_t)(p->dbl_mode % BRK_DBL_MODES) + d, 0, BRK_DBL_MODES - 1);
        else p->dbl_pitch = knob_f(p->dbl_pitch, d, 1.0f, -12.0f, 12.0f);
        break;
    case PAD_TAPESTOP:                   /* (MODE: the next press is the new mode's) */
        if (k == 0) p->stop_mode = (uint8_t)clamp((int32_t)(p->stop_mode % BRK_STOP_MODES) + d, 0, BRK_STOP_MODES - 1);
        else if (k == 1) p->stop_beats = knob_f(p->stop_beats, d, 0.25f, 0.25f, 4.0f);
        else p->spin_steps = knob_f(p->spin_steps, d, 0.25f, 0.25f, 8.0f);
        break;
    case PAD_GATE:
        if (k == 0) p->gate_div = (uint8_t)clamp((int32_t)p->gate_div + d, 0, BRK_GATE_DIVS - 1);
        else p->gate_len = knob_f(p->gate_len, d, 0.05f, 0.1f, 0.9f);
        break;
    case PAD_RANDOM:
        if (k == 0) set.rnd_mode = (uint8_t)clamp((int32_t)(set.rnd_mode % BRK_RND_MODES) + d, 0, BRK_RND_MODES - 1);
        else if (k == 1) p->rnd_amount = knob_f(p->rnd_amount, d, 0.05f, 0.0f, 1.0f);
        else if (k == 2) p->rnd_pitch = knob_f(p->rnd_pitch, d, 1.0f, 0.0f, 12.0f);
        else if (set.rnd_mode % BRK_RND_MODES == RND_DRIFT)
            set.rnd_range = (uint8_t)clamp((int32_t)(set.rnd_range ? set.rnd_range : 1u) + d, 1, BRK_RND_RANGE);
        else set.rnd_twist = (uint8_t)clamp((int32_t)set.rnd_twist + d * 5, 0, 100);
        break;
    case PAD_FILTER:
        if (k == 0) f->flt_target = knob_f(f->flt_target, d, 0.04f, -1.0f, 1.0f);
        else if (k == 1) f->flt_res = knob_f(f->flt_res, d, 0.02f, 0.0f, 0.95f);
        else f->flt_speed = knob_f(f->flt_speed, d, 0.02f, 0.0f, 1.0f);
        break;
    case PAD_DUB: {
        brk_dub_params_t dp, *q = &dp;
        dub_get(BRK_FX_SLOTS, q);
        if (k == 0) {
            int32_t id = (int32_t)set.dub_preset[BRK_FX_SLOTS] + (d > 0 ? 1 : -1);
            if (id < 0) id = BRK_DUB_PRESETS - 1;
            if (id >= (int32_t)BRK_DUB_PRESETS) id = 0;
            dub_load_preset(BRK_FX_SLOTS, (uint32_t)id);
        } else if (k == 1)
            q->feedback = knob_f(q->feedback, d, 0.02f, 0.0f, 0.98f);
        else if (k == 2)
            q->tone = knob_f(q->tone, d, 0.02f, 0.0f, 1.0f);
        else
            q->mix = knob_f(q->mix, d, 0.02f, 0.0f, 1.0f);
        if (k)
            dub_put(BRK_FX_SLOTS, q);
        break;
    }
    default: break;
    }
    pad_knob_value(pad, k, t);
    app_say(pad == PAD_DUB && k == 0 ? "PRESET" : pad_knob_name(pad, k),
            pad == PAD_DUB && k == 0 ? BRK_DUB_PRESET_NAME[set.dub_preset[BRK_FX_SLOTS] % BRK_DUB_PRESETS] : t);
    changed();
}

/* ---------------------------------------------------------- pad animations --- */
#define C_ICE RGB(150, 220, 255)
#define C_DUB RGB(120, 230, 160)
#define FX_Y 90                          /* the animation's strip: 240 x 96 where the slice blocks are */
#define FX_MID 58                        /* its waveform's centre line, in the strip */
#define FX_BAND 48                       /* drawn in two bands of 48 rows (the canvas holds 60) */

/* The pictures are laid out in the strip's 96 rows. With no waveform on the screen (key_full: a split on HOME, ARP,
 * FX, the mixer, TAP) a held pad's picture takes the whole area, 148 rows from 44, like a held key's: its title row
 * (0..PV_TOP) stays as it is and everything under it is stretched to fill the rest (pv_num, Q8: 128 rows for 76).
 * Rectangles and the waveforms' columns stretch; a text keeps its size, its middle moved where it falls; the round
 * things (records, reels, the wheel) stay round, their centres moved and their radii pv_rs as big. Off (pv_num 256),
 * every call here is the canvas's own. */
#define PV_TOP 20
static int32_t pv_num = 256, pv_rs = 256, pv_raw;   /* (pv_raw: drawing in screen rows already) */
static int32_t pv_y(int32_t y)
{
    return pv_num == 256 || pv_raw || y <= PV_TOP ? y : PV_TOP + ((y - PV_TOP) * pv_num + 128) / 256;
}
static int32_t fx_r(int32_t r) { return pv_num == 256 ? r : (r * pv_rs + 128) / 256; }
static void pv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t y0 = pv_y(y), y1 = pv_y(y + h);
    if (h > 0)                           /* (an empty one stays empty) */
        cv_rect(x, y0, w, y1 > y0 ? y1 - y0 : 1, c);
}
static int32_t pv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *t, uint16_t c)
{
    return cv_text(x, pv_y(y + f->h / 2) - f->h / 2, f, t, c);
}
static int32_t pv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *t, uint16_t c)
{
    return cv_text2(x, pv_y(y + f->h) - f->h, f, t, c);
}
static void pv_wave(int32_t x, int32_t cy, int32_t scale, uint32_t peak, uint32_t low, uint32_t mid, uint32_t high,
                    uint32_t maxv, int mode)
{
    if (pv_num != 256 && !pv_raw)
        scale = (scale * pv_num + 128) / 256;
    wave_draw_col(x, pv_y(cy), scale, peak, low, mid, high, maxv, mode);
}
#define cv_rect pv_rect                  /* (to the end of draw_fx) */
#define cv_text pv_text
#define cv_text2 pv_text2
#define wave_draw_col pv_wave

static uint32_t fx_hash(uint32_t x)      /* a stable pseudo-random number from x (the screen's dice) */
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    return x ^ (x >> 16);
}

static void fx_spoke(int32_t cx, int32_t cy, float a, int32_t r0, int32_t r1, uint16_t col);
static void fx_ring(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* a circle of dots */
{
    uint32_t a, n = fx_r(r) > 40 ? 96u : 64u;   /* (more dots round a bigger one) */
    for (a = 0; a < n; a++)
        fx_spoke(cx, cy, (float)a / (float)n, r, r, c);
}

static void fx_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t n = (x1 > x0 ? x1 - x0 : x0 - x1) > (y1 > y0 ? y1 - y0 : y0 - y1) ? (x1 > x0 ? x1 - x0 : x0 - x1)
                                                                            : (y1 > y0 ? y1 - y0 : y0 - y1), i;
    for (i = 0; i <= n; i++)
        cv_rect(x0 + (x1 - x0) * i / (n ? n : 1), y0 + (y1 - y0) * i / (n ? n : 1), 2, 2, c);
}

/* a spoke at angle a (turns, 0 to the right) from radius r0 out to r1 */
static void fx_spoke(int32_t cx, int32_t cy, float a, int32_t r0, int32_t r1, uint16_t col)
{
    float c = brk_sin_turns(a + 0.25f), sn = brk_sin_turns(a);
    int32_t raw = pv_raw;
    cy = pv_y(cy), r0 = fx_r(r0), r1 = fx_r(r1);   /* (round on the stretched picture too) */
    pv_raw = 1;
    fx_line(cx + (int32_t)((float)r0 * c), cy + (int32_t)((float)r0 * sn), cx + (int32_t)((float)r1 * c),
            cy + (int32_t)((float)r1 * sn), col);
    pv_raw = raw;
}

/* a slice's shape over w columns from x, about centre line cy, scale rows high at full, h times as tall */
static void fx_slice_at(int32_t s, int32_t x, int32_t w, int32_t cy, int32_t scale, float h, int mode)
{
    int32_t i;
    if (s < 0 || s >= (int32_t)blk_n || w < 1)
        return;
    for (i = 0; i < w; i++) {
        uint32_t wi = blk_wave_x(brk_get_break(), (uint32_t)s, (uint32_t)i * BLK_W / (uint32_t)w);
        wave_draw_col(x + i, cy, scale, (uint32_t)((float)wave_px[wi] * h), (uint32_t)((float)wave_lo[wi] * h),
                      (uint32_t)((float)wave_mid[wi] * h), (uint32_t)((float)wave_hi[wi] * h), 24u, mode);
    }
}

static void fx_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t dy, raw = pv_raw;
    cy = pv_y(cy), r = fx_r(r);          /* (round on the stretched picture too) */
    pv_raw = 1;
    for (dy = -r; dy <= r; dy++) {
        int32_t w = r;
        while (w * w > r * r - dy * dy)
            w--;
        cv_rect(cx - w, cy + dy, 2 * w + 1, 1, c);
    }
    pv_raw = raw;
}

/* a slice's shape (blk_px) stretched over w columns from x, h times as tall, in colour c */
static void fx_slice(int32_t s, int32_t x, int32_t w, float h, uint16_t c)
{
    /* HOME gives a held roller the full content height (148 rows); this scale makes its wave twice as tall as before. */
    fx_slice_at(s, x, w, FX_MID, ui.page == PG_HOME ? 34 : 28, h, c == C_DIM || c == C_LINE);
}

/* one echo's waveform, tinted to its ping-pong side and dimmed with its feedback */
static void fx_echo_slice(int32_t s, int32_t x, int32_t w, int32_t cy, int32_t scale, float h, uint16_t c)
{
    int32_t i;
    int32_t raw = pv_raw;
    if (s < 0 || s >= (int32_t)blk_n || w < 1)
        return;
    if (pv_num != 256 && !pv_raw)
        scale = (scale * pv_num + 128) / 256;
    cy = pv_y(cy);
    pv_raw = 1;
    for (i = 0; i < w; i++) {
        uint32_t wi = blk_wave_x(brk_get_break(), (uint32_t)s, (uint32_t)i * BLK_W / (uint32_t)w);
        uint32_t peak = (uint32_t)((float)wave_px[wi] * h);
        uint32_t low = (uint32_t)((float)wave_lo[wi] * h);
        uint32_t mid = (uint32_t)((float)wave_mid[wi] * h);
        uint32_t high = (uint32_t)((float)wave_hi[wi] * h);
        int32_t p;
        if (low > peak) peak = low;
        if (mid > peak) peak = mid;
        if (high > peak) peak = high;
        p = (int32_t)(peak * (uint32_t)scale / 24u);
        if (p < 1 && peak) p = 1;
        cv_rect(x + i, cy, 1, 1, C_LINE);
        if (p > 0)
            cv_rect(x + i, cy - p, 1, 2 * p + 1, c);
    }
    pv_raw = raw;
}

/* SCRATCH: the record from above. The break's waveform goes round it once (its spokes), turning as the record does,
 * the part under the needle lit; the amber label with its cue line on bar 1; the tonearm; the speed and the way
 * round; the fader, flicked shut on a cut */
static void draw_scratch(const brk_status_t *st, uint32_t held)
{
    const brk_break_t *b = brk_get_break();
    const int32_t cx = 76, cy = FX_MID + 2, R = 37;
    float rot = b && b->len ? -st->pos / (float)b->len : 0.0f, sp = st->scr ? st->scr_speed : 1.0f;
    int32_t j;
    char t[16];
    fx_disc(cx, cy, R, C_BLOCK);        /* the record */
    for (j = 0; j < 96; j++) {           /* the grooves: the break round it, a spoke a 96th */
        float a = (float)j / 96.0f + rot, d = a - (float)(int32_t)a;   /* (the needle at the record's right: 0) */
        fx_spoke(cx, cy, a, 18, 20 + (int32_t)wave_px[(uint32_t)j * 240u / 96u] * 16 / 24,
                 d < 0.03f || d > 0.97f ? C_WHITE : C_HI);
    }
    fx_disc(cx, cy, 13, C_HI);          /* the label */
    fx_spoke(cx, cy, rot, 4, 12, C_BLACK);   /* the cue line: bar 1, and the spindle */
    {                                    /* (these at the record's own size, in screen rows) */
        int32_t Rs = fx_r(R), cs = pv_y(cy), ty = pv_y(24);
        pv_raw = 1;
        cv_rect(cx - 1, cs - 1, 3, 3, C_BLACK);
        fx_ring(146, ty, 5, C_GRAY);     /* the tonearm, to the needle at the record's right */
        fx_line(146, ty, cx + Rs + 6, cs - 6, C_GRAY);
        cv_rect(cx + Rs - 2, cs - 3, 6, 4, C_WHITE);
    }
    pv_raw = 0;
    t[0] = 0;                            /* the speed, the way round */
    text_cat(t, sp < -0.01f ? "< " : sp > 0.01f ? "> " : "  ");
    times_text(sp < 0.0f ? -sp : sp, t + 2);
    cv_text(234 - text_w(&FONT_B, t), 24, &FONT_B, t, sp < -0.01f ? C_HI : C_WHITE);
    cv_text(234 - text_w(&FONT_XS, st->scr == 1u ? "ALGORITHM" : "LET GO"), 52, &FONT_XS,
            st->scr == 1u ? "ALGORITHM" : "LET GO", C_GRAY);
    cv_rect(170, 86, 64, 2, C_LINE);     /* the fader: open, or shut on a cut */
    cv_rect(st->scr_cut ? 170 : 222, 80, 12, 14, st->scr_cut ? C_WHITE : C_HI);
    if (st->scr_cut)
        cv_text(190, 70, &FONT_XS, "CUT", C_HI);
    (void)held;
}

/* DOUBLE (HALF SPEED's MODE): the loop folded R times into the width, the playhead at the loop's own pace, so the
 * break under it races by R times as fast; what it has played this pass lit */
static void draw_double(const brk_status_t *st, uint32_t held)
{
    const brk_padset_t *p = &set.pads;
    char t[24];
    int32_t i;
    const brk_break_t *b = brk_get_break();
    uint32_t r = st->dbl ? st->dbl : 2u + p->dbl_rate % BRK_DBL_RATES, n = b ? b->bars * 16u : 16u;
    float f = st->step < 0 ? 0.0f : ((float)((uint32_t)st->step % n) + st->phase) / (float)n;
    int32_t px = (int32_t)(f * 240.0f);
    for (i = 0; i < 240; i++) {
        uint32_t q = (uint32_t)i * r % 240u;
        wave_draw_col(i, FX_MID + 4, 26, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q], 24u,
                      i <= px ? WV_LIT : WV_DIM);
    }
    for (i = 1; i < (int32_t)r; i++)     /* the folds */
        cv_rect(i * 240 / (int32_t)r, 26, 1, 66, C_GRAY);
    for (i = 0; i < 3; i++)          /* speed lines behind the playhead */
        cv_rect(px - 10 - i * 14 - (int32_t)(held / 30u % 14u), 26 + i * 4, 9, 2, C_WHITE);
    cv_rect(px, 22, 2, 74, C_WHITE);
    t[0] = 'x';
    int_text((int32_t)r, t + 1);
    cv_text(234 - text_w(&FONT_B, t), 0, &FONT_B, t, C_WHITE);
    cv_text(234 - text_w(&FONT_B, t) - 6 - text_w(&FONT_XS, DBL_MODE_NAME[p->dbl_mode % BRK_DBL_MODES]), 6,
            &FONT_XS, DBL_MODE_NAME[p->dbl_mode % BRK_DBL_MODES], C_GRAY);
}

/* GLITCH: the bar's parts side by side, each its own piece of the break drawn as its treatment does it (a stutter
 * its first bit repeated, a crush in blocks, a bend leaning, a reverse mirrored), its tag on top; the part playing
 * lit and its progress; the grid and the length */
static void draw_glitch(const brk_status_t *st)
{
    uint32_t w = glt_word(), np = brk_glitch_parts(w), i, c;
    uint32_t per_bar = set.glt_bars ? np / 2u : np;   /* (two bars: the bar's waveform twice) */
    int32_t cw = 240 / (int32_t)np;
    char t[24];
    for (i = 0; i < np; i++) {
        uint32_t kind = brk_glitch_kind(w, i), span = 240u / per_bar, q0 = (i % per_bar) * span;
        int32_t x0 = (int32_t)i * cw, on = st->glt && st->glt_part == i;
        cv_rect(x0, 22, cw - 1, 4, on ? C_WHITE : kind ? C_HI : C_LINE);
        if (on)
            cv_rect(x0, 28, cw - 1, 66, C_BLOCK);
        for (c = 0; c + 1u < (uint32_t)cw; c++) {
            uint32_t f = c * span / (uint32_t)(cw - 1), q = q0 + f, pk;
            if (kind == GK_STUTTER || kind == GK_STUTTER2) /* the first bit, again and again */
                q = q0 + f % (span / (kind == GK_STUTTER ? 4u : 8u) + 1u);
            else if (kind == GK_REVERSE)
                q = q0 + span - 1u - f;
            else if (kind == GK_CRUSH)       /* in blocks */
                q = q0 + f / 4u * 4u;
            q %= 240u;
            pk = wave_px[q];
            if (kind == GK_CRUSH)
                pk = pk / 6u * 6u;
            else if (kind == GK_BEND_DOWN)   /* leaning: falling away, or rising */
                pk = pk * (uint32_t)(cw - (int32_t)c) / (uint32_t)cw;
            else if (kind == GK_BEND_UP)
                pk = pk * (uint32_t)(cw / 2 + (int32_t)c) / (uint32_t)cw;
            wave_draw_col(x0 + (int32_t)c, FX_MID + 4, 26, pk, kind == GK_CRUSH ? pk : wave_lo[q],
                          kind == GK_CRUSH ? 0u : wave_mid[q], kind == GK_CRUSH ? 0u : wave_hi[q], 24u,
                          on ? WV_LIT : kind ? WV_DIM : WV_GRAY);
        }
        if (cw >= 24 && kind)
            cv_text(x0 + 2, 30, &FONT_XS, GLT_KIND_TAG[kind], on ? C_WHITE : C_GRAY);
        if (on)
            cv_rect(x0 + (int32_t)(st->glt_phase * (float)(cw - 2)), 28, 2, 66, C_WHITE);
    }
    t[0] = 0;                            /* the grid and the length; waiting, when it begins */
    text_cat(t, st->glt ? GLT_GRID_NAME[set.glt_grid % BRK_GLT_GRIDS] : "NEXT PART");
    if (st->glt)
        text_cat(t, set.glt_bars ? "  2 BARS" : "  1 BAR");
    cv_text(234 - text_w(&FONT_XS, t), 2, &FONT_XS, t, st->glt ? C_GRAY : C_HI);
}


/* ------------------------------------------------------------ RANDOM's three --- */
/* the rolls seen (the screen's own record, from the status): the last 16, newest at rnd_h[rnd_hn % 16] */
typedef struct {
    uint32_t at;                         /* the step's count (brk_status_t.steps) */
    int8_t grid, slice, pitch;
    uint8_t twist;
} rnd_roll_t;
static rnd_roll_t rnd_h[16];
static uint32_t rnd_hn;
static int32_t rnd_from = -1, rnd_cur = -1;   /* the wheel: the slice the last step ended on, and this step's */
static uint32_t rnd_step_seen;

static void rnd_track(const brk_status_t *st)
{
    if (st->rnd_at && (!rnd_hn || rnd_h[(rnd_hn - 1u) % 16u].at != st->rnd_at)) {
        rnd_roll_t *r = &rnd_h[rnd_hn++ % 16u];
        r->at = st->rnd_at;
        r->grid = st->rnd_grid;
        r->slice = st->rnd_slice;
        r->pitch = st->rnd_pitch;
        r->twist = st->rnd_twist;
    }
    if (st->steps != rnd_step_seen) {    /* a new step: the wheel's ball starts from where it was */
        rnd_step_seen = st->steps;
        rnd_from = rnd_cur;
        rnd_cur = st->slice;
    }
}
static int rnd_rolled(const brk_status_t *st) { return st->steps && st->rnd_at == st->steps; }

static void sign_text(int32_t p, char *t)   /* "+5", "-3" after what t holds */
{
    while (*t)
        t++;
    t[0] = p < 0 ? '-' : '+';
    int_text(p < 0 ? -p : p, t + 1);
}

/* SHUFFLE: the roulette. The slices round a wheel as spokes (the break's shape, like SCRATCH's record), turning
 * slowly; on a roll the ball spins once round from the last pocket and slows into the new one; the slice it landed
 * on big at the right, raised or lowered by its pitch */
static void draw_rnd_wheel(const brk_status_t *st)
{
    const int32_t cx = 60, cy = 57, R = 33;
    int32_t n = blk_n ? (int32_t)blk_n : 16, s = st->slice >= 0 ? st->slice : 0, j, rolled = rnd_rolled(st);
    float rot = -((float)st->steps + st->phase) / 64.0f, e, pa, pb, a, rr;
    char t[16];
    fx_ring(cx, cy, R + 3, C_LINE);
    for (j = 0; j < 96; j++) {           /* the spokes: the break round the wheel */
        int32_t sl = j * n / 96;
        fx_spoke(cx, cy, (float)j / 96.0f + rot, 15, 18 + (int32_t)wave_px[(uint32_t)j * 240u / 96u] * 13 / 24,
                 sl == s ? (rolled && st->phase < 0.35f ? C_WHITE : C_HI)
                 : sl == st->rnd_grid && rolled ? C_GRAY : (sl & 1) ? C_DIM : C_LINE);
    }
    e = st->phase / 0.45f;               /* the ball: eased in over the step's first half */
    e = e > 1.0f ? 1.0f : e;
    e = 1.0f - (1.0f - e) * (1.0f - e) * (1.0f - e);
    pa = (float)(rnd_from >= 0 ? rnd_from : s) + 0.5f;
    pb = (float)s + 0.5f + (rolled ? (float)n : 0.0f);
    while (pb < pa)
        pb += (float)n;
    rr = (float)fx_r(R + 6) - 4.0f * e;
    a = (pa + (pb - pa) * e) / (float)n + rot;
    {
        int32_t cs = pv_y(cy);           /* (the ball in screen rows: on the wheel's own circle) */
        pv_raw = 1;
        fx_disc(cx + (int32_t)(rr * brk_sin_turns(a + 0.25f)), cs + (int32_t)(rr * brk_sin_turns(a)), 3, C_WHITE);
        pv_raw = 0;
    }
    fx_disc(cx, cy, 11, rolled ? C_HI : C_LINE);   /* the hub: the slice's number */
    int_text(s + 1, t);
    cv_text(cx - text_w(&FONT_B, t) / 2, cy - 8, &FONT_B, t, rolled ? C_BLACK : C_GRAY);
    fx_slice_at(s, 112, 122, 62 - (rolled ? st->rnd_pitch * 3 / 2 : 0), 26, 1.0f, rolled ? WV_LIT : WV_DIM);
    if (rolled && st->rnd_pitch) {
        t[0] = 0;
        sign_text(st->rnd_pitch, t);
        text_cat(t, "ST");
        cv_text(234 - text_w(&FONT_B, t), 16, &FONT_B, t, C_WHITE);
    }
}

/* DRIFT: the jumps. The slices along the bottom, the grid's playhead where the loop would be; each roll an arc from
 * there to the slice it played, as high as it is far, the last few fading behind; its pitch at the arc's end */
static void draw_rnd_arcs(const brk_status_t *st)
{
    int32_t n = blk_n ? (int32_t)blk_n : 16, w = 240 / n, x0 = (240 - w * n) / 2, s = st->slice, i, rolled = rnd_rolled(st);
    int32_t g = rolled ? st->rnd_grid : s;
    char t[16];
    for (i = 0; i < n; i++) {            /* the slices */
        int32_t x = x0 + i * w;
        cv_rect(x, 76, w - 1, 20, C_BLOCK);
        if (i == s)
            cv_rect(x, 94, w - 1, 2, C_HI);
        fx_slice_at(i, x, w - 1, 86, 9, 1.0f, i == s ? WV_LIT : WV_DIM);
    }
    for (i = 7; i >= 0; i--) {           /* the last eight jumps, oldest first */
        const rnd_roll_t *r;
        int32_t xa, xb, h, k, dots, age;
        uint16_t col;
        if ((uint32_t)i >= rnd_hn)
            continue;
        r = &rnd_h[(rnd_hn - 1u - (uint32_t)i) % 16u];
        age = (int32_t)(st->steps - r->at);
        if (age > 7 || r->grid == r->slice)
            continue;
        col = age == 0 ? C_WHITE : age < 3 ? C_HI : age < 5 ? C_AMB : C_LINE;
        {                                /* the shorter way round: off one edge and in at the other */
            int32_t dj = r->slice - r->grid;
            dj = dj > n / 2 ? dj - n : dj < -n / 2 ? dj + n : dj;
            xa = x0 + r->grid * w + w / 2;
            xb = xa + dj * w;
        }
        h = 8 + (xb > xa ? xb - xa : xa - xb) * 3 / 10;
        h = h > 50 ? 50 : h;
        dots = 48;
        for (k = 0; k <= dots; k++) {
            int32_t x = xa + (xb - xa) * k / dots, y = 73 - h * 4 * k * (dots - k) / (dots * dots);
            x = x < 0 ? x + n * w : x >= n * w ? x - n * w : x;
            cv_rect(x0 + (x - x0 < 0 ? 0 : x - x0), y, age == 0 ? 2 : 1, age == 0 ? 2 : 1, col);
        }
    }
    if (g >= 0)                          /* the grid's playhead */
        cv_rect(x0 + g * w + w / 2 - 1, 72, 3, 24, C_GRAY);
    t[0] = 0;
    if (rolled) {
        int32_t dj = st->rnd_slice - st->rnd_grid;   /* (the shorter way round) */
        dj = dj > n / 2 ? dj - n : dj < -n / 2 ? dj + n : dj;
        text_cat(t, "JUMP ");
        sign_text(dj, t);
    } else
        text_cat(t, "ON GRID");
    cv_text(234 - text_w(&FONT_B, t), 16, &FONT_B, t, rolled ? C_WHITE : C_GRAY);
}

/* TWIST: the slot machine. Three reels, the SLICE, its PITCH and the TWIST; on a roll they spin and stop one after
 * another, each lit as it lands; off a roll they show the loop's own slice, 0 and nothing */
static void draw_rnd_reels(const brk_status_t *st, uint32_t held)
{
    static const int16_t RX[3] = {4, 112, 178}, RW[3] = {104, 62, 58};
    static const char *const HEAD[3] = {"SLICE", "PITCH", "TWIST"};
    int32_t s = st->slice >= 0 ? st->slice : 0, r, rolled = rnd_rolled(st), top = 20, bot = 95;
    char t[16];
    for (r = 0; r < 3; r++) {
        int32_t x = RX[r], w = RW[r], j;
        float stop = 0.18f + 0.14f * (float)r;
        cv_rect(x, top, w, bot - top, C_BLOCK);
        if (rolled && st->phase < stop) {   /* spinning: what's on the reel streaming down, slowing */
            float e = st->phase / stop;
            int32_t sc = (int32_t)((1.0f - (1.0f - e) * (1.0f - e)) * 60.0f) + (int32_t)(held / 9u % 38u);
            for (j = 0; j < 3; j++) {    /* what's on the reel streaming by */
                int32_t y = top + (j * 38 + sc) % 76 - 4;
                if (y >= top && y < bot - 10)
                    cv_rect(x + 8, y, w - 16, 10, r ? C_LINE : C_DIM);
            }
            for (j = top; j < bot; j += 3)   /* the blur */
                cv_rect(x, j, w, 1, C_BLOCK);
        } else {
            uint16_t col = rolled && st->phase < stop + 0.25f ? C_WHITE : rolled ? C_HI : C_GRAY;
            t[0] = 0;
            if (r == 0) {
                fx_slice_at(s, x + 6, w - 14, 60, 20, 1.0f, rolled ? WV_LIT : WV_DIM);
                int_text(s + 1, t);
                cv_text(x + 5, top + 2, &FONT_B, t, col);
            } else {
                if (r == 1) {
                    int32_t p = rolled ? st->rnd_pitch : 0;
                    if (p)
                        sign_text(p, t);
                    else
                        text_cat(t, "0");
                } else
                    text_cat(t, RND_TWIST_TAG[rolled ? st->rnd_twist % BRK_RT : RT_NONE]);
                cv_text2(x + w / 2 - text2_w(&FONT_B, t) / 2, 42, &FONT_B, t, col);
            }
        }
        cv_rect(x, 57, 4, 2, C_HI);      /* the payline */
        cv_rect(x + w - 4, 57, 4, 2, C_HI);
        cv_text(x + w - 4 - text_w(&FONT_XS, HEAD[r]), bot - 15, &FONT_XS, HEAD[r], C_GRAY);
    }
}

/* the held pad's picture: what it does to the break, moving with it, and its settings */
static void draw_fx_band(int pad, const brk_status_t *st, uint32_t now, int32_t top)
{
    const brk_padset_t *p = &set.pads;
    const brk_fx_t *f = &set.fx;
    char t[24];
    int32_t i, s = st->slice >= 0 ? st->slice : 0;
    uint32_t held = now - ui.pad_since;
    cv_begin(240, pv_num == 256 ? FX_BAND : top < 100 ? 50u : 48u, C_BLACK);
    cv_oy = -top;                        /* (this band's rows of the picture) */
    t[0] = 0;
    text_cat(t, pad == PAD_TAPESTOP && scratching() ? "SCRATCH" : pad == PAD_HALF && doubling() ? "DOUBLE"
                : PAD_TITLE[pad]);
    if (pad <= PAD_ROLL32) {
        text_cat(t, " ");
        text_cat(t, BRK_ROLL_DIV_NAME[p->roll_div[pad] % BRK_ROLL_DIVS]);
    }
    cv_text(6, 0, &FONT_B, t, C_HI);
    if (pad == PAD_DUB) {
        const char *preset = BRK_DUB_PRESET_NAME[set.dub_preset[BRK_FX_SLOTS] % BRK_DUB_PRESETS];
        int32_t x = 42 + text_w(&FONT_T, preset);
        cv_text(42, 2, &FONT_T, preset, C_AMB);
        if (dub_is_edited(BRK_FX_SLOTS)) cv_text(x, 2, &FONT_T, "*", C_AMB);
    }
    if (pad == PAD_RANDOM)
        cv_text(12 + text_w(&FONT_B, t), 3, &FONT_XS, RND_MODE_NAME[set.rnd_mode % BRK_RND_MODES], C_GRAY);
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0: {                            /* ROLL: the caught slice again and again at its level, fading or
                                          * swelling, the hit lit */
        int32_t rs = st->roll_slice >= 0 ? st->roll_slice : s, cur = (int32_t)(st->roll_n % 8u);
        float g = (float)(p->roll_level ? p->roll_level : 100u) * 0.01f;
        for (i = 0; i < 8; i++) {
            fx_slice(rs, 4 + i * 29, 27, g, i == cur ? C_HI : C_DIM);
            g = p->roll_decay >= 0.0f ? g * (1.0f - p->roll_decay) : g + (1.0f - g) * -p->roll_decay;
            if (g < 0.02f)
                g = 0.02f;
        }
        int_text((int32_t)st->roll_n, t);
        text_cat(t, " HITS");
        cv_text(234 - text_w(&FONT_XS, t), 2, &FONT_XS, t, C_GRAY);
        break;
    }
    case PAD_REVERSE: {                  /* REVERSE: the break running backwards past a fixed playhead, chevrons */
        int32_t off = (int32_t)((float)held * 0.12f * p->rev_speed) % 240;
        for (i = 0; i < 240; i++) {
            uint32_t q = (uint32_t)(240 + off - i) % 240u;
            wave_draw_col(i, FX_MID, 28, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q],
                          24u, i < 120);
        }
        cv_rect(120, 20, 2, 76, C_WHITE);
        for (i = 0; i < 2; i++) {        /* two chevrons pointing left, sliding */
            int32_t cx = 40 + i * 22 - (int32_t)(held / 40u % 22u), r;
            for (r = 0; r < 9; r++)      /* ringed in the ground first: they stay readable on the bright wave */
                cv_rect(cx + r - 1, FX_MID - r - 2, 5, 4, C_BLACK), cv_rect(cx + r - 1, FX_MID + r - 1, 5, 4, C_BLACK);
            for (r = 0; r < 9; r++)
                cv_rect(cx + r, FX_MID - r - 1, 3, 2, C_WHITE), cv_rect(cx + r, FX_MID + r, 3, 2, C_WHITE);
        }
        break;
    }
    case PAD_GLITCH:                     /* GLITCH: the pattern's parts and what each does */
        draw_glitch(st);
        break;
    case PAD_HALF: {                     /* HALF SPEED: the break stretched, crawling */
        if (doubling()) {
            draw_double(st, held);
            break;
        }
        int32_t off = (int32_t)((float)held * 0.05f * p->half_speed);
        for (i = 0; i < 240; i++) {
            uint32_t q = (uint32_t)((i + off) / 2) % 240u;
            wave_draw_col(i, FX_MID, 28, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q],
                          24u, (i / 2) % 2u != 0u);
        }
        times_text(p->half_speed, t);
        cv_text(234 - text_w(&FONT_B, t), 0, &FONT_B, t, C_WHITE);
        break;
    }
    case PAD_TAPESTOP: {                 /* TAPE STOP: two reels slowing to a stop, the tape between them */
        int32_t k;
        if (scratching()) {
            draw_scratch(st, held);
            break;
        }
        for (k = 0; k < 2; k++) {
            int32_t cx = k ? 176 : 64, j;
            fx_ring(cx, FX_MID + 2, 30, C_GRAY);
            fx_ring(cx, FX_MID + 2, 6, C_HI);
            for (j = 0; j < 3; j++) {    /* the spokes, turning with the tape */
                fx_spoke(cx, FX_MID + 2, ui.reel + (float)j / 3.0f + (k ? 0.1f : 0.0f), 0, 27, C_HI);
            }
        }
        {
            int32_t ty = pv_y(FX_MID + 2) + fx_r(30);   /* the tape under the reels */
            pv_raw = 1;
            cv_rect(64, ty, 112, 2, C_GRAY);
            pv_raw = 0;
        }
        pct_text(st->tape, t);
        cv_text(120 - text_w(&FONT_XS, t) / 2, 22, &FONT_XS, t, C_WHITE);
        break;
    }
    case PAD_GATE: {                     /* GATE: the bar's gates, open part lit, the one playing bright */
        int32_t cells = 8 << (p->gate_div % BRK_GATE_DIVS), w = 236 / cells, curc;
        float pos = (float)(st->step < 0 ? 0 : st->step % 16) + st->phase;
        curc = (int32_t)(pos * (float)cells / 16.0f) % cells;
        for (i = 0; i < cells; i++) {
            int32_t open = (int32_t)((float)(w - 1) * p->gate_len);
            cv_rect(2 + i * w, 34, w - 1, 48, C_BLOCK);
            cv_rect(2 + i * w, 34, open < 1 ? 1 : open, 48, i == curc ? (st->gate > 0.5f ? C_WHITE : C_HI) : C_AMB);
        }
        break;
    }
    case PAD_RANDOM:                     /* RANDOM: by its MODE, the wheel, the jumps or the reels */
        rnd_track(st);
        if (set.rnd_mode % BRK_RND_MODES == RND_DRIFT)
            draw_rnd_arcs(st);
        else if (set.rnd_mode % BRK_RND_MODES == RND_TWIST)
            draw_rnd_reels(st, held);
        else
            draw_rnd_wheel(st);
        break;
    case PAD_FILTER: {                   /* FILTER: the response curve, its cutoff sliding to the target */
        float dj = brk_fx_dj_now(), xc = dj > 0.0f ? dj * 220.0f + 10.0f : (1.0f + dj) * 220.0f + 10.0f;
        float res = f->flt_res;
        for (i = 0; i < 240; i++) {
            float x = (float)i, d = dj > 0.0f ? xc - x : x - xc, y;
            y = d < 0.0f ? 1.0f : 1.0f / (1.0f + d * d * 0.004f);   /* past the cutoff: falls away */
            if (d > -12.0f && d < 12.0f)
                y += res * 0.8f * (1.0f - brk_absf(d) / 12.0f);     /* the resonance's bump */
            {
                int32_t h = (int32_t)(y * 34.0f);
                cv_rect(i, 92 - h, 1, h, i % 2 ? C_AMB : C_HI);
            }
        }
        cv_rect((int32_t)xc, 22, 2, 72, C_WHITE);
        dj_text(dj, t);
        cv_text(234 - text_w(&FONT_XS, t), 2, &FONT_XS, t, C_WHITE);
        break;
    }
    case PAD_DUB: {                      /* the pad's own stereo feedback instance */
        static const float SP[BRK_DLY_DIVS] = {1, 2, 3, 4, 6, 8, 4.0f / 3.0f, 8.0f / 3.0f};
        brk_dub_params_t dp;
        const brk_dub_params_t *d = dub_at(BRK_FX_SLOTS, &dp);
        float tempo = (float)set.tempo_x10 * 0.1f, step_ms = 60000.0f / (tempo * 4.0f);
        float cap = brk_fx_dub_capped_ms(BRK_DUB_PAD);
        float per = cap > 0.0f ? cap : step_ms * SP[d->division % BRK_DLY_DIVS];
        float ph = per > 1.0f ? (float)(held % (uint32_t)per) / per : 0.0f;
        float fb = brk_clampf(d->feedback, 0.0f, 0.98f), width = d->width;
        float motion = brk_sin_turns(ph + (float)held * (0.0001f + d->mod_rate * 0.0006f)) * d->mod_depth;
        float level = brk_clampf(brk_fx_dub_level(BRK_DUB_PAD), 0.0f, 1.0f);
        int32_t pulse = 2 + (int32_t)(5.0f * (0.5f + 0.5f * brk_sin_turns(ph + motion * 0.12f)));
        int32_t cy = pv_num == 256 ? 48 : 53; /* center of the compact strip; centered after full-screen stretching */
        int32_t radius = 12 + pulse, ring_mid, ring_outer;
        uint32_t echoes = 5u;
        ring_mid = radius + (pv_num == 256 ? 6 : 10);
        ring_outer = radius + (pv_num == 256 ? 12 : 20);
        if (!brk_fx_dub_available(BRK_DUB_PAD)) {
            cv_text(5, 24, &FONT_XS, "DUB MEMORY UNAVAILABLE", th_warn);
            break;
        }
        cv_text(5, 24, &FONT_XS, d->freeze ? "FREEZE" : "FEEDBACK", d->freeze ? C_WHITE : C_AMB);
        pct_text(fb, t);
        cv_text(234 - text_w(&FONT_XS, t), 24, &FONT_XS, t, C_WHITE);
        if (cap > 0.0f) {                /* its time longer than its share of the line: the time it plays */
            t[0] = 0;
            text_cat(t, "TIME ");
            int_text((int32_t)(cap + 0.5f), t + 5);
            text_cat(t, "MS");
            cv_text(120 - text_w(&FONT_XS, t) / 2, 24, &FONT_XS, t, th_warn);
        }
        fx_ring(120, cy, radius, d->freeze ? C_WHITE : C_AMB);
        fx_ring(120, cy, ring_mid, rgb_mix(C_AMB, C_BLACK, 72u));
        fx_ring(120, cy, ring_outer, rgb_mix(C_ICE, C_BLACK, 96u));
        fx_disc(120, cy, 7, d->freeze ? C_WHITE : C_AMB);
        cv_rect(119, cy - 12, 2, 24, C_WHITE);
        for (i = 0; i < (int32_t)echoes; i++) {
            float decay = 1.0f, brightness;
            int32_t side = i & 1 ? -1 : 1;
            int32_t x = 120 + side * (18 + i * 7) + (int32_t)(motion * width * 10.0f);
            int32_t y = cy + (i & 1 ? -1 : 1) * (6 + (int32_t)(ph * 4.0f));
            uint16_t col = i & 1 ? C_ICE : C_AMB;
            int32_t j;
            for (j = 0; j < i; j++) decay *= fb;
            brightness = decay * brk_clampf(d->tone + (1.0f - d->tone) * (1.0f - (float)i / (float)echoes), 0.0f, 1.0f);
            col = rgb_mix(C_BLACK, col, (uint32_t)(brightness * 220.0f));
            fx_spoke(120, cy, (float)i / (float)echoes + ph * 0.08f, radius - 3, radius + 5, col);
            fx_echo_slice(s, x - 8, 16, y, 16, brightness, col);
        }
        cv_rect(5, 90, 230, 3, C_BLOCK);
        cv_rect(5, 90, (int32_t)(230.0f * level), 3, d->freeze ? C_WHITE : C_AMB);
        cv_text(5, 72, &FONT_XS, "PING", C_AMB);
        cv_text(198, 72, &FONT_XS, d->freeze ? "HELD" : "PONG", C_ICE);
        break;
    }
    default: break;
    }
    cv_oy = 0;
    cv_blit(0, (uint32_t)((pv_num == 256 ? FX_Y : 44) + top));
}

/* (drawn in bands: the canvas is 60 rows; under the waveform two of FX_BAND, the whole area 50, 50 and 48) */
static int key_full(void);              /* (mixer.c: no waveform on the screen) */
static void draw_fx(int pad, const brk_status_t *st, uint32_t now)
{
    int32_t full = key_full() || pad == PAD_DUB, k; /* DUB takes the full view, including over the waveform */
    pv_num = full ? (148 - PV_TOP) * 256 / (96 - PV_TOP) : 256;   /* (Q8: 431, 128 rows for 76) */
    pv_rs = full ? 358 : 256;            /* (the round things 1.4 times: the wheel keeps clear of its slice) */
    for (k = 0; k < (full ? 3 : 2); k++)
        draw_fx_band(pad, st, now, full ? k * 50 : k * FX_BAND);
    pv_num = pv_rs = 256;
}
#undef cv_rect
#undef cv_text
#undef cv_text2
#undef wave_draw_col
