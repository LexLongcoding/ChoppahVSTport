/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the pattern sequencer (SEQ), the drum lanes and REC. (Part of app.c's unity: included there in order.) */

/* ---- the pattern sequencer (SEQ) and the drum lanes (each hit a slice of its role: the Slice Map), REC */
enum { SL_BREAK1, SL_BREAK2, SL_KICK, SL_SNARE, SL_HAT, SL_SHOTS, NSEQL };
static const char *const SEQ_LANE_NAME[NSEQL] = {"HITS 1-16", "HITS 17-32", "KICK", "SNARE", "HAT", ""};
static const char *const LANE_NAME[NLANES] = {"KICK", "SNARE", "HAT"};
static void seq_value(int i, char *t);
#define EDIT_SNAP 136u                   /* an edit snapshot's bytes: the largest target (an FX slot) */
typedef struct {
    brk_fxslot_t slot;
    union {                              /* a DUB slot's snapshot (dub), else its MB COMP detail */
        brk_mbc_t mbc;
        struct { dub_q_t q; uint8_t preset; } dub;
    } u;
    brk_fxx_t fxx;
} undo_fx_t;
typedef struct {
    uint8_t valid, kind, index, side, swapped, dub;
    uint16_t size;
    uint32_t when, what;
    uint8_t bytes[EDIT_SNAP];
} edit_snapshot_t;
_Static_assert(sizeof(undo_fx_t) <= EDIT_SNAP, "one edit snapshot holds an FX slot");
_Static_assert(sizeof(pat_t) <= EDIT_SNAP, "one edit snapshot holds a pattern's table entry (its lanes)");
/* Bounded snapshots: one target at a time, never sample buffers or the whole settings bank. */
static edit_snapshot_t undo_edit, ab_edit;
static uint32_t n_slices(void)
{
    const brk_break_t *b = brk_get_break();
    return b && b->nslices < 16u ? b->nslices : 16u;
}
static pat_t *pat_now(void) { return &pats.p[set.pattern % NPAT]; }
static int seq_drum(void) { return ui.seq_lane >= SL_KICK && ui.seq_lane <= SL_HAT; }
static int ab_matches(uint8_t kind, uint8_t index)
{
    if (!ab_edit.valid)
        return 0;
    return ab_edit.kind == kind && ab_edit.index == index;
}
static void snapshot_swap(edit_snapshot_t *snap, uint8_t kind, uint8_t index, void *target, uint32_t size)
{
    uint32_t i;
    for (i = 0; i < size; i++) {
        uint8_t tmp = ((uint8_t *)target)[i];
        ((uint8_t *)target)[i] = snap->bytes[i];
        snap->bytes[i] = tmp;
    }
    snap->kind = kind;
    snap->index = index;
    snap->size = (uint16_t)size;
}
static void fx_snap_read(uint32_t k, undo_fx_t *x, uint8_t dub)
{
    x->slot = (*chs(k));
    if (dub) {
        x->u.dub.q = set.dub_snap[k];
        x->u.dub.preset = set.dub_preset[k];
    } else
        x->u.mbc = (*chm(k));
    x->fxx = (*chx(k));
}
static void fx_snap_write(uint32_t k, const undo_fx_t *x, uint8_t dub)
{
    (*chs(k)) = x->slot;
    if (dub) {
        set.dub_snap[k] = x->u.dub.q;
        set.dub_preset[k] = x->u.dub.preset;
        dub_mirror_legacy(k);
    } else
        (*chm(k)) = x->u.mbc;
    (*chx(k)) = x->fxx;
}
static void undo_mark_target(uint32_t what, uint8_t kind, uint8_t index, const void *src, uint32_t size)
{
    uint32_t now = plat_ms(), i;
    if (size > sizeof undo_edit.bytes)
        return;
    if (!undo_edit.valid || undo_edit.kind != kind || undo_edit.index != index ||
        undo_edit.what != what || !undo_edit.when || now - undo_edit.when > 1500u) {
        for (i = 0; i < size; i++)
            undo_edit.bytes[i] = ((const uint8_t *)src)[i];
        undo_edit.valid = 1u;
        undo_edit.kind = kind;
        undo_edit.index = index;
        undo_edit.size = (uint16_t)size;
        undo_edit.what = what;
    }
    undo_edit.when = now;
    if (ab_matches(kind, index) && !ab_edit.swapped)
        ab_edit.side = 1u;              /* before the first swap, edits create B; later edits stay on their active side */
}
static void undo_mark_fx(uint32_t what, uint32_t slot)
{
    undo_fx_t x;
    uint8_t *p = (uint8_t *)&x;
    uint32_t i, now = plat_ms();
    if (!undo_edit.valid || undo_edit.kind != SNAP_FX || undo_edit.index != (slot % BRK_FX_SLOTS) ||
        undo_edit.what != what || !undo_edit.when || now - undo_edit.when > 1500u) {
        undo_edit.dub = (uint8_t)(chs(slot % BRK_FX_SLOTS)->type == FXT_DELAY);
        fx_snap_read(slot % BRK_FX_SLOTS, &x, undo_edit.dub);
        for (i = 0; i < sizeof x; i++)
            undo_edit.bytes[i] = p[i];
        undo_edit.valid = 1u;
        undo_edit.kind = SNAP_FX;
        undo_edit.index = (uint8_t)(slot % BRK_FX_SLOTS);
        undo_edit.size = (uint16_t)sizeof x;
        undo_edit.what = what;
    }
    undo_edit.when = plat_ms();
    if (ab_matches(SNAP_FX, (uint8_t)(slot % BRK_FX_SLOTS)) && !ab_edit.swapped)
        ab_edit.side = 1u;
}
static void undo_mark(uint32_t what)
{
    undo_mark_target(what, SNAP_PATTERN, (uint8_t)(set.pattern % NPAT), pat_now()->lane, sizeof pat_now()->lane);
}
static void undo_swap(void)
{
    uint32_t i;
    char detail[24];
    detail[0] = 0;
    if (!undo_edit.valid) {
        app_warn("UNDO", "NOTHING YET");
        return;
    }
    if (undo_edit.kind == SNAP_FX) {
        undo_fx_t x;
        fx_snap_read(undo_edit.index, &x, undo_edit.dub);
        for (i = 0; i < sizeof x; i++) {
            uint8_t t = ((uint8_t *)&x)[i];
            ((uint8_t *)&x)[i] = undo_edit.bytes[i];
            undo_edit.bytes[i] = t;
        }
        fx_snap_write(undo_edit.index, &x, undo_edit.dub);
        settings_apply();
        text_cat(detail, "FX SLOT ");
        int_text((int32_t)undo_edit.index + 1, detail + 8);
    } else {
        void *target = 0;
        uint32_t size = undo_edit.size;
        if (undo_edit.kind == SNAP_PATTERN && undo_edit.index < NPAT)
            target = pats.p[undo_edit.index].lane;   /* (a pattern's lanes: its recording isn't undone) */
        if (!target || size > sizeof undo_edit.bytes) {
            app_warn("UNDO", "NOT AVAILABLE");
            return;
        }
        snapshot_swap(&undo_edit, undo_edit.kind, undo_edit.index, target, size);
        if (undo_edit.kind == SNAP_PATTERN) {
            if (undo_edit.index == set.pattern % NPAT)
                pat_apply();
            text_cat(detail, "PATTERN ");
            int_text((int32_t)undo_edit.index + 1, detail + 8);
        }
    }
    undo_edit.when = 0u;
    ab_invalidate();                     /* the compare snapshot may no longer describe the restored edit state */
    set_dirty = 1u;
    app_say("UNDO", detail);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int ab_swap_target(uint8_t kind, uint8_t index, void *target, uint32_t size)
{
    uint32_t i;
    if (size > sizeof ab_edit.bytes)
        return -1;
    if (!ab_edit.valid || ab_edit.kind != kind || ab_edit.index != index || ab_edit.size != size) {
        for (i = 0; i < size; i++)
            ab_edit.bytes[i] = ((uint8_t *)target)[i];
        ab_edit.valid = 1u;
        ab_edit.kind = kind;
        ab_edit.index = index;
        ab_edit.side = 0u;
        ab_edit.swapped = 0u;
        ab_edit.size = (uint16_t)size;
        undo_edit.when = 0u;
        return 0;
    }
    snapshot_swap(&ab_edit, kind, index, target, size);
    ab_edit.swapped = 1u;
    ab_edit.side ^= 1u;
    undo_edit.when = 0u;
    if (kind == SNAP_PATTERN)
        pat_apply();
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return ab_edit.side ? 2 : 1;
}
static void ab_invalidate(void)
{
    ab_edit.valid = 0u;
}
static int ab_swap_fx(uint32_t slot)
{
    undo_fx_t x;
    uint8_t *p = (uint8_t *)&x;
    uint32_t i, k = slot % BRK_FX_SLOTS;
    if (!ab_edit.valid || ab_edit.kind != SNAP_FX || ab_edit.index != k || ab_edit.size != sizeof x) {
        ab_edit.dub = (uint8_t)(chs(k)->type == FXT_DELAY);
        fx_snap_read(k, &x, ab_edit.dub);
        for (i = 0; i < sizeof x; i++)
            ab_edit.bytes[i] = p[i];
        ab_edit.valid = 1u;
        ab_edit.kind = SNAP_FX;
        ab_edit.index = (uint8_t)k;
        ab_edit.side = 0u;
        ab_edit.swapped = 0u;
        ab_edit.size = (uint16_t)sizeof x;
        undo_edit.when = 0u;
        return 0;
    }
    fx_snap_read(k, &x, ab_edit.dub);
    for (i = 0; i < sizeof x; i++) {
        uint8_t t = p[i];
        p[i] = ab_edit.bytes[i];
        ab_edit.bytes[i] = t;
    }
    fx_snap_write(k, &x, ab_edit.dub);
    settings_apply();
    ab_edit.swapped = 1u;
    ab_edit.side ^= 1u;
    undo_edit.when = 0u;
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return ab_edit.side ? 2 : 1;
}
static void lane_toggle(uint32_t l, uint32_t i)
{
    pat_t *p = pat_now();
    undo_mark(UNDO_LANE_TOGGLE);
    p->lane[l] ^= (uint16_t)(1u << i);
    pat_lanes_out();
    say_int(p->lane[l] >> i & 1u ? LANE_NAME[l] : "OFF", (int32_t)i + 1, "");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    set_dirty = 1u;
}
static int playing_now(void)
{
    brk_status_t st;
    brk_status(&st);
    return st.playing;
}
static void midi_slice(int s, int on, uint32_t vel)   /* a note 48..63: as the white key, at its velocity (REC: recorded
                                          * as played) */
{
    rc_key_vel(s, on, vel);
}
static void midi_drum(uint32_t r)        /* a drum note: its role's slice now (REC: recorded as played) */
{
    rc_role(r);
}
/* K1-K4 on a drum lane (SEQ): FILL n hits spread evenly (Euclidean, from the downbeat), ROTATE it a step,
 * CLEAR (left) or four on the floor (right), COPY the previous pattern's lane */
static void lane_knob(int i, int32_t d)
{
    static const char *const NAME[4] = {"FILL", "ROTATE", "LANE", "COPY"};
    uint32_t l = ui.seq_lane - SL_KICK, m = pat_now()->lane[l], n = 0u, k;
    char t[16];
    undo_mark(UNDO_LANE + (uint32_t)i);
    if (i == 0) {
        for (k = m; k; k >>= 1)
            n += k & 1u;
        n = (uint32_t)clamp((int32_t)n + (d > 0 ? 1 : -1), 0, 16);
        for (m = 0u, k = 0u; k < 16u; k++)
            if (k * n % 16u < n)
                m |= 1u << k;
    } else if (i == 1)                   /* right: later */
        m = (d > 0 ? m << 1 | m >> 15 : m >> 1 | m << 15) & 0xFFFFu;
    else if (i == 2)
        m = d > 0 ? 0x1111u : 0u;
    else
        m = pats.p[(set.pattern + NPAT - 1u) % NPAT].lane[l];
    pat_now()->lane[l] = (uint16_t)m;
    pat_lanes_out();
    set_dirty = 1u;
    seq_value(i, t);
    app_say(NAME[i], i == 2 ? (m ? "4X4" : "CLEARED") : t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void pattern_go(int32_t want)      /* pattern want (playing: at the loop's end); a program change out */
{
    midi_send3(0xC0u, (uint32_t)want, 0u, MO_PC);
    if (playing_now())
        pat_next = (int8_t)want;         /* (rc_poll turns to it at the end of the one playing) */
    else {
        set.pattern = (uint8_t)want;
        pat_apply();
        set_dirty = 1u;
    }
    say_int(playing_now() ? "NEXT PATTERN" : "PATTERN", want + 1, "");
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static void pattern_pick(int32_t d)      /* PRESETS: the next or previous pattern */
{
    int32_t cur = pat_next >= 0 ? pat_next : set.pattern;
    pattern_go((cur + (d > 0 ? 1 : (int32_t)NPAT - 1)) % (int32_t)NPAT);
}
/* the drum lanes of the pattern playing (the SEQ page's lower strip): kick, snare and hat, 16
 * steps each, the lane the keys edit outlined, the step playing white */
static void draw_lanes(const brk_status_t *st, uint32_t sel)
{
    uint32_t l, i;
    char t[2];
    cv_begin(240, 52, C_BLACK);
    for (l = 0; l < NLANES; l++) {
        uint32_t m = pat_now()->lane[l];
        int32_t y = (int32_t)l * 12;
        t[0] = LANE_NAME[l][0];
        t[1] = 0;
        cv_text(2, y, &FONT_XS, t, l == sel ? C_HI : C_DIM);
        for (i = 0; i < 16u; i++) {
            int on = m >> i & 1u, now = st->playing && st->bar16 == (int8_t)i;
            int32_t x = 14 + (int32_t)i * 14;
            uint16_t c = now ? C_WHITE : on ? (l == sel ? C_BLOCK_HI : C_AMB) : (i & 3u) ? C_BLOCK : C_LINE;
            cv_rect(x, y + 1, 12, 10, c);
            if (now)
                cv_rect(x + 2, y + 3, 8, 6, on ? C_BLOCK_HI : C_BLOCK);
        }
    }
    cv_blit(0, 140);
}

