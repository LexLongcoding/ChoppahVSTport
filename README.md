# CHOPPAH VST3 — the CHOPPAH breakbeat instrument as a plugin

This repository is a port of [CHOPPAH](https://github.com/profikid/fm1-break-choppah), the breakbeat firmware for
the M-VAVE FM-1, to a **VST3 instrument for Windows, macOS and Linux**. The plugin is in [`plugin/`](plugin/README.md)
and runs CHOPPAH's own engine (`app/dsp/`, unchanged). Downloads are on the
[releases page](https://github.com/LexLongcoding/ChoppahVSTport/releases); the manual is
[`CHOPPAH-VST3-Manual.pdf`](plugin/docs/CHOPPAH-VST3-Manual.pdf).

The rest of this README is the upstream firmware project's, kept as it was.

---

# CHOPPAH — the breakbeat instrument for the M-VAVE FM-1

![CHOPPAH](docs/img/choppah-banner.png)

CHOPPAH turns the M-VAVE FM-1 into a hands-on, sample-first breakbeat performance instrument. Chop and loop slices, rearrange breaks live, layer sample loops and one-shots, build patterns, record performances, and shape the sound with a deep effects chain and flexible source routing.

**The sample is the instrument.** CHOPPAH is built around recorded audio and live sample manipulation—not a synthesizer or a general-purpose groovebox.

## CHOPPAH 2.0 and beyond

CHOPPAH began as an Amen break chopper. Version 2.0 is a major evolution of that idea: a more complete performance instrument for turning breaks and samples into live, evolving music.

The 2.0 direction brings together:

- **Deeper break performance** — detailed slice loops, live rearrangement, performance pads and split-break workflows.
- **Layered samples** — perform loops and one-shots alongside the main break.
- **Patterns and performances** — build patterns, record takes and shape them in the EDIT session workflow.
- **Sound shaping** — a six-slot master effects chain, per-slice and pad effects, mixing and source routing.
- **Packs and connectivity** — portable sound setups, snapshots, USB and Bluetooth MIDI workflows.

The project will keep evolving beyond 2.0, but its identity stays the same: break-first, sample-only, playable on the FM-1, and designed for hands-on performance.

**2.0 status:** in development. The current main branch is not a released 2.0 build or a hardware-validated release candidate. Physical-device acceptance remains a release gate. See the [2.0 release plan](docs/RELEASE_2.0.md).

## Start here

- **[CHOPPAH manual](https://choppah.app/manual/)** — controls, workflows, installation and troubleshooting.
- **[Install CHOPPAH](https://choppah.app/install/)** — install or update from a browser with your FM-1 connected.
- **[CHOPPAH on the web](https://choppah.app/)** — packs, tools and the project home.
- **[Firmware releases](https://github.com/profikid/fm1-break-choppah/releases)** — published firmware builds and release notes.

## Development

This repository contains the FM-1 firmware, its sample/DSP engine, host tests, browser emulator build and site components.

```sh
scripts/bootstrap.sh   # set up the toolchain and dependencies
./build.sh test        # fast engine tests
./build.sh             # build firmware
./build.sh --host      # build and run the host simulator
```

Clone with submodules:

```sh
git clone --recursive https://github.com/profikid/fm1-break-choppah.git
```

Useful project documents:

- [Product requirements](docs/PRD.md)
- [2.0 release plan and release gates](docs/RELEASE_2.0.md)
- [Implementation status](docs/STATUS.md)
- [Firmware release checklist](docs/FIRMWARE_RELEASE_TODOS.md)
- [Product identity and design system](docs/CHOPPAH_DESIGN_SYSTEM.md)
- [CHOPPAH as a VST3 plugin](plugin/README.md): the engine for Windows, macOS and Linux DAWs

For day-to-day use, refer to the [online manual](https://choppah.app/manual/) rather than duplicating the control reference here.

## Community and third-party resources

- **[CHOPPAH ecosystem register](docs/ecosystem/README.md)** — distribution listings, forks and derivatives, and public community feedback.
- [The Firmware Hub](https://thefirmwarehub.com/) — FM-1 firmware catalogue.
- [mutant.cloud](https://mutant.cloud/#/p/choppah) — community firmware catalogue and browser installer.
- [fm1-editor.com](https://fm1-editor.com/firmware/) — community firmware directory.
- [FM-1 Emulator](https://fm1-emulator.atst.tools/) — try FM-1 firmware in your browser.
- [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) — FM-1 firmware, tools and open-source projects.
- [awesome-music-gear-firmware](https://github.com/Lapin/awesome-music-gear-firmware) — open firmware for music gear.
- [FM-1 Firmware Atlas](https://github.com/wero1414/atlas-fm-1) — feature comparison across FM-1 firmware.
- [aroum's FM-1 Resource Hub](https://github.com/aroum/fm1-custom-fw) — firmware directory, SysEx documentation and tools.
- [r/MVaveFM1](https://www.reddit.com/r/MVaveFM1/) — community discussion.

## Credits and licence

CHOPPAH is released under the [Mozilla Public License 2.0](LICENSE).

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp), from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The generator takes inspiration from the ideas behind the Amen Break Generator app and BB Gen; its implementation is original.

M-VAVE and FM-1 are trademarks of their respective owners. CHOPPAH is an independent, community project and is not affiliated with M-VAVE.
