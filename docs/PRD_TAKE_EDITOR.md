# CHOPPAH — EDIT becomes the SESSION editor (MATHCORE out)

**Shared product and interaction authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This feature spec is subordinate to its global control and visual rules.

**Spec v4** · 9 Dec 2026 · Status: the recorder and editor are built; the firmware view uses the three-track accordion in §12. See docs/STATUS.md for requirement state.
(v1's five-tab design was replaced by v3. v4 updates the firmware's track view; MATHCORE, packs and MIDI decisions remain in §8–§10.)

## 1. What changes

- **MATHCORE is removed completely**: firmware, site, pack format, hub and its MCP (§9).
- **EDIT becomes one editor for everything recorded:** a single view with every lane of the session stacked
  (HITS, PADS, LAYER, MOVES), which you **zoom into** level by level (SESSION → PATTERN → BAR → EVENT) down to one hit,
  and edit there. Record, overdub and punch in from the same page.
- **MIDI in records, MIDI out plays back:** a session can be played in from a DAW or controller, and a session playing
  back sends its notes and knob moves out.
- **SEQ loses its TAKE and HITS lanes** (they live here now). SEQ keeps the drum lanes until its makeover.
- Built on the recorder's own events (`rc_ev`, `pats`, docs/PRD.md 8.4): every take recorded so far opens in it.

## 2. Navigation: SELECT walks, EDIT zooms

| Control | Job on EDIT |
| --- | --- |
| **SELECT** | At overview zoom, **walks the menu items** (REC, P1, P2 … and bars/16ths at their full-item views). Once zoom opens a pattern timeline (or adds detail inside PATTERN/BAR), SELECT selects the next event in the focused track and centers it in view. The footer shows `SEL NAV` or `SEL EDIT`; SEL + SELECT still changes track focus |
| **SEL + SELECT** | **The lane in focus:** ALL → HITS → PADS → LAYER → MOVES. The focused lane is drawn big, the others shrink to a line (the accordion). It also decides what EVENT walks and what an overdub records |
| **EDIT** | **Zoom in** to the item SELECT is on (SESSION → PATTERN → BAR → EVENT, then round to SESSION, as a page button again goes to its next part). The breadcrumb under the title shows where you are: `SESSION > P2 > BAR 1 > HIT 4/9` |
| **SEL + EDIT** | **Zoom out** one level |
| **White keys** | SESSION: stopped, select P1–P16 (jump to that slot's first bar); playing, tap to queue/cancel a pattern, hold to latch/exit its loop; SEL + key adds/removes a custom-chain pattern. PATTERN bars 1–8, BAR the 16ths (each column right above its key). EVENT on a hit: **a white key swaps the hit's slice** (and plays it) |
| **K1–K4** | With an event selected, show its edit menu: slice/pad, nudge, length, velocity/value; **SEL + K4** deletes or copies. An empty event slot offers ADD HIT |
| Black keys | The pads, as on every page. EVENT on a pad: SEL + black key swaps the pad |
| **PLAY** | Plays the session from the start of the item selected (its pattern). **SEL + PLAY loops the selection** (the pattern or the bar), to listen while you edit |
| **REC** | Arms / ends recording (§5). Playing back on EDIT, REC starts an **overdub** |
| **SEL + REC** | **Punch** the selection: the bar or pattern selected records the next time playback passes it, in and out by itself |
| ALGORITHM | Horizontal timeline zoom on EDIT: 16 → 8 → 4 → 2 patterns, selected-pattern detail, then bars through 16ths and a final SUPERZOOM with the header and effect-pad strip removed; elsewhere, next / previous break (quantised while playing) |
| PRESETS / SEL + PRESETS | Which pattern or take to open |
| SAVE / SEL + SAVE | Save / undo–redo (an edit, a tool, an overdub pass) |
| SEL held | Full-screen combinations for the current page and its shifted knob assignments; release to return |

**In short:** SELECT navigates the overview, then selects events and recenters at timeline zoom; SEL + SELECT changes track focus, EDIT in, SEL + EDIT out, knobs edit the selected event.

**Follow:** while playing at overview zoom, the view follows the playhead. In event-edit mode, SELECT moves the event
cursor and recenters the view on the selection; zooming back to overview restores normal navigation.

## 3. The single view (240 × 240)

The same screen at every zoom level; only the time scale and the knobs change.

| Rows | What |
| --- | --- |
| 0–21 | **EDIT**, right: the state (`PLAYS`, `STOPPED`, `REC`, red `OVERDUB PADS`, `MIDI IN` while notes come in) |
| 24–41 | **Breadcrumb**: `SESSION > P2 > BAR 1 > HIT 4/9`, the level you're on amber |
| 44–58 | **Overview strip**: the whole session (its patterns, a tick per event), the selection framed white, the playhead red, a red underline over what is recording or punched |
| 62–164 | **The lanes**, stacked: H (hits: blocks with their slice number and waveform), P (pads: bars with names), L (layer: shots, loops, notes), M (moves: the knob lines). ALL: four equal rows. A lane in focus: big, the other three a thin line each |
| 166–186 | **Info line**: the selection in words (`BAR 1 · 38 EVENTS · HITS 14 PADS 3 MOVES 21`), hints while recording (`ONLY PADS RECORD`) |
| 190–203 | Pad strip (as every page) |
| 206–239 | K1–K4 |

Waveforms in one colour; only what changes is redrawn (selection, playhead, the lane that changed).

## 4. The levels and their knobs

### 4.1 SESSION — the whole recording

SESSION is a 128-bar timeline: 16 fixed eight-bar pattern slots. A 1/2/4-bar pattern leaves its unused slot remainder blank; empty slots reserve their position. SELECT walks absolute bars **1–128**, with **REC** (the recording setup, §5.1) immediately before bar 1. White keys still select P1–P16 and jump to each slot's first bar. EDIT on REC opens its settings; on a pattern zooms into it. ALGORITHM zooms the overview from 128 to 64, 32 and 16 bars; the 16-bar level is eight page-aligned windows.

| K1 LAUNCH | K2 ROUTE | K3 LOOP | K4 FX |
| --- | --- | --- | --- |
| NOW · BEAT · BAR: when a queued pattern starts | ORDER · LINKS · CHAIN | 1 BAR · 2 BARS · 4 BARS · PATTERN | Temporary whole-chain wet mix; restored when leaving EDIT |

**SEL + K3** cycles COPY, CLEAR TRACK, CLEAR PATTERN and CLEAR SESSION; **SEL + K4** runs the displayed tool. While stopped, keys 1–16 select P1–P16.
While playing, tap another pattern to queue it for the next launch point; tap it again to cancel. Hold a queued key to
latch that pattern as a loop. Hold the loop key again to leave at its next loop edge. The active pattern key is solid,
the pending key flashes, and recorded or custom-chain patterns glow dimly. Hold SEL and tap keys to build a custom chain
in tap order; tap a chain member again to remove it. Chain positions appear in pattern headers. ORDER advances through
P1–P16, LINKS follows each pattern's saved NEXT destination, and CHAIN follows the custom order. The loop length is
set by K3.

### 4.2 PATTERN — one pattern, its bars

| K1 BARS | K2 NEXT | K3 QUANT | K4 TOOLS (SEL + K4) |
| --- | --- | --- | --- |
| 1 · 2 · 4 · 8 (shorter: events past the end kept, greyed, not played) | as SESSION | as SESSION | DOUBLE (the bars again after themselves) · CLEAR · BAKE QUANT (write the quantised times in) · COPY |

### 4.3 BAR — one bar, 16 columns

| K1 SHIFT | K2 SWING | K3 DEL \| COPY (SEL + K3) | K4 PUNCH |
| --- | --- | --- | --- |
| Every event of the lane in focus (ALL: all) earlier / later, 1/12 of a 16th a detent | The bar's own swing on its hits (off = as played) | Left: clear the bar (lane in focus). Right: copy it to the next bar | What SEL + REC punches: BAR · PATTERN |

The 16th SELECT is on is framed; the info line says what's there (`16TH 7 · 3 EVENTS`). EDIT zooms into its first event.

### 4.4 EVENT — one thing that was played

The lane of the event grows, and a **detail box** shows it large: a hit's slice waveform against the grid (how late or
early it landed, how long it was held, its velocity), a pad's name and length, a move's line with its points.
SELECT walks to the bar's next event (only in the lane in focus); the overview and the lanes show where it is.

| Event | K1 | K2 | K3 | K4 | SEL + K4 |
| --- | --- | --- | --- | --- | --- |
| Hit | SLICE (or a white key) | NUDGE (SEL + K2: snap to the 16th) | LENGTH (held) | VELOCITY | Left: delete · right: copy to the next 16th |
| Pad | PAD (or SEL + black key) | NUDGE | LENGTH | — | as hit |
| Layer | SOUND | NUDGE | LENGTH | VELOCITY | as hit |
| Move | — | SHIFT | — | VALUE (the whole move up / down) | Left: delete the move in this bar · right: copy to the next bar |

An empty 16th (BAR, then EDIT): K1 **adds** a hit there (the slice used last), SEL + black key adds a pad.
Stopped, landing on a hit plays it.

## 5. Recording, overdub, punch

### 5.1 The REC item (SESSION's first item)

| K1 SOURCE | K2 MODE | K3 LANES | K4 COUNT-IN |
| --- | --- | --- | --- |
| PANEL · MIDI · BOTH (what is recorded; the rest still plays) | NEW (a new take, as now) · MERGE (overdub adds) · REPLACE (overdub replaces what was there, in its lanes, where it records) | ALL · FOCUS (the lane in focus: what you see is what you record) · or one lane | OFF · 1 BAR · 2 BARS (the clicks of TAP's metronome) |

The box also says how recording starts (PLAY, or MIDI Start while armed) and the MIDI channel and notes in use.

### 5.2 Requirements

| ID | Requirement | P |
| --- | --- | --- |
| RE-01 | **New take** (MODE NEW): REC arms, PLAY or an incoming MIDI Start begins it (after the count-in), runs on into the next pattern, REC or STOP ends it (today's recorder, R-01…R-05) | P0 |
| RE-02 | **Overdub**: a session playing back, REC records into it: MERGE adds events, REPLACE removes the armed lanes' events in the stretch recorded and puts the new ones in. Only the LANES armed record; moves made during it go to MOVES if MOVES is armed. The take's STATE is never changed by an overdub | P0 |
| RE-03 | **Loop overdub**: with the selection looping (SEL + PLAY) each pass layers on the last; each pass is one undo step (SEL + SAVE takes the last pass away) | P1 |
| RE-04 | **Punch**: SEL + REC on a bar or pattern arms it; playback records there only, in at its start, out at its end, then plays on | P1 |
| RE-05 | Events go into a pattern while it plays (the playback's next index kept right); a full recording ends the pass with RECORDING FULL, what was recorded kept | P0 |
| RE-06 | **Velocity**: a hit's velocity kept in the event's spare bits (the slice uses 4 of `a`'s 8: velocity in the other 4, 16 steps; 0 = full, so old takes stay as they are); played back as the slice's level (A-8). Panel keys give full (or `APP_TOUCH`'s when on), MIDI its own | P1 |

## 6. MIDI

### 6.1 In (recorded as if played on the panel)

| What comes in | Recorded as |
| --- | --- |
| Notes 48–63 (velocity) | Hits, slices 1–16 |
| Notes 64–74 | Pads (black keys 1–11) |
| GLO's LAYER channel, any note | The pack's chromatic shot at that pitch, with velocity (§10.3) |
| Break notes / Program Change | Break changes (MOVES) |
| CCs of the CC map (K1–K4, FX) | Moves |
| Start / Stop / clock | Starts an armed recording; the clock leads the tempo as today |

SOURCE decides whether MIDI, the panel or both are recorded. GLO's MIDI channel applies.

### 6.2 Out (future scope — not implemented)

The requirements below describe a possible future MIDI playback feature. They are not current firmware behavior and are not assigned to SESSION K3. Do not expose a MIDI OUT control until its implementation, routing, note lifecycle and acceptance tests are delivered.

| ID | Requirement | P |
| --- | --- | --- |
| MO-01 | With MIDI OUT on, playback sends the take's events out (GLO's MIDI TO: USB, Bluetooth, both): hits as notes 48–63 with their velocity, note off at their release; pads as 64–74; chromatic notes on the LAYER channel (§10.3) | P0 |
| MO-02 | NOTES + CC: the moves that have a CC in the map go out as that CC; break and pattern changes as Program Change (as live) | P1 |
| MO-03 | No double notes: playback sends the take's events, the panel its own (live playing over playback is sent too, as now); SOURCE PANEL keeps a DAW's echo from being recorded again | P0 |
| MO-04 | All notes off on STOP and at a pattern's end with a note held (no hanging notes) | P0 |
| MO-05 | The hub: a take exported as a MIDI file and a MIDI file imported as a take (`GETREC` / `PUTREC`, the hub and its MCP) | P2 |

## 7. Other requirements

| ID | Requirement | P |
| --- | --- | --- |
| TE-01 | MATHCORE's EDIT UI out; EDIT opens on SESSION, the pattern playing selected | P0 |
| TE-02 | The controls of §2 on every level, SELECT walking items and stopping at the ends | P0 |
| TE-03 | The single view of §3: overview, breadcrumb, stacked lanes with focus, info line, detail box; partial redraws | P0 |
| TE-04 | The knobs of §4; events kept in time order, each down with its up | P0 |
| TE-05 | MOVES named from the settings' offsets (a name table) | P1 |
| TE-06 | Undo / redo of edits, tools and overdub passes | P1 |
| TE-07 | SEQ's TAKE and HITS lanes removed; the Quick Start's MATHCORE steps (10–13) rewritten for the editor | P0 |
| TE-08 | Host scenarios: record from the panel and from MIDI, overdub MERGE and REPLACE, punch a bar, edit a hit / pad / move, MIDI out compared with what went in; screenshots of every level | P0 |

## 8. Decided (6 Dec 2026)

1. **MATHCORE goes completely**, nothing kept (§9).
2. **Packs carry sessions and talk MIDI** (§10).
3. **Chromatic shots listen on a MIDI channel and play**, and send on it (§10.3).
4. Still open: **velocity per hit** (RE-06, a small engine change): first version or later? Recommended: first version,
   since MIDI in brings velocity anyway.

## 9. MATHCORE out, everywhere

| Where | What goes |
| --- | --- |
| Firmware UI | `ui/mc.c` (EDIT's LIVE / LANE / SCENE, the chain), the K S H P letters on HOME's slices and split halves, the black keys' FILL kind, the GENERATOR / SEQ FILL knobs, the Quick Start's MATHCORE steps |
| Firmware engine | The scene player and lanes (`brk_mc_*`), the Slice Map and its roles (`brk_role_*`, roles in the bank), their settings bytes (kept as reserved, as before) |
| Recorder | `RC_MC_JUMP`, `RC_MC_START`, `RC_ROLE` no longer recorded; in old takes they are skipped on playback and dropped by the editor's next save of that pattern |
| MIDI in | Drum notes 36–46 (they played role slices) are freed: nothing plays them (the LAYER channel is the way to play the pack by notes) |
| Site / emulator | `site/mathcore.js`, the MATHCORE chunk in `chpk.js`, MATHCORE in snapshots and `fm1link.js` |
| Pack format | The MATHCORE / scene / chain / Slice Map chunks dropped from the format; old packs still install (unknown chunks ignored, as bank-v2 already does) |
| Hub | The MATHCORE editor, the pack builder's automatic Slice Map and scene presets, the MCP tools `mathcore_*` (13), the Slice Map in `sample_map` and `pack_overlay`/`pack_break_settings` fields about scenes or roles, the front page's MATHCORE feature |
| Docs | PRD_MATHCORE, PRD_MATHCORE_GROOVE archived; manual, site, tutorials updated; `tests/mc_live.sh`, `groove_*`, `mathcore.txt` removed |

Flash and RAM come back (the release notes say how much); the editor is paid for out of it.

## 10. Packs and MIDI

### 10.1 A pack carries sessions

| ID | Requirement | P |
| --- | --- | --- |
| PS-01 | A pack may hold **sessions**: recorded takes with their edits (the recorder's image: table and events, PAT2 / `RECS`), as a `SESS` chunk | P0 |
| PS-02 | The hub's pack builder takes a session **from the FM-1** (GETREC over USB), from a `.mid` file (converted to hits / pads / layer notes) or from another pack | P0 |
| PS-03 | Installing a pack with sessions: the installer asks whether they replace the FM-1's own recordings (default: keep yours; a snapshot keeps both ways safe) | P0 |
| PS-04 | The hub shows and edits a pack's sessions in the **same single view as EDIT** (the hub's editors look like the FM-1's screens): zoom, lanes, nudge, delete, quantise | P1 |
| PS-05 | MCP parity: `session_get`, `session_edit` (move / delete / add events, quant, bars, next), `session_from_midi`, `session_to_midi` | P1 |

### 10.2 The pack's MIDI arrangement in the editor

| ID | Requirement | P |
| --- | --- | --- |
| PM-01 | A pack's MIDI arrangement (PRD_MIDI_PACKS) shows in EDIT as a fifth lane **MIDI** (notes as ticks per channel), playing with the session from the same transport | P1 |
| PM-02 | On the device the MIDI lane can be muted (SEL + SELECT to it, K1 MUTE) and offset by bars; its notes are edited on the hub (PS-04) | P1 |
| PM-03 | A session can be exported from the device or hub as the pack's MIDI arrangement (a session recorded on the FM-1 becomes the arrangement other gear plays) | P2 |

### 10.3 Chromatic shots on a MIDI channel

| ID | Requirement | P |
| --- | --- | --- |
| CH-01 | **LAYER channel** (GLO, default 2, OFF possible; a pack may set its own): every note on it plays the pack's chromatic shot pitched from its root, with velocity and its ADSR, polyphonic as the chromatic voices allow; note off releases | P0 |
| CH-02 | Several chromatic shots in a pack: the shot picked on ARP plays, or the pack maps note ranges to shots (the builder sets the ranges) | P1 |
| CH-03 | Recorded into LAYER as chromatic notes (`RC_CHROM_DN/UP`) with SOURCE MIDI or BOTH | P0 |
| CH-04 | Sent out on the LAYER channel during playback and when played on the panel (MIDI OUT NOTES) | P0 |
| CH-05 | MIDI in on the LAYER channel does not also play slices (channels kept apart: GLO's channel for slices and pads, the LAYER channel for chromatic) | P0 |

## 11. Build order (proposed)

1. Firmware: MATHCORE out (one PR), flash measured.
2. Hub + MCP + pack format: MATHCORE out (one PR in choppah-hub), old packs checked to still install.
3. Firmware: the EDIT session editor (§2–§4), SEQ's TAKE / HITS out.
4. Recording: overdub, punch, loop overdub, MIDI in sources, velocity (§5, §6.1).
5. MIDI out of sessions and the LAYER channel (§6.2, §10.3).
6. Packs with sessions and the MIDI lane; the hub's session editor and MCP tools (§10.1–10.2).

## 12. Firmware view update (9 Dec 2026)

This section supersedes the stacked-lane layout and focus control in §§2–3. EDIT keeps its SESSION → PATTERN → BAR → EVENT zoom levels, but shows three named tracks in fixed order:

At SESSION, show the full **128-bar timeline** by default: 16 fixed pattern slots, each reserving eight session bars. A pattern configured for 1, 2 or 4 bars plays only that duration; the remainder of its eight-bar slot is blank. An empty pattern slot also reserves its position, so later patterns never slide. The overview contains SLICES, FX PADS and AUTOMATION activity rows, omitting any track with no recorded events. SELECT walks absolute session bars 1–128 (REC remains immediately before bar 1); white keys retain their pattern-selection job and jump to the selected pattern's slot start. ALGORITHM zooms from 128 to 64, 32 and 16 bars; the 16-bar view is eight page-aligned windows. EDIT zooms into the selected pattern's existing accordion tracks. Draw a guide at every bar and a stronger boundary at each pattern slot; do not draw horizontal track gridlines or beat subdivisions in this overview.

1. **FX PADS** at the top. Each held pad is a time block on its named pad row; effect state changes appear as points. The 16 pad rows are grouped four at a time with related brand-color shades.
2. **SLICES** in the middle. The piano-roll grid follows slice order from bottom to top. It shows Slice Map role labels (KICK, SNARE, HAT, PERC; compact initials when a slice has multiple roles), never slice numbers; an unassigned slice's label stays empty. Labels and row colors follow the active break's Slice Map and refresh when a recorded break change takes effect. The playhead moves across time during playback.
3. **AUTOMATION** at the bottom. Break, tempo, FX, pad, slice, filter, generator, layer and other changes appear on named rows; selecting an event shows its value or break name.

The selected track opens its body and the other track headers compress around it. Its grid fills the body; the navigation line carries the absolute session bar at overview zoom and the selected pattern, bar, step and event at closer levels. Pattern headers show P1–P16; the 16-bar zoom also labels each bar and the page. **SEL + SELECT** cycles the open track. At SESSION overview zoom, SELECT walks bars 1–128; at timeline zoom, SELECT walks events in the focused track and recenters the viewport. K4 defaults to **CLEAR TRACK**. Its tool menu also offers **CLEAR PATTERN** and **CLEAR SESSION**; **SEL + K3** cycles the displayed tool and **SEL + K4** runs it. CLEAR SESSION removes recordings from all 16 patterns. Track clears remove the selected track's events from the current pattern.
