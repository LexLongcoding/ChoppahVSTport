# CHOPPAH 2.0 — release execution checklist

**Canonical plan:** [RELEASE_2.0.md](RELEASE_2.0.md)  
**Product/UI authority:** [CHOPPAH_DESIGN_SYSTEM.md](CHOPPAH_DESIGN_SYSTEM.md)  
**Implementation evidence:** [STATUS.md](STATUS.md)  
**Physical acceptance:** [HARDWARE_CHECK.md](HARDWARE_CHECK.md)

**State (10 December 2026):** planning only. The current tree is a development snapshot, not a 2.0 release candidate. Physical FM-1 acceptance remains outstanding.

## P0 — scope and software

- [ ] Reconcile every proposed feature against current source, automated tests, manual and Hub compatibility.
- [ ] Remove stale MATHCORE, dedicated FILL and synthesized-drum claims from active docs, manual, site and promo.
- [ ] Freeze the 2.0 feature scope; explicitly defer incomplete optional PRDs.
- [ ] Run the essential firmware build and correctness tests on the exact candidate SHA.
- [ ] Run regression scenarios for slicing/loops, pads, generator/split, patterns/REC/EDIT, layers, six-slot FX, routing and gapless break changes.
- [ ] Verify pack v2 import/export, legacy compatibility, snapshots and firmware/Hub version compatibility.
- [ ] Implement and host-test live pack staging and musical-boundary handover; keep the current pack active until the staged pack passes integrity checks.
- [ ] Add persistent, compact amber header feedback during live loading: actual byte progress, VERIFYING, READY, SWITCHING AT NEXT BEAT/BAR, COMPLETE and actionable failure. Preserve BPM/PLAY/header context; no modal or page change.
- [ ] Preserve the existing stopped-playback installation flow unchanged.
- [ ] Prove flash erase/program operations cannot stall or invalidate active audio; if the hardware cannot guarantee this, use a genuinely independent staging/storage strategy rather than masking the interruption with an internal loop.
- [ ] Verify MIDI clock and supported USB/BLE routes. Test TRS only if included in the release support matrix.
- [ ] Record candidate image, `.data+.bss`, `.ram_text` and sample-pool budgets.

## P0 — physical FM-1 acceptance (mandatory)

Follow [HARDWARE_CHECK.md](HARDWARE_CHECK.md). A host test or emulator run is not a hardware pass.

- [ ] Worst-case audio load below the documented threshold; zero xruns.
- [ ] 60-minute maximum-workload soak; zero xruns and device remains responsive.
- [ ] SAVE, normal stopped pack install, live pack staging/commit and power-cycle flash safety; no clicks, pops, stuck voices or corruption.
- [ ] Live transfer under load: current pack remains playable until verified commit; clock/sequencer continue without reset or drift; failed/cancelled transfers leave the active pack intact.
- [ ] Break changes, including split / loop edge cases, are gap-free by ear.
- [ ] MIDI clock stability and start/stop on every advertised physical connection.
- [ ] Install, restore stock and reinstall on every supported flash variant.
- [ ] Record SHA, device identity, flash variant, JSON readings and evidence in [HARDWARE_CHECK.md](HARDWARE_CHECK.md).

## P1 — release candidate and distribution

- [ ] Freeze candidate SHA and create `v2.0.0-rc.1`.
- [ ] Test installer, emulator, manual and download page against that SHA.
- [ ] Confirm known limitations, rollback and stock-restore instructions.
- [ ] Prepare release notes, demo clips, screenshots and community posts.
- [ ] Publish only claims supported by the candidate and evidence.
- [ ] Tag `v2.0.0`, publish binaries and update the Firmware Hub / catalogue.
- [ ] Update README, manual and changelog in the release commit.

## Excluded from the 2.0 claim unless explicitly re-approved

- MATHCORE scenes, lanes, chains, macros and groove-event workflow — removed.
- Dedicated built-in / pack fills and fill-assisted break switching — removed.
- MIDI arrangements in packs — require firmware and Hub confirmation on the candidate.
- Two-device LINK — require pairing, reconnect, timing and physical two-device tests.
- Chromatic one-shot mode — require implementation-status and device confirmation.
- Anything that exists only in a PRD, roadmap or Hub-only implementation.

A checked box must link to a test result, candidate SHA or physical record. “Merged”, “implemented” and “works in emulator” are not release acceptance.
