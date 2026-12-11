# CHOPPAH — Chromatic one-shot instruments

**Shared product and interaction authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This feature spec is subordinate to its global control and visual rules.

**Feature PRD · 4 Dec 2026 · Coordinated with choppah-hub**

## Purpose

Let a pack's one-shot sample become a small playable, pitched instrument. This remains sample playback: no oscillator, synth voice, or new sample asset type. The feature is opt-in per shot and must not change the behaviour of existing packs.

## User experience

- Each shot has a CHROMATIC on/off setting in the Hub pack editor. On the FM-1, a mapped chromatic shot is selected with its black key; a short tap triggers it and holding the black key opens its knob view.
- OFF preserves the current black-key shot trigger and the white-key slice keyboard.
- ON makes the white keys a chromatic keyboard for that selected/mapped shot. The sample's configured root note is the reference pitch; adjacent white keys advance by semitones. The key-to-note mapping must be deterministic and shown on-screen.
- The black key remains the shot's selection/configuration gesture. A hold of at least 350 ms opens the shot's knob view without firing it.
- The keyboard override is contextual and temporary: leaving the shot, disabling CHROMATIC, changing pack, or losing the selected shot restores normal slice behaviour immediately.
- Do not steal or silently remap the white keys on packs/shots that have not opted in.

## Sound and controls

- Reuse the existing streamed ADPCM shot voice and resampler. Pitch is a semitone ratio applied to the voice's playback increment; do not decode the entire shot into RAM.
- Add a small per-voice envelope with attack, decay, sustain and release. Defaults should be fast/short and musical; release must be click-free (minimum 5 ms ramp). Note-off releases the voice; a new note-on retriggers from the sample start.
- Knobs while the chromatic shot's black key is held:
  - K1 Attack
  - K2 Decay
  - K3 Sustain
  - K4 Release
- Root note and keyboard octave/range are pack-level shot settings with safe defaults. Keep existing one-shot pitch as the base transpose.
- Existing ONE / GATE / LOOP modes, CUT/OVER, choke, quantise and voice limits remain unchanged outside chromatic mode. Chromatic notes use gate semantics so note-off releases the envelope.

## Pack format and compatibility

- Keep the existing 32-byte SHOT records unchanged. Add an optional SHEX chunk with a u32 shot count followed by one 8-byte record per shot: flags (bit 0 CHROMATIC), MIDI root, Attack, Decay, Sustain, Release, and two reserved bytes.
- ADSR fields are bounded 0..127; firmware maps Attack/Decay to 1..2001 ms and Release to 5..3005 ms using a squared curve. Sustain is 0..127 mapped to 0..100%.
- Omit SHEX when every shot has default settings. A missing SHEX chunk means CHROMATIC off, root 60, Attack 0, Decay 24, Sustain 96, Release 24.
- Older firmware ignores the optional chunk and continues playing the existing SHOT records as before. Hub and firmware share the same chunk tag, field order, ranges and defaults.

## Acceptance

1. A legacy pack with no extension plays exactly as before; no white-key remapping occurs.
2. CHROMATIC off: black-key one-shot trigger and white-key slice behaviour are unchanged.
3. CHROMATIC on: white keys play the same shot at distinct semitone pitches; no adjacent-key note collision.
4. Key release applies the release envelope; repeated notes retrigger cleanly; no click at note-off.
5. ADSR knob edits are audible; Hub pack export/import preserves the pack-level root and envelope settings. On-device knob edits are currently session settings and do not rewrite the source pack.
6. Changing pack, shot selection, or mode restores the normal key map without stuck notes.
7. CUT/OVER, choke, quantise, voice stealing and split playback remain correct.
8. Host tests cover pitch ratios, envelope stages, note-on/off, malformed/reserved values, old-pack compatibility and split-mode cleanup. Hardware validation checks CPU headroom and audio artefacts.

## Scope boundary

This PRD is the firmware contract. The companion hub PR must add the pack editor and serialization parity. Do not ship one side with a format the other side cannot read.
