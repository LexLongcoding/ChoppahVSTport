/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the ARP page (PRD B-55, docs/PRD_LAYER.md). The white keys play slices as on HOME, always. Each black key
 * plays what the pack's key map (KMAP, 3.7: bk_kind) puts on it: its effect pad (the default: no map, or a key the map
 * leaves alone), a loop (L1-L4: a tap latches it at its point, held it plays while held, in phase), a one-shot
 * (S1-S16) or nothing. An effect pad is a slot of the FX
 * library (all but MB COMP) over the whole mix after the chain, on while it is held; SEL + its key latches it (SEL +
 * it again lets it go); latched ones play on on the other pages. The key pressed last, or SELECT, picks the one the
 * page shows: a pad in the FX page's view (PRESETS its effect, K1-K4 its settings, ARP again its next part: MAIN,
 * MORE, MOD), a loop or a shot its knobs (MAIN, MORE). The foot shows all eleven keys, each as what it plays; the
 * middle the key map, the shown key's own. The engine has BRK_PAD_V pad voices: a key pressed gets one (a free one,
 * else the oldest let go, else the oldest), a key let go keeps its voice while it fades or its tail rings.
 * ARP held on another page gives its black keys while held (LY-024). The pads are the pack's when it brought its own
 * (pfx_at). Pack pages and their settings live under GLO > PACK; ARP stays on the live keys and their performance.
 * (Part of app.c's unity: included there in order; the pads' state is in fx.c, which draws them.) */

enum { AK_PAD, AK_LOOP, AK_SHOT, AK_OFF };
static uint8_t arp_kind, arp_li, arp_si, ly_part;   /* the key ARP shows (a pad: pfx_sel), its part (MAIN, MORE) */
static uint8_t pk_section, pk_item;         /* GLO > PACK's cursor: its section (PS_*), the item in it */
static uint8_t arp_key;                  /* the black key shown (0..10) */
static uint8_t arp_kk[NPFX], arp_kx[NPFX];   /* what each black key played as it went down */
static uint8_t shot_pending[NPFX], shot_config[NPFX];
static uint32_t shot_hold_at[NPFX];
static uint8_t arp_mom, arp_used;        /* ARP held on another page: its keys meanwhile; a key played meanwhile */
static uint8_t lk_mode[BRK_LY_LOOPS];    /* a loop key: 0 up, 1 down (a tap so far), 2 held (playing while held) */
static uint32_t lk_t[BRK_LY_LOOPS];      /* when it went down */
static uint32_t lk_sent[BRK_LY_LOOPS];   /* when its last change went to the engine */
static uint8_t ly_lat;                   /* the loops latched (by taps; AUTO's at PLAY) */
static uint32_t arp_bk;                  /* the black keys ARP took down (their release is ARP's too) */
static int arp_here(void) { return ui.page == PG_ARP || arp_mom; }
int arp_chromatic_note(uint32_t key, uint32_t *shot, uint8_t *note)
{
    uint32_t i = arp_si % BRK_LY_SHOTS;
    if (!arp_here() || arp_kind != AK_SHOT || !pack_on() || !lyS[i].d || !ly_shex[i].chromatic || key >= 16u) return 0;
    if (shot) *shot = i;
    if (note) *note = (uint8_t)((ly_shex[i].root + key) & 127u);
    return 1;
}

/* LY-030: the physical key identity is part of every spoken layer announcement.
 * Keep the same compact wording on key-down, latch/hold transitions and shot triggers. */
static void ly_say_loop(uint32_t i, const char *state)
{
    char n[24] = {'L', '0', ' ', 0};
    if (i >= BRK_LY_LOOPS)
        return;
    n[1] = (char)('1' + i);
    text_cat(n, lyL[i].name);
    app_say(n, state);
}
static void ly_say_shot(uint32_t i)
{
    char n[24] = {'S', '0', ' ', 0};
    if (i >= BRK_LY_SHOTS)
        return;
    if (i < 9u)
        n[1] = (char)('1' + i);
    else {
        n[1] = '1';
        n[2] = (char)('0' + (i - 9u));
        n[3] = ' ';
        n[4] = 0;
    }
    text_cat(n, lyS[i].name);
    app_say(n, "");
}

static void pfx_say(uint32_t i)
{
    char n[8] = "PAD ";
    int_text((int32_t)i + 1, n + 4);
    app_say(n, pfx_latched >> i & 1u ? "HOLD" : BRK_FXT_NAME[pfx_at(i)->type % BRK_NFXT]);
}

static uint32_t pfx_pick(uint32_t on, uint32_t busy)   /* the voice a key pressed gets */
{
    uint32_t v, pass, best = BRK_PAD_V;
    for (v = 0; v < BRK_PAD_V; v++)
        if (!pfx_owner[v] && !(busy >> v & 1u))
            return v;
    for (pass = 0; pass < 2u && best == BRK_PAD_V; pass++)   /* the oldest let go (its tail cut), else the oldest */
        for (v = 0; v < BRK_PAD_V; v++) {
            uint32_t o = pfx_owner[v];
            if (!pass && o && on >> (o - 1u) & 1u)
                continue;
            if (best == BRK_PAD_V || (int32_t)(pfx_age[v] - pfx_age[best]) < 0)
                best = v;
        }
    return best;
}

/* every input: voices for the keys just turned on, free ones back, each voice's key's effect to the engine */
static void pfx_update(uint32_t now)
{
    static uint32_t was;
    uint32_t on = pfx_on(), busy = brk_fx_pad_busy(), v, i;
    for (v = 0; v < BRK_PAD_V; v++) {    /* a key let go whose voice is quiet: the voice free */
        i = pfx_owner[v];
        if (i && !(on >> (i - 1u) & 1u) && !(busy >> v & 1u)) {
            pfx_vox[i - 1u] = 0u;
            pfx_owner[v] = 0u;
        }
    }
    for (i = 0; i < NPFX; i++)           /* (only as a key turns on: a key that lost its voice waits for a press) */
        if ((on & ~was) >> i & 1u && !pfx_vox[i] && pfx_at(i)->type != FXT_EMPTY) {
            v = pfx_pick(on, busy);
            if (pfx_owner[v]) {          /* taken over: that key quiet (a latched one let go, so it shows) */
                pfx_vox[pfx_owner[v] - 1u] = 0u;
                pfx_latched &= (uint16_t)~(1u << (pfx_owner[v] - 1u));
            }
            pfx_owner[v] = (uint8_t)(i + 1u);
            pfx_vox[i] = (uint8_t)(v + 1u);
            pfx_age[v] = now;
        }
    was = on;
    for (v = 0; v < BRK_PAD_V; v++)
        if (pfx_owner[v]) {
            i = pfx_owner[v] - 1u;
            brk_fx_set_pad(v, pfx_at(i), on >> i & 1u);
            brk_fx_set_fxx(BRK_FX_SLOTS + v, pfxx_at(i));
        }
}

static void arp_pads_changed(void)       /* the pads' table changed (another pack, or its breaks left): all let go */
{
    pfx_held = pfx_latched = 0u;
    pfx_update(plat_ms());
}

static void ly_loop_key(uint32_t i, int down, uint32_t btn, uint32_t now)
{
    uint8_t b = (uint8_t)(1u << i);
    if (down) {
        lk_mode[i] = 1u;
        lk_t[i] = now;
        arp_kind = AK_LOOP;
        if (arp_li != i)
            ly_part = 0u;
        arp_li = (uint8_t)i;
        if (btn & 1u << B_SEL) {         /* SEL + the key: restart from bar 1 at the next bar (a drop) */
            lk_mode[i] = 0u;
            ly_lat |= b;
            brk_ly_restart(i);
        }
        ly_say_loop(i, ly_lat & b ? "ON" : "OFF");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    lk_sent[i] = now;
    if (lk_mode[i] == 1u) {              /* a tap: latched, or let go, at its point (REC: recorded as played) */
        ly_lat ^= b;
        rc_ly_want(i, ly_lat & b, mq.lset[i].quant);
        ly_say_loop(i, ly_lat & b ? "LATCHED" : "OFF");
    } else if (lk_mode[i] == 2u) {       /* held: off as it is let go */
        ly_lat &= (uint8_t)~b;
        rc_ly_want(i, 0, LYQ_NOW);
    }
    lk_mode[i] = 0u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ly_frame(uint32_t now)       /* every input: a loop key held long enough plays while held */
{
    uint32_t i, hold = (set.ly_hold ? set.ly_hold : 25u) * 10u;
    for (i = 0; i < BRK_LY_LOOPS; i++)
        if (lk_mode[i] == 1u && now - lk_t[i] >= hold) {
            lk_mode[i] = 2u;
            rc_ly_want(i, 1, LYQ_NOW);   /* (in phase, at once) */
            ly_say_loop(i, "HELD");
        }
    {                                    /* the latches as the engine has them (AUTO at PLAY, every loop off at STOP,
                                          * a voice given to another loop): each once its change is in */
        brk_ly_status_t ls;
        brk_ly_status(&ls);
        for (i = 0; i < BRK_LY_LOOPS; i++)
            if (!lk_mode[i] && !(ls.pend >> i & 1u) && now - lk_sent[i] > 100u)
                ly_lat = (uint8_t)((ly_lat & ~(1u << i)) | (ls.on & 1u << i));
    }
}

/* black key i shown (as SELECT picks it, or as it is pressed): its kind's view */
static void arp_show(uint32_t i)
{
    uint32_t x, k = bk_kind(i % NPFX, &x);
    if (arp_key != i)
        ly_part = 0u;
    arp_key = (uint8_t)(i % NPFX);
    if (k == BKK_LOOP) {
        arp_kind = AK_LOOP;
        arp_li = (uint8_t)x;
    } else if (k == BKK_SHOT) {
        arp_kind = AK_SHOT;
        arp_si = (uint8_t)x;
        if (ui.page == PG_ARP) {
            uint8_t f = mq.sset[x % BRK_LY_SHOTS].cut && mq.sset[x % BRK_LY_SHOTS].mode == SHM_ONE ?
                        (uint8_t)x : 0xFFu;
            if (set.transition_fill != f) {
                set.transition_fill = f;
                set_dirty = 1u;
            }
        }
    } else if (k == BKK_OFF)
        arp_kind = AK_OFF;
    else {
        arp_kind = AK_PAD;
        if (pfx_sel != i) {              /* another key: its view from its first part */
            pfx_sel = (uint8_t)i;
            pfx_part = 0u;
        }
    }
}

/* the ARP keys: the black ones, each what the key map puts on it (the white keys stay the slices). They take the keys
 * they use (kdn, kup lose them) */
static void arp_keys(uint32_t *kdn, uint32_t *kup, uint32_t btn, uint32_t now)
{
    uint32_t i;
    ly_frame(now);
    for (i = 0; i < NPFX; i++) {
        uint32_t m = 1u << BK[i];
        if (shot_pending[i] && (arp_bk & m) && !shot_config[i] && now - shot_hold_at[i] >= 350u) {
            shot_config[i] = 1u; ly_part = 0u; ui.redraw |= RG_BLOCKS | RG_FOOT;
            app_say("SHOT", "INSTRUMENT SETTINGS");
        }
    }
    for (i = 0; i < NPFX; i++) {
        uint32_t b = 1u << i, m = 1u << BK[i], k, x;
        if (*kup & m) {
            pfx_held &= (uint16_t)~b;
            if (arp_bk & m) {
                arp_bk &= ~m;
                *kup &= ~m;
                if (arp_kk[i] == BKK_LOOP && lk_mode[arp_kx[i] % BRK_LY_LOOPS])
                    ly_loop_key(arp_kx[i] % BRK_LY_LOOPS, 0, btn, now);
                else if (arp_kk[i] == BKK_SHOT) {
                    if (shot_pending[i]) {
                        if (!shot_config[i]) { rc_ly_hit(arp_kx[i], 1); rc_ly_hit(arp_kx[i], 0); }
                        shot_pending[i] = shot_config[i] = 0u;
                    } else rc_ly_hit(arp_kx[i], 0);
                }
            }
        }
        if (!arp_here() || !(*kdn & m))
            continue;
        *kdn &= ~m;
        arp_bk |= m;
        arp_used = 1u;
        k = bk_kind(i, &x);
        arp_kk[i] = (uint8_t)k;
        arp_kx[i] = (uint8_t)x;
        arp_show(i);
        if (k == BKK_LOOP) {             /* a loop: tap or hold (SEL: off at once) */
            ly_loop_key(x, 1, btn, now);
            continue;
        }
        if (k == BKK_SHOT) {             /* a chromatic shot: tap plays; hold opens its knob view */
            if (ly_shex[x % BRK_LY_SHOTS].chromatic) { shot_pending[i] = 1u; shot_config[i] = 0u; shot_hold_at[i] = now; }
            else { rc_ly_hit(x, 1); ly_say_shot(x); }
        } else if (k == BKK_OFF)
            app_say("KEY", "NOTHING ON IT");
        else {
            if (btn & 1u << B_SEL) {     /* SEL + the key: latched, or let go */
                pfx_latched ^= (uint16_t)b;
            } else
                pfx_held |= (uint16_t)b;
            pfx_say(i);
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    pfx_update(now);
}
/* the black keys lit (by key): a pad on, a loop on (blinking while it waits for its point), a shot sounding; mid: the
 * keys with a loop or a shot on them (they glow, the pads don't) */
static uint32_t arp_lit(uint32_t *mid)
{
    brk_ly_status_t ls;
    uint32_t i, x, k, m = 0u, on = pfx_on();
    brk_ly_status(&ls);
    *mid = 0u;
    for (i = 0; i < NPFX; i++) {
        k = bk_kind(i, &x);
        if (k == BKK_FX ? on >> i & 1u
            : k == BKK_LOOP ? ls.on >> x & 1u || (ls.pend >> x & 1u && (plat_ms() >> 7 & 1u))
            : k == BKK_SHOT ? ls.shots >> x & 1u : 0)
            m |= 1u << i;
        if (k != BKK_FX && k != BKK_OFF)
            *mid |= 1u << BK[i];
    }
    return m;
}

/* the pack's own: its name (upper case, 16 at most), how many loops and shots it brought (on or off) */
static void pk_name(char *t)
{
    uint32_t k;
    for (k = 0; pk_pack && k < 16u && pk_pack->name[k] >= ' ' && pk_pack->name[k] < 127; k++)
        t[k] = pk_pack->name[k];
    t[k] = 0;                            /* (a pack without a name, a v1 pack: none; the tab says YOUR BREAKS) */
}
static uint32_t pk_nloops(void)
{
    uint32_t n = pk_loop ? rd32le(pk_loop) : pk_ovly != 0;
    return n > BRK_LY_LOOPS ? BRK_LY_LOOPS : n;
}
static uint32_t pk_nshots(void)
{
    uint32_t n = pk_shot ? rd32le(pk_shot) : 0u;
    return n > BRK_LY_SHOTS ? BRK_LY_SHOTS : n;
}
static const char *pfx_short(uint32_t i);
/* the pack on or off, or another of its themes: everything that follows it (the layer, the colours, the pads) */
static void pack_apply(void)
{
    uint32_t i;
    ly_scan();
    ly_apply();
    theme_apply(pack_on());
    brk_overlay_on(pack_on());
    if (!pack_on())                      /* (its loops let go: none latched, none held) */
        for (i = 0; i < BRK_LY_LOOPS; i++) {
            lk_mode[i] = 0u;
            ly_lat &= (uint8_t)~(1u << i);
        }
    arp_pads_changed();
    ui.redraw |= RG_ALL;
}

/* --------------------------------------------- GLO > PACK: an accordion --- */
/* (PRD_LAYER 3.4a) GLO > PACK is an accordion, as the FX page: the pack's sections one under another in the rows
 * 44..191, each on a slim line with its count and a small live picture of it; the cursor's section is open where it
 * stands, laid out for what it holds (the pack's name, its themes' colours, the loops' and shots' rows, the pads and
 * the shown one's curve, the break cut at its sixteen slices, the patterns), its parts as tabs at its foot. A section
 * the pack doesn't bring isn't there (the pack off: PACK alone). SELECT walks every item of every section; SEL +
 * SELECT steps the open item's parts; K1-K4 are always the cursor's item's own. ARP remains the performance page. */
enum { PS_PACK, PS_THEME, PS_LOOPS, PS_SHOTS, PS_PADS, PS_SLICES, PS_PATS, PS_MIDI, PS_N };
static const char *const PK_SECTION[PS_N] = {"PACK", "THEMES", "LOOPS", "SHOTS", "FX PADS", "SLICES", "PATTERNS",
                                             "MIDI"};
static uint32_t pk_has(uint32_t s)       /* section s there: the pack brought it (and is on) */
{
    if (s == PS_PACK)
        return 1u;
    if (!n_user || !pack_on())
        return 0u;
    switch (s) {
    case PS_THEME: return pk_them_n > 1u;
    case PS_LOOPS: return pk_nloops() != 0u;
    case PS_SHOTS: return pk_nshots() != 0u;
    case PS_PADS: return pk_pads != 0;
    case PS_SLICES: return 1u;
    case PS_PATS: return pk_patn != 0;
    default: return pk_midi && !pk_midi_invalid;
    }
}
static uint32_t pk_item_count(uint32_t s)
{
    uint32_t n = s == PS_THEME ? pk_them_n : s == PS_LOOPS ? pk_nloops() : s == PS_SHOTS ? pk_nshots()
               : s == PS_PADS ? NPFX : s == PS_SLICES ? BRK_KEYS : s == PS_PATS ? NPAT
               : s == PS_MIDI ? pk_midi_tracks : 1u;
    return n ? n : 1u;
}
static uint32_t pk_parts(uint32_t s)     /* the open item's parts: a loop's and a shot's MAIN MORE, a slice's MAIN FX,
                                          * a pad's effect's (MAIN MORE MOD) */
{
    return s == PS_LOOPS || s == PS_SHOTS || s == PS_SLICES ? 2u
           : s == PS_PADS ? fx_npages(pfx_at(pk_item % NPFX)->type) : 1u;
}
static void pk_fix(void)                 /* the cursor on a section there is, its item and part in range */
{
    if (pk_section >= PS_N || !pk_has(pk_section)) {
        pk_section = PS_PACK;
        pk_item = 0u;
    }
    if (pk_item >= pk_item_count(pk_section))
        pk_item = (uint8_t)(pk_item_count(pk_section) - 1u);
    if (pk_section == PS_PADS) {         /* (the pad's views edit pfx_sel, as on its key) */
        pfx_sel = (uint8_t)(pk_item % NPFX);
        if (pfx_part >= pk_parts(PS_PADS))
            pfx_part = 0u;
    }
    if (ly_part >= pk_parts(pk_section))
        ly_part = 0u;
}
static int pk_walk(int32_t d)            /* one stop along the accordion; 1 / -1: past its end / its start */
{
    uint32_t s = pk_section;
    pk_fix();
    if (d > 0 && pk_item + 1u < pk_item_count(s))
        pk_item++;
    else if (d < 0 && pk_item)
        pk_item--;
    else {
        do
            s = d > 0 ? s + 1u : s - 1u; /* (below 0: past PS_N) */
        while (s < PS_N && !pk_has(s));
        if (s >= PS_N)
            return d > 0 ? 1 : -1;
        pk_section = (uint8_t)s;
        pk_item = (uint8_t)(d > 0 ? 0u : pk_item_count(s) - 1u);
        ly_part = pfx_part = 0u;
    }
    pk_fix();
    return 0;
}
static void arp_pack_select(int32_t d)    /* SELECT on GLO > PACK: sections and items, stopping at either end */
{
    int32_t n = d < 0 ? -d : d, dir = d < 0 ? -1 : 1;
    if (n > 32)
        n = 32;
    while (n-- && !pk_walk(dir))
        ;
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void arp_pack_next_part(void)      /* SEL + SELECT on GLO > PACK: the selected item's next part */
{
    pk_fix();
    if (pk_section == PS_PADS)
        pfx_part = (uint8_t)((pfx_part + 1u) % pk_parts(PS_PADS));
    else if (pk_parts(pk_section) > 1u)
        ly_part ^= 1u;
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void arp_pack_enter(int32_t d)    /* GLO > PACK: its first stop, or the last when entering backwards */
{
    uint32_t s = PS_PACK;
    if (d < 0)
        for (s = PS_N - 1u; s && !pk_has(s); s--)
            ;
    pk_section = (uint8_t)s;
    pk_item = (uint8_t)(d < 0 ? pk_item_count(s) - 1u : 0u);
    ly_part = pfx_part = 0u;
    pk_fix();
}
/* LOOPS / SHOTS: the cursor's loop or shot as its black key's view would show it (its knobs are the same) */
static void pk_as_key(uint8_t *sv)
{
    sv[0] = arp_kind;
    sv[1] = arp_li;
    sv[2] = arp_si;
    arp_kind = pk_section == PS_LOOPS ? AK_LOOP : AK_SHOT;
    arp_li = arp_si = pk_item;
}
static void pk_back(const uint8_t *sv)
{
    arp_kind = sv[0];
    arp_li = sv[1];
    arp_si = sv[2];
}

/* SELECT on ARP: its black keys in order, round. Pack selection is in GLO > PACK. */
static void arp_select(int32_t d)
{
    int32_t n = d < 0 ? -d : d, dir = d < 0 ? -1 : 1;
    if (n > 32)
        n = 32;
    while (n--) {
        uint32_t at = (arp_kind == AK_PAD ? pfx_sel : arp_key) % NPFX;
        arp_show((at + (dir > 0 ? 1u : NPFX - 1u)) % NPFX);
    }
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void arp_next_part(void)          /* ARP again: the shown item's next part, round */
{
    if (arp_kind == AK_OFF)
        ;
    else if (arp_kind != AK_PAD)
        ly_part ^= 1u;
    else
        pfx_part = (uint8_t)((pfx_part + 1u) % fx_npages(pfx_at(pfx_sel)->type));
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* the shown loop's or shot's knobs: MAIN, MORE (docs/PRD_LAYER.md 3.3) */
static const char *const LYQ_NAME[LYQ_N] = {"NOW", "BEAT", "BAR", "LOOP"};
static const char *const SHQ_NAME[SHQ_N] = {"OFF", "1/16", "BEAT"};
static const char *const SHM_NAME[SHM_N] = {"ONE", "GATE", "LOOP"};
static const char *ly_knob_name(uint32_t i)
{
    if (arp_kind == AK_OFF)              /* (nothing to turn) */
        return "";
    static const char *const N[4][4] = {{"LEVEL", "FILTER", "QUANT", "AUTO"}, {"BARS", "FROM", "GROUP", ""},
                                        {"LEVEL", "PITCH", "DECAY", "BREAK"}, {"MODE", "CHOKE", "QUANT", "CHROMA"}};
    if (arp_kind == AK_SHOT && !ly_part && ly_shex[arp_si % BRK_LY_SHOTS].chromatic) {
        static const char *const E[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
        return E[i & 3u];
    }
    return N[(arp_kind == AK_SHOT) * 2u + ly_part][i & 3u];
}
static const char *arp_pack_knob_name(uint32_t i)
{
    static const char *const P[4] = {"ACTIVE", "THEME", "AUTO", ""};
    pk_fix();
    switch (pk_section) {
    case PS_PACK: return n_user ? P[i & 3u] : "";
    case PS_THEME: return i ? "" : "USE";
    case PS_LOOPS:
    case PS_SHOTS: {
        uint8_t sv[3];
        const char *r;
        pk_as_key(sv);
        r = ly_knob_name(i);
        pk_back(sv);
        return r;
    }
    case PS_PADS: return pfx_at(pfx_sel)->type == FXT_EMPTY ? "" : fx_param_name(fxk(), (int)i);
    case PS_SLICES: return (ly_part ? SLX_KNOB : KEY_KNOB)[i & 3u];
    default: return "";
    }
}
static void ly_value(uint32_t i, char *t)
{
    t[0] = 0;
    if (arp_kind == AK_OFF)
        return;
    if (arp_kind == AK_LOOP) {
        const ly_lset_t *l = &mq.lset[arp_li % BRK_LY_LOOPS];
        int32_t v = ly_part ? (i == 0u ? (int32_t)(l->wbars ? l->wbars : lyL[arp_li].bars) : (int32_t)l->wstart + 1)
                    : i == 0u ? (int32_t)l->level : i == 1u ? (int32_t)l->filter : 0;
        if (ly_part && i == 2u) {        /* its group (LY-004): another of its group stops it at its point */
            t[0] = (char)('A' + (l->rsv[0] & 3u));
            t[1] = 0;
            return;
        }
        if (ly_part && i > 1u)
            return;
        if (!ly_part && i == 2u)
            text_cat(t, LYQ_NAME[l->quant % LYQ_N]);
        else if (!ly_part && i == 3u)
            text_cat(t, l->au ? "ON" : "OFF");
        else if (!ly_part && i == 1u && !v)
            text_cat(t, "OPEN");
        else {
            if (!ly_part && i == 1u)
                text_cat(t, v < 0 ? "LP " : "HP ");
            int_text(v < 0 ? -v : v, t + (!ly_part && i == 1u ? 3 : 0));
            if (!ly_part && !i)
                text_cat(t, "%");
        }
        return;
    }
    {
        const ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS];
        const ly_shex_t *x = &ly_shex[arp_si % BRK_LY_SHOTS];
        if (ly_part) {
            if (i == 0u)
                text_cat(t, SHM_NAME[h->mode % SHM_N]);
            else if (i == 1u && h->choke)
                int_text(h->choke, t);
            else if (i == 1u)
                text_cat(t, "OFF");
            else if (i == 2u)
                text_cat(t, SHQ_NAME[h->quant % SHQ_N]);
            else if (i == 3u)
                text_cat(t, x->chromatic ? "ON" : "OFF");
        } else if (x->chromatic) {
            int_text(i == 0u ? x->attack : i == 1u ? x->decay : i == 2u ? x->sustain : x->release, t);
        } else if (i == 0u) {
            int_text(h->level, t);
            text_cat(t, "%");
        } else if (i == 1u) {
            if (h->pitch > 0)
                text_cat(t, "+");
            int_text(h->pitch, t + (h->pitch > 0));
        } else if (i == 2u) {
            if (h->decay)
                int_text(h->decay, t);
            else
                text_cat(t, "OFF");
        } else
            text_cat(t, h->cut ? "CUT" : "OVER");
    }
}
static void arp_pack_knob_value(uint32_t i, char *t)
{
    t[0] = 0;
    pk_fix();
    if (pk_section == PS_LOOPS || pk_section == PS_SHOTS) {
        uint8_t sv[3];
        pk_as_key(sv);
        ly_value(i, t);
        pk_back(sv);
    } else if (pk_section == PS_PADS) {
        if (pfx_at(pfx_sel)->type != FXT_EMPTY)
            fx_value(fxk(), (int)i, t);
    } else if (pk_section == PS_SLICES)
        (ly_part ? slx_knob_value : key_knob_value)((int)pk_item, (int)i, t);
    else if (pk_section == PS_THEME) {
        if (!i)
            text_cat(t, pk_item == pk_theme() ? "ON" : "OFF");
    } else if (pk_section == PS_PACK && n_user) {
        if (i == 0u)
            text_cat(t, pack_on() ? "ON" : "OFF");
        else if (i == 1u && pk_them_n > 1u) {
            int_text((int32_t)pk_theme() + 1, t);
            text_cat(t, "/");
            int_text((int32_t)pk_them_n, t + text_len(t));
        } else if (i == 1u)
            text_cat(t, pk_them ? "1" : "-");
        else if (i == 2u)
            text_cat(t, !pk_nloops() ? "-" : mq.lset[0].au ? "ON" : "OFF");
    }
}
static int32_t step_to(int32_t v, int32_t d, int32_t lo, int32_t hi) { return clamp(v + (d > 0 ? 1 : -1), lo, hi); }
static void ly_turn(uint32_t i, int32_t d)
{
    char t[16];
    if (arp_kind == AK_OFF)
        return;
    if (arp_kind == AK_LOOP) {
        ly_lset_t *l = &mq.lset[arp_li % BRK_LY_LOOPS], p;
        int32_t bars = (int32_t)lyL[arp_li].bars;
        if (ui.btn & 1u << B_SEL) {      /* SEL + a knob: back to the pack's (LY-022) */
            ly_lset_of(arp_li % BRK_LY_LOOPS, &p);
            if (ly_part && i == 0u)
                l->wbars = p.wbars;
            else if (ly_part && i == 1u)
                l->wstart = p.wstart;
            else if (ly_part && i == 2u)
                l->rsv[0] = p.rsv[0];
            else if (ly_part)
                return;
            else if (i == 0u)
                l->level = p.level;
            else if (i == 1u)
                l->filter = p.filter;
            else if (i == 2u)
                l->quant = p.quant;
            else
                l->au = p.au;
        } else if (ly_part) {
            if (i == 0u)
                l->wbars = (uint8_t)step_to(l->wbars ? l->wbars : bars, d, 1, bars > 16 ? 16 : bars);
            else if (i == 1u)
                l->wstart = (uint8_t)step_to(l->wstart, d, 0, bars - 1 < 15 ? bars - 1 : 15);
            else if (i == 2u)
                l->rsv[0] = (uint8_t)step_to(l->rsv[0] & 3u, d, 0, 3);
            else
                return;
        } else if (i == 0u)
            l->level = (uint8_t)clamp((int32_t)l->level + d * 2, 0, 100);
        else if (i == 1u)
            l->filter = (int8_t)clamp((int32_t)l->filter + d, -50, 50);
        else if (i == 2u)
            l->quant = (uint8_t)step_to(l->quant, d, 0, LYQ_N - 1);
        else
            l->au = d > 0;
        brk_ly_loop_cfg(arp_li, ly_lcfg(arp_li));
    } else {
        ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS], p;
        ly_shex_t *x = &ly_shex[arp_si % BRK_LY_SHOTS];
        if (ly_part && i == 3u && !(ui.btn & 1u << B_SEL)) {
            x->chromatic = d > 0;
        } else if (!ly_part && x->chromatic && !(ui.btn & 1u << B_SEL)) {
            uint8_t *v = i == 0u ? &x->attack : i == 1u ? &x->decay : i == 2u ? &x->sustain : &x->release;
            *v = (uint8_t)step_to(*v, d, 0, 127);
        } else if (ui.btn & 1u << B_SEL) {      /* SEL + a knob: back to the pack's (LY-022) */
            ly_sset_of(arp_si % BRK_LY_SHOTS, &p);
            if (ly_part && i == 0u)
                h->mode = p.mode;
            else if (ly_part && i == 1u)
                h->choke = p.choke;
            else if (ly_part && i == 2u)
                h->quant = p.quant;
            else if (ly_part)
                return;
            else if (i == 0u)
                h->level = p.level;
            else if (i == 1u)
                h->pitch = p.pitch;
            else if (i == 2u)
                h->decay = p.decay;
            else
                h->cut = p.cut;
        } else if (ly_part) {
            if (i == 0u)
                h->mode = (uint8_t)step_to(h->mode, d, 0, SHM_N - 1);
            else if (i == 1u)
                h->choke = (uint8_t)step_to(h->choke, d, 0, 4);
            else if (i == 2u)
                h->quant = (uint8_t)step_to(h->quant, d, 0, SHQ_N - 1);
            else
                return;
        } else if (i == 0u)
            h->level = (uint8_t)clamp((int32_t)h->level + d * 2, 0, 100);
        else if (i == 1u)
            h->pitch = (int8_t)clamp((int32_t)h->pitch + d, -24, 24);
        else if (i == 2u)
            h->decay = (uint8_t)clamp((int32_t)h->decay + d, 0, 31);
        else
            h->cut = d > 0;
        brk_ly_shot_cfg(arp_si, ly_scfg(arp_si));
        brk_ly_shot_instrument(arp_si, x->chromatic, x->root, x->attack, x->decay, x->sustain, x->release);
    }
    ly_value(i, t);
    app_say(ly_knob_name(i), t);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

static void arp_pack_knob_turn(uint32_t i, int32_t d)
{
    char t[16];
    pk_fix();
    if (pk_section == PS_LOOPS || pk_section == PS_SHOTS) {
        uint8_t sv[3];
        pk_as_key(sv);
        ly_turn(i, d);
        pk_back(sv);
        return;
    }
    if (pk_section == PS_PADS) {
        if (pfx_at(pfx_sel)->type != FXT_EMPTY)
            fx_knob_turn(fxk(), (int)i, d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (pk_section == PS_SLICES) {
        if (ly_part)
            slx_knob_turn((int)pk_item, (int)i, d);
        else {
            uint8_t key_layer = ui.key_layer;
            ui.key_layer = 0u;           /* MAIN edits the slice's loop, not its effect layer */
            key_knob_turn((int)pk_item, (int)i, d);
            ui.key_layer = key_layer;
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (pk_section == PS_THEME) {        /* K1 USE: the cursor's theme on */
        if (!i && d > 0 && pk_item != pk_theme()) {
            mq.ly_rsv[1] = (uint8_t)pk_item;
            theme_apply(pack_on());
            app_say("THEME", "ON");
            changed();
            ui.redraw |= RG_ALL;
        }
        return;
    }
    if (pk_section != PS_PACK || !n_user)
        return;
    if (i == 0u) {
        if ((d > 0) == pack_on())
            return;
        mq.ly_rsv[2] = (uint8_t)(d > 0 ? mq.ly_rsv[2] & ~PK_OFF : mq.ly_rsv[2] | PK_OFF);
        pack_apply();
    } else if (i == 1u && pk_them_n > 1u) {
        mq.ly_rsv[1] = (uint8_t)step_to((int32_t)pk_theme(), d, 0, (int32_t)pk_them_n - 1);
        theme_apply(pack_on());
        ui.redraw |= RG_ALL;
    } else if (i == 2u && pk_nloops()) {
        mq.lset[0].au = d > 0;
        brk_ly_loop_cfg(0, ly_lcfg(0));
    } else
        return;
    arp_pack_knob_value(i, t);
    app_say(arp_pack_knob_name(i), t);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* PRESETS on a black key that plays a loop or a shot: which of the pack's loops or shots it plays (LY-021), kept with
 * the pack's edits (mq.ly_key); back on the map's own: the pack's again. The settings stay each sample's own */
static void ly_presets(int32_t d)
{
    uint32_t loop = arp_kind == AK_LOOP, n = loop ? ly_nl : ly_ns, x = loop ? arp_li : arp_si, own, k, j;
    const uint8_t *e = pk_kmap && arp_key < NPFX ? pk_kmap + 4u * arp_key : 0;
    if (!n || (arp_kind != AK_LOOP && arp_kind != AK_SHOT))
        return;
    for (j = 0, k = x; j < n; j++) {     /* the next one there is (a loop with no audio: passed) */
        k = (k + (d > 0 ? 1u : n - 1u)) % n;
        if (loop ? lyL[k].d != 0 : lyS[k].d != 0)
            break;
    }
    own = e ? e[1] : 0xFFu;
    mq.ly_key[arp_key % NPFX] = (uint8_t)(k == own ? 0u : k + 1u);
    arp_show(arp_key);
    if (loop)
        ly_say_loop(k, mq.ly_key[arp_key % NPFX] ? "ON THIS KEY" : "THE PACK'S");
    else
        ly_say_shot(k);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* SEL + FX on ARP with an effect pad shown: what it works on (LY-035): the whole MIX, the LAYER (the loops and the
 * shots alone) or the BREAK (all but the layer) */
static void pad_target_step(void)
{
    brk_fxslot_t *f = pfx_at(pfx_sel);
    char t[12] = "PAD ";
    f->rsv[0] = (uint8_t)((f->rsv[0] + 1u) % PAD_TO_N);
    int_text((int32_t)pfx_sel + 1, t + 4);
    text_cat(t, " ON");
    app_say(t, PAD_TO_NAME[f->rsv[0]]);
    pfx_update(plat_ms());
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* "4 BREAKS", appended */
static void count_cat(char *t, uint32_t n, const char *one, const char *many)
{
    if (t[0])
        text_cat(t, "  ");
    int_text((int32_t)n, t + text_len(t));
    text_cat(t, " ");
    text_cat(t, n == 1u ? one : many);
}
#define PK_TOP 44                        /* the accordion's rows (to 191), three strips of 50, 50, 48 */
#define PK_H 148
#define PK_ROW 12                        /* a folded section's line */
static void pk_rtext(int32_t y, const char *t, uint16_t c) { cv_text(234 - text_w(&FONT_T, t), y, &FONT_T, t, c); }
static void pk_swatch(int32_t x, int32_t y, uint32_t th, int32_t w, int32_t h)   /* theme th's 8 colours */
{
    const uint8_t *c = pk_them + 16u * th;
    uint32_t k;
    for (k = 0; pk_them && k < 8u; k++)
        cv_rect(x + (int32_t)k * w, y, w - (w > 3), h, (uint16_t)(c[2u * k] | c[2u * k + 1u] << 8));
}
static uint32_t pk_slice_lit(const brk_status_t *st)   /* the white key whose slice sounds, 16 none */
{
    const brk_break_t *b = brk_get_break();
    if (!st->playing || st->slice < 0 || !b || !b->nslices)
        return 16u;
    return b->nslices > BRK_KEYS ? (uint32_t)st->slice * BRK_KEYS / b->nslices : (uint32_t)st->slice;
}
/* section s folded, its line at y (x0, w: a column of two when the pack brings many): its count in a box, its name,
 * a small picture of it now (the full width only), its state */
static void pk_line(uint32_t s, int32_t x0, int32_t w, int32_t y, const brk_ly_status_t *ls, const brk_status_t *st)
{
    uint32_t i, n = pk_item_count(s), lit = 0u, on = pack_on(), pic = w > 200;
    uint16_t c = C_DIM;
    char t[20];
    t[0] = 0;
    if (s == PS_PACK)
        cv_rect(x0 + 5, y + 1, 10, 10, on ? C_HI : C_AMB);
    else {
        cv_rect(x0 + 5, y + 1, 10, 10, C_LINE);
        int_text((int32_t)n, t);
        cv_text(x0 + 5 + (10 - text_w(&FONT_T, t)) / 2, y, &FONT_T, t, C_WHITE);
        t[0] = 0;
    }
    cv_text(x0 + 20, y, &FONT_T, PK_SECTION[s], C_GRAY);
    switch (s) {
    case PS_PACK:
        if (pic) {
            pk_name(t);
            cv_text(64, y, &FONT_T, t[0] ? t : "YOUR BREAKS", C_GRAY);
            t[0] = 0;
        }
        text_cat(t, on ? "ON" : "OFF");
        c = on ? C_HI : C_AMB;
        break;
    case PS_THEME:
        if (pic)
            pk_swatch(96, y + 2, pk_theme(), 9, 8);
        int_text((int32_t)pk_theme() + 1, t);
        text_cat(t, "/");
        int_text((int32_t)n, t + text_len(t));
        break;
    case PS_LOOPS:
        for (i = 0; i < n; i++) {
            uint32_t pl = ls->on >> i & 1u;
            lit += pl;
            if (!pic)
                continue;
            cv_rect(96 + (int32_t)i * 26, y + 3, 24, 6, pl ? C_DIM : C_BLOCK);
            if (pl)
                cv_rect(96 + (int32_t)i * 26 + (int32_t)(ls->ph[i] * 23u / 256u), y + 2, 1, 8, C_HI);
        }
        break;
    case PS_SHOTS:
        for (i = 0; i < n; i++) {
            lit += ls->shots >> i & 1u;
            if (pic)
                cv_rect(96 + (int32_t)i * 7, y + 3, 6, 6, ls->shots >> i & 1u ? C_HI : C_BLOCK);
        }
        break;
    case PS_PADS:
        for (i = 0; i < NPFX; i++) {
            uint32_t pd = pfx_on() >> i & 1u;
            lit += pd;
            if (!pic)
                continue;
            cv_rect(96 + (int32_t)i * 10, y + 3, 8, 6, pd ? C_HI : pfx_at(i)->type == FXT_EMPTY ? C_BLACK : C_BLOCK);
            if (pfx_latched >> i & 1u)
                cv_rect(96 + (int32_t)i * 10, y + 10, 8, 1, C_AMB);
        }
        break;
    case PS_SLICES: {
        uint32_t sl = pk_slice_lit(st);
        for (i = 0; pic && i < BRK_KEYS; i++)
            cv_rect(96 + (int32_t)i * 7, y + 3, 6, 6, i == sl ? C_HI : set.slx[i].type ? C_DIM : C_BLOCK);
        break;
    }
    case PS_PATS:
        for (i = 0; pic && i < NPAT; i++)
            cv_rect(96 + (int32_t)i * 7, y + 3, 6, 6, pats.p[i].bars ? C_DIM : C_BLOCK);
        break;
    default:
        if (pic)
            count_cat(t, n, "TRACK", "TRACKS");
        break;
    }
    if (lit) {                           /* how many sound now */
        int_text((int32_t)lit, t);
        text_cat(t, " ON");
        c = C_HI;
    }
    cv_text(x0 + w - 4 - text_w(&FONT_T, t), y, &FONT_T, t, c);
}
/* the open section's own picture, in the box x 4..235, rows top..top+ch */
static void pk_body(uint32_t s, int32_t top, int32_t ch, const brk_ly_status_t *ls, const brk_status_t *st)
{
    uint32_t i, n = pk_item_count(s), on = pack_on();
    int32_t x, y, rows, first;
    char t[48];
    t[0] = 0;
    switch (s) {
    case PS_PACK: {                      /* its name large in its colours, who made it, what it holds, its theme */
        int32_t big;
        pk_name(t);
        if (!t[0])
            text_cat(t, n_user ? "YOUR BREAKS" : "NO PACK");
        big = ch >= 54 && text2_w(&FONT_B, t) <= 226;
        if (big)
            cv_text2(8, top + 1, &FONT_B, t, on ? C_HI : C_GRAY);
        else
            cv_text(8, top + 2, &FONT_B, t, on ? C_HI : C_GRAY);
        y = top + (big ? 34 : 19);
        t[0] = 0;
        for (i = 0; pk_pack && i < 16u && pk_pack->author[i] >= ' ' && pk_pack->author[i] < 127; i++)
            t[i] = pk_pack->author[i];
        t[i] = 0;
        if (t[0] && ch >= 40) {
            cv_text(8, y, &FONT_XS, "BY", C_DIM);
            cv_text(24, y, &FONT_XS, t, C_GRAY);
        }
        if (pk_them && on)
            pk_swatch(156, y + 1, pk_theme(), 10, 7);
        y = top + ch - 11;
        t[0] = 0;
        if (!n_user)
            text_cat(t, "PACKS: CHOPPAH.APP");
        else if (!on)
            text_cat(t, "OFF: THE FM-1'S OWN THEME AND PADS");
        else {
            count_cat(t, n_user, "BREAK", "BREAKS");
            if (pk_nloops())
                count_cat(t, pk_nloops(), "LOOP", "LOOPS");
            if (pk_nshots())
                count_cat(t, pk_nshots(), "SHOT", "SHOTS");
            if (pk_pads)
                text_cat(t, "  PADS");
        }
        cv_text(8, y, &FONT_XS, t, n_user && !on ? C_AMB : C_GRAY);
        return;
    }
    case PS_THEME: {                     /* each theme a tile of its colours: the cursor's framed, the one on lit */
        int32_t w = (228 - ((int32_t)n - 1) * 6) / (int32_t)n, h = ch - 14;
        if (w > 48)
            w = 48;
        if (h > 30)
            h = 30;
        for (i = 0; i < n; i++) {
            x = 8 + (int32_t)i * (w + 6);
            if (i == pk_item)
                cv_frame(x - 2, top + 2, w + 4, h + 4, C_WHITE);
            pk_swatch(x, top + 4, i, w / 8, h);
            t[0] = 0;
            int_text((int32_t)i + 1, t);
            if (i == pk_theme())
                text_cat(t, " ON");
            cv_text(x, top + h + 7, &FONT_T, t, i == pk_theme() ? C_HI : i == pk_item ? C_WHITE : C_DIM);
        }
        return;
    }
    case PS_LOOPS:
    case PS_SHOTS: {                     /* a row each: its key, name, where it plays (or how), its state */
        uint32_t lp = s == PS_LOOPS;
        int32_t rh = lp && (int32_t)n * 22 <= ch ? 22 : 12;   /* (few loops: each its bars drawn out) */
        rows = ch / rh;
        first = (int32_t)pk_item - rows / 2;
        if (first > (int32_t)n - rows)
            first = (int32_t)n - rows;
        if (first < 0)
            first = 0;
        for (i = (uint32_t)first; i < n && (int32_t)i < first + rows; i++) {
            uint32_t here = i == pk_item, pl = lp ? ls->on >> i & 1u : ls->shots >> i & 1u, has;
            const char *nm = lp ? lyL[i].name : lyS[i].name;
            has = lp ? lyL[i].d != 0 : lyS[i].d != 0;
            y = top + 1 + ((int32_t)i - first) * rh;
            if (here) {
                cv_rect(4, y, 232, rh - 1, C_BLOCK);
                cv_rect(4, y, 2, rh - 1, C_WHITE);
            }
            t[0] = lp ? 'L' : 'S';
            t[1] = 0;
            int_text((int32_t)i + 1, t + 1);
            cv_rect(9, y + 1, 16, 9, pl ? C_HI : C_BLACK);
            cv_text(9 + (16 - text_w(&FONT_T, t)) / 2, y - 1, &FONT_T, t, pl ? C_BLACK : here ? C_WHITE : C_DIM);
            cv_text(30, y - 1, &FONT_T, has && nm[0] ? nm : "-", here ? C_WHITE : has ? C_GRAY : C_DIM);
            if (!has)
                continue;
            if (lp) {
                const ly_lset_t *l = &mq.lset[i % BRK_LY_LOOPS];
                t[0] = 0;
                int_text((int32_t)lyL[i].bars, t);
                text_cat(t, "B");
                cv_text(100, y - 1, &FONT_T, t, C_DIM);
                if (rh > 12) {           /* its bars across, its window lit, where in it it plays */
                    uint32_t nb = lyL[i].bars ? lyL[i].bars : 1u, b, w0 = l->wstart, wb = l->wbars ? l->wbars : nb;
                    int32_t bw = 200 / (int32_t)(nb > 16u ? 16u : nb);
                    for (b = 0; b < nb && b < 16u; b++)
                        cv_rect(30 + (int32_t)b * bw, y + 13, bw - 2, 5,
                                b >= w0 && b < w0 + wb ? (pl ? C_DIM : C_LINE) : C_BLOCK);
                    if (pl)
                        cv_rect(30 + (int32_t)w0 * bw + (int32_t)(ls->ph[i] * (uint32_t)bw * wb / 256u), y + 11, 2,
                                9, C_HI);
                } else {
                    cv_rect(122, y + 4, 66, 3, C_LINE);
                    if (pl)
                        cv_rect(122 + (int32_t)(ls->ph[i] * 64u / 256u), y + 1, 2, 9, C_HI);
                }
                pk_rtext(y - 1, ls->pend >> i & 1u ? "NEXT" : ly_lat >> i & 1u ? "LATCH" : pl ? "ON" : l->au ? "AUTO"
                         : LYQ_NAME[l->quant % LYQ_N], ls->pend >> i & 1u || (!pl && l->au) ? C_AMB : pl ? C_HI : C_DIM);
            } else {
                const ly_sset_t *h = &mq.sset[i % BRK_LY_SHOTS];
                cv_text(100, y - 1, &FONT_T, SHM_NAME[h->mode % SHM_N], C_DIM);
                if (h->cut)
                    cv_text(140, y - 1, &FONT_T, "CUT", C_AMB);
                pct_text((float)h->level * 0.01f, t);
                pk_rtext(y - 1, t, here ? C_WHITE : C_GRAY);
            }
        }
        return;
    }
    case PS_PADS: {                      /* the eleven pads, then the cursor's effect as it sounds */
        const brk_fxslot_t *f = pfx_at(pk_item);
        float p[4];
        int32_t ph = ch - 15, ym;
        for (i = 0; i < NPFX; i++) {
            uint32_t pon = pfx_on() >> i & 1u, here = i == pk_item;
            const char *nm = pfx_short(i);
            x = 8 + (int32_t)i * 20;
            cv_rect(x, top + 2, 19, 11, pon ? C_HI : here ? C_WHITE : C_BLOCK);
            cv_text(x + (19 - text_w(&FONT_T, nm)) / 2, top + 1, &FONT_T, nm, pon || here ? C_BLACK : C_GRAY);
            if (pfx_latched >> i & 1u)
                cv_rect(x, top + 13, 19, 1, C_AMB);
        }
        if (f->type == FXT_EMPTY) {
            cv_text(8, top + 18, &FONT_T, "EMPTY: SEL + PRESETS PUTS AN EFFECT", C_DIM);
            return;
        }
        for (i = 0; i < 3u; i++)
            p[i] = f->p[i];
        p[3] = f->mix;
        ym = top + 15 + ph / 2;
        if (ph >= 14)
            st_plot(f->type % BRK_NFXT, 8, 196, ym, (float)(ph / 2 - 2), p, pfxx_at(pk_item)->x, plat_ms(), 1u, C_HI);
        cv_text(8, top + 15, &FONT_T, BRK_FXT_NAME[f->type % BRK_NFXT], C_WHITE);
        st_ring(220, ym, f->mix, C_HI);
        cv_text(222 - text_w(&FONT_T, PAD_TO_NAME[f->rsv[0] % PAD_TO_N]) / 2 - 2, ym + 8, &FONT_T,
                PAD_TO_NAME[f->rsv[0] % PAD_TO_N], C_DIM);
        return;
    }
    case PS_SLICES: {                    /* the break at its sixteen slices: the cursor's framed, the one sounding lit;
                                          * under each its number (FX: its effect) */
        const brk_break_t *b = brk_get_break();
        uint32_t sl = pk_slice_lit(st), j;
        int32_t wh = ch - 12, cy = top + 1 + wh / 2, sc = wh / 2 - 1;
        for (i = 0; i < BRK_KEYS; i++) {
            uint32_t a, z, here = i == pk_item, fx = set.slx[i].type;
            x = 6 + (int32_t)i * 14;
            if (here)
                cv_rect(x, top + 1, 13, wh, C_BLOCK);
            if (b && b->len && i < b->nslices) {
                a = b->slice[i] * 240u / b->len;
                z = b->slice[i + 1u] * 240u / b->len;
                for (j = 0; j < 13u && z > a; j++) {
                    uint32_t q = a + j * (z - a) / 13u;
                    q = q > 239u ? 239u : q;
                    wave_draw_col(x + (int32_t)j, cy, sc, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q], 24u,
                                  i == sl || here ? WV_LIT : WV_GRAY);
                }
            }
            if (fx)
                cv_rect(x, top + 1, 13, 2, C_AMB);
            if (here)
                cv_frame(x - 1, top, 15, wh + 2, C_WHITE);
            t[0] = 0;
            if (ly_part)
                text_cat(t, fx ? SLX_TAG[fx % BRK_SLX] : "-");
            else
                int_text((int32_t)i + 1, t);
            cv_text(x + (13 - text_w(&FONT_T, t)) / 2, top + wh + 1, &FONT_T, t,
                    here ? C_WHITE : ly_part && fx ? C_AMB : C_DIM);
        }
        return;
    }
    case PS_PATS: {                      /* each a column as long as it is (its bars), the cursor's framed */
        const pat_t *pp = &pats.p[pk_item % NPAT];
        int32_t wh = ch - 13;
        for (i = 0; i < NPAT; i++) {
            int32_t bh = pats.p[i].bars ? (int32_t)pats.p[i].bars * wh / (int32_t)RC_BARS_MAX : 1;
            x = 6 + (int32_t)i * 14;
            cv_rect(x, top + 1 + wh - bh, 12, bh, i == pk_item ? C_HI : pats.p[i].bars ? C_DIM : C_LINE);
            if (i == pk_item)
                cv_frame(x - 1, top, 14, wh + 2, C_WHITE);
        }
        if (pp->bars) {
            int_text((int32_t)pp->bars, t);
            text_cat(t, pp->bars > 1u ? " BARS  " : " BAR  ");
            int_text((int32_t)pp->n, t + text_len(t));
            text_cat(t, " EVENTS  NEXT ");
            if (pp->next == RC_SELF)
                text_cat(t, "ITSELF");
            else
                int_text((int32_t)pp->next + 1, t + text_len(t));
        } else
            text_cat(t, "EMPTY");
        cv_text(8, top + wh + 1, &FONT_T, t, C_GRAY);
        return;
    }
    default:
        text_cat(t, "PLAYED FROM THE PACK, AS IT CAME");
        cv_text(8, top + 2, &FONT_T, t, C_GRAY);
        return;
    }
}
/* section s open at y, h rows: its line (the cursor's), its picture, its parts */
static void pk_open(uint32_t s, int32_t y, int32_t h, const brk_ly_status_t *ls, const brk_status_t *st)
{
    static const char *const PN[2][2] = {{"MAIN", "MORE"}, {"MAIN", "FX"}};
    uint32_t i, np = pk_parts(s), sel = s == PS_PADS ? pfx_part : ly_part, n = pk_item_count(s);
    int32_t top = y + 15, ch = h - 15 - (np > 1u ? 14 : 2), w;
    char t[16];
    cv_rect(0, y, 240, h, C_BLOCK);
    cv_rect(0, y, 2, h, C_HI);
    cv_rect(5, y + 2, 10, 10, C_HI);
    t[0] = 0;
    if (s != PS_PACK)
        int_text((int32_t)n, t);
    cv_text(5 + (10 - text_w(&FONT_T, t)) / 2, y + 1, &FONT_T, t, C_BLACK);
    cv_text(20, y + 2, &FONT_XS, PK_SECTION[s], C_WHITE);
    t[0] = 0;
    if (s == PS_PACK)
        text_cat(t, !n_user ? "" : pack_on() ? "ACTIVE" : "OFF");
    else if (n > 1u) {
        int_text((int32_t)pk_item + 1, t);
        text_cat(t, "/");
        int_text((int32_t)n, t + text_len(t));
    }
    pk_rtext(y + 1, t, s == PS_PACK && !pack_on() ? C_AMB : C_HI);
    cv_rect(4, top, 232, ch, C_BLACK);
    pk_body(s, top, ch, ls, st);
    if (np < 2u)
        return;
    w = (228 - (int32_t)(np - 1u) * 6) / (int32_t)np;
    for (i = 0; i < np; i++) {
        const char *nm = s == PS_PADS ? XP_NAME[i % NXP] : PN[s == PS_SLICES][i & 1u];
        int32_t cx = 6 + (int32_t)i * (w + 6);
        cv_rect(cx, y + h - 13, w, 11, i == sel ? C_HI : C_BLACK);
        cv_text(cx + (w - text_w(&FONT_T, nm)) / 2, y + h - 14, &FONT_T, nm, i == sel ? C_BLACK : C_GRAY);
    }
}
static void draw_pack(void)
{
    brk_ly_status_t ls;
    brk_status_t st;
    uint8_t at[PS_N];
    uint32_t s, n = 0u, o = 0u, k, two, nb, na;
    int32_t y, yo, oy, sh, open;
    pk_fix();
    brk_ly_status(&ls);
    brk_status(&st);
    for (s = 0; s < PS_N; s++)
        if (pk_has(s)) {
            if (s == pk_section)
                o = n;
            at[n++] = (uint8_t)s;
        }
    two = n > 6u;                        /* many: the folded lines two a row (as the FX page's under an MB COMP) */
    nb = two ? (o + 1u) / 2u : o;        /* rows of folded lines above the open one, and below */
    na = two ? (n - o) / 2u : n - o - 1u;
    open = PK_H - 2 - (int32_t)(nb + na) * (PK_ROW + 1);
    if (open > 96)
        open = 96;
    yo = 1 + (int32_t)nb * (PK_ROW + 1);
    for (k = 0; k < 3u; k++) {
        oy = (int32_t)k * 50;
        sh = k == 2u ? 48 : 50;
        cv_begin(240, (uint32_t)sh, C_BLACK);
        for (s = 0; s < n; s++) {
            uint32_t j = s < o ? s : s - o - 1u;   /* its place in its group (above / below) */
            int32_t x0 = two ? (int32_t)(j & 1u) * 120 : 0, w = two ? 120 : 240;
            if (s == o)
                y = yo;
            else
                y = (s < o ? 1 : yo + open + 1) + (int32_t)(two ? j / 2u : j) * (PK_ROW + 1);
            if (y + (s == o ? open : PK_ROW) <= oy || y >= oy + sh)
                continue;
            if (s == o)
                pk_open(at[s], y - oy, open, &ls, &st);
            else
                pk_line(at[s], x0, w, y - oy, &ls, &st);
        }
        y = yo + open + 1 + (int32_t)na * (PK_ROW + 1);
        if (y + 14 <= PK_H) {            /* section-aware help: name the object and its available parameter bank */
            static const char *const HINT[PS_N] = {
                "SELECT: ITEM  SEL+SELECT: PARTS", "SELECT: THEME",
                "SELECT: LOOP  SEL+SELECT: MAIN / MORE", "SELECT: SHOT  SEL+SELECT: MAIN / MORE",
                "SELECT: PAD  SEL+SELECT: EFFECT PARTS", "SELECT: SLICE  SEL+SELECT: MAIN / FX",
                "SELECT: PATTERN", "SELECT: TRACK"};
            const char *hint = n == 1u ? "K1 PUTS THE PACK BACK ON" : HINT[pk_section];
            cv_text(6, y + 2 - oy, &FONT_T, hint, C_DIM);
        }
        cv_blit(0, (uint32_t)(PK_TOP + oy));
    }
}
static void arp_pack_draw(void) { draw_pack(); }
static void arp_pack_label(char *t)     /* GLO's header: the pack, or its selected section, item and part */
{
    pk_fix();
    t[0] = 0;
    if (pk_section == PS_PACK) {
        pk_name(t);
        if (!t[0])
            text_cat(t, n_user ? "YOUR BREAKS" : "NO PACK");
    } else {
        text_cat(t, PK_SECTION[pk_section]);
        if (pk_item_count(pk_section) > 1u) {
            text_cat(t, " ");
            int_text((int32_t)pk_item + 1, t + text_len(t));
        }
        if (pk_section == PS_PADS && FXPG) {
            text_cat(t, " ");
            text_cat(t, fx_part_name());
        } else if (pk_parts(pk_section) > 1u)
            text_cat(t, ly_part ? (pk_section == PS_SLICES ? " FX" : " MORE") : " MAIN");
    }
    if (n_user && !pack_on())
        text_cat(t, " OFF");
}
/* black key i as the key map shows it, into t: "S3 BOMBA", "L1 OVERLAY", "A RISER", "REVERB", "-" */
static const char *const KK_TAG[BKK_N] = {"", "L", "S", "", ""};
static void key_label(uint32_t i, char *t)
{
    uint32_t x, k = bk_kind(i, &x);
    t[0] = 0;
    if (k == BKK_LOOP || k == BKK_SHOT) {
        text_cat(t, KK_TAG[k]);
        int_text((int32_t)x + 1, t + text_len(t));
        text_cat(t, " ");
        text_cat(t, k == BKK_LOOP ? lyL[x].name : lyS[x].name);
    } else if (k == BKK_OFF)
        text_cat(t, "-");
    else
        text_cat(t, BRK_FXT_NAME[pfx_at(i)->type % BRK_NFXT]);
}
/* ARP's performance view: the key strip names all eleven black keys; loop lanes show live phase, while a shot or empty
 * key keeps its own view. Active loops can stay visible above a shot without floating over its envelope. */
static void draw_loop_lanes(const brk_ly_status_t *ls, int compact)
{
    static const uint8_t wave[30] = {2, 4, 7, 10, 8, 3, 5, 9, 14, 10, 5, 7, 12, 15, 8,
                                     4, 6, 11, 9, 3, 5, 13, 10, 7, 4, 9, 12, 6, 3, 5};
    static const char *const slot[BRK_LY_LOOPS] = {"L1", "L2", "L3", "L4"};
    uint32_t bands = compact ? 1u : 2u, rows = compact ? BRK_LY_LOOPS : 2u, band;
    for (band = 0; band < bands; band++) {
        uint32_t r;
        int32_t oy = (int32_t)band * 52;
        cv_begin(240, 52, C_BLACK);       /* opaque redraw: no trails across another lane or page */
        for (r = 0; r < rows; r++) {
            uint32_t li = compact ? r : band * 2u + r, b;
            uint32_t on = ls->on >> li & 1u, pending = ls->pend >> li & 1u;
            uint32_t head = (uint32_t)ls->ph[li] * 30u / 256u;
            int selected = !compact && arp_kind == AK_LOOP && arp_li == li;
            int32_t h = compact ? 12 : 18;
            int32_t y = (compact ? 1 + (int32_t)r * 13 : 5 + (int32_t)r * 25);
            int32_t mid = y + h / 2;
            uint16_t signal = pending ? C_AMB : on ? C_HI : C_LINE;
            cv_rect(8, y, 28, h, on ? C_BLOCK_HI : C_BLOCK);
            cv_text(13, y + (compact ? 0 : 4), &FONT_T, slot[li], on ? C_WHITE : pending ? C_AMB : C_GRAY);
            if (selected)
                cv_frame(7, y - 1, 30, h + 2, C_WHITE);
            else if (!compact && pending)
                cv_frame(7, y - 1, 30, h + 2, C_AMB);
            cv_rect(36, mid, 8, 1, signal); /* the signal leaves its L1–L4 source tag */
            cv_rect(44, mid, 180, 1, C_BLOCK);
            for (b = 0; b < 30u; b++) {
                int32_t x = 45 + (int32_t)b * 6;
                int32_t hh = compact ? 1 + (int32_t)(wave[b] * 6u / 15u) : (int32_t)wave[b];
                uint16_t color = on && b < head ? C_HI : on ? C_BLOCK_HI : C_BLOCK;
                cv_rect(x, mid - hh / 2, 4, hh, color);
                if (on && b == head)
                    cv_rect(x + 1, y, 1, h, C_WHITE);
            }
        }
        cv_blit(0, (uint32_t)(88 + oy));
    }
}
static void draw_layer(void)
{
    brk_ly_status_t ls;
    uint32_t i;
    brk_ly_status(&ls);
    if (ui.shown < 0) {                  /* held keys keep their live view above the performance lanes */
        cv_begin(240, 44, C_BLACK);
        if (arp_kind == AK_LOOP) {
            uint32_t on = ls.on >> arp_li & 1u, pe = ls.pend >> arp_li & 1u;
            cv_rect(8, 10, 3, 24, pe ? C_AMB : on ? C_HI : C_LINE);
            cv_text(20, 9, &FONT_B, lyL[arp_li].name, C_WHITE);
            cv_rect(222, 18, 7, 7, pe ? C_AMB : on ? C_HI : ly_lat >> arp_li & 1u ? C_AMB : C_LINE);
        } else if (arp_kind == AK_SHOT) {
            const ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS];
            uint32_t on = ls.shots >> arp_si & 1u;
            uint16_t c = h->cut ? C_AMB : on ? C_HI : C_LINE;
            cv_rect(8, 10, 3, 24, c);
            cv_text(20, 9, &FONT_B, lyS[arp_si].name, C_WHITE);
            cv_rect(222, 18, 7, 7, c);
        } else {
            cv_rect(8, 10, 3, 24, C_LINE);
            cv_frame(20, 12, 24, 20, C_LINE);
            cv_rect(25, 21, 14, 1, C_DIM);
        }
        cv_rect(8, 40, 224, 1, C_LINE);
        cv_blit(0, 44u);
    }
    if (arp_kind == AK_LOOP) {
        draw_loop_lanes(&ls, 0);
    } else if (arp_kind == AK_SHOT) {
        const ly_sset_t *h = &mq.sset[arp_si % BRK_LY_SHOTS];
        uint32_t on = ls.shots >> arp_si & 1u, loops = ls.on | ls.pend;
        uint32_t bands = loops ? 1u : 2u;
        uint16_t color = h->cut ? C_AMB : on ? C_HI : C_BLOCK_HI;
        if (loops)
            draw_loop_lanes(&ls, 1);      /* the live overlay gets its own strip above the shot */
        for (i = 0; i < bands; i++) {
            uint32_t b;
            int32_t oy = loops ? 0 : (int32_t)i * 52;
            int32_t mid = loops ? 26 : 52;
            cv_begin(240, 52, C_BLACK);
            if (loops)
                cv_rect(8, 0, 224, 1, C_LINE);
            else if (i == 1u)
                cv_rect(8, 0, 224, 1, C_LINE);
            for (b = 0; b < 32u; b++) {
                uint32_t amp = h->mode == SHM_LOOP ? 32u : h->mode == SHM_GATE && b < 24u ? 30u : 32u - b;
                uint32_t level = amp * (uint32_t)h->level / 100u;
                int32_t x = 10 + (int32_t)b * 7, hh = 3 + (int32_t)level;
                int32_t top = mid - hh / 2, bot = top + hh;
                int32_t a = top > oy ? top : oy, z = bot < oy + 52 ? bot : oy + 52;
                if (z > a)
                    cv_rect(x, a - oy, 4, z - a, color);
            }
            cv_blit(0, (uint32_t)(loops ? 140 : 88 + oy));
        }
    } else {
        for (i = 0; i < 2u; i++) {
            int32_t oy = (int32_t)i * 52;
            cv_begin(240, 52, C_BLACK);
            cv_frame(76, 6, 88, 40, C_LINE);
            cv_rect(108, 25, 24, 2, C_DIM);
            cv_blit(0, (uint32_t)(88 + oy));
        }
    }
}
static const char *pfx_short(uint32_t i) /* the foot's label: the key's effect in three letters (FILTER its mode) */
{
    static const char *const FX3[BRK_NFXT] = {"-", "LP", "CRN", "DRV", "PCH", "FLG", "RNG", "TRM", "VRB", "DLY", "EQ",
                                              "TPE", "MB", "CLP", "BGT"};
    const brk_fxslot_t *s = pfx_at(i);
    if (s->type == FXT_FILTER)
        return s->p[2] < 0.33f ? "LP" : s->p[2] < 0.67f ? "BP" : "HP";
    return FX3[s->type % BRK_NFXT];
}
/* the foot's label for black key i: its effect's three letters, L1, S3, nothing; *k its kind */
static const char *key_short(uint32_t i, char *t, uint32_t *k)
{
    uint32_t x;
    *k = bk_kind(i, &x);
    t[0] = 0;
    if (*k == BKK_FX)
        return pfx_short(i);
    if (*k == BKK_LOOP || *k == BKK_SHOT) {
        text_cat(t, KK_TAG[*k]);
        int_text((int32_t)x + 1, t + 1);
    }
    return t;
}
