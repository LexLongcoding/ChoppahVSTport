# CHOPPAH 2.0 — release plan

**Status:** release planning; not released or hardware-validated  
**Planning baseline:** 10 December 2026  
**Previous public generation:** CHOPPAH 1.6 (23 November 2026)  
**Repository:** `profikid/fm1-break-choppah`

This is the canonical release plan for CHOPPAH 2.0. It describes the intended release story, the feature groups to verify, the release gates, and the order of work. It does not turn source code or host tests into a claim of physical-device acceptance.

## 1. Release position

**Recommended version: 2.0.0.**

CHOPPAH 2.0 is a major evolution of the 1.6 instrument, not a routine patch. The product has grown from a break slicer with user packs into a broader sample-based performance instrument: deeper slice control, layered sample playback, pattern recording/editing, a larger effects system, source routing, richer pack persistence, and expanded connectivity.

**Working headline:**  
> CHOPPAH 2.0 — The breakbeat instrument evolved.

**One-sentence description:**  
A sample-first performance instrument for the M-VAVE FM-1: chop breaks, build evolving patterns, layer loops and one-shots, shape the sound through a six-slot effects chain, and take performances further with packs, recording and MIDI.

Do not position 2.0 as a new product or a synth/groovebox. Its identity remains break-first and sample-only.

## 2. What changed since 1.6

The public 1.6 baseline centred on custom break packs: up to 16 user breaks across two banks, with read-back, sharing and `.chb` import/export. The 2.0 story should explain the evolution from that foundation.

### A. Break performance and manipulation
- Sixteen-key break slicing and direct slice triggering remain the core interaction.
- Hold a slice to configure its own loop window, length, start, pitch and playback mode.
- Performance pads provide rolls, reverse, glitch, half/double, tape stop/scratch, gate, randomisation, filter throws and dub throws.
- Generator and split performance tools create variations from the loaded samples.
- Break changes are designed to happen on musical boundaries without an audible gap; this is a critical real-device acceptance item.

### B. Layered sample performance
- Overlay sample loops and one-shots alongside the main break.
- Assign loops and shots to performance keys/pads using the pack's key map.
- Route and mix the break, loops, shots and effects as distinct sources.
- The sound remains sample-derived. Do not describe this as synthesized drum lanes or a synth engine.

### C. Patterns, recording and editing
- Sixteen stored patterns and the sample-event sequencer.
- Record a live performance into a take and work with the resulting session in EDIT.
- EDIT is the session/take editor; it is not the removed MATHCORE scene editor.
- Describe only the recording/editing actions verified in the current firmware and manual.

### D. Effects and sound design
- Six serial master FX slots, with supported effects selectable in the chain.
- BAND GATE adds frequency-band keyed gating and trigger modes.
- Per-slice effects and performance-pad effects.
- Mixer levels and source routing for BREAK, LOOPS, SHOTS, FX and MASTER; source insertion point, wet/around, sends and DJ filtering where supported.
- MB COMP uses the CHOPPAH theme palette for its band presentation.

### E. Packs, backup and recovery
- Pack v2 can carry device sound configuration, slice setup, pad settings, FX chain state and pattern data.
- **Live pack loading (new 2.0 P0 candidate):** receive and stage a replacement pack while the current performance continues, show truthful transfer/verification/commit state in the playing header, and hand over at a selectable musical boundary. This remains planned until flash safety, audio continuity and physical FM-1 acceptance pass.
- USB snapshot backup/restore supports device recovery workflows.
- Pack compatibility must be verified against the exact release firmware and Hub build; do not imply every optional chunk is supported by every older firmware.

### F. Connectivity and external control
- MIDI clock and MIDI control remain part of the performance workflow.
- USB and Bluetooth MIDI routing must be tested on real hardware.
- Two-device LINK/session capabilities are a candidate 2.0 story only after the current implementation, pairing flow and physical two-device behaviour are verified.
- MIDI arrangements in packs are a separate feature spec; do not advertise them as shipped until firmware and Hub support are both confirmed on the release SHA.

## 3. Explicit exclusions — do not market these as 2.0 features

The following were removed or are not part of the current product definition:
- **MATHCORE scenes, lanes, chains, macros and groove-event workflow.** The former PRDs are archived for historical reference only.
- **Dedicated built-in / pack FILL catalogue and fill-assisted break switching.** Removed on 6 December 2026. A generator parameter or an individual CUT shot is not the removed fill system.
- **Synthesized drum, bass or lead voices; a synth sequencer; generic note-instrument mode.** CHOPPAH remains sample-only.
- **Audio input recording.** The FM-1 has no audio input; recording means capturing performance events/takes, not sampling an external input.
- **Wi-Fi / Ableton Link.**
- Any feature described only in a future-facing PRD or roadmap, unless its release-SHA implementation and tests are confirmed.

## 4. Feature truth and evidence rules

Use these labels in the release checklist, release notes and promotion:

| Label | Meaning | Public claim? |
|---|---|---|
| Implemented + host-tested | Present in source and covered by automated tests | Yes, but do not imply hardware validation |
| Implemented, host evidence incomplete | Source exists but automated coverage is incomplete | Only after manual verification |
| Hardware-validated | Tested on a physical FM-1; SHA and evidence recorded in `HARDWARE_CHECK.md` | Yes |
| Hub-dependent | Requires matching Hub support / pack serialization | Only when both sides are released |
| Planned / open | PRD or roadmap only | No |
| Removed / deferred | Explicitly out of current scope | No |

**Release truth as of this plan:** the repository's current README describes a 1.9 development snapshot. The current status documents say physical FM-1 acceptance remains outstanding. Therefore 2.0 is a planned version, not a release candidate and not validated hardware.

## 5. Release gates

### Gate 1 — Freeze scope
- [ ] Confirm the 2.0 feature inventory against current `main`, current manual and Hub compatibility.
- [ ] Remove stale MATHCORE / FILL / synthesized-drum language from active docs, manual, emulator, site and promo assets.
- [ ] Decide which optional features are in 2.0 and explicitly defer the rest.
- [ ] Freeze the release branch / commit SHA before final verification.

### Gate 2 — Software correctness
- [ ] Run the essential firmware build and correctness tests on the exact candidate SHA.
- [ ] Run pack import/export and old-pack compatibility fixtures.
- [ ] Run recorder / EDIT, patterns, layers, split, six-slot FX, routing and break-change regression scenarios.
- [ ] Verify USB and BLE MIDI clock start/stop/tempo behaviour; test TRS clock only if it is in the advertised compatibility matrix.
- [ ] Verify Hub pack serialization and install compatibility against the exact candidate firmware.
- [ ] Verify live pack staging, validation, cancellation/failure recovery and beat/bar handover; prove the active pack remains usable until commit.
- [ ] Record build image, `.data+.bss`, `.ram_text` and sample-pool budgets for the candidate SHA.

### Gate 3 — Physical FM-1 acceptance (release blocker)
- [ ] Run `docs/HARDWARE_CHECK.md` on each supported FM-1 / flash variant.
- [ ] Measure worst-case render load and xruns with the maximum supported sample voices and a populated six-slot FX chain.
- [ ] Complete the 60-minute soak with zero xruns and no loss of responsiveness.
- [ ] Verify no click/pop, stuck voice or corruption during SAVE, normal stopped pack installation, live pack staging/commit and power cycle.
- [ ] For live loading, confirm the header reports actual received bytes and distinct VERIFYING / READY / SWITCHING states without hiding BPM or PLAY status.
- [ ] Verify break switching, including split / loop edge cases, by ear on the device.
- [ ] Verify a live pack transfer during maximum representative playback/FX load: no audible interruption, clock reset/drift, sequencer interruption or active-pack corruption.
- [ ] Verify MIDI clock stability and start/stop with the actual supported connection paths.
- [ ] Verify install, restore-stock and reinstall for each supported flash variant.
- [ ] Attach raw check JSON, firmware SHA, unit/flash details and relevant recordings to the linked issues; record the results in `HARDWARE_CHECK.md`.

**No hardware claim without evidence.** A passing host test, emulator run or browser demo is not a physical FM-1 pass.

### Gate 4 — Release candidate and distribution
- [ ] Tag the exact validated SHA as `v2.0.0-rc.1` (or later RC).
- [ ] Test the public installer, emulator, manual and release download against that same candidate.
- [ ] Verify rollback / stock restore instructions and known limitations.
- [ ] Publish final release notes with only verified features.
- [ ] Tag `v2.0.0`, publish firmware binaries and update the Hub/catalogue listing.
- [ ] Update README, manual, changelog and supported-device notes in the release commit.

## 6. Recommended execution order

1. **Documentation and scope cleanup** — this plan, status matrix, README, manual and promotion copy agree.
2. **Candidate audit** — inspect current `main`; reconcile every advertised feature with source, tests and Hub support.
3. **Close software P0s** — only correctness gaps that block the agreed feature set; avoid opportunistic feature expansion.
4. **Physical testing** — run the hardware checklist and fix any audible, timing, memory, CPU or flash-write failures.
5. **Release candidate** — freeze SHA, build, install, test and collect evidence.
6. **Launch preparation** — screenshots / clips, demo sequence, release notes, community posts and support responses.
7. **Release** — tag and publish 2.0.0 only after all blockers are green.

## 7. Launch story and demo sequence

Lead with what the instrument does, not a list of implementation details.

Suggested 60–90 second demo:
1. Start with a recognisable break playing.
2. Chop it live across the white keys; hold a slice and change its loop.
3. Use a black-key performance pad for a roll, reverse or glitch gesture.
4. Show the generator or split workflow creating a variation.
5. Bring in a loop or one-shot layer.
6. Build a six-slot FX chain and demonstrate BAND GATE / a strong audible transformation.
7. Record a take, show the pattern/session workflow, then show the pack and USB workflow.
8. End on the full performance and the install / emulator / source links.

Do not cram every feature into one video. Make separate short demonstrations for slicing, pads, layers, FX, recording/editing, packs and connectivity.

## 8. Suggested public copy

**Short:**  
CHOPPAH 2.0 turns the M-VAVE FM-1 into a deeper sample-based breakbeat performance instrument. Chop and loop slices, mangle breaks live, layer loops and one-shots, build patterns, record performances and shape the sound with a six-slot FX chain.

**Long:**  
CHOPPAH started as an Amen break chopper. 2.0 takes that idea further: a hands-on sample instrument for slicing, looping, rearranging and performing breaks, with layered loops and one-shots, a pattern and take workflow, a six-slot effects chain, detailed source routing and pack-based sound setups. It stays true to the FM-1 and to the core idea: the sample is the instrument.

Use this copy only after each named feature is confirmed on the release candidate. Keep the 2.0 label as “coming” / “in development” until the release gates are complete.

## 9. Document ownership

- Product identity, interaction and control rules: [CHOPPAH_DESIGN_SYSTEM.md](CHOPPAH_DESIGN_SYSTEM.md)
- Product scope and non-goals: [PRD.md](PRD.md)
- Implementation evidence / requirement states: [STATUS.md](STATUS.md)
- Release execution checklist: [FIRMWARE_RELEASE_TODOS.md](FIRMWARE_RELEASE_TODOS.md)
- Physical device procedure and evidence: [HARDWARE_CHECK.md](HARDWARE_CHECK.md)
- Feature contracts: [PRD_LAYER.md](PRD_LAYER.md), [PRD_TAKE_EDITOR.md](PRD_TAKE_EDITOR.md), [PRD_PACKS.md](PRD_PACKS.md), [PRD_LINK_SESSION.md](PRD_LINK_SESSION.md), [PRD_MIDI_PACKS.md](PRD_MIDI_PACKS.md)
- Promotion planning: [promo/POSTS.md](promo/POSTS.md)
- Historical snapshots: [archive/](archive/)
