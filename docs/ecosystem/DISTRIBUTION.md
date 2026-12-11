# CHOPPAH distribution register

**Last checked:** 2026-12-12  
**Canonical release/source:** [GitHub releases](https://github.com/profikid/fm1-break-choppah/releases) · [CHOPPAH install](https://choppah.app/install/) · [manual](https://choppah.app/manual/)

Status meanings:
- **Listed:** a CHOPPAH entry was directly observed.
- **Indexed:** the directory's own documentation or catalogue identifies CHOPPAH, but the current item/version was not independently confirmed in this check.
- **Related tool:** emulator or utility, not an independent firmware catalogue.
- **Recheck:** current listing details need a manual confirmation.

## Install and firmware catalogues

For emulator, mobile and DAW execution targets, see the [compatibility matrix](COMPATIBILITY.md). It distinguishes firmware packages that are actually listed from platforms that require a separate port.

| Service | Entry / link | Role | Observed status | Notes |
|---|---|---|---|---|
| The Firmware Hub | https://thefirmwarehub.com/firmware/choppah/ | FM-1 catalogue and install/update route | Listed — recheck version | Dedicated CHOPPAH entry. Confirm displayed version and package after each release. |
| mutant.cloud | https://mutant.cloud/#/p/choppah | Community catalogue and browser USB-MIDI installer | Listed | README points directly to the CHOPPAH project page. Mutant follows releases independently; verify current version in its UI. |
| SloppyLoops | https://sloppyloops.io/hub/m-vave/fm-1/break-choppah | FM-1 catalogue, browser play and install | Listed — stale version | Observed entry break-choppah; page reported version 1.6 / 2026-11-23 in the 2026-12-12 check. This is stale relative to current 2.0 development and should be treated as an update request, not the current release. |
| FM-1 Emulator | https://fm1-emulator.atst.tools/ | Browser emulator and firmware catalogue | Listed / related tool | CHOPPAH appears in the emulator firmware list. This is a separate emulator service; do not confuse it with SloppyLoops' own emulator route. |

## Discovery directories and comparison indexes

| Directory | Link | Role | Observed status | Notes |
|---|---|---|---|---|
| fm1-editor.com | https://fm1-editor.com/firmware/ | Community firmware directory with images | Indexed | Included in the canonical README resource list; recheck current card/version. |
| awesome-fm-1 | https://github.com/cicloid/awesome-fm-1 | FM-1 firmware, tools and open-source projects | Indexed | Community-maintained list; not an installer. |
| awesome-music-gear-firmware | https://github.com/Lapin/awesome-music-gear-firmware | Cross-device open firmware directory | Indexed | Broad discovery list, not an installer. |
| FM-1 Firmware Atlas | https://github.com/wero1414/atlas-fm-1 | FM-1 feature comparison | Indexed | Comparison resource, not a distribution channel. |
| aroum FM-1 Resource Hub | https://github.com/aroum/fm1-custom-fw | Firmware directory, SysEx docs and tools | Indexed | SloppyLoops listing also reported this related catalogue. |
| Firmware Hero | https://firmwarehero.com/projects/choppah | Project discovery page and install guidance | Listed | Dedicated CHOPPAH project page; community directory, not an installer. |
| Reverbose | https://reverbose.com/f/fm1-break-choppah | Firmware discovery / project profile | Listed — recheck | Dedicated project page; verify whether the listing is still maintained. |
| Mooring catalogue | https://github.com/cicloid/awesome-fm-1/issues/16 | Community catalogue reference | Recheck | Historical reference surfaced in the community index. Confirm current canonical entry before treating as a live listing. |

## Release checklist

For every release, check and record:

- [ ] The Firmware Hub: version, package link, install status.
- [ ] mutant.cloud: version and package target.
- [ ] SloppyLoops: version, release date, source link and install route.
- [ ] FM-1 Emulator: firmware version and working browser boot.
- [ ] fm1-editor.com: card version, screenshot and release link.
- [ ] Firmware Hero / Reverbose: displayed version and source links.
- [ ] Community indexes: current entry and correct canonical repo.
- [ ] Remove or mark stale any old GitHub Pages URLs; canonical URLs should use choppah.app.
- [ ] Record check date and evidence URL in this file.

## Notes

A listing is not an install count. Only report downloads, plays or installs when the platform exposes a metric and the observation date is recorded. Do not add platform metrics together unless their definitions and deduplication are known.
