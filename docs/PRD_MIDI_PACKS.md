# MIDI Arrangements in Packs

**Shared product and interaction authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This feature spec is subordinate to its global control and visual rules.

**Feature PRD** · v0.1 · 3 Dec 2026  
**Owner:** Laurens (Sylverline)  
**Repositories:** `profikid/fm1-break-choppah`, `profikid/choppah-hub`  
**Related:** [PRD_PACKS.md](PRD_PACKS.md), [PRD.md](PRD.md)

## 1. Product definition

A CHOPPAH pack may carry a long-form MIDI arrangement. When the pack is installed and the performer presses PLAY, CHOPPAH plays the arrangement to external MIDI devices while its own break engine, MATHCORE, loops, shots and effects continue to run.

This is a MIDI playback capability, not a synth voice or another audio lane. MIDI notes never trigger internal synthesized voices. The FM-1 remains a sample instrument.

The arrangement must be useful without the Hub at runtime: the events live in the pack's device bank and are played directly from flash.

## 2. Product requirements

| ID | Requirement | Priority | Acceptance |
|---|---|---:|---|
| MP-001 | A pack may contain one multi-track MIDI arrangement | P0 | A pack with MIDI imports, parses, installs and survives power cycle |
| MP-002 | Import Standard MIDI File 0 and 1 (`.mid`) | P0 | Format 0/1, PPQN timing, running status, tempo map and channel events parse correctly; malformed and SMPTE files fail with a useful error |
| MP-003 | Export the pack arrangement as a standard `.mid` file | P1 | Export can be opened by a desktop DAW |
| MP-004 | Store compact, timestamped events in a `MIDI` bank-v2 chunk | P0 | Round-trip fixtures are byte-identical; unknown older chunks remain compatible |
| MP-005 | Support note on/off, poly/channel pressure, CC, program change and pitch bend | P0 | All channel voice events reach the selected output with their original channel and data |
| MP-006 | Support long arrangements (hundreds of bars) without loading them into RAM | P0 | A 128-bar multi-track arrangement plays from flash with bounded RAM use |
| MP-007 | Share the existing master transport | P0 | PLAY starts at the beginning; STOP sends note-off recovery; end-of-song stops MIDI without stopping CHOPPAH audio |
| MP-008 | Optional arrangement loop | P0 | Loop restarts at the arrangement boundary without accumulating timing drift |
| MP-009 | Reuse existing USB/BLE output selection | P0 | USB, BLE and USB+BLE all work using GLOBAL → CHANNEL routing |
| MP-010 | Respect Bluetooth MIDI enable/disable and output destination | P0 | BLE OFF never sends over BLE; destination changes are respected |
| MP-011 | MIDI clock remains the existing CHOPPAH master clock in v1 | P0 | Clock output remains governed by GLOBAL; note events retain their imported absolute timing |
| MP-012 | Hub pack page can add, replace, download and remove a MIDI arrangement | P0 | Owner/collaborator edits create a new pack version; public viewers can inspect the arrangement summary |
| MP-013 | Hub validates the MIDI chunk and reports event count, track count, duration and initial tempo | P0 | Worker and browser use the same shared parser |
| MP-014 | Install only to firmware advertising MIDI-pack support | P0 | INFO protocol version 11 gates the `MIDI` bank chunk; older firmware never receives it |
| MP-015 | A pack without MIDI behaves exactly as before | P0 | Existing pack fixtures and install images are unchanged |

## 3. File and device representation

### 3.1 Standard interchange

The Hub imports and exports Standard MIDI Files. Import supports SMF format 0 and 1 with PPQN timing. SMPTE time division and format 2 are rejected explicitly in v1.

The importer merges tracks into a stable, timestamp-sorted event stream. Tempo changes are applied while converting source ticks into absolute milliseconds. Track identity is retained on every event. This makes the device representation compact and avoids keeping a full SMF parser or tempo-map interpreter in firmware.

The Hub retains the original track names and source metadata in its own pack metadata where available. MIDI SysEx and non-channel system messages are not played in v1; they are excluded from the device event stream and reported during import.

### 3.2 Bank-v2 `MIDI` chunk

The `MIDI` chunk is stored in bank 1 alongside the pack's other device chunks. It is not a browser-only `.chpk` chunk: it must be present in the installed bank for offline playback.

All integers are little-endian.

Header (16 bytes):

| Offset | Type | Meaning |
|---:|---|---|
| 0 | u16 | Chunk version, currently 1 |
| 2 | u16 | Flags: bit 0 = loop; all other bits reserved |
| 4 | u32 | Number of events |
| 8 | u32 | Arrangement duration in milliseconds |
| 12 | u32 | Initial tempo in microseconds per quarter note |

Each event is 8 bytes:

| Offset | Type | Meaning |
|---:|---|---|
| 0 | u32 | Absolute time from arrangement start, milliseconds |
| 4 | u8 | MIDI channel status byte (0x80–0xEF) |
| 5 | u8 | Data byte 1 (0–127) |
| 6 | u8 | Data byte 2 (0–127; zero for two-byte messages) |
| 7 | u8 | Source track index (0–255) |

Chunk length must equal `16 + event_count * 8`. Events must be sorted by timestamp, no timestamp may exceed duration, and all channel data must be 7-bit. The initial maximum is 16,000 events; the pack layout must account for the complete chunk before installation and refuse packs that exceed the two-bank capacity. No MIDI chunk may be split across banks.

The one-millisecond event clock is a deliberate v1 trade-off: the FM-1's app tick is 1 kHz. A later format revision may add finer timing if the platform exposes a suitable scheduler.

## 4. Firmware behaviour

- Firmware exposes INFO version 11. The Hub sends the MIDI chunk only to devices advertising version 11 or later.
- Firmware discovers the chunk while scanning the pack's existing bank-v2 directory and keeps a pointer into flash; it does not copy the arrangement into RAM.
- The scheduler runs from the existing 1 kHz app tick and uses absolute event timestamps from a single transport start time. It does not create per-track timers.
- PLAY starts the arrangement at time zero. STOP stops it and sends All Notes Off (CC 123) on all channels that have been used, plus sustain-off recovery.
- At the end, MIDI playback stops and sends note recovery; CHOPPAH's audio transport continues. If loop is enabled, the scheduler advances its start epoch by the arrangement duration and starts again.
- A bounded number of events may be emitted per app tick to keep the main loop responsive. If an event burst exceeds the limit, the scheduler must preserve order and report a scheduler-overrun diagnostic rather than corrupting state.
- Playback sends channel messages directly through the existing `plat_midi_send()` destination. It does not use the controller-output masks for physical keys/knobs, and it does not change the existing MIDI input mappings.
- Replacing or deleting the active pack clears the old arrangement pointer and stops any active MIDI notes before the new pack is applied.

### 4.1 Performer diagnostics (issue #82)

GLOBAL → MIDI exposes the active pack arrangement without adding a separate transport or occupying performance pages:
- State is `NO MIDI`, `INVALID`, `READY`, `PLAYING`, `LOOP` or `DONE`; progress is elapsed-to-duration, not a guessed bar count. `DONE` explicitly says the audio transport continues.
- The displayed destination uses the same `midi_dest()` mapping as the scheduler (`USB`, `BT`, `USB+BT`). Bluetooth-selected routes show disabled / disconnected / connected state and the next action.
- Unique source-track IDs are counted during the existing chunk-validation pass; the page shows track count, event count, elapsed / total duration and initial tempo without rescanning flash during rendering.
- STOP and active-pack replacement send All Notes Off and sustain-off recovery and expose a `NOTES OFF SENT` confirmation.
- The page states that arrangement events bypass GLOBAL → CHANNEL's NOTES / CC / PC masks, use USB/BLE only (not TRS), and follow imported event timing while outgoing MIDI Clock remains CHOPPAH master tempo.

## 5. Hub behaviour

The pack page gets a **MIDI arrangement** section:
- Show track count, event count, duration, initial tempo and loop state.
- Owner/collaborator can import a `.mid`, replace it, toggle loop, download the arrangement, or remove it.
- A MIDI-only pack is not allowed: the existing requirement for at least one break remains.
- Every edit saves a new pack version and preserves all unrelated pack chunks (FXCH, SLCE, PATN, loops, shots, fills, themes, grooves and unknown forward-compatible chunks).
- The pack install preview identifies the MIDI arrangement and whether the connected firmware supports it.
- The Hub's Worker uses the same `chpk.js` parser and refuses malformed MIDI chunks before storage.

## 6. Memory, flash and timing

- The arrangement is read in place from flash. RAM use is limited to cursor/state, not the event array.
- The MIDI chunk is included in `packLayout` and `deviceBanks` capacity calculations; it is not allowed to silently displace or overlap breaks, loops, shots or fills.
- BLE MIDI is an event transport, not a bulk file transfer. The Hub installs the file through the existing USB/Web MIDI SysEx pack-install path; playback streams only timestamped MIDI events over BLE.
- MIDI clock in v1 remains the existing CHOPPAH clock. The imported tempo map controls absolute note timing, but does not dynamically retime outgoing MIDI Clock. The Hub must disclose this for files with tempo changes; v2 may add tempo-map-aware clock output.

## 7. Acceptance and regression tests

### Shared parser
- SMF 0 and 1 import, running status, tempo changes, multiple tracks, note on/off, CC, program changes, pitch bend, empty tracks and end-of-track.
- Reject truncated chunks, malformed VLQs, invalid data bytes, SMPTE timing, format 2, duplicate MIDI chunks, unsorted events, invalid track indices, excessive event counts and incorrect chunk lengths.
- Import → pack → parse → export → parse preserves event timing and channel data within 1 ms.

### Firmware
- Host test installs a MIDI pack, starts playback, checks event order/timing and stops playback.
- A 128-bar fixture is played without copying the event array into RAM.
- STOP, pack replacement, bank deletion and song end all issue note recovery.
- USB, BLE and USB+BLE destinations are tested separately.
- Existing MIDI input, clock, controller output, recorder, audio and pack tests remain green.

### Hub
- Owner imports/replaces/removes MIDI and saves a new version.
- Public page shows metadata but does not expose a private pack's file.
- Install to INFO 10 omits MIDI; INFO 11 includes it.
- Existing packs without MIDI remain byte-compatible.

## 8. Implementation order

1. Shared `midi.js`: SMF import/export and canonical MIDI chunk reader/writer; golden fixtures.
2. Firmware `chpk.js`: parse/build MIDI chunk, include it in bank layout and INFO-11 install gating.
3. Firmware C: bank tag, validation, flash-backed scheduler, transport and note recovery.
4. Hub vendor: shared parser in Worker and browser.
5. Hub pack page: import/replace/remove/download, summary and versioned save.
6. Host, browser, install and physical-device acceptance; measure flash image and MIDI timing before release.

## 9. Explicit non-goals for v1

- Internal synthesizer voices or MIDI-to-audio rendering.
- MIDI input recording into this arrangement.
- MIDI 2.0 / UMP.
- SysEx playback, MPE-specific UI or per-device patch libraries.
- USB host mode or TRS MIDI output.
- Independent per-track tempo clocks.
