# CHOPPAH — Product Identity & Firmware Design System

**Status:** v0.1 · working source of truth  
**Scope:** firmware identity, interaction model, page architecture, visual language and consistency rules  
**Applies to:** all firmware pages, controls, tutorials, pack-driven UI and future feature PRDs

This document consolidates the product direction and the interaction conventions already present in the firmware. It distinguishes **product principles** (normative) from the **as-built control map** (an inventory of current behaviour to audit and keep accurate). It does not silently redesign existing controls.

---

## 0. Authority and documentation contract

This is the single authority for current product identity, shared interaction rules, visual language and control-map conventions. Documentation must describe the firmware that exists, not an earlier release, an abandoned proposal or an assumed implementation.

The source-verified page-by-page implementation audit is [`docs/audits/FIRMWARE_PAGE_UX_AUDIT_2026-12-08.md`](audits/FIRMWARE_PAGE_UX_AUDIT_2026-12-08.md). It records current behavior, confirmed gaps and implementation priorities; it is an audit record, not a second specification.

- **This design system:** product identity, shared UI grammar, visual/animation rules and the canonical control contract.
- **`docs/PRD.md`:** current product scope, goals, non-goals and feature requirements.
- **Feature PRDs:** detailed intent and acceptance criteria for one feature; they must link back to this design system and must not redefine global interaction rules.
- **`app/docs/MANUAL.md`:** user-facing instructions for the current firmware. Its labels, page names, navigation and knob maps must match the shipped implementation.
- **`docs/STATUS.md`:** implementation state and evidence. A requirement is not "done" because a PRD describes it.
- **`docs/HARDWARE_CHECK.md` and release checklists:** physical-device acceptance and release gates, not alternate product specifications.
- **README, release notes, tutorials and video briefs:** user-facing claims must match current scope and implementation. Historical release notes must state their comparison window and explicitly identify features later removed.
- **`docs/archive/`:** historical specifications only. Archive documents must never be treated as current implementation guidance.

When firmware behaviour changes, update the implementation, this design system's control registry where relevant, the affected PRD/STATUS evidence, and the manual in the same change. Do not leave contradictory knob maps, navigation descriptions, screenshots or feature claims behind. If the implementation and documentation disagree, inspect the current handler and renderer; do not assume either document is correct.

---

## 1. Product identity

### 1.1 One-line definition

**CHOPPAH is a hands-on live breakbeat instrument for the M-VAVE FM-1.**

It turns recorded breaks into a playable instrument: load them, slice them, trigger and reshape them, layer sample material, and perform with them in real time.

### 1.2 The central idea

**The break is the instrument.**

CHOPPAH is not a general-purpose groovebox, synthesizer, conventional sampler workstation or miniature DAW. Its character comes from making recorded breakbeats immediately playable and unusually tactile on the FM-1's keys, knobs and buttons.

All musical voices are sample-derived. The sequencer schedules and transforms sample events; it is not a synthesizer or a collection of synthesized drum voices.

### 1.3 Product pillars

1. **PLAY** — a break and its slices are immediately playable from the panel.
2. **CHOP** — slice boundaries, playback windows, pitch, timing and retriggering are musical performance controls.
3. **MANIPULATE** — pads, loops, effects, filtering, generator behaviour and layering reshape the break while it plays.
4. **PERFORM** — recording, patterns, break changes, split performance and external MIDI make ideas usable in a live setup.
5. **EFFECTS AS PERFORMANCE TOOLS** — effects are gestures for shaping and playing the break, not a separate sound-design product bolted onto it.
6. **MAKE IT YOURS** — user breaks, packs and saved performance material are first-class, not an afterthought.

A feature belongs when it strengthens one or more of these pillars without compromising immediacy, audio reliability or the FM-1's constraints.

### 1.4 What CHOPPAH is not

- Not a synthesizer, synth sequencer or generic MIDI-note instrument.
- Not a general groovebox with unrelated instrument engines.
- Not a DAW UI squeezed onto a 240 × 240 display.
- Not a menu-driven sample editor where performance is secondary.
- Not defined by a genre-specific technique or one advanced feature.

Do not use the removed MATHCORE feature set or its terminology as current product identity, navigation, UI language, marketing copy or feature rationale. Historical material may remain in `docs/archive/` for compatibility and project history only. The Slice Map remains a sample-analysis concept and is not a remnant of that product identity.

### 1.5 Product language

Prefer:
- live break instrument
- breakbeat performance
- slices / chopping
- sample manipulation
- performance pads
- loops and one-shots
- patterns and recording
- effects chain
- user breaks and packs

Avoid positioning CHOPPAH as:
- a synth / synth groovebox
- a generic sampler workstation
- a DAW

Use plain musical language. Explain what a control does, not the implementation detail behind it.

---

## 2. Experience principles

These are product-level requirements, not suggestions.

### 2.1 Performance comes first

- The default state must be playable without setup or menu navigation.
- Core actions (play a slice, hold a performance pad, change a break, manipulate playback) must remain direct.
- Editing and configuration must not obstruct the performance surface unnecessarily.
- A live gesture must not unexpectedly become a destructive edit.

### 2.2 One instrument, one interaction grammar

- The same physical control has a stable interaction meaning within a page and its current subpage.
- A control may be contextual, but its context must be explicit, visible and predictable.
- A context change must be caused by a clear user action (page, section, selected item, modifier or held key), never by an unrelated hidden state.
- The display must show which item is focused and which controls currently affect it.
- Navigation controls navigate. Parameter controls change parameters. Do not mix those jobs without an explicit modifier and visible feedback.

### 2.3 Immediate and reversible feedback

- Every successful parameter change must be reflected immediately in the display and, where useful, by audio or LED feedback.
- The parameter name and current value must be available at the point of interaction.
- Destructive or global actions require clear confirmation and a safe escape.
- Prefer undo, A/B or a reversible operation for consequential edits where practical.
- No silent clamping, ignored input or hidden mode switch. If a control is unavailable, show why or mark it inactive.

### 2.4 No dead controls

A knob assignment that is unavailable because a pack has no loops/shots, a selected effect has no parameter, or a feature is inactive must not look like a live control. Display an unavailable marker / reason and do not silently imply that turning it did something.

### 2.5 Audio integrity outranks decoration

No interaction, animation, screen redraw or convenience feature may compromise deterministic audio, clock stability, sample playback continuity or the device's memory / CPU limits. Visual polish is subordinate to reliable performance.

---

## 3. Physical control contract

### 3.1 K1–K4

K1–K4 are **contextual parameter controls**, not universal semantic roles such as “K1 always amount” or “K4 always output”. The current firmware already uses them differently on different pages and selected objects. Do not impose a made-up universal mapping.

Instead, enforce this contract:

1. Each page + subpage + selected-object type has one explicit K1–K4 assignment.
2. The assignment is documented in the page's knob matrix below and in the page's UI/foot labels.
3. The order must remain stable while the user is in that context.
4. If the context changes, the display must make the new context and assignments obvious before or at the same time as the knobs take effect.
5. Related objects use the same positions for equivalent controls wherever practical. Example: an FX slot and an ARP effect pad both expose three effect parameters on K1–K3 and MIX on K4.
6. K4 is not automatically “mix” or “output”; it is whatever the documented context says.
7. Unused controls are explicitly inactive. They must not be assigned meaningless or accidental behaviour.
8. Never silently repurpose a knob because a parameter or pack item is missing.
9. Parameter range, step size, direction, acceleration, default and persistence must be documented for any new assignment.
10. A modifier (SEL, held key, etc.) may change the assignment only when the modifier is visibly represented and the resulting mapping is discoverable.

### 3.1.1 More than four parameters — standard MORE tab

The FM-1 exposes four knobs. Any page, object or feature that needs more than four simultaneously relevant parameters must use the same two-bank pattern:

- The primary parameter bank is shown under its normal tab (for example **MAIN**).
- A **MORE** tab is displayed alongside the primary tab at all times. It must be visible even when MAIN is selected; do not hide it in a menu, require repeated page-button presses to discover it, or make users infer that extra controls exist.
- Selecting MORE exposes the next parameter bank, still mapped left-to-right to K1–K4. Returning to the primary tab restores its bank.
- Keep tab position, styling, selection indication and switching behaviour consistent across pages and objects.
- Use MORE only when there are additional meaningful parameters. Do not show an empty MORE page; if the feature has no extra parameters, omit the tab.
- The tab must identify the active bank clearly. Knob labels and values must update atomically with the bank switch so the display never shows labels from one bank while the knobs control another.
- A parameter that is not available in the current mode remains visibly inactive; do not shift other parameters into its position just to fill all four knobs.
- This convention applies equally to FX, ARP effect pads, loops, one-shots, and any future feature with more than four controls. A feature-specific exception requires an explicit product decision documented here.

### 3.1.2 Disabled-feature control state

When a feature or module is OFF, every knob that controls that feature must be visibly greyed out:

- Grey out the knob label, displayed value and associated control indicator using one shared off-state treatment.
- OFF does not automatically mean uneditable. If the current context still permits parameter editing while bypassed (for example, editing an FX slot while its effect is bypassed), the knob remains adjustable but is visually greyed out to communicate that the feature is not currently affecting the sound.
- If a control is genuinely unavailable in the current mode, it must be non-interactive as well as greyed out. Never leave an apparently active control that silently does nothing.
- Keep the feature's own enable/bypass control visually distinct and usable. Controls belonging to unrelated active features remain normal.
- If only part of a feature is unavailable, grey out only the affected controls; do not mute the entire bank unnecessarily.
- Restore the normal active styling immediately when the feature is enabled. No page revisit or delayed refresh should be required.
- Apply the same off-state treatment across FX, ARP, MIXER, GLOBAL and contextual held-key views. Use colour plus an explicit state cue; do not rely on colour alone.
- OFF, selected, inactive-by-design, unavailable-in-this-mode and zero-valued are different states and must not share one ambiguous visual treatment.

### 3.2 SELECT, ALGORITHM, PRESETS and page buttons

- **SELECT** walks the current page's menu, accordion sections and items. It stops at the ends; it does not wrap unexpectedly. On EDIT, SELECT navigates session items at overview zoom; once the selected pattern timeline is open, it selects the next event in the focused track and recenters the view. The footer identifies `SEL NAV` / `SEL EDIT`.
- **ALGORITHM** changes to the next / previous break on every page except EDIT, where it zooms the session timeline through SUPERZOOM. SUPERZOOM removes header, tabs and effect pads, leaving the full-screen editor and compact knob labels. Break changes are quantised to the next bar while playing and immediate while stopped; the selected break is identified in the header. While the **SCRATCH effect pad** is held outside EDIT, ALGORITHM temporarily becomes the scratch jog instead.
- Tempo is set on the dedicated **TAP page**. When the shared header is shown, the current numeric tempo stays visible at its top right, labeled **BPM** or **EXT** when an outside clock owns it.
- **PRESETS** never changes the break. It retains the page task: FX type / shape, route IN AT, or pattern selection; with SEL held it selects the pattern, except on ARP where it selects the shown effect, loop or shot.
- A page button opens its page; pressing it again may cycle its documented sections/parts.
- HOME's parts, FX's chain/parts, MIXER's sections and GLOBAL's accordion should share the same navigation grammar: SELECT walks; the page button advances its documented section.
- Navigation must stop at boundaries unless wrapping is explicitly part of the task (for example a cyclic effect library).
- Do not use SELECT as both an invisible focus change and a destructive action.

### 3.3 SEL modifier

- SEL is the shift/modifier key.
- While SEL is held, show the current page's combinations full screen with its shifted knob names and values; releasing SEL returns to the page.
- The full-screen combinations view must identify the current page or section and remain current as the user navigates while holding SEL.
- SEL + control may expose a secondary operation, but the normal and modified operation must remain unambiguous.
- Holding SEL must never cause a control to change meaning without immediate visual indication.

### 3.4 White keys and black keys

- White keys are the primary slice-performance surface except in explicitly documented contexts such as SEQ, EDIT navigation or TAP.
- Holding a white key may expose that slice's loop controls; FX + held white key exposes its slice effect controls. The display must clearly identify which layer is active.
- Black keys are performance pads / pack-mapped performance actions. ARP gives them their dedicated page behaviour; pack mappings may supply loops or one-shots.
- A tap, hold, latch and release are distinct gestures. Their behaviour and visual state must be consistent across pages.
- A key's held view takes visual priority over background content; the underlying page must not paint over it.

---

## 4. Canonical page architecture

Every page specification must define: purpose, entry/exit, sections, selection/focus, K1–K4, ALGORITHM break-selection behaviour, PRESETS, SELECT, page-button repeat behaviour, SEL combinations, white/black key behaviour, feedback, unavailable states and persistence.

### 4.1 HOME — performance surface

Purpose: the primary live break-playing view.

Parts: **PERFORM → SPLIT (MAIN / B) → GENERATOR**, with **LOOP** added while the selected break belongs to a pack.

- PERFORM is the default playable view.
- SPLIT presents two breaks as a performance relationship, not as a separate instrument. Each half identifies its current LIVE / SOLO / MUTED / OFF state; a break change waiting for the bar line is explicitly marked NEXT BAR.
- GENERATOR rearranges the currently loaded break while retaining the break as the sound source.
- GENERATOR K3 ROLL and K4 FILL report OFF at zero and remain editable so they can be re-enabled; K1 COMPLEXITY and K2 ANCHOR remain ordinary numeric controls at zero. Do not dim the whole page or treat zero as unavailable.
- LOOP exposes the pack break's own loop window and its K1–K4 controls; it is absent for built-in breaks.
- SELECT walks the available parts and their sub-items; HOME advances through those parts. If the selected break changes
  to a built-in break while LOOP is open, HOME returns to PERFORM.
- A held slice or pad view has priority over the background page.

### 4.2 FX — master effects chain

Purpose: build and perform the master processing chain.

- Six ordered slots; SELECT chooses CHAIN / slot / part as implemented.
- PRESETS selects the effect type for the focused slot.
- Normal slot view: K1–K3 are the effect's three primary parameters; K4 is MIX.
- MORE and MOD are explicit subpages, not unrelated screens.
- MOD uses K1 RATE, K2 DEPTH, K3 TARGET and K4 MIX; PRESETS selects SHAPE.
- CHAIN uses K1–K4 to set the four visible slot mixes; SEL + K1/K2 exposes slots 5/6 as implemented.
- Effect-specific parameter labels and ranges must be generated from the effect definition, not separately invented in each page.

### 4.3 ARP — performance pads and pack performance

Purpose: perform effects and pack-provided loops / one-shots while retaining the white-key slice surface.

- The focused black key determines the shown object.
- For an effect pad, K1–K3 are the selected effect's parameters and K4 is its mix; ARP advances MAIN / MORE / MOD as implemented.
- For a loop or one-shot, K1–K4 follow that object's documented MAIN / MORE controls.
- SELECT stays on ARP's black keys; white keys remain slices. Pack selection and settings live in GLO > PACK.
- Give L1–L4 dedicated, opaque waveform lanes in the ARP body, each growing right from its slot tag with a phase marker. If a shot is selected while loops run, reserve the upper half for compact loop lanes and the lower half for the shot envelope. Keep the animation inside these opaque regions, clear of the title, key map and knob footer; never float it over another view. Let the foot strip carry the full key map.
- Do not label this page as a synth arpeggiator.

### 4.3a GLO > PACK — pack pages and settings

Purpose: inspect and configure the loaded pack without interrupting the ARP performance surface.

- PACK takes GLO's full content area and uses the pack accordion: SELECT walks sections and items; SEL + SELECT changes the selected item's part.
- K1–K4 edit the selected pack, theme, loop, one-shot, effect pad, slice, pattern or MIDI setting.
- The header crumb identifies the selected pack or its section, item and part; each section supplies concise controls for its item type.
- Loading a pack opens GLO > PACK. ARP remains on the live keys and performance controls.

### 4.4 MIXER — levels, routing and groove

Purpose: make signal flow and levels understandable and controllable.

Sections: **LEVELS → ROUTE (BREAK / LOOPS / SHOTS / MASTER) → GROOVE**.

- LEVELS: K1 BREAK, K2 LOOPS, K3 SHOTS; K4 is reserved/inactive in the current implementation. The view also displays FX as a signal path element.
- ROUTE source row: K1 LEVEL, K2 WET, K3 SEND, K4 DJ filter.
- ROUTE MASTER row: K1 FX, K2 PADS, K3 CLICK, K4 OUT.
- GROOVE: K1 SWING; K2–K4 inactive in the current implementation.
- PRESETS on a source route selects IN AT.
- SEL + K1–K4 edits the selected route row.
- The UI must make the selected row and signal path obvious; never show a generic knob label when the source-specific meaning is known.
- ROUTE shows the wet path through the FX slots and the dry path around them, with directional arrows toward OUT and a persistent WET / DRY legend.

### 4.5 GLOBAL — system and connectivity

Purpose: configure connectivity and playback/system behaviour, not mix or perform.

Accordion: **CONNECT (MIDI / CHANNEL / LINK) → PLAY (PITCH / VOICES) → SYSTEM (RESET ALL) → PACK**. SELECT walks the first three sections' items; GLO advances sections. PACK uses the full content area for pack pages and settings.

| Context | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| MIDI | CLOCK IN | CLOCK OUT | BLUETOOTH | MIDI TO |
| CHANNEL | MIDI CHANNEL | NOTES OUT | CC OUT | PROGRAM CHANGE OUT |
| LINK | — | — | — | — | Button-driven: SEL starts / disconnects; incoming request uses SEL to approve or HOME to decline |
| PITCH | PITCH MODE (KEEP LENGTH / SPEED) | GRAIN | SNAP | inactive |
| VOICES | LOOP VOICES | SHOT VOICES | LOOP HOLD | inactive |
| SYSTEM | inactive | inactive | inactive | RESET ALL confirmation |
| PACK | ACTIVE | THEME | AUTO | Changes with the selected pack item |

LINK has no K1–K4 actions. Discovery does not auto-connect; the sender selects a nearby CHOPPAH with SEL, the receiver explicitly approves with SEL or declines with HOME, and either side disconnects with SEL. The body shows request, connecting, linked, nearby and no-device-found states. The Bluetooth radio supports one peer at a time.

### 4.6 EDIT — session editor

Purpose: edit what was recorded, at the appropriate level of detail.

Levels: **SESSION → PATTERN → BAR → EVENT**. SELECT walks items; EDIT zooms in/out; SEL + SELECT changes lane focus.

The knob map is level- and event-specific; see [PRD_TAKE_EDITOR.md](PRD_TAKE_EDITOR.md). SESSION K3 is intentionally unassigned in the current firmware. MIDI session playback output remains future scope in that PRD and must not be presented as a working control until implemented and tested. Do not flatten the editor into one universal four-knob map.

### 4.7 SEQ — pattern sequencer

Purpose: program sample hits and sample-role lanes.

- HITS context: K1 SLICE, K2 NUDGE, K3 QUANT, K4 DELETE (left-turn action as implemented).
- KICK / SNARE / HAT contexts use the shared lane-knob contract in `lane_knob()`; keep their labels and behaviour aligned.
- SELECT / SEQ walks the lane context; white keys edit the selected step.
- REC and SEL + REC have their documented recording / clear behaviour.
- SEQ must not reintroduce removed scene/chain concepts.

### 4.8 TAP — tempo entry

Purpose: set tempo by tapping and see the beat/transport.

- K1 TEMPO, K2 FINE, K3 HALF / DOUBLE, K4 CLICK LEVEL.
- When external clock owns tempo, tempo knobs report that the external clock is in control rather than pretending to edit the tempo.

### 4.9 Context views — held slice, held pad, SPLIT and LOOP

These are not permission to invent a new UI grammar. They are contextual views with explicit contracts:
- Held slice loop: K1 LENGTH, K2 PITCH, K3 START, K4 MODE.
- Held slice effect (FX + white key): K1 EFFECT, K2 AMOUNT, K3 TONE, K4 LEVEL.
- Held black-key pads: the pad's named parameter set; assignments are per pad and must be declared in `pad_knob_name()` / the pad map. Never assume every pad uses all four knobs.
- DUB is the full-screen exception: while held, its picture fills 44–191 on every page, covering the waveform where one is normally shown; releasing it restores the waveform. Other held pad pictures keep H-006's layout.
- SPLIT MAIN: K1 SPLIT mode, K2 BREAK B, K3 BAR OF A, K4 BAR OF B.
- SPLIT B context (SEL or B selected): K1 mode OPTION, K2 B TEMPO, K3 B PITCH, K4 B LEVEL.
- Pack LOOP: K1 LENGTH, K2 FROM, K3 PITCH, K4 GAIN. SEL + a knob restores the pack's own setting.
- Split and loop contexts must be clearly shown in the page tabs and knob labels.

---

## 5. Knob assignment registry — source of truth

The following registry is the current as-built baseline, not a claim that every existing assignment is already ideal. Any intentional change must update this table and the implementation in the same change.

| Page / context | K1 | K2 | K3 | K4 | Notes |
|---|---|---|---|---|---|
| HOME / PERFORM | GATE | FILTER | FX | CMPLX | K3 rides master FX wet; labels match the current on-device foot |
| HOME / GENERATOR | COMPLEXITY | ANCHOR | ROLL | FILL | ROLL/FILL at zero display OFF; knobs remain editable to re-enable |
| HOME / SPLIT MAIN | SPLIT MODE | BREAK B | BAR OF A | BAR OF B | Main split context |
| HOME / SPLIT B or SEL + knob | OPTION | B TEMPO | B PITCH | B LEVEL | Secondary context must be indicated |
| HOME / LOOP | LENGTH | FROM | PITCH | GAIN | Pack break only |
| FX / slot MAIN | effect-specific | effect-specific | effect-specific | MIX / SEND / FREQ | Exact names by effect are listed below |
| FX / slot MORE | effect-specific | effect-specific | effect-specific | effect-specific / MIX | Use effect metadata and foot labels |
| FX / slot MOD | RATE | DEPTH | TARGET | MIX | PRESETS selects SHAPE |
| FX / CHAIN | SLOT 1 MIX | SLOT 2 MIX | SLOT 3 MIX | SLOT 4 MIX | SEL + K1/K2 accesses slots 5/6 |
| ARP / effect pad MAIN | PARAM 1 | PARAM 2 | PARAM 3 | MIX | Same parameter semantics as FX |
| ARP / effect pad MORE / MOD | effect-specific | effect-specific | effect-specific | effect-specific / MIX | Must match FX page |
| ARP / loop or shot | object-specific | object-specific | object-specific | object-specific | Live performance controls; pack settings are in GLO > PACK |
| MIXER / LEVELS | BREAK LEVEL | LOOPS LEVEL | SHOTS LEVEL | inactive | FX is shown in the mix picture |
| MIXER / ROUTE source | LEVEL | WET | SEND | DJ FILTER | PRESETS = IN AT |
| MIXER / ROUTE MASTER | FX | PADS | CLICK | OUT | Master after FX chain |
| MIXER / GROOVE | SWING | inactive | inactive | inactive | K1 only |
| GLOBAL / MIDI | CLOCK IN | CLOCK OUT | BLUETOOTH | MIDI TO | CLOCK IN: OFF / FOLLOW / FOLLOW X2 (M-008) |
| GLOBAL / CHANNEL | MIDI CHANNEL | NOTES OUT | CC OUT | PROGRAM CHANGE OUT | |
| GLOBAL / LINK | — | — | — | — | Button-driven: SEL starts / disconnects; incoming request uses SEL to approve or HOME to decline |
| GLOBAL / PITCH | PITCH MODE | GRAIN | SNAP | inactive | |
| GLOBAL / VOICES | LOOP VOICES | SHOT VOICES | LOOP HOLD | inactive | |
| GLOBAL / SYSTEM | inactive | inactive | inactive | RESET ALL | K4 requires two-turn confirmation |
| GLOBAL / PACK | ACTIVE | THEME | AUTO | Item-specific settings in the selected pack section |
| EDIT / SESSION REC | SOURCE | MODE | LANES | COUNT-IN | |
| EDIT / SESSION | QUANT | NEXT | inactive | TOOLS | K3 is intentionally unassigned; MIDI session output remains future scope |
| EDIT / PATTERN | BARS | NEXT | QUANT | TOOLS | |
| EDIT / BAR | SHIFT | SWING | DEL / COPY | PUNCH | SEL + K3 invokes bar tool |
| EDIT / EVENT HIT | SLICE | NUDGE | LENGTH | VELOCITY | SEL changes nudge/delete/copy semantics |
| EDIT / EVENT PAD | PAD | NUDGE | LENGTH | inactive | |
| EDIT / EVENT LAYER | SOUND | NUDGE | LENGTH | VELOCITY | |
| EDIT / EVENT MOVE | — | SHIFT | — | VALUE | K1 and K3 are unassigned until implemented |
| SEQ / HITS | SLICE | NUDGE | QUANT | DELETE | K4 left deletes |
| SEQ / KICK, SNARE, HAT | FILL | ROTATE | LANE (left clear / right 4×4) | COPY previous pattern lane | Same operation on each role lane |
| TAP | TEMPO | FINE | HALF / DOUBLE | CLICK LEVEL | External clock locks tempo editing |
| Held white key / loop | LENGTH | PITCH | START | MODE | SEL resets |
| Held white key + FX | EFFECT | AMOUNT | TONE | LEVEL | Per-slice effect |
| Held black key / ROLL 1/8, 1/16, 1/32 | RATE | DECAY | PITCH | LEVEL | Shared roll settings |
| Held black key / REVERSE | SPEED | inactive | inactive | inactive | |
| Held black key / GLITCH | GRID | LENGTH | AMOUNT | PATTERN | |
| Held black key / HALF | MODE | SPEED | inactive | PITCH | |
| Held black key / DOUBLE | MODE | RATE | STYLE | PITCH | HALF SPEED in DOUBLE mode |
| Held black key / TAPE STOP | MODE | STOP | SPIN UP | inactive | MODE selects TAPE / SCRATCH |
| Held black key / GATE | RATE | LENGTH | inactive | inactive | |
| Held black key / RANDOM | MODE | AMOUNT | PITCH | mode-dependent | K4 inactive in SHUFFLE, RANGE in DRIFT, TWIST in TWIST |
| Held black key / FILTER | TARGET | RESO | SPEED | inactive | |
| Held black key / DUB | PRESET | FEEDBACK | TONE | MIX | The pad's own DUB (its own settings, line and tail); K1 picks one of the 12 presets (`*`: edited); never edits a chain slot. A time longer than its share of the delay pool shows `TIME n MS` |
| ARP / LOOP MAIN | LEVEL | FILTER | QUANT | AUTO | |
| ARP / LOOP MORE | BARS | FROM | GROUP | inactive | |
| ARP / SHOT MAIN | LEVEL | PITCH | DECAY | BREAK | If chromatic mode is on: ATTACK / DECAY / SUSTAIN / RELEASE |
| ARP / SHOT MORE | MODE | CHOKE | QUANT | CHROMA | |
| ARP / PACK | ACTIVE | THEME | AUTO | inactive | Section-dependent; other sections inherit their object's map |


### 5.1 FX MAIN parameter names

The selected effect's metadata defines the labels. Current MAIN assignments:

| Effect | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| FILTER | CUTOFF | RESO | MODE (LP / BP / HP) | MIX |
| CRUNCH | BITS | RATE | DRIVE | MIX |
| DRIVE | GAIN | TONE | LEVEL | MIX |
| PUNCH | AMOUNT | ATTACK | RELEASE | MIX |
| FLANGER | RATE | DEPTH | FEEDBK | MIX |
| RING MOD | FREQ | SPREAD | inactive | MIX |
| TREMOLO | RATE | DEPTH | PAN | MIX |
| REVERB | SIZE | TONE | PRE | MIX |
| DUB (a chain DELAY: CORE) | TIME | FEEDBACK | TONE | MIX |
| DELAY (a black key's) | inactive | inactive | inactive | SEND |
| 3-BAND EQ | LOW | MID | HIGH | FREQ (mid-band frequency) |
| TAPE | DRIVE | WARMTH | WOW | MIX |
| MB COMP | LOW | MID | HIGH | MIX |
| CLIP | DRIVE | KNEE | CEILING | MIX |
| BAND GATE | THRESH / PATTERN / ROLE | KEY | GATES | MIX |

BAND GATE keeps its threshold, key, gates and mix on MAIN; K1 changes to PATTERN or ROLE for STEP and SLICE. MORE maps RANGE, ATTACK, RELEASE and TRIGGER to K1–K4. On the FX page its focused view follows MB COMP: two columns of three compact slots above the full detail, with a keyed-band response, live input/threshold meter (or pattern / role for STEP / SLICE), gate-scope map and release contour down to RANGE. New slots start at −40 dB. A chain DELAY is DUB: PRESETS cycles its effect like any other FX slot, SEL + PRESETS picks the pattern, and SELECT walks PRESET, CORE, COLOR, MOTION and UTILITY. PRESET is first; its body lists all 12 sounds with the selected one highlighted, K1 selects a sound, and K1's value shows its full name. CORE's TIME turns from 1/16 into stepped 1–80 ms choices at its short end; if a tempo division is capped by the delay pool, K1 shows the time it plays. The chain DUB's K4 MIX is a send (the sound untouched, the echoes at full). The chain plays one DUB: a second DELAY passes the sound on and shows `OFF: ONE DUB`; PRESETS can change it. Trying to add DELAY in another slot while a DUB is active skips over DELAY (`ONE DUB IN THE CHAIN`). A black key's DELAY is a send (K4 SEND) into the DUB: the chain's when it plays, else the DUB pad's. EQ's K4 is the mid-band frequency. An empty effect or an effect parameter with no label must expose no active control.


### 5.2 FX MORE and MB COMP detail maps

MORE is not a generic fourth knob page. Each effect supplies up to four additional parameters. K1–K4 use these names in order; when an effect has fewer than four MORE parameters, K4 remains MIX. Where a fourth MORE parameter exists, it takes K4 instead of MIX.

| Effect | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| FILTER | DRIVE | SLOPE | SPREAD | MIX |
| CRUNCH | TONE | DITHER | inactive | MIX |
| DRIVE | SHAPE | BIAS | LOW CUT | MIX |
| PUNCH | RATIO | MAKE-UP | SC HPF | MIX |
| FLANGER | DELAY | SPREAD | SYNC | MIX |
| RING MOD | WAVE | MODE | inactive | MIX |
| TREMOLO | SHAPE | SMOOTH | inactive | MIX |
| REVERB | WIDTH | LOW CUT | MOD | DIFFUSE |
| DUB PRESET | Selected preset's full name | — | — | — |
| DUB COLOR | DRIVE | WIDTH | FILTER (OFF / LOW-PASS / HIGH-PASS) | CUTOFF |
| DUB MOTION | MOD RATE | MOD DEPTH | FB PAN | FREEZE |
| DUB UTILITY | SAFE | INPUT | OUTPUT | DUCK |
| 3-BAND EQ | LOW F | MID Q | HIGH F | LEVEL |
| TAPE | FLUTTER | WOW RATE | HISS | MIX |
| MB COMP | — | — | — | — |
| CLIP | BIAS | OUTPUT | inactive | MIX |
| BAND GATE | RANGE | ATTACK | RELEASE | TRIGGER |

An em dash means there is no MORE page for that effect; MB COMP has its own six-page detail map below. A missing K1–K3 parameter position is inactive; K4 remains MIX unless a fourth MORE parameter exists.

**MOD (all supported effects):** K1 RATE, K2 DEPTH, K3 TARGET, K4 MIX. PRESETS selects SHAPE. TARGET selects which of the effect's four base settings is modulated.

**MB COMP detail pages:**

| Part | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| AMOUNT | LOW amount | MID amount | HIGH amount | MIX |
| LOW | THRESH | RATIO | ATTACK | RELEASE |
| MID | THRESH | RATIO | ATTACK | RELEASE |
| HIGH | THRESH | RATIO | ATTACK | RELEASE |
| GAIN | LOW gain | MID gain | HIGH gain | SOLO |
| X-OVER | LOW X | HIGH X | KNEE | OUTPUT |

The effect name, part name and parameter labels must always identify the current context. FX and ARP must use the same definitions and ranges for the same effect.

**Important audit note:** the implementation has additional modifier-dependent behaviour, per-effect MORE controls, per-pad assignments and pack-dependent loop/shot controls. The table is a map, not a substitute for checking `knob_turn()`, `fx_knob_turn()`, `pad_knob_name()`, `ly_turn()`, `global_turn()`, `ed_turn()`, `seq_turn()` and their value/label renderers.

---

## 6. Visual language

### 6.1 Overall feel

CHOPPAH should feel like a compact piece of performance hardware: purposeful, high-contrast, tactile and rhythmically alive. Avoid generic desktop software conventions, dashboard cards and decorative UI that competes with the sound.

### 6.2 Visual hierarchy

1. **Sound / performance state** — waveform, slice blocks, playhead, active pads and transport.
2. **Current context** — page, section, selected break / slot / key / lane.
3. **Actionable controls** — K1–K4 labels and values, selected item, modifier state.
4. **Supporting information** — clock source, MIDI state, pack state, status and hints.

A selected object must be visually obvious. A live state must not be confused with a selected state. A disabled state must not look active.

Use one shared disabled-control style across the firmware: greyed knob labels, values and indicators for controls owned by an OFF feature. Preserve the enable/bypass control itself as interactive. Do not communicate disabled state through colour alone.

### 6.3 Colour

Use the CHOPPAH palette and theme system consistently. The default brand colours are:
- Dark brown / near-black: `#3F3735`
- Brick red: `#B44C31`
- Warm amber: `#F3CD82`
- Muted green: `#619483`
- Orange: `#BF5F2D`

Semantic use must remain stable across pages: selected/focused, active/sounding, inactive/dimmed, warning/destructive and secondary information must not randomly swap meanings. Pack themes may recolour the visual system but must preserve contrast and semantic distinctions.

### 6.4 Waveforms and slice blocks

- The waveform is a functional performance display, not decoration.
- The playing region, playhead, slice boundaries and selection must remain distinguishable.
- Use the shared waveform renderer and slice-block conventions rather than one-off page drawings.
- Slice role markings, when present, describe detected sample content; they do not imply synthesized voices.
- Split views must preserve each break's identity and make A/B state immediately legible.

### 6.5 Animation philosophy

The visual system has four defining qualities:

- **Living waveforms** — waveforms communicate the break's playback, slice structure and movement. They should feel alive because the audio is moving, not because decorative noise is being added.
- **Reactive meters** — meters respond to real signal / engine state, with clear attack, decay and peak behaviour. They must not be arbitrary animations.
- **Smooth transitions** — page, section, selection and performance-state changes should feel continuous and intentional. Avoid abrupt visual resets.
- **Tactile feedback** — keys, pads, knobs and modifiers should have immediate, legible visual feedback that reinforces the physical action and its audible result.

The aesthetic is instrument-like, not a generic gaming UI: **no gaming-neon look, gratuitous glow, random flashing or decorative motion that competes with the break.**

### 6.6 Animation and rendering constraints

- Use one shared graphics / animation system for common waveform, meter, transition and interaction behaviours. Pages may supply state and content; they must not invent competing animation engines.
- Prefer dirty-region redraws and retained visual state. Do not clear and repaint the full screen for ordinary parameter or animation updates.
- Do not introduce a full-screen framebuffer. Preserve the existing constrained canvas / strip rendering model.
- No flashing, strobing or flicker as a substitute for state indication.
- No animation work in the audio callback / interrupt. Audio timing must never depend on animation timing.
- No buffer races: drawing and audio must have clear ownership and synchronisation for any shared data.
- A visual transition must never block, interrupt or destabilise audio playback.
- Partial redraws must not leave stale pixels or allow one view to paint over a higher-priority held-key view.
- Respect the 240 × 240 display and 240 × 60 canvas strip constraints.

### 6.7 Text

- Use concise, hardware-friendly labels.
- Use the same parameter name in the knob label, value announcement, manual and documentation.
- Avoid abbreviations unless they are established and understandable (FX, BPM, MIDI, DJ).
- Never rely on colour alone to communicate a state.

---

## 7. Shared components and implementation boundaries

- Common drawing, text, graphics and animation helpers belong in shared UI infrastructure, not copied into page files.
- Reuse the shared waveform renderer, reactive meter primitives, transition behaviour, slice block renderer, selection treatment, knob foot/labels, accordion pattern and held-key/pad view rules.
- Effect parameter names/ranges should come from shared effect metadata.
- Every page owns its state and input handler, but it must conform to this interaction contract.
- Avoid page-specific alternate implementations of a component that already exists.
- Keep audio engine / DSP code independent from UI presentation and platform APIs, following the repository's existing architecture.
- Pack-provided content may add objects and labels, but cannot silently redefine global control semantics.

---

## 8. Feature and PR requirements

Every new or materially changed UI feature must include:

1. Product pillar it supports and why it belongs in CHOPPAH.
2. Page / section and navigation path.
3. Exact K1–K4 map, including labels, ranges, steps and inactive controls.
4. SELECT, PRESETS, page-button and SEL behaviour.
5. White-key / black-key behaviour, including tap / hold / latch / release.
6. Visual states: idle, selected, active, held, disabled, unavailable, warning and confirmation as applicable.
7. Audio / timing implications and FM-1 resource cost.
8. Persistence / compatibility impact.
9. Host scenario coverage for interaction and regression.
10. Documentation updates to this design system and the relevant PRD/manual.

A feature is not design-complete if its knob map or navigation is undocumented.

---

## 9. Consistency audit checklist

### Documentation audit

- [ ] README and product overview describe the current sample-only break instrument and current feature set.
- [ ] Manual and interactive site control map (`app/site/controlmap.html`) page names, navigation, knob labels, ranges, modes and screenshots match the current renderers and handlers.
- [ ] Every feature PRD links to this design system and does not introduce conflicting global control conventions.
- [ ] PRD and STATUS agree on current scope, implementation state and evidence.
- [ ] Hardware checks and release TODOs exercise current features, not removed engines or obsolete stress procedures.
- [ ] Release notes state their historical comparison window and do not imply removed features are currently available.
- [ ] Screen-reader words, tutorials, video briefs, screenshots and promotional copy show only current firmware behaviour.
- [ ] Archive-only specifications are clearly labelled historical and are not linked as current guidance.


Use this for every page and during the full-firmware audit.

- [ ] Page identity and purpose match the product identity.
- [ ] The page has a clear default / entry state and exit path.
- [ ] SELECT and page-button navigation follow the shared grammar.
- [ ] Every K1–K4 assignment is present in the registry and visible on-device.
- [ ] Knob meaning does not change without an explicit, visible context change.
- [ ] Inactive controls are visibly inactive; no silent no-ops.
- [ ] Any context with more than four parameters exposes a persistent, visible MORE tab beside its primary tab; both banks use consistent K1–K4 positions.
- [ ] Controls belonging to an OFF feature are greyed out; they remain adjustable when the current context supports editing while OFF, and are non-interactive only when genuinely unavailable. The enable/bypass control remains usable and re-enabling restores active styling immediately.
- [ ] Equivalent controls use equivalent positions and labels across pages.
- [ ] PRESETS and ALGORITHM have the documented page-independent roles.
- [ ] SEL combinations are discoverable and their effects are visible.
- [ ] White / black key tap, hold, latch and release states are consistent.
- [ ] Held-key and held-pad views have correct visual priority.
- [ ] Parameter names and values agree across screen, speech, manual and docs.
- [ ] Selected, active, sounding and disabled states are visually distinct.
- [ ] No flicker, stale redraw, overlapping view or misleading animation.
- [ ] No removed MATHCORE terminology or concepts re-enter the current UI.
- [ ] Host scenarios cover the changed page and shared interaction patterns.
- [ ] Audio, clock, flash, RAM and CPU constraints remain satisfied.

---

## 10. Known follow-up audit work

### Confirmed as-built deviations (source inspected 8 Dec 2026)

These are implementation findings, not proposed behaviour:

1. **MORE tab discoverability is not implemented yet.** `app/ui/main.c:draw_tabs()` shows the currently active FX/ARP part in the trailing crumb (for example, FILTER MORE); it does not keep MAIN and MORE visible together. The persistent paired-tab rule above is the target and needs a firmware implementation.
2. **FX bypass styling is only partial.** `app/ui/main.c:draw_foot()` dims the parameter label for a bypassed FX slot, but still draws its value in white. The value and associated indicator must use the shared OFF styling too. Editing a bypassed slot remains allowed; greyed is a status cue, not an automatic lock.
3. **EDIT SESSION K3 remains unresolved.** The PRD specifies MIDI OUT but `ed_turn()` currently ignores K3. Do not document it as functional until resolved.
4. **Documentation contained retired product claims.** The player manual, release TODOs, hardware stress procedure, Layer / Packs PRDs and video catalogue had stale feature or control descriptions. This branch has corrected the known high-impact examples; continue the cross-document pass before marking the audit complete.


This first pass establishes the product identity and documents the as-built control map from the current source. The confirmed deviations above mean the firmware is **not yet fully compliant**; the page-by-page audit remains open.

The next audit pass should inspect and reconcile, in this order:

1. **Knob labels vs behaviour:** compare each handler with the foot/value renderer; resolve any stale or missing labels.
2. **Inactive controls:** replace silent no-ops with explicit inactive states or remove their misleading affordance.
3. **EDIT SESSION K3:** resolve the PRD's MIDI OUT assignment against the current no-op in `ed_turn()`.
4. **SEQ lane map:** extract every K1–K4 assignment from `lane_knob()` and document KICK / SNARE / HAT exactly.
5. **Layer map:** extract exact loop and one-shot MAIN / MORE assignments from `ly_turn()` and pack metadata.
6. **FX detail map:** inventory each effect's MAIN / MORE / MOD controls and ensure ARP and FX match.
7. **Pad map:** inventory all eleven black-key pads, their actual knob labels, unused controls and mode-dependent assignments.
8. **Navigation audit:** verify SELECT boundaries, repeated page-button behaviour, focus restoration and modifier discoverability.
9. **Visual audit:** compare all pages for hierarchy, colour semantics, selection, held views, labels and redraw correctness.
10. **Manual alignment:** ensure the user manual describes the final, not historical, behaviour.

Do not make broad control remaps as part of a documentation-only change. Propose a specific mapping change with its usability reason, affected pages and migration implications before changing firmware behaviour.

---

## 11. Source references

Current implementation references (verify paths before refactoring):
- Interactive manual control map: `app/site/controlmap.html` (its `PAGES` registry must match `app/ui/main.c` and this document)
- Shared UI state / waveform / colour helpers: `app/ui/common.c`
- Header, waveform and slice blocks: `app/ui/screen.c`
- Physical controls and page dispatch: `app/ui/main.c`
- FX chain and effect parameter handling: `app/ui/fx.c`
- Black-key pad parameter map: `app/ui/pads.c`
- White-key loop and slice-effect controls: `app/ui/keys.c`
- GLOBAL and SPLIT controls: `app/ui/global.c`
- ARP and pack performance context: `app/ui/arp.c`
- SEQ and drum-lane controls: `app/ui/rec.c`
- Session editor controls: `app/ui/edit.c`
- MIXER levels and routing: `app/ui/mixer.c`
- Product requirements: `docs/PRD.md`
- Layer controls: `docs/PRD_LAYER.md`
- Session editor: `docs/PRD_TAKE_EDITOR.md`
- Manual: `app/docs/MANUAL.md`

This document is the design authority. Feature PRDs may add detail, but must not contradict it without an explicit product decision and an update here.
