/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the demo (PRD B-54). Left alone for a minute while stopped (three while playing), the FM-1 shows three
 * scenes in turn, eight seconds each, on the tempo (the break's beat while it plays, a clock of its own stopped):
 * WAVE (the break's waveform scrolling under a playhead, a slice chopped out of line on each beat), TUNNEL (squares
 * rushing out from the name, a white one on each beat), and WORMHOLE (rings of dots twisting down a bending tunnel
 * to a glowing core). A comet runs through the buttons all the while; the keys light with each scene. Any key, button
 * or knob ends it, and does nothing else. The upload progress animation below still uses WORMHOLE. (Part of app.c's
 * unity: included there in order, after screen.c.) Written small: the flash is full */

#define DEMO_IDLE_MS 60000u              /* stopped: a minute untouched */
#define DEMO_IDLE_PLAY_MS 180000u        /* playing: three */
#define DEMO_SCENE_MS 8000u
#define DEMO_SCENES 3u
#define DEMO_FRAME_MS 40u                /* 25 frames a second */

static struct {
    uint8_t on;
    uint8_t chop;                        /* WAVE: the slice chopped out of line this beat */
    int32_t step;                        /* the 16th playing (0..15), for the chopped slice */
    uint32_t t0, drawn, rng;
    float beat, frac;                    /* where it is, in beats; and within the beat (0..1) */
} demo;

static void demo_start(uint32_t now)
{
    uint32_t i;
    for (i = 0; i < sizeof demo; i++)
        ((uint8_t *)&demo)[i] = 0u;
    demo.on = 1u;
    demo.t0 = now;
    demo.rng = now | 1u;
    demo.step = -1;
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

static void demo_end(void)
{
    demo.on = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

static uint32_t demo_scene(uint32_t now) { return (now - demo.t0) / DEMO_SCENE_MS % DEMO_SCENES; }

/* the beat: the break's while it plays, else the tempo's own clock; a new 16th sets off its hits */
static void demo_clock(uint32_t now)
{
    brk_status_t st;
    int32_t step;
    brk_status(&st);
    demo.beat = st.playing && st.bar16 >= 0 ? (float)(st.bar % 64u) * 4.0f + ((float)st.bar16 + st.phase) * 0.25f
                                           : (float)(now - demo.t0) * brk_get_tempo() * (1.0f / 60000.0f);
    demo.frac = demo.beat - (float)(int32_t)demo.beat;
    step = (int32_t)(demo.beat * 4.0f) & 15;
    if (step == demo.step)
        return;
    demo.step = step;
    if (!(step & 3))
        demo.chop = (uint8_t)(brk_rand(&demo.rng) % 16u);
}

/* near to far: near (z under a), C_HI (under b), C_DIM */
static uint16_t demo_depth(float z, float a, float b, uint16_t near) { return z < a ? near : z < b ? C_HI : C_DIM; }

static void demo_wave(uint32_t now, int32_t top)   /* WAVE: the break scrolling under a playhead, a slice chopped each beat */
{
    const brk_break_t *b = brk_get_break();
    int32_t x, shift = (int32_t)(demo.beat * 30.0f) % 240;   /* (two bars across the screen) */
    cv_text((240 - text_w(&FONT_XS, b ? b->name : "")) / 2, 20 - top, &FONT_XS, b ? b->name : "", C_GRAY);
    cv_text2((240 - text2_w(&FONT_B, "CHOP")) / 2, 38 - top, &FONT_B, "CHOP", C_WHITE);
    for (x = 0; x < 240; x++) {
        int32_t src = (x + shift) % 240, sl = src / 15, h = (int32_t)wave_px[src] * 5 / 2 + 1, hot = sl == demo.chop;
        cv_rect(x, 150 - top - (hot ? 16 : 0) - h, 1, 2 * h,
                hot ? C_WHITE : x >= 112 && x < 128 ? C_BLOCK_HI : (sl & 1) ? C_HI : C_AMB);
    }
    cv_rect(120, 84 - top, 1, 132, C_WHITE);   /* the playhead */
    (void)now;
}

static void demo_tunnel(uint32_t now, int32_t top)   /* TUNNEL: squares rushing out from the name */
{
    uint32_t i;
    float run = demo.beat * 0.5f;        /* a new square every half beat */
    for (i = 0; i < 8u; i++) {
        float z = 1.0f - ((float)i + (run - (float)(int32_t)run)) * 0.125f;   /* 1 far .. 0 near */
        int32_t r = 12 + (int32_t)(150.0f * (1.0f - z) * (1.0f - z)), x = 120 - r, y = 120 - top - r;
        uint16_t c = ((uint32_t)(int32_t)run - i) % 4u == 0u ? C_WHITE : demo_depth(z, 0.4f, 0.7f, C_BLOCK_HI);
        if (r > 170)
            continue;
        cv_frame(x, y, 2 * r, 2 * r, c); /* (two of them, one inside the other: 2 pixels wide) */
        cv_frame(x + 1, y + 1, 2 * r - 2, 2 * r - 2, c);
    }
    (void)now;
    cv_rect(40, 98 - top, 160, 46, C_BLACK);
    cv_text2((240 - text2_w(&FONT_B, APP_NAME)) / 2, 102 - top, &FONT_B, APP_NAME, C_WHITE);
}

/* WORMHOLE: fourteen rings of twenty-four dots rushing at you, two a beat (a jolt on each beat), each turned a little
 * from the last, and each dot joined to its next ring's by a line: a wireframe tube whose seams run in spiral arms.
 * The far end bends round (the rings' centres follow a slow curve, the farther the more) to a glowing core. Near
 * rings bigger, brighter, their dots larger; every fourth ring white */
#define WH_RINGS 14u
#define WH_DOTS 24u
static void demo_wormhole(uint32_t now, int32_t top)
{
    float t = (float)(now - demo.t0) * 0.001f, f = demo.frac;
    float run = demo.beat * 2.0f + (f < 0.2f ? f * 2.5f : 0.5f), fr = run - (float)(int32_t)run;
    float bx = brk_sin_turns(t * 0.07f), by = brk_sin_turns(t * 0.05f + 0.3f), spin = t * 0.08f;
    int16_t px[WH_DOTS], py[WH_DOTS];    /* the farther ring's dots, for the seams */
    uint32_t i, j, have = 0u;
    int32_t g, cx = 120 + (int32_t)(70.0f * bx), cy = 120 + (int32_t)(60.0f * by) - top;
    for (i = WH_RINGS; i-- > 0u;) {      /* far to near: the near ones over */
        float w = 1.0f - ((float)i + fr) / (float)WH_RINGS;   /* 1 far .. 0 near */
        float r = 9.0f / (w + 0.055f), cxf = 120.0f + 70.0f * bx * w * w, cyf = 120.0f + 60.0f * by * w * w;
        uint32_t n = (uint32_t)(int32_t)run - i;   /* the ring's own number, as it comes closer */
        int32_t sz = 1 + (int32_t)(7.0f * (1.0f - w) * (1.0f - w)), ry = (int32_t)cyf - top;
        uint16_t seam = w < 0.35f ? C_HI : w < 0.7f ? C_AMB : C_BLOCK;
        if (w <= 0.0f || r > 260.0f) {
            have = 0u;
            continue;                    /* (behind the eye) */
        }
        for (j = 0; j < WH_DOTS; j++) {
            float a = (float)j * (1.0f / (float)WH_DOTS) + (float)n * 0.031f + spin;
            int32_t x = (int32_t)(cxf + r * brk_sin_turns(a + 0.25f)), y = ry + (int32_t)(r * brk_sin_turns(a));
            if (have && (y > -40 || py[j] > -40) && (y < 100 || py[j] < 100))
                cv_line(px[j], py[j], x, y, seam);   /* the seam from the farther ring */
            if (y + sz >= 0 && y - sz < 60)
                cv_rect(x - sz / 2, y - sz / 2, sz, sz,
                        n % 4u == 0u || (j + n) % 6u == 0u ? C_WHITE : demo_depth(w, 0.35f, 0.7f, C_BLOCK_HI));
            px[j] = (int16_t)x;
            py[j] = (int16_t)y;
        }
        have = 1u;
    }
    for (g = 4; g >= 1; g--)             /* the core: where the far end bends to, glowing, over the far seams */
        cv_rect(cx - g * 3, cy - g * 3, g * 6, g * 6, g == 1 ? C_WHITE : g == 2 ? C_BLOCK_HI : g == 3 ? C_HI : C_BLOCK);
}

static void demo_frame(uint32_t now)
{
    uint32_t sc;
    int32_t top;
    if (now - demo.drawn < DEMO_FRAME_MS)
        return;
    demo.drawn = now;
    demo_clock(now);
    sc = demo_scene(now);
    for (top = 0; top < 240; top += 60) {   /* the whole screen, in four strips */
        cv_begin(240, 60, C_BLACK);
        if (sc == 0u)
            demo_wave(now, top);
        else if (sc == 1u)
            demo_tunnel(now, top);
        else
            demo_wormhole(now, top);
        if (sc != 2u && top == 180 && demo.frac < 0.6f)   /* the foot: PRESS ANY KEY, blinking on the beat */
            cv_text((240 - text_w(&FONT_T, "TOUCH TO RETURN  /  SEL+ENV GUIDE")) / 2, 42, &FONT_T,
                    "TOUCH TO RETURN  /  SEL+ENV GUIDE", C_AMB);
        cv_blit(0, (uint32_t)top);
    }
}

static uint32_t demo_keys(const uint8_t *key, uint32_t i, uint32_t n, uint32_t step)   /* their lights' bits */
{
    uint32_t m = 0u;
    for (; i < n; i += step)
        m |= 1u << key[i];
    return m;
}

/* the demo's lights: the buttons' comet (the start screen's PATH, round and round), and the keys with each scene */
static void demo_leds(uint32_t now)
{
    uint32_t t = now - demo.t0, head = t / 70u % NB, b, mid, k = 0u, km = 0u, kd = 0u, sc = demo_scene(now);
    float f = demo.frac;
    b = 1u << PATH[head];
    mid = (1u << PATH[(head + NB - 1u) % NB] | 1u << PATH[(head + NB - 2u) % NB]) & ~(1u << B_PLAY);
    if (b & 1u << B_PLAY)
        b = LED_PLAY_GREEN;              /* (PLAY: its green LED) */
    if (sc == 0u) {                      /* WAVE: the slice under the playhead and the one chopped; black: ping-pong */
        int32_t p = (int32_t)(t / 60u % 20u);
        k |= 1u << WK[((120 + (int32_t)(demo.beat * 30.0f)) % 240) / 15];   /* (the beat is never negative) */
        km |= 1u << WK[demo.chop % 16u];
        p = p < 11 ? p : 20 - p;
        k |= 1u << BK[p % 11];
        if (p > 0)
            km |= 1u << BK[(p - 1) % 11];
    } else {                             /* TUNNEL: out from the middle keys, each half beat; WORMHOLE: two lights
                                          * swirling round the white keys, the black on the beat */
        kd = demo_keys(WK, 0u, 16u, 1u);
        if (sc == 1u) {
            float h = demo.beat * 2.0f;
            int32_t r = (int32_t)((h - (float)(int32_t)h) * 8.0f);
            k |= 1u << WK[7 - r] | 1u << WK[8 + r];
            if (r > 0)
                km |= 1u << WK[8 - r] | 1u << WK[7 + r];
            if (f < 0.15f)
                k |= demo_keys(BK, 0u, 11u, 1u);
        } else {
            uint32_t p = t / 45u % 16u;
            k |= 1u << WK[p] | 1u << WK[(p + 8u) % 16u];
            km |= 1u << WK[(p + 15u) % 16u] | 1u << WK[(p + 7u) % 16u];
            if (f < 0.2f)
                k |= demo_keys(BK, (uint32_t)(int32_t)demo.beat & 1u, 11u, 2u);
        }
    }
    plat_lights(b, k, (((1u << NB) - 1u) & ~(1u << B_PLAY)) | LED_PLAY_GREEN, kd & ~k, 1);
    plat_lights_mid(mid, km);
}

/* the pack arriving (PRD S-034): while the break manager or the hub writes a pack (app_sysex BEGIN, DATA, COMMIT), the
 * demo's WORMHOLE rushes behind the pack's name and a bar of what has come, faster as it fills, the white keys filling
 * with it; PACK LOADED when the last bank checks. BEGIN may carry {size, the pack's bytes in all, the bytes sent
 * before this bank, the name (16)} (breaks.html and fm1link.js since 1.7.1); a page that sends the size alone gets the
 * bank's own bar and "PACK". A touch while it comes hides it (and does nothing else: PLAY would stop the writes);
 * once loaded a touch ends it and works as ever; nothing from the link for 5 s and it goes (the send died) */
#define UP_IDLE_MS 5000u
#define UP_DONE_MS 2500u
#define UP_FRAME_MS 60u                  /* (a little slower than the demo's: the main loop also takes the frames) */
static struct {
    uint8_t on, done, hide, again;      /* again: a frame or a bank refused (the page sends it again) */
    uint32_t t0, last, drawn, total, before, got;   /* the pack's bytes: in all, before this bank, come */
    float run;                           /* the tunnel's beats, run on at the bar's pace */
    char name[17];
} up;

static void up_end(void)
{
    if (!up.on)
        return;
    up.on = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

/* BEGIN: total and before the pack's bytes (0: this bank alone), name its 16 bytes (or none) */
static void up_begin(uint32_t size, uint32_t total, uint32_t before, const uint8_t *name, uint32_t now)
{
    uint32_t i;
    if (!before || up.done) {            /* a pack from its start */
        up.hide = 0u;
        up.done = 0u;
        up.run = 16.0f;                  /* (the WORMHOLE's rings number from its beats: past the first 14) */
        up.t0 = now;
        up.name[0] = 0;
    }
    if (name) {
        for (i = 0; i < 16u && name[i]; i++)
            up.name[i] = name[i] >= 32u && name[i] < 127u ? (char)name[i] : '?';
        up.name[i] = 0;
        for (; i && up.name[i - 1u] == ' '; i--)
            up.name[i - 1u] = 0;
    }
    if (!up.name[0])
        text_cat(up.name, "PACK");
    up.total = total > before ? total : before + size;
    up.got = up.before = before;
    up.last = now;
    if (!up.on && !up.hide) {
        up.on = 1u;
        up.drawn = now - UP_FRAME_MS;
        demo.t0 = now;                   /* (the WORMHOLE's own clock: the demo is off) */
        lcd_fill(0, 0, 240, 240, C_BLACK);
    }
}
static void up_data(uint32_t in_bank, uint32_t now)   /* DATA: this bank's bytes come so far */
{
    uint32_t got = up.before + in_bank;
    up.again = 0u;
    if (got > up.got)
        up.got = got;
    up.last = now;
}
static void up_commit(int ok, uint32_t size, uint32_t now)   /* COMMIT: the bank (size bytes) checked (ok) or not */
{
    up.again = (uint8_t)!ok;             /* (not: the page sends it again from BEGIN, or gives up: the 5 s) */
    if (!ok)
        return;
    up_data(size, now);
    if (up.got >= up.total) {
        up.done = 1u;
        up.got = up.total;
    }
}

/* 1: the screen is the upload's this frame */
static int up_frame(uint32_t now)
{
    float p;
    int32_t top, w;
    char t[8];
    const char *hd;
    if (!up.on)
        return 0;
    if (ui.touched) {                    /* receiving: hidden till the next pack, the touch nothing else (PLAY would stop
                                          * the writes); loaded: gone, the touch does what it does */
        up.hide = !up.done;
        if (up.done)                     /* (loaded, and a touch took it away: that touch, not GLO > PACK) */
            pk_fresh = 0u;
        up_end();
        if (up.hide)
            ui.touched = 0u;
        return up.hide;
    }
    if (now - up.last > (up.done ? UP_DONE_MS : UP_IDLE_MS)) {
        up.hide = 0u;
        up_end();
        if (!up.done)
            app_warn("PACK NOT LOADED", "SEND IT AGAIN");
        return 0;
    }
    if (now - up.drawn < UP_FRAME_MS)
        return 1;
    p = up.total ? (float)up.got / (float)up.total : 0.0f;
    up.run += (float)(now - up.drawn) * (up.done ? 0.008f : 0.0012f + 0.003f * p);
    up.drawn = now;
    demo.beat = up.run;
    demo.frac = up.run - (float)(int32_t)up.run;
    w = (int32_t)(196.0f * p);
    pct_text(p, t);
    hd = up.done ? "PACK LOADED" : up.again ? "TRYING AGAIN" : "RECEIVING PACK";
    for (top = 0; top < 240; top += 60) {
        const char *nm = up.name;
        int32_t big = text2_w(&FONT_B, nm) <= 216;
        cv_begin(240, 60, C_BLACK);
        demo_wormhole(now, top);
        cv_rect(12, 76 - top, 216, 92, C_BLACK);   /* the panel over the tunnel */
        cv_frame(12, 76 - top, 216, 92, up.done ? C_WHITE : C_HI);
        cv_text((240 - text_w(&FONT_T, hd)) / 2, 84 - top, &FONT_T, hd, up.done ? C_WHITE : C_AMB);
        if (big)
            cv_text2((240 - text2_w(&FONT_B, nm)) / 2, 100 - top, &FONT_B, nm, C_WHITE);
        else
            cv_text((240 - text_w(&FONT_B, nm)) / 2, 108 - top, &FONT_B, nm, C_WHITE);
        cv_frame(20, 138 - top, 200, 12, C_HI);    /* the bar: what has come, its edge white */
        cv_rect(22, 140 - top, w, 8, C_BLOCK_HI);
        if (w > 2 && !up.done)
            cv_rect(22 + w - 2, 140 - top, 2, 8, C_WHITE);
        cv_text((240 - text_w(&FONT_XS, t)) / 2, 151 - top, &FONT_XS, t, C_GRAY);
        cv_blit(0, (uint32_t)top);
    }
    return 1;
}

/* its lights: the white keys fill with the bar (the next one blinking), the buttons' comet; all of them on the beat
 * once it's loaded */
static void up_leds(uint32_t now)
{
    uint32_t t = now - up.t0, head = t / 70u % NB, b, k = 0u, km = 0u, i;
    uint32_t n = up.total ? (uint32_t)(16.0f * (float)up.got / (float)up.total) : 0u;
    b = 1u << PATH[head];
    if (b & 1u << B_PLAY)
        b = LED_PLAY_GREEN;
    for (i = 0; i < 16u && i < n; i++)
        k |= 1u << WK[i];
    if (n < 16u && t / 150u % 2u)
        km |= 1u << WK[n];
    if (up.done && t / 200u % 2u)
        k |= demo_keys(WK, 0u, 16u, 1u) | demo_keys(BK, 0u, 11u, 1u);
    plat_lights(b, k, (((1u << NB) - 1u) & ~(1u << B_PLAY)) | LED_PLAY_GREEN, demo_keys(WK, 0u, 16u, 1u) & ~k, 1);
    plat_lights_mid(0u, km);
}
