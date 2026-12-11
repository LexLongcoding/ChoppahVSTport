# CHOPPAH — Live Breakbeat Instrument for the M-VAVE FM-1

**Product requirements document** · v2.0 · 21 Nov 2026 · Owner: Laurens (Sylverline)  
Status: revised product direction · Repository: `profikid/fm1-break-choppah`  
**Product identity and interaction authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md)

**Removed 6 Dec 2026:** MATHCORE (scenes, lanes, chain, macros, groove events; [archived](archive/PRD_MATHCORE.md)):
Laurens's call, from the firmware, the site, the pack format and the hub. Its Slice Map stays. EDIT becomes the
session editor: [PRD_TAKE_EDITOR.md](PRD_TAKE_EDITOR.md).

**Implemented feature specification:** [The Layer — overlay loops and one-shots on ARP](PRD_LAYER.md) · v0.1 · 26 Nov 2026. Firmware implementation state and remaining device checks are tracked in [STATUS.md](STATUS.md); the feature PRD is not a roadmap-only proposal.

**Removed 6 Dec 2026:** the 2.0 fills (Fills & Section Transitions, and its phase 2, MATHCORE Transitions): it didn't work out (Laurens's call). The HOME part, the built-in fills, the bridge on a break change, the pack's FILL chunk and the hub's Fills box are gone; their settings bytes are reserved. The black keys' FILL kind (a MATHCORE scene once), a CUT shot as a break fill, the GENERATOR's FILL and SEQ's lane FILL stay.

---

## 1. Product definition

CHOPPAH is a **sample-only break manipulation instrument** for the M-VAVE FM-1. Load a recorded break, slice it, trigger and rearrange its slices, layer sample events, and perform rhythmic transformations live.

The instrument is about turning recorded drum breaks into new performances: jungle, drum & bass, breakcore, jazz-derived syncopation, rhythmic variation and live sample manipulation.

**The sample is the instrument. The sequencer schedules sample playback events.**

This is not a general groovebox. It does not synthesize drums, basses, leads or other voices.

### 1.1 Product principles

1. **Sample-only sound generation.** Every pitched or percussive sound is derived from loaded or built-in audio samples.
2. **Break-first workflow.** The main interaction is selecting a break, slicing it, triggering slices and mangling playback.
3. **Rhythmic freedom.** Independent sample lanes can use different lengths, subdivisions, phase offsets and cycle lengths while sharing one stable master clock.
4. **Playable live.** The panel must support immediate triggering and performance gestures without menu diving.
5. **Musical control over complexity.** Polyrhythms, polymeters and randomisation must be repeatable, editable and synchronisable—not uncontrolled randomness.
6. **FM-1 constraints first.** Keep audio stable within the AC791N's flash, RAM and render budgets. Do not promise features that cannot be sustained on the device.

### 1.2 Explicit non-goals

- No synthesizer sequencer or note/pitch sequencer.
- No synthesized kick, snare, hi-hat, percussion, bass, synth or soundboard voices.
- No X0X-style drum machine lanes.
- No oscillator, FM, subtractive, wavetable or physical-modelling engines.
- No generic MIDI note instrument mode.
- No audio recording input: the FM-1 has no audio input.
- No Wi-Fi / Ableton Link.
- No requirement for time-stretch in the first release; repitch playback is the dependable baseline.

### 1.3 What remains in scope

- Sample break playback and slicing.
- Slice trigger pads and sample-event sequencing.
- Sample-only polymetric / polyrhythmic pattern engine.
- Break generator, probability, rolls, retriggers, reverse, pitch and stutter.
- Live performance FX and sample manipulation.
- Break library, one user break upload workflow, pattern storage.
- MIDI clock synchronisation and USB audio output for recording in a DAW.

---

## 2. Core user experience

The default workflow:

1. Select a break from the library.
2. Set or detect its native BPM and choose a slice layout.
3. Play slices directly from the 16 white keys.
4. Record or program sample-trigger events.
5. Change lane length, rhythmic grouping, rate and phase to create evolving patterns.
6. Apply live break manipulation: retrigger, reverse, freeze, rolls, pitch, filter, delay and degradation.
7. Save the pattern and capture the master output over USB audio.

The instrument should feel like a playable break instrument, not a conventional drum machine with its own drum voices.

---

## 3. Hardware and platform constraints

The following are the current project constraints and must be revalidated against the checked-out fm1-base / felucca-bsp revision before implementation changes.

| Resource | Current project baseline | Design implication |
| --- | --- | --- |
| SoC | JieLi AC791N / WL82, pi32v2, second core available | One deterministic audio scheduler; optional FX work on core 2 |
| Audio | 44.1 kHz stereo output, 256-frame render blocks | Trigger events at exact sample offsets inside each block |
| App flash slot | Approximately 581 KB | Keep code and UI compact; no large embedded sample assets beyond planned bank |
| RAM | 96 KB data/BSS plus 336 KB pool | Decode only the active break(s); budget voices and FX carefully |
| Sample flash | Existing bank layout uses data flash and XDATA windows | Preserve verified bank and update safety rules |
| Display | 240 × 240 colour TFT | Show waveform, slice markers, lane phases and rhythmic relationships |
| Keys | 16 white keys and 11 black keys | White keys are slice pads; black keys are performance controls |
| MIDI | USB MIDI, TRS MIDI input, Bluetooth MIDI | MIDI clock sync; no requirement for synth-note output |
| USB audio | Master output available as USB audio input to host | Record performances in a DAW |
| Persistence | Torn-write-safe store objects | Version pattern/settings structures; migrate old saves safely |

---

## 4. Instrument and panel model

### 4.1 Controls

| Control | Sample-only role |
| --- | --- |
| White keys 1–16 | Trigger slices; in pattern edit, select/toggle sample events |
| Black keys 1–11 | Momentary or latched sample-performance actions / FX |
| PLAY | Start / stop transport |
| REC | Record sample-trigger gestures into the event loop; overdub |
| SEQ | Sample-event pattern editor |
| EDIT | Break selection, waveform, slice markers, trimming and slice mapping |
| ARP | Performance FX / sample manipulation pad page; not a synth arpeggiator. Proposed: also plays the pack's layer, loops on black keys 1–4 and one-shots on the white keys ([PRD_LAYER.md](PRD_LAYER.md)) |
| FX | Sample bus effect chain |
| ENV | Slice amplitude envelope / gate / transient shaping; no synthesized envelopes |
| LFO | Modulation of sample playback and FX parameters |
| GLO | GLOBAL (H-009): CONNECT (MIDI, CHANNEL, LINK), PLAY (PITCH, VOICES), SYSTEM (RESET ALL), PACK (the pack pages and settings) |
| SEL | Shift / alternate page / latch modifier |
| OCT− / OCT+ | Sample pitch or playback speed down/up |
| SAVE | Save current sample pattern and performance settings |
| SELECT encoder | Walk the page's menu and items (HOME: its parts, SPLIT's B; ARP: black keys; GLO > PACK: pack sections and items); on EDIT, navigate overview items, then select events and recenter at timeline zoom (the footer identifies NAV/EDIT) (H-007) |
| ALGORITHM encoder | EDIT: zoom the session timeline from overview into bar and 16th detail, then SUPERZOOM the editor above the compact knob labels; elsewhere, next / previous break; while the SCRATCH effect pad is held outside EDIT, jog the record |
| PRESETS encoder | FX effect, MIXER IN AT, or pattern selection; SEL + PRESETS selects the pattern except ARP's shown effect / loop / shot |
| K1–K4 | Contextual sample, rhythm and FX parameters |
| MASTER | Master output level |

No control or page may expose a synthesized drum voice, oscillator, synth note lane or synthesized instrument preset.

### 4.2 Performance screen

HOME is the live instrument view:

- Break name, BPM, transport position, clock source and pattern.
- Break waveform with slice markers and current playhead.
- Current slice and active voice indicators.
- A compact visualisation of active sample lanes and their cycle positions.
- Black-key performance pad states.
- K1–K4 labels and values for the current performance macro set.
- White-key LEDs indicate slice triggers / current playback; they must not imply synthesized drum steps.

**HOME's parts as an accordion (added 6 Dec 2026):**

| ID | Requirement | P | Status |
| --- | --- | --- | --- |
| H-001 | HOME's parts (PERFORM, SPLIT, GENERATOR, and LOOP only while the selected break belongs to a pack) sit **under the waveform**: a slim row of available parts (the open one lit, a part in use with its name in amber: the split on, a pack break's loop; SPLIT's B named), then the part open with the rest of the screen (88–191) to itself, HOME being the main screen: the 16 slice blocks for PERFORM and GENERATOR (roles, the slice's waveform in the top waveform's look, number and tags; the one sounding a little bigger), A and B with the mode and its hints or B's settings for SPLIT, and the window over the 32 steps for LOOP. The tab bar: the part open and "< BREAK >" | P1 | see `docs/STATUS.md` |
| H-004 | **A split on PERFORM / GENERATOR** (6 Dec 2026): no top waveform; the parts' row at the top (44), then each half one waveform as big as the area allows (two of 66 rows) in the top waveform's look on black, each column read between the cache's columns (smooth, not stepped): its slices ticked, each its roles K S H P, no numbers, the slice sounding lit, a key held framed, its own playhead; a small label on its left ("A AMEN", "B DRUMMER"), lit while that half is latched, the other half a quiet silhouette (a slice sounding in it still lit) | P1 | see `docs/STATUS.md` |
| H-006 | **A held pad's picture full screen too** (6 Dec 2026): like H-005's key view, with no waveform on the screen (a split on HOME, ARP, FX, the mixer, TAP) a held black key's effect picture takes the whole area, 44–191: its title row as it was, everything under it stretched to fill the rest (waveforms and bars taller, texts kept at their size, the round ones — the record, the reels, the wheel — kept round and 1.4× as big); with the top waveform it stays under it, pixel for pixel as before | P1 | see `docs/STATUS.md` |
| H-010 | **DUB's held view fills every page**: while the DUB pad is held, its animation takes the full content area, 44–191, on every page, including over and replacing the waveform where a page shows one; releasing DUB restores that waveform. Other pad views keep H-006's layout | P1 | see `docs/STATUS.md` |
| H-005 | **A held key's view comes first** (6 Dec 2026): while a white key's loop view (or a pad's) is up nothing else draws over it (a split's halves no longer repaint through it); with no waveform on the screen (a split on HOME, ARP, FX, the mixer, TAP) the key's view takes the whole area, 44–191, its waveform taller | P1 | see `docs/STATUS.md` |
| H-002 | **SELECT walks HOME's menu and submenus**: PERFORM, SPLIT (MAIN, B: B's own settings, as SEL + K1–K4), GENERATOR, and LOOP only for a pack break, stopping at the ends; HOME again opens the next available part. If a break change leaves LOOP without a pack break, return to PERFORM | P1 | see `docs/STATUS.md` |
| H-007 | **SELECT is the page menu; ALGORITHM selects the break globally except EDIT**: the break changes at the next bar while playing, immediately while stopped; EDIT uses ALGORITHM to zoom the session timeline through SUPERZOOM, then SELECT to select the next event in the focused track and center the view on it. The selected event exposes its contextual edit controls. While the SCRATCH effect pad is held outside EDIT, ALGORITHM remains the record jog. Tempo is set on TAP; its live numeric value stays at the shared header's top right when visible, labeled BPM or EXT for an outside clock | P1 | see `docs/STATUS.md` |
| H-009 | **GLOBAL as an accordion** (7 Dec 2026; PACK added 9 Dec 2026): CONNECT (MIDI, CHANNEL, LINK), PLAY (PITCH, VOICES), SYSTEM (RESET ALL), then PACK. SELECT walks parts; GLO again opens the next section. CONNECT, PLAY and SYSTEM retain the three-section live view (44–191, no waveform): the open part is a live picture, its values in the foot; folded sections show a glance of what they hold. PACK takes the whole content area for the pack accordion: SELECT walks its sections and items, SEL + SELECT changes the selected item's part, and K1–K4 edit it. A new pack opens GLO > PACK. The tab row names GLO and the selected section/item. GROOVE remains the MIXER's GROOVE; RESET ALL stays in SYSTEM. See `docs/STATUS.md`. |
| H-008 | **Superseded 8 Dec 2026:** break selection moved from PRESETS to ALGORITHM globally; PRESETS' non-break page tasks remain in place | P1 | see `docs/STATUS.md` |
| H-003 | **Superseded 8 Dec 2026:** global ALGORITHM break selection replaces PRESETS break selection; split A/B latch semantics remain | P1 | see `docs/STATUS.md` |

---

## 5. Sample engine requirements

### 5.1 Break library and playback

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| S-001 | Play a selected break as a tempo-locked loop | P0 | Stable loop timing at supported BPM range |
| S-002 | Built-in break library from the existing approved bank | P0 | Break selection is quantised to bar boundary while playing, **without a gap** (6 Dec 2026): the next break is decoded around what the playing one still reads and comes in on the bar line, the loop sounding right up to it (a split or a pack loop's window too: the playing break's window moves to the screen's canvas for the last 16th while the pool is rebuilt; only when that can't hold it, quiet just before the bar, as short as the load takes); a key held across the change plays on in the new break. *tests/break_change.sh, engine `test_change`* |
| S-003 | User breaks via the browser break manager / SysEx workflow: since v1.6 a **pack** of up to 16, in two banks (bank 1 the data area 0x97000–0xD5FFF, 252 KB, where 1.4–1.5's one break lived; bank 2 XDATA1 0xE5000–0xFBFFF, 92 KB), listed first, the first the break at power-on | P0 | Upload, verify, read back, play and delete; *v1.6: tests/pack.sh (two banks: order, play, power-on, read back, "AT" refused at XDATA1's 0xF06s, delete), tests/custom_break.sh (a 1.5-style break still works), tests/page_parity.sh (the page's bank of three = prep_breaks.py's)* |
| S-004 | Slice counts of 8, 16 and 32 | P0 | Slice map persists per break |
| S-005 | Equal-grid slicing and manually adjusted slice markers | P0 | Marker edits are saved and survive reboot |
| S-006 | Trigger slices from 16 white keys | P0 | Immediate while stopped; quantised when transport is running |
| S-007 | Click-free slice boundaries and retriggers | P0 | No audible clicks during rapid retrigger tests |
| S-008 | Repitch / speed playback | P0 | Predictable pitch-speed relationship |
| S-009 | Keep-length pitch mode | P1 | Pitch can change without changing loop duration, within CPU budget |
| S-010 | Reverse playback and reverse gate | P0 | Reverse starts/stops cleanly and remains clock-aligned |
| S-011 | Per-slice gain, start/end trim and envelope | P1 | Edits do not alter source sample data |
| S-012 | Transient detection in desktop preparation tool | P1 | Suggested markers can be reviewed and edited |
| S-013 | Time-stretch | P2 | Only after quality, RAM and CPU feasibility are demonstrated |

### 5.2 Sample voices

All voices play sample material. A voice can play a full break, a slice, or a sub-region of a slice.

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| S-020 | Multiple simultaneous sample voices | P0 | Voice count is configurable and bounded |
| S-021 | Voice stealing policy | P0 | Oldest released voice is stolen first; active voice is last resort |
| S-022 | Choke groups for sample voices | P1 | Triggering a voice can fade/choke a configured group |
| S-023 | Per-event slice, pitch, reverse and gate values | P1 | Event parameters are applied without changing the source pattern |
| S-024 | Voice overload protection | P0 | Shed optional FX / voices before audio underruns; expose overload state |

The implementation must not add oscillator-based fallback voices. If no valid sample is loaded, the relevant trigger is silent and the UI reports the missing sample.

### 5.3 Split breaks (added 21 Nov 2026, v1.5)

A split puts two breaks into the one decoded break buffer: bar 1 is a bar of break A, bar 2 a bar of break B. It is
one break to the engine (2 bars, A's tempo and rate, A's slices then B's), so playback, slicing, the sequencer and
the FX are unchanged. Set on HOME's second part (HOME twice, right after PERFORM, since 1.9; HOME's third, after the
GENERATOR, until then; GLOBAL's third part until v1.5.1, 21 Nov 2026): SPLIT: K1 on / off, K2 break B, K3 A's bar, K4 B's bar.

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| S-030 | **Split break:** bar 1 of the split is bar 1 or 2 of break A as it is; bar 2 is bar 1 or 2 of break B, repitched (4-point Hermite, at load) to A's bar's length so it plays at A's tempo. White keys 1–8 A's slices, 9–16 B's. Turning it on or changing B or a bar reloads the break at the next bar, as a break change (S-002). Saved (settings appended: `split`, `split_b`, `split_bars`) | P1 | *Done; scenario split.txt; the loader decodes both bars into `pcm_a` (B's to the buffer's end, read forwards behind A's), no second buffer* |
| S-031 | **Half latch:** a white key pressed latches its half: from the next bar line the loop rounds that bar alone; SEL + a key, both halves again. The loop's own slices (pattern, generator, RANDOM) fold into the half; keys still play any slice. A pattern queued changes at the half's end | P1 | *Done; engine test test_split (HALF 1 three bars on steps 0..15, HALF 2 asked mid-bar waits for the bar line, COMPLEXITY stays in the half, no split ignores it); scenario split.txt* |
| S-032 | **Layered halves:** with a split, a key held in the half the looping key isn't in loops on a second voice pair of its own, on top (one key a half; within a half the last key pressed wins). It snaps as a key; let go, it plays out its window. The layer follows the tempo, HALF, REVERSE's speed, the tape stop and its key's pitch; the other pads act on the first key. Pressing the layer's key doesn't change the latch | P1 | *Done; engine test test_split (both sound, a second key per half takes it over, playing: the layer waits for its snap, then loops on over the loop); no split: the last key wins as before. Host cost: about +5 µs a block on the break engine while layering, nothing otherwise* |

| S-033 | **ALGORITHM turns the looping half's break**: with bar 2 latched (S-031) it changes break B, otherwise break A; in at the next bar as S-002, the latch kept | P1 | *Done; scenario split.txt: B latched, ALGORITHM moves B and leaves A* |
| S-034 | **The pack arriving:** while a pack is written (the break manager or the hub's install), the screen shows RECEIVING PACK and the pack's name over the demo's WORMHOLE (faster as it fills), a progress bar and its percent across both banks, the white keys filling with it; PACK LOADED when the last bank checks, then the UI. BEGIN carries {size, the pack's bytes, those before this bank, the name (16)} (breaks.html, fm1link.js); an older page's size alone: that bank's bar, "PACK". A touch while it comes hides it and does nothing else; once loaded a touch ends it and works; no frame for 5 s: PACK NOT LOADED | P1 | *Done (1.7.1 beta); tests/pack_screen.sh (both banks, the old BEGIN, a touch, a dead send), tests/fm1link.test.mjs (BEGIN's name and offsets)* |
| S-035 | **The split's MODE:** HOME's SPLIT K1 is MODE: OFF, BAR (S-030, the split as it was, first), BEAT, ROLES, PHRASE, ROULETTE; any mode but OFF is the split on. SEL + K1 the mode's option. Saved (settings appended: `split_mode`, `split_opt`, `split_tempo`, `split_pitch`, `split_gain`; an older save: BAR, B as before) | P1 | *Done 30 Nov 2026 (1.9 beta); tests/scenarios/split_modes.txt; state in docs/STATUS.md* |
| S-036 | **BEAT:** the bar in parts (1/4, 1/2 or 1/8: SEL + K1) taking turns: bar 1 A B A B, bar 2 B A B A; the slice markers go with their audio, each part starting on one | P1 | *Done; engine test test_split_layouts (`brk_sp_beats`), split_modes.txt* |
| S-037 | **ROLES:** a drum swap by the Slice Map: bar 1 A's groove with B's hits of the roles (SNARES, KICKS, HATS, KICKS + SNARES), bar 2 B's groove with A's; the k-th of a role swaps with the k-th, the rest take one of the swapped round-robin | P1 | *Done; engine test test_split_layouts (`brk_sp_roles`)* |
| S-038 | **PHRASE:** with no half latched, the bars in a phrase's order from PLAY: A A A B, A A B B, A B A A, 7 + 1; a key latches as ever, SEL + a key gives the bars back to the phrase (`brk_phrase`, the render's bar line) | P1 | *Done; engine test test_split (AAAB over 8 bars, a latch wins), split_modes.txt* |
| S-039 | **ROULETTE:** while playing, a new break B every 8, 4 or 16 bars (never A, never the one playing), in on the bar line, its name said | P2 | *Done; split_modes.txt* |
| S-040 | **B's own (SEL + K2..K4):** TEMPO FIT (as before) · KEEP PITCH (B's slices on A's hits at their own pitch) · MIDDLE (both halfway) · B LEADS (A repitched to B's bar); PITCH −12..+12 st (slice by slice); LEVEL AUTO (A's mean level) or −12..+6 dB. Every mode fades the seams (~1 ms) where A and B meet | P1 | *Done; engine test test_split_layouts (in-place repitch = out of place sample for sample, KEEP PITCH, B PITCH, AUTO and dB), split_modes.txt (the lengths and tempos)* |
| S-041 | **The split view:** a slice of each of the split's breaks sounding at once (a key of A and the layer's key of B, either first; held, a quick press, MIDI notes or a pattern) tears the key view on a **diagonal** (its look "Glitch", picked 7 Dec 2026 from the options canvas), at once and on every page whose white keys are the slices (HOME, ARP, EDIT, GLOBAL, FX…): on the black ground (no grey), A's loop top left in the brand amber, B's bottom right in the brand orange (a pack theme recolours both), each its waveform's bars lit as far as it has played, the rest its own colour dimmed, its playhead; the seam an amber, white and orange line; "A KEY n" / "B KEY n" with the break's name. **Every time a loop comes round** its waveform alone jerks sideways in hard steps (75 ms; the labels and seam stay), and seven strips tear across the whole screen (header, tabs, the view, the pads, the knobs) in its colour, white and the ground, jumping twice in ~125 ms (24 at most; the oldest gives way). A pad held after the keys shows its animation; one key let go, its own view again and the tears gone. Full height where there is no waveform (HOME's PERFORM, ARP), under it elsewhere (HOME's SPLIT). The reader says both keys | P2 | *Done 7 Dec 2026; tests/scenarios/split_view.txt (expect `split_view`, `split_glitch`)* |

To make room (the flash was full: 132 B free), **Bluetooth audio out (A2DP) was removed** (`bt_audio = false`,
~32 KB of flash, ~7 KB RAM and ~23 KB pool back; its settings byte kept as reserved). Bluetooth MIDI stays.

---

## 6. Sample-only rhythm engine: POLYMATH

POLYMATH is the central new feature direction. It is a multi-lane event sequencer where every lane triggers or manipulates sample playback. It does not generate sound.

**CHOPPAH 1.8 scope:** a 4/4 master transport with independent polymetric lane cycles. Odd time signatures and additive beat groupings are explicitly deferred (R-007); lane cycle lengths must not be marketed as time-signature support.

### 6.1 Lane model

A lane is a stream of timed sample events. A lane may reference the active break's slices or a defined region of the same loaded sample. The first implementation should use one active break bank / decoded sample context and multiple event lanes; independent full-length sample decks are not assumed.

Each lane has:

- Enable / mute.
- Event pattern and pattern length.
- Slice or slice-selection rule.
- Clock division / multiplication.
- Rhythmic grouping and subdivision.
- Phase offset and pattern rotation.
- Swing / microtiming.
- Per-event probability and velocity.
- Retrigger / ratchet settings.
- Pitch, reverse and gate locks.
- Reset / restart behaviour.

### 6.2 Independent lengths and polymeter

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| R-001 | Independent pattern length per sample lane | P0 | Lanes can use different cycle lengths without resetting each other |
| R-002 | Support practical lengths from 1–32 events per lane | P0 | Length changes do not corrupt other lanes |
| R-003 | Independent phase offset | P0 | Lane can start at a different master-clock phase |
| R-004 | Pattern rotation | P1 | Rotate events without rewriting their relative order |
| R-005 | Per-lane clock division and multiplication | P0 | Ratios such as 1/2, 1, 2, 3 and supported tuplets remain stable |
| R-006 | Polyrhythm ratios | P0 | Support 3:2, 2:3, 3:4, 4:3, 5:4, 4:5, 7:4 and user-defined integer ratios within bounds |
| R-007 | Odd meters and asymmetric groupings | P2 (deferred beyond 1.8) | Future version: add a versioned time-signature and additive-grouping model. CHOPPAH 1.8 remains a 4/4 master transport; 5/7/11/13 lane cycles are polymeter, not 5/8 or 7/8 meter support. Do not claim odd-meter support in 1.8. |
| R-008 | Per-lane reset modes | P1 | Free-running, reset on bar, reset on pattern start |
| R-009 | Visual phase feedback | P0 | Screen shows each lane's progress and next event position |
| R-010 | External clock compatibility | P0 | Polymetric lanes remain phase-stable when following MIDI clock |

A 7-event cycle over a 16-step reference is a polymetric relationship, not a requirement to force the entire song into 7/8. The engine must distinguish:
- **Meter:** how beats are grouped into bars.
- **Subdivision:** how a beat or bar is divided.
- **Polymeter:** simultaneous cycles of different lengths.
- **Polyrhythm:** simultaneous rhythmic ratios such as 3 against 2.

### 6.3 Event operations

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| R-020 | Trigger a selected slice on an event | P0 | Sample-accurate event scheduling |
| R-021 | Select a fixed slice, rotate through slices or choose from a defined slice set | P0 | Selection is deterministic when probability is disabled |
| R-022 | Per-event probability | P0 | Same seed and pattern reproduce the same result |
| R-023 | Per-event velocity / level | P0 | Scales sample voice level only |
| R-024 | Ratchets and retriggers | P0 | 2×, 3×, 4×, 6× and 8× lane ratchets; firmware PR #16 extends the lane scheduler and scene format to 8×. Dense host fixture and exact-head CI must pass; physical maximum-density timing/CPU acceptance remains a release gate. |
| R-025 | Burst / roll events | P1 | Bounded event density; no scheduler overflow |
| R-026 | Conditional events / every-N-cycle triggers | P1 | Conditions repeat deterministically |
| R-027 | Skip, repeat, reverse and neighbour-slice operations | P1 | Operations apply to sample events only |
| R-028 | Event-level pitch, gate, start offset and reverse locks | P1 | Locks are saved with the pattern |
| R-029 | Deterministic random seed per pattern | P0 | Recalling a pattern reproduces the same generated sequence |
| R-030 | Live mutation amount | P1 | Mutation can be performed without losing the saved base pattern |

### 6.4 Rhythm generation tools

These are pattern generators for sample events—not sound generators.

- **Euclidean:** distribute a chosen number of sample triggers across a lane length; rotate the result.
- **Clave / Afro-Cuban templates:** provide editable event templates and accent maps for 3-2 and 2-3 son clave-inspired phrasing.
- **Odd-meter templates:** 5/8, 7/8, 9/8, 7/4 and additive groupings.
- **Break shuffle:** reorder, skip, repeat or displace slices from the source break.
- **Breakcore mutation:** bounded bursts, rapidly changing event density, slice jumps and phase displacement.
- **Unequal rhythmic grouping:** user-defined sequences of unequal group lengths, rests, abrupt phrase-length changes and accent displacement.
- **Humanise:** controlled timing and velocity variation, constrained by the timing grid and user-set limits.

Templates are starting points, not hard-coded genre emulations. All generated events must remain editable.

### 6.5 Generator and phrase controls

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| R-040 | Complexity control | P0 | Controls slice jumps, skips and repeats; zero is unmodified playback |
| R-041 | Anchor control | P1 | Protect selected events / accents from mutation |
| R-042 | Roll control | P0 | Controls probability and density of sample retriggers |
| R-043 | Fill control | P1 | Adds bounded event variations at phrase endings |
| R-044 | Phrase lengths 1, 2, 4, 8 and 16 bars / cycles | P1 | Fill and mutation timing is repeatable |
| R-045 | One-shot randomise with undo | P0 | Randomises sample-event pattern only; undo restores prior state |
| R-046 | Freeze / lock generated pattern | P1 | Locked pattern does not mutate until unlocked |

---

## 7. Looper and pattern performance

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| P-001 | Record live slice triggers and performance gestures as events | P0 | Captured events replay in time |
| P-002 | Loop recorded events | P0 | Loop lengths include 1, 2, 4, 8 and 16 bars or supported cycles |
| P-003 | Overdub additional sample events | P0 | Existing events remain intact |
| P-004 | Undo last overdub | P1 | Restores previous event layer |
| P-005 | Commit loop to a pattern | P1 | Pattern recalls identically |
| P-006 | Pattern chain | P1 | Queue pattern changes to a defined boundary |
| P-007 | Live clear / mute / solo per lane | P0 | No unintended transport reset |
| P-008 | Pattern save and recall | P0 | Pattern includes lane lengths, phases, event locks and random seeds |

The looper records actions that trigger or manipulate samples. It does not record or sequence synthesized notes.

---

## 8. Live sample manipulation and FX

### 8.1 Performance actions

The 11 black keys are dedicated to sample and break performance. Suggested default map:

| Pad | Action | Behaviour |
| --- | --- | --- |
| 1 | Freeze | Hold a short captured region / slice |
| 2 | Stutter | Retrigger current region at a selected division |
| 3 | Roll | Repeated sample triggers at selected subdivision |
| 4 | Reverse | Reverse current sample voice while held |
| 5 | Scrub | Move through the active sample region |
| 6 | Tape stop | Slow playback to stop; release / retrigger resumes on grid |
| 7 | Slice random | Choose a random slice from the active set |
| 8 | Slice repeat | Repeat the current slice |
| 9 | Pitch drop | Momentary downward pitch / speed gesture |
| 10 | Break mute | Gate the break while clock continues |
| 11 | Fill / mutation | Apply a phrase-bounded sample-event variation |

Pads are assignable. Each action must have momentary and, where useful, latched behaviour. No pad may trigger a synthesized sound.

### 8.1a The pads as built: GLITCH, DOUBLE, SCRATCH and RANDOM's MODE (added 1 Dec 2026, 1.10)

The fifth black key, FREEZE (the held slice looping, which the rolls already cover), becomes GLITCH; HALF SPEED gets
a MODE whose second setting is DOUBLE; TAPE STOP gets a MODE whose second setting, SCRATCH, makes the pad the hand
on the record. Settings: `brk_padset_t` keeps its layout (FREEZE's length byte is DOUBLE's style, its pitch
DOUBLE's; the two reserved bytes DOUBLE's RATE and TAPE STOP's MODE, 0 in older saves: CHOP x2, TAPE); HALF SPEED's
MODE and GLITCH's four settings are appended to `settings_t` (older saves: HALF, 1/8 over a bar, 60 %, pattern 1),
so no new magic.

| ID | Requirement | Priority | Notes |
| --- | --- | --- | --- |
| PD-001 | **DOUBLE (HALF SPEED's MODE):** held, the loop plays R (2, 3, 4) times as fast on the grid, from the next 16th: each step the slice the pattern (or the loop) has at the virtual step R x step, and R - 1 more inside the step; let go, the loop is in phase again (the sequencer counted on). A roll, TAPE STOP, a key looping or a pack one-shot keeps the voice | P1 | HALF SPEED's K1 MODE: HALF or DOUBLE (the mode as the pad goes down); HALF: K2 SPEED, K4 PITCH; DOUBLE: K2 RATE x2 x3 x4, K3 STYLE CHOP (the slices cut short, the pitch kept) or SPEED (the voice R times as fast: higher), K4 PITCH. The two modes keep their pitches separately. Stopped: SPEED's speed alone |
| PD-002 | **DOUBLE's picture:** the loop folded R times into the width, the folds marked, the playhead at the loop's own pace (so the break under it races R times as fast), what it played this pass lit, speed lines, the rate and the style | P1 | `p_dbl`, `p_dbl3` |
| PD-003 | **SCRATCH (TAPE STOP's MODE):** held, the record stops under the hand (~25 ms), silent when stopped; ALGORITHM's detents move it (half a 16th a detent), either way round the break, smoothed between the clicks; its level follows its speed; the other black keys held are the fader's cut (no effect of their own meanwhile, and they don't take the screen); let go, it spins back up in SPIN UP's time and the next step puts it back on the beat. Stopped, it scratches where the break was and fades when let go | P1 | `brk_jog`, `scr_tick`; status `scr`, `scr_pos`, `scr_speed`, `scr_cut` |
| PD-004 | **SCRATCH's picture:** the record from above, the break's waveform round it once and turning with it, the part under the needle lit, the label's cue line on bar 1, the tonearm, the speed and its direction, the fader shut on a cut | P1 | `p_scratch`, `p_scratch_back`, `p_scratch_cut` |
| PD-005 | **GLITCH:** held, the bar in parts on the grid (1/16, 1/8, 1/4), the pattern over one bar or two; each part's treatment from the pattern (`brk_glitch_kind`: the PATTERN's seed and the part, AMOUNT % of them treated): STUT (its first 1/32 repeated), BUZZ (its first 1/64), CRSH (held at ~7 kHz, 4 bits and the sign), DOWN / UP (the pitch bent an octave across it), REV (the part backwards), or as it is. Quantised to the next part's start (counted from the transport's start, so on the bar); let go, the loop is in phase at the next 16th. A roll, TAPE STOP, DOUBLE, a key looping or a pack one-shot keeps the voice | P1 | K1 GRID, K2 LENGTH, K3 AMOUNT, K4 PATTERN (`brk_glitch`, a word) |
| PD-006 | **GLITCH's picture:** the parts side by side, each its piece of the break drawn as its treatment does it, its tag (STUT BUZZ CRSH DOWN UP REV), the part playing lit with its progress; NEXT PART while it waits | P1 | `p_glt_wait`, `p_glt`, `p_glt16` |
| PD-007 | **DUB's feedback to 116 %:** past 100 % the echoes ring on for many bars (the loop's own losses and its soft clip hold them: they never pass full scale) | P2 | the pad's own delay; a DELAY slot in the chain keeps its own range |
| PD-008 | **RANDOM's MODE** (2 Dec 2026): K1 MODE SHUFFLE (any slice, as before), DRIFT (+-1 .. +-RANGE slices from the loop's own slice, round the break or the half in force), TWIST (any slice and, TWIST % of the rolls, a twist: REV reversed, RPT the last rolled slice again, X2 two hits in the step); K2 AMOUNT, K3 PITCH, K4 RANGE (DRIFT, 1-8 slices) or TWIST (0-100 %) | P1 | `brk_random` (a word); settings appended `rnd_mode`, `rnd_range`, `rnd_twist` (older saves: SHUFFLE, 2, 50 %); status `rnd_at`, `rnd_grid`, `rnd_slice`, `rnd_pitch`, `rnd_twist` |
| PD-009 | **RANDOM's pictures, one a MODE:** SHUFFLE the roulette (the slices round a wheel as spokes, the ball spinning once round and slowing into the new pocket, the slice big at the right raised by its pitch); DRIFT the jumps (the slices along the bottom, the grid's playhead, an arc from it to the slice played, as high as it is far, the last eight fading, the jump and the rolls of the last 16 steps); TWIST the slot machine (SLICE, PITCH and TWIST reels spinning and stopping one after another, each lit as it lands). Off a roll: the loop's slice, ON GRID | P1 | `p_rnd`, `p_rnd_drift`, `p_rnd_twist` |

### 8.2 Effects

The existing sample FX chain is retained and refined. Effects process sample audio only.

- DJ low-pass / high-pass filter.
- Ring modulation as an audio effect on the sample (not an oscillator voice).
- Flanger.
- Degrader / bit reduction / sample-rate reduction.
- Drive, crunch and tape saturation.
- Delay / ping-pong delay.
- Reverb.
- EQ.
- Compressor / clipper / limiter.
- Tremolo / amplitude modulation of sample playback.

The FX chain must remain bounded and bypassable. Preserve current per-slot settings and effect ordering where practical.

### 8.2a The FX page as an accordion (added 2 Dec 2026)

The FX page showed the slot twice (the tabs FX 1 2 3 4 and the chain's chips), had two navigators for one list
(SELECT the slot, FX again the part, then the next slot) with the order nowhere on screen, moved K4 between MIX,
SEND, LEVEL and TARGET, said ON / BYPASS in a small word, and spent rows on the break's waveform and an empty "MOD
OFF" box. Its rows 44..191 now hold the chain's four slots (six since A-49i) as an accordion. No settings change.

| ID | Requirement | Priority | Notes |
| --- | --- | --- | --- |
| A-49c | **One list:** SELECT walks CHAIN, then each slot and, when the slot is on, its parts (MAIN MORE MOD; an MB COMP's six), stopping at both ends; FX again jumps to the next slot's first part (from CHAIN: slot 1); FX held + SELECT still moves the slot | P1 | `fx_walk`, `fx_next_slot`; `ui.fx_chain` |
| A-49d | **Open is on:** a slot on is open, bypassed or empty folded to its line; SEL + FX switches it on or off and it opens or folds; the open slot under the cursor shows its picture (as modulated now), its level in and out and its parts; an MB COMP keeps its own view under four short lines | P1 | `draw_stack`, `st_slot` |
| A-49e | **A mix for every slot:** each line shows the slot's mix as a ring of dots and a number; K4 is the mix on MAIN, MORE and MOD (MORE keeps its fourth on REVERB and EQ); on CHAIN K1–K4 are slots 1–4's mixes. DELAY's K4 stays SEND and EQ's the mid's frequency (EQ has no dry: its line shows the frequency, no ring) | P1 | `x_mixk`, `mix_text` |
| A-49f | **MOD's knobs:** RATE, DEPTH, TARGET on K1–K3, the mix on K4, the SHAPE on PRESETS (the FX page and ARP's pads alike) | P1 | `x_idx`; the extras keep their places (`fxx` x[4..7]) |
| A-49h | **MB COMP in colour, on brand:** its three bands in CHOPPAH's own three colours from the pack's theme (LOW its warn, the factory's red-orange; MID its mid, orange; HIGH its hi, gold): the band tabs underlined (the chosen one filled), each band's curve, name block and level meter in its colour, the spectrum filled with each band's tint; the reduction meter runs gold, orange, red as it deepens (up to 3 dB, to 9, past 9) | P2 | `MB_COL`, `mb_heat`, `th_warn` |
| A-49g | **The chain at a glance:** the tab bar shows CHAIN, then a box a slot (amber on, grey bypassed, an outline empty), the cursor's underlined; the break's waveform is not drawn on FX | P2 | `draw_tabs` |

### 8.2b Six slots and BAND GATE (added 2 Dec 2026)

Laurens asked for a gate keyed on frequency, after digitalfishphones' free Floorfish (an expander / gate whose
detector listens through a filter), but better, and for six slots now the accordion has room. The chain grows to six;
BAND GATE is the library's fifteenth effect (a pad's too).

| ID | Requirement | Priority | Notes |
| --- | --- | --- | --- |
| A-49i | **Six slots:** the chain is six slots in series; `brk_fx_t` keeps the first four where the settings always had them, 5 and 6 are appended to the settings (`fx_ext`, `mbc_ext`, `fxx_ext`: older saves load with both empty) and reach the engine by `brk_fx_set_ext`; slots 5 and 6 keep their state (2.2 KB each) in the pool beside the pads' (`pfx_mem`, 13 KB), 1–4 theirs in RAM as before. The accordion: the open slot full, the other five slim lines (12 rows), all six on screen; under MB COMP and BAND GATE, two columns of three sit above the effect detail. The tab bar six boxes. CHAIN: K1–K4 slots 1–4's mixes, **SEL + K1 / K2 slots 5 and 6's**. MIDI: slots 5 and 6 on CC 102–109 (40–47 are taken). The MIXER lights six. The overload guard still sheds from the chain's end | P1 | `chs`, `chm`, `chx`, `chain_k`, `fx_cc_num`; `tests/scenarios/bandgate.txt` |
| A-49j | **BAND GATE:** an octave band around its KEY (40 Hz – 16 kHz) split out of the sound (Simper's SVF: high + band + low is the sound, so nothing else is touched) and listened to. MAIN: THRESH (−60 – 0 dB; STEP: PATTERN, SLICE: ROLE), KEY, GATES (ALL · BAND · BELOW · ABOVE), MIX. MORE: RANGE (0 – −60 dB, how far it shuts), ATTACK (0.1 – 30 ms), RELEASE (5 – 1000 ms), TRIGGER: LEVEL (open over threshold, held 10 ms, shut 3 dB under it) · DUCK (the other way) · STEP (open on a pattern's 16ths: 1/4 1/8 1/16 OFFBEAT OFF 16 BACKBEAT TRESILLO SKIP) · SLICE (open on slices of a Slice Map role: KICK SNARE HAT PERC KICK+SNR SNR+HAT ANY). Each hit opens it for 5 ms, then its release. New slots start at −40 dB. Its MB COMP-style detail view pairs the closed frequency response and keyed octave with a live threshold meter (or the selected pattern / role for STEP / SLICE), gate-scope map, and an attack/release contour down to RANGE. | P1 | `FXT_BGATE`; the hits: `brk_step_events`, `brk_role_events` → `brk_fx_hits`; engine `test_band_gate` |

### 8.5 ROUTE: where each sound goes into the chain, and how loud (added 2 Dec 2026)

Laurens asked how routing between the sources (master, break, fill, one-shot, overlay) would work: to which effect
slots and how loud, with the MIXER and the FX page in view. The design (the canvas's ROUTE boards) chose **IN AT**
over a window or a matrix: the chain stays one line of six slots, so its cost doesn't grow with the sources; a source
picks the slot it gets on at and rides to the end. The flash had 48 B left: BREAK TURN came out of the built-in fills
(Laurens's call) to make room.

| ID | Requirement | Priority | Notes |
| --- | --- | --- | --- |
| A-50 | **Three sources on buses of their own** (four until 6 Dec 2026: FILLS went with the fills): BREAK (the loop, the slices, the drum lanes), LOOPS (the pack's loops, the overlay), SHOTS (its one-shots) | P1 | `brk_overlay_out`, `brk_shots_out` (brk.c); `brk_fx_sources` |
| A-51 | **IN AT:** each source goes into the chain at a slot (1–6) and through every slot after it | P1 | `brk_fx_route`, sorted by slot once a block in `fx_samples` |
| A-52 | **WET:** a source's share through the chain; the rest goes around and joins after slot 6 (0 %: AROUND). The chain's FX (MASTER K1, HOME K3) sets the chain against everything that went in. Replaces GROOVE's OVL ROUTE (a save from before: LOOPS and SHOTS at 100 % or 0 %) | P1 | settings `rt_wet` |
| A-53 | **SEND:** each source thrown into the chain's DELAY and REVERB (the DUB delay without a DELAY slot), beside the slices' own throws | P1 | `app_render` |
| A-54 | **DJ:** the DJ filter (and the FLT pad) on the sources that take it; at first BREAK | P1 | `dj_x` |
| A-55 | **MASTER:** after slot 6 the black keys' PADS (their level), the limiter (OUT: a trim into it, −12 – +6 dB), the MASTER pot; FX and CLICK on its knobs too | P1 | settings `pads_level`, `out_db` |
| A-56 | **The FX-style LFO MIXER accordion:** LEVELS opens first with faders for BREAK, LOOPS, SHOTS and MASTER OUT; SELECT walks LEVELS, each ROUTE channel and GROOVE, while LFO cycles sections directly. ROUTE shows the six FX slots, source entry points, wet/around paths and MASTER. PRESETS sets IN AT, K1–K3 set source levels on LEVELS and SEL + K1–K4 edit the selected route row; GROOVE's K1 sets swing. Draw the complete 148-row screen in strips (no waveform): the route section shows the six slots above, each source line dotted where it skips slots, an entry marker, a state mark at each FX slot it goes through (amber on, outline bypassed), its around share and level; MASTER follows the chain (FX, PADS, CLICK, OUT) | P1 | `draw_mixer` (ui/mixer.c); `tests/scenarios/route.txt` |
| A-57 | **The MIXER and FX follow:** LEVELS has four channels (BREAK, LOOPS, SHOTS on K1–K3, FX shown); each FX slot line shows B L S, the sources through it | P1 | `mix_picture`, `st_slot` |

### 8.4 The recorder: patterns as recordings (added 2 Dec 2026, 1.10)

Laurens: REC and PLAY record everything that plays (every slice, the effects, the reloops: everything), pattern to
pattern, and the recording plays back exactly as it was played. The 32-step patterns (slice, pitch, ratchet, reverse
a step, the layer's events) are replaced; the drum lanes stay. Decisions (2 Dec 2026): a take rolls on into the next
pattern; the timing is kept as played, a QUANT applied afterwards as it plays; SEQ edits the recording on a grid.

| ID | Requirement | Priority | Notes |
| --- | --- | --- | --- |
| R-01 | **What is recorded:** every call the UI makes to the engine for what plays (slice keys down and up, pads, SCRATCH's jog, ARP's shots and loops, its effect keys held or latched, the split's half, MIDI's slices and drum notes) and every change to the settings that are the sound (`rc_musical`: all but MIDI, Bluetooth, the clock, the voices, the pattern), as the bytes that changed (30 a second while a knob moves) | P0 | `ui/rec.c` `rc_key` .. `rc_role`, `rc_diff`; events of 4 bytes (`rc_ev_t`) |
| R-02 | **When:** each event at its tick in its pattern (the 16th's 1/120, on the engine's own clock: `brk_status` steps and phase); played back as the transport passes it, so it lands on the audio block (5.8 ms) it landed on when played | P0 | `rc_tick`, `rc_poll` (every main-loop pass) |
| R-03 | **Pattern to pattern:** REC arms; PLAY starts the take (playing: the next pattern does); at a pattern's end the take runs on into the next (to pattern 16); REC or STOP ends it, its last pattern leading back to its first; STOP after a take goes back to its first pattern | P0 | `rc_begin`, `rc_open`, `rc_end` |
| R-04 | **Exact:** a take's first pattern begins with its STATE (each sound byte that isn't the factory's, the loops on, the half latched, the effect keys latched); playing a take puts it in place (from any of its patterns: the STATE and every setting the patterns before it changed), every round; your own settings come back at STOP, and SAVE saves yours, not the take's | P0 | `rp_state`, `rp_give_back`, `rc_yours` |
| R-05 | **QUANT:** 0–100 % of the way to the 16th for every hit (a key, a pad, a shot down; its release moves with it), as it plays: the times stay | P1 | `rc_eff` |
| R-06 | **SEQ edits it:** HITS (a bar's 16ths: the slice of each key hit; K1 the slice or a new hit, K2 NUDGE, K3 QUANT, K4 away) and the KICK, SNARE and HAT role lanes; there is no TAKE lane in the current SEQ page. SEL + REC clears the hits, a lane or the pattern; stopped, what you pick or turn is heard (issue #109: the hit's slice at its velocity, a drum step put on its role's slice; never recorded) | P1 | `seq_turn`, `draw_seq`, `seq_hear_hit`, `seq_hear_drum` |
| R-07 | **Kept:** the table in OBJ_PAT (magic PAT2: a pattern's events, bars, next, take, QUANT, lanes; 1.9's PAT1 keeps its lanes), the events (1,916 at most, all patterns) in XDATA0 as an A/B pair of copies (0xF00..0xFFF of each sector kept erased), checked by CRC against the table; SAVE writes them | P0 | `pat_load`, `rc_load`, `rc_save`, `rc_store` |
| R-08 | **Over USB** (INFO version 9): GETREC (12) reads the image (the table, then the events), PUTREC (13) writes it and RECDONE (14) checks and saves it (stopped only); a snapshot carries it (`RECS`), a pack can (PRD_PACKS) | P1 | `fm1link.js` `recordings`, `putRecordings`; `snapshot.js` |
| R-09 | **Room:** RAM `rc_ev` 7,664 B and `rc_shadow` (a settings_t) in the pool; `.data+.bss`: the table shrinks from 2,180 B to 272 | P0 | the build's lines |

Known limits: a take that changes the break comes round with the break it ended on for its first bar (a break comes
in at the bar's end); a take records over the patterns it runs into (no overdub yet).

### 8.3 Modulation

LFOs may modulate sample playback or effect parameters:
- Filter cutoff / resonance.
- Pitch or playback rate.
- Slice start / scrub position, with safe bounds.
- Delay time / feedback.
- Flanger depth / rate.
- Sample gate / amplitude.
- FX mix.

Modulation is control data; it is not a synthesized audio source.

---

## 9. Clock, timing and MIDI

### 9.1 Clock architecture

Use one high-resolution master transport clock and a deterministic event scheduler. Do not create independent timer threads per lane.

- Use fixed-point or integer phase accumulation.
- Schedule event boundaries at sample offsets within the 256-frame audio block.
- Each lane derives its next event time from the master clock plus its ratio, length and phase.
- Avoid cumulative floating-point drift.
- UI communicates with the audio engine through bounded event queues / snapshots.
- All event generation must have a strict upper bound per render block.

### 9.2 MIDI

| ID | Requirement | Priority | Acceptance |
| --- | --- | --- | --- |
| M-001 | MIDI clock input (24 PPQN) | P0 | Stable external sync |
| M-002 | MIDI Start / Stop / Continue handling | P0 | Transport follows external host |
| M-003 | Optional MIDI clock output | P1 | Sends clock aligned to internal transport |
| M-004 | MIDI CC mapping for performance parameters | P1 | Assignable to selected sample / FX controls |
| M-005 | No MIDI note instrument mode | Explicit non-goal | MIDI notes must not trigger synthesized voices |
| M-006 | A CC-only controller (issue #6, 30 Nov 2026): the break and the pattern by a CC's value (40, 41) and by steps (42, 43), PLAY by CC 44 and MMC, the black keys by CC 50–60 | P1 | `tests/midi_cc.sh`; the manual's MIDI map |
| M-008 | CLOCK IN x2 (7 Dec 2026): GLOBAL's MIDI part, K1 CLOCK IN's third step (OFF · FOLLOW · FOLLOW X2): an outside clock followed twice as fast (80 BPM in plays at 160), its phase locked to the doubled clock; clock out sends CHOPPAH's own tempo | P2 | `tests/scenarios/clock_x2.txt` |

---

## 10. Sample preparation and break management

Keep the existing desktop preparation tool and browser break manager as the source of prepared break assets.

**Packs v2, the pack builder and the pack hub** (24 Nov 2026, draft): [PRD_PACKS.md](PRD_PACKS.md). A pack carries
its breaks' settings, theme and an overlay loop; the break manager grows into a builder (any WAV,
destemmed, tempo and loops found) and packs are shared on a hub on Cloudflare.

- WAV input with native BPM and bar count.
- Trim to musical region.
- Level normalisation with headroom.
- Resample to supported device rate.
- Equal-grid or transient-assisted slice markers.
- Encode to IMA ADPCM using the existing bank format.
- Preview the encoded / decoded result before upload.
- Upload, verify CRC, read back and delete user breaks: a pack of up to 16 (v1.6), each bank written whole and
  checked whole (header, CRC-32, every slot); one quality for the pack (22.05, 16 or 11.025 kHz); kept in the browser
  (IndexedDB), exported and imported as one bank file (.chb). The SysEx command's bits 4–5 pick the bank (0: bank 1,
  so the 1.4–1.5 page still writes a break of one); INFO answers version 2 (24 bytes, the first 12 as version 1).
- Preserve the existing safe commit order: data first, bank header last.

The first release continues to target the existing bank architecture. Multi-break simultaneous streaming is not assumed.

---

## 11. Architecture

### 11.1 Proposed code layout

Adapt names to the actual codebase during implementation; do not create duplicate engines if equivalent modules already exist.

```
app/
  app.c / app.h
  ui/
    home.*          performance / waveform / lane phase view
    seq.*           sample-event lane editor
    edit.*          break and slice editor
    pads.*          performance pad mapping
    fx.*             sample FX chain
    global.*         clock, MIDI and settings
  dsp/
    brk_bank.*       sample bank and slice metadata
    adpcm.*          sample decoder
    brk_voice.*      sample voices, interpolation, pitch, reverse, fades
    brk_clock.*      master clock and transport
    brk_seq.*        sample-event lanes, polymeter and scheduler
    brk_gen.*        Euclidean, templates, mutation and probability
    brk_loop.*       event looper / overdub
    brk_fx.*         sample FX chain
tools/
  prep_breaks.py
  fm1_breaks.py
tests/
  engine/
  scenarios/
```

### 11.2 Explicit removals / deprecations

The following are outside the v2 product and must not be developed further:

- Synthesized kick engine and kick presets.
- Synthesized snare and hi-hat engine and presets.
- Synth drum step lanes.
- Drum mixer controls and drum routing.
- Synthesized soundboard / one-shot sound effects.
- Synth-note sequencing, arpeggiator and melodic note lanes.
- Drum-specific MIDI note mappings.
- Any future bass or synth layer.

Existing code may be retained temporarily to keep builds working during refactoring, but it must be disabled from the user-facing product and removed in a deliberate cleanup after dependencies are understood. Do not delete code blindly before checking build, settings migration and memory effects.

**Historical migration note (v1.5.5):** the synthesized kick, snare and hi-hat engines, pages and presets were removed; their settings bytes remain reserved so older saves load safely. The pattern's drum lanes and drum MIDI notes were retained as sample lanes: each hit triggers a slice classified by the Slice Map as kick, snare or hat, so older patterns continue to play from the loaded break.

### 11.3 Memory and performance

- Keep the current decoded-break buffer strategy unless measurements justify a change.
- Budget sample voices and delay/reverb buffers against the 336 KB pool.
- Avoid decoding a second full break unless the buffer budget supports it.
- Bound maximum events per lane and maximum events per audio block.
- Keep the audio scheduler allocation-free.
- Keep DSP tests platform-independent where possible.
- Preserve overload shedding: optional FX quality / extra voices are reduced before audio stability is compromised.

### 11.4 Persistence and migration

- Introduce a new settings / pattern schema version for sample-only patterns.
- Preserve break bank compatibility unless a format change is necessary.
- Old patterns containing synthesized drum lanes must not silently map those lanes to sample triggers.
- On loading an old save, retain compatible break, tempo, FX and sample settings; ignore deprecated drum/synth fields and initialise new sample lanes to safe defaults.
- Provide a clear migration / reset path and do not overwrite old data until the new save has been verified.

---

## 12. UI / interaction requirements

### 12.1 SEQ page

SEQ edits sample-event lanes only.

- Lane selector.
- Event grid with variable lane length.
- Current lane length, ratio, phase and subdivision.
- Event slice assignment / slice rule.
- Probability, velocity, ratchet and event locks.
- Lane mute / solo.
- Visual indication of master beat and lane cycle.
- A clear distinction between bar position and lane cycle position.

### 12.2 Rhythm editor

A dedicated POLYMATH view should make the relationship between cycles visible:

- Each lane is a horizontal ring / timeline with its own number of events.
- A shared master phase indicator.
- Current event and next event.
- Lane length and ratio labels.
- Accent and probability indicators.
- A way to rotate / offset a lane.
- A compact mode for live use; detailed edit mode for setup.

Do not use a static 16-step grid as the underlying timing model. A 16-key grid can be a convenient editor, but the engine must support variable-length event sequences.

### 12.3 Help and feedback

- Every page has concise help cards.
- Show clock source and sync state.
- Show overload and missing-sample warnings.
- Clearly show when a pattern is mutated but not saved.
- Never imply that a silent / empty sample lane is a synthesized drum voice.

---

## 13. Non-functional requirements

| ID | Requirement | Target |
| --- | --- | --- |
| N-001 | Audio stability | Zero xruns in a 1-hour soak at supported maximum voice / FX configuration |
| N-002 | Timing | Sample-accurate event placement within each render block |
| N-003 | Trigger latency | Under 10 ms for free-play pad triggers |
| N-004 | Determinism | Same pattern, seed and clock produce the same generated events |
| N-005 | Bounded work | No unbounded event generation or memory allocation in audio callback |
| N-006 | Boot | Reach playable state in under 2 seconds |
| N-007 | Regression | Engine tests and host scenarios run in CI |
| N-008 | Recovery | Existing safe update / stock restore workflow remains documented |
| N-009 | UI clarity | No synth, drum-machine or melodic-sequencer controls remain in the user-facing flow |

---

## 14. Milestones

| Milestone | Scope | Exit criteria |
| --- | --- | --- |
| M0 — Product cleanup | Remove synth drum UI from the active product flow; document deprecated code | No synth drum lanes or voices exposed |
| M1 — Sample player | Break library, playback, slices, pads, pitch, reverse and fades | Sample playback and slice acceptance tests pass |
| M2 — Sample sequencer | Variable-length sample-event lanes, sample-accurate scheduler | Different lane lengths run stably against one clock |
| M3 — POLYMATH core | Ratios, phase, polymeter and visual phase; odd/additive meter deferred (R-007) | 3:2, 5:4, 7-event and 16-event cycles stay aligned to the 4/4 master clock |
| M4 — Generators | Euclidean, clave templates, odd-meter templates, break mutation | Generated patterns are editable and deterministic |
| M5 — Performance | Sample-only pads, stutter, rolls, freeze, scrub, tape stop and fills | All performance actions work without audio glitches |
| M6 — FX and modulation | Sample FX chain and modulation refinement | CPU / memory budgets and soak tests pass |
| M7 — Looper and MIDI | Event recording, overdub, pattern chain, external sync | Reproducible loop and MIDI clock scenarios pass |
| M8 — Release | Manual, help, emulator, web installer, recovery and soak test | All P0 requirements and non-functional tests pass |

---

## 15. Acceptance demo: BREAK INTERFERENCE

A release candidate must demonstrate a sample-only performance:

1. Load one break and set its BPM.
2. Slice it into 16 regions.
3. Trigger slices live from the white keys.
4. Create four sample-event lanes with different cycle lengths (for example 16, 7, 14 and 15 events).
5. Set one lane to a 3:2 relationship and another to a 5:4 subdivision.
6. Let the lanes run simultaneously for at least 64 bars without timing drift or unwanted resets.
7. Apply stutter, reverse, roll, freeze and a phrase fill.
8. Record live gestures into the event looper and overdub.
9. Save, reboot and recall the pattern.
10. Record the master output over USB audio.

**Pass condition:** every audible event comes from sample playback; all lanes remain synchronised to the master clock; no synthesized drum or synth voice is required.

---

## 16. References

- Existing CHOPPAH implementation and history: https://github.com/profikid/fm1-break-choppah
- Platform: https://github.com/charlesvestal/fm1-base
- Board support: https://github.com/hugelton/felucca-bsp
- FM-1 X0X reference (study only; do not inherit synth/drum sequencing scope): https://github.com/charlesvestal/fm1-x0x
- M-VAVE FM-1 Open SDK: https://github.com/m-vave/fm1_open
- FM-1 reverse engineering: https://github.com/AL-255/FM-1-RE
