/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: EDIT, the 128-bar session overview and zoomed session editor (docs/PRD_TAKE_EDITOR.md). SESSION lays out
 * sixteen fixed eight-bar pattern slots across compact SLICES, FX PADS and AUTOMATION rows; closer levels open tracks.
 * SELECT navigates the overview, then edits events at timeline zoom; SEL + SELECT opens a track (the accordion),
 * EDIT zooms in, SEL + EDIT out,
 * the white keys jump to an item, K1-K4 edit what is framed (SEL + K4: the clear/copy tools).
 * It edits the recorder's own events (ui/rec.c: rc_ev, pats), in place, then puts them back in time order (ed_sort).
 * (Part of app.c's unity: included after ui/rec.c.) */

enum { ED_SESSION, ED_PATTERN, ED_BAR, ED_EVENT, ED_NLVL };
enum { EF_ALL, EF_PADS, EF_SLICES, EF_AUTO, EF_N };
enum { ED_LAUNCH_NOW, ED_LAUNCH_BEAT, ED_LAUNCH_BAR, ED_LAUNCH_N };
enum { ED_ROUTE_ORDER, ED_ROUTE_LINKS, ED_ROUTE_CUSTOM, ED_ROUTE_N };
enum { ED_LOOP_ONE, ED_LOOP_TWO, ED_LOOP_FOUR, ED_LOOP_PATTERN, ED_LOOP_N };
static const char *const ED_LVL[ED_NLVL] = {"SESSION", "PATTERN", "BAR", "EVENT"};
static const char *const ED_LANE[EF_N] = {"ALL", "FX PADS", "SLICES", "AUTOMATION"};
static struct {
    uint8_t lvl, pat, bar, step;         /* the level, and what is framed at each */
    uint8_t session_bar;                 /* SESSION's absolute bar, 0..127 (16 slots of 8 bars) */
    uint8_t focus;                       /* the lane in focus (EF_*) */
    uint8_t tool;                        /* K4 TOOLS' pick */
    uint8_t hold;                        /* SELECT walked: the view stays there while playing (the next PLAY lets go) */
    uint8_t ran;                         /* (the transport ran when last looked) */
    uint8_t slice;                       /* the slice a new hit gets: the one used last */
    int16_t ev;                          /* EVENT: the event's index in its pattern, -1 an empty 16th */
    uint8_t recit;                       /* SESSION: the REC item framed (its first item, before P1) */
    uint8_t perf_ready, launch, route, route_active, loop_size, fx_amount, fx_applied, zoom;
    int8_t queued, loop_pat, press_pat;
    uint8_t loop_exit, press_long, chain_len, chain[NPAT];
    uint32_t queue_at, press_at;
} ed = {.lvl = ED_SESSION, .focus = EF_SLICES, .tool = 1u, .ev = -1, .queued = -1, .loop_pat = -1, .press_pat = -1};
static int ed_superzoom(void);
/* Keep SELECT on overview items until one pattern's timeline is opened past its full-pattern view. */
static int ed_event_edit(void)
{
    return ed.lvl == ED_EVENT || (ed.lvl == ED_SESSION ? ed.zoom > 4u : ed.zoom > 0u);
}
static uint32_t ed_focus_mask(void)    /* REC's FOCUS follows the three visible tracks */
{
    return ed.focus == EF_ALL ? 0x1Eu : ed.focus == EF_SLICES ? 1u << RL_HITS :
           ed.focus == EF_PADS ? 1u << RL_PADS : (1u << RL_LAYER) | (1u << RL_MOVES);
}
static uint32_t ed_vel(const rc_ev_t *e) { return (e->op & (uint8_t)~RC_FRESH) == RC_KEY_DN ? 16u - (e->a >> 4) : 16u; }

#define ED_BAR_T (16u * RC_TPS)          /* a bar's ticks */
static rc_ev_t *ed_at(uint32_t p, uint32_t i) { return &rc_ev[pats.p[p].first + i]; }

/* the lane an event shows in (its down: an up belongs to its down, a value to its setting), 0 none */
static uint32_t ed_lane(const rc_ev_t *e)
{
    switch (e->op & (uint8_t)~RC_FRESH) {
    case RC_PAD_DN: case RC_PAD_UP: case RC_PFX: return EF_PADS;
    case RC_KEY_DN: case RC_KEY_UP: return EF_SLICES;
    case RC_SHOT_DN: case RC_SHOT_UP: case RC_CHROM_DN: case RC_CHROM_UP: case RC_LOOP:
    case RC_HALF: case RC_JOG: case RC_ROLE: return EF_AUTO;
    default: return e->op >= RC_SET8 ? EF_AUTO : 0u;
    }
}
static int ed_state(uint32_t p, const rc_ev_t *e)   /* part of a take's STATE (how the FM-1 was set): not shown */
{
    return (pats.p[p].flags & PF_TAKE) && !e->t && (e->op >= RC_SET8 || e->op == RC_PFX || e->op == RC_HALF ||
                                                   e->op == RC_LOOP);
}
static int ed_shown(uint32_t p, const rc_ev_t *e)   /* in the lane in focus, and not the STATE */
{
    uint32_t l = ed_lane(e);
    return l && (ed.focus == EF_ALL || ed.focus == l) && !ed_state(p, e);
}
static int ed_selectable(uint32_t p, const rc_ev_t *e) /* one editable action, never the release half of a held action */
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    return ed_shown(p, e) && op != RC_KEY_UP && op != RC_PAD_UP && op != RC_SHOT_UP && op != RC_CHROM_UP;
}
static int ed_held(uint32_t op)
{
    op &= (uint32_t)~RC_FRESH;
    return op == RC_KEY_DN || op == RC_PAD_DN || op == RC_SHOT_DN || op == RC_CHROM_DN;
}
static uint32_t ed_k(const rc_ev_t *e)   /* what pairs a down with its up: the key, the pad, the shot, the note */
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    return op == RC_CHROM_DN || op == RC_CHROM_UP ? e->a >> 4 & 15u : op == RC_PAD_DN || op == RC_PAD_UP ? e->a
                                                                                                         : e->a & 15u;
}
static int ed_up(uint32_t p, uint32_t i) /* the up that goes with the down at i, -1 none */
{
    const rc_ev_t *d = ed_at(p, i);
    uint32_t k, n = pats.p[p].n;
    if (!ed_held(d->op))
        return -1;
    for (k = i + 1u; k < n; k += rc_len(ed_at(p, k))) {
        const rc_ev_t *e = ed_at(p, k);
        uint32_t op = e->op & (uint8_t)~RC_FRESH;
        uint32_t dop = d->op & (uint8_t)~RC_FRESH;
        if (op == dop + 1u && ed_k(e) == ed_k(d))
            return (int)k;
        if (op == dop && ed_k(e) == ed_k(d))
            break;
    }
    return -1;
}

/* the pattern's events back in time order (stable; a setting's value slots stay behind it): an insertion sort that
 * moves each event, its slots together, back past the later ones before it */
static void ed_sort(uint32_t p)
{
    uint32_t n = pats.p[p].n, i = 0u, len, a, k;
    rc_ev_t tmp[3];
    while (i < n) {
        len = rc_len(ed_at(p, i));
        for (a = i; a > 0u;) {           /* the event before (its first slot: back over its value slots) */
            uint32_t b = a - 1u;
            while (b > 0u && ed_at(p, b)->op == RC_CONT)
                b--;
            if (ed_at(p, b)->t <= ed_at(p, a)->t)
                break;
            for (k = 0; k < len; k++)    /* ours before it: [b .. a) moves up by len */
                tmp[k] = *ed_at(p, a + k);
            for (k = a; k-- > b;)
                *ed_at(p, k + len) = *ed_at(p, k);
            for (k = 0; k < len; k++)
                *ed_at(p, b + k) = tmp[k];
            a = b;
        }
        i += len;
    }
    rc_dirty = 1u;
}
static int ed_find(uint32_t p, const rc_ev_t *e)   /* an event's index by what it is (after a sort), -1 gone */
{
    uint32_t i;
    for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i)))
        if (ed_at(p, i)->t == e->t && ed_at(p, i)->op == e->op && ed_at(p, i)->a == e->a)
            return (int)i;
    return -1;
}
static int32_t ed_lim(uint32_t p) { return (int32_t)pat_ticks(p) - 1; }
/* event i: dt ticks later (its up with it); its up len ticks after it (len < 0: as it was). -> its new index */
static int ed_shift(uint32_t p, uint32_t i, int32_t dt, int32_t len)
{
    rc_ev_t *d = ed_at(p, i), key;
    int u = ed_up(p, i);
    int32_t t = clamp((int32_t)d->t + dt, 0, ed_lim(p));
    if (u >= 0) {
        rc_ev_t *e = ed_at(p, (uint32_t)u);
        int32_t l = len >= 0 ? len : (int32_t)e->t - (int32_t)d->t;
        e->t = (uint16_t)clamp(t + l, t, ed_lim(p));
    }
    d->t = (uint16_t)t;
    key = *d;
    ed_sort(p);
    return ed_find(p, &key);
}
static void ed_drop(uint32_t p, uint32_t i)   /* event i (and its up) away */
{
    int u = ed_up(p, i);
    if (u >= 0)
        rc_remove(p, (uint32_t)u, 1u);
    rc_remove(p, i, rc_len(ed_at(p, i)));
}
/* event i again, dt ticks later (its up too): 0 no room */
static int ed_copy(uint32_t p, uint32_t i, int32_t dt)
{
    rc_ev_t s[3], up;
    uint32_t n = rc_len(ed_at(p, i)), k, j;
    int u = ed_up(p, i);
    int32_t t = (int32_t)ed_at(p, i)->t + dt;
    if (t > ed_lim(p) || pats.nev + n + (u >= 0) > RC_SLOTS)
        return 0;
    for (k = 0; k < n; k++)
        s[k] = *ed_at(p, i + k);
    if (u >= 0)
        up = *ed_at(p, (uint32_t)u);
    s[0].t = (uint16_t)t;
    j = rc_slot_for(p, (uint32_t)t);
    for (k = 0; k < n; k++)
        (void)rc_insert(p, j + k, s[k]);
    if (u >= 0) {
        up.t = (uint16_t)clamp((int32_t)up.t + dt, t, ed_lim(p));
        (void)rc_insert(p, rc_slot_for(p, up.t), up);
    }
    return 1;
}
/* a new event (a hit, a pad) at tick t, held a 16th */
static int ed_add(uint32_t p, uint32_t op, uint32_t a, uint32_t t)
{
    rc_ev_t d, u;
    pat_t *q = &pats.p[p];
    if (pats.nev + 2u > RC_SLOTS)
        return -1;
    if (!q->bars) {                      /* a pattern without a recording gets one, empty */
        rc_cut(p);
        q->bars = (uint8_t)rc_break_bars();
    }
    d.t = (uint16_t)t;
    d.op = (uint8_t)op;
    d.a = (uint8_t)a;
    u = d;
    u.op = (uint8_t)(op + 1u);
    u.t = (uint16_t)clamp((int32_t)t + (int32_t)RC_TPS - 10, (int32_t)t, ed_lim(p));
    (void)rc_insert(p, rc_slot_for(p, d.t), d);
    (void)rc_insert(p, rc_slot_for(p, u.t), u);
    return ed_find(p, &d);
}

/* --- what is framed --- */
static uint32_t ed_count(uint32_t p, int32_t from, int32_t to, uint32_t *by)   /* the events shown in [from, to) */
{
    uint32_t i, n = 0u;
    for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        if ((int32_t)e->t >= from && (int32_t)e->t < to && ed_shown(p, e)) {
            n++;
            if (by)
                by[ed_lane(e)]++;
        }
    }
    return n;
}
static int ed_walk_ev(uint32_t p, int32_t from, int dir)   /* the next event shown in the bar after (dir > 0) or
                                          * before index from, -1 none */
{
    int32_t i, last = -1, b0 = (int32_t)ed.bar * (int32_t)ED_BAR_T;
    for (i = 0; i < (int32_t)pats.p[p].n; i += (int32_t)rc_len(ed_at(p, (uint32_t)i))) {
        const rc_ev_t *e = ed_at(p, (uint32_t)i);
        if ((int32_t)e->t < b0 || (int32_t)e->t >= b0 + (int32_t)ED_BAR_T || !ed_selectable(p, e))
            continue;
        if (dir > 0 && i > from)
            return i;
        if (dir < 0 && i >= from)
            return last;
        last = i;
    }
    return dir < 0 ? last : -1;
}
static int ed_walk_pattern_ev(uint32_t p, int32_t from, int dir)
{
    int32_t i, last = -1;
    for (i = 0; i < (int32_t)pats.p[p].n; i += (int32_t)rc_len(ed_at(p, (uint32_t)i))) {
        if (!ed_selectable(p, ed_at(p, (uint32_t)i)))
            continue;
        if (dir > 0 && i > from)
            return i;
        if (dir < 0 && i >= from)
            return last;
        last = i;
    }
    return dir < 0 ? last : -1;
}
static int ed_ev_ok(void)                /* EVENT on an event that is there */
{
    return ed_event_edit() && ed.ev >= 0 && (uint32_t)ed.ev < pats.p[ed.pat].n &&
           ed_selectable(ed.pat, ed_at(ed.pat, (uint32_t)ed.ev));
}
static uint32_t ed_setting_off(const rc_ev_t *e)
{
    return ((uint32_t)(e->op & 15u) << 8) | e->a;
}
static uint32_t ed_setting_value(uint32_t p, uint32_t i)
{
    uint32_t v = ed_at(p, i + 1u)->t;
    if (rc_len(ed_at(p, i)) == 3u)
        v |= (uint32_t)ed_at(p, i + 2u)->t << 16;
    return v;
}
static const char *ed_setting_name(uint32_t o)
{
    if (o == offsetof(settings_t, brk))
        return "BREAK";
    if (o >= offsetof(settings_t, tempo_x10) && o < offsetof(settings_t, tempo_x10) + sizeof set.tempo_x10)
        return "TEMPO";
    if (o == offsetof(settings_t, gate))
        return "FILTER";
    if (o >= offsetof(settings_t, gen) && o < offsetof(settings_t, gen) + sizeof set.gen)
        return "GENERATOR";
    if (o == offsetof(settings_t, fx) + offsetof(brk_fx_t, dj))
        return "FILTER";
    if (o >= offsetof(settings_t, fx) && o < offsetof(settings_t, fx) + sizeof set.fx)
        return "FX";
    if ((o >= offsetof(settings_t, pads) && o < offsetof(settings_t, pads) + sizeof set.pads) ||
        (o >= offsetof(settings_t, pfx) && o < offsetof(settings_t, pfx) + sizeof set.pfx) ||
        (o >= offsetof(settings_t, pfxx) && o < offsetof(settings_t, pfxx) + sizeof set.pfxx))
        return "FX PADS";
    if ((o >= offsetof(settings_t, keys) && o < offsetof(settings_t, keys) + sizeof set.keys) ||
        (o >= offsetof(settings_t, slx) && o < offsetof(settings_t, slx) + sizeof set.slx))
        return "SLICES";
    if (o >= offsetof(settings_t, split) && o < offsetof(settings_t, split_rsv) + sizeof set.split_rsv)
        return "SPLIT";
    if (o >= offsetof(settings_t, rt_at) && o < offsetof(settings_t, rsv_fill_level) + sizeof set.rsv_fill_level)
        return "ROUTE";
    if (o >= offsetof(settings_t, ly_lv) && o < offsetof(settings_t, ly_hold) + sizeof set.ly_hold)
        return "LAYER";
    return "PARAM";
}
static void ed_name(uint32_t p, char *t, const rc_ev_t *e)   /* an event in words: "HIT 5", "PAD R8", "BREAK AMEN" */
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    t[0] = 0;
    switch (op) {
    case RC_KEY_DN: text_cat(t, "HIT "); int_text((int32_t)(e->a & 15u) + 1, t + 4); break;
    case RC_PAD_DN: text_cat(t, "PAD "); text_cat(t, e->a < BRK_NPADS ? PAD_NAME[e->a] : "?"); break;
    case RC_PFX: text_cat(t, "KEY FX "); int_text((int32_t)(e->a & 15u) + 1, t + 7); break;
    case RC_SHOT_DN: text_cat(t, "LAYER SHOT "); int_text((int32_t)(e->a & 15u) + 1, t + 11); break;
    case RC_CHROM_DN: text_cat(t, "NOTE S"); int_text((int32_t)(e->a & 15u) + 1, t + 6); break;
    case RC_LOOP: text_cat(t, "LOOP L"); int_text((int32_t)(e->a & 3u) + 1, t + 6); text_cat(t, e->a & 4u ? " ON" : " OFF");
        break;
    case RC_HALF: text_cat(t, "HALF "); int_text((int32_t)e->a, t + 5); break;
    case RC_JOG: text_cat(t, "SCRATCH"); break;
    case RC_ROLE: text_cat(t, "ROLE "); int_text(e->a, t + 5); break;
    default:
        if (op >= RC_SET8) {
            uint32_t o = ed_setting_off(e), v = ed_setting_value(p, (uint32_t)(e - ed_at(p, 0u)));
            text_cat(t, ed_setting_name(o));
            if (o == offsetof(settings_t, brk)) {
                text_cat(t, " ");
                text_cat(t, break_name(v & 255u));
            } else if (o >= offsetof(settings_t, tempo_x10) && o < offsetof(settings_t, tempo_x10) + 2u) {
                char bpm[12];
                tenths_text((uint16_t)v, bpm);
                text_cat(t, " ");
                text_cat(t, bpm);
            } else {
                text_cat(t, " CHANGE");
            }
        } else
            text_cat(t, "EVENT");
        break;
    }
}

/* --- the controls --- */
static void ed_open(void)                /* EDIT from another page: SESSION, the pattern playing framed */
{
    if (!ed.perf_ready) {
        ed.launch = ED_LAUNCH_BAR;
        ed.route = ED_ROUTE_ORDER;
        ed.route_active = 1u;
        ed.loop_size = ED_LOOP_PATTERN;
        ed.queued = ed.loop_pat = ed.press_pat = -1;
        ed.perf_ready = 1u;
    }
    ed.fx_amount = (uint8_t)clamp((int32_t)(set.fx.wet * 100.0f + 0.5f), 0, 100);
    ed.lvl = ED_SESSION;
    ed.zoom = 0u;
    ed.recit = 0u;
    ed.pat = (uint8_t)(set.pattern % NPAT);
    ed.bar = ed.step = 0u;
    ed.session_bar = (uint8_t)(ed.pat * RC_BARS_MAX);
    ed.ev = -1;
    ed.hold = 0u;
    ed.tool = 1u;                        /* CLEAR TRACK is ready on K4 when EDIT opens */
    ui.page = PG_EDIT;
}
static void ed_say(void)                 /* where you are, said */
{
    char t[48];
    t[0] = 0;
    if (ed.lvl == ED_SESSION && ed.recit)
        text_cat(t, "REC");
    else if (ed_event_edit() && ed_ev_ok())
        ed_name(ed.pat, t, ed_at(ed.pat, (uint32_t)ed.ev));
    else if (ed_event_edit())
        text_cat(t, "EMPTY");
    else if (ed.lvl == ED_SESSION && ed.zoom < 4u) {
        text_cat(t, "BAR ");
        int_text((int32_t)ed.session_bar + 1, t + 4);
        text_cat(t, " / 128");
    } else if (ed.lvl == ED_SESSION) {
        t[0] = 'P';
        int_text((int32_t)ed.pat + 1, t + 1);
    } else if (ed.lvl == ED_PATTERN) {
        text_cat(t, "BAR ");
        int_text((int32_t)ed.bar + 1, t + 4);
    } else if (ed.lvl == ED_BAR) {
        text_cat(t, "16TH ");
        int_text((int32_t)ed.step + 1, t + 5);
    } else if (ed_ev_ok())
        ed_name(ed.pat, t, ed_at(ed.pat, (uint32_t)ed.ev));
    else
        text_cat(t, "EMPTY 16TH");
    app_say(ED_LVL[ed.lvl], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    foot_dirty = 1u;
}
static void ed_into_event(void)          /* BAR > EVENT: the 16th's first event, or the empty 16th */
{
    int32_t i = ed_walk_ev(ed.pat, -1, 1);
    ed.ev = -1;
    while (i >= 0 && ed_at(ed.pat, (uint32_t)i)->t / RC_TPS < (uint32_t)ed.bar * 16u + ed.step)
        i = ed_walk_ev(ed.pat, i, 1);
    if (i >= 0 && ed_at(ed.pat, (uint32_t)i)->t / RC_TPS == (uint32_t)ed.bar * 16u + ed.step)
        ed.ev = (int16_t)i;
}
static void ed_zoom(int out)             /* EDIT: in (from EVENT round to SESSION); SEL + EDIT: out */
{
    uint8_t was = ed.lvl;
    int was_event_edit = ed_event_edit();
    if (out)
        ed.lvl = ed.lvl ? (uint8_t)(ed.lvl - 1u) : 0u;
    else if (ed.lvl == ED_SESSION && ed.recit)
        ;                                /* (the REC item: nothing to zoom into) */
    else if (ed.lvl == ED_EVENT)
        ed.lvl = ED_SESSION;
    else {
        ed.lvl++;
        if (ed.lvl == ED_PATTERN && ed.bar >= pat_bars(ed.pat))
            ed.bar = 0u;
        if (ed.lvl == ED_EVENT)
            ed_into_event();
    }
    if (ed.lvl != was) {
        ed.zoom = 0u;
        if (was == ED_PATTERN && ed.lvl == ED_SESSION)
            ed.session_bar = (uint8_t)(ed.pat * RC_BARS_MAX + ed.bar);
        if (was_event_edit && !ed_event_edit()) {
            ed.ev = -1;
            ed.hold = 0u;
        }
    }
    ed_say();
}
static void ed_walk(int32_t d)           /* SELECT: session bar, pattern, bar or event (stopping at the ends) */
{
    ed.hold = 1u;
    if (ed_event_edit() && ed.lvl != ED_EVENT) {
        int32_t from = ed.ev < 0 ? (d > 0 ? -1 : (int32_t)pats.p[ed.pat].n) : ed.ev;
        int32_t i = ed.lvl >= ED_BAR ? ed_walk_ev(ed.pat, from, d) : ed_walk_pattern_ev(ed.pat, from, d);
        if (i >= 0) {
            const rc_ev_t *e = ed_at(ed.pat, (uint32_t)i);
            ed.ev = (int16_t)i;
            ed.bar = (uint8_t)(e->t / ED_BAR_T);
            ed.step = (uint8_t)(e->t / RC_TPS % 16u);
        }
    }
    else if (ed.lvl == ED_SESSION && ed.zoom < 4u) { /* REC, then bars 1..128 */
        if (ed.recit) {
            if (d > 0) {
                ed.recit = 0u;
                ed.session_bar = (uint8_t)clamp(d - 1, 0, 127);
            }
        } else if (d < 0 && (int32_t)ed.session_bar + d < 0)
            ed.recit = 1u;
        else
            ed.session_bar = (uint8_t)clamp((int32_t)ed.session_bar + d, 0, 127);
        ed.ev = -1;
        ed.pat = (uint8_t)(ed.session_bar / RC_BARS_MAX);
        ed.bar = (uint8_t)(ed.session_bar % RC_BARS_MAX);
    } else if (ed.lvl == ED_SESSION) { /* at pattern zoom, retain direct P1..P16 selection */
        int32_t k = clamp((int32_t)ed.pat + d, 0, (int32_t)NPAT - 1);
        ed.recit = 0u;
        ed.ev = -1;
        ed.pat = (uint8_t)k;
        ed.session_bar = (uint8_t)(ed.pat * RC_BARS_MAX);
        ed.bar = 0u;
    }
    else if (ed.lvl == ED_PATTERN)
        ed.bar = (uint8_t)clamp((int32_t)ed.bar + d, 0, (int32_t)pat_bars(ed.pat) - 1);
    else if (ed.lvl == ED_BAR)
        ed.step = (uint8_t)clamp((int32_t)ed.step + d, 0, 15);
    else {                               /* EVENT: the bar's next event in the lane in focus */
        int32_t i = ed.ev;
        if (i < 0) {                     /* (from an empty 16th: the events either side of it) */
            ed_into_event();
            i = ed_walk_ev(ed.pat, -1, 1);
            while (i >= 0 && (int32_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS) < (int32_t)ed.bar * 16 + ed.step)
                i = ed_walk_ev(ed.pat, i, 1);
            if (d < 0)
                i = ed_walk_ev(ed.pat, i < 0 ? (int32_t)pats.p[ed.pat].n : i, -1);
        } else
            i = ed_walk_ev(ed.pat, i, d);
        if (i >= 0) {
            ed.ev = (int16_t)i;
            ed.step = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS % 16u);
        }
    }
    ed_say();
}
static void ed_play_selected(void)       /* PLAY from EDIT starts the pattern SELECT is on, not the last one played */
{
    if (ui.page != PG_EDIT || ed.recit || ed.pat >= NPAT || set.pattern % NPAT == ed.pat)
        return;
    set.pattern = ed.pat;
    pat_apply();
    set_dirty = 1u;
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static void ed_lane_turn(int32_t d)      /* SEL + SELECT: the accordion track in focus */
{
    ed.focus = (uint8_t)(((ed.focus - 1u + (d > 0 ? 1u : EF_N - 2u)) % (EF_N - 1u)) + 1u);
    if (ed_event_edit()) {
        int32_t i = ed.lvl >= ED_BAR ? ed_walk_ev(ed.pat, -1, 1) : ed_walk_pattern_ev(ed.pat, -1, 1);
        ed.ev = (int16_t)i;
        if (i >= 0) {
            ed.bar = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / ED_BAR_T);
            ed.step = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS % 16u);
        }
    }
    app_say("TRACK", ED_LANE[ed.focus]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

static uint8_t ed_cycle(uint8_t value, uint32_t n, int32_t d)
{
    int32_t next = ((int32_t)value + d) % (int32_t)n;
    return (uint8_t)(next < 0 ? next + (int32_t)n : next);
}

static void ed_chain_toggle(uint32_t pattern)
{
    uint32_t i;
    for (i = 0; i < ed.chain_len && ed.chain[i] != pattern; i++)
        ;
    if (i < ed.chain_len) {
        for (; i + 1u < ed.chain_len; i++)
            ed.chain[i] = ed.chain[i + 1u];
        ed.chain_len--;
    } else if (ed.chain_len < NPAT)
        ed.chain[ed.chain_len++] = (uint8_t)pattern;
    ed.route = ED_ROUTE_CUSTOM;
    ed.route_active = 1u;
    app_say("CHAIN", ed.chain_len ? "PATTERN ADDED" : "EMPTY");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ed_queue_pattern(uint32_t pattern)
{
    brk_status_t st;
    int32_t now;
    if (ed.queued == (int8_t)pattern) {
        ed.queued = -1;
        app_say("LAUNCH", "CANCELLED");
    } else {
        brk_status(&st);
        now = rc_tick(&st);
        ed.queued = (int8_t)pattern;
        if (now < 0 || ed.launch == ED_LAUNCH_NOW)
            ed.queue_at = now < 0 ? 0u : (uint32_t)now;
        else {
            uint32_t quantum = ed.launch == ED_LAUNCH_BEAT ? 4u * RC_TPS : ED_BAR_T;
            ed.queue_at = ((uint32_t)now / quantum + 1u) * quantum;
        }
        say_int("NEXT P", (int32_t)pattern + 1, ed.launch == ED_LAUNCH_NOW ? "NOW" :
                ed.launch == ED_LAUNCH_BEAT ? "BEAT" : "BAR");
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* the white keys: an item of the level; EVENT on a hit, its slice (stopped: heard) */
static void ed_key(uint32_t i, int down, int sel)
{
    if (ed.lvl == ED_SESSION && !down && ed.press_pat == (int8_t)i) {
        ed.press_pat = -1;
        return;
    }
    /* In SESSION the white keys retain their pattern 1-16 job at every zoom.
     * In closer pattern/bar views they can replace the selected slice. */
    if (ed.lvl != ED_SESSION && ed_event_edit() && ed_ev_ok() && ed_at(ed.pat, (uint32_t)ed.ev)->op == RC_KEY_DN) {
        rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        int u = ed_up(ed.pat, (uint32_t)ed.ev);
        if (!playing_now())
            brk_key((int)i, down);
        if (!down)
            return;
        e->a = (uint8_t)((e->a & 0xF0u) | i);
        if (u >= 0)
            ed_at(ed.pat, (uint32_t)u)->a = (uint8_t)(e->a & 15u);
        ed.slice = (uint8_t)i;
        rc_dirty = 1u;
        set_dirty = 1u;
        ed_say();
        return;
    }
    if (!down)
        return;
    if (ed.lvl == ED_SESSION) {
        ed.recit = 0u;
        if (sel) {
            ed_chain_toggle(i);
            return;
        }
        ed.pat = (uint8_t)i;
        ed.bar = 0u;
        ed.session_bar = (uint8_t)(i * RC_BARS_MAX);
        ed.hold = 1u;
        if (!rp.run) {
            ed.pat = (uint8_t)i;
            ed.hold = 1u;
            ed.ev = -1;
            if (ed_event_edit()) {
                int32_t e = ed_walk_pattern_ev(ed.pat, -1, 1);
                ed.ev = (int16_t)e;
                if (e >= 0) {
                    ed.bar = (uint8_t)(ed_at(ed.pat, (uint32_t)e)->t / ED_BAR_T);
                    ed.step = (uint8_t)(ed_at(ed.pat, (uint32_t)e)->t / RC_TPS % 16u);
                }
            }
            ed.queued = -1;
            set.pattern = (uint8_t)i;
            pat_apply();
            set_dirty = 1u;
            midi_send3(0xC0u, i, 0u, MO_PC);
            app_say("PATTERN", "SELECTED");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        }
        if (ed.loop_pat != (int8_t)i && i != set.pattern % NPAT)
            ed_queue_pattern(i);
        ed.press_pat = (int8_t)i;
        ed.press_at = plat_ms();
        ed.press_long = 0u;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    } else if (ed.lvl == ED_PATTERN) {
        if (i >= pat_bars(ed.pat)) {
            app_say("BAR", "PAST THE PATTERN'S END");
            return;
        }
        ed.bar = (uint8_t)i;
    } else if (ed.lvl == ED_BAR)
        ed.step = (uint8_t)i;
    else {                               /* EVENT, not on a hit: the bar's 16th, its first event */
        ed.step = (uint8_t)i;
        ed_into_event();
    }
    ed.hold = 1u;
    ed_say();
}

/* --- the knobs --- */
static const char *const ED_TOOL_S[4] = {"COPY", "CLR TRACK", "CLR PAT", "CLR SESSION"};
static const char *const ED_TOOL_P[5] = {"DOUBLE", "CLR TRACK", "CLR PAT", "BAKE QUANT", "COPY"};
/* the REC item (docs/PRD_TAKE_EDITOR.md 5.1): K1 SOURCE, K2 MODE, K3 LANES, K4 COUNT-IN */
static const char *const ED_REC_K[4] = {"SOURCE", "MODE", "LANES", "COUNT-IN"};
static const char *const ED_SRC[RS_N] = {"BOTH", "PANEL", "MIDI"}, *const ED_MODE[RM_N] = {"NEW", "MERGE", "REPLACE"};
static const char *const ED_COUNT[3] = {"OFF", "1 BAR", "2 BARS"};
static void ed_rec_value(int i, char *t)
{
    if (i == 0)
        text_cat(t, ED_SRC[set.rec_src % RS_N]);
    else if (i == 1)
        text_cat(t, ED_MODE[set.rec_mode % RM_N]);
    else if (i == 2) {
        if (set.rec_lanes == RL_ALL)
            text_cat(t, "ALL");
        else if (set.rec_lanes == RL_FOCUS)
            text_cat(t, "FOCUS");
        else if (set.rec_lanes == RL_FOCUS + RL_HITS)
            text_cat(t, "SLICES");
        else if (set.rec_lanes == RL_FOCUS + RL_PADS)
            text_cat(t, "FX PADS");
        else
            text_cat(t, "AUTOMATION");
    }
    else
        text_cat(t, ED_COUNT[set.rec_count % 3u]);
}
static void ed_rec_turn(int i, int32_t d)
{
    char t[48];
    if (i == 0)
        set.rec_src = (uint8_t)clamp((int32_t)set.rec_src + d, 0, RS_N - 1);
    else if (i == 1)
        set.rec_mode = (uint8_t)clamp((int32_t)set.rec_mode + d, 0, RM_N - 1);
    else if (i == 2)                     /* ALL, FOCUS, SLICES, FX PADS, AUTOMATION */
        set.rec_lanes = (uint8_t)clamp((int32_t)set.rec_lanes + d, 0, (int32_t)(RL_FOCUS + RL_LAYER));
    else
        set.rec_count = (uint8_t)clamp((int32_t)set.rec_count + d, 0, 2);
    set_dirty = 1u;
    t[0] = 0;
    ed_rec_value(i, t);
    app_say(ED_REC_K[i & 3], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static const char *ed_knob(uint32_t i)   /* the knob's name */
{
    int sel = !!(ui.btn & 1u << B_SEL);
    if (ed.lvl == ED_SESSION && ed.recit)
        return ED_REC_K[i & 3u];
    if (ed_event_edit()) {
        if (!ed_ev_ok())
            return i == 0u ? "ADD HIT" : "";
        {
            const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
            uint32_t l = ed_lane(e);
            uint32_t op = e->op & (uint8_t)~RC_FRESH;
            static const char *const KE[EF_N][4] = { {"", "", "", ""}, {"PAD", "NUDGE", "LENGTH", ""},
                                                     {"SLICE", "NUDGE", "LENGTH", ""},
                                                     {"PARAM", "NUDGE", "LENGTH", ""} };
            if (i == 2u && !ed_held(op))
                return "";
            if (i == 3u) {
                if (sel)
                    return "DEL/COPY";
                if (l == EF_SLICES && op == RC_KEY_DN)
                    return "VELOCITY";
                if (l == EF_AUTO && op >= RC_SET8 && op < RC_SET32)
                    return "VALUE";
                return "";
            }
            return KE[l][i & 3u];
        }
    }
    if (ed.lvl == ED_SESSION)
        return sel ? (i == 2u ? "TOOLS" : i == 3u ? "RUN" : "") :
               (const char *const[]) {"LAUNCH", "ROUTE", "LOOP", "FX"}[i & 3u];
    static const char *const K[ED_EVENT][4] = {{"QUANT", "NEXT", "", "TOOLS"}, {"BARS", "NEXT", "QUANT", "TOOLS"},
                                               {"SHIFT", "", "", ""}};
    if (ed.lvl == ED_BAR && i == 2u)
        return sel ? "CLEAR/COPY" : "";
    if (ed.lvl < ED_EVENT)
        return K[ed.lvl][i & 3u];
    return "";
}
static void ed_value(int i, char *t)     /* the knob's value */
{
    const pat_t *q = &pats.p[ed.pat];
    t[0] = 0;
    if (ed.lvl == ED_SESSION && ed.recit) {
        ed_rec_value(i, t);
        return;
    }
    if (ed.lvl == ED_SESSION && !ed_event_edit()) {
        static const char *const LAUNCH[ED_LAUNCH_N] = {"NOW", "BEAT", "BAR"};
        static const char *const ROUTE[ED_ROUTE_N] = {"ORDER", "LINKS", "CHAIN"};
        static const char *const LOOP[ED_LOOP_N] = {"1 BAR", "2 BARS", "4 BARS", "PATTERN"};
        if (ui.btn & 1u << B_SEL) {
            if (i == 2u)
                text_cat(t, ED_TOOL_S[ed.tool % 4u]);
            else if (i == 3u)
                text_cat(t, ED_TOOL_S[ed.tool % 4u]);
        } else if (i == 0u)
            text_cat(t, LAUNCH[ed.launch % ED_LAUNCH_N]);
        else if (i == 1u)
            text_cat(t, ROUTE[ed.route % ED_ROUTE_N]);
        else if (i == 2u)
            text_cat(t, LOOP[ed.loop_size % ED_LOOP_N]);
        else if (i == 3u) {
            int_text(ed.fx_amount, t);
            text_cat(t, "%");
        }
        return;
    }
    if ((ed.lvl == ED_SESSION || ed.lvl == ED_PATTERN) && !ed_event_edit()) {
        int k = ed.lvl == ED_SESSION ? (i == 0 ? 2 : i == 2 ? -1 : i) : i;   /* (SESSION: K1 is QUANT) */
        if (k == 0) {
            if (!q->bars)
                text_cat(t, "NONE");
            else {
                int_text(q->bars, t);
                text_cat(t, q->bars == 1u ? " BAR" : " BARS");
            }
        } else if (k == 1) {
            if (q->next >= NPAT)
                text_cat(t, "ITSELF");
            else {
                t[0] = 'P';
                int_text((int32_t)q->next + 1, t + 1);
            }
        } else if (k == 2) {
            int_text(q->quant, t);
            text_cat(t, "%");
        } else if (k == 3) {
            text_cat(t, ed.lvl == ED_SESSION ? ED_TOOL_S[ed.tool % 4u] : ED_TOOL_P[ed.tool % 5u]);
        }
        return;
    }
    if (ed.lvl == ED_BAR && !ed_event_edit()) {
        if (i == 0)
            text_cat(t, "L R");
        else if (i == 2)
            text_cat(t, "SEL: L R");
        return;
    }
    if (!ed_ev_ok()) {
        if (i == 0)
            text_cat(t, "SLICE ");
        if (i == 0)
            int_text((int32_t)ed.slice + 1, t + 6);
        return;
    }
    {
        const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        uint32_t op = e->op & (uint8_t)~RC_FRESH;
        int u = ed_up(ed.pat, (uint32_t)ed.ev);
        if (i == 0) {
            if (op == RC_PAD_DN)
                text_cat(t, e->a < BRK_NPADS ? PAD_NAME[e->a] : "?");
            else if (op == RC_KEY_DN)
                int_text((int32_t)(e->a & 15u) + 1, t);
            else if (op == RC_SHOT_DN || op == RC_CHROM_DN || op == RC_PFX) {
                t[0] = op == RC_PFX ? 'K' : 'S';
                int_text((int32_t)(e->a & 15u) + 1, t + 1);
            } else
                ed_name(ed.pat, t, e);
        } else if (i == 1) {             /* how far off its 16th (a 16th is 100 %) */
            int32_t x = ((int32_t)e->t - (int32_t)((e->t + RC_TPS / 2u) / RC_TPS * RC_TPS)) * 100 / (int32_t)RC_TPS;
            if (x > 0)
                text_cat(t, "+");
            int_text(x, t + text_len(t));
            text_cat(t, "%");
        } else if (i == 2 && u >= 0) {   /* held: in 16ths */
            tenths_text(((int32_t)ed_at(ed.pat, (uint32_t)u)->t - (int32_t)e->t) * 10 / (int32_t)RC_TPS, t);
            text_cat(t, " 16TH");
        } else if (i == 3 && op == RC_KEY_DN) {   /* VELOCITY: 1..16 (SEL: away, copied) */
            int_text((int32_t)ed_vel(e), t);
            text_cat(t, "/16");
        } else if (i == 3 && ed_lane(e) == EF_AUTO) {
            ed_name(ed.pat, t, e);
        } else if (i == 3)
            text_cat(t, "SEL: L R");
    }
}
static void ed_clear(uint32_t p)         /* a pattern's recording and its lanes away */
{
    pat_t *q = &pats.p[p];
    if (rp.on && set.pattern % NPAT == p)
        rp_give_back();
    rc_cut(p);
    q->bars = 0u;
    q->next = RC_SELF;
    q->flags = q->quant = 0u;
    q->lane[LANE_KICK] = q->lane[LANE_SNARE] = q->lane[LANE_HAT] = 0u;
}
static void ed_clear_track(uint32_t p, uint32_t track)
{
    uint32_t i = 0u;
    pat_t *q = &pats.p[p];
    if (rp.on && set.pattern % NPAT == p)
        rp_give_back();
    while (i < q->n) {
        rc_ev_t *e = ed_at(p, i);
        uint32_t len = rc_len(e), lane = ed_lane(e);
        if (lane && (track == EF_ALL || lane == track)) {
            int u = ed_up(p, i);
            if (u >= 0)
                rc_remove(p, (uint32_t)u, 1u);
            rc_remove(p, i, len);
        } else
            i += len;
    }
    ed.ev = -1;
    rc_dirty = 1u;
    set_dirty = 1u;
}
static void ed_clear_session(void)
{
    uint32_t p;
    if (rp.on)
        rp_give_back();
    for (p = 0; p < NPAT; p++)
        ed_clear(p);
    ed.pat = 0u;
    ed.bar = ed.step = 0u;
    ed.ev = -1;
    ed.recit = 0u;
    rc_dirty = 1u;
    set_dirty = 1u;
    pat_apply();
}
static void ed_tool(void)                /* SEL + K4 on SESSION or PATTERN: the tool picked, done */
{
    uint32_t p = ed.pat, i, k, n;
    pat_t *q = &pats.p[p];
    const char *tl = ed.lvl == ED_SESSION ? ED_TOOL_S[ed.tool % 4u] : ED_TOOL_P[ed.tool % 5u];
    uint32_t clear_tool = ed.lvl == ED_SESSION ? ed.tool == 1u ? 1u : ed.tool == 2u ? 2u : ed.tool == 3u ? 3u : 0u
                                               : ed.tool == 1u ? 1u : ed.tool == 2u ? 2u : 0u;
    if (clear_tool == 1u) {
        ed_clear_track(p, ed.focus);
        app_say("CLEAR", ED_LANE[ed.focus]);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    } else if (clear_tool == 2u) {
        ed_clear(p);
        pat_apply();
    } else if (clear_tool == 3u) {
        ed_clear_session();
        app_say("CLEAR", "SESSION");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    } else if (tl[0] == 'C') {           /* COPY: into the next empty pattern, chained after this one */
        uint32_t e = NPAT;
        for (k = 1u; k < NPAT && e >= NPAT; k++)
            if (!pats.p[(p + k) % NPAT].bars && !pats.p[(p + k) % NPAT].n)
                e = (p + k) % NPAT;
        if (!q->bars || e >= NPAT || pats.nev + q->n > RC_SLOTS) {
            app_warn("COPY", !q->bars ? "NOTHING RECORDED" : e >= NPAT ? "NO EMPTY PATTERN" : "RECORDING FULL");
            return;
        }
        pats.p[e] = *q;                  /* (its table entry, then its events appended) */
        pats.p[e].first = (uint16_t)pats.nev;
        pats.p[e].next = q->next >= NPAT ? (uint8_t)p : q->next;
        n = q->n;
        for (i = 0; i < n; i++)
            rc_ev[pats.nev + i] = rc_ev[q->first + i];
        pats.nev += n;
        q->next = (uint8_t)e;
        rc_dirty = 1u;
        say_int("COPIED TO P", (int32_t)e + 1, "");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        set_dirty = 1u;
        return;
    } else if (tl[0] == 'D') {           /* DOUBLE: the bars again after themselves */
        uint32_t span = pat_ticks(p), n0 = q->n;
        if (!q->bars || q->bars * 2u > RC_BARS_MAX || pats.nev + n0 > RC_SLOTS) {
            app_warn("DOUBLE", !q->bars ? "NOTHING RECORDED" : q->bars * 2u > RC_BARS_MAX ? "8 BARS AT MOST"
                                                                                           : "RECORDING FULL");
            return;
        }
        q->bars = (uint8_t)(q->bars * 2u);
        for (i = 0; i < n0; i += k) {    /* each event (an up too, a setting with its slots), span later, at the end */
            rc_ev_t s[3];
            k = rc_len(ed_at(p, i));
            if (ed_state(p, ed_at(p, i)))
                continue;
            for (n = 0; n < k; n++)
                s[n] = *ed_at(p, i + n);
            s[0].t = (uint16_t)(s[0].t + span);
            for (n = 0; n < k; n++)
                (void)rc_insert(p, q->n, s[n]);
        }
    } else {                             /* BAKE QUANT: the QUANT's times written in, QUANT back to 0 */
        int16_t dq[16 + NPFX + 16];
        for (i = 0; i < sizeof dq / sizeof dq[0]; i++)
            dq[i] = 0;
        for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
            rc_ev_t *e = ed_at(p, i);
            int s = e->op < RC_NOPS ? rc_hit_slot(e->op, e->a) : -1;
            if (s < 0)
                continue;
            if (ed_held(e->op)) {
                int32_t g = ((int32_t)e->t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS;
                dq[s] = (int16_t)((g - (int32_t)e->t) * q->quant / 100);
            }
            e->t = (uint16_t)clamp((int32_t)e->t + dq[s], 0, ed_lim(p));
        }
        q->quant = 0u;
        ed_sort(p);
    }
    rc_dirty = 1u;
    set_dirty = 1u;
    app_say(tl, "DONE");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ed_bar_tool(int32_t d)       /* SEL + K3 on BAR: left clears the bar (the lane in focus), right copies it
                                          * to the next */
{
    uint32_t p = ed.pat, i, b0 = (uint32_t)ed.bar * ED_BAR_T;
    if (d > 0 && (uint32_t)ed.bar + 1u >= pat_bars(p)) {
        app_warn("COPY", "THE PATTERN'S LAST BAR");
        return;
    }
    for (i = 0; i < pats.p[p].n;) {
        rc_ev_t *e = ed_at(p, i);
        if (e->t >= b0 + ED_BAR_T)
            break;
        if (e->t < b0 || !ed_shown(p, e)) {
            i += rc_len(e);
            continue;
        }
        if (d < 0)
            ed_drop(p, i);
        else {
            if (!ed_copy(p, i, (int32_t)ED_BAR_T)) {
                app_warn("COPY", "RECORDING FULL");
                break;
            }
            i += rc_len(e);
        }
    }
    set_dirty = 1u;
    app_say("BAR", d < 0 ? "CLEARED" : "COPIED");
}
static void ed_turn(int i, int32_t d)
{
    uint32_t p = ed.pat;
    pat_t *q = &pats.p[p];
    int sel = !!(ui.btn & 1u << B_SEL);
    char t[24];
    if (ed.lvl == ED_SESSION && ed.recit) {   /* (the REC item: recording or not) */
        ed_rec_turn(i, d);
        return;
    }
    if (rc.on) {
        app_warn("EDIT", "RECORDING: EDIT AFTER");
        return;
    }
    if (ed.lvl == ED_SESSION && !ed_event_edit()) {
        if (sel) {
            if (i == 2) {
                ed.tool = ed_cycle(ed.tool, 4u, d);
                ed_value(i, t);
                app_say("TOOLS", t);
            } else if (i == 3) {
                ed_tool();
                return;
            } else
                return;
        } else if (i == 0)
            ed.launch = ed_cycle(ed.launch, ED_LAUNCH_N, d);
        else if (i == 1) {
            ed.route = ed_cycle(ed.route, ED_ROUTE_N, d);
            ed.route_active = 1u;
        } else if (i == 2)
            ed.loop_size = ed_cycle(ed.loop_size, ED_LOOP_N, d);
        else if (i == 3) {
            ed.fx_amount = (uint8_t)clamp((int32_t)ed.fx_amount + 5 * d, 0, 100);
            brk_fx_set_wet_override((float)ed.fx_amount * 0.01f);
            ed.fx_applied = 1u;
        }
        if (!sel) {
            ed_value(i, t);
            app_say(ed_knob((uint32_t)i), t);
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if ((ed.lvl == ED_SESSION || ed.lvl == ED_PATTERN) && !ed_event_edit()) {
        int k = ed.lvl == ED_SESSION ? (i == 0 ? 2 : i == 2 ? -1 : i) : i;
        if (k < 0)
            return;
        if (k == 0) {                    /* BARS: 1, 2, 4, 8 (the events past the end kept, not played) */
            static const uint8_t B[4] = {1u, 2u, 4u, 8u};
            int32_t j = 0;
            while (j < 3 && B[j] < pat_bars(p))
                j++;
            if (!q->bars)
                rc_cut(p);
            q->bars = B[clamp(j + (d > 0 ? 1 : -1), 0, 3)];
            if (ed.bar >= q->bars)
                ed.bar = 0u;
        } else if (k == 1) {             /* NEXT: itself, P1 .. P16 */
            int32_t n = q->next >= NPAT ? -1 : q->next;
            n = clamp(n + d, -1, (int32_t)NPAT - 1);
            q->next = (uint8_t)(n < 0 ? RC_SELF : (uint32_t)n);
        } else if (k == 2)               /* QUANT, 5 % a detent */
            q->quant = (uint8_t)clamp((int32_t)q->quant + 5 * d, 0, 100);
        else if (sel) {                  /* SEL + K4: the tool, done */
            ed_tool();
            return;
        } else
            ed.tool = (uint8_t)((ed.tool + (d > 0 ? 1u : (ed.lvl == ED_SESSION ? 3u : 4u))) %
                                (ed.lvl == ED_SESSION ? 4u : 5u));
        set_dirty = 1u;
        rc_dirty = 1u;
    } else if (ed.lvl == ED_BAR && !ed_event_edit()) {
        if (i == 0) {                    /* SHIFT: the bar's events (the lane in focus) a 12th of a 16th a detent */
            uint32_t j, b0 = (uint32_t)ed.bar * ED_BAR_T;
            int32_t dt = d * (int32_t)(RC_TPS / 12u);
            for (j = 0; j < q->n; j += rc_len(ed_at(p, j))) {
                rc_ev_t *e = ed_at(p, j);
                int u;
                if (e->t < b0 || e->t >= b0 + ED_BAR_T || !ed_shown(p, e))
                    continue;
                u = ed_up(p, j);
                if (u >= 0)
                    ed_at(p, (uint32_t)u)->t = (uint16_t)clamp((int32_t)ed_at(p, (uint32_t)u)->t + dt, 0, ed_lim(p));
                e->t = (uint16_t)clamp((int32_t)e->t + dt, 0, ed_lim(p));
            }
            ed_sort(p);
        } else if (i == 2 && sel) {
            ed_bar_tool(d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        } else
            return;
        set_dirty = 1u;
    } else if (!ed_ev_ok()) {            /* an empty 16th: K1 adds a hit there (the slice used last) */
        int r;
        if (i || d < 0)
            return;
        r = ed_add(p, RC_KEY_DN, ed.slice, ((uint32_t)ed.bar * 16u + ed.step) * RC_TPS);
        if (r < 0) {
            app_warn("EDIT", "RECORDING FULL");
            return;
        }
        ed.ev = (int16_t)r;
        set_dirty = 1u;
        ed_say();
        return;
    } else {
        rc_ev_t *e = ed_at(p, (uint32_t)ed.ev);
        uint32_t op = e->op & (uint8_t)~RC_FRESH;
        uint32_t l = ed_lane(e);
        int u = ed_up(p, (uint32_t)ed.ev), r = ed.ev;
        if (i == 0 && (l == EF_SLICES || (l == EF_PADS && op == RC_PAD_DN))) {
            uint32_t a = e->a, lo = op == RC_PAD_DN ? BRK_NPADS - 1u : 15u;
            uint32_t m = op == RC_PAD_DN ? 0xFFu : 15u;
            a = (a & ~m) | (uint32_t)clamp((int32_t)(a & m) + d, 0, (int32_t)lo);
            e->a = (uint8_t)a;
            if (u >= 0)
                ed_at(p, (uint32_t)u)->a = (uint8_t)((ed_at(p, (uint32_t)u)->a & ~m) | (a & m));
            if (op == RC_KEY_DN) {
                ed.slice = (uint8_t)(a & 15u);
                if (!playing_now()) {    /* (stopped: heard) */
                    brk_key((int)(a & 15u), 1);
                    brk_key((int)(a & 15u), 0);
                }
            }
            r = ed_find(p, e);
            rc_dirty = 1u;
        } else if (i == 1) {             /* NUDGE (SHIFT): a 12th of a 16th a detent; SEL: onto the 16th */
            int32_t dt = d * (int32_t)(RC_TPS / 12u);
            if (sel)
                dt = ((int32_t)e->t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS - (int32_t)e->t;
            r = ed_shift(p, (uint32_t)ed.ev, dt, -1);
        } else if (i == 2 && u >= 0) {   /* LENGTH: a 12th of a 16th a detent */
            int32_t l = (int32_t)ed_at(p, (uint32_t)u)->t - (int32_t)e->t + d * (int32_t)(RC_TPS / 12u);
            r = ed_shift(p, (uint32_t)ed.ev, 0, clamp(l, 1, (int32_t)ED_BAR_T * 8));
        } else if (i == 3 && op == RC_KEY_DN && !sel) {   /* VELOCITY: a 16th of full a detent */
            uint32_t v = (uint32_t)clamp((int32_t)ed_vel(e) + d, 1, 16);
            e->a = (uint8_t)((e->a & 15u) | (16u - v) << 4);
            if (!playing_now()) {        /* (stopped: heard) */
                brk_key_vel((int)(e->a & 15u), 1, v);
                brk_key((int)(e->a & 15u), 0);
            }
            rc_dirty = 1u;
        } else if (i == 3 && l == EF_AUTO && !sel) {   /* VALUE: a byte's setting up or down */
            if (op >= RC_SET8 && op < RC_SET32) {
                rc_ev_t *v = ed_at(p, (uint32_t)ed.ev + 1u);
                v->t = (uint16_t)clamp((int32_t)v->t + d, 0, 255);
                rc_dirty = 1u;
            } else
                return;
        } else if (i == 3 && sel) {      /* SEL + K4: left away, right copied to the next 16th */
            if (d < 0) {
                int32_t removed = ed.ev;
                ed_drop(p, (uint32_t)ed.ev);
                if (ed.lvl == ED_EVENT)
                    ed_into_event();
                else {
                    r = ed.lvl >= ED_BAR ? ed_walk_ev(p, removed - 1, 1) : ed_walk_pattern_ev(p, removed - 1, 1);
                    if (r < 0)
                        r = ed.lvl >= ED_BAR ? ed_walk_ev(p, (int32_t)q->n, -1) :
                            ed_walk_pattern_ev(p, (int32_t)q->n, -1);
                    ed.ev = (int16_t)r;
                    if (r >= 0) {
                        ed.bar = (uint8_t)(ed_at(p, (uint32_t)r)->t / ED_BAR_T);
                        ed.step = (uint8_t)(ed_at(p, (uint32_t)r)->t / RC_TPS % 16u);
                    }
                }
                r = ed.ev;
                app_say("EVENT", "DELETED");
            } else if (!ed_copy(p, (uint32_t)ed.ev, (int32_t)RC_TPS))
                app_warn("COPY", "NO ROOM");
            else
                app_say("EVENT", "COPIED");
            set_dirty = 1u;
            ed.ev = (int16_t)r;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        } else
            return;
        ed.ev = (int16_t)r;
        if (r >= 0)
            ed.step = (uint8_t)(ed_at(p, (uint32_t)r)->t / RC_TPS % 16u);
        set_dirty = 1u;
    }
    ed_value(i, t);
    app_say(ed_knob((uint32_t)i), t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* --- the zoomed three-track roll; SUPER uses the header and tab row too. --- */
#define ED_TRACK_TOP (ed_superzoom() ? 0 : 45)
#define ED_TRACK_BOTTOM (ed_superzoom() ? 212 : 190)
#define ED_TRACK_HEAD_OPEN 14
#define ED_TRACK_HEAD_CLOSED 10
#define ED_TRACK_BODY (ED_TRACK_BOTTOM - ED_TRACK_TOP - ED_TRACK_HEAD_OPEN - 2 * ED_TRACK_HEAD_CLOSED)
#define ED_GRID_X 34
#define ED_GRID_W 200
#define ED_OV_X 20
#define ED_OV_W 214
#define ED_OV_HEAD 14
#define ED_OV_GAP 4
static const char *const ED_OV_LANE[EF_N] = {"ALL", "FX", "SL", "AUTO"};
enum { EA_BREAK, EA_TEMPO, EA_FX, EA_PADS, EA_SLICES, EA_FILTER, EA_GEN, EA_LAYER, EA_OTHER, EA_N };
static const char *const ED_AUTO_NAME[EA_N] = {"BREAK", "TEMPO", "FX", "FX PADS", "SLICES", "FILTER", "GEN", "LAYER", "OTHER"};

/* 3x5 labels keep all 16 piano-roll rows legible in the FM-1's 240-pixel screen. */
static void ed_micro_text(int32_t x, int32_t y, const char *s, uint16_t c)
{
    static const uint8_t G[36][5] = {
        {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1},
        {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7}, {7, 1, 2, 2, 2}, {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7},
        {2, 5, 7, 5, 5}, {6, 5, 6, 5, 6}, {3, 4, 4, 4, 3}, {6, 5, 5, 5, 6}, {7, 4, 6, 4, 7},
        {7, 4, 6, 4, 4}, {3, 4, 5, 5, 3}, {5, 5, 7, 5, 5}, {7, 2, 2, 2, 7}, {1, 1, 1, 5, 7},
        {5, 5, 6, 5, 5}, {4, 4, 4, 4, 7}, {5, 7, 7, 5, 5}, {5, 7, 7, 7, 5}, {2, 5, 5, 5, 2},
        {6, 5, 6, 4, 4}, {2, 5, 5, 7, 3}, {6, 5, 6, 5, 5}, {3, 4, 2, 1, 6}, {7, 2, 2, 2, 2},
        {5, 5, 5, 5, 7}, {5, 5, 5, 5, 2}, {5, 5, 7, 7, 5}, {5, 5, 2, 5, 5}, {5, 5, 2, 2, 2},
        {7, 1, 2, 4, 7}};
    for (; *s; s++, x += 4) {
        uint32_t i, row, col;
        unsigned char ch = (unsigned char)*s;
        if (ch >= '0' && ch <= '9')
            i = ch - '0';
        else if (ch >= 'A' && ch <= 'Z')
            i = 10u + ch - 'A';
        else
            continue;
        for (row = 0; row < 5u; row++)
            for (col = 0; col < 3u; col++)
                if (G[i][row] & (1u << (2u - col)))
                    cv_rect(x + (int32_t)col, y + (int32_t)row, 1, 1, c);
    }
}

/* EDIT track identity uses the five fixed CHOPPAH accents. Keep these independent of pack themes so roles and
 * automation lanes stay recognizable from one break to the next. */
static uint16_t ed_row_color(uint32_t row)
{
    static const uint16_t BRAND[5] = {
        RGB(244, 181, 68), /* #F4B544 */ RGB(228, 119, 85), /* #E47755 */ RGB(121, 183, 162), /* #79B7A2 */
        RGB(109, 159, 196), /* #6D9FC4 */ RGB(165, 140, 203) /* #A58CCB */
    };
    return BRAND[row % 5u];
}
static uint16_t ed_row_ink(uint16_t c) { return rgb_mix(c, C_WHITE, 48u); }
static uint16_t ed_wave_ink(uint16_t c)
{
    uint32_t r = 31u - ((c >> 11) & 31u), g = 63u - ((c >> 5) & 63u), b = 31u - (c & 31u);
    uint16_t opposite = (uint16_t)((r << 11) | (g << 5) | b);
    return rgb_mix(opposite, C_WHITE, 32u); /* complementary bar color, lifted slightly against the black grid */
}
static uint16_t ed_pad_color(uint32_t pad)
{
    static const uint8_t GROUP_HUE[4] = {0u, 2u, 4u, 3u}; /* each four-pad group keeps one distinct accent */
    return ed_row_color(GROUP_HUE[(pad / 4u) & 3u]);
}
static uint16_t ed_auto_color(uint32_t row)
{
    /* Spread the warmer accents apart; FILTER and GEN are deliberately easy to tell apart. */
    static const uint8_t HUE[EA_N] = {0u, 2u, 1u, 3u, 4u, 0u, 2u, 1u, 3u};
    return ed_row_color(HUE[row % EA_N]);
}
static uint32_t ed_slice_roles(uint32_t slice) { return roles_now[slice] & ((1u << N_ROLES) - 1u); }
static uint16_t ed_role_color(uint32_t role)
{
    static const uint8_t ROW[N_ROLES] = {0u, 3u, 2u, 4u}; /* KICK amber, SNARE blue, HAT green, PERC purple */
    return ed_row_color(ROW[role % N_ROLES]);
}
static uint16_t ed_slice_color(uint32_t slice)
{
    uint32_t r, n = 0u, roles = ed_slice_roles(slice);
    uint16_t c = C_GRAY;
    for (r = 0; r < N_ROLES; r++)
        if (roles >> r & 1u)
            c = n++ ? rgb_mix(c, ed_role_color(r), 128u) : ed_role_color(r);
    return n ? c : C_GRAY;
}
static void ed_slice_label(int32_t x, int32_t y, uint32_t slice)
{
    static const char *const NAME[N_ROLES] = {"KICK", "SNARE", "HAT", "PERC"};
    static const char TAG[N_ROLES] = {'K', 'S', 'H', 'P'};
    uint32_t r, roles = ed_slice_roles(slice), n = 0u, only = 0u;
    for (r = 0; r < N_ROLES; r++)
        if (roles >> r & 1u) {
            n++;
            only = r;
        }
    if (n == 1u) {
        ed_micro_text(x, y, NAME[only], ed_row_ink(ed_role_color(only)));
    } else if (n > 1u) {
        for (r = 0; r < N_ROLES; r++)
            if (roles >> r & 1u) {
                char tag[2] = {TAG[r], 0};
                ed_micro_text(x, y, tag, ed_row_ink(ed_role_color(r)));
                x += 5;
            }
    }
}

static int32_t ed_track_head(uint32_t track) { return track == ed.focus ? ED_TRACK_HEAD_OPEN : ED_TRACK_HEAD_CLOSED; }
static void ed_track_geo(uint32_t track, int32_t *head_y, int32_t *body_y)
{
    uint32_t k;
    *head_y = ED_TRACK_TOP;
    for (k = 1u; k < track; k++) {
        *head_y += ed_track_head(k);
        if (k == ed.focus)
            *head_y += ED_TRACK_BODY;
    }
    *body_y = *head_y + ed_track_head(track);
}
static void ed_row_geo(int32_t gy, int32_t gh, uint32_t row, uint32_t count, int32_t *y, int32_t *h)
{
    int32_t y0 = gy + (int32_t)(row * (uint32_t)gh / count);
    int32_t y1 = gy + (int32_t)((row + 1u) * (uint32_t)gh / count);
    *y = y0;
    *h = y1 - y0;
}
static uint32_t ed_view_base_span(uint32_t p) { return ed.lvl >= ED_BAR ? ED_BAR_T : pat_ticks(p); }
static uint32_t ed_view_base_lo(void) { return ed.lvl >= ED_BAR ? (uint32_t)ed.bar * ED_BAR_T : 0u; }
static uint32_t ed_view_span(uint32_t p)
{
    uint32_t span = ed_view_base_span(p), zoom;
    if (ed.lvl == ED_SESSION) {
        if (ed.zoom < 4u)
            return pat_ticks(p);
        zoom = ed.zoom - 4u;
    } else
        zoom = ed.zoom;
    while (zoom-- && span > RC_TPS)
        span = (span + 1u) / 2u;
    return span < RC_TPS ? RC_TPS : span;
}
static uint32_t ed_view_lo(uint32_t p, const brk_status_t *st)
{
    uint32_t span = ed_view_span(p), base = ed_view_base_lo();
    uint32_t end = base + ed_view_base_span(p), anchor = base;
    int event_anchor = ed_event_edit() && ed_ev_ok();
    if (event_anchor)
        anchor = ed_at(p, (uint32_t)ed.ev)->t;
    else if (ed.lvl == ED_PATTERN)
        anchor = (uint32_t)ed.bar * ED_BAR_T + ED_BAR_T / 2u;
    else if (rp.run && !ed.hold && set.pattern % NPAT == p) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        if (now >= 0)
            anchor = (uint32_t)now;
    } else if (ed.lvl == ED_EVENT && ed_ev_ok())
        anchor = ed_at(p, (uint32_t)ed.ev)->t;
    else
        anchor += (uint32_t)ed.step * RC_TPS + RC_TPS / 2u;
    if (span >= end - base)
        return base;
    anchor = anchor > span / 2u ? anchor - span / 2u : base;
    if (anchor < base)
        anchor = base;
    if (anchor + span > end)
        anchor = end - span;
    if (!event_anchor)
        anchor = (anchor / RC_TPS) * RC_TPS;
    return anchor < base ? base : anchor;
}
static uint32_t ed_zoom_max(void)
{
    uint32_t span = ed_view_base_span(ed.pat), n = ed.lvl == ED_SESSION ? 4u : 0u;
    while (span > RC_TPS) {
        span = (span + 1u) / 2u;
        n++;
    }
    return n;
}
static int ed_superzoom(void) { return ed.zoom > ed_zoom_max(); }
static void ed_zoom_name(char *t)
{
    uint32_t span;
    t[0] = 0;
    if (ed_superzoom()) {
        text_cat(t, "SUPER");
        return;
    }
    if (ed.lvl == ED_SESSION && ed.zoom < 4u) {
        uint32_t bars = 128u >> ed.zoom;
        int_text((int32_t)bars, t);
        text_cat(t, " BARS");
        if (ed.zoom) {
            uint32_t pages = 128u / bars;
            text_cat(t, " ");
            int_text((int32_t)(ed.session_bar / bars) + 1, t + text_len(t));
            text_cat(t, "/");
            int_text((int32_t)pages, t + text_len(t));
        }
        return;
    }
    span = ed_view_span(ed.pat);
    if (span >= ED_BAR_T) {
        int_text((int32_t)(span / ED_BAR_T), t);
        text_cat(t, span == ED_BAR_T ? " BAR" : " BARS");
    } else {
        text_cat(t, "1/");
        int_text((int32_t)(ED_BAR_T / span), t + 2);
        text_cat(t, " BAR");
    }
}
static void ed_zoom_turn(int32_t d)
{
    uint8_t zoom;
    int was_edit, now_edit, i;
    char t[24];
    if (!d || (ed.lvl == ED_SESSION && ed.recit))
        return;
    was_edit = ed_event_edit();
    zoom = (uint8_t)clamp((int32_t)ed.zoom + d, 0, (int32_t)ed_zoom_max() + 1);
    if (zoom == ed.zoom)
        return;
    ed.zoom = zoom;
    if (ed.lvl == ED_SESSION && ed.zoom >= 4u && ed.focus == EF_ALL)
        ed.focus = EF_SLICES;           /* opening the pattern needs one accordion track to show its timeline */
    now_edit = ed_event_edit();
    if (!was_edit && now_edit) {
        ed.hold = 1u;
        i = ed.lvl >= ED_BAR ? ed_walk_ev(ed.pat, -1, 1) : ed_walk_pattern_ev(ed.pat, -1, 1);
        ed.ev = (int16_t)i;
        if (i >= 0) {
            ed.bar = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / ED_BAR_T);
            ed.step = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS % 16u);
        }
    } else if (was_edit && !now_edit) {
        ed.ev = -1;
        ed.hold = 0u;
    }
    if (was_edit != now_edit)
        app_say("SELECT", now_edit ? "EVENT EDIT" : "NAVIGATION");
    else {
        ed_zoom_name(t);
        app_say("ZOOM", t);
    }
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static int32_t ed_x_at(int32_t t, uint32_t lo, uint32_t span)
{
    return ED_GRID_X + ((t - (int32_t)lo) * ED_GRID_W) / (int32_t)span;
}
static uint32_t ed_auto_row(const rc_ev_t *e)
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH, o;
    if (op == RC_HALF || op == RC_JOG || op == RC_ROLE)
        return EA_OTHER;
    if (op == RC_LOOP || op == RC_SHOT_DN || op == RC_SHOT_UP || op == RC_CHROM_DN || op == RC_CHROM_UP)
        return EA_LAYER;
    if (op < RC_SET8)
        return EA_OTHER;
    o = ed_setting_off(e);
    if (o == offsetof(settings_t, brk) || (o >= offsetof(settings_t, split) && o < offsetof(settings_t, split_rsv)))
        return EA_BREAK;
    if (o >= offsetof(settings_t, tempo_x10) && o < offsetof(settings_t, tempo_x10) + sizeof set.tempo_x10)
        return EA_TEMPO;
    if (o == offsetof(settings_t, gate) || o == offsetof(settings_t, fx) + offsetof(brk_fx_t, dj))
        return EA_FILTER;
    if ((o >= offsetof(settings_t, fx) && o < offsetof(settings_t, fx) + sizeof set.fx) ||
        (o >= offsetof(settings_t, fx_ext) && o < offsetof(settings_t, fx_ext) + sizeof set.fx_ext) ||
        (o >= offsetof(settings_t, mbc) && o < offsetof(settings_t, mbc) + sizeof set.mbc) ||
        (o >= offsetof(settings_t, mbc_ext) && o < offsetof(settings_t, mbc_ext) + sizeof set.mbc_ext) ||
        (o >= offsetof(settings_t, fxx) && o < offsetof(settings_t, fxx) + sizeof set.fxx) ||
        (o >= offsetof(settings_t, fxx_ext) && o < offsetof(settings_t, fxx_ext) + sizeof set.fxx_ext))
        return EA_FX;
    if ((o >= offsetof(settings_t, pads) && o < offsetof(settings_t, pads) + sizeof set.pads) ||
        (o >= offsetof(settings_t, pfx) && o < offsetof(settings_t, pfx) + sizeof set.pfx) ||
        (o >= offsetof(settings_t, pfxx) && o < offsetof(settings_t, pfxx) + sizeof set.pfxx))
        return EA_PADS;
    if ((o >= offsetof(settings_t, keys) && o < offsetof(settings_t, keys) + sizeof set.keys) ||
        (o >= offsetof(settings_t, slx) && o < offsetof(settings_t, slx) + sizeof set.slx))
        return EA_SLICES;
    if (o >= offsetof(settings_t, gen) && o < offsetof(settings_t, gen) + sizeof set.gen)
        return EA_GEN;
    return EA_OTHER;
}
static void ed_track_summary(uint32_t p, uint32_t track, char *t)
{
    uint32_t i, n = 0u, slices = 0u, pads = 0u, auto_mask = 0u, k, shown = 0u, pad_count = 0u, auto_count = 0u;
    const pat_t *q = &pats.p[p];
    t[0] = 0;
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t lane = ed_lane(e), op = e->op & (uint8_t)~RC_FRESH;
        if (ed_state(p, e) || lane != track)
            continue;
        n++;
        if (track == EF_SLICES && op == RC_KEY_DN)
            slices |= 1u << (e->a & 15u);
        else if (track == EF_PADS && (op == RC_PAD_DN || op == RC_PFX))
            pads |= 1u << (e->a & 15u);
        else if (track == EF_AUTO)
            auto_mask |= 1u << ed_auto_row(e);
    }
    int_text((int32_t)n, t);
    text_cat(t, track == EF_AUTO ? " CHANGES" : " EVENTS");
    if (track == EF_SLICES) {
        for (k = 0; k < 16u; k++)
            shown += (slices >> k) & 1u;
        text_cat(t, " / ");
        int_text((int32_t)shown, t + text_len(t));
        text_cat(t, " SLICES");
    } else if (track == EF_PADS) {
        for (k = 0; k < NPFX; k++)
            pad_count += (pads >> k) & 1u;
        text_cat(t, " / ");
        for (k = 0; k < NPFX && shown < 2u; k++)
            if (pads >> k & 1u) {
                if (shown++)
                    text_cat(t, " ");
                text_cat(t, PAD_NAME[k]);
            }
        if (!shown)
            text_cat(t, "NO PADS");
        if (pad_count > 2u)
            text_cat(t, " +");
    } else {
        for (k = 0; k < EA_N; k++)
            auto_count += (auto_mask >> k) & 1u;
        for (k = 0; k < EA_N && shown < 2u; k++)
            if (auto_mask >> k & 1u) {
                text_cat(t, " / ");
                text_cat(t, ED_AUTO_NAME[k]);
                shown++;
            }
        if (shown == 0u)
            text_cat(t, " / NO MOVES");
        else if (auto_count > 2u)
            text_cat(t, " +");
    }
}
static void ed_draw_header(uint32_t p, uint32_t track)
{
    int32_t y, body, h = ed_track_head(track);
    char t[48];
    char lane[20];
    const char *label = ED_LANE[track];
    ed_track_geo(track, &y, &body);
    ed_track_summary(p, track, t);
    if (ed_superzoom() && track == ed.focus) {
        lane[0] = 0;
        text_cat(lane, ED_LANE[track]);
        text_cat(lane, " EDIT");
        label = lane;                   /* the selected lane header keeps event-edit mode visible in SUPERZOOM */
    }
    cv_rect(4, y, 232, h - 1, track == ed.focus ? C_BLOCK_HI : C_BLOCK);
    if (track == ed.focus) {
        cv_text(9, y + 1, &FONT_T, label, C_BLACK);
        cv_text(230 - text_w(&FONT_T, t), y + 1, &FONT_T, t, C_BLACK);
    } else {
        ed_micro_text(9, y + (h - 5) / 2, ED_LANE[track], C_GRAY);
        ed_micro_text(230 - (int32_t)(text_len(t) * 4u), y + (h - 5) / 2, t, C_DIM);
    }
    if (track == ed.focus)
        cv_frame(4, y, 232, h - 1, C_WHITE);
    (void)body;
}
static void ed_draw_time_base(const brk_status_t *st, uint32_t p, int32_t body_y, int32_t body_h,
                              int32_t *grid_y, int32_t *grid_h, uint32_t *lo, uint32_t *span)
{
    uint32_t i, steps, bars, first_bar;
    int32_t x;
    *span = ed_view_span(p);
    *lo = ed_view_lo(p, st);
    *grid_y = body_y + 8;
    *grid_h = body_h - 8;
    cv_rect(4, body_y, 232, body_h, C_BLACK);
    cv_rect(4, body_y, 232, 8, C_BLACK);
    cv_rect(ED_GRID_X, *grid_y, ED_GRID_W, *grid_h, C_BLACK);
    steps = *span / RC_TPS;
    if (!steps)
        steps = 1u;
    for (i = 0; i <= steps; i++) {
        x = ED_GRID_X + (int32_t)(i * ED_GRID_W / steps);
        uint32_t tick = *lo + i * RC_TPS;
        uint16_t color = tick % ED_BAR_T == 0u ? C_LINE : tick % (4u * RC_TPS) == 0u ? C_BLOCK : C_BLACK;
        cv_rect(x, *grid_y, 1, *grid_h, color);
    }
    first_bar = *lo / ED_BAR_T;
    bars = (*lo + *span - 1u) / ED_BAR_T - first_bar + 1u;
    if (ED_GRID_W * ED_BAR_T / *span >= 16u) {
        for (i = 0; i < bars; i++) {
            char label[4] = {'B', 0, 0, 0};
            int32_t x0 = ed_x_at((int32_t)((first_bar + i) * ED_BAR_T), *lo, *span);
            if (x0 < ED_GRID_X)
                x0 = ED_GRID_X;
            int_text((int32_t)(first_bar + i + 1u), label + 1);
            ed_micro_text(x0 + 2, body_y + 1, label, C_GRAY);
        }
    } else {
        char label[12] = "BAR ";
        int_text((int32_t)first_bar + 1, label + 4);
        ed_micro_text(ED_GRID_X + 2, body_y + 1, label, C_GRAY);
    }
    if (ed.lvl == ED_PATTERN) {
        uint32_t a = (uint32_t)ed.bar * ED_BAR_T, b = a + ED_BAR_T;
        if (a < *lo + *span && b > *lo) {
            int32_t x0 = ed_x_at((int32_t)(a < *lo ? *lo : a), *lo, *span);
            int32_t x1 = ed_x_at((int32_t)(b > *lo + *span ? *lo + *span : b), *lo, *span);
            cv_frame(x0, *grid_y, x1 - x0 > 1 ? x1 - x0 : 2, *grid_h, C_WHITE);
        }
    } else if (ed.lvl >= ED_BAR) {
        uint32_t a = (uint32_t)ed.bar * ED_BAR_T + (uint32_t)ed.step * RC_TPS;
        int32_t x0 = ed_x_at((int32_t)(a < *lo ? *lo : a), *lo, *span);
        int32_t x1 = ed_x_at((int32_t)(a + RC_TPS > *lo + *span ? *lo + *span : a + RC_TPS), *lo, *span);
        if (a < *lo + *span && a + RC_TPS > *lo)
            cv_frame(x0, *grid_y, x1 - x0 > 1 ? x1 - x0 : 2, *grid_h, C_WHITE);
    }
}
static void ed_draw_playhead(const brk_status_t *st, uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    int32_t now = rp.run && set.pattern % NPAT == p ? rc_tick(st) - (int32_t)rp.t0 : -1;
    if (now >= (int32_t)lo && (uint32_t)now < lo + span)
        cv_rect(ed_x_at(now, lo, span), gy, 1, gh, th_warn);
}
static void ed_draw_pads(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint32_t i;
    int32_t row_h, y;
    const pat_t *q = &pats.p[p];
    for (i = 0; i < NPFX; i++) {
        uint16_t c = ed_pad_color(i);
        ed_row_geo(gy, gh, i, NPFX, &y, &row_h);
        ed_micro_text(3, y + (row_h - 5) / 2, PAD_NAME[i], ed_row_ink(c));
    }
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, pad;
        int32_t x0, x1, by, rh;
        int u;
        if (ed_state(p, e) || (op != RC_PAD_DN && op != RC_PFX))
            continue;
        pad = e->a & 15u;
        if (pad >= NPFX)
            continue;
        x0 = ed_x_at(e->t, lo, span);
        ed_row_geo(gy, gh, pad, NPFX, &by, &rh);
        rh -= 2;
        u = op == RC_PAD_DN ? ed_up(p, i) : -1;
        x1 = u >= 0 ? ed_x_at(ed_at(p, (uint32_t)u)->t, lo, span) : x0 + 2;
        if (x1 <= x0)
            x1 = x0 + 2;
        if (x0 < ED_GRID_X)
            x0 = ED_GRID_X;
        if (x1 > ED_GRID_X + ED_GRID_W)
            x1 = ED_GRID_X + ED_GRID_W;
        if (x0 >= ED_GRID_X + ED_GRID_W || x1 <= ED_GRID_X)
            continue;
        cv_rect(x0, by + 1, x1 - x0, rh > 2 ? rh : 2,
                (ed_event_edit() && (int32_t)i == ed.ev) ? C_WHITE : op == RC_PFX ? ed_row_ink(ed_pad_color(pad)) : ed_pad_color(pad));
    }
}
static void ed_draw_slices(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint8_t wave_max[BLK_N];
    uint8_t row_of[16], row_slice[16];
    uint32_t i, visible = 0u, active = 0u, rows = 0u;
    int32_t row_h, y;
    const pat_t *q = &pats.p[p];
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, slice;
        if (ed_state(p, e) || op != RC_KEY_DN)
            continue;
        slice = e->a & 15u;
        active |= 1u << slice;
        if (!rp.run) {
            int u = ed_up(p, i);
            uint32_t end = u >= 0 ? ed_at(p, (uint32_t)u)->t : e->t + 1u;
            if (end <= e->t)
                end = e->t + 1u;
            if (e->t < lo + span && end > lo)
                visible |= 1u << slice;
        }
    }
    if (span <= ED_BAR_T && !rp.run && visible)
        active = visible;               /* stopped close-up: rows with no visible hits fold away */
    if (span > ED_BAR_T || !active)
        active = 0xFFFFu;                /* wide/empty views keep the full slice map available */
    for (i = 0; i < 16u; i++)
        row_of[i] = 0xFFu;
    for (i = 16u; i-- > 0u;)
        if (active & (1u << i)) {
            row_of[i] = (uint8_t)rows;
            row_slice[rows++] = (uint8_t)i;
        }
    for (i = 0; i < BLK_N; i++) {
        uint32_t c;
        wave_max[i] = 1u;
        for (c = 0; i < blk_n && c < BLK_W; c++)
            if (blk_px[i][c] > wave_max[i])
                wave_max[i] = blk_px[i][c];
    }
    for (i = 0; i < rows; i++) {
        uint32_t slice = row_slice[i];
        ed_row_geo(gy, gh, i, rows, &y, &row_h);
        ed_slice_label(3, y + (row_h - 5) / 2, slice);
    }
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, slice;
        int32_t x0, x1, row, row_y, row_h;
        int u;
        uint16_t color, wave_ink;
        if (ed_state(p, e) || op != RC_KEY_DN)
            continue;
        slice = e->a & 15u;
        if (row_of[slice] == 0xFFu)
            continue;
        row = row_of[slice];
        x0 = ed_x_at(e->t, lo, span);
        u = ed_up(p, i);
        x1 = u >= 0 ? ed_x_at(ed_at(p, (uint32_t)u)->t, lo, span) : x0 + 2;
        if (x1 <= x0)
            x1 = x0 + 2;
        if (x0 < ED_GRID_X)
            x0 = ED_GRID_X;
        if (x1 > ED_GRID_X + ED_GRID_W)
            x1 = ED_GRID_X + ED_GRID_W;
        if (x0 >= ED_GRID_X + ED_GRID_W || x1 <= ED_GRID_X)
            continue;
        ed_row_geo(gy, gh, (uint32_t)row, rows, &row_y, &row_h);
        color = ed_event_edit() && (int32_t)i == ed.ev ? C_WHITE : ed_slice_color(slice);
        cv_rect(x0, row_y + 1, x1 - x0, row_h > 2 ? row_h - 1 : 1, color);
        if (span <= ED_BAR_T && x1 - x0 >= 8 && row_h >= 4 && slice < blk_n) {
            wave_ink = ed_wave_ink(ed_slice_color(slice)); /* complement of the brand-color bar, clear over black */
            for (int32_t wx = x0 + 1; wx < x1 - 1; wx++) {
                uint32_t qx = (uint32_t)(wx - x0) * BLK_W / (uint32_t)(x1 - x0);
                int32_t amp = (int32_t)blk_px[slice][qx] * (row_h - 2) / wave_max[slice];
                if (amp < 1)
                    amp = 1;
                cv_rect(wx, row_y + (row_h - amp) / 2, 1, amp, wave_ink);
            }
        }
    }
}
static void ed_draw_auto(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint32_t i;
    int32_t row_h, y;
    const pat_t *q = &pats.p[p];
    for (i = 0; i < EA_N; i++) {
        uint16_t c = ed_auto_color(i);
        ed_row_geo(gy, gh, i, EA_N, &y, &row_h);
        ed_micro_text(2, y + (row_h - 5) / 2, ED_AUTO_NAME[i], ed_row_ink(c));
    }
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, row = ed_auto_row(e);
        int32_t x0, x1, yy, rh;
        int u;
        if (ed_state(p, e) || ed_lane(e) != EF_AUTO || op == RC_SHOT_UP || op == RC_CHROM_UP)
            continue;
        x0 = ed_x_at(e->t, lo, span);
        u = ed_held(op) ? ed_up(p, i) : -1;
        x1 = u >= 0 ? ed_x_at(ed_at(p, (uint32_t)u)->t, lo, span) : x0 + 2;
        if (x1 <= x0)
            x1 = x0 + 2;
        if (x0 < ED_GRID_X)
            x0 = ED_GRID_X;
        if (x1 > ED_GRID_X + ED_GRID_W)
            x1 = ED_GRID_X + ED_GRID_W;
        if (x0 >= ED_GRID_X + ED_GRID_W || x1 <= ED_GRID_X)
            continue;
        ed_row_geo(gy, gh, row, EA_N, &yy, &rh);
        yy++;
        rh -= 2;
        cv_rect(x0, yy, x1 - x0, rh > 2 ? rh : 2,
                (ed_event_edit() && (int32_t)i == ed.ev) ? C_WHITE : ed_auto_color(row));
    }
}
static int ed_overview_event(uint32_t p, const rc_ev_t *e, uint32_t *track, uint32_t *subrow, uint16_t *color)
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH, lane = ed_lane(e);
    if (ed_state(p, e))
        return 0;
    if (lane == EF_SLICES && op == RC_KEY_DN) {
        uint32_t slice = e->a & 15u;
        *track = lane;
        *subrow = 15u - slice;
        *color = ed_slice_color(slice);
    } else if (lane == EF_PADS && (op == RC_PAD_DN || op == RC_PFX)) {
        uint32_t pad = e->a & 15u;
        *track = lane;
        *subrow = pad;
        *color = ed_pad_color(pad);
    } else if (lane == EF_AUTO && op != RC_SHOT_UP && op != RC_CHROM_UP) {
        *track = lane;
        *subrow = ed_auto_row(e);
        *color = ed_auto_color(*subrow);
    } else
        return 0;
    return 1;
}
static void ed_overview_window(uint32_t *first, uint32_t *count)
{
    uint32_t anchor = ed.session_bar;
    *count = 128u >> ed.zoom;           /* 128, 64, 32, then eight 16-bar pages */
    *first = (anchor / *count) * *count; /* page-aligned: all eight 16-bar windows are reachable */
}
static void ed_overview_col(uint32_t bar, uint32_t first, uint32_t count, int32_t *x, int32_t *w)
{
    uint32_t col = bar - first;
    int32_t x0 = ED_OV_X + (int32_t)(col * (uint32_t)ED_OV_W / count);
    int32_t x1 = ED_OV_X + (int32_t)((col + 1u) * (uint32_t)ED_OV_W / count);
    *x = x0;
    *w = x1 - x0;
}
static uint32_t ed_chain_rank(uint32_t pattern)
{
    uint32_t i;
    for (i = 0; i < ed.chain_len; i++)
        if (ed.chain[i] == pattern)
            return i + 1u;
    return 0u;
}
static void ed_draw_session_overview(const brk_status_t *st)
{
    static const uint8_t ORDER[3] = {EF_SLICES, EF_PADS, EF_AUTO};
    uint8_t visible[EF_N] = {0u, 0u, 0u, 0u}, row_slot[EF_N] = {0u, 0u, 0u, 0u};
    int32_t row_y[EF_N] = {0, 0, 0, 0}, row_h[EF_N] = {0, 0, 0, 0};
    uint32_t p, i, track, subrow, shown = 0u, k, first, count, end, p0, p1;
    int32_t body_y = ED_TRACK_TOP + ED_OV_HEAD, body_h = ED_TRACK_BOTTOM - body_y;
    ed_overview_window(&first, &count);
    end = first + count;
    p0 = first / RC_BARS_MAX;
    p1 = (end - 1u) / RC_BARS_MAX;
    cv_rect(4, ED_TRACK_TOP, 232, ED_TRACK_BOTTOM - ED_TRACK_TOP, C_BLACK);

    /* Each pattern owns a fixed eight-bar slot. Short patterns and empty slots leave blank space; later patterns
     * never slide left when one is shorter or empty. */
    for (p = p0; p <= p1; p++) {
        const pat_t *q = &pats.p[p];
        for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
            uint32_t bar = p * RC_BARS_MAX + ed_at(p, i)->t / ED_BAR_T;
            uint16_t color;
            if (ed_at(p, i)->t < pat_ticks(p) && bar >= first && bar < end &&
                ed_overview_event(p, ed_at(p, i), &track, &subrow, &color))
                visible[track] = 1u;
        }
    }
    for (k = 0; k < 3u; k++)
        if (visible[ORDER[k]])
            row_slot[ORDER[k]] = (uint8_t)shown++;

    /* Each column is one bar. Pattern boundaries are stronger than the inner bar guides. */
    for (i = first; i < end; i++) {
        uint32_t local = i % RC_BARS_MAX;
        int32_t x, w;
        int selected = i == ed.session_bar;
        ed_overview_col(i, first, count, &x, &w);
        if (selected)
            cv_rect(x, body_y, w, body_h, rgb_mix(C_HI, C_BLACK, 224u));
        cv_rect(x, body_y, 1, body_h, local == 0u ? C_LINE : rgb_mix(C_LINE, C_BLACK, 128u));
    }

    /* Pattern headers span their complete eight-bar slots, so P1..P16 remain legible even at the full 128-bar zoom. */
    for (p = p0; p <= p1; p++) {
        int32_t x, w, last_x, last_w;
        char t[4], rank_text[4];
        uint16_t bg, ink;
        uint32_t rank = ed_chain_rank(p);
        int queued_flash = ed.queued == (int8_t)p && ((plat_ms() / 180u) & 1u) == 0u;
        ed_overview_col(p * RC_BARS_MAX, first, count, &x, &w);
        ed_overview_col(p * RC_BARS_MAX + RC_BARS_MAX - 1u, first, count, &last_x, &last_w);
        w = last_x + last_w - x;
        if (queued_flash) {
            bg = C_WHITE;
            ink = C_BLACK;
        } else if (p == ed.pat) {
            bg = C_HI;
            ink = C_BLACK;
        } else if (rp.run && p == set.pattern % NPAT) {
            bg = C_BLOCK;
            ink = C_HI;
        } else {
            bg = C_BLACK;
            ink = C_DIM;
        }
        cv_rect(x, ED_TRACK_TOP, w, ED_OV_HEAD - 1, bg);
        t[0] = 'P';
        int_text((int32_t)p + 1, t + 1);
        if (w >= (int32_t)text_len(t) * 4)
            ed_micro_text(x + (w - (int32_t)text_len(t) * 4) / 2, ED_TRACK_TOP + 2, t, ink);
        if (rank && w >= 20) {
            int_text((int32_t)rank, rank_text);
            ed_micro_text(x + 1, ED_TRACK_TOP + 1, rank_text, ink == C_BLACK ? C_BLACK : C_HI);
        }
        if (ed.loop_pat == (int8_t)p)
            ed_micro_text(x + 1, ED_TRACK_TOP + 7, "L", ink);
        for (i = p * RC_BARS_MAX; i < (p + 1u) * RC_BARS_MAX; i++) {
            int32_t bx, bw;
            char bar_text[4];
            ed_overview_col(i, first, count, &bx, &bw);
            int_text((int32_t)(i % RC_BARS_MAX) + 1, bar_text);
            if (bw >= (int32_t)text_len(bar_text) * 4 + 2)
                ed_micro_text(bx + (bw - (int32_t)text_len(bar_text) * 4) / 2, ED_TRACK_TOP + 8,
                              bar_text, ink);
        }
    }
    if (!shown) {
        cv_text(8, body_y + body_h / 2 - 5, &FONT_T, "NO RECORDED TRACKS", C_DIM);
    } else {
        int32_t gap = shown > 1u ? ED_OV_GAP : 0;
        int32_t rows_h = body_h - (int32_t)(shown - 1u) * gap;
        for (k = 0; k < 3u; k++) {
            const char *name;
            uint16_t color;
            uint32_t lane = ORDER[k];
            int32_t y, h;
            if (!visible[lane])
                continue;
            ed_row_geo(body_y, rows_h, row_slot[lane], shown, &y, &h);
            y += (int32_t)row_slot[lane] * gap;
            row_y[lane] = y;
            row_h[lane] = h;
            name = ED_OV_LANE[lane];
            color = lane == ed.focus ? C_WHITE : ed_row_color(lane - 1u);
            ed_micro_text(2, y + (h - 5) / 2, name, color);
        }
        for (p = p0; p <= p1; p++) {
            const pat_t *q = &pats.p[p];
            for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
                uint32_t tick = p * RC_BARS_MAX * ED_BAR_T + ed_at(p, i)->t;
                uint32_t bar = tick / ED_BAR_T;
                uint16_t color;
                int32_t px, py, ih;
                uint32_t rows;
                if (ed_at(p, i)->t >= pat_ticks(p) || bar < first || bar >= end ||
                    !ed_overview_event(p, ed_at(p, i), &track, &subrow, &color) || !visible[track])
                    continue;
                rows = track == EF_AUTO ? EA_N : 16u;
                ih = row_h[track] - 4;
                if (ih < 1)
                    ih = 1;
                py = row_y[track] + 2 + (int32_t)(subrow * (uint32_t)ih / rows);
                px = ED_OV_X + (int32_t)((tick - first * ED_BAR_T) * (uint32_t)ED_OV_W /
                                          (count * ED_BAR_T));
                if (px >= ED_OV_X + ED_OV_W)
                    px = ED_OV_X + ED_OV_W - 1;
                cv_rect(px, py, 2, 2, color);
            }
        }
    }

    /* The playhead spans pattern slots, not the current pattern's local eight-bar window. */
    if (rp.run) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        if (now >= 0) {
            uint32_t tick = (set.pattern % NPAT) * RC_BARS_MAX * ED_BAR_T + (uint32_t)now;
            uint32_t lo = first * ED_BAR_T, hi = end * ED_BAR_T;
            if (tick >= lo && tick < hi) {
                int32_t x = ED_OV_X + (int32_t)((tick - lo) * (uint32_t)ED_OV_W / (count * ED_BAR_T));
                cv_rect(x, body_y, 2, body_h, C_HI);
            }
        }
    }
}
static void ed_draw_rec_card(int32_t y, int32_t h)
{
    uint32_t i;
    char value[24];
    static const uint8_t X[4] = {8u, 124u, 8u, 124u}, Y[4] = {18u, 18u, 54u, 54u};
    cv_text(8, y + 2, &FONT_T, "RECORDING SETUP", C_HI);
    for (i = 0; i < 4u; i++) {
        value[0] = 0;
        ed_rec_value((int)i, value);
        cv_rect(X[i], y + Y[i], 106, 29, C_BLOCK);
        cv_text(X[i] + 4, y + Y[i] + 2, &FONT_XS, ED_REC_K[i], C_DIM);
        cv_text(X[i] + 4, y + Y[i] + 13, &FONT_T, value, C_WHITE);
    }
    cv_text(8, y + h - 10, &FONT_XS, set.rec_mode == RM_NEW ? "REC, THEN PLAY OR MIDI START" : "REC OVERDUBS WHILE PLAYING", C_GRAY);
}
static void ed_draw_body(const brk_status_t *st, uint32_t p, uint32_t track)
{
    int32_t head, by, gy, gh;
    uint32_t lo, span;
    ed_track_geo(track, &head, &by);
    ed_draw_time_base(st, p, by, ED_TRACK_BODY, &gy, &gh, &lo, &span);
    if (ed.lvl == ED_SESSION && ed.recit)
        ed_draw_rec_card(by, ED_TRACK_BODY);
    else if (track == EF_PADS)
        ed_draw_pads(p, gy, gh, lo, span);
    else if (track == EF_SLICES)
        ed_draw_slices(p, gy, gh, lo, span);
    else
        ed_draw_auto(p, gy, gh, lo, span);
    if (!(ed.lvl == ED_SESSION && ed.recit))
        ed_draw_playhead(st, p, gy, gh, lo, span);
    (void)head;
}
static void ed_scene(const brk_status_t *st)
{
    uint32_t track, p = ed.pat;
    if (ed.lvl == ED_SESSION && !ed.recit && ed.zoom < 4u) {
        ed_draw_session_overview(st);
        return;
    }
    for (track = 1u; track < EF_N; track++)
        ed_draw_header(p, track);
    if (ed.focus != EF_ALL)
        ed_draw_body(st, p, ed.focus);
}

static uint32_t ed_session_segment_ticks(uint32_t pattern)
{
    static const uint8_t BARS[ED_LOOP_N] = {1u, 2u, 4u, 0u};
    uint32_t bars;
    if (ed.loop_pat != (int8_t)(pattern % NPAT) || rc.on || ui.rec)
        return 0u;
    bars = BARS[ed.loop_size % ED_LOOP_N];
    if (!bars)
        return pat_ticks(pattern);
    if (bars > pat_bars(pattern))
        bars = pat_bars(pattern);
    return bars * ED_BAR_T;
}
static int ed_session_repeat(uint32_t pattern)
{
    return ed.loop_pat == (int8_t)(pattern % NPAT) && !ed.loop_exit && !rc.on && !ui.rec;
}
static int ed_session_next(uint32_t current, uint32_t *next)
{
    const pat_t *q;
    uint32_t i;
    if (!ed.route_active || rc.on || ui.rec)
        return 0;
    current %= NPAT;
    if (ed.route == ED_ROUTE_LINKS) {
        q = &pats.p[current];
        *next = q->bars && q->next < NPAT ? q->next : current;
    } else if (ed.route == ED_ROUTE_CUSTOM && ed.chain_len) {
        for (i = 0; i < ed.chain_len && ed.chain[i] != current; i++)
            ;
        *next = ed.chain[i < ed.chain_len ? (i + 1u) % ed.chain_len : 0u];
    } else
        *next = (current + 1u) % NPAT;
    if (ed.loop_exit && ed.loop_pat == (int8_t)current && *next == current)
        *next = (current + 1u) % NPAT;
    return 1;
}
static int ed_session_launch_due(uint32_t now, uint32_t *next)
{
    if (ed.queued < 0 || !rp.run || rc.on || ui.rec || (int32_t)(now - ed.queue_at) < 0)
        return 0;
    *next = (uint32_t)ed.queued;
    return 1;
}
static void ed_session_launched(uint32_t next)
{
    ed.queued = -1;
    if (ed.loop_pat >= 0 && ed.loop_pat != (int8_t)next) {
        ed.loop_pat = -1;
        ed.loop_exit = 0u;
    }
    ed.pat = (uint8_t)(next % NPAT);
    ed.hold = 0u;
    ed.ev = -1;
    if (ed_event_edit()) {
        int32_t i = ed_walk_pattern_ev(ed.pat, -1, 1);
        ed.ev = (int16_t)i;
        if (i >= 0) {
            ed.bar = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / ED_BAR_T);
            ed.step = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS % 16u);
        }
    }
    ed.recit = 0u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ed_session_segment_done(uint32_t current, uint32_t next)
{
    if (ed.loop_pat == (int8_t)(current % NPAT) && (ed.loop_exit || next != current)) {
        ed.loop_pat = -1;
        ed.loop_exit = 0u;
    }
}
static void ed_session_stopped(void)
{
    if (ed.queued >= 0) {
        set.pattern = (uint8_t)ed.queued;
        ed.pat = set.pattern;
        ed.queued = -1;
        pat_apply();
        set_dirty = 1u;
    }
    ed.loop_pat = -1;
    ed.loop_exit = 0u;
    ed.press_pat = -1;
    ed.press_long = 0u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

static void draw_edit(const brk_status_t *st)
{
    /* The shared canvas holds at most 60 rows. SUPER draws all 212 main-view rows in four safe bands so the old
     * effect-pad strip cannot remain underneath the editor. */
    static const uint8_t TOP[4] = {44u, 104u, 164u, 0u}, H[4] = {60u, 60u, 28u, 0u};
    static const uint8_t ST[4] = {0u, 60u, 120u, 180u}, SH[4] = {60u, 60u, 60u, 32u};
    int super = ed_superzoom();
    const uint8_t *top = super ? ST : TOP, *height = super ? SH : H;
    uint32_t count = super ? 4u : 3u;
    uint32_t b;
    for (b = 0; b < count; b++) {
        cv_begin(240, height[b], C_BLACK);
        cv_oy = -(int32_t)top[b];
        ed_scene(st);
        cv_oy = 0;
        cv_blit(0, top[b]);
    }
}
static void ed_frame(const brk_status_t *st)   /* every frame on EDIT: follow the playhead (SESSION, PATTERN) */
{
    static uint32_t drawn_at, perf_drawn_at;
    int run = rp.run != 0u;
    uint32_t now = plat_ms();
    int session = ui.page == PG_EDIT && ed.lvl == ED_SESSION && !ed.recit;
    if (session) {
        if (!ed.fx_applied) {
            brk_fx_set_wet_override((float)ed.fx_amount * 0.01f);
            ed.fx_applied = 1u;
        }
        if (ed.press_pat >= 0 && !ed.press_long && (ui.keys & (1u << WK[(uint32_t)ed.press_pat])) &&
            now - ed.press_at >= 500u) {
            ed.press_long = 1u;
            ed.route_active = 1u;
            if (ed.loop_pat == ed.press_pat) {
                ed.loop_exit = 1u;
                app_say("LOOP", "EXIT AT EDGE");
            } else {
                if (ed.queued != ed.press_pat && rp.run && ed.press_pat != (int8_t)(set.pattern % NPAT))
                    ed_queue_pattern((uint32_t)ed.press_pat);
                ed.loop_pat = ed.press_pat;
                ed.loop_exit = 0u;
                app_say("LOOP", "PATTERN LATCHED");
            }
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
        if ((ed.queued >= 0 || ed.loop_pat >= 0) && now - perf_drawn_at >= 125u) {
            perf_drawn_at = now;
            ui.redraw |= RG_BLOCKS;
        }
    } else if (ed.fx_applied) {
        brk_fx_set_wet_override(-1.0f);
        ed.fx_applied = 0u;
    }
    if (ui.page != PG_EDIT)
        return;
    if (run && !ed.ran && !ed_event_edit())
        ed.hold = 0u;                    /* (PLAY lets the overview follow; selected events keep the edit view) */
    ed.ran = (uint8_t)run;
    if (!run || ed.lvl > ED_PATTERN)
        return;
    if (ed_event_edit()) {
        if (ed.pat == set.pattern % NPAT && (uint32_t)(plat_ms() - drawn_at) >= 33u) {
            drawn_at = plat_ms();
            ui.redraw |= RG_BLOCKS;
        }
        return;
    }
    if (ed.hold)
        return;
    if (ed.pat != set.pattern % NPAT || (ed.lvl == ED_PATTERN && st->steps) ||
        (ed.lvl == ED_SESSION && rp.run && !ed.hold)) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        uint32_t bar = now > 0 ? (uint32_t)now / ED_BAR_T : 0u;
        if (ed.pat != set.pattern % NPAT || (ed.lvl == ED_PATTERN && bar != ed.bar && bar < pat_bars(ed.pat)) ||
            (ed.lvl == ED_SESSION && rp.run && !ed.hold)) {
            ed.pat = (uint8_t)(set.pattern % NPAT);
            ed.bar = (uint8_t)(bar < pat_bars(ed.pat) ? bar : 0u);
            if (ed.lvl == ED_SESSION)
                ed.session_bar = (uint8_t)(ed.pat * RC_BARS_MAX + ed.bar);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
    if (run && ed.pat == set.pattern % NPAT && (uint32_t)(plat_ms() - drawn_at) >= 33u) {
        drawn_at = plat_ms();
        ui.redraw |= RG_BLOCKS;           /* the piano-roll playhead moves with playback, about 30 fps */
    }
}
static int ed_keys(void) { return ui.page == PG_EDIT && !rc.on && !ui.rec; }   /* the white keys edit (recording:
                                          * they play, as everywhere) */
static uint32_t ed_lit(void)             /* the white keys' lights: the level's items (with something in them), the
                                          * one framed flipped */
{
    uint32_t m = 0u, i, f = ed.lvl == ED_SESSION ? ed.pat : ed.lvl == ED_PATTERN ? ed.bar : ed.step;
    if (ed.lvl == ED_SESSION && !ed.recit) {
        uint32_t active = rp.run ? set.pattern % NPAT : ed.pat;
        m = 1u << active;
        if (ed.queued >= 0 && ((plat_ms() / 180u) & 1u) == 0u)
            m |= 1u << (uint32_t)ed.queued;
        return m;
    }
    for (i = 0; i < 16u; i++) {
        int32_t a = ed.lvl == ED_PATTERN ? (int32_t)(i * ED_BAR_T) : (int32_t)(((uint32_t)ed.bar * 16u + i) * RC_TPS);
        if (ed.lvl == ED_SESSION ? pats.p[i].bars != 0u : ed.lvl == ED_PATTERN ? i < pat_bars(ed.pat) &&
            ed_count(ed.pat, a, a + (int32_t)ED_BAR_T, 0) : ed_count(ed.pat, a, a + (int32_t)RC_TPS, 0) != 0u)
            m |= 1u << i;
    }
    return ed.lvl == ED_SESSION && ed.recit ? m : m ^ 1u << (f & 15u);
}
static uint32_t ed_dim(void)             /* populated patterns, plus a queued pattern in its flash-off phase */
{
    uint32_t m = 0u, bright, i;
    if (ed.lvl != ED_SESSION || ed.recit)
        return 0u;
    bright = ed_lit();
    for (i = 0; i < NPAT; i++)
        if ((pats.p[i].bars || ed_chain_rank(i) || ed.queued == (int8_t)i) && !(bright & (1u << i)))
            m |= 1u << WK[i];
    return m;
}
/* SEL + REC on EDIT: a punch on what is framed (SESSION: the pattern; else the bar), or off (ui/rec.c rc_punch) */
static void ed_punch(void)
{
    uint32_t p = ed.pat;
    if (ed.lvl == ED_SESSION)
        rc_punch(p, 0u, pat_ticks(p));
    else
        rc_punch(p, (uint32_t)ed.bar * ED_BAR_T, ((uint32_t)ed.bar + 1u) * ED_BAR_T);
}
