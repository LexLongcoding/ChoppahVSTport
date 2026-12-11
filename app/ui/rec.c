/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the recorder (docs/PRD.md 8.4, 2 Dec 2026). REC armed and PLAY: everything played is recorded into the
 * pattern, as it plays, and the take runs on into the next pattern when one ends; PLAY plays it back as it was played.
 * (Part of app.c's unity: included after ui/seq.c.)
 *
 * What is recorded: what the UI asks of the engine, where it asks it (the rc_* calls below stand in for brk_key,
 * brk_pad, brk_ly_hit, brk_ly_want, brk_half, brk_jog, brk_role_hit), the ARP keys'
 * effects held and latched, and every change to the settings that are the sound (a knob turned: the FX chain, the pads,
 * a slice's loop and effect, the gate, the tempo, the break, the split ...: rc_musical), as the bytes that changed. A
 * take's first pattern begins with how the FM-1 was set (its STATE: each of those bytes that isn't the factory's, the
 * loops on, the half latched, the effect keys latched), so a take plays back the same whatever was changed since.
 *
 * When: each event at its tick in its pattern (the 16th's 1/120, RC_TPS: the transport's 16ths, swung as they play),
 * read from the engine's own clock (brk_status steps and phase) where the UI acted. The engine takes a key, a pad, a
 * knob at its next audio block whatever the timing, so an event played back at its tick lands on the block it landed on
 * when it was played. QUANT moves each hit (a key, a pad, a shot down; its release with it) that much of the way to its
 * 16th as it plays: the recording keeps the times.
 *
 * Playing back a take puts the user's own settings aside (rc_shadow) and gives them back at STOP. */

static settings_t rc_shadow PLAT_POOL;   /* recording: the settings as last recorded (the diff's base); playing back:
                                          * the user's own, given back at STOP */
#define RC_WORDS (sizeof(settings_t) / 4u)
_Static_assert(sizeof(settings_t) % 4u == 0u, "the settings are whole words");
static uint8_t rc_fold[RC_WORDS] PLAT_POOL;   /* an overdub: each settings word's four bytes XORed together, as last
                                          * recorded or played (a byte changed always changes its word's; the
                                          * playback's own moves update it, so they aren't yours). A quarter of a copy:
                                          * the RAM went to Bluetooth's central (linking two CHOPPAHs) */
enum { RS_BOTH, RS_PANEL, RS_MIDI, RS_N };            /* REC's SOURCE (set.rec_src) */
enum { RM_NEW, RM_MERGE, RM_REPLACE, RM_N };          /* REC's MODE (set.rec_mode) */
enum { RL_NONE, RL_HITS, RL_PADS, RL_LAYER, RL_MOVES }; /* the lanes (EDIT's EF_*: ui/edit.c holds them equal) */
#define RL_ALL 0u                        /* set.rec_lanes: every lane, */
#define RL_FOCUS 1u                      /* EDIT's lane in focus, or RL_FOCUS + RL_HITS .. RL_MOVES: that one */
#define RC_FRESH 0x40u                   /* an overdub's event put in ahead of the playback: not played this pass
                                          * (the playback clears it as it passes) */
static struct {
    uint8_t on;                          /* a take is being recorded */
    uint8_t first;                       /* its first pattern */
    uint8_t full;                        /* it ran out of room */
    uint8_t tick2;                       /* (the settings looked at every other frame: 30 a second) */
    uint16_t keys, pads, shots, pfx;     /* recorded down, not yet up (let go at the take's end) */
    uint8_t back;                        /* a take ended: STOP goes back to its first pattern (RC_SELF none) */
    uint8_t dub;                         /* rc.on is an overdub (MERGE, REPLACE) into what plays, not a new take */
    uint8_t lanes;                       /* bit RL_*: the lanes recorded */
    uint8_t count;                       /* the count-in is counting (the take or the overdub begins at rp.t0) */
    uint8_t punch;                       /* a punch armed (SEL + REC on EDIT): pattern punch_p, its ticks [lo, hi) */
    uint8_t punch_p;
    uint16_t punch_lo, punch_hi;
    uint16_t dub_k;                      /* an overdub: where its last event went (a setting's value slots follow) */
} rc = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, RC_SELF, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
static uint16_t rc_chroma_keys;
static uint8_t rc_chroma_shot[16], rc_chroma_note[16];
static struct {
    uint8_t run;                         /* the transport is running (the pattern clock below is valid) */
    uint8_t on;                          /* the pattern playing is a recording, being played back */
    uint8_t aside;                       /* the user's settings are in rc_shadow (back at STOP) */
    uint8_t take;                        /* the take whose STATE is in force (its first pattern), RC_SELF none */
    uint32_t t0;                         /* the pattern's start, in ticks of the transport */
    int32_t last;                        /* the transport's tick when last looked */
    uint16_t i;                          /* the next event (of the pattern's) */
    uint16_t keys, pads, shots, chromatic; /* held by the playback */
    uint8_t chromatic_shot[16], chromatic_note[16];
    int16_t dq[16 + NPFX + 16];          /* the QUANT's shift of each key's, pad's, shot's last down (its up follows) */
    uint8_t apply, brk;                  /* settings written this pass: apply them; the break or the split changed */
    uint8_t pre;                         /* PLAY put the take's state in place already (rc_play_pressed) */
} rp;

static int32_t rc_tick(const brk_status_t *st)   /* the transport's tick, -1 stopped */
{
    if (!st->playing || !st->steps)
        return -1;
    return (int32_t)((st->steps - 1u) * RC_TPS) + (int32_t)(st->phase * (float)RC_TPS);
}
static uint32_t rc_break_bars(void)
{
    const brk_break_t *b = brk_get_break();
    uint32_t n = b && b->bars ? b->bars : 2u;
    return n > RC_BARS_MAX ? RC_BARS_MAX : n;
}
static uint32_t pat_bars(uint32_t p)     /* how long pattern p plays: its recording's, else the break's */
{
    return pats.p[p % NPAT].bars ? pats.p[p % NPAT].bars : rc_break_bars();
}
static uint32_t pat_ticks(uint32_t p) { return pat_bars(p) * 16u * RC_TPS; }

/* the settings that are the sound (the rest is the FM-1's: MIDI, Bluetooth, the clock, the voices, which pattern) */
#define RC_OFF(f) ((uint32_t)offsetof(settings_t, f))
static int rc_musical(uint32_t o)
{
    static const uint16_t X[][2] = {
        {0u, 4u}, {RC_OFF(clk_in), RC_OFF(midi_to) + 1u}, {RC_OFF(pattern), RC_OFF(click)}, {RC_OFF(rsv), RC_OFF(rsv) + 1u},
        {RC_OFF(midi_ch), RC_OFF(split)}, {RC_OFF(ly_lv), RC_OFF(ly_sv) + 1u}, {RC_OFF(rsv_mc2), RC_OFF(rsv_mc2) + 4u},
        {RC_OFF(rec_src), RC_OFF(rec_count) + 1u}, {RC_OFF(link_auto), RC_OFF(clk_x2) + 1u}};   /* (REC's item: how you record, not the sound) */
    uint32_t k;
    for (k = 0; k < sizeof X / sizeof X[0]; k++)
        if (o >= X[k][0] && o < X[k][1])
            return 0;
    if (o >= RC_OFF(tempo_x10) && o < RC_OFF(tempo_x10) + 2u && ext_active())
        return 0;                        /* (an outside clock's tempo isn't played) */
    return 1;
}
static int rc_breakish(uint32_t o)       /* the break or the split: brought in by break_ask */
{
    return o == RC_OFF(brk) || (o >= RC_OFF(split) && o <= RC_OFF(split_bars)) ||
           (o >= RC_OFF(split_mode) && o < RC_OFF(split_rsv));
}

/* --- the events of a pattern: cut out, appended, put in, taken out (the table's first / n follow) --- */
static void rc_cut(uint32_t p)           /* pattern p's events gone (the rest close up) */
{
    pat_t *q = &pats.p[p];
    uint32_t i, a = q->first, n = q->n;
    if (!n) {
        q->first = (uint16_t)pats.nev;
        return;
    }
    for (i = a; i + n < pats.nev; i++)
        rc_ev[i] = rc_ev[i + n];
    pats.nev -= n;
    for (i = 0; i < NPAT; i++)
        if (pats.p[i].first > a)
            pats.p[i].first = (uint16_t)(pats.p[i].first - n);
    q->n = 0u;
    q->first = (uint16_t)pats.nev;
    rc_dirty = 1u;
}
static int rc_insert(uint32_t p, uint32_t at, rc_ev_t e)   /* event e at index at of pattern p (0 .. n): 0 full */
{
    pat_t *q = &pats.p[p];
    uint32_t i, k = q->first + at;
    if (pats.nev >= RC_SLOTS)
        return 0;
    for (i = pats.nev; i > k; i--)
        rc_ev[i] = rc_ev[i - 1u];
    rc_ev[k] = e;
    pats.nev++;
    for (i = 0; i < NPAT; i++)
        if (i != p && pats.p[i].first >= k && pats.p[i].n)
            pats.p[i].first++;
    q->n++;
    rc_dirty = 1u;
    return 1;
}
static void rc_remove(uint32_t p, uint32_t at, uint32_t n)   /* n events from index at of pattern p */
{
    pat_t *q = &pats.p[p];
    uint32_t i, k = q->first + at;
    for (i = k; i + n < pats.nev; i++)
        rc_ev[i] = rc_ev[i + n];
    pats.nev -= n;
    for (i = 0; i < NPAT; i++)
        if (i != p && pats.p[i].first > k)
            pats.p[i].first = (uint16_t)(pats.p[i].first - n);
    q->n = (uint16_t)(q->n - n);
    rc_dirty = 1u;
}

/* --- recording --- */
static void rc_end(void);
static uint32_t rc_slot_for(uint32_t p, uint32_t t);
static uint32_t rc_len(const rc_ev_t *e);
static uint32_t ed_focus_mask(void);     /* (ui/edit.c: the lanes EDIT has in focus, bits RL_*) */
static uint32_t rc_lane_of(uint32_t op)  /* the lane an event records into (an up: its down's) */
{
    switch (op) {
    case RC_KEY_DN: case RC_KEY_UP: case RC_ROLE: return RL_HITS;
    case RC_PAD_DN: case RC_PAD_UP: case RC_PFX: return RL_PADS;
    case RC_SHOT_DN: case RC_SHOT_UP: case RC_CHROM_DN: case RC_CHROM_UP: case RC_LOOP: return RL_LAYER;
    case RC_HALF: case RC_JOG: return RL_MOVES;
    default: return op >= RC_SET8 ? RL_MOVES : RL_NONE;
    }
}
static uint32_t rc_lanes_now(void)       /* REC's LANES, as bits RL_* */
{
    uint32_t l = set.rec_lanes;
    if (l == RL_ALL || l > RL_FOCUS + RL_MOVES)
        return 0x1Eu;
    if (l == RL_FOCUS)
        return ed_focus_mask();
    if (l == RL_FOCUS + RL_LAYER)    /* the editor's AUTOMATION track combines layer and setting moves */
        return (1u << RL_LAYER) | (1u << RL_MOVES);
    return 1u << (l - RL_FOCUS);     /* 5 remains readable as the legacy MOVES-only recording choice */
}
static int rc_src_ok(void)               /* REC's SOURCE takes what is played now (the panel's, or MIDI's) */
{
    return set.rec_src == RS_BOTH || (set.rec_src == RS_MIDI) == (rc_from_midi != 0u);
}
static int rc_wants(uint32_t op) { return rc.on && rc_src_ok() && (rc.lanes >> rc_lane_of(op) & 1u); }
static void rc_unmark(uint32_t p)        /* an overdub's marks on pattern p, gone (its events play from now on) */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i]))
        if (rc_ev[q->first + i].op < RC_SET8)
            rc_ev[q->first + i].op &= (uint8_t)~RC_FRESH;
}
static void rc_full(void)
{
    if (!rc.full) {
        rc.full = 1u;
        app_warn("RECORDING FULL", rc.dub ? "OVERDUB ENDED" : "TAKE ENDED");
        rc_end();
    }
}
static void rc_dub_at(uint32_t t, uint32_t op, uint32_t a)   /* an overdub: into the pattern playing, in time order
                                          * (ahead of the playback: marked, so it isn't played twice) */
{
    uint32_t p = set.pattern % NPAT, k;
    pat_t *q = &pats.p[p];
    rc_ev_t e;
    if (!q->bars) {                      /* (a pattern without a recording: one, empty, as long as the break) */
        rc_cut(p);
        q->bars = (uint8_t)rc_break_bars();
        q->next = RC_SELF;
        q->flags = q->quant = 0u;
    }
    k = op == RC_CONT ? rc.dub_k : rc_slot_for(p, t);
    e.t = (uint16_t)t;
    e.op = (uint8_t)(op != RC_CONT && op < RC_NOPS && k >= rp.i ? op | RC_FRESH : op);
    e.a = (uint8_t)a;
    if (!rc_insert(p, k, e)) {
        rc_full();
        return;
    }
    if (k < rp.i)
        rp.i++;
    rc.dub_k = (uint16_t)(k + 1u);
}
static void rc_put_at(uint32_t t, uint32_t op, uint32_t a)   /* into the pattern recorded (a take: always the last
                                          * events; an overdub: rc_dub_at) */
{
    pat_t *q = &pats.p[set.pattern % NPAT];
    if (rc.dub) {
        rc_dub_at(t, op, a);
        return;
    }
    if (pats.nev >= RC_SLOTS) {
        rc_full();
        return;
    }
    rc_ev[pats.nev].t = (uint16_t)t;
    rc_ev[pats.nev].op = (uint8_t)op;
    rc_ev[pats.nev].a = (uint8_t)a;
    pats.nev++;
    q->n++;
    rc_dirty = 1u;
}
static uint32_t rc_t_now(void)           /* the tick in the pattern recorded */
{
    brk_status_t st;
    int32_t t;
    brk_status(&st);
    t = rc_tick(&st) - (int32_t)rp.t0;
    return t < 0 ? 0u : (uint32_t)t >= pat_ticks(set.pattern) ? pat_ticks(set.pattern) - 1u : (uint32_t)t;
}
static void rc_put(uint32_t op, uint32_t a)
{
    if (rc_wants(op))
        rc_put_at(rc_t_now(), op, a);
}
static void rc_set(uint32_t t, uint32_t o, const uint8_t *now, const uint8_t *was)   /* a 4-byte word at o changed */
{
    uint32_t k, n = 0u, b = 0u;
    for (k = 0; k < 4u && o + k < sizeof(settings_t); k++)
        if (now[o + k] != was[o + k] && rc_musical(o + k)) {
            n++;
            b = k;
        }
    if (!n)
        return;
    if (n == 1u) {                       /* one byte: SET8 and its value */
        rc_put_at(t, RC_SET8 | ((o + b) >> 8 & 15u), (o + b) & 255u);
        rc_put_at(now[o + b], RC_CONT, 0u);
    } else {                             /* the word: SET32 and two halves */
        rc_put_at(t, RC_SET32 | (o >> 8 & 15u), o & 255u);
        rc_put_at((uint32_t)now[o] | (uint32_t)now[o + 1u] << 8, RC_CONT, 0u);
        rc_put_at((uint32_t)now[o + 2u] | (uint32_t)now[o + 3u] << 8, RC_CONT, 0u);
    }
}
static uint8_t rc_fold_of(uint32_t o)    /* the word at byte o, folded */
{
    const uint8_t *z = (const uint8_t *)&set + (o & ~3u);
    return (uint8_t)(z[0] ^ z[1] ^ z[2] ^ z[3]);
}
static void rc_fold_all(void)
{
    uint32_t w;
    for (w = 0; w < RC_WORDS; w++)
        rc_fold[w] = rc_fold_of(w * 4u);
}
static void rc_diff(uint32_t t)          /* every changed word of the sound's settings, into the take (an overdub: each
                                          * word whose fold changed, whole, as SET32) */
{
    const uint8_t *now = (const uint8_t *)&set;
    uint8_t *was = (uint8_t *)&rc_shadow;
    uint32_t o, k;
    if (rc.dub) {
        for (o = 0; o < sizeof(settings_t); o += 4u) {
            uint8_t f = rc_fold_of(o);
            if (f == rc_fold[o / 4u])
                continue;
            rc_fold[o / 4u] = f;
            for (k = 0; k < 4u && !rc_musical(o + k); k++)
                ;
            if (k == 4u)
                continue;
            rc_put_at(t, RC_SET32 | (o >> 8 & 15u), o & 255u);
            rc_put_at((uint32_t)now[o] | (uint32_t)now[o + 1u] << 8, RC_CONT, 0u);
            rc_put_at((uint32_t)now[o + 2u] | (uint32_t)now[o + 3u] << 8, RC_CONT, 0u);
        }
        return;
    }
    for (o = 0; o < sizeof(settings_t); o += 4u) {
        if (now[o] == was[o] && now[o + 1u] == was[o + 1u] && now[o + 2u] == was[o + 2u] && now[o + 3u] == was[o + 3u])
            continue;
        rc_set(t, o, now, was);
        for (k = 0; k < 4u; k++)
            was[o + k] = now[o + k];
    }
}
static void rc_open(uint32_t p)          /* pattern p recorded into from its start: its events cut, at the end */
{
    pat_t *q = &pats.p[p % NPAT];
    rc_cut(p % NPAT);
    q->bars = (uint8_t)rc_break_bars();
    q->next = RC_SELF;
    q->flags = 0u;
    q->quant = 0u;
}
static void rc_begin(uint32_t p)         /* a take from pattern p's start (the transport there now) */
{
    uint32_t i;
    brk_ly_status_t ls;
    rc.on = 1u;
    rc.back = RC_SELF;
    rc.first = (uint8_t)p;
    rc.full = 0u;
    rc.dub = 0u;
    rc.lanes = (uint8_t)rc_lanes_now();
    rc.keys = rc.pads = rc.shots = rc.pfx = 0u;
    rp.on = rp.aside = 0u;               /* (what plays now is what the take keeps) */
    rp.take = (uint8_t)p;
    rc_open(p);
    pats.p[p].flags = PF_TAKE;
    /* its STATE: the sound's settings that aren't the factory's (the factory's in set for a moment) */
    rc_shadow = set;
    settings_defaults();
    {
        settings_t mine = rc_shadow;     /* (rc_set compares now (yours) against was (the factory's)) */
        rc_shadow = set;
        set = mine;
    }
    rc_diff(0u);                         /* (rc_shadow becomes yours as it goes) */
    brk_ly_status(&ls);
    for (i = 0; i < BRK_LY_LOOPS; i++)   /* the loops on, the half latched, the effect keys latched */
        if (ls.on >> i & 1u)
            rc_put_at(0u, RC_LOOP, i | 1u << 2);
    if (brk_get_half() >= 0)
        rc_put_at(0u, RC_HALF, (uint32_t)(brk_get_half() + 1));
    for (i = 0; i < NPFX; i++)
        if (pfx_latched >> i & 1u)
            rc_put_at(0u, RC_PFX, i | 1u << 5);
    rc.pfx = 0u;
    ui.redraw |= RG_HEAD;
    app_say("REC", "RECORDING");
}
static void rc_let_go(uint32_t t)        /* what the take holds down, let go (its end) */
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        if (rc.keys >> i & 1u)
            rc_put_at(t, RC_KEY_UP, i);
        if (rc_chroma_keys >> i & 1u) { rc_put_at(t, RC_CHROM_UP, (rc_chroma_shot[i] & 15u) | (i << 4)); brk_ly_note(rc_chroma_shot[i], rc_chroma_note[i], 0); rc_chroma_keys &= (uint16_t)~(1u << i); }
        if (rc.shots >> i & 1u)
            rc_put_at(t, RC_SHOT_UP, i);
    }
    for (i = 0; i < NPFX; i++) {
        if (rc.pads >> i & 1u)
            rc_put_at(t, RC_PAD_UP, i);
        if (rc.pfx >> i & 1u)
            rc_put_at(t, RC_PFX, i | (uint32_t)(pfx_latched >> i & 1u) << 5);
    }
    rc.keys = rc.pads = rc.shots = rc.pfx = 0u;
}
static void rc_end(void)                 /* the take ends: it plays round from its first pattern (an overdub: it stops
                                          * recording, the playback plays on) */
{
    if (!rc.on)
        return;
    rc_let_go(rc_t_now());
    rc.on = 0u;
    if (rc.dub) {
        rc.dub = 0u;
        rc_unmark(set.pattern);
        ui.rec = 0u;
        set_dirty = 1u;
        ui.redraw |= RG_ALL;
        app_say("REC", "OVERDUB KEPT");
        return;
    }
    rc.back = rc.first;
    pats.p[set.pattern % NPAT].next = rc.first;
    ui.rec = 0u;
    set_dirty = 1u;
    ui.redraw |= RG_ALL;
    app_say("REC", "TAKE KEPT");
}

/* an overdub (REC's MODE MERGE or REPLACE, or a punch): what plays is recorded into, from now (docs/PRD_TAKE_EDITOR.md
 * RE-02): the lanes armed only, the take's STATE never changed */
static void rc_dub_begin(int replace)
{
    rc.on = rc.dub = 1u;
    rc.full = 0u;
    rc.back = RC_SELF;
    rc.lanes = (uint8_t)(rc_lanes_now() | (uint32_t)replace << 7);   /* (bit 7: REPLACE) */
    rc.keys = rc.pads = rc.shots = 0u;
    rc.pfx = (uint16_t)(pfx_held | pfx_latched);
    rc_fold_all();
    ui.rec = 1u;
    ui.redraw |= RG_HEAD;
    app_say("REC", replace ? "REPLACING" : "OVERDUB");
}
static void rc_start(int at_top)         /* REC armed and the pattern starting (at_top) or playing: its MODE's way */
{
    if (set.rec_mode == RM_NEW) {
        if (at_top)
            rc_begin(set.pattern % NPAT);
        return;
    }
    rc_dub_begin(set.rec_mode == RM_REPLACE);
}
/* REPLACE: an event the playback comes to, in the stretch an overdub records, in its lanes: taken out, not played (a
 * release of what the playback holds stays; the take's STATE stays) */
static int rc_replacing(uint32_t p, const rc_ev_t *e)
{
    uint32_t op = e->op, a = e->a;
    if (!rc.on || !rc.dub || !(rc.lanes >> 7) || !(rc.lanes >> rc_lane_of(op) & 1u))
        return 0;
    if ((pats.p[p].flags & PF_TAKE) && !e->t && (op >= RC_SET8 || op == RC_PFX || op == RC_HALF || op == RC_LOOP))
        return 0;
    switch (op) {
    case RC_KEY_UP: return !(rp.keys >> (a & 15u) & 1u);
    case RC_PAD_UP: return a >= NPFX || !(rp.pads >> a & 1u);
    case RC_SHOT_UP: return !(rp.shots >> (a & 15u) & 1u);
    case RC_CHROM_UP: return !(rp.chromatic >> (a >> 4 & 15u) & 1u);
    default: return 1;
    }
}

/* the stand-ins for the engine's calls: the call, and with a take recording, its event */
static void rc_key(int s, int down) { rc_key_vel(s, down, 16u); }
static void rc_key_vel(int s, int down, uint32_t vel)   /* vel: 1..16, 16 full (a key down's a: the slice, and 16 -
                                          * vel above it: 0 full, so the takes before velocity play as they were) */
{
    uint32_t shot; uint8_t note;
    uint16_t bit = s >= 0 && s < 16 ? (uint16_t)(1u << s) : 0u;
    int chromatic = 0;
    if (!down && bit && (rc_chroma_keys & bit)) {
        shot = rc_chroma_shot[s]; note = rc_chroma_note[s];
        brk_ly_note(shot, note, 0);
        rc_chroma_keys &= (uint16_t)~bit;
        chromatic = 1;
        rc_put(RC_CHROM_UP, (shot & 15u) | ((uint32_t)s << 4));
    } else if (s >= 0 && s < 16 && arp_chromatic_note((uint32_t)s, &shot, &note)) {
        if (down) {
            brk_ly_note(shot, note, 1); rc_chroma_shot[s] = (uint8_t)shot; rc_chroma_note[s] = note; rc_chroma_keys |= bit;
            rc_put(RC_CHROM_DN, (shot & 15u) | ((uint32_t)s << 4));
        }
        chromatic = 1;
    } else brk_key_vel(s, down, vel);
    if (rc.on && s >= 0 && s < 16 && !chromatic && (down ? rc_wants(RC_KEY_DN) != 0 : (rc.keys >> s & 1u) != 0u)) {
        vel = vel < 1u ? 1u : vel > 16u ? 16u : vel;
        rc_put_at(rc_t_now(), down ? RC_KEY_DN : RC_KEY_UP, (uint32_t)s | (down ? (16u - vel) << 4 : 0u));
        rc.keys = (uint16_t)(down ? rc.keys | 1u << s : rc.keys & ~(1u << s));
    }
}
static void rc_pad(int i, int down)
{
    brk_pad(i, down);
    if (rc.on && i >= 0 && i < (int)NPFX && (down ? rc_wants(RC_PAD_DN) != 0 : (rc.pads >> i & 1u) != 0u)) {
        rc_put_at(rc_t_now(), down ? RC_PAD_DN : RC_PAD_UP, (uint32_t)i);
        rc.pads = (uint16_t)(down ? rc.pads | 1u << i : rc.pads & ~(1u << i));
    }
}
static void rc_ly_hit(uint32_t i, int down)
{
    brk_ly_hit(i, down);
    if (rc.on && i < 16u && (down ? rc_wants(RC_SHOT_DN) != 0 : (rc.shots >> i & 1u) != 0u)) {
        rc_put_at(rc_t_now(), down ? RC_SHOT_DN : RC_SHOT_UP, i);
        rc.shots = (uint16_t)(down ? rc.shots | 1u << i : rc.shots & ~(1u << i));
    }
}
static void rc_ly_want(uint32_t i, int on, uint32_t q)
{
    brk_ly_want(i, on, q);
    rc_put(RC_LOOP, (i & 3u) | (uint32_t)!!on << 2 | (q & 3u) << 3);
}
static void rc_half(int h) { brk_half(h); rc_put(RC_HALF, (uint32_t)(h + 1)); }
static void rc_jog(int32_t d) { brk_jog(d); rc_put(RC_JOG, (uint32_t)(uint8_t)(int8_t)clamp(d, -127, 127)); }
static void rc_role(uint32_t r) { brk_role_hit(r); rc_put(RC_ROLE, r); }

/* --- playing back --- */
static void rp_release(void)             /* what the playback holds, let go */
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        if (rp.keys >> i & 1u)
            brk_key((int)i, 0);
        if (rp.shots >> i & 1u)
            brk_ly_hit(i, 0);
        if (rp.chromatic >> i & 1u)
            brk_ly_note(rp.chromatic_shot[i], rp.chromatic_note[i], 0);
    }
    for (i = 0; i < NPFX; i++)
        if (rp.pads >> i & 1u)
            brk_pad((int)i, 0);
    rp.keys = rp.pads = rp.shots = rp.chromatic = 0u;
}
static int rc_hit_slot(uint32_t op, uint32_t a)   /* the QUANT's slot of a hit (down or up), -1 not a hit */
{
    if (op == RC_KEY_DN || op == RC_KEY_UP)
        return (int)(a & 15u);
    if (op == RC_CHROM_DN || op == RC_CHROM_UP)
        return (int)(a >> 4 & 15u);
    if (op == RC_PAD_DN || op == RC_PAD_UP)
        return a < NPFX ? 16 + (int)a : -1;
    if (op == RC_SHOT_DN || op == RC_SHOT_UP)
        return 16 + (int)NPFX + (int)(a & 15u);
    return -1;
}
static int32_t rc_eff(const pat_t *q, const rc_ev_t *e, int fire)   /* when e plays (the QUANT's shift on it) */
{
    int k = e->op < RC_NOPS ? rc_hit_slot(e->op, e->a) : -1;
    int32_t t = e->t;
    if (k < 0 || !q->quant)
        return t;
    if (e->op == RC_KEY_DN || e->op == RC_PAD_DN || e->op == RC_SHOT_DN) {
        int32_t g = (t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS, d = (g - t) * q->quant / 100;
        if (fire)
            rp.dq[k] = (int16_t)d;
        return t + d;
    }
    return t + rp.dq[k];
}
static uint32_t rc_len(const rc_ev_t *e) /* the slots event e takes */
{
    return e->op >= RC_SET32 ? 3u : e->op >= RC_SET8 ? 2u : 1u;
}

/* A removed built-in break changes bank slot numbers. Migrate SET8 and SET32 moves in stored takes alongside the
 * saved settings, so playback of a legacy session keeps its intended break (THE WORM resolves to THINK). */
static void rc_break_schema_migrate(void)
{
    uint32_t p, i;
    int changed = 0;
    for (p = 0; p < NPAT; p++) {
        const pat_t *q = &pats.p[p];
        for (i = 0; i < q->n;) {
            rc_ev_t *e = &rc_ev[q->first + i];
            uint32_t len = rc_len(e);
            if (e->op >= RC_SET8) {
                uint32_t off = ((uint32_t)(e->op & 15u) << 8) | e->a;
                if (e->op >= RC_SET32) {
                    uint32_t value = (uint32_t)rc_ev[q->first + i + 1u].t |
                                     (uint32_t)rc_ev[q->first + i + 2u].t << 16;
                    uint32_t j;
                    for (j = 0; j < 4u; j++) {
                        uint32_t field = off + j;
                        uint8_t before = (uint8_t)(value >> (j * 8u));
                        uint8_t after = before;
                        if (field == offsetof(settings_t, brk))
                            after = (uint8_t)break_schema_index(before);
                        else if (field == offsetof(settings_t, split_b) && before)
                            after = (uint8_t)(break_schema_index((uint32_t)before - 1u) + 1u);
                        if (after != before) {
                            value = (value & ~(0xFFu << (j * 8u))) | (uint32_t)after << (j * 8u);
                            changed = 1;
                        }
                    }
                    rc_ev[q->first + i + 1u].t = (uint16_t)value;
                    rc_ev[q->first + i + 2u].t = (uint16_t)(value >> 16);
                } else if (off == offsetof(settings_t, brk) ||
                           off == offsetof(settings_t, split_b)) {
                    uint8_t before = (uint8_t)rc_ev[q->first + i + 1u].t;
                    uint8_t after = off == offsetof(settings_t, brk) ?
                                    (uint8_t)break_schema_index(before) :
                                    before ? (uint8_t)(break_schema_index((uint32_t)before - 1u) + 1u) : 0u;
                    if (after != before) {
                        rc_ev[q->first + i + 1u].t = after;
                        changed = 1;
                    }
                }
            }
            i += len;
        }
    }
    if (changed)
        rc_dirty = 1u;
}
static void rp_set(const rc_ev_t *e)     /* a setting's change, into the settings (applied at the pass's end) */
{
    uint8_t *z = (uint8_t *)&set;
    uint32_t o = (uint32_t)(e->op & 15u) << 8 | e->a, n = e->op >= RC_SET32 ? 4u : 1u, k;
    uint8_t v[4];
    if (n == 1u)
        v[0] = (uint8_t)e[1].t;
    else {
        v[0] = (uint8_t)e[1].t;
        v[1] = (uint8_t)(e[1].t >> 8);
        v[2] = (uint8_t)e[2].t;
        v[3] = (uint8_t)(e[2].t >> 8);
    }
    for (k = 0; k < n; k++)
        if (o + k < sizeof(settings_t) && rc_musical(o + k) && z[o + k] != v[k]) {
            z[o + k] = v[k];
            if (rc.dub)                  /* (an overdub: the playback's moves aren't yours) */
                rc_fold[(o + k) / 4u] = rc_fold_of(o + k);
            rp.apply = 1u;
            if (rc_breakish(o + k))
                rp.brk = 1u;
        }
}
static void rp_fire(const rc_ev_t *e)
{
    uint32_t a = e->a, b = 1u << (a & 15u);
    switch (e->op) {
    case RC_KEY_DN: brk_key_vel((int)(a & 15u), 1, 16u - (a >> 4)); rp.keys |= (uint16_t)b; break;
    case RC_KEY_UP: brk_key((int)(a & 15u), 0); rp.keys &= (uint16_t)~b; break;
    case RC_PAD_DN: if (a < NPFX) { brk_pad((int)a, 1); rp.pads |= (uint16_t)b; } break;
    case RC_PAD_UP: if (a < NPFX) { brk_pad((int)a, 0); rp.pads &= (uint16_t)~b; } break;
    case RC_SHOT_DN: brk_ly_hit(a & 15u, 1); rp.shots |= (uint16_t)b; break;
    case RC_SHOT_UP: brk_ly_hit(a & 15u, 0); rp.shots &= (uint16_t)~b; break;
    case RC_CHROM_DN: { uint32_t sh = a & 15u, k = a >> 4 & 15u; uint8_t note = (uint8_t)((ly_shex[sh].root + k) & 127u); brk_ly_note(sh, note, 1); rp.chromatic_shot[k] = (uint8_t)sh; rp.chromatic_note[k] = note; rp.chromatic |= (uint16_t)(1u << k); break; }
    case RC_CHROM_UP: { uint32_t k = a >> 4 & 15u; if (rp.chromatic & (uint16_t)(1u << k)) brk_ly_note(rp.chromatic_shot[k], rp.chromatic_note[k], 0); rp.chromatic &= (uint16_t)~(1u << k); break; }
    case RC_LOOP: brk_ly_want(a & 3u, (int)(a >> 2 & 1u), a >> 3 & 3u); break;
    case RC_HALF: brk_half((int)a - 1); break;
    case RC_JOG: brk_jog((int8_t)a); break;
    case RC_MC1: case RC_MC2: break;     /* (MATHCORE's launches until 6 Dec 2026: old takes play on without them) */
    case RC_ROLE: brk_role_hit(a); break;
    case RC_PFX:
        if ((a & 15u) < NPFX) {
            uint16_t m = (uint16_t)(1u << (a & 15u));
            pfx_held = (uint16_t)(a >> 4 & 1u ? pfx_held | m : pfx_held & ~m);
            pfx_latched = (uint16_t)(a >> 5 & 1u ? pfx_latched | m : pfx_latched & ~m);
        }
        break;
    default:
        if (e->op >= RC_SET8)
            rp_set(e);
    }
}
static void rp_settle(void)              /* the settings written this pass, to the engine */
{
    if (rp.apply)
        settings_apply();
    if (rp.brk)
        break_ask(set.brk);
    if (rp.apply || rp.brk)
        foot_dirty = 1u;
    rp.apply = rp.brk = 0u;
}
static uint32_t rc_take_of(uint32_t p)   /* the take pattern p is in: its first pattern (PF_TAKE), RC_SELF none */
{
    uint32_t i, k;
    for (i = 0; i < NPAT; i++) {         /* (from each take's first pattern along its chain, at most 16 steps) */
        if (!(pats.p[i].flags & PF_TAKE) || !pats.p[i].bars)
            continue;
        for (k = i, p %= NPAT; ; ) {
            if (k == p)
                return i;
            if (pats.p[k].next >= NPAT || pats.p[k].next == i || !pats.p[pats.p[k].next].bars ||
                (pats.p[pats.p[k].next].flags & PF_TAKE))
                break;
            k = pats.p[k].next;
        }
    }
    return RC_SELF;
}
static void rp_state(uint32_t p)         /* as the FM-1 was when pattern p's take played p: its STATE, and every
                                          * setting the patterns before p in it changed */
{
    uint32_t s = rc_take_of(p), k, i;
    if (s == RC_SELF)
        return;
    if (!rp.aside) {                     /* (yours aside, for STOP) */
        rc_shadow = set;
        rp.aside = 1u;
    }
    {                                    /* the factory's sound, the FM-1's own settings kept */
        settings_t mine = set;
        uint8_t *z = (uint8_t *)&set;
        const uint8_t *m = (const uint8_t *)&mine;
        settings_defaults();
        for (i = 0; i < sizeof(settings_t); i++)
            if (!rc_musical(i))
                z[i] = m[i];
        if (set.brk != mine.brk || set.split != mine.split)
            rp.brk = 1u;
    }
    rp.apply = 1u;
    pfx_latched = 0u;
    for (k = s; ; k = pats.p[k].next) {  /* the take's patterns before p: their settings (and the STATE's) */
        const pat_t *q = &pats.p[k];
        for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
            const rc_ev_t *e = &rc_ev[q->first + i];
            if (e->op >= RC_SET8 || (k == s && e->t == 0u && (e->op == RC_PFX || e->op == RC_HALF)))
                rp_fire(e);
            if (k == p && e->t > 0u)
                break;                   /* (p itself: its tick-0 STATE only) */
        }
        if (k == p || pats.p[k].next >= NPAT)
            break;
    }
    rp.take = (uint8_t)s;
    rp_settle();
}
static void rp_begin(uint32_t p, int fresh)   /* pattern p from its start; fresh: not straight on from its take's
                                          * pattern before it (the state to put in place first) */
{
    const pat_t *q = &pats.p[p % NPAT];
    rp.i = 0u;
    rp.on = (uint8_t)(q->bars && q->n);
    if (!rp.on)
        return;
    if (fresh || (q->flags & PF_TAKE) || rc_take_of(p) != rp.take) {   /* (a take's first pattern: its STATE
                                          * again, every round: the take's changes don't carry into its next round) */
        rp_release();
        rp_state(p);
    }
}
/* PLAY pressed (stopped): the pattern's take's state in place before the transport runs, so the break it was played
 * on is loaded at once (stopped, a break comes in at once; playing, at the bar's end) */
static void rc_play_pressed(void)
{
    if (ui.rec || pat_next >= 0)
        return;
    if (pats.p[set.pattern % NPAT].bars && pats.p[set.pattern % NPAT].n) {
        rp_release();
        rp_state(set.pattern % NPAT);
        rp.pre = 1u;
    }
}
static void rp_give_back(void)           /* STOP after a playback: your settings again */
{
    rp_release();
    if (rp.aside) {
        uint8_t *z = (uint8_t *)&set;
        const uint8_t *m = (const uint8_t *)&rc_shadow;
        uint32_t i;
        int brk = 0;
        for (i = 0; i < sizeof(settings_t); i++)
            if (rc_musical(i) && z[i] != m[i]) {
                if (rc_breakish(i))
                    brk = 1;
                z[i] = m[i];
            }
        settings_apply();
        if (brk)
            break_ask(set.brk);
        rp.aside = 0u;
    }
    rp.on = 0u;
    rp.take = RC_SELF;
}

/* main loop, every pass (app_loop): the pattern's clock, the takes, the events due */
static void rc_poll(void)
{
    brk_status_t st;
    int32_t now;
    pat_t *q;
    brk_status(&st);
    now = rc_tick(&st);
    if (now < 0) {                       /* stopped (or not begun) */
        count_click = 0u;
        rc.count = 0u;
        if (rp.run) {
            rp.run = 0u;
            rc_end();
            rc_unmark(set.pattern);
            rp_give_back();
            if (rc.back < NPAT) {        /* (a take just recorded: PLAY plays it from its start) */
                set.pattern = rc.back;
                pat_next = -1;
                pat_apply();
                ui.redraw |= RG_ALL;
            }
            rc.back = RC_SELF;
            ed_session_stopped();
        }
        return;
    }
    if (!rp.run || now < rp.last - 2 * (int32_t)RC_TPS) {   /* PLAY, or HOME + PLAY's reset: the pattern from its top */
        int fresh = !rp.run;
        rp.run = 1u;
        rp.t0 = 0u;
        rp.last = now;
        if (rc.on)
            rc_end();
        if (pat_next >= 0 && fresh) {    /* (picked while stopped: it is the one) */
            set.pattern = (uint8_t)pat_next;
            pat_next = -1;
            pat_apply();
        }
        if (ui.rec && set.rec_count) {   /* the count-in: its bars of clicks first, the pattern after them */
            rp.t0 = (uint32_t)set.rec_count * 16u * RC_TPS;
            rc.count = 1u;
        } else if (ui.rec && set.rec_mode == RM_NEW)
            rc_begin(set.pattern % NPAT);
        else {
            rp_begin(set.pattern % NPAT, !(fresh && rp.pre));
            if (ui.rec)
                rc_start(1);
        }
        rp.pre = 0u;
    }
    rp.last = now;
    if (rc.count) {                      /* counting in: the clicks, then the take (or the overdub) */
        if (now < (int32_t)rp.t0) {
            count_click = 60u;
            return;
        }
        count_click = 0u;
        rc.count = 0u;
        if (set.rec_mode == RM_NEW)
            rc_begin(set.pattern % NPAT);
        else {
            rp_begin(set.pattern % NPAT, 1);
            rc_start(1);
        }
    }
    q = &pats.p[set.pattern % NPAT];
    if (rc.punch && rc.punch_p == set.pattern % NPAT) {   /* a punch: in at its start, out at its end */
        uint32_t t = (uint32_t)(now - (int32_t)rp.t0);
        if (!rc.on && t >= rc.punch_lo && t < rc.punch_hi)
            rc_dub_begin(set.rec_mode != RM_MERGE);
        else if (rc.on && rc.dub && t >= rc.punch_hi) {
            rc_end();
            rc.punch = 0u;
        }
    }
    if (rp.on && (!rc.on || rc.dub))     /* the events due (an overdub: what it records is marked, not played again;
                                          * REPLACE: what it records over taken out) */
        while (rp.i < q->n) {
            rc_ev_t *e = &rc_ev[q->first + rp.i];
            if ((int32_t)rp.t0 + rc_eff(q, e, 0) > now)
                break;
            if (e->op < RC_SET8 && (e->op & RC_FRESH)) {
                e->op &= (uint8_t)~RC_FRESH;
                rp.i++;
                continue;
            }
            if (rc_replacing(set.pattern % NPAT, e)) {
                rc_remove(set.pattern % NPAT, rp.i, rc_len(e));
                continue;
            }
            (void)rc_eff(q, e, 1);
            rp_fire(e);
            rp.i = (uint16_t)(rp.i + rc_len(e));
        }
    rp_settle();
    {
        uint32_t launch;
        if (ed_session_launch_due((uint32_t)now, &launch)) {
            uint32_t cur = set.pattern % NPAT;
            rc_unmark(cur);
            rp_release();
            pat_next = -1;
            set.pattern = (uint8_t)launch;
            pat_apply();
            rp.t0 = (uint32_t)now;
            rp_begin(launch, 1);
            ed_session_launched(launch);
            midi_send3(0xC0u, launch, 0u, MO_PC);
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
            return;
        }
    }
    {
        uint32_t segment = pat_ticks(set.pattern), shorter = ed_session_segment_ticks(set.pattern);
        if (shorter && shorter < segment)
            segment = shorter;
        if ((uint32_t)(now - (int32_t)rp.t0) >= segment) {   /* its end: the next pattern or loop segment */
            uint32_t cur = set.pattern % NPAT, nx;
            int chained;
            rp.t0 += segment;
            rc_unmark(cur);
            if (rc.on && rc.dub) {       /* an overdub: its held let go at the end; a punch out there */
                rc_let_go(pat_ticks(cur) - 1u);
                if (rc.punch) {
                    rc_end();
                    rc.punch = 0u;
                }
            }
            if (rc.on && !rc.dub) {      /* a take runs on into the next pattern, if there is one */
                rc_let_go(pat_ticks(cur) - 1u);
                if (cur + 1u >= NPAT) {
                    app_warn("REC", "LAST PATTERN: TAKE ENDED");
                    rc_end();
                    nx = cur;
                } else {
                    q->next = (uint8_t)(cur + 1u);
                    nx = cur + 1u;
                    set.pattern = (uint8_t)nx;
                    rc_open(nx);
                    pat_apply();
                    ui.redraw |= RG_ALL;
                    return;
                }
            }
            if (pat_next >= 0)
                nx = (uint32_t)pat_next;
            else if (ed_session_repeat(cur))
                nx = cur;
            else if (!ed_session_next(cur, &nx))
                nx = q->bars && q->next < NPAT ? q->next : cur;
            chained = pat_next < 0;
            pat_next = -1;
            ed_session_segment_done(cur, nx);
            if (ui.rec && !rc.on && set.rec_mode == RM_NEW && !rc.punch) {   /* REC armed while playing: the take from
                                          * the pattern coming */
                set.pattern = (uint8_t)nx;
                pat_apply();
                rp_release();
                rc_begin(nx);
                ui.redraw |= RG_ALL;
                return;
            }
            if (nx != cur)
                midi_send3(0xC0u, nx, 0u, MO_PC);
            set.pattern = (uint8_t)nx;
            pat_apply();
            rp_begin(nx, !chained && nx != cur);
            if (rc.dub) {                /* (an overdub on into it: its moves from the settings it plays with) */
                rc_fold_all();
                rc.dub_k = 0u;
            }
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        }
    }
}

/* every frame (app_frame): a take keeps the settings changed and the ARP keys' effects */
static void rc_absorb(void)              /* the settings as they are now: the moves' base (nothing recorded) */
{
    if (rc.dub)
        rc_fold_all();
    else
        rc_shadow = set;
}
static void rc_frame(void)
{
    uint32_t i, t;
    uint16_t on;
    if (!rc.on || (rc.tick2 ^= 1u))
        return;
    t = rc_t_now();
    if (rc_wants(RC_HALF))               /* (the panel's moves, if MOVES records: RC_HALF stands for the lane) */
        rc_diff(t);
    else
        rc_absorb();
    on = (uint16_t)(pfx_held | pfx_latched);
    for (i = 0; i < NPFX; i++) {         /* an ARP key's effect on or off, held or latched */
        uint32_t m = 1u << i, h = pfx_held & m ? 1u : 0u, l = pfx_latched & m ? 1u : 0u;
        if ((((rc.pfx ^ on) & m) || (h && !(rc.pfx & m))) && rc_wants(RC_PFX))
            rc_put_at(t, RC_PFX, i | h << 4 | l << 5);
    }
    rc.pfx = on;
}
/* around a MIDI CC, Program Change or break note (app_loop): its change recorded, or not, as REC's SOURCE says; what
 * the panel changed before it, the same */
static void rc_midi_moves(int after)
{
    uint8_t m = rc_from_midi;
    if (!rc.on)
        return;
    rc_from_midi = (uint8_t)after;       /* (before: the panel's changes so far; after: MIDI's) */
    if (rc_wants(RC_HALF))
        rc_diff(rc_t_now());
    else
        rc_absorb();
    rc_from_midi = m;
}

/* REC: armed (stopped: PLAY starts the take; playing: the next pattern does), or the take ended */
static void rc_rec_button(void)
{
    if (rc.on || rc.count) {
        rc.punch = 0u;
        if (rc.count) {
            rc.count = 0u;
            count_click = 0u;
            ui.rec = 0u;
            app_say("REC", "OFF");
        }
        rc_end();
        return;
    }
    if (set.rec_mode != RM_NEW && playing_now()) {   /* an overdub: from now */
        rc_start(0);
        return;
    }
    ui.rec ^= 1u;
    rc.punch = 0u;
    app_say("REC", ui.rec ? (!playing_now() ? (set.rec_count ? "PRESS PLAY: COUNT-IN" : "PRESS PLAY")
                                            : "AT THE NEXT PATTERN") : "OFF");
    ui.redraw |= RG_HEAD;
}
/* SEL + REC on EDIT: a punch on what is framed (a pattern, a bar), or off; playing back, it records there only, in at
 * its start, out at its end (REC's MODE: MERGE adds, else it replaces) */
static void rc_punch(uint32_t p, uint32_t lo, uint32_t hi)
{
    if (rc.on)
        rc_end();
    if (rc.punch && rc.punch_p == p && rc.punch_lo == lo) {
        rc.punch = 0u;
        app_say("PUNCH", "OFF");
    } else {
        rc.punch = 1u;
        rc.punch_p = (uint8_t)p;
        rc.punch_lo = (uint16_t)lo;
        rc.punch_hi = (uint16_t)hi;
        app_say("PUNCH", playing_now() ? "ARMED" : "ARMED: PRESS PLAY");
    }
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}

/* while a take plays back, your own settings are aside: swapped in for SAVE (1), and out again (0) */
static void rc_yours(int in)
{
    uint8_t *z = (uint8_t *)&set, *m = (uint8_t *)&rc_shadow;
    uint32_t i;
    (void)in;
    if (!rp.aside)
        return;
    for (i = 0; i < sizeof(settings_t); i++)
        if (rc_musical(i)) {
            uint8_t t = z[i];
            z[i] = m[i];
            m[i] = t;
        }
}

/* SAVE: the events, then the table that goes with them (0: done) */
static int rc_store(void)
{
    if (rc_save())
        return -1;
    return plat_store_save(OBJ_PAT, &pats, sizeof pats);
}

/* --- the SEQ page on a recording (docs/PRD.md 8.4): HITS 1-16 / 17-32 (the pattern's first two bars) show the slice
 * keys recorded on each 16th, the white keys pick one (K1 its slice, or a new hit there; K2 moves it; K3 QUANT; K4
 * left: away); the drum lanes as they were. (TAKE, the whole pattern, is EDIT's: ui/edit.c) */
static uint32_t seq_abs(uint32_t i)      /* a white key's 16th in the pattern (HITS, the view's bars) */
{
    return (ui.seq_lane == SL_BREAK2 ? 16u : 0u) + (i & 15u);
}
static int rc_hit_at(uint32_t p, uint32_t step)   /* the first key hit recorded on that 16th (its index), -1 none */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    int32_t c = (int32_t)(step * RC_TPS);
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
        const rc_ev_t *e = &rc_ev[q->first + i];
        if (e->op == RC_KEY_DN && (int32_t)e->t >= c - (int32_t)RC_TPS / 2 && (int32_t)e->t < c + (int32_t)RC_TPS / 2)
            return (int)i;
    }
    return -1;
}
static int rc_up_of(uint32_t p, uint32_t i)   /* the release that goes with the key hit at i, -1 none */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t k, s = rc_ev[q->first + i].a & 15u;   /* (a down's a: its velocity above the slice) */
    for (k = i + 1u; k < q->n; k += rc_len(&rc_ev[q->first + k]))
        if (rc_ev[q->first + k].op == RC_KEY_UP && (rc_ev[q->first + k].a & 15u) == s)
            return (int)k;
        else if (rc_ev[q->first + k].op == RC_KEY_DN && (rc_ev[q->first + k].a & 15u) == s)
            break;
    return -1;
}
static uint32_t rc_slot_for(uint32_t p, uint32_t t)   /* where an event at tick t goes in pattern p (after its equals) */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i]))
        if (rc_ev[q->first + i].t > t && rc_ev[q->first + i].op != RC_CONT)
            break;
    return i;
}
static int rc_move_hit(uint32_t p, uint32_t i, int32_t dt, int32_t slice)   /* hit i moved dt ticks, or to slice
                                          * (-1: as it is); its release with it. -> its new index */
{
    rc_ev_t dn = rc_ev[pats.p[p].first + i], up;
    int u = rc_up_of(p, i);
    int32_t len = RC_TPS - 10, lim = (int32_t)pat_ticks(p) - 1, t;
    if (u >= 0) {
        up = rc_ev[pats.p[p].first + (uint32_t)u];
        len = (int32_t)up.t - (int32_t)dn.t;
        rc_remove(p, (uint32_t)u, 1u);
    }
    rc_remove(p, i, 1u);
    t = clamp((int32_t)dn.t + dt, 0, lim);
    dn.t = (uint16_t)t;
    if (slice >= 0)
        dn.a = (uint8_t)((dn.a & 0xF0u) | ((uint32_t)slice & 15u));
    up.t = (uint16_t)clamp(t + len, t, lim);
    up.op = RC_KEY_UP;
    up.a = (uint8_t)(dn.a & 15u);
    i = rc_slot_for(p, dn.t);
    (void)rc_insert(p, i, dn);
    (void)rc_insert(p, rc_slot_for(p, up.t), up);
    return (int)i;
}
static void rc_drop_hit(uint32_t p, uint32_t i)   /* hit i and its release, away */
{
    int u = rc_up_of(p, i);
    if (u >= 0)
        rc_remove(p, (uint32_t)u, 1u);
    rc_remove(p, i, 1u);
}

static void seq_value(int i, char *t)
{
    const pat_t *q = pat_now();
    t[0] = 0;
    if (seq_drum()) {                    /* a drum lane: FILL (its hits), ROTATE, CLEAR / 4X4, COPY (from) */
        uint32_t m = q->lane[ui.seq_lane - SL_KICK], n = 0u;
        while (m) {
            n += m & 1u;
            m >>= 1;
        }
        if (i == 0) {
            int_text((int32_t)n, t);
            text_cat(t, " HITS");
        } else if (i == 1)
            text_cat(t, "< >");
        else if (i == 2)
            text_cat(t, "L CLR R 4X4");
        else {
            text_cat(t, "FROM P");
            int_text((int32_t)((set.pattern + NPAT - 1u) % NPAT) + 1, t + 6);
        }
        return;
    }
    {                                    /* HITS: the 16th picked */
        int h = rc_hit_at(set.pattern, ui.seq_step);
        if (i == 0) {
            if (h < 0)
                text_cat(t, "NONE");
            else
                int_text((int32_t)(rc_ev[q->first + (uint32_t)h].a & 15u) + 1, t);
        } else if (i == 1) {
            if (h < 0)
                text_cat(t, "-");
            else
                signed_tenths(((float)rc_ev[q->first + (uint32_t)h].t - (float)(ui.seq_step * RC_TPS)) *
                              (10.0f / (float)RC_TPS), "%", t);
        } else if (i == 2) {
            int_text(q->quant, t);
            text_cat(t, "%");
        } else
            text_cat(t, h < 0 ? "-" : "L AWAY");
    }
}
/* SEQ heard as you edit it (issue #109): stopped, the hit picked or turned sounds, its slice at its velocity, and a
 * drum step put on its role's slice (the Slice Map's, as the lane plays it). Playing, the pattern is the sound: nothing
 * extra. Straight to the engine, never through rc_*: an audition is not recorded. */
static void seq_hear_hit(void)
{
    int h = rc_hit_at(set.pattern, ui.seq_step);
    uint32_t a;
    if (h < 0 || playing_now())
        return;
    a = rc_ev[pat_now()->first + (uint32_t)h].a;   /* (a down's a: the slice, 16 - velocity above it) */
    brk_key_vel((int)(a & 15u), 1, 16u - (a >> 4 & 15u));
    brk_key((int)(a & 15u), 0);          /* (stopped: the slice to its end) */
}
static void seq_hear_drum(uint32_t l)
{
    static const uint8_t ROLE[NLANES] = {ROLE_KICK, ROLE_SNARE, ROLE_HAT};
    if (l < NLANES && !playing_now())
        brk_role_hit(ROLE[l]);
}
static void seq_key(uint32_t i)          /* a white key on SEQ: the 16th to edit, or a drum step on and off */
{
    char t[16];
    if (seq_drum()) {
        uint32_t l = ui.seq_lane - SL_KICK;
        lane_toggle(l, i);
        if (pat_now()->lane[l] >> i & 1u)   /* (put on: heard; taken off: quiet) */
            seq_hear_drum(l);
        return;
    }
    ui.seq_step = (uint8_t)seq_abs(i);
    seq_value(0, t);
    say_int("STEP", (int32_t)ui.seq_step + 1, "");
    app_say(ui.msg[0], t);
    seq_hear_hit();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_turn(int i, int32_t d)
{
    uint32_t p = set.pattern % NPAT;
    pat_t *q = &pats.p[p];
    char t[16];
    static const char *const NM_HITS[4] = {"SLICE", "NUDGE", "QUANT", "DELETE"};
    if (seq_drum()) {
        lane_knob(i, d);
        return;
    }
    if (rc.on) {
        app_warn("SEQ", "RECORDING: EDIT AFTER");
        return;
    }
    if (i == 2) {                        /* QUANT, 5 % a detent */
        q->quant = (uint8_t)clamp((int32_t)q->quant + 5 * d, 0, 100);
        set_dirty = 1u;
    } else {                             /* HITS: the 16th picked */
        int h = rc_hit_at(p, ui.seq_step);
        if (i == 0) {                    /* SLICE: another, past 1 away; none there: a new hit of a 16th */
            if (h >= 0) {
                int32_t s = (int32_t)(rc_ev[q->first + (uint32_t)h].a & 15u) + d;   /* (its velocity kept) */
                if (s < 0)
                    rc_drop_hit(p, (uint32_t)h);
                else
                    (void)rc_move_hit(p, (uint32_t)h, 0, clamp(s, 0, 15));
            } else if (d > 0) {
                rc_ev_t dn, up;
                if (!q->bars) {
                    rc_cut(p);
                    q->bars = (uint8_t)rc_break_bars();
                }
                dn.t = (uint16_t)(ui.seq_step * RC_TPS);
                dn.op = RC_KEY_DN;
                dn.a = (uint8_t)clamp(d - 1, 0, 15);
                up.t = (uint16_t)(dn.t + RC_TPS - 10u);
                up.op = RC_KEY_UP;
                up.a = dn.a;
                if (!rc_insert(p, rc_slot_for(p, dn.t), dn) || !rc_insert(p, rc_slot_for(p, up.t), up))
                    app_warn("SEQ", "RECORDING FULL");
            }
        } else if (i == 1 && h >= 0)     /* NUDGE: a 12th of a 16th a detent */
            (void)rc_move_hit(p, (uint32_t)h, d * (int32_t)(RC_TPS / 12u), -1);
        else if (i == 3 && h >= 0 && d < 0)   /* DELETE (turned left) */
            rc_drop_hit(p, (uint32_t)h);
        set_dirty = 1u;
    }
    seq_value(i, t);
    app_say(NM_HITS[i], t);
    if (i < 2)                           /* SLICE, NUDGE: the hit as it is now (gone: quiet) */
        seq_hear_hit();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_clear(int lane_only)     /* SEL + REC: on SEQ the lane (HITS: the key hits), else the whole pattern */
{
    uint32_t p = set.pattern % NPAT, i;
    pat_t *q = &pats.p[p];
    if (rc.on)
        rc_end();
    if (lane_only && seq_drum()) {
        undo_mark(UNDO_CLEAR);
        q->lane[ui.seq_lane - SL_KICK] = 0u;
    } else if (lane_only && ui.seq_lane < SL_KICK) {
        for (i = 0; i < q->n;) {         /* the key hits, the rest of the recording kept */
            if (rc_ev[q->first + i].op == RC_KEY_DN || rc_ev[q->first + i].op == RC_KEY_UP)
                rc_remove(p, i, 1u);
            else
                i += rc_len(&rc_ev[q->first + i]);
        }
    } else {                             /* the pattern: its recording, its lanes */
        undo_mark(UNDO_CLEAR);
        rc_cut(p);
        q->bars = 0u;
        q->next = RC_SELF;
        q->flags = q->quant = 0u;
        if (!lane_only)
            q->lane[LANE_KICK] = q->lane[LANE_SNARE] = q->lane[LANE_HAT] = 0u;
        if (set.pattern % NPAT == p)
            rp.on = 0u;
    }
    pat_apply();
    set_dirty = 1u;
    app_say("CLEARED", lane_only ? SEQ_LANE_NAME[ui.seq_lane] : "PATTERN");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t keys_lit(const brk_status_t *st)   /* the white keys' lights on a lane's page (TAP: the beat) */
{
    uint32_t m = 0u, l = seq_drum() ? ui.seq_lane - SL_KICK : NLANES, i;
    int32_t now = rc_tick(st) - (int32_t)rp.t0;
    if (ui.page == PG_TAP)
        return st->playing && st->bar16 >= 0 && !(st->bar16 & 3) ? 0xFFFFu : 0u;
    if (l < NLANES) {
        m = pat_now()->lane[l];
        if (st->playing && st->bar16 >= 0)
            m ^= 1u << st->bar16;
        return m;
    }
    for (i = 0; i < 16u; i++)            /* HITS: the 16ths with a hit, the one playing toggled */
        if (rc_hit_at(set.pattern, seq_abs(i)) >= 0)
            m |= 1u << i;
    if (now >= 0 && (uint32_t)now / RC_TPS >= seq_abs(0) && (uint32_t)now / RC_TPS < seq_abs(0) + 16u)
        m ^= 1u << ((uint32_t)now / RC_TPS - seq_abs(0));
    return m;
}

/* the SEQ page: HITS (a bar's 16ths, each the slice of its hit, the other events marks under it), or a drum lane;
 * then the lanes */
static void draw_seq(const brk_status_t *st)
{
    const pat_t *q = pat_now();
    uint32_t i;
    int32_t now = rp.run ? rc_tick(st) - (int32_t)rp.t0 : -1;
    char t[32];
    cv_begin(240, 52, C_BLACK);
    t[0] = 'P';
    int_text((int32_t)set.pattern + 1, t + 1);
    text_cat(t, pat_next >= 0 ? " >" : "  ");
    text_cat(t, SEQ_LANE_NAME[ui.seq_lane % NSEQL]);
    if (ui.seq_lane < SL_KICK) {
        text_cat(t, " BAR ");
        int_text((int32_t)seq_abs(0) / 16 + 1, t + text_len(t));
    }
    cv_text(6, 0, &FONT_XS, t, C_GRAY);
    if (rc.on || ui.rec)
        cv_text(234 - text_w(&FONT_XS, "REC"), 0, &FONT_XS, "REC", rc.on ? th_warn : C_AMB);
    else if (rp.on)
        cv_text(234 - text_w(&FONT_XS, "PLAYS"), 0, &FONT_XS, "PLAYS", C_HI);
    if (ui.seq_lane < SL_KICK)           /* HITS */
        for (i = 0; i < 16u; i++) {
            uint32_t k = seq_abs(i), m = 0u, j;
            int h = rc_hit_at(set.pattern, k);
            int32_t x = 1 + (int32_t)i * 15;
            int on = now >= 0 && (uint32_t)now / RC_TPS == k, sel = k == ui.seq_step;
            cv_rect(x, 16, 13, 32, sel ? C_WHITE : on ? C_BLOCK_HI : (i & 3u) ? C_BLOCK : C_LINE);
            if (sel)
                cv_rect(x + 1, 17, 11, 30, on ? C_BLOCK_HI : C_BLOCK);
            t[0] = 0;
            if (h >= 0)
                int_text((int32_t)(rc_ev[q->first + (uint32_t)h].a & 15u) + 1, t);
            else
                text_cat(t, "-");
            cv_text(x + (13 - text_w(&FONT_XS, t)) / 2, 22, &FONT_XS, t, on ? C_BLACK : h >= 0 ? C_HI : C_GRAY);
            for (j = 0; j < q->n; j += rc_len(&rc_ev[q->first + j])) {   /* the 16th's other events: marks */
                const rc_ev_t *e = &rc_ev[q->first + j];
                if (e->t / RC_TPS != k || e->op == RC_KEY_DN || e->op == RC_KEY_UP || e->op == RC_CONT ||
                    (!e->t && (q->flags & PF_TAKE)))   /* (the take's STATE: not played, the FM-1 as it was) */
                    continue;
                m |= e->op >= RC_SET8 ? 4u : e->op == RC_PAD_DN || e->op == RC_PFX ? 1u : 2u;
            }
            if (m & 1u)
                cv_rect(x + 2, 42, 3, 2, on ? C_BLACK : th_warn);
            if (m & 2u)
                cv_rect(x + 5, 42, 3, 2, on ? C_BLACK : C_WHITE);
            if (m & 4u)
                cv_rect(x + 8, 42, 3, 2, on ? C_BLACK : C_GRAY);
        }
    else
        cv_text(6, 22, &FONT_XS, "THE KEYS: THIS LANE'S STEPS", C_DIM);
    cv_blit(0, 88);
    draw_lanes(st, seq_drum() ? ui.seq_lane - SL_KICK : NLANES);
}
