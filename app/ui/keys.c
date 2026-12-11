/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the white keys: each key's loop and slice effect (K1-K4 while held), and the held key's view. (Part of
 * app.c's unity: included there in order.) */

/* ------------------------------------------------- the white keys' own loops --- */
static const char *const KEY_KNOB[4] = {"LENGTH", "PITCH", "START", "MODE"};
static const char *const SLX_KNOB[4] = {"EFFECT", "AMOUNT", "TONE", "LEVEL"};
static const char *const SLX_TAG[BRK_SLX] = {"", "LP", "HP", "CR", "DR", "RM", "EC", "VB"};

/* a key's other layer (a key held, FX): its slice's own effect, amount, tone (the filters' resonance, RING's mix)
 * and level */
static void slx_knob_value(int key, int k, char *t)
{
    const brk_slicefx_t *f = &set.slx[key & 15];
    t[0] = 0;
    if (k == 0)
        text_cat(t, BRK_SLX_NAME[f->type < BRK_SLX ? f->type : 0]);
    else if (k == 1)
        pct_text(f->type == SLX_OFF ? 0.0f : (float)f->amount * 0.01f, t);
    else if (k == 2) {
        if (f->type == SLX_LOPASS || f->type == SLX_HIPASS || f->type == SLX_RING)
            pct_text((float)f->tone * 0.01f, t);
        else
            text_cat(t, "-");
    } else
        pct_text((float)f->level * 0.01f, t);
}

static void slx_knob_turn(int key, int k, int32_t d)
{
    brk_slicefx_t *f = &set.slx[key & 15];
    char t[16];
    if (k == 0)
        f->type = (uint8_t)clamp((int32_t)f->type + (d > 0 ? 1 : -1), 0, BRK_SLX - 1);
    else if (k == 1)
        f->amount = (uint8_t)clamp((int32_t)f->amount + d * 2, 0, 100);
    else if (k == 2)
        f->tone = (uint8_t)clamp((int32_t)f->tone + d * 2, 0, 100);
    else if (k == 3)
        f->level = (uint8_t)clamp((int32_t)f->level + d * 2, 0, 100);
    else
        return;
    ui.key_turned = 1u;
    slx_knob_value(key, k, t);
    app_say(SLX_KNOB[k], t);
    changed();
}
#define KEY_SHOW_MS 160u                 /* a key held this long (or a knob turned) takes the strip: taps don't */

/* the key K1-K4 tune: the white key held, unless a pad was pressed after it */
static int key_tuned(void)
{
    if (ui.key_focus < 0 || !slices_page())
        return -1;
    return ui.pad_focus >= 0 && ui.pad_since > ui.key_since ? -1 : ui.key_focus;
}

static float key_sps(const brk_break_t *b)   /* 16ths in a slice of this break */
{
    return b && b->nslices ? (float)(b->bars * BRK_STEPS_PER_BAR) / (float)b->nslices : 1.0f;
}

/* a length in 16ths as music: 0.5 -> "1/32", 2 -> "1/8", 16 -> "1 BAR", 24 -> "1.5 BAR" */
static void sixteenths_text(float steps, char *t)
{
    static const uint32_t DEN[7] = {2u, 4u, 8u, 16u, 32u, 64u, 128u};
    uint32_t i;
    t[0] = 0;
    if (steps >= 16.0f) {
        tenths_text((int32_t)(steps / 16.0f * 10.0f + 0.5f), t);
        if (t[1] == '.' && t[2] == '0')
            t[1] = 0;                    /* "1.0" -> "1" */
        else if (t[2] == '.' && t[3] == '0')
            t[2] = 0;
        text_cat(t, " BAR");
        return;
    }
    for (i = 0; i < 7u; i++) {           /* the smallest denominator it is a whole number of */
        float n = steps * (float)DEN[i] / 16.0f;
        if (n - (float)(int32_t)(n + 0.001f) < 0.01f && n >= 0.99f) {
            char d[8];
            int_text((int32_t)(n + 0.5f), t);
            text_cat(t, "/");
            int_text((int32_t)DEN[i], d);
            text_cat(t, d);
            return;
        }
    }
    text_cat(t, "1/128");
}

static void key_knob_value(int key, int k, char *t)
{
    const brk_keyset_t *ks = &set.keys[key & 15];
    t[0] = 0;
    if (k == 0)
        sixteenths_text(BRK_KEY_SLICES[ks->len % BRK_KEY_LENS] * key_sps(brk_get_break()), t);
    else if (k == 1) {
        t[0] = ks->pitch > 0 ? '+' : 0;
        t[1] = 0;
        int_text(ks->pitch, t + (ks->pitch > 0));
        text_cat(t, " ST");
    } else if (k == 2)
        pct_text((float)ks->start / 16.0f, t);
    else
        text_cat(t, BRK_KEY_MODE_NAME[ks->mode % BRK_KEY_MODES]);
}

static void key_knob_turn(int key, int k, int32_t d)
{
    brk_keyset_t *ks = &set.keys[key & 15];
    char t[16], n[16];
    if (ui.key_layer) {                  /* the slice's effect layer */
        slx_knob_turn(key, k, d);
        return;
    }
    if (k == 0) {                        /* LENGTH: shortest to longest (3/16 after 1/8, 3/8 after 1/4) */
        int32_t o = 0;
        while (o < (int32_t)BRK_KEY_LENS - 1 && BRK_KEY_ORDER[o] != ks->len)
            o++;
        ks->len = BRK_KEY_ORDER[clamp(o + d, 0, BRK_KEY_LENS - 1)];
    }
    else if (k == 1)
        ks->pitch = (int8_t)clamp((int32_t)ks->pitch + d, -12, 12);
    else if (k == 2)
        ks->start = (uint8_t)clamp((int32_t)ks->start + d, 0, 15);
    else if (k == 3)
        ks->mode = (uint8_t)clamp((int32_t)ks->mode + d, 0, BRK_KEY_MODES - 1);
    else
        return;
    ui.key_turned = 1u;
    key_knob_value(key, k, t);
    n[0] = 0;
    text_cat(n, KEY_KNOB[k]);
    app_say(n, t);
    changed();
}

static int key_custom(int key)           /* the key has settings of its own (a dot on its block) */
{
    const brk_keyset_t *ks = &set.keys[key & 15];
    return ks->len != 3u || ks->pitch || ks->start || ks->mode != KEY_LOOP;
}

/* the held key's view: its loop window zoomed to the strip's width, the part this repeat has played lit, the
 * playhead, the slice lines inside it, and a counter of repeats along the bottom */
#define KW_X 4
#define KW_N 232                         /* columns of waveform */
static uint8_t key_px[KW_N] PLAT_POOL, key_lo[KW_N] PLAT_POOL, key_mid[KW_N] PLAT_POOL, key_hi[KW_N] PLAT_POOL;   /* cached peak and bands (pool) */
static uint32_t key_px_sig, key_max = 1u;   /* (key_max: the window's loudest column: the view fills the height) */

static void key_window(const brk_break_t *b, int key, float *lo, float *w)   /* (as the engine's key_begin) */
{
    const brk_keyset_t *ks = &set.keys[key & 15];
    uint32_t s = (uint32_t)key < b->nslices ? (uint32_t)key : 0u;
    *lo = (float)b->slice[s] + (float)(ks->start & 15u) / 16.0f * (float)(b->slice[s + 1] - b->slice[s]);
    *w = BRK_KEY_SLICES[ks->len % BRK_KEY_LENS] * key_sps(b) * (float)b->len / (float)(b->bars * BRK_STEPS_PER_BAR);
    if (*w < 32.0f)
        *w = 32.0f;
}

static int key_full(void);              /* (mixer.c: no waveform on the screen) */
static uint8_t kv_duo;                   /* the cache holds the split view's two windows (key_px A's, key_lo B's) */
/* the view's rows: under the waveform 96 from FX_Y; with no waveform on the screen the whole area, 148 from 44 */
static int32_t kv_y = FX_Y, kv_h = 96;
static void draw_key_band(int key, const brk_status_t *st, uint32_t now, int32_t top)
{
    int32_t kv_cy = kv_h == 96 ? FX_MID - 4 : 22 + (kv_h - 34) / 2, kv_sc = kv_h == 96 ? 30 : (kv_h - 34) / 2 - 2,
            kv_b = kv_h - 10;                /* (its centre line, its height a side, the bottom row) */
    const brk_break_t *b = brk_get_break();
    const brk_keyset_t *ks = &set.keys[key & 15];
    char t[24], v[16];
    float lo, w, ph;
    uint32_t c, sig, len;
    int32_t px = -1, x, live;
    (void)now;
    cv_begin(240, kv_h == 96 ? FX_BAND : 50u, C_BLACK);
    cv_oy = -top;                        /* (this band's rows of the picture) */
    if (!b || !b->len || !b->pcm) {
        cv_oy = 0;
        cv_blit(0, (uint32_t)(kv_y + top));
        return;
    }
    len = b->len;
    key_window(b, key, &lo, &w);
    sig = (uint32_t)lo ^ (uint32_t)w << 9 ^ len << 3 ^ (uint32_t)key << 27 ^ (uint32_t)set.brk << 16 ^ b->rate;
    if (sig != key_px_sig || kv_duo) {   /* the window's shape: the peak of each column (wrapping round the end) */
        key_px_sig = sig;
        kv_duo = 0u;                     /* (the split view had the cache) */
        {
            float lp_lo = 0.0f, lp_hi = 0.0f;
            float rate = b->rate ? (float)b->rate : 44100.0f;
            float al = 6.2831853f * 180.0f / rate, ah = 6.2831853f * 2500.0f / rate;
            if (al > 0.25f) al = 0.25f;
            if (ah > 0.80f) ah = 0.80f;
            if (al < 0.005f) al = 0.005f;
            if (ah < al) ah = al;
            for (c = 0; c < KW_N; c++) {
                uint32_t i0 = (uint32_t)(lo + w * (float)c / (float)KW_N);
                uint32_t i1 = (uint32_t)(lo + w * (float)(c + 1u) / (float)KW_N);
                uint32_t i, stp = (i1 - i0) / 24u + 1u, pk = 0u;
                float pl = 0.0f, pm = 0.0f, ph = 0.0f;
                for (i = i0; i <= i1; i += stp) {
                    float v = (float)b->pcm[i % len], l, m, h;
                    uint32_t av = (uint32_t)(v < 0.0f ? -v : v);
                    if (av > pk) pk = av;
                    lp_lo += al * (v - lp_lo);
                    lp_hi += ah * (v - lp_hi);
                    l = lp_lo; m = lp_hi - lp_lo; h = v - lp_hi;
                    if ((l < 0.0f ? -l : l) > pl) pl = l < 0.0f ? -l : l;
                    if ((m < 0.0f ? -m : m) > pm) pm = m < 0.0f ? -m : m;
                    if ((h < 0.0f ? -h : h) > ph) ph = h < 0.0f ? -h : h;
                }
                key_px[c] = (uint8_t)(pk > 32767u ? 255u : pk * 255u / 32768u);
                key_lo[c] = (uint8_t)((uint32_t)pl > 32767u ? 255u : (uint32_t)pl * 255u / 32768u);
                key_mid[c] = (uint8_t)((uint32_t)pm > 32767u ? 255u : (uint32_t)pm * 255u / 32768u);
                key_hi[c] = (uint8_t)((uint32_t)ph > 32767u ? 255u : (uint32_t)ph * 255u / 32768u);
            }
            for (key_max = 1u, c = 0; c < KW_N; c++)
                if (key_px[c] > key_max)
                    key_max = key_px[c];
        }
    }
    live = st->key == key;
    ph = live ? st->key_phase : 0.0f;
    if (live) {                          /* the playhead, while it is inside the window */
        float rel = st->pos - lo;
        if (rel < 0.0f)
            rel += (float)len;
        if (rel >= 0.0f && rel < w)
            px = (int32_t)(rel / w * (float)KW_N);
    }
    /* the title: KEY 5, its length and mode; on the right its pitch */
    t[0] = 0;
    text_cat(t, "KEY ");
    int_text(key + 1, v);
    text_cat(t, v);
    text_cat(t, " ");
    if (ui.key_layer) {                  /* the effect layer: the slice's effect */
        const brk_slicefx_t *sf = &set.slx[key & 15];
        text_cat(t, "FX");
        x = cv_text(6, 0, &FONT_B, t, C_HI);
        t[0] = 0;
        text_cat(t, BRK_SLX_NAME[sf->type < BRK_SLX ? sf->type : 0]);
        if (sf->level < 100u) {
            text_cat(t, "  LEVEL ");
            pct_text((float)sf->level * 0.01f, v);
            text_cat(t, v);
        }
        cv_text(x + 8, 4, &FONT_XS, t, sf->type ? C_AMB : C_GRAY);
    } else {
        sixteenths_text(BRK_KEY_SLICES[ks->len % BRK_KEY_LENS] * key_sps(b), v);
        text_cat(t, v);
        x = cv_text(6, 0, &FONT_B, t, C_HI);
        cv_text(x + 8, 4, &FONT_XS, BRK_KEY_MODE_NAME[ks->mode % BRK_KEY_MODES], C_GRAY);
    }
    if (ks->pitch) {
        key_knob_value(key, 1, v);
        cv_text(234 - text_w(&FONT_T, v), 2, &FONT_T, v, C_AMB);
    }
    /* the window: played this repeat lit (from the right when backwards), the rest grey */
    for (c = 0; c < KW_N; c++) {
        int lit = live && (st->key_rev ? (int32_t)c >= px : (int32_t)c <= px) && px >= 0;
        uint32_t m = key_max;        /* the full height, its loudest at the edge, eased up (1 - (1 - v)^2): the quiet
                                      * parts read too */
#define KEY_EASE(v) ((uint32_t)(v) > m ? m : (uint32_t)(v) * (2u * m - ((uint32_t)(v) > m ? m : (uint32_t)(v))) / m)
        wave_draw_col(KW_X + (int32_t)c, kv_cy, kv_sc, KEY_EASE(key_px[c]), KEY_EASE(key_lo[c]),
                      KEY_EASE(key_mid[c]), KEY_EASE(key_hi[c]), m, lit ? WV_LIT : WV_GRAY);   /* (not yet played: grey) */
#undef KEY_EASE
    }
    for (c = 1; c <= b->nslices; c++) {  /* the slice lines inside the window */
        float rel = (float)b->slice[c % b->nslices] - lo;
        if (rel <= 0.0f)
            rel += (float)len;
        if (rel > 0.0f && rel < w)
            cv_rect(KW_X + (int32_t)(rel / w * (float)KW_N), 22, 1, 5, C_GRAY);
    }
    if (px >= 0)
        cv_rect(KW_X + px, 20, 2, kv_b - 16, C_WHITE);
    /* the bottom: this repeat's progress, then a dot for each repeat (sixteen, then round again) */
    cv_rect(KW_X, kv_b + 2, (int32_t)(ph * 120.0f), 3, live ? C_HI : C_LINE);
    cv_rect(KW_X + (int32_t)(ph * 120.0f), kv_b + 2, 120 - (int32_t)(ph * 120.0f), 3, C_BLOCK);
    for (c = 0; c < 16u; c++) {
        int on = live && c <= (uint32_t)(st->key_n % 16u);
        cv_rect(132 + (int32_t)c * 7, kv_b, 5, 6, on ? (c == st->key_n % 16u ? C_WHITE : C_AMB) : C_BLOCK);
    }
    cv_oy = 0;
    cv_blit(0, (uint32_t)(kv_y + top));
}

/* the split view (PRD S-041, its look picked 7 Dec 2026: "Glitch"): a slice of each of the split's breaks sounding at once
 * (a key of A and the layer's of B, either way round, held, latched, from MIDI or a pattern; or the pattern's slice under
 * the layer's), on any page whose white keys are the slices: the key's view torn on a diagonal on the black ground, A's
 * loop top left in the brand amber, B's bottom right in the brand orange, each its waveform's bars lit as far as it has
 * played (the rest its colour dimmed: no grey), its playhead; the seam an amber, white and orange line. Every time a
 * loop comes round, its waveform alone jerks sideways in hard steps and strips tear across the whole screen (its colour,
 * white, the ground) for ~125 ms: painted onto the panel last in the frame, the parts under one drawn again as it moves
 * or goes (gt_*) */
static int duo_keys(const brk_status_t *st, const brk_break_t *b)   /* 1: the main voice is A's, 2: the layer is, 0: none */
{                                        /* (the main voice: a key's loop, or the pattern's slice under the layer) */
    if (!b || !b->split || !b->len || !b->pcm || st->slice < 0 || st->layer < 0 || st->layer_pos < 0.0f ||
        (st->slice >= (int32_t)b->split) == (st->layer >= (int32_t)b->split))
        return 0;
    return st->slice < (int32_t)b->split ? 1 : 2;
}
static uint32_t duo_peaks(const brk_break_t *b, float lo, float w, uint8_t *d)   /* each column's peak, the loudest */
{
    uint32_t c, i, m = 1u;
    for (c = 0; c < KW_N; c++) {
        uint32_t i0 = (uint32_t)(lo + w * (float)c / (float)KW_N), i1 = (uint32_t)(lo + w * (float)(c + 1u) / (float)KW_N),
                 stp = (i1 - i0) / 24u + 1u, pk = 0u;
        for (i = i0; i <= i1; i += stp) {
            int32_t v = b->pcm[i % b->len];
            uint32_t av = (uint32_t)(v < 0 ? -v : v);
            if (av > pk)
                pk = av;
        }
        d[c] = (uint8_t)(pk > 32767u ? 255u : pk * 255u / 32768u);
        if (d[c] > m)
            m = d[c];
    }
    return m;
}
static uint32_t duo_m[2];
#define GT_N 24u                         /* the tears at most (the oldest gives way) */
#define GT_PER 7u                        /* tears a loop's round throws */
#define GT_LIFE 125u                     /* ms a tear lasts: still, then thrown twice (GT_STEP each) */
#define GT_STEP 42u
#define DUO_BARS 50u                     /* a half's waveform: 50 bars, 2 px and a gap */
typedef struct { int16_t x, y, dx1, dx2; uint8_t w, h, c, ph; uint32_t t0; } gt_tear_t;   /* c: 0 A's, 1 B's, 2 white,
                                                                                         * 3 the ground; ph: shown at */
static gt_tear_t gt_t[GT_N] PLAT_POOL;
static uint32_t gt_next, gt_rnd = 0x2545F491u;
static struct { int32_t key; uint32_t tag; float ph; } ln_v[2] = {{-1, 0u, 0.0f}, {-1, 0u, 0.0f}};   /* the main voice,
                                                                                * the layer: its loop last seen */
static uint32_t ln_t0[2];                /* each side (A, B): when its loop last came round (0: not yet) */
static int32_t gt_rand(int32_t a, int32_t b)   /* a .. b - 1 */
{
    gt_rnd = gt_rnd * 1103515245u + 12345u;
    return a + (int32_t)((gt_rnd >> 16) % (uint32_t)(b - a));
}
static uint32_t gt_live(void)
{
    uint32_t i, n = 0u;
    for (i = 0; i < GT_N; i++)
        n += gt_t[i].h != 0u;
    return n;
}
static int32_t gt_off_x(const gt_tear_t *g, uint32_t ph) { return ph == 2u ? g->dx2 : ph == 1u ? g->dx1 : 0; }
/* the screen's parts under rows y .. y + h: what to draw again where a tear was (between them the ground: filled) */
static uint32_t gt_under(int32_t x, int32_t y, int32_t w, int32_t h)
{
    uint32_t rg = 0u;
    int32_t y1 = y + h, a, z, kz = kv_y + kv_h;
    if (x < 0)
        w += x, x = 0;
    if (x + w > 240)
        w = 240 - x;
    if (w <= 0 || y1 <= 0 || y >= 240)
        return 0u;
    if (y < 28)
        rg |= RG_HEAD;
    if (y < 44 && y1 > 30)
        rg |= RG_FOOT;                   /* (the tabs: draw_foot's) */
    if (y < kv_y && y1 > 44)
        rg |= RG_WAVE;
    if (y1 > 192)
        rg |= RG_FOOT;
    a = y < 28 ? 28 : y, z = y1 > 30 ? 30 : y1;   /* the ground between the header and the tabs */
    if (z > a)
        lcd_fill((uint32_t)x, (uint32_t)a, (uint32_t)w, (uint32_t)(z - a), C_BLACK);
    a = y < kz ? kz : y, z = y1 > 192 ? 192 : y1;  /* and under the view */
    if (z > a)
        lcd_fill((uint32_t)x, (uint32_t)a, (uint32_t)w, (uint32_t)(z - a), C_BLACK);
    return rg;
}
static uint32_t gt_tick(uint32_t now)    /* each tear's step now: where one moved or went, the parts under it again */
{
    uint32_t i, rg = 0u;
    for (i = 0; i < GT_N; i++) {
        gt_tear_t *g = &gt_t[i];
        uint32_t el = now - g->t0, ph = el >= GT_LIFE ? 3u : el / GT_STEP;
        if (!g->h || ph == g->ph)
            continue;
        rg |= gt_under(g->x + gt_off_x(g, g->ph), g->y, g->w, g->h);
        if (ph >= 3u)
            g->h = 0u;
        else
            g->ph = (uint8_t)ph;
    }
    return rg;
}
static uint32_t gt_off(void)             /* the split view over: its tears gone (the parts under them again), both loops
                                          * forgotten */
{
    uint32_t i, rg = 0u;
    for (i = 0; i < GT_N; i++)
        if (gt_t[i].h) {
            rg |= gt_under(gt_t[i].x + gt_off_x(&gt_t[i], gt_t[i].ph), gt_t[i].y, gt_t[i].w, gt_t[i].h);
            gt_t[i].h = 0u;
        }
    ln_v[0].key = ln_v[1].key = -1;
    gt_next = 0u;                        /* (none thrown in this split view yet) */
    return rg;
}
static void gt_paint(void)               /* the tears, onto the panel over everything (last in the frame) */
{
    uint32_t i;
    for (i = 0; i < GT_N; i++) {
        const gt_tear_t *g = &gt_t[i];
        int32_t x = g->x + gt_off_x(g, g->ph), w = g->w;
        if (!g->h)
            continue;
        if (x < 0)
            w += x, x = 0;
        if (x + w > 240)
            w = 240 - x;
        if (w > 0 && g->y >= 0 && g->y + g->h <= 240)
            lcd_fill((uint32_t)x, (uint32_t)g->y, (uint32_t)w, g->h,
                     g->c == 3u ? C_BLACK : g->c == 2u ? C_WHITE : g->c ? C_AMB : C_HI);
    }
}
static void gt_spawn(int s, uint32_t now)   /* a loop come round: its tears, anywhere on the screen */
{
    uint32_t k;
    for (k = 0; k < GT_PER; k++) {
        gt_tear_t *g = &gt_t[gt_next++ % GT_N];
        int32_t r = gt_rand(0, 100);
        if (g->h)                        /* (the oldest giving way: what it covered, again) */
            ui.redraw |= (uint8_t)gt_under(g->x + gt_off_x(g, g->ph), g->y, g->w, g->h);
        g->x = (int16_t)gt_rand(-20, 200);
        g->w = (uint8_t)gt_rand(20, 111);
        g->h = (uint8_t)(2 * gt_rand(1, 5));
        g->y = (int16_t)gt_rand(0, 240 - g->h);
        g->dx1 = (int16_t)gt_rand(-30, 31);
        g->dx2 = (int16_t)gt_rand(-45, 46);
        g->c = (uint8_t)(r < 25 ? 3 : r < 45 ? 2 : s);
        g->ph = 0u;
        g->t0 = now;
    }
}
/* the seam: from (DUO_XT, 0) to (DUO_XB, kv_h); A left of it, B right */
#define DUO_XT 158
#define DUO_XB 82
static int32_t duo_cut(int32_t x)        /* the seam's row at column x: A above it, B below */
{
    int32_t y = kv_h * (DUO_XT - x) / (DUO_XT - DUO_XB);
    return y < 0 ? 0 : y > kv_h ? kv_h : y;
}
static void duo_col(int s, int32_t x, int32_t y0, int32_t y1, uint16_t c)   /* a column, clipped to s's side */
{
    int32_t cut;
    if (x < 0 || x > 239)
        return;
    cut = duo_cut(x);
    if (s ? y0 < cut : y1 > cut) {
        if (s)
            y0 = cut;
        else
            y1 = cut;
    }
    if (y1 > y0)
        cv_rect(x, y0, 1, y1 - y0, c);
}
static const int8_t GT_JERK[3] = {-6, 4, -2};   /* a waveform's jerk when its loop comes round, 25 ms each */
static void duo_half(int s, const brk_break_t *b, float lo, float w, float pos, uint32_t now)
{
    const uint8_t *pk = s ? key_lo : key_px;
    uint32_t m = duo_m[s], el = now - ln_t0[s], i;
    int32_t x0 = s ? 85 : 5, cy = s ? kv_h - kv_h * 3 / 8 : kv_h * 3 / 8, half = kv_h * 2 / 7, lit = -1, dx = 0;
    uint16_t col = s ? C_AMB : C_HI, dim = rgb_mix(col, C_BLACK, 170u);
    if (ln_t0[s] && el < 75u)           /* come round: the waveform alone, thrown sideways in steps */
        dx = GT_JERK[el / 25u] * (s ? -1 : 1);
    if (pos >= 0.0f && w > 0.0f) {      /* how far this time round: lit to there */
        float rel = pos - lo;
        if (rel < 0.0f)
            rel += (float)b->len;
        if (rel < w)
            lit = (int32_t)(rel / w * (float)DUO_BARS);
    }
    for (i = 0; i < DUO_BARS; i++) {     /* the loudest of each bar's columns, eased (the quiet reads too) */
        uint32_t c0 = i * KW_N / DUO_BARS, c1 = (i + 1u) * KW_N / DUO_BARS, v = 0u, j;
        int32_t a, x = x0 + dx + (int32_t)i * 3;
        uint16_t c = (int32_t)i <= lit ? col : dim;
        for (j = c0; j < c1 && j < KW_N; j++)
            if (pk[j] > v)
                v = pk[j];
        v = v > m ? m : v * (2u * m - v) / m;
        a = (int32_t)(v * (uint32_t)half / m);
        if (a < 1)
            a = 1;
        duo_col(s, x, cy - a, cy + a, c);
        duo_col(s, x + 1, cy - a, cy + a, c);
    }
    if (lit >= 0)                        /* its playhead */
        for (i = 0; i < 2u; i++)
            duo_col(s, x0 + dx + lit * 3 + (int32_t)i, 0, kv_h, C_WHITE);
}
static void duo_label(int s, int32_t key)   /* "A KEY 3 AMEN" top left, "B KEY 12 THINK" bottom right, on the ground */
{
    const char *nm = break_name(s ? split_b_of(set.brk) : set.brk);
    uint16_t col = s ? C_AMB : C_HI;
    int32_t ly = s ? kv_h - 16 : 0, w0, lx, x;
    char t[16];
    t[0] = 0;
    text_cat(t, "KEY ");
    int_text(key + 1, t + 4);
    w0 = 16 + text_w(&FONT_B, t) + 5 + text_w(&FONT_T, nm);
    lx = s ? 236 - w0 : 4;
    cv_rect(lx - 2, ly, w0 + 4, 16, C_BLACK);
    cv_rect(lx, ly + 2, 12, 12, col);
    cv_text(lx + 3, ly + 2, &FONT_T, s ? "B" : "A", C_BLACK);
    x = cv_text(lx + 16, ly, &FONT_B, t, col);
    cv_text(x + 5, ly + 3, &FONT_T, nm, C_GRAY);
}
static void draw_duo_band(int focus, int a_key, const brk_status_t *st, uint32_t now, int32_t top)
{
    const brk_break_t *b = brk_get_break();
    int32_t key[2], s, y;
    float lo[2], w[2], pos[2];
    uint32_t sig;
    (void)focus;
    cv_begin(240, kv_h == 96 ? FX_BAND : 50u, C_BLACK);
    cv_oy = -top;
    /* the two windows, A's first: the engine's own (from the status), cached while they stay */
    key[a_key ? 0 : 1] = st->slice, pos[a_key ? 0 : 1] = st->pos;
    if (st->key == st->slice)            /* a key's loop: its window; the pattern's slice: the slice */
        lo[a_key ? 0 : 1] = st->key_lo, w[a_key ? 0 : 1] = st->key_w;
    else
        lo[a_key ? 0 : 1] = (float)b->slice[st->slice],
        w[a_key ? 0 : 1] = (float)((uint32_t)st->slice + 1u < b->nslices ? b->slice[st->slice + 1] : b->len) -
                           (float)b->slice[st->slice];
    key[a_key ? 1 : 0] = st->layer, lo[a_key ? 1 : 0] = st->layer_lo, w[a_key ? 1 : 0] = st->layer_w;
    pos[a_key ? 1 : 0] = st->layer_pos;
    for (s = 0; s < 2; s++)
        if (w[s] < 32.0f)
            key_window(b, key[s], &lo[s], &w[s]);
    sig = (uint32_t)lo[0] ^ (uint32_t)w[0] << 9 ^ (uint32_t)lo[1] << 5 ^ (uint32_t)w[1] << 14 ^ b->len << 3 ^
          (uint32_t)set.brk << 16 ^ (uint32_t)set.split_b << 24;
    if (!kv_duo || sig != key_px_sig) {
        key_px_sig = sig;
        kv_duo = 1u;
        duo_m[0] = duo_peaks(b, lo[0], w[0], key_px);
        duo_m[1] = duo_peaks(b, lo[1], w[1], key_lo);
    }
    if (!top) {                          /* (once a frame, the first band): a loop come round, its side's tears */
        int32_t v;
        for (v = 0; v < 2; v++) {        /* 0 the main voice (a key: its repeats; the pattern: its slice), 1 the layer */
            int32_t kk = v ? st->layer : st->slice;
            uint32_t tag = v ? 0u : st->key == st->slice ? (uint32_t)st->key_n : 0u;
            float ph = v ? st->layer_phase : st->key == st->slice ? st->key_phase : 0.0f;
            int side = (v == 0) == (a_key != 0) ? 0 : 1, round = kk != ln_v[v].key || tag != ln_v[v].tag ||
                       (v && ph + 0.25f < ln_v[v].ph);
            if (round) {
                ln_t0[side] = now | 1u;
                gt_spawn(side, now);
            }
            ln_v[v].key = kk, ln_v[v].tag = tag, ln_v[v].ph = ph;
        }
    }
    duo_half(0, b, lo[0], w[0], pos[0], now);
    duo_half(1, b, lo[1], w[1], pos[1], now);
    for (y = 0; y < kv_h; y++) {         /* the seam: amber on A's side, white, orange on B's */
        int32_t x = DUO_XT - (DUO_XT - DUO_XB) * y / kv_h;
        cv_rect(x - 2, y, 1, 1, C_HI);
        cv_rect(x - 1, y, 2, 1, C_WHITE);
        cv_rect(x + 1, y, 1, 1, C_AMB);
    }
    duo_label(0, key[0]);
    duo_label(1, key[1]);
    cv_oy = 0;
    cv_blit(0, (uint32_t)(kv_y + top));
}

/* (drawn in bands: the canvas is 60 rows; under the waveform two of FX_BAND, the whole area three of 50) */
static void draw_key(int key, const brk_status_t *st, uint32_t now)
{
    int32_t full = key_full(), k, duo = duo_keys(st, brk_get_break());
    kv_y = full ? 44 : FX_Y;
    kv_h = full ? 148 : 96;
    for (k = 0; k < (full ? 3 : 2); k++) {
        if (duo)                         /* a slice of each break looping: the split view */
            draw_duo_band(key, duo == 1, st, now, full ? k * 50 : k * FX_BAND);
        else
            draw_key_band(key, st, now, full ? k * 50 : k * FX_BAND);
    }
}
