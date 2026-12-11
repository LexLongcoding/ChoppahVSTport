# CHOPPAH compatibility and execution targets

**Last checked:** 2026-12-12  
**Canonical firmware:** [CHOPPAH source](https://github.com/profikid/fm1-break-choppah)  
**Firmware package:** .fwsc (the same update package used for the physical FM-1)

This register answers two different questions: can the CHOPPAH firmware binary run there, and can CHOPPAH be used there as a native app/plugin? A platform being able to open the emulator webpage does not automatically mean it can install firmware onto a physical FM-1, use external MIDI, or load a DAW plugin.

## Summary matrix

| Target | Platform / host | Runtime or route | CHOPPAH status | Important limits |
|---|---|---|---|---|
| Physical hardware | M-VAVE FM-1 | Flash the .fwsc package over USB | **Primary supported target** | Actual hardware remains the release acceptance target. Test every release on real devices, including both hardware revisions where relevant. |
| Browser emulator | Desktop Chrome / Edge / Firefox | [fm1-emu](https://joakimeriksson.github.io/fm1-emu/) WebAssembly emulator | **CHOPPAH 1.6 explicitly listed** | Current 2.0 build is not yet confirmed. Custom .fwsc can be opened manually. Browser MIDI support is available in these browsers. |
| Browser emulator | Android phone / tablet | Chrome or another supported browser opening [fm1-emu](https://joakimeriksson.github.io/fm1-emu/) | **Expected browser route; verify CHOPPAH 1.6 on device** | Touch panel is supported; performance depends on phone CPU. Web MIDI availability depends on browser/device. This is not the native Harbor app. |
| Browser emulator | iPhone / iPad | Safari or another iOS browser opening [fm1-emu](https://joakimeriksson.github.io/fm1-emu/) | **Expected touch/browser route; verify CHOPPAH 1.6 on device** | Touch controls work in the emulator page, but iOS Safari has no Web MIDI support; do not promise external MIDI keyboard input through the browser. Use landscape for more screen space. |
| Android native app | Android phone / tablet | [Harbor — FM-1 Synth Emulator](https://play.google.com/store/apps/details?id=app.harborsynth) | **Not yet confirmed for CHOPPAH** | Harbor runs FM-1 firmware in an Android app and supports a catalogue of community firmwares. Confirm CHOPPAH appears in its in-app catalogue or can be imported before claiming compatibility. |
| iOS native app | iPhone / iPad | [RemoteFM1](https://apps.apple.com/app/remotefm1/id6827935496) | **Not directly compatible with the current .fwsc build** | RemoteFM1 runs its own .rfm1 firmware format/runtime. CHOPPAH needs a dedicated port/build and listing metadata; simply importing the FM-1 .fwsc is not supported. |
| iPad DAW plugin | GarageBand, Logic Pro, AUM, Koala Sampler and other AUv3 hosts | RemoteFM1 AUv3 | **Not directly compatible with current CHOPPAH** | Same .rfm1 requirement as the iOS app. This is a separate porting opportunity, not automatic .fwsc compatibility. |
| macOS DAW plugin | Logic Pro, GarageBand, MainStage and AU hosts | [fm1-emu AU](https://github.com/joakimeriksson/fm1-emu) | **CHOPPAH 1.6 listed in emulator catalogue; test package in plugin** | AU plugin is available for Apple silicon Macs. The plugin loads firmware packages; current 2.0 and sample/pack persistence need validation. |
| macOS DAW plugin | Ableton Live, Cubase, FL Studio, Reaper, Bitwig, Studio One and other VST3 hosts | fm1-emu VST3 | **CHOPPAH 1.6 listed in emulator catalogue; test package in plugin** | Apple silicon build available. Test CHOPPAH's audio, pack loading, save state and CPU use. |
| macOS DAW plugin | Bitwig, Reaper, FL Studio, Studio One and CLAP hosts | fm1-emu CLAP | **CHOPPAH 1.6 listed in emulator catalogue; test package in plugin** | Apple silicon build available. |
| Windows DAW plugin | VST3 hosts | fm1-emu VST3 | **CHOPPAH 1.6 listed in emulator catalogue; test package in plugin** | Windows x86-64 build available. |
| Windows DAW plugin | CLAP hosts | fm1-emu CLAP | **CHOPPAH 1.6 listed in emulator catalogue; test package in plugin** | Windows x86-64 build available. |
| Desktop standalone | macOS Apple silicon | fm1-live | **CHOPPAH 1.6 listed in emulator catalogue; test package manually** | Runs firmware in a desktop window with audio and MIDI input. |
| Desktop standalone | Windows x86-64 | fm1-live | **CHOPPAH 1.6 listed in emulator catalogue; test package manually** | Runs firmware in a desktop window with audio and MIDI input. |
| Desktop standalone | Linux x86-64 / ARM64 | fm1-live | **CHOPPAH 1.6 listed in emulator catalogue; test package manually** | Native standalone builds are published; Linux DAW plugin binaries are not currently listed in the published downloads. |

## Key emulator/runtime projects

### 1. fm1-emu — best immediate route for CHOPPAH

- Project: https://github.com/joakimeriksson/fm1-emu
- Browser: https://joakimeriksson.github.io/fm1-emu/
- Firmware catalogue: https://github.com/joakimeriksson/fm1-emu/blob/master/docs/FIRMWARES.md
- Releases: https://github.com/joakimeriksson/fm1-emu/releases
- Developer documentation: https://joakimeriksson.github.io/fm1-emu/dev/

This emulates the FM-1 CPU, chip peripherals, display, keys, knobs, flash and audio. It runs .fwsc firmware packages unchanged. The catalogue explicitly includes **CHOPPAH 1.6**. Its newer release supports browser, desktop standalone and DAW plugin front ends.

**Important:** this proves the listed 1.6 package is in the emulator's firmware catalogue, not that every feature of the in-development 2.0 firmware works. The current 2.0 build must be loaded and tested. In particular, verify sample assets, user pack import/load, flash persistence, audio routing, timing and performance.

### 2. Harbor — Android-native emulator

- Google Play: https://play.google.com/store/apps/details?id=app.harborsynth

Harbor is a native Android FM-1 emulator that runs the device's firmware on Android and offers a community firmware catalogue. CHOPPAH is not confirmed in Harbor's visible listing from this check. Confirm it appears in the in-app catalogue or can be imported before advertising it as a CHOPPAH destination.

### 3. RemoteFM1 — iOS and AUv3, but a different firmware format

- App Store: https://apps.apple.com/app/remotefm1/id6827935496
- Project: https://github.com/Quixotic7/RemoteFM1

RemoteFM1 runs supported FM-1-inspired firmware cores on iPhone/iPad and as an AUv3 instrument. It can also use a real FM-1 as a control surface. Its .rfm1 format is not the FM-1's .fwsc package format. CHOPPAH would need an intentional port to RemoteFM1's runtime and UI/audio APIs. It is not a drop-in way to run the current CHOPPAH binary.

### 4. FM-1 Mobile — mobile web app, not a general firmware emulator

- Project: https://github.com/hb3p8/fm1-mobile-emu
- App: https://hb3p8.github.io/fm1-mobile-emu/

This is a mobile-first PWA with offline support and a touch panel. It compiles selected firmware source code to WebAssembly against its own simulated hardware layer. It does **not** load arbitrary .fwsc packages and does not run M-VAVE stock firmware. CHOPPAH is not in its listed firmware set; adding it would require a source-level port/integration, not uploading the binary.

## What this means for VST / AU

The fm1-emu plugin is the strongest near-term desktop opportunity: it wraps the emulated FM-1 in a DAW instrument plugin. A DAW can send MIDI to the emulated firmware, and the plugin returns audio. The firmware's panel is operated in the plugin UI.

Formats and currently published targets:

| Format | Published OS | Typical hosts |
|---|---|---|
| AU | macOS Apple silicon | Logic Pro, GarageBand, MainStage |
| VST3 | macOS Apple silicon, Windows x86-64 | Ableton Live, Cubase, FL Studio, Reaper, Bitwig, Studio One |
| CLAP | macOS Apple silicon, Windows x86-64 | Bitwig, Reaper, FL Studio, Studio One |
| Standalone | macOS Apple silicon, Windows x86-64, Linux x86-64 and ARM64 | fm1-live desktop app |

The plugin is an emulator host, not a CHOPPAH-specific VST. It can load supported .fwsc firmware. It should not be marketed as a native CHOPPAH plugin until a CHOPPAH-specific build or integration exists.

## CHOPPAH validation checklist

Before marking a platform **Verified**, test the same tagged CHOPPAH build and record the exact version, runtime version, OS/device and results:

- [ ] Firmware boots and renders the expected CHOPPAH UI.
- [ ] Audio starts, remains stable and is not silent or distorted.
- [ ] Built-in breaks and all embedded sample assets are present.
- [ ] Custom pack import works, if the platform supports the required file picker/storage path.
- [ ] Pack load/swap works during playback, including the 2.0 background-loading workflow.
- [ ] Saved state / flash survives close, reload and restart.
- [ ] MIDI note, clock and controller input work where supported.
- [ ] DAW tempo sync and plugin latency compensation behave correctly.
- [ ] CPU load is acceptable at the emulator's selected clock.
- [ ] No device-specific assumptions break the panel or audio engine.

Status vocabulary:
- **Verified:** tested with a named CHOPPAH version on the named platform.
- **Listed:** the emulator's catalogue includes a CHOPPAH package, but no current end-to-end test is recorded.
- **Package-loadable:** the runtime accepts .fwsc, but CHOPPAH itself has not been tested there.
- **Port required:** different runtime/firmware format; source integration needed.
- **Not supported:** the platform/runtime cannot run this firmware path.

## Follow-up priorities

1. Test CHOPPAH 1.6 in fm1-emu browser, desktop and plugin builds; record exact results.
2. Load a current CHOPPAH 2.0 development .fwsc into fm1-emu and test the complete sample/pack workflow.
3. Ask Harbor's maintainer whether CHOPPAH is in its current Android catalogue and whether custom packages can be added.
4. Evaluate RemoteFM1 as a separate port target only if its .rfm1 runtime can support CHOPPAH's sample engine, effects, pack storage and performance requirements.
5. Do not spend time integrating with FM-1 Mobile unless a source-level port is desired; it cannot simply load the current firmware package.
