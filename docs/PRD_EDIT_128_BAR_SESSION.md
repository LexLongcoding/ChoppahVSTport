# CHOPPAH EDIT — 128-bar session timeline

**Status:** Implementation in progress; Draft PR  
**Scope:** Firmware only, one implementation PR  
**Target:** `profikid/fm1-break-choppah`  
**Related authority:** `docs/PRD_TAKE_EDITOR.md`, especially the SESSION → PATTERN → BAR → EVENT model.

## Goal

Expand EDIT from its current compact 16-pattern overview into a navigable **128-bar session timeline** while retaining the existing FM-1 session editor, recorder, pattern routing and controls.

The intended capacity is **16 fixed pattern slots × 8 timeline bars = 128 session bars**. Each pattern still plays its configured 1, 2, 4 or 8 bars; the unused remainder of its eight-bar slot is blank, and an empty slot still reserves its eight-bar coordinate range. This fixed mapping prevents later patterns from sliding when a pattern is shorter or empty. It is not 128 bars per pattern.

## Product behaviour

- SESSION represents one continuous 128-bar address space, with pattern boundaries visible and events positioned at their actual bar within each pattern.
- Every pattern slot reserves eight session bars. A 1/2/4-bar pattern plays only that many bars; its remaining slot area is visibly empty. Empty pattern slots remain empty but keep their reserved position.
- Preserve ORDER, LINKS and custom CHAIN routing. Linear slot order is an editing coordinate only; it must not rewrite playback routing.
- The default SESSION view is the full 128-bar overview. ALGORITHM zooms through 64, 32 and 16 bars; the 16-bar level is eight page-aligned windows. Zooming further opens the selected pattern's existing editor.
- SELECT walks absolute session bars at overview zoom; REC remains immediately before bar 1. White keys retain their pattern-selection job and select the start of that pattern's eight-bar slot.
- Show the current page, selected pattern, session bar, local bar and moving playhead within the 240×240 display.
- SELECT navigates the selected pattern/bar at overview zoom. EDIT zooms into the selected pattern, then BAR and EVENT as today. SEL + EDIT zooms out.
- ALGORITHM zoom remains available for timeline detail; it must not become an alternate pattern selector.
- Playback, queued launches, pattern loops, custom chains, recording, overdub and punch retain their existing semantics and remain synchronized across pattern boundaries.
- No audio-rendering work is allowed in the display/navigation path.

## Architecture constraints

1. Reuse the recorder's existing event model and pattern table. Do not introduce a second session store or duplicate event buffers.
2. Keep the current per-pattern maximum at 8 bars and the existing 16-slot model. No recorder event or PAT2 storage expansion is needed for the timeline.
3. Audit tick arithmetic and bounds. Each pattern's timestamps remain 16-bit and are still capped at 8 bars (8 × 16 × 120 ticks = 15,360); session coordinates use a separate 0–127 bar index and 32-bit display math.
4. Keep old PAT2 recordings byte-compatible. The removed built-in break changes bank indices, so migrate the reserved settings marker, saved break selections and recorded RC_SET8/RC_SET32 break moves. Legacy THE WORM selections resolve to THINK; later built-in indices move down one.
5. The 128-bar view must not imply that every pattern is 8 bars. Respect each pattern's actual configured length.
6. Keep the feature firmware-only. Do not change Hub session editing, pack formats, MCP tools or the SEQ page as part of this PR.
7. Do not change the existing physical control assignments except where a necessary navigation affordance is documented and tested.

## Implementation work

- [x] Audit current EDIT overview, zoom levels, selected-pattern tracking and playback-follow behaviour.
- [x] Define fixed eight-bar pattern-slot coordinates, including blank remainder and empty slots.
- [x] Implement the 128-bar overview and page-aligned 16-bar zoom without allocating a 128-bar event buffer.
- [x] Render pattern boundaries, bar guides, event activity, selection and playhead across the session.
- [x] Make SELECT / EDIT / SEL+EDIT navigation predictable at session, pattern, bar and event levels.
- [x] Preserve follow-playhead behaviour; manual navigation holds the viewport.
- [ ] Ensure queued pattern launch, ORDER / LINKS / CHAIN, pattern loop and loop exit remain unchanged.
- [ ] Verify REC NEW, MERGE, REPLACE, overdub, punch, SAVE/restore and undo/redo across the last bar of one pattern and first bar of the next.
- [ ] Update the canonical editor PRD, firmware manual and status evidence after implementation.
- [ ] Add host scenarios and focused engine/editor tests; run the normal essential firmware build and correctness checks.

## Acceptance criteria

### Capacity and coordinate mapping

- [x] The timeline exposes 16 fixed eight-bar pattern slots, yielding exactly 128 session bars; per-pattern playback length remains 1/2/4/8 bars.
- [ ] A full session is navigable from bar 1 through bar 128 with no inaccessible final bar and no off-by-one errors.
- [x] Pattern lengths of 1, 2, 4 and 8 bars retain their local positions; the unused slot remainder stays blank.
- [x] Empty pattern slots remain visibly empty and reserve their eight-bar coordinates; later slots never shift.
- [ ] The selected bar always resolves to the correct pattern slot and local bar.

### UI and navigation

- [ ] The overview can show the complete session and each 16-bar viewport.
- [x] All eight 16-bar windows are reachable; SELECT navigation preserves the selected session bar.
- [ ] The selected pattern, local bar, session bar, viewport and playhead are distinguishable on the 240×240 display.
- [ ] SELECT, EDIT, SEL + EDIT and ALGORITHM behave consistently at every zoom level.
- [ ] Manual navigation does not get overridden by automatic playhead following until follow is intentionally resumed.
- [ ] The display remains responsive; no large per-frame scans or dynamic allocations are introduced.

### Transport and data integrity

- [ ] Playback crosses every pattern boundary without a gap, duplicate event, skipped event or timing drift.
- [ ] ORDER, LINKS and custom CHAIN play exactly as before; editing coordinates do not change playback order.
- [ ] Queued launches and pattern loops still trigger on their configured quantisation boundaries.
- [ ] Recording, overdub, punch and held-event note-off pairing work across pattern boundaries.
- [ ] SAVE, reboot and restore preserve all 128 bars and their events.
- [ ] Existing PAT2 recordings load unchanged; legacy break selections and recorded break-change moves migrate without changing the PAT2/XDATA0 layout.
- [ ] No timestamp overflow, truncation or invalid array access occurs at the final bar.

### Verification

- [ ] Add deterministic host tests for 1/2/4/8-bar patterns, 16 patterns, all 128 session bars, empty slots, viewport edges and boundary transitions.
- [x] Add EDIT UI scenarios for bar 1, bar 9, bar 128, all eight 16-bar page boundaries and REC navigation. Playback-follow hardware/host regression remains to be verified.
- [ ] Add regression scenarios for ORDER, LINKS, CHAIN, queued launch, loop, REC, overdub and punch.
- [ ] Run the focused EDIT scenarios, recorder tests, persistence tests and essential firmware build.
- [ ] Record test commands and actual results in `docs/STATUS.md`; do not mark acceptance items complete without evidence.

## Space recovery

THE WORM was removed from the built-in firmware bank to free image flash for this work. Its source WAV remains in `breaks/classics/` and its catalogue entry remains available for packs. Old saved selections and recorded break-change events are migrated; old THE WORM selections now resolve to THINK.

The recorder's existing 1,916 event-slot limit is unchanged. The 128-bar timeline is a session-coordinate/view expansion, not a promise that 128 bars of maximum-density events fit in the existing recorder store; the established RECORDING FULL behavior remains.

## Explicit non-goals

- 128 bars per pattern.
- More than 16 pattern slots.
- A new sequencer engine or a replacement for the recorder.
- Reworking the SEQ page.
- Hub/browser editor changes or pack-format changes.
- New MIDI features.
- New effects, generators or audio DSP changes.

## Completion rule

Keep this pull request in **Draft** while any implementation or acceptance item remains incomplete. Mark it ready for review only after the code, tests, documentation and evidence are complete. Do not merge as part of this work.
