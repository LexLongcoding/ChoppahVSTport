# CHOPPAH VST3

CHOPPAH's break engine as a VST3 instrument for Windows, macOS and Linux. The plugin runs the same `app/dsp/` code as
the FM-1 firmware, unchanged, inside a [DPF](https://github.com/DISTRHO/DPF) plugin with a GUI built for a mouse.
It has the break player and its 16 slices, the 11 performance pads, the live generator, the six-slot FX chain, the
per-key loop settings and the per-slice effects.

![The PLAY page](docs/ui_play.png)

The user manual: [CHOPPAH-VST3-Manual.pdf](docs/CHOPPAH-VST3-Manual.pdf).

## What's in it

- **The factory breaks.** The plugin includes every break in `breaks/breaks.txt`: the ten classics, plus the 59
  Cyberworm Amens that fit their listed length. They're prepared by the firmware's own `tools/prep_breaks.py`, so
  they have the same bars, tempos, slice points and loudness as on the FM-1, but stay 44.1 kHz 16-bit PCM instead of
  the firmware's 22.05 kHz ADPCM.
- **Your own WAVs.** Use LOAD WAV in the editor. The file is taken as whole bars (AUTO picks the bar count that puts
  it nearest 125 BPM; you can also force 1, 2 or 4 bars). It's then leveled like the factory breaks and cut into 16
  slices placed on the hits. Integer PCM (8 to 32 bit), 32/64-bit float, and mono or stereo files all work. The
  project stores the file's path, not the audio.
- **Sync to the DAW.** In HOST SYNC mode the loop follows the DAW's transport. It locks to the song position with the
  firmware's own MIDI-clock follower, fed with the DAW's beat position as 24-PPQN ticks. On a quantised break it stays
  within 0.4 ms of the grid over a minute. Loops and jumps in the DAW re-align it at once. KEYS ONLY never runs the
  loop, so only what you play sounds. FREE RUN runs it on its own clock, started and stopped with the PLAY / STOP
  button under the mode buttons (or the space bar while the editor has focus), whatever the DAW is doing.
- **MIDI learn.** Right-click any knob or switch and pick MIDI LEARN, then move a control on your MIDI controller:
  that CC now moves the knob (a CC tag shows which). Right-click again to FORGET the CC or RESET TO DEFAULT. ESC
  cancels a learn. The map is saved with the project. CC 120 and up are channel messages and can't be learned.
- **A standalone app.** Each download has a `Standalone` folder with CHOPPAH as an app of its own (see Installing).
- **Any sample rate.** The engine is fixed at 44.1 kHz (as on the FM-1). At other host rates the plugin converts with
  a 32-tap windowed-sinc resampler and reports the 16-sample delay to the host so it can compensate.
- **Changes while the DAW is stopped.** Many hosts stop calling a plugin's audio while the transport is stopped;
  CHOPPAH then puts the editor's changes (a new break, any knob) into the engine from its loader thread, so they still
  take and show at once.
- **Repeatable renders.** The generator's random choices restart from the same seed every time the transport starts.
  A bounce sounds the same as the playback, and two bounces are bit-identical.

## MIDI

By default (KEY LAYOUT: **FM-1 KEYS**) a MIDI keyboard works like the FM-1's own 27 keys: the **white keys from F3 to
G5 play slices 1–16** and **the black keys between them play the 11 pads** (F#3 ROLL 1/8, G#3 ROLL 1/16, A#3 ROLL
1/32, C#4 REVERSE, D#4 GLITCH, F#4 HALF SPEED, G#4 TAPE STOP, A#4 GATE, C#5 RANDOM, D#5 FILTER, F#5 DUB). OCTAVE on
the PLAY page moves the layout by octaves; the editor's keys show the note each one is on. Hold a white key to loop
its slice; velocity counts unless VELOCITY is off.

Only those 27 keys play: every other note does nothing. Two controllers work too: CC 1 (the mod wheel) moves the
record while TAPE STOP is in SCRATCH mode (unless you've learnt CC 1 to a knob), and CC 120 / 123 release every held
key and pad. Any other CC does whatever MIDI learn gave it.

KEY LAYOUT **CHROMATIC** uses the firmware's own MIDI map instead: C3–D#4 (48–63) slices 1–16, E4–D5 (64–74) the
pads; other notes still do nothing.

All 222 settings are automatable parameters, including BREAK (the factory breaks by name, then USER WAV).

## Installing

Unzip and copy `CHOPPAH.vst3` (the whole folder) to:

- **Windows:** `C:\Program Files\Common Files\VST3\`
- **macOS:** `/Library/Audio/Plug-Ins/VST3/` or `~/Library/Audio/Plug-Ins/VST3/`. The build is ad-hoc signed, not
  notarized, so after downloading it run
  `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CHOPPAH.vst3` once.
- **Linux:** `~/.vst3/`

Keep the folder whole: the breaks are inside it, in `Contents/Resources/breaks`.

### The standalone

The `Standalone` folder in the zip runs CHOPPAH without a DAW. Keep it together:

- **Windows:** `CHOPPAH.exe` with the `breaks` folder next to it. Audio goes out through WASAPI, MIDI comes in from
  any connected keyboard.
- **macOS:** `CHOPPAH.app` (the breaks are inside it). Run `xattr -dr com.apple.quarantine CHOPPAH.app` once after
  downloading. CoreAudio and CoreMIDI.
- **Linux:** `CHOPPAH` with the `breaks` folder next to it. It uses JACK when a JACK server is running, otherwise
  PulseAudio or ALSA, and ALSA MIDI.

It opens in FREE RUN at a MANUAL tempo, stopped: press PLAY (or the space bar). The strip by the page tabs shows
whether MIDI input is on (click it to turn it on) and the audio buffer size (click to step through 64 to 2048
samples: smaller is quicker to respond, larger is safer on a busy computer).

## Building

You need CMake 3.15 or newer, a C/C++ compiler (GCC or Clang) and Python 3 (it prepares the factory breaks at build
time). Clone with the DPF submodule:

```sh
git submodule update --init --recursive plugin/deps/DPF
cmake -S plugin -B build/plugin -DCMAKE_BUILD_TYPE=Release
cmake --build build/plugin -j
# -> build/plugin/bin/CHOPPAH.vst3
```

- **Linux** also needs `libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev libdbus-1-dev`.
- **macOS**: use Xcode's command line tools. Add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` for a universal binary.
- **Windows** is built with MinGW-w64, because the engine uses GCC/Clang attributes, so MSVC is refused. It's easiest
  to cross-compile from Linux, exactly as CI does:
  `cmake -S plugin -B build/win64 -DCMAKE_TOOLCHAIN_FILE=$PWD/plugin/cmake/mingw-w64-x86_64.cmake`. MSYS2's MinGW
  works natively too. The result links everything statically and needs no extra DLLs.

`.github/workflows/plugin.yml` builds all three on every change to `plugin/`, `app/dsp/` or `breaks/`. It checks
each build with Steinberg's VST3 validator on its own OS (`plugin/tools/build_validator.sh`). Pushing to the `release` branch publishes the three zips as the release `plugin-v<plugin/VERSION>`; a
`plugin-vX.Y.Z` tag does the same.

## How it works

- `src/engine/`: the engine keeps its state in file-scope variables (one FM-1, one engine). So the build compiles
  `app/dsp` **16 times**, each copy's exported names suffixed `_cN` (`chp_rename.h`, generated by
  `tools/gen_rename.sh`). Each plugin instance takes its own copy through a table of function pointers. That means up
  to 16 CHOPPAH instances per DAW process; a 17th shows a message and stays silent. A name missing from
  `chp_rename.h` fails the link with duplicate symbols, so it can't slip through. Rerun `tools/gen_rename.sh` after
  adding a public function to `app/dsp`.
- `src/ChoppahPlugin.cpp`: the DSP. It does what `app.c` does with the engine (its defaults, how it maps settings to
  the engine's words, the DUB delay's two instances, ROUTE's defaults, the render order), minus the parts the plugin
  doesn't have. Breaks load on a background thread and swap in at the next step. A break that's been let go is freed
  two renders after the engine stopped reading it.
- `src/Breaks.cpp`: the factory library and the user-WAV path (a C++ port of `prep_breaks.py`'s leveling and slicing).
- `src/ChoppahUI.cpp`: the editor (NanoVG, resizable, CHOPPAH's colours from `app/site/site.css`).

## What isn't in the plugin (yet)

These are the parts of the firmware that live outside `app/dsp`'s break engine, or that need the FM-1:

- The recorder, patterns, EDIT and SEQ. A DAW's MIDI tracks do this job; record the notes above.
- Packs and the layer: the pack's loops and one-shots, KMAP, and the ARP page's effect pads.
- The split (two breaks in one loop), the metronome, clock out, and Bluetooth MIDI / LINK.
- The FX slots' MORE and MOD pages, and MB COMP's per-band detail. Each effect runs with the firmware's defaults
  for those pages.

## Licences

The plugin is MPL-2.0 like the rest of CHOPPAH. DPF is ISC-licensed. The factory breaks come from `breaks/`; its
`README.md`, copied into the bundle as `BREAKS-README.md`, says where they're from. The Cyberworm loops are royalty
free. The classics are commercial recordings whose rights belong to their labels and artists.
