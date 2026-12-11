# CHOPPAH — the hardware check

**Current product/UI authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This document tracks implementation evidence or release acceptance; it does not define alternate product behaviour.

The release's acceptance on a real FM-1 (issues #7, #9, #10). Everything that can be held by a test is: the engine
tests, the host scenarios, the node tests, the hub's tests, all in CI (see [STATUS.md](STATUS.md)). What is left needs
the device: its audio load and xruns under the worst load, a soak, the sound of a flash write while things play, and
the install on each flash. This page is how to run it and where the results go. Nothing here is HW in STATUS.md until
a record of it is attached to the issue and listed below.

## What you need

- An FM-1 on USB, with the build to accept: the newest on **choppah.app/beta** (its page names the SHA), or a release.
  Write down the SHA; the record needs it.
- Chrome or Edge on a computer.
- A pack with breaks, at least two loops and a few one-shots, and a key map that puts a loop, a one-shot and a fill on
  black keys (any pack made in the builder since 30 Nov 2026 has one; or set it with the MCP's `pack_keys`).
- For the clock check: a DAW sending MIDI clock. For #6: a CC controller (or the DAW sending CC).

## 1. The load and the soak (#9, LY-053, PO-002): the check page

`app/site/check.html` reads the device's own figures over USB while it runs a representative worst-case sample-performance workload: the break, the maximum supported loop and one-shot voices, performance pads, sequencing and a populated FX chain. Since 1.9 the STATUS SysEx carries the audio's load (`plat_cpu_pct`, % of the render's 5.8 ms budget), its highest since the last read, and the xruns since boot. Open it from the site (`/check/`, once the site is rebuilt) or straight from the repository:

```
cd app/site && python3 -m http.server 8000      # then http://localhost:8000/check.html
```

1. **Connect.** It names the firmware and shows the load now. Fill in which unit and which flash it has.
2. On the FM-1: load a representative pack, go to ARP, latch the maximum supported loops and one-shots, and enable a representative set of effect pads.
3. **Run the stress**: baseline stopped, then play the break while triggering slices, rolls, randomisation, loops, one-shots and the populated six-slot FX chain. Exercise the sequencer and MIDI clock while load is sampled four times a second. **Pass: every step under 85 %, no xruns.**
4. **Run the soak**: 60 minutes of continuous playback with the maximum supported sample voices and a representative active FX chain. Pass: under 85 %, no xruns, FM-1 remains responsive.
5. While it runs, use the physical controls and change pages/tabs; verify audio continues without glitches. Note anything.

What the figures mean: the load is the share of each 256-sample block (5.8 ms) the render took; 85 % leaves the main
loop and the USB their time. An xrun is a block that wasn't ready in time (a click). The host bench
(`tests/engine/bench.c`) gives the relative costs; only the device gives the absolute one.

## 2. Live pack loading (2.0 P0 acceptance)

This section applies only after the live-loading implementation is present in the candidate build. The normal stopped-playback install path remains the fallback and must retain its current behaviour.

1. Start a representative performance with the maximum supported sample voices and a populated FX chain. Keep BPM and PLAY visible.
2. Start receiving a replacement pack. Confirm the header shows the pack name and actual byte progress; it must not show fabricated progress or open a blocking modal.
3. Continue triggering slices, loops, one-shots, pads and sequencer events throughout receive, flash work and verification.
4. Confirm the header advances through VERIFYING, READY and the selected NEXT BEAT / NEXT BAR handover states. Confirm the old pack remains active until the replacement passes integrity checks.
5. At commit, listen for clicks, gaps, stuck voices or timing changes. Confirm BPM, MIDI clock and sequencer phase remain continuous.
6. Repeat with an intentionally invalid/corrupt transfer and with a cancelled transfer. The current pack must remain playable and unchanged; the header must report failure/cancellation clearly.
7. Repeat at maximum representative CPU/voice/FX load and during the 60-minute soak. A result that only works with a quiet or idle renderer is not a pass.

**Pass:** zero audible interruption or timing reset, no active-bank corruption, truthful progress/status, and successful rollback to the untouched active pack on failure. If flash erase/program stalls the renderer on the physical FM-1, live loading fails acceptance; an internal loop alone is not an acceptable workaround.

## 3. What only ears and eyes can check

The check page lists these with a box each; tick what passed, say what didn't in its notes.

| Issue | Check | Pass |
| --- | --- | --- |
| #10 LY-054 | SAVE while L1 and a one-shot sound | No click or pop; the loop comes back after the write |
| #10 LY-054 | Install a pack (stop first) while a loop sounded, then play | No click, no stuck voice |
| #10 | Ten SAVEs and two pack installs, then a power cycle | Every break, loop and one-shot plays right; settings as saved |
| #10 | A flash write when the render can't go quiet (the 30 ms timeout) | No erase or write happens (STOP FIRST / the write refused), nothing corrupted |
| 1.9 | ARP's keys | White keys the slices; each black key what the map says; the screen shows the map |
| #8 | A groove scene with ghosts and accents | Ghosts softer, accents louder; a ghost never cuts the main hit beside it |
| #6 | A CC controller | CC 40 / 41 the break / pattern, CC 44 PLAY, CC 50–60 the black keys |
| #7 | MIDI clock from a DAW for 10 minutes | No drift; polymeter lanes stay in phase (MM-LE-004) |
| #7 | The installer: install, restore stock, install again (each flash variant) | Boots each time |
| LY-030 | The screen reader on ARP | Says the keys' names (L1 BASS LATCHED, S3 …) |

## 4. The build's own numbers (#9, LY-055)

These come from CI's build line, not the device; write the ones for the SHA you tested into the record:

```
gh run view <run id> -R profikid/fm1-break-choppah --log | grep "ok    image"
```

At `1104825` (30 Nov 2026): image 538,340 of 581,564 B, `.data+.bss` 97,148 of 98,304 B, `.ram_text` 17,284 of
32,768 B, pool 312,872 of 344,064 B.

## 5. The record

**Download the record** on the check page: one JSON with the firmware, the unit, the flash, every reading and the
checklist. Attach it to the issue it answers (#9 the load, #10 the flash writes, #7 everything for the release) with
the SHA, and add a line here. Then the rows it covers in [STATUS.md](STATUS.md) become **HW**.

| Date | Firmware SHA | Unit / flash | What | Result | Record |
| --- | --- | --- | --- | --- | --- |
| | | | | | |
