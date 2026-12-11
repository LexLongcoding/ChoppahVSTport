# Live pack loading — CHOPPAH 2.0 feature contract

**Priority:** P0 release candidate  
**Status:** planned; not implemented or hardware-validated  
**Release:** CHOPPAH 2.0  
**Product rule:** a performer must be able to prepare the next pack without stopping the current set.

## Goal

Receive and prepare a replacement pack while CHOPPAH continues playing the currently loaded pack. Once the new pack is complete and verified, switch to it at a predictable musical boundary. Never sacrifice the active performance to make room for an upload.

## User experience

### While playing

- Start a live transfer without navigating away from the performance page.
- Keep the existing header, BPM and PLAY status visible.
- Show a compact persistent progress/status indicator in the header, using the CHOPPAH amber accent.
- Progress must reflect actual bytes received; do not animate or estimate progress to imply work is happening.
- Show the pack identity where available and these states:
  - `LOADING PACK <name> · <percent>%`
  - `VERIFYING PACK <name>`
  - `PACK <name> READY`
  - `SWITCHING AT NEXT BEAT` or `SWITCHING AT NEXT BAR`
  - `SWITCHING PACK`
  - completion / active pack name
  - `LOAD FAILED` with a concise reason; cancellation is also explicit
- No modal, forced page change, header takeover, flashing or distracting animation.
- Let the performer choose immediate/next beat/next bar handover where the implementation can guarantee safe musical timing. Default to next bar.
- The active pack remains in use until the replacement is fully received, validated and committed.

### While stopped

Keep the existing pack installation behaviour and UI unchanged. Live-loading feedback is only shown for an active in-performance transfer.

## Architecture constraints

Separate three concerns:
1. **Active performance source:** immutable for the duration of the current performance until a verified handover.
2. **Staging destination:** receives the incoming pack without destroying or invalidating the active source.
3. **Commit/handover:** validates the complete staged pack and changes the active source at the selected boundary.

Do not assume that an internal loop solves flash contention. Flash erase/program may stall reads or execution. Prove the actual FM-1 flash behaviour and renderer safety. If the current flash layout cannot stage independently, investigate RAM-resident critical code/buffers or a genuinely independent storage strategy. Do not claim seamless operation until measured on physical hardware.

No blocking work, heap allocation, unsafe flash operation or long critical section may run in the audio callback/render path.

## Failure and recovery

- CRC/integrity validation is required before commit.
- Failed, corrupt or cancelled transfers leave the active pack unchanged and playable.
- The transfer can be cancelled without damaging the active pack.
- A failed commit reports a useful reason and returns to the current pack without a reset.
- Power loss during staging must not make the previously committed active pack unusable.

## Acceptance criteria

- [ ] Transfer and installation complete while playback continues with zero audible interruption.
- [ ] BPM, MIDI clock, sequencer and performance controls continue without reset, drift or dropped phase.
- [ ] Active pack remains playable and unchanged until the replacement is fully received and verified.
- [ ] Progress reflects actual received bytes; all header states are accurate and readable.
- [ ] Header feedback never hides BPM/PLAY or blocks performance controls.
- [ ] Beat/bar handover occurs at the selected boundary without clicks, gaps or stuck voices.
- [ ] Corrupt, failed and cancelled transfers leave the active pack intact.
- [ ] Stopped-playback installation remains behaviourally unchanged.
- [ ] Stress test passes with maximum representative sample voices and populated FX chain.
- [ ] Physical FM-1 test passes on each supported flash variant; host tests alone are insufficient.

## Required test coverage

- Transfer state-machine tests, including zero bytes, partial transfer, completion, verification failure, cancellation and commit failure.
- Integrity/CRC and active-bank-preservation tests.
- Musical-boundary handover tests for beat and bar, including clock stop/start and tempo changes.
- Header rendering/state tests for every status and narrow display constraints.
- Host audio continuity/stress scenarios where meaningful.
- Physical FM-1 listening and clock/soak tests recorded in `docs/HARDWARE_CHECK.md`.

## Out of scope

- Changing the normal stopped-playback pack installer.
- Multiple simultaneously selectable active packs or a general-purpose file manager.
- Hiding flash limitations behind an internal-loop workaround.
- Claiming the feature as shipped before firmware, tests and physical-device acceptance are complete.
