/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the full-screen LFO mixer. It owns the entire content area below the header; no waveform or slicer
 * content is drawn behind it. (Part of app.c's unity: included there in order.) */

/* ------------------------------------------------------------------ ROUTE --- */
/* The sources (BREAK, LOOPS, SHOTS; the engine's source 1, FILLS, is gone with the fills) and MASTER, one under another. A source goes into the chain at its
 * slot (PRESETS: IN AT) and through every slot after it; WET is its share through, the rest goes around. SELECT
 * picks the row, K1 LEVEL (its MIXER fader), K2 WET, K3 SEND (into the chain's DELAY and REVERB), K4 DJ (the DJ filter
 * on it). MASTER, after slot 6: K1 FX, K2 PADS, K3 CLICK, K4 OUT */
static int home_full(void)               /* HOME's PERFORM / GENERATOR with a split in: its two halves take the area */
{
    const brk_break_t *b = brk_get_break();
    return (ui.page == PG_HOME || ui.page == PG_GEN) && b && b->split;
}
static int nowave(void)                  /* FX, GLOBAL, the whole LFO mixer and HOME's split own the content area: no
                                          * waveform */
{
    int home_roller = ui.page == PG_HOME && ui.shown >= PAD_ROLL8 && ui.shown <= PAD_ROLL32;
    return ui.page == PG_FX || ui.page == PG_GLOBAL || ui.page == PG_MIX || ui.page == PG_EDIT || home_full() ||
           home_roller;
}
static int key_full(void)                /* no waveform on the screen: a held key's loop view takes it all (44..191) */
{
    return nowave() || ui.page == PG_TAP || ui.page == PG_ARP;
}
#define RT_ROWS 5u
#define RT_MASTER 4u
static const char *const RT_NAME[RT_ROWS] = {"BREAK", "", "LOOPS", "SHOTS", "MASTER"};
#define RT_NV 3u                         /* the sources shown: BREAK, LOOPS, SHOTS (their engine index: RT_VIS) */
static const uint8_t RT_VIS[RT_NV] = {0u, 2u, 3u};
static uint8_t *rt_level(uint32_t s)    /* source s's fader: the MIXER's LEVELS */
{
    return s == 2u ? &set.lane_level : s == 3u ? &set.shot_level : &set.brk_level;
}
static uint32_t rt_step(uint32_t r, int up)   /* ROUTE's row after r (up: before it), over the sources shown */
{
    return up ? (r == 2u ? 0u : r - 1u) : (r == 0u ? 2u : r + 1u);
}
static void pct_int(uint32_t v, char *t)
{
    int_text((int32_t)v, t);
    text_cat(t, "%");
}
static void rt_value(int i, char *t)     /* ROUTE's knob i on the row the cursor is on */
{
    uint32_t r = ui.rt_row;
    t[0] = 0;
    if (r == RT_MASTER) {
        if (i == 0)
            pct_text(set.fx.wet, t);
        else if (i == 3) {
            if (set.out_db > 0)
                text_cat(t, "+");
            int_text(set.out_db, t);
            text_cat(t, " DB");
        } else
            pct_int(i == 1 ? set.pads_level : set.click, t);
        return;
    }
    if (i == 0)
        pct_int(*rt_level(r), t);
    else if (i == 1) {
        if (set.rt_wet[r])
            pct_int(set.rt_wet[r], t);
        else
            text_cat(t, "AROUND");
    } else if (i == 2)
        pct_int(set.rt_send[r], t);
    else
        text_cat(t, set.rt_dj >> r & 1u ? "ON" : "OFF");
}
static const char *rt_knob(int i)        /* its name */
{
    static const char *const K[2][4] = {{"LEVEL", "WET", "SEND", "DJ"}, {"FX", "PADS", "CLICK", "OUT"}};
    return K[ui.rt_row == RT_MASTER][i & 3];
}
static void rt_turn(int i, int32_t d)    /* ROUTE: a knob */
{
    uint32_t r = ui.rt_row;
    char t[12];
    if (r == RT_MASTER) {
        if (i == 0)
            set.fx.wet = knob_f(set.fx.wet, d, 0.02f, 0.0f, 1.0f);
        else if (i == 1)
            set.pads_level = (uint8_t)clamp((int32_t)set.pads_level + d * 2, 0, 100);
        else if (i == 2)
            set.click = (uint8_t)clamp((int32_t)set.click + d * 5, 0, 100);
        else
            set.out_db = (int8_t)clamp((int32_t)set.out_db + d, -12, 6);
    } else if (i == 0) {
        uint8_t *lv = rt_level(r);
        *lv = (uint8_t)clamp((int32_t)*lv + d * 2, 0, 100);
    } else if (i == 1)
        set.rt_wet[r] = (uint8_t)clamp((int32_t)set.rt_wet[r] + d * 2, 0, 100);
    else if (i == 2)
        set.rt_send[r] = (uint8_t)clamp((int32_t)set.rt_send[r] + d * 2, 0, 100);
    else
        set.rt_dj = (uint8_t)(d > 0 ? set.rt_dj | 1u << r : set.rt_dj & ~(1u << r));
    rt_value(i, t);
    app_say(i == 0 && r < RT_MASTER ? RT_NAME[r] : i == 3 && r < RT_MASTER ? "DJ FILTER" : rt_knob(i), t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void rt_in_at(int32_t d)          /* ROUTE: PRESETS, the slot the row's source goes in at */
{
    uint32_t r = ui.rt_row;
    char t[12] = "IN AT ";
    if (r == RT_MASTER) {
        app_say("MASTER", "AFTER SLOT 6");
        return;
    }
    set.rt_at[r] = (uint8_t)clamp((int32_t)set.rt_at[r] + (d > 0 ? 1 : -1), 0, BRK_FX_SLOTS - 1);
    text_cat(t, SLOT_NUM[set.rt_at[r]]);
    app_say(RT_NAME[r], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static void mix_walk(int32_t d)          /* SELECT: LEVELS, each route row, then GROOVE */
{
    int32_t n = d < 0 ? -d : d;
    while (n--) {
        if (d > 0) {
            if (ui.mpage == 0u) {
                ui.mpage = 1u;
                ui.rt_row = 0u;
            } else if (ui.mpage == 1u) {
                if (ui.rt_row < RT_MASTER)
                    ui.rt_row = (uint8_t)rt_step(ui.rt_row, 0);
                else
                    ui.mpage = 2u;
            } else
                break;
        } else if (ui.mpage == 2u) {
            ui.mpage = 1u;
            ui.rt_row = RT_MASTER;
        } else if (ui.mpage == 1u) {
            if (ui.rt_row)
                ui.rt_row = (uint8_t)rt_step(ui.rt_row, 1);
            else
                ui.mpage = 0u;
        } else
            break;
    }
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void route_push(void)             /* ROUTE's settings into the engine (every pass: single words) */
{
    float w[BRK_SRC];
    uint32_t s;
    for (s = 0; s < BRK_SRC; s++)
        w[s] = (float)set.rt_wet[s] * 0.01f;
    brk_fx_route(set.rt_at, w, set.rt_dj, (float)set.pads_level * 0.01f, brk_exp2f((float)set.out_db * (1.0f / 6.0206f)));
}
static int rt_passes(uint32_t s, uint32_t k)   /* source s goes through slot k (in before it, some of it through) */
{
    return k >= set.rt_at[s] && set.rt_wet[s] && *rt_level(s);
}
/* the compact ROUTE picture: six FX slots, the three source rows and MASTER */
static void rt_row_draw(uint32_t r, int32_t y)
{
    uint32_t here = ui.rt_row == r, k;
    int32_t yc = y + 6, x;
    char t[12];
    if (here) {
        cv_rect(0, y, 240, 15, C_BLOCK);
        cv_rect(0, y, 2, 15, C_HI);
    }
    cv_text(6, y, &FONT_XS, RT_NAME[r], here ? C_HI : C_WHITE);
    cv_rect(6, y + 11, 40, 2, C_LINE);   /* its level (MASTER: its FX) */
    {
        float lv = r == RT_MASTER ? set.fx.wet : (float)*rt_level(r) * 0.01f;
        cv_rect(6, y + 11, (int32_t)(40.0f * brk_clampf(lv, 0.0f, 1.0f) + 0.5f), 2, here ? C_HI : C_GRAY);
    }
    t[0] = 0;
    if (r == RT_MASTER) {                /* after slot 6: the pads, the limiter, OUT */
        cv_rect(52, yc - 1, 138, 2, C_WHITE);
        cv_line(186, yc - 4, 190, yc - 1, C_WHITE);
        cv_line(186, yc + 2, 190, yc - 1, C_WHITE);
        cv_rect(98, y + 1, 34, 13, C_BLOCK);
        cv_frame(98, y + 1, 34, 13, C_LINE);
        cv_text(103, y + 1, &FONT_T, "PADS", C_GRAY);
        cv_rect(140, y + 1, 28, 13, C_BLOCK);
        cv_frame(140, y + 1, 28, 13, C_LINE);
        cv_text(146, y + 1, &FONT_T, "LIM", C_GRAY);
        {
            char db[8];
            if (set.out_db > 0) text_cat(t, "+");
            int_text(set.out_db, db);
            text_cat(t, db);
        }
        text_cat(t, " DB");
    } else {
        uint32_t at = set.rt_at[r], wet = set.rt_wet[r];
        int32_t xin = 60 + (int32_t)at * 20;
        if (set.rt_dj >> r & 1u)         /* the DJ filter on it */
            cv_text(42, y, &FONT_T, "DJ", C_HI);
        for (x = 52; x < xin - 2; x += 3)   /* the slots it skips: dotted */
            cv_rect(x, yc, 1, 1, C_LINE);
        if (wet) {                       /* its share through: in at its slot, on to OUT */
            cv_rect(xin, yc - 1, 190 - xin, 2, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 5, yc - 3, 2, 7, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 3, yc - 2, 2, 5, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 1, yc - 1, 2, 3, wet >= 50u ? C_HI : C_AMB);
            cv_line(186, yc - 4, 190, yc - 1, wet >= 50u ? C_HI : C_AMB);
            cv_line(186, yc + 2, 190, yc - 1, wet >= 50u ? C_HI : C_AMB);
        }
        if (wet < 100u) {                /* the dry share goes around the FX slots */
            cv_rect(52, yc + 7, 138, 1, C_GRAY);
            cv_line(186, yc + 4, 190, yc + 7, C_GRAY);
            cv_line(186, yc + 10, 190, yc + 7, C_GRAY);
        }
        for (k = at; wet && k < BRK_FX_SLOTS; k++) {   /* a square at each slot it goes through */
            const brk_fxslot_t *sl = chs(k);
            int32_t cx = 70 + (int32_t)k * 20;
            if (sl->type == FXT_EMPTY)
                continue;
            cv_rect(cx - 3, yc - 3, 7, 7, here ? C_BLOCK : C_BLACK);
            if (sl->on)
                cv_rect(cx - 2, yc - 2, 5, 5, C_HI);
            else
                cv_frame(cx - 2, yc - 2, 5, 5, C_GRAY);
        }
        pct_int(*rt_level(r), t);
    }
    cv_text(236 - text_w(&FONT_T, t), y + 1, &FONT_T, t, here ? C_WHITE : C_GRAY);
}
static void rt_picture(int32_t y)
{
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++) { /* the slots, as FX's tab bar shows them: amber on, grey bypassed, an outline
                                          * empty */
        const brk_fxslot_t *sl = chs(k);
        int32_t x = 63 + (int32_t)k * 20, op = sl->on && sl->type != FXT_EMPTY;
        if (sl->type == FXT_EMPTY)
            cv_frame(x, y + 2, 13, 11, C_LINE);
        else
            cv_rect(x, y + 2, 13, 11, op ? C_HI : C_LINE);
        cv_text(x + 4, y + 1, &FONT_T, SLOT_NUM[k], op ? C_BLACK : sl->type == FXT_EMPTY ? C_LINE : C_GRAY);
    }
    cv_text(196, y + 1, &FONT_T, "OUT", C_GRAY);
    for (k = 0; k < RT_NV; k++)
        rt_row_draw(RT_VIS[k], y + 13 + (int32_t)k * 15);
    cv_rect(0, y + 58, 240, 1, C_BLOCK);
    rt_row_draw(RT_MASTER, y + 60);
    cv_rect(8, y + 80, 14, 2, C_AMB);
    cv_text(26, y + 76, &FONT_XS, "WET", C_GRAY);
    cv_rect(68, y + 80, 14, 2, C_GRAY);
    cv_text(86, y + 76, &FONT_XS, "DRY", C_GRAY);
    cv_text(142, y + 76, &FONT_XS, "LEFT TO RIGHT", C_DIM);
}

/* LFO knob values: source levels normally; route-row values while SEL is held. */
static void mix_value(uint32_t h, int i, char *t)
{
    t[0] = 0;
    if (ui.btn & 1u << B_SEL) {
        rt_value(i, t);
        return;
    }
    if (ui.mpage == 2u) {
        if (i == 0)
            pct_int(set.swing, t);
        return;
    }
    if (h == 1u) {
        rt_value(i, t);
        return;
    }
    if (h) {
        if (i == 0)
            pct_int(set.swing, t);
        return;
    }
    if (i >= (int)RT_NV)                 /* (K4: nothing on LEVELS) */
        return;
    if ((RT_VIS[i] == 2u && !ly_nl) || (RT_VIS[i] == 3u && !ly_ns))   /* the pack's loops, its shots: or none */
        text_cat(t, "NONE");
    else
        pct_int(*rt_level(RT_VIS[i]), t);
}

static void mix_section(int32_t y, const char *name, uint32_t active, const char *summary)
{
    cv_rect(0, y, 240, 15, active ? C_BLOCK : C_BLACK);
    if (active) cv_rect(0, y, 2, 15, C_HI);
    cv_text(7, y + 1, &FONT_T, name, active ? C_HI : C_GRAY);
    cv_text(234 - text_w(&FONT_T, summary), y + 1, &FONT_T, summary, C_GRAY);
    cv_rect(0, y + 14, 240, 1, C_LINE);
}

static void mix_level_row(int32_t y, const char *name, const char *value, uint32_t level, uint32_t muted)
{
    int32_t x = 72, w = 128, fill = (int32_t)(w * (level > 100u ? 100u : level) / 100u);
    cv_text(6, y + 1, &FONT_T, name, muted ? C_DIM : C_WHITE);
    cv_rect(x, y + 5, w, 6, C_BLOCK);
    if (!muted && fill)
        cv_rect(x, y + 5, fill, 6, C_HI);
    if (!muted)
        cv_rect(x + (fill ? fill - 1 : 0), y + 3, 2, 10, C_WHITE);
    cv_text(235 - text_w(&FONT_T, value), y + 1, &FONT_T, value, muted ? C_DIM : C_WHITE);
}

static void draw_levels(int32_t y)
{
    uint32_t c;
    char value[12];
    for (c = 0; c < RT_NV; c++) {
        uint32_t r = RT_VIS[c], muted = (r == 2u && !ly_nl) || (r == 3u && !ly_ns);
        if (muted) {
            value[0] = 0;
            text_cat(value, "NONE");
        } else
            pct_int(*rt_level(r), value);
        mix_level_row(y + (int32_t)c * 16, RT_NAME[r], value,
                      muted ? 0u : *rt_level(r), muted);
    }
    {
        char db[8];
        uint32_t out = (uint32_t)clamp((int32_t)set.out_db + 12, 0, 18) * 100u / 18u;
        value[0] = 0;
        if (set.out_db > 0) text_cat(value, "+");
        int_text(set.out_db, db);
        text_cat(value, db);
        text_cat(value, " DB");
        mix_level_row(y + 48, RT_NAME[RT_MASTER], value, out, 0u);
    }
    cv_text(6, y + 66, &FONT_XS, "K1-K3 SOURCE LEVELS   LFO: ROUTE / GROOVE", C_GRAY);
}

static void draw_groove(int32_t y)
{
    int32_t x = 8, w = 224, fill = (int32_t)(w * (set.swing - 50u) / 25u);
    char value[12];
    pct_int(set.swing, value);
    cv_text(8, y + 5, &FONT_T, "SWING", C_GRAY);
    cv_text2(8, y + 17, &FONT_B, value, C_WHITE);
    cv_text(232 - text_w(&FONT_T, "K1"), y + 8, &FONT_T, "K1", C_HI);
    cv_rect(x, y + 55, w, 7, C_BLOCK);
    cv_rect(x, y + 55, fill, 7, C_HI);
    cv_rect(x + (fill ? fill - 1 : 0), y + 52, 2, 13, C_WHITE);
    cv_text(x, y + 70, &FONT_XS, "50 STRAIGHT", C_GRAY);
    cv_text(232 - text_w(&FONT_XS, "75 HEAVY"), y + 70, &FONT_XS, "75 HEAVY", C_GRAY);
    cv_text(8, y + 88, &FONT_T, "TURN K1 TO CHANGE THE GROOVE", C_DIM);
}

static void draw_mixer_view(void)
{
    static const char *const SECTION[3] = {"LEVELS", "ROUTE", "GROOVE"};
    int32_t y = 0;
    if (ui.mpage == 0u) {
        mix_section(y, SECTION[0], 1u, "MASTER OUT");
        y += 15;
        draw_levels(y);
        y += 95;
        mix_section(y, SECTION[1], 0u, "FX ROUTING");
        y += 15;
        mix_section(y, SECTION[2], 0u, "SWING");
    } else if (ui.mpage == 1u) {
        mix_section(y, SECTION[0], 0u, "LEVELS");
        y += 15;
        mix_section(y, SECTION[1], 1u, RT_NAME[ui.rt_row]);
        y += 15;
        rt_picture(y);
        y += 92;
        mix_section(y, SECTION[2], 0u, "SWING");
    } else {
        mix_section(y, SECTION[0], 0u, "LEVELS");
        y += 15;
        mix_section(y, SECTION[1], 0u, "FX ROUTING");
        y += 15;
        mix_section(y, SECTION[2], 1u, "K1");
        y += 15;
        draw_groove(y);
    }
}

static void draw_mixer(void)
{
    uint32_t band;
    for (band = 0; band < 3u; band++) {
        uint32_t top = band * 60u, height = band < 2u ? 60u : 28u;
        cv_begin(240, height, C_BLACK);
        cv_oy = -(int32_t)top;
        draw_mixer_view();
        cv_oy = 0;
        cv_blit(0, 44u + top);
    }
}
