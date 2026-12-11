# CHOPPAH DUB — Effect Engine & UI Redesign

**Product requirements document** · v1.0 · 10 Dec 2026  
**Status:** Proposed implementation specification  
**Target:** CHOPPAH firmware for M-VAVE FM-1  
**Related work:** PR #177 — DUB pad redesign  
**Design reference:** FabFilter Timeless 3, interpreted as a compact, hardware-aware performance delay, not a feature-for-feature port.

## 1. Summary

Redesign DUB from a basic delay throw into a characterful, playable stereo dub-delay instrument: a mini Timeless-inspired effect with strong factory sounds, musical feedback, tone shaping, motion and a clear animated representation of the repeats.

The DSP implementation is shared. **Runtime instances are not shared.** Every DELAY/DUB FX-chain slot owns an independent instance, and the DUB performance pad owns another independent instance. Their buffers, parameters, filter history, modulation phase, feedback state and visual state must never alias or borrow from one another.

The DUB pad is a standalone effect instance. It must not become a controller for a DELAY slot when one exists in the chain.

## 2. Problem

The current DUB experience is too basic and weak by default. Its visual treatment does not communicate a delay machine convincingly. The implementation has one global delay line and a first-DELAY-slot ownership rule. The DUB pad can delegate its controls to that slot. This prevents independent effects and makes the pad's behaviour depend on chain composition.

A visual redesign over the existing singleton engine is not sufficient.

## 3. Goals

1. Make DUB immediately sound like a deliberate dub instrument: audible, saturated, rhythmic repeats with useful feedback and tone.
2. Provide a compact but expressive control surface inspired by Timeless 3.
3. Allow multiple DUB FX slots, each with independent settings and audio history.
4. Keep the DUB pad independent from every FX-chain slot.
5. Reuse one DSP implementation and common parameter semantics across all DUB instances.
6. Keep audio processing deterministic, allocation-free in the render path and stable on FM-1 hardware.
7. Make each UI view show the state of the instance it actually controls.

## 4. Non-goals

- Recreating Timeless 3 feature-for-feature.
- A desktop-style modulation matrix or unrestricted routing graph.
- Unbounded feedback or uncontrolled runaway as a normal operating mode.
- Runtime heap allocation or buffer creation in the audio callback.
- Sacrificing audio stability to preserve the current maximum delay time for every possible instance.
- Adding pitch shifting, granular processing or expensive diffusion unless measurements prove they fit. These are optional extensions, not blockers.

## 5. Mandatory instance architecture

### 5.1 Shared implementation, independent instances

There is one reusable DUB DSP engine implementation and a distinct runtime instance for each configured effect occurrence.

Required ownership:
- Each FX slot configured as DUB owns its own instance.
- The DUB performance pad owns a dedicated instance.
- Every instance owns its own ring-buffer region, length and write position; parameter snapshot and smoothing state; left/right feedback and filter state; delay-time interpolation state; modulation phase; freeze state; and visualisation snapshot.

No instance may read or write another instance's buffer or DSP history. Updating one instance's parameters must not alter another. Bypass must not clear or transfer state to another instance.

### 5.2 Shared definitions

Use a common DUB parameter structure and common DSP entry points for the pad and FX slots. UI code may present different layouts, but must map to the same parameter meanings and ranges.

The pad and each slot retain separate parameter storage. Remove the DUB pad's delegation to delay-slot value and knob handlers. Pad controls must never call FX-slot parameter handlers.

### 5.3 Routing

- FX-slot instances process only the signal routed through their own position in the chain.
- The DUB pad processes its own dedicated send/return path and instance state.
- A pad press/hold may trigger or gate its own send, but it must not change any FX-slot parameter or state.
- Preserve existing source routing and send semantics unless a separate routing change is approved.
- Remove any first-slot-only delay ownership guard.

## 6. DSP requirements

### 6.1 CORE page — essential

| Control | Behaviour |
| --- | --- |
| TIME | Tempo-synchronised musical divisions; free time if supported by the control model |
| FEEDBACK | Repeat regeneration, with a useful range and safe upper bound |
| TONE | Damping / filtering in the feedback loop; repeats darken naturally |
| MIX | Dry/wet balance with a strong, useful wet range |

Requirements:
- Stereo delay with cross-feedback / ping-pong behaviour.
- Smooth delay-time changes and interpolation to avoid clicks.
- Parameter smoothing for feedback, tone and mix.
- Feedback-loop filtering.
- Feedback protection: bound unstable gain; freeze is a separately defined mode, not accidental runaway.
- No abrupt buffer clearing on normal knob movement or tempo changes.

### 6.2 COLOR page — hardware-gated

| Control | Behaviour |
| --- | --- |
| DRIVE | Saturation in the feedback path, adding character to repeats |
| DIFFUSE | Lightweight repeat smearing / diffusion if CPU and memory allow |
| PITCH | Optional pitch treatment of repeats only if a low-cost stable implementation is demonstrated |
| WIDTH | Stereo width / cross-feedback character |

CORE plus DRIVE and WIDTH are preferred for the first implementation. DIFFUSE and PITCH may be deferred if the measured device budget does not support them. Do not expose inert or cosmetic controls.

### 6.3 MOTION page — target features

| Control | Behaviour |
| --- | --- |
| MOD RATE | Rate of delay-time modulation |
| MOD DEPTH | Subtle-to-obvious modulation depth |
| FEEDBACK PAN | Movement / placement of repeats across the stereo field |
| FREEZE | Holds a controlled recirculating buffer state; release returns smoothly to normal feedback |

Modulation must be bounded and smoothed. Freeze must not create a discontinuity or permanently lock the instance after release.

### 6.4 Factory defaults

The default DUB sound must be clearly audible without requiring the user to push every control:
- Noticeable wet level.
- Clearly audible ping-pong / stereo movement.
- Strong but controlled feedback.
- Audible tone shaping.
- Saturation / character where implemented.

Defaults must remain stable at supported tempos and must not self-oscillate uncontrollably. Validate with representative breaks and full-chain levels, not only a test impulse.

### 6.5 Resource-aware quality

The current project baseline documents 336 KB of pool memory and a 30,720-sample delay allocation (about 61 KB for interleaved int16 storage). Multiple full-size buffers cannot be assumed to fit alongside sample and other FX allocations.

Before choosing instance count and delay duration:
1. Inspect linker / pool boundaries and all pool-memory consumers.
2. Measure free pool capacity in the target build.
3. Calculate memory cost for the maximum supported number of simultaneous DUB instances.
4. Allocate all delay memory statically at startup; never allocate in the audio callback.
5. Choose a documented per-instance maximum delay length and maximum supported instance count with headroom.
6. If needed, partition a fixed DUB memory budget into independent per-instance buffers with a shorter maximum delay. Never alias or time-share one live buffer between instances.
7. Expose a safe unavailable/resource-limit state if a configuration cannot be provisioned; never silently route it through another instance.

The first release prioritises independent instances and audio stability over preserving the existing 0.70 s per-side delay length for every instance. Document actual measured limits after implementation.

## 7. UI and interaction

### 7.1 Shared visual identity

Create one recognisable DUB visual language for both contexts:
- Animated delay machine / echo path.
- Two stereo streams or paths with repeat markers.
- Repeats decay or grow according to feedback.
- Tone is reflected in the appearance of later repeats.
- Modulation is visible as movement in the delay path.
- Freeze has a clearly distinct held state.
- CHOPPAH amber remains dominant; secondary colours communicate stereo separation and state without competing with the brand.

The animation must represent the active instance's parameters and state, not be a generic loop identical for every instance.

### 7.2 FX-chain slot

- Compact view shows DUB identity and a live, legible echo visual.
- Expanded view exposes CORE / COLOR / MOTION using existing FX navigation conventions.
- Each slot renders its own values and animation.
- Display name is DUB where consistent with product identity.
- Active, bypassed, frozen and unavailable states remain distinguishable.

### 7.3 DUB pad

- The pad has its own full performance visual and parameter values.
- Holding the pad opens its own full-screen view under existing held-pad rules.
- Knobs always edit the pad instance, regardless of how many DUB FX slots exist.
- Pad animation and meters read only the pad instance's state.

### 7.4 Interaction quality

Knob changes are immediate and predictable. Navigation follows existing FX accordion conventions. No unrelated waveform/content overlaps the expanded DUB view. Avoid flicker and animations that obscure values. Freeze and high-feedback states are obvious and recoverable.

## 8. Persistence and migration

- Each FX slot persists its own DUB parameters through the existing FX-chain settings mechanism.
- The DUB pad persists its own parameter set independently.
- Loading a preset / pack restores the correct values for each slot and for the pad.
- Old saves and packs remain readable.
- Existing pad fields (division, feedback, tone and mix) must be migrated deliberately. Preserve their meaning where possible; initialise new controls to safe defaults.
- Do not reinterpret one slot's old values as the pad's values or vice versa.
- If settings structures change, update schema/version documentation and pack serialization together. Keep reserved bytes reserved unless the format migration is explicit and tested.

## 9. Performance and reliability

- No heap allocation, locks, blocking calls or unbounded loops in the audio render path.
- All instance state is preallocated and reset deterministically.
- Parameter updates cross into DSP through the existing safe control mechanism.
- DSP cost scales predictably with active instances.
- Bypass, slot reorder, preset load, transport stop and tempo changes must not cause clicks, stale pointers or cross-instance state leakage.
- Optional processing may be reduced under overload before audio stability is compromised.
- A one-hour soak at the maximum supported instance configuration must complete without audio underruns.

### 9.1 Implementation resource and persistence decision (10 Dec 2026)

The existing `CH_DUB_LEN` allocation is 30,720 interleaved `int16_t` samples (61,440 bytes total); no delay RAM is added. At most **two live instances** play: the chain's DUB (its first DELAY slot, any slot) and the DUB pad. Their runtime state sits at the head of that pool; the rest (about 15,190 stereo frames, 0.69 s at the 22,050 Hz delay rate) is split into two fixed, non-aliasing halves (about 7,595 frames, 0.34 s each): the chain's DUB from the head, the pad's to the tail. They never move, so adding, removing or editing one instance (its time, the tempo, a pack, UNDO, A/B) never moves or clears the other's line or tail; the chain's line starts from silence each time a DUB comes into the chain. The pad's line is not run while nothing goes into it and its whole length has been silent. A time longer than its line is capped, and the screen shows the time played in ms (`brk_fx_dub_capped_ms`). At 170 BPM, CLASSIC DUB (3/16) in the chain and on the pad both fit; 1/4 and longer are capped. The chain DUB's MIX keeps DELAY's send meaning (the dry sound untouched, MIX into the line, the echoes and throws back at full); a 1.11 DELAY's FEEDBACK p[1] is the DUB's feedback squared / 95 % (p[1] = fb² / 0.95, fb = √(p[1] · 0.95) on the 1/255 grid; the pad's `dub_fb` = fb²), both ways, and a migrated or adopted 1.11 value whose root is above 95 % has SAFE off (1.11 had none).

The chain plays one DUB: a second DELAY slot passes the sound on and says `OFF: ONE DUB`; turning PRESETS changes its effect, as on any FX slot. Trying to add DELAY in another slot while one DUB is active skips over DELAY. The DUB's PRESET page uses K1 to select among the 12 factory sounds. The slices' ECHO, ROUTE's send and the black keys' DELAY (now a send: K4 SEND, K1–K3 inactive) go into the chain's DUB when it plays, else into the DUB pad's line; the pad's and the chain's settings and tails stay their own. (Superseded on 10 Dec 2026: the first implementation's three fixed 232 ms regions, two chain DUBs and the pad. With two live lines the cap is about 344 ms each; the earlier "about 232 ms" limit no longer applies.)

DRIVE saturates the loop without raising its small-signal gain: a normalized saturation (`soft(x · drive) / drive`) blended in over the clean loop by up to a quarter (DRIVE / 4), so with FREEZE off every repeat is quieter than the one before, and a loud repeat loses only a few dB to the colour: one hit into CLASSIC DUB or BROKEN MACHINE keeps its third echo within ~10 / ~12 dB of the first and dies away (engine test). The FILTER (LOW-PASS / HIGH-PASS at CUTOFF) is in the feedback, right into left, as 1.11's LOW CUT was: the first echoes pass it by, each round after darker or thinner. FREEZE holds the loop as it was caught: the loop's tone, filter and saturation fade out of it while it is frozen, and fade back in when it is released. A 1.11 DELAY slot or DUB pad migrates (a settings save, a 852-byte `FXCH`, chpk.js's conversion of a 1.11 pack) onto CLASSIC DUB's CORE with no colour 1.11 didn't have, and with its tail as long: 1.11 wrote its right side unscaled, so its FEEDBACK f fell once a left / right pair (echoes 1, 1, f, f, …), where the DUB's falls every echo, so the migrated feedback is the root of f (after a slot's 95 %), on the 1/255 grid, and the legacy fields carry the DUB's feedback squared back (`dub_root`, chpk.js `dubRoot`); the new presets are not converted; no drive, no loop filter but the slot's old LOW CUT, as a high-pass at its 1.11 frequency (20 · 2^(x · 5.644) Hz: CUTOFF = (x · 5.644 − 1) / 7.6439), centred feedback pan, no modulation but the slot's own MOD, unity input and output.

The settings object appends a versioned DUB schema, independent preset IDs and parameter snapshots for six chain slots plus the pad, kept compact (16 bytes each: four bytes and twelve values in 255ths, 120 bytes in all); the legacy fields (a DELAY slot's p / mix, the pad's `dub_*`) mirror their snapshot, and an edit made through them (undo, A/B, MIDI, a take, an older editor) is adopted into it. The `FXCH` pack chunk keeps its first 852 bytes intact and adds a 372-byte extension (schema, seven preset IDs, seven 52-byte float parameter records, read onto the same 1/255 grid), making the current chunk 1,224 bytes. INFO 13's `GETSND` image is 1,400 bytes in the legacy order: `FXCH`'s first 852 bytes, the 176-byte `SLCE` at 852 (where INFO 10–12 clients read it), then the 372-byte DUB extension at 1,028; INFO 10–12 return the legacy 1,028 bytes. Pack install strips the extension for older firmware. This preserves old reads while making the new snapshots portable.

Host engine, settings/pack round-trip and UI simulator checks are the software evidence for this implementation. Target firmware size/RAM verification, listening and the maximum-instance soak on a physical FM-1 remain release acceptance items.

## 10. Acceptance criteria

### Architecture / isolation
- [ ] The chain's DUB (in any slot) and the DUB pad play at once, each with its own time, feedback, tone and mix (decision of 10 Dec 2026: one chain DUB; a second DELAY slot passes the sound on and says so).
- [ ] Changing or bypassing the chain's DUB does not alter the pad's buffer, parameters or tail.
- [ ] The DUB pad remains independent with zero, one or multiple DUB FX slots in the chain.
- [ ] Turning a DUB pad knob never changes an FX slot value.
- [ ] Reordering FX slots preserves each slot's settings and independent state.
- [ ] The chain's DUB is its first DELAY slot (any slot); moving it along the chain keeps its settings and tail.

### Sound
- [ ] Factory defaults produce a clearly audible, musical stereo dub delay on representative breaks.
- [ ] Feedback repeats are controlled at all supported tempos.
- [ ] Tone shapes / darkens repeats as expected.
- [ ] TIME and tempo changes do not produce objectionable clicks.
- [ ] DRIVE, WIDTH, modulation and FREEZE behave as labelled when implemented.
- [ ] Freeze can be entered and released without runaway or a stuck state.

### UI
- [ ] Pad and FX slot use a recognisable shared DUB visual identity.
- [ ] Each visual reflects its own instance values and state.
- [ ] Compact and expanded views remain legible on the 240 × 240 display.
- [ ] Active, bypassed, frozen and unavailable states are distinguishable.

### Compatibility / performance
- [ ] Existing 1.6-era saves and packs load without corruption.
- [ ] New pad and slot values save, reload and remain independent.
- [ ] Static memory budget and supported instance limits are documented.
- [ ] Engine tests cover isolation, parameter smoothing, bounds, freeze and buffer wrap.
- [ ] Target build passes essential firmware build and size checks.
- [ ] Maximum-supported-instance soak test has no audio underruns.

## 11. Implementation sequence

1. **Inventory and budget:** map delay call sites, render paths, slot state, pad state and pool consumers; measure available memory.
2. **Instance architecture:** introduce common parameter/state types and independent preallocated buffers; remove singleton ownership and first-slot restriction.
3. **Routing isolation:** wire every FX slot and the DUB pad to its own instance; remove pad-to-slot delegation.
4. **CORE DSP:** implement stereo cross-feedback, interpolation, tone, smoothing, safe feedback and strong defaults.
5. **COLOR / MOTION:** add only features that fit measured CPU/RAM; defer unsupported controls rather than shipping stubs.
6. **UI:** build the shared instance-aware echo visual and separate compact slot / full pad presentations.
7. **Persistence:** migrate legacy pad and slot values and verify pack round-trips.
8. **Verification:** run focused host engine tests, target build/size checks and device listening / soak tests.

## 12. Out of scope

- Reworking unrelated FX algorithms or the whole FX-chain architecture.
- Changing the global source routing model.
- Adding a new synthesizer or sample voice.
- Replacing the existing clock architecture.
- Requiring screenshots or elaborate CI workflows unrelated to correctness.

---

**Definition of done:** DUB feels like a deliberate, expressive dub-delay instrument; every occurrence is truly independent; pad and FX slot share code and visual language without sharing live state; the implementation fits the measured FM-1 resource budget and preserves existing user data.


---

## Product direction amendment — FX sound design and pad presets

**Decision:** The DUB FX-chain slot is the advanced sound-design surface. The DUB performance pad is the fast preset/performance surface. This section refines the earlier UI and control requirements and takes precedence where they differ.

### A. DUB FX slot: deeper sound design

The expanded FX slot should offer more depth than the pad. It is the place to build, tune and save a delay sound.

Organise the editor into five tabs, in this order:

1. **PRESET:** K1 selects one of the 12 factory sounds; show the complete preset list in the body and highlight the selected sound. Show its full name as K1's value.
2. **CORE:** TIME, SYNC/DIVISION, FEEDBACK, TONE, MIX, STEREO/CROSSFEEDBACK.
3. **COLOR:** DRIVE, SATURATION CHARACTER, FILTER MODE/CUTOFF, WIDTH, optional DIFFUSION.
4. **MOTION:** MOD RATE, MOD DEPTH, MOD SHAPE (only if affordable), FEEDBACK PAN, optional modulation destination.
5. **UTILITY:** FREEZE, FEEDBACK LIMIT / SAFE MODE, INPUT or SEND LEVEL, OUTPUT LEVEL, preset save/load.

The exact number of visible controls must respect the 240 × 240 display. Use the existing accordion/navigation model and contextual K1–K4 controls rather than cramming every parameter onto one screen. Group advanced parameters behind expandable sections. Do not expose a parameter until its DSP behaviour is implemented and tested.

The compact slot view remains glanceable: DUB name, active/bypass state, a small live echo visual and a useful summary of the key setting (for example division or preset name).

### B. Preset library: sound-first, useful out of the box

Ship a curated factory bank of distinct, mix-ready DUB presets. Presets should be recognisable by sound and use case, not just arbitrary parameter variations.

Initial factory bank (names are working names):

| Preset | Character / intended use |
| --- | --- |
| 01 — CLASSIC DUB | Strong, warm ping-pong; the default reference sound |
| 02 — TAPE ECHO | Dark, saturated, slightly unstable tape-style repeats |
| 03 — SPRINGY | Shorter, bright, bouncy rhythmic echoes |
| 04 — AMEN THROW | Tempo-locked breakbeat throw with pronounced feedback |
| 05 — JUNGLE SPACE | Wide, dark, long repeats for transitions and fills |
| 06 — SUBTLE SLAP | Short, low-feedback thickening |
| 07 — TRIPLE DROP | Rhythmic triplet subdivision and stereo bounce |
| 08 — DOTTED CHAOS | Dotted division, animated feedback and controlled movement |
| 09 — GHOST TRAIL | Quiet, dark repeats that sit behind the break |
| 10 — FEEDBACK RIDE | High-feedback performance preset with safe runaway protection |
| 11 — FROZEN CLOUD | Freeze-ready sustained echo texture |
| 12 — BROKEN MACHINE | Modulated, driven, deliberately rough rhythmic repeats |

Requirements:
- Factory presets must be tuned by listening on real FM-1 hardware with representative breaks.
- Presets must sound meaningfully different at matched output loudness.
- Presets must work at multiple tempos; tempo-synchronised presets follow the master clock.
- Every preset must stay within safe feedback and CPU/memory limits.
- A preset is a complete parameter snapshot, not a pointer to a shared live DSP instance.
- Loading a preset updates only the selected instance's parameters. It must not clear or borrow another instance's delay buffer.
- Include a sensible default preset and deterministic fallback if a stored preset is missing or invalid.
- The factory bank is read-only. User-created presets may be added if persistence capacity and UX permit; this is a later enhancement, not a blocker.

### C. DUB pad: preset selector as a performance control

Add a dedicated **PRESET** control to the DUB pad. It selects the pad instance's sound from the factory preset bank.

- PRESET selection is available directly from the pad's K1–K4 / encoder interaction, following the existing pad control conventions.
- The selected preset name is clearly visible in the pad view.
- Turning the preset control cycles through the available presets; selection wraps at either end.
- Changing preset affects only the DUB pad instance.
- The pad must remain playable while the preset is selected; avoid a modal workflow that interrupts performance.
- Preset changes must be click-safe. Smooth parameter transitions and preserve the pad's delay tail where technically possible. If a parameter requires a reset, do it in a controlled, click-free way and document the exception.
- The pad's other performance controls should remain immediately accessible. At minimum expose preset selection plus a small set of live macros such as THROW / FEEDBACK, TONE and MIX. These macros edit the pad instance's current parameter snapshot.
- After a macro is changed, show that the pad is modified from its factory preset (for example, an asterisk or EDITED indicator). The user can return to the preset's original values by reselecting it.
- Do not let the pad's preset selector change the preset or parameters of any FX-chain slot.

### D. FX slot preset workflow

The FX slot should also support preset loading, because it is the sound-design context:
- Load a factory preset into the selected slot instance.
- Adjust advanced parameters afterwards without changing the factory preset itself.
- If the UI and storage model support it, save a user preset; otherwise defer user-preset writing while retaining factory preset loading.
- Preset loading affects only the selected slot.
- Presets are portable parameter data. They do not contain or share ring-buffer contents, write positions, filter history, modulation phase or freeze state.

### E. Preset data model and migration

Define one versioned preset schema shared by pad and FX slots. It contains parameter values only, with explicit defaults and range validation. It must not contain runtime DSP state or buffer data.

- Keep factory presets in firmware data / const storage where practical; do not consume the scarce sample bank.
- Give every preset a stable ID separate from its display name.
- Validate values on load and clamp unsupported values to the current firmware's supported range.
- If a future firmware adds parameters, older presets receive documented defaults.
- Preset selection is stored independently for the pad and each FX slot.
- Store the pad's edited parameter snapshot independently from its selected preset ID, so a live macro tweak does not mutate the factory preset.
- Existing saves migrate to CLASSIC DUB (or the closest equivalent derived from their old settings) without losing the legacy pad's audible character.
- Preset data must not increase per-instance delay-buffer memory.

### F. Additional acceptance criteria

- [ ] Expanded FX slot exposes PRESET / CORE / COLOR / MOTION / UTILITY in that order; PRESET lists all factory sounds, highlights the selected one and shows its full name as K1's value. CORE TIME includes stepped 1–80 ms choices below 1/16.
- [ ] At least 12 distinct factory presets ship with stable IDs and validated parameters.
- [ ] Each preset has a documented sound intention and has been auditioned on device.
- [ ] Preset selection on the pad is immediate and does not open a blocking modal.
- [ ] Pad preset selection changes only the pad instance.
- [ ] FX slot preset loading changes only the selected slot instance.
- [ ] Two slots can load different presets and play simultaneously without state leakage.
- [ ] Live pad macros mark the current preset as edited; reselecting the preset restores its factory values.
- [ ] Preset changes do not create clicks or unexpectedly erase delay tails.
- [ ] Factory preset data is immutable at runtime; user edits never overwrite factory entries.
- [ ] Invalid or older preset data safely falls back to validated defaults.

**Updated product split:** FX slot = detailed sound design and preset authoring/loading. DUB pad = fast preset selection and live performance macros. Both use the same DSP engine and preset definitions, but own completely independent parameters, buffers and runtime state.
