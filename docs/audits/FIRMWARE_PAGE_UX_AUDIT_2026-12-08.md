# CHOPPAH firmware page UX audit

**Date:** 8 December 2026  
**Baseline:** `main`, after PR #145 (global ALGORITHM break selection)  
**Design authority:** [CHOPPAH Design System](../CHOPPAH_DESIGN_SYSTEM.md)  
**User manual:** [Firmware manual](../../app/docs/MANUAL.md)

This is a source-backed audit of the actual firmware screens and their input/render paths. It is not a hardware acceptance report. Screen descriptions are based on page renderers, knob-name/value functions, input handlers and the current manual. Visual details requiring a physical display or emulator capture remain verification items.

## Shared interaction contract

- Header: transport, break, pattern and recording state. BPM/EXT belongs only on TAP.
- ALGORITHM: global next/previous break selector, including TAP; while the SCRATCH effect pad is held it becomes the jog control.
- SELECT walks the current page's items/sections; the page button advances its documented part.
- PRESETS keeps its page-specific task and never changes the break.
- K1–K4 are contextual. The active context and knob assignments must be visible.
- More than four relevant parameters use persistent MAIN + MORE tabs.
- OFF/BYPASS/NONE/UNAVAILABLE/UNUSED are distinct. OFF and BYPASS may remain editable; genuinely unavailable controls must not accept input.
- A held-key/pad view takes priority over the underlying page.

## Page-by-page audit

### Start / splash
**Purpose:** identify CHOPPAH and load the break before entering the slicer.  
**Observed:** splash mark, version and break-loading intro precede the slicer.  
**Finding:** no confirmed interaction defect. Verify intro never delays PLAY or key input.  
**Sources:** `app/ui/screen.c` splash/intro renderers; manual §2.

### HOME — PERFORM
**Purpose:** default live performance surface; sixteen break slices remain primary.  
**Knobs:** K1 GATE, K2 DJ FILTER, K3 FX wet, K4 GENERATOR COMPLEXITY.  
**Current source:** GATE reports OFF at its full/open state; DJ FILTER reports OFF around its neutral centre. The shared footer dims both labels and values for explicit OFF while leaving the knobs editable. No confirmed footer-state defect remains.  
**Remaining verification:** distinguish held slice from currently sounding slice on physical hardware; do not displace the slice surface.  
**Sources:** `app/ui/main.c:1513-1629` (`foot_knob`, `draw_foot`); `app/ui/main.c:knob_turn/knob_value`; `app/ui/screen.c:home_chips/draw_home`.

### HOME — SPLIT
**Purpose:** perform two breaks as one A/B relationship.  
**Knobs:** K1 split mode; K2 break B; K3 bar A; K4 bar B. B/SEL context exposes option, B tempo, B pitch and B level.  
**Finding:** no confirmed handler mismatch.  
**Implemented (P2):** each half now reports OFF, WAIT, LIVE, SOLO or MUTED; a queued break change is marked NEXT BAR. Preserve latch behavior. ALGORITHM targets the active latched half (B when bar 2 is latched, otherwise A).  
**Sources:** `app/ui/global.c:split_value/split_sel_value/split_turn/split_body`; `app/ui/main.c:home_walk/draw_tabs/break_turn`.

### HOME — GENERATOR
**Purpose:** rearrange the currently loaded break without changing its sample source.  
**Knobs:** K1 COMPLEXITY, K2 ANCHOR, K3 ROLL, K4 FILL.  
**Resolved in current source:** ROLL and FILL report OFF at zero; the shared footer dims label and value while leaving the knobs editable to re-enable them. COMPLEXITY and ANCHOR remain numeric at zero. No further code change is indicated.  
**Sources:** `app/ui/main.c:knob_turn/knob_value/foot_knob`.

### HOME — LOOP
**Purpose:** edit the loop window/settings belonging to the loaded pack break.  
**Knobs:** K1 LENGTH, K2 FROM, K3 PITCH, K4 GAIN; SEL + knob restores the pack value.  
**Resolved in current source:** built-in breaks show `BUILT IN` on K1, dim all four LOOP controls as unavailable, and reject edits with `PACK BREAKS ONLY`. Pack breaks expose editable values; SEL + a knob restores the pack's own loop settings. No additional code change is indicated.  
**Sources:** `app/ui/global.c:loop_value/loop_turn/loop_body`; `app/ui/main.c:knob_turn/foot_knob/draw_foot`.

### FX — chain and effect slot
**Purpose:** six-slot master effects chain, with per-slot MAIN/MORE/MOD (MB COMP has six parts).  
**Navigation:** SELECT walks chain/slot/part; PRESETS chooses effect type; SEL + FX toggles populated slot; chain knobs control slot mixes.  
**Current source:** the shared footer dims label and value together for explicit OFF/NONE; chain slots distinguish EMPTY, BYPASS and active; bypassed effect settings remain editable. MORE values that resolve to OFF and MOD's neutral depth use the same OFF treatment. No confirmed footer inconsistency remains. Verify body-level indicators and slot transitions on device.  
**Sources:** `app/ui/fx.c:x_value/x_knob_turn/fx_open/draw_mbcomp/draw_xview/st_slot/draw_stack`; `app/ui/main.c:draw_tabs/foot_knob/draw_foot`.

### ARP — pad performance and PACK
**Purpose:** black-key effect/loop/shot performance plus a separate pack configuration accordion; white keys remain slices.  
**Findings:** effect pads already use MAIN/MORE/MOD. Pack editor loop/shot items already have parts. Directly selected loop/shot views do not persistently show MAIN + MORE together, so the extra bank is not discoverable until cycling. OFF values (AUTO, CHOKE, CHROMA, DECAY) lack consistent footer styling.  
**Resolved on current main:** the PACK header crumb identifies section, selected item and parameter bank; section-specific hints describe the next navigation action and available banks. Loop/shot MAIN + MORE tabs are persistent. The shared footer dims exact OFF values while keeping re-enable knobs editable. The selected layer body now also shows loop AUTO ON/OFF and shot CHROMA ON/OFF (or DECAY OFF when decay is disabled). Preserve chromatic shot MAIN as ATTACK/DECAY/SUSTAIN/RELEASE.  
**Sources:** `app/ui/arp.c:arp_next_part/ly_knob_name/ly_value/ly_turn/pk_parts/pk_body/pk_open/draw_pack/draw_layer`; `app/ui/main.c:foot_knob/draw_foot`; `app/ui/fx.c:draw_xview`.

### Held black-key pads
**Purpose:** contextual overlay for rolls, reverse, glitch, half/double, tape stop/scratch, gate, random, filter and dub.  
**Current source:** mapping is pad- and mode-specific; unused positions return no label. Explicit OFF values use the shared dim treatment. Keep only the affected parameter dimmed, preserve held/latch/release distinctions, and keep SCRATCH's ALGORITHM override limited to the held gesture.  
**Sources:** `app/ui/pads.c:pad_knob_name/pad_knob_value/pad_knob_turn`; `app/ui/main.c:foot_knob/draw_foot/break_turn`.

### GLOBAL
**Purpose:** system accordion: CONNECT (MIDI/CHANNEL/LINK), PLAY (PITCH/VOICES), SYSTEM.  
**Resolved in the current source:** LINK body states are explicit for request/approval, linked, connecting, nearby and no-device-found; K1–K4 are intentionally absent because LINK is button-driven. CHANNEL's disabled MIDI outputs are outlined/dimmed, PITCH's SNAP OFF is dimmed, and VOICES distinguishes active counts from unused capacity with outlines. The shared footer dims explicit OFF/NONE values. Keep MIDI clock source explicit and RESET ALL confirmation.  
**Sources:** `app/ui/global.c:global_value/global_turn/glo_midi/glo_chan/glo_link/glo_pitch/glo_voices/glo_system`; `app/ui/main.c:foot_knob/draw_foot`.

### EDIT — SESSION / PATTERN / BAR / EVENT
**Purpose:** hierarchical editor for recorded performance events.  
**Controls:** SESSION (QUANT/NEXT/TOOLS; K3 unused), PATTERN (BARS/NEXT/QUANT/TOOLS), BAR (SHIFT; SEL+K3 tools), EVENT varies by event lane.  
**Resolved in current source:** EVENT/MOVES K1 is blank (no unsupported MOVE action is advertised); K2 is SHIFT and K4 is VALUE. SESSION K3 is intentionally blank. BAR K3 exposes CLEAR/COPY only while SEL is held; EVENT K4 exposes DEL/COPY only while SEL is held. `docs/PRD.md` R-06 already states there is no TAKE lane. Confirm modifier discoverability on device.  
**Sources:** `app/ui/edit.c:405-425` (`ed_knob`); `app/ui/edit.c:619-764` (`ed_turn`); `app/ui/main.c:foot_knob/draw_foot`; `docs/PRD.md:R-06`.

### SEQ
**Purpose:** pattern step sequencer for break hits and kick/snare/hat role lanes.  
**Reachable lanes:** HITS 1–16, HITS 17–32, KICK, SNARE, HAT. HITS: SLICE/NUDGE/QUANT/DELETE. Drum lanes: FILL/ROTATE/CLEAR-4X4/COPY.  
**Findings:** `SL_SHOTS` is used as the upper-bound sentinel, but `SEQ_LANE_NAME` contains an unreachable TAKE label. PRD R-06 also describes TAKE as a current lane. HITS K4 deletes only when turned left; K1 adds on an empty step only when turned right.  
**Improvements:** remove stale TAKE label/claim without changing lane indices or the sentinel; clarify directional actions in help/feedback.  
**Sources:** `app/ui/seq.c:5-7`; `app/ui/main.c:SEQL/page_say`; `app/ui/rec.c:seq_value/seq_turn/seq_clear/draw_seq`; `docs/PRD.md:R-06`.

### MIXER (LFO page)
**Purpose:** LEVELS, ROUTE (BREAK/LOOPS/SHOTS/MASTER), GROOVE.  
**Current source:** LEVELS body distinguishes absent loops/shots and reports NONE; the shared footer dims NONE values. ROUTE draws directional arrows toward OUT and a WET/DRY legend. Zero send/wet remains a valid editable value, not an unavailable state.  
**Sources:** `app/ui/mixer.c:mix_value/draw_levels/draw_mixer_view`; `app/ui/main.c:knob_turn/foot_knob/draw_foot`.

### TAP
**Purpose:** dedicated tempo and metronome screen.  
**Knobs:** K1 TEMPO, K2 FINE, K3 HALF/X2, K4 CLICK. White keys and ENV tap tempo.  
**Resolved in current source:** external clock makes TAP K1-K3 unavailable in the footer and their handler rejects edits; K4 CLICK remains usable. Keep the external source visible and BPM off the shared header.  
**Sources:** `app/ui/main.c:12-39` (`tap_knob`), `app/ui/main.c:foot_knob/draw_foot`; `app/ui/screen.c:draw_tap`.

## Prioritized implementation plan

### P0 — remaining correctness / documentation
1. Confirm SEL-dependent EDIT actions are discoverable in the physical UI.
2. Verify built-in LOOP unavailability and external-clock TAP lockout on hardware.

### P1 — remaining consistency / acceptance
3. Verify FX/ARP body indicators match the shared OFF/BYPASS/NONE footer contract.
4. Confirm HOME held-versus-sounding slice feedback is unambiguous.
5. Run physical-device checks for the updated control mappings and visual states.

The shared footer state contract, built-in LOOP lockout, TAP external-clock lockout, ARP MAIN/MORE visibility and EDIT's blank MOVES K1 are already present in the current source; do not open duplicate implementation work for them.

### P2 — refinement
9. **Done:** SPLIT A/B status (LIVE / SOLO / MUTED / OFF / WAIT) and queued NEXT BAR feedback.
10. **Done:** PACK selected-object hierarchy in the header and section-specific contextual navigation hints.
11. **Done:** directional mixer signal-flow arrows and a WET / DRY path legend.

## Acceptance criteria

- No visible knob label points to an unimplemented/no-op action.
- A genuinely unavailable control is visibly unavailable and its handler does not mutate state.
- OFF and BYPASS styling dims label and value together; re-enable/edit paths remain usable where intended.
- NONE/absent-source is distinguishable from a valid zero value.
- MAIN and MORE are simultaneously discoverable wherever both parameter banks exist.
- SEL-dependent actions are visibly different while SEL is held.
- ALGORITHM changes the active break globally except during the held SCRATCH-pad gesture; TAP tempo remains on K1-K3 and is not duplicated in the header.
- Existing split, audio, clock, pack and MIDI behavior remains unchanged by presentation-only fixes.
- Host scenarios and firmware build pass; emulator screenshots cover each page and representative conditional state. Physical hardware validation is a separate release check.

## Verification limits

This audit is source-verified against `main`. No physical FM-1 session was run. Before release, capture emulator/device screens for every page and the conditional states above, then perform existing hardware acceptance checks.