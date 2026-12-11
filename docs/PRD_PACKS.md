# CHOPPAH — Packs, the Pack Builder and the Pack Hub

**Shared product and interaction authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This feature spec is subordinate to its global control and visual rules.

**Feature PRD** · v0.1 · 24 Nov 2026 · Owner: Laurens (Sylverline)  
**Parent product PRD:** [PRD.md](PRD.md) (S-003, §10) · related: [PRD_TAKE_EDITOR.md](PRD_TAKE_EDITOR.md) · [PRD_LAYER.md](PRD_LAYER.md) (loops and one-shots)  

> **Historical compatibility note:** MATHCORE, its scenes / chain / editor and the old SCNE / CHAN / GRUV / EVNT / GROO chunks were removed from current product behaviour on 6 Dec 2026. Any remaining references to those names or scene data in this older PRD describe historical formats or migration only; they are not current firmware, pack-builder or Hub features. A pack carrying legacy chunks may still be read while those chunks are ignored. §6 and §10.9 are retained for the record only.
**Status (30 Nov 2026): each firmware requirement's state is in [STATUS.md](STATUS.md) (issue #12).** The FM-1 side
(PK, PS, PT, PM, PO, PE) has been built since **CHOPPAH 1.7**: pack v2, the slot settings and HOME's LOOP, the theme, the overlay, GETSET, held by host tests; 1.8 / 1.9 grew it (the layer, GLO > PACK, a pack on
everywhere, several themes, the key map). Open on the firmware side: the overlay's render cost on the device (PO-002,
#9) and the builder's emulator preview (PT-004). The hub is **live on choppah.app** (§10, the PH-* rows; repo
`profikid/choppah-hub`, its own release checklist), with the `.chpk` file (PK-010, PK-011), the builder (PB-*) and
the destem server (PB-003: Demucs htdemucs_ft on Modal; browser destemming was retired, PB-002). Decisions in §1.2;
open questions in §11.

---

## 1. Purpose

A CHOPPAH pack is the **unit of a sound setup**: its breaks, per-break loop settings, overlay loops and one-shots,
key assignments, effect-pad settings and visual theme. Packs are made in a **pack builder** (from audio samples, including destemmed tracks and detected loops) and shared on a **pack hub**.

### 1.1 Principles

1. **The pack carries its settings.** Loading a pack's break loads that pack's theme, effect-pad settings and per-break settings.
   Theme is never a menu on the FM-1.
2. **The device stays lean.** Only what the FM-1 plays or draws goes to flash; thumbnails, long text and builder
   state stay in the browser and on the hub.
3. **Edit anywhere, export always.** What is changed on the FM-1 can be pulled back into the pack file and shared.
4. **Old banks keep working.** A v1 bank (1.6's pack, the built-in bank) loads as before, with factory defaults.
5. **Private first.** Uploads are private until their owner publishes them.

### 1.2 Decisions (24 Nov 2026, Laurens)

| # | Decision |
| --- | --- |
| D1 | Destemming runs **in the browser** where it can; a **server** fallback is acceptable |
| D2 | The hub runs on **Cloudflare** (Workers, D1, R2) |
| D3 | Accounts start **only with an email link** (never a passkey alone). Opening the link: the email's account has a passkey → sign in with it; no account → the name, then a passkey for that email; an account without one → a passkey for it. Returning users sign in with a passkey (24 Nov 2026) |
| D4 | Uploads are **private by default**; the owner can **publish**; signed-in users can **rate** published packs |
| D5 | The hub's code lives in a **separate private repository** (§10.1) |
| D6 | A pack is **installed from the hub** in one click (§10.7); its `.chpk` downloads only when the owner allows it (off by default) or for the owner (24 Nov 2026) |
| D7 | The hub's **tools** (the pack builder at choppah.app/breaks/) are for **signed-in accounts**: signed out, their page sends you to sign in (a passkey, or an account made by email link) and back to the tool after. The site (emulator, installer, manual) and the packs stay open (26 Nov 2026; choppah-hub src/gate.js) |

---

## 2. Baseline (repository at f193f88, 23 Nov 2026)

| Pack part | Today | Gap | Effort |
| --- | --- | --- | --- |
| Break loops | **Done** (S-003, v1.6): 16 slots in two banks (bank 1 0x97000–0xD5FFF 252 KB, bank 2 XDATA1 92 KB), CRC per bank, read back, delete; one quality per pack; `.chb` = the raw bank | — | — |
| id, name, author, created | None: the bank has magic + CRC; each slot a 12-character name | A pack chunk (§3) | S |
| Thumbnail | None | Browser and hub only (§3) | S |
| Theme | Amber compiled in (`APP_PALETTE 1u`, fm1-base gfx) plus ~16 RGB constants in `app/ui/*.c` | A runtime palette (§5) | M (touches fm1-base) |
| Legacy scene data | Removed from current firmware and pack behaviour; retained only for old-file compatibility | Not part of current pack format or UI | — |
| Loop length per sample | Slot: bars, slices, BPM, slice offsets; breaks fixed at 2 bars (32 steps) | Per-slot settings and a loop window in the engine (§4) | M |
| Overlay loop (4+ bars) | None. Pool ~326 of 344 KB used (`pcm_a` 208 KB, dub line 60 KB): a 4-bar loop decoded would be ~250 KB | A streaming voice reading ADPCM from flash (§7) | **L** |
| Edit on device → export | Edits land in the global `OBJ_SETTINGS`; SysEx reads breaks back, not settings | Per-pack edits and a settings read-back (§8) | M |
| Builder | `breaks.html`: decode, tempo from the file's length (`guessTempo`: the file must already be a loop), onsets, warp, pack layout, IndexedDB, `.chb` | Beat tracking, loop finding, destemming, overlay, pack editor (§9) | L |
| Hub | A curated read-only library (`lib/index.json`, Cyberworm's Amens) | Accounts, uploads, publish, ratings, moderation (§10) | L |
| Flash for code | ~25 KB left of the 581,564 B app slot | Everything on the device must fit, or something leaves first | Risk |

---

## 3. The pack and its file

### 3.1 What a pack holds

| Field | Lives on | Size on the FM-1 | Notes |
| --- | --- | --- | --- |
| `id` | device, browser, hub | 16 B | random 128-bit, made by the builder; a new id on "save as" |
| `name` | device, browser, hub | 16 B | upper case, shown in the header with the break's name |
| `author` | device (short), hub (full) | 16 B | the hub's display name of the uploader is separate |
| `created`, `updated` | device, browser, hub | 8 B | Unix seconds |
| `theme` | device | 32 B | §5 |
| `breaks` | device | the slot table (168 B a slot) + ADPCM | as today |
| `slot settings` | device | 48 B a slot | §4 |
| `scenes` | device | ~1.6 KB (16 × `mc_scene_t`) + chain and black keys (~80 B) | §6; absent = factory scenes |
| `overlay` | device | header 32 B + ADPCM | §7; optional |
| `thumbnail` | browser, hub | — | WebP ≤ 64 KB, 512 × 512; made from the waveform in the theme's colours, or uploaded |
| `description`, `tags`, `source notes` | browser, hub | — | |

### 3.2 Bank v2 (on the FM-1)

The bank keeps `CHB1` and its 16-byte header; `version` becomes **2**. After the slot table comes a **chunk
directory**, then the audio:

```
header (16 B, version 2) | slot table (nslots × 168 B) | chunk count (u32) | chunks: tag[4] len(u32) data, 4-aligned
                         | ADPCM (breaks, then the overlay)
```

| Tag | Content |
| --- | --- |
| `PACK` | id, name, author, created, updated |
| `THEM` | the palette (§5) |
| `SSET` | slot settings, one record per slot (§4) |
| `SCNE` | MATHCORE scenes + chain + black keys (§6), with the scene format's magic (MCS5) |
| `OVLY` | overlay header (§7); its audio sits with the breaks' and is addressed by offset |

Unknown tags are skipped (forward compatible). The CRC still covers everything after the header; the commit order
(data first, header last) stays. A pack spans both banks as today; the chunks live in bank 1.

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PK-001 | Firmware reads bank v2 and v1; v1 gets factory theme and slot settings | P0 | *Done (1.7): tests/pack.sh (v1), tests/pack_v2.sh (v2)* |
| PK-002 | Firmware before packs v2 refuses a v2 bank instead of misreading it (check `pk_scan` on 1.6 now; ship the guard in the next patch if it reads only the magic) | P0 | *1.6 checks the version byte (bank_check): a v2 bank isn't read there; the builder sends v2 only to INFO 3* |
| PK-003 | INFO answers version 3: pack support, chunk tags known, bytes free per bank | P0 | *Done: INFO version 3; the builder reads the pack's id back (READ) and its edits (GETSET)* |
| PK-004 | The built-in bank is the **factory pack** (amber and default slot settings) | P0 | *Done: no pack, or a built-in break: amber, the factory's scenes, the break as it is* |

### 3.3 The exchange file `.chpk`

One binary file for import, export and the hub: **a bank v2 image followed by browser-only chunks** (`THMB` WebP,
`META` UTF-8 JSON: full author, description, tags, source notes, builder state such as the source's markers). The
builder strips browser-only chunks before sending to the FM-1. `.chb` (v1) stays importable.

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PK-010 | Export / import `.chpk`; import `.chb` as a pack with factory settings | P0 | Round trip byte for byte (`tests/page_pack.sh`) |
| PK-011 | One parser shared by the builder and the hub's Worker (a JS module) | P1 | The Worker refuses what the builder refuses |

### 3.5 The pack's sound and patterns (`FXCH`, `SLCE`, `PATN`; 2 Dec 2026, CHOPPAH 1.11)

A pack can carry how it is meant to sound and what was played with it: the FX chain, the slices' set-up with their
own effects, and the patterns (the recorder's takes and the drum lanes, docs/PRD.md 8.4). Laurens's ask: "pack
settings like effect slots, slice configuration with fx configuration, ... patterns to save to the pack". The ARP
page's effect pads were already the pack's (`PADS`, 1.8).

| Chunk | Content (the FM-1's own bytes, little-endian) |
| --- | --- |
| `FXCH` | the legacy FX-chain image, 852 B, through INFO 12; INFO 13 uses 1,224 B: the same 852-byte prefix followed by a 372-byte DUB extension (schema byte `1`, seven preset IDs, and seven 52-byte DUB parameter snapshots). Instances 0–5 are chain slots 1–6; instance 6 is the DUB pad. The legacy prefix still contains `brk_fx_t`, `brk_mbc_t` × 4, `brk_fxx_t` × 4, and slots 5–6. |
| `SLCE` | the slices, 176 B: `brk_keyset_t` × 16 (each white key's loop: length, pitch, start, mode), `brk_slicefx_t` × 16 (each slice's own effect and level), `brk_padset_t` (the HOME pads' own settings: rolls, gate, reverse, half / double, tape stop, random) |
| `PATN` | the patterns: the recorder's image as GETREC reads it (the PAT2 table, 272 B, then its events, 4 B each, up to 1,916) |

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PS-101 | When another pack comes in (its id new to the FM-1), its `FXCH`, `SLCE` and `PATN` become the FM-1's settings and patterns, each checked (a value out of range held in it, a table that doesn't check: the FM-1's own patterns kept). A pack without them leaves the FM-1's own. From then on they are the player's: SAVE keeps the changes; installing the pack again sets them back | P0 | *tests/pack_sound.sh: the chain, the slices and the take are the pack's as it comes in and after a reboot; PLAY plays the take; a pack without them changes nothing* |
| PS-102 | INFO version 10–12: GETSND (15) returns the legacy 1,028-byte sound image. INFO 13 returns 1,400 bytes: the same first 1,028 (FXCH's 852-byte prefix, then `SLCE`), then `FXCH`'s 372-byte DUB extension | P0 | *tests/pack_sound.sh, tests/fm1link.test.mjs* |
| PS-103 | chpk.js reads and writes legacy and extended `FXCH`, checks both in `parsePack`, and sends the 1,224-byte layout only to INFO 13+ devices; older devices receive the original 852-byte prefix. fm1link.js `getSound` / `packSound` branches by INFO version | P0 | *tests/chpk.test.mjs, tests/fm1link.test.mjs (legacy and INFO 13 extended round trips)* |
| PS-104 | The hub: a pack's page says what it carries (the chain's effects, the slices with effects of their own, the patterns recorded); its owner takes them from a connected FM-1 into a new version ("Take sound and patterns from the FM-1") or removes them; the MCP server reads and edits them | P1 | *choppah-hub* |

Patterns hold slices, pads, the layer's loops and shots by number: they play best on the pack they were recorded
with. A take carries its own starting state (docs/PRD.md 8.4), so it sounds the same whatever the chain is.

---

## 4. Slot settings (`SSET`)

Each break carries how it plays. Defaults are today's behaviour, so a v1 break sounds the same.

| Field | Range | Default | Note |
| --- | --- | --- | --- |
| `loop_steps` | 4, 8, 16, 32 (¼, ½, 1, 2 bars) | 32 | the loop window; breaks stay at most 2 bars (`CH_PCM_MAX`) |
| `loop_start` | 0 … 31 steps | 0 | where the window starts |
| `bpm_x100` | override of the slot's BPM | slot's | |
| `gain_db` | −24 … +12 | 0 | after the prep tool's levelling |
| `pitch` | ±24 semitones, ±100 cents | 0 | |
| `swing` | 50 … 75 % | global | `0xFF` = follow the global swing |
| `pitch_mode` | KEEP LENGTH / SPEED / global | global | |
| `roles` | K S H P – per slice (32 × 2 bits) | auto | auto = Slice Map classification at load; a set role wins |
| `rsv` | | | to 48 B |

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PS-001 | Loading a break applies its slot settings at the bar swap | P0 | *Done (1.7): slot_apply when the break loads (the bar swap)* |
| PS-002 | Loop window in the engine (`brk_break_t`): the loop, generator and SEQ read the window, not the whole break | P0 | *Done: slot_window tiles the window over the two bars; tests/pack_v2.sh (a 1/2-bar window: the break repeats every 8 steps)* |
| PS-003 | EDIT shows and edits the slot's settings (BREAK part) | P1 | *Done, on HOME's LOOP part for pack breaks: LENGTH, FROM, PITCH, GAIN* |
| PS-004 | Roles set by hand override the heard Slice Map for that slice only | P1 | *Done: slot_roles, through the window's tiling* |

---

## 5. Theme (`THEM`)

Not a setting on the FM-1: the pack's theme is drawn while one of its breaks plays.

| Colour | Used for (today's amber) |
| --- | --- |
| `bg` | screen ground |
| `panel` | block ground (`C_BLOCK`) |
| `text`, `dim` | labels, inactive |
| `hi` | the accent (`C_HI`, `C_BLOCK_HI`, the splash) |
| `mid` | second accent (tabs, gauges) |
| `wave` | the waveform |
| `warn` | overload, battery low |

Eight RGB565 colours + 16 B reserved (e.g. a splash style) = 32 B. Band colours with a meaning (MB COMP's three
bands, the K S H P letters) stay fixed for legibility, or are derived from `hi` and `mid`.

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PT-001 | A runtime palette: the UI's named colours read from a RAM table; fm1-base's `APP_PALETTE` becomes the default table (an fm1-base change: propose upstream) | P0 | *Done (1.7): gfx.c's pal[] is RAM already: no fm1-base change; tests/pack_v2.sh* |
| PT-002 | The theme changes with the break, at its bar swap (see Q1) | P0 | *Done* |
| PT-003 | The builder warns on low contrast (text on bg < 4.5 : 1) | P1 | *Done: the builder names the colours under 4.5 : 1* |
| PT-004 | The builder previews the theme in the browser emulator | P1 | *Done (1 Dec 2026): SysEx THEME (11, INFO 6) puts a theme on the screen live, RAM only; the builder sends it to the emulator (the site's port) and to a connected FM-1 as the colours change* |

---

## 6. MATHCORE per pack (`SCNE`) — removed 6 Dec 2026

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PM-001 | A pack may carry its 16 scenes, its chain and its black keys; without them, the factory `MC_PRESET` | P0 | *Done (1.7): mc_pack; tests/pack_v2.sh (scene A's phrase from the pack)* |
| PM-002 | `OBJ_MC` holds the **active pack's id** and its edited scenes; `OBJ_MQ` its chain and keys. A different pack loads its own (the edits of the previous one are pulled first, §8) | P0 | *Done: keyed by the pack's id in mq.rsv; a 1.6 save keeps its scenes for its v1 pack* |
| PM-003 | A scene format change (MCS5 → MCS6) converts old packs in the builder, not on the device | P1 | *Standing rule: none needed yet (MCS5)* |

---

## 7. Overlay loop (`OVLY`)

*26 Nov 2026: [PRD_LAYER.md](PRD_LAYER.md) proposes up to 4 loops and 16 one-shots per pack, played on ARP; the OVLY
chunk stays as its loop 1. A pack also carries its own 11 effect pads (`PADS`, PRD_LAYER §3.6).*

A longer loop (4, 8 or 16 bars) under the breaks: a bass line, a pad, a vocal bed, typically the destemmed rest of
the track the breaks came from (§9). It is **not** a lane over the break (PRD_MATHCORE §16): it doesn't chop,
it's a bed with its own fader.

**Engine:** decoding it into RAM can't work (§2), and it needn't: an overlay only plays forwards. It is decoded
**from flash as it plays**, a block at a time (~70 B of ADPCM a 256-frame block at 22.05 kHz), with a few samples of
history for the Hermite resampler; its loop seam resets the ADPCM state (the builder encodes the loop from state 0
and bakes a crossfade into the seam). Its position follows the transport: `bar mod length`, so it never drifts and
a break change doesn't restart it. It repitches with the tempo like the breaks.

**Flash** (mono IMA ADPCM, 4 bits):

| Length | 172 BPM, 22.05 kHz | 120 BPM, 22.05 kHz | 120 BPM, 11.025 kHz |
| --- | --- | --- | --- |
| 4 bars | 62 KB | 88 KB | 44 KB |
| 8 bars | 123 KB | 176 KB | 88 KB |

Bank 2 (92 KB) is its natural home; longer or slower overlays take room from the breaks.

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PO-001 | Streaming overlay voice in `app/dsp/` (platform-free): flash pointer in, PCM out, phase from the transport | P0 | *Done (1.7): brk_overlay; test_overlay (bar 2 on its bar 2), tests/pack_v2.sh (heard)* |
| PO-002 | Render cost measured on the device against the last release (flash-cache misses: the reason `fx_samples` is in RAM) | P0 | Render < 85 % with all FX + overlay. *Host: 64 samples decoded at a time, a mark every 4096; on the FM-1: to measure before the release (OVERLOAD sheds the FX first)* |
| PO-003 | MIXER: an OVERLAY fader and mute (the old LANES fader's reserved bytes) | P0 | *Done: MIXER K2 OVERLAY with its meter* |
| PO-004 | Which performance actions reach the overlay (Q2): default **TAPE STOP, HALF and STOP** do; ROLL, FREEZE, REVERSE, scrub and slice FX don't; the DJ filter: a setting | P1 | *Done: TAPE STOP, HALF and STOP; the DJ filter: the route (through the chain after it, or around)* |
| PO-005 | Through the FX chain or around it (like the old drums' route) | P1 | *Done: GROOVE K2 OVL ROUTE* |
| PO-006 | While a flash write stalls reads (SAVE, a pack being sent), the overlay fades out and back | P0 | *Done: let go before a bank's erase; stopped, it fades out first* |

---

## 8. Edit on the FM-1, export from the browser

The pack in flash holds the **defaults** and is only written by the builder. The FM-1 keeps its edits (slot settings,
scenes, chain, keys) in its store objects with the pack's id.

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PE-001 | Store edits keyed by pack id: `OBJ_MC` (scenes), `OBJ_MQ` grown with the slot settings (16 × 48 B) | P0 | *Done (1.7): mq.ss[] in OBJ_MQ (scenes in OBJ_MC), keyed by the pack* |
| PE-002 | SysEx `GETSET`: the edits of the pack on the FM-1, as chunks (`SSET`, `SCNE`) | P0 | *Done: GETSET (7) = OBJ_MC's scenes, OBJ_MQ's chain (88 B), the LOOP settings (40 B each); tests/pack_v2.sh* |
| PE-003 | The builder's **Pull edits** merges them into the pack in IndexedDB (a new `updated`; "save as" = a new id) | P0 | *Done: Pull the changes from the FM-1* |
| PE-004 | Before **Send** replaces a pack with edits on the FM-1, the builder pulls them and asks: keep in the old pack / discard | P0 | *Done: Send asks first when the FM-1's pack is this one and it changed there* |
| PE-005 | On the FM-1, SEL + SAVE on EDIT's BREAK part: revert the slot to the pack's defaults | P2 | *Done: SEL + a knob on LOOP* |

---

## 9. Pack builder (the break manager grown up)

`app/site/breaks.html` becomes the **pack builder**: same page, same Send, now working on packs. Everything runs in
the browser; heavy work in Web Workers.

### 9.1 From any WAV to breaks

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PB-001 | Import any audio the browser decodes (WAV, AIFF, FLAC, MP3, M4A), up to 10 minutes | P0 | *Done (24 Nov 2026): anything decodeAudioData reads* |
| PB-002 | **Destem** (D1), in the browser: v1 (24 Nov 2026) a harmonic / percussive split (median-filtered spectrogram, Fitzgerald 2010; `stems()` in beats.js, in a Web Worker): drums for the breaks, the rest for the overlay; no download, no server. v2: Demucs (htdemucs, MIT) through ONNX Runtime Web on WebGPU for four stems | P0 | *v1 done, then **retired 26 Nov 2026**: only Demucs splits now, in the browser too (beats.js `splitServer` → the hub's `/api/destem`; `stems` is left as a measure of how much is drums). v2 (Demucs in the browser on WebGPU) open* |
| PB-003 | **Server fallback** (D1) when WebGPU is missing or too slow: a hub Worker forwards to a GPU endpoint (Modal, Q5: htdemucs_ft's drums model, choppah-hub gpu/destem; the hub's own tools and the browser split with it, src/stems.js; no lesser split stands in: when it fails twice the tool says so and nothing is cut); signed-in users only, a daily quota, the audio deleted when the stems are returned | P1 | No audio kept server-side (R2 lifecycle 1 h). *Built 26 Nov 2026 (choppah-hub 5cbfb10, test/stems.test.mjs): drums SDR 10.3 dB against the HPSS split's 6.1 on the Amen under a bass line and a pad, the kick's low end kept. Live 26 Nov 2026 (Modal app choppah-destem, a T4; ~1 s a break from the hub, warm): drums_only and pack_from_loop checked through the MCP tools* |
| PB-004 | **Tempo**: beat tracking on the drum stem (spectral-flux onsets → tempogram), the 80–180 prior and ×2 / ÷2 as today; tap to correct | P0 | *Done: app/site/beats.js (spectral-flux onsets, autocorrelation, a comb refined to 0.01 BPM, a tempo prior; loops of 1/2/4/8/16 bars exact); tests/beats.test.mjs: the 10 classics within 1.5 %, a track at 99.88 for 99.81* |
| PB-005 | **Downbeat**: bar phase from the kick band and the snare's backbeat; nudge by a beat | P0 | *Done: kicks on 1 and 3, snares on 2 and 4; a loop starts on its 1; the test track's bars 100 % on the break's* |
| PB-006 | **Loop finder**: every 1- and 2-bar window scored (drum energy, self-similarity with the next window, no vocal/bleed) → the best 8 as cards to audition and add | P0 | *Done: findLoops (onset density, the next bar alike, drum share); the test's best loop on a bar line inside the break* |
| PB-007 | Slices as today (grid / onsets, warp), on the drum stem | P0 | *Done (unchanged; page_parity.sh)* |
| PB-008 | Own code for beat tracking: no AGPL (essentia.js) in an MPL-2.0 project | P0 | *Done: no libraries at all* |

### 9.2 The overlay from the stems

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PB-010 | Choose stems for the overlay (bass, other, vocals), 4 / 8 / 16 bars on the same bar grid as the breaks | P1 | *Done: from bar n, 4/8/16 bars, the rest or the mix (tests/page_pack.sh)* |
| PB-011 | Seam crossfade, level matched to the breaks (−16 dBFS RMS target as `level()`) | P1 | *Done: seamless() (12 ms into the lead-in), level() as the breaks* |
| PB-012 | Rate chosen to fit the room left (22.05 / 16 / 11.025 kHz) | P1 | *Done: 22.05 → 16 → 11.025 kHz, the first that fits (chpk packLayout reserves it, bank 2 first)* |

### 9.3 The pack editor

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PB-020 | Pack name, author, description, tags; the id made on creation | P0 | *Done* |
| PB-021 | Theme editor: presets (AMBER, ICE, ACID, DIP …), eight colour pickers, the HOME screen previewed (PT-004) | P1 | *Done (presets AMBER ICE ACID DIP TERMINAL PAPER + 8 pickers); the emulator and a connected FM-1 show it live (PT-004, 1 Dec 2026)* |
| PB-022 | Thumbnail: generated (waveform in the theme), or an image cropped to square | P1 | *Done* |
| PB-023 | Slot settings per break (§4) and the scenes (factory, from another pack, or a `.chpk`) | P0 | *Done: slot settings; scenes factory / this pack's / another .chpk's* |
| PB-024 | Capacity meter: both banks, breaks + overlay + chunks (`packLayout` extended) | P0 | *Done, the overlay included* |
| PB-025 | Library of packs in IndexedDB; export / import `.chpk` | P0 | *Done* |

---

## 9.4 The builder on the hub (24 Nov 2026)

On choppah.app the builder is the hub's: a third source tab, **From your hub library** (your samples, starred
breaks, your packs), **Keep this sample in my hub library** for a file you load, **Save to my library** (a pack keeps
its id: saving again replaces it, private until published), **Start a new pack**, and links from the hub straight in:
`/breaks/#hub=<pack>`, `#sample=<id>`, `#break=<pack>:<slot>`, `#new`.

## 10. Pack hub

### 10.1 Architecture (D2, D5)

- **Repository (D5):** the hub lives in a **separate private repository** (proposed `profikid/choppah-hub`): the
  Worker, the D1 schema and migrations, the hub's pages, the admin view, deploy workflows. Nothing of the hub goes into
  this public firmware repository, and nothing of the firmware goes into the hub's.
- **What crosses:** the `.chpk` parser (PK-011) lives **here**, public, as one MPL-2.0 module (`app/site/chpk.js`),
  used by the builder; the hub vendors it pinned to a commit of this repository (MPL-2.0 is per file: the file stays
  MPL and its source is already public; the rest of the hub stays private). The builder knows the hub only by its URL
  and the API of §10.5.
- **Secrets** (mail provider key, GPU provider key, session signing key) are Worker secrets (`wrangler secret`),
  never in either repository.
- **Site:** choppah.app: the hub pages and the CHOPPAH site on one domain (GitHub Pages retired 6 Dec 2026); they call the API.
- **API:** one Cloudflare Worker (`/api/*`).
- **D1:** users, passkeys, packs, ratings, reports.
- **R2:** `.chpk` files and thumbnails; public packs served through the Worker (counted downloads).
- **Mail:** Cloudflare Email Service (Email Sending, choppah.app onboarded 24 Nov 2026; a `send_email` binding), Resend
  as a fallback (Q4 decided).
- **WebAuthn:** SimpleWebAuthn (MIT) runs on Workers.

### 10.2 Accounts (D3)

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PH-001 | Sign up: email → a link (15 min, one use) → the name → a passkey for that email; the link used up only when the passkey checks | P0 | *Done; choppah-hub test/e2e.mjs* |
| PH-002 | Sign in with a passkey (discoverable credentials: no username typed) | P0 | |
| PH-003 | A new device: sign in with the email link, then add its passkey; several passkeys per account, each removable | P0 | |
| PH-004 | Sessions: HttpOnly, Secure, SameSite=Lax cookie, 30 days, revocable | P0 | |
| PH-005 | Display name (shown as the uploader), separate from the pack's `author` | P1 | |
| PH-006 | Delete account: packs, ratings, passkeys removed | P0 | |

### 10.3 Packs, publishing and ratings (D4)

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PH-010 | Upload from the builder (one click); the Worker validates the `.chpk` (PK-011: CRC, chunks, fits 344 KB, thumbnail WebP ≤ 64 KB, total ≤ 512 KB) | P0 | Refused files say why |
| PH-011 | **Private by default**: only the owner sees and downloads it | P0 | |
| PH-012 | **Publish / unpublish** by the owner; publishing asks to confirm the owner may share the audio (terms) | P0 | |
| PH-013 | A new version of a pack (same id) replaces the file; ratings stay | P1 | |
| PH-014 | **Rate** published packs 1–5, signed in, one rating per user per pack (changeable), not your own; average and count shown | P0 | |
| PH-015 | Browse: newest, top rated (Bayesian average, so 1 rating of 5 doesn't top the list), most downloaded; search by name, author, tag, BPM range | P0 | |
| PH-016 | Pack page: thumbnail, theme swatch, breaks with names and BPM, an audio preview (decoded from the `.chpk` in the browser), **Open in builder** → Send to the FM-1 | P0 | Hub → FM-1 in three clicks |
| PH-017 | Limits: uploads per account per day, size per account | P0 | |

### 10.4 Moderation and rights

Breaks and stems from commercial records, uploaded by strangers, make the hub their host. Before uploads can be
published:

| ID | Requirement | Pri | Acceptance |
| --- | --- | --- | --- |
| PH-020 | Terms on upload: the uploader owns the audio or may share it | P0 | |
| PH-021 | Report button on every public pack (reason, contact); a reported pack stays up until reviewed, unless reports pile up (hidden at N) | P0 | |
| PH-022 | An admin view: hide, restore, delete, ban; a takedown contact on the site | P0 | A takedown done in minutes |
| PH-023 | No full tracks or stems stored: only packs (the destem fallback keeps nothing, PB-003) | P0 | |

### 10.6 The pack manager (24 Nov 2026)

`/hub/library`: **your packs** (open in the builder, publish from Account), **starred** packs and single breaks (☆
on a pack's page and beside each break), **your samples** (your own audio, private, never published: drop files,
name, tag, BPM, star, listen, take to the builder; 30 MB a file, 300 MB an account). Done; choppah-hub test/e2e.mjs.

### 10.7 Install from the hub (24 Nov 2026, D6)

| ID | Requirement | Priority | Status |
| --- | --- | --- | --- |
| PH-030 | **Install on FM-1** on every pack (its page, its card in the list, starred packs): Web MIDI with SysEx (Chrome, Edge), no builder in between | P0 | *Done; tests/fm1link.test.mjs, choppah-hub test/e2e.mjs* |
| PH-031 | Before writing, a dialog shows what is on the FM-1: its firmware (the screen reader's HELLO), the pack on it (name, author, theme, from bank 1's PACK and THEM; 1.7 on) or its own breaks, or only the built-in ones; and asks to replace it with this pack. The same pack already on it says so | P0 | *Done* |
| PH-032 | The FM-1 gets what its firmware takes: 1.7 on (INFO 3) the v2 banks (theme, LOOP settings, overlay); 1.6 the breaks alone (said in the dialog, with the installer's link); 1.5 and older: update first. Playing: stop first. A bank the pack doesn't need is emptied | P0 | *Done; `installImages` (chpk.js)* |
| PH-033 | The hub builds the banks (`GET /api/packs/:id/install?proto=`, the CHIM file: the bank images, nothing else) from the stored `.chpk`; installs are counted (`installs`) | P0 | *Done* |
| PH-034 | **Downloads off by default**: `GET /api/packs/:id/file` (the `.chpk`, and the builder's Open, and a starred break into the builder) for the owner, an admin, or when the owner switched on "Allow downloads" (Account, per pack). Listening uses the breaks alone (`/preview`). The audio still reaches the browser to be sent to the FM-1, so this keeps the pack file to its owner; it is not copy protection | P0 | *Done* |
| PH-035 | **Into the emulator** (26 Nov 2026): the same install into CHOPPAH's browser emulator, in any browser, no FM-1 and no Web MIDI. The emulator's parts `midi`, `port`, `data` (`app/fm1.toml` `emu`; fm1-base web/emu/parts) make it a MIDI port for the site's other pages (a BroadcastChannel, same origin) and keep the pack across reloads; the hub speaks fm1link.js to it (`installPack(p, {to: "emu"})`). A pack's page: **Play in the emulator** (the emulator switched on in this browser, else `/emu/#pack=<id>` in a tab of its own, which installs it once switched on); Install offers the emulator beside the FM-1 when one is on; the emulator's page lists the hub's packs (yours, the top rated, a search) with Load. Not counted as installs | P1 | *Done; tests/emu_install.sh (the real emulator in Chrome: both banks byte for byte, kept after a reload), choppah-hub test/emu_ui.mjs* |
| PH-036 | **The beta emulator** `choppah.app/beta/emu/`: every push to main that passes ci.yml sends its emulator to the hub (as the beta's package, by its OIDC token), so the hub's packs play on main's firmware before a release; `/emu/` stays the release's (it takes packs from the first release with the port part) | P1 | *Done; ci.yml "Beta emulator on choppah.app", choppah-hub src/beta.js, test/beta.test.mjs* |

The link is `app/site/fm1link.js` (MPL-2.0, no DOM: `FM1Link.open`, `status`, `install`; breaks.html's must /
sendBank rules), vendored into the hub with chpk.js.

### 10.8 The samples slicer and packs from samples (24 Nov 2026)

| ID | Requirement | Priority | Status |
| --- | --- | --- | --- |
| PH-040 | Every sample in the library shows the builder's slicer inline: the whole file with the two bars chosen, the break with its sixteen slices (drag to move, click to hear), tempo (×2 ÷2), offset, which bars, hits or grid, level, warp, loop and chop | P0 | *Done; choppah-hub test/library_ui.mjs* |
| PH-041 | A sample's edit **saves itself** (the sample's `edit`, a moment after the last change) and **Reset** goes back to what was heard (`auto`: tempo, first bar and best loop from beats.js, the waveform's peaks) | P0 | *Done* |
| PH-042 | **One plays at a time**: starting a slicer stops any other | P0 | *Done* |
| PH-043 | Select samples (several) → **New pack** from them, or **Add to** one of your packs; each becomes a break as the builder makes it (`breakcut.js` = breaks.html's level, slices, warp: tests/breakcut.test.mjs) | P0 | *Done* |
| PH-044 | Every pack of yours shows its **room on the FM-1**: the bytes of its banks (as 1.7 gets them, `installImages`) of the two banks' 344 KB, and its breaks of 16; adding refuses what doesn't fit, before anything is made | P0 | *Done (`packs.flash_used`)* |
| PH-046 | The pack maker **destems** (D1): a sample's break can be cut from the **drums alone** (the slicer's *Drums only*, the edit's `drums`: beats.js `stems` on its bars and half a second around them, at the break's rate), or every break of a new pack (*All from the drums only*) | P0 | *Done (24 Nov 2026); tests/breakcut.test.mjs, choppah-hub test/library_ui.mjs* |
| PH-047 | The pack maker makes the pack's **overlay** (§7) from a sample: from bar *n* of its bar grid, 4 / 8 / 16 bars, the rest without its drums (the stems) or the whole mix, its seam crossfaded, levelled as the breaks, at the best of 22.05 / 16 / 11.025 kHz that fits beside the breaks (`breakcut.js makeOverlay`, the builder's step 2); heard first as the FM-1 plays it (ADPCM). Adding to a pack keeps its overlay unless a new one is chosen, and its chain and keys | P0 | *Done* |
| PH-048 | A break slower than ~99.4 BPM keeps the rate that fits `CH_PCM_MAX` (`breakRate`, e.g. 22013 Hz at 99 BPM): chpk.js reads a break at any rate of 8000–22050 Hz (it refused all but 11025 / 16000 / 22050, while the FM-1 plays a slot at any rate) | P0 | *Done; tests/breakcut.test.mjs* |
| PH-049 | **A loop split in two** (the builder, step 2): any sample over ~6 s (a raw loop too) is listened to, its bars and loops found, its stems split; a loop's *Split: drums + overlay* takes bars from there (1 to 32): the **rest** becomes the pack's overlay, one long loop, and the **drums** of those bars are listened to two bars at a time, each different loop (its step loudness against those before, cosine > 0.97 the same) chopped into a break of sixteen slices, into the pack while it fits. The cuts follow the tempo set (×2 / ÷2 fixed by hand). The overlay's rate is the best that still leaves room for its loops (at least one). **How long**: the flash, the overlay whole in one bank (bank 2 when the breaks leave it room, else bank 1: `packLayout`), at most `OVLY_MAX_LEN` 655,360 samples (brk.c): alone about 16 bars at 170 BPM in 22.05 kHz, 22 in 16 kHz, 33 in 11.025 kHz (13 / 18 / 27 at 140); 16 bars at 16 kHz leaves room for 5 two-bar breaks at 22 kHz (7 at 16 kHz) | P1 | *Done (Nov 2026)* |
| PH-050 | **The overlay's editor and preview** (the builder, step 3): its waveform and bars, where it plays; *Hear it alone*; it plays **under the previews of steps 2 and 3** (the break being edited, the pack's break), in time as CHOPPAH plays it (each bar of the preview starts the overlay's bar, repitched with the tempo, 4 ms crossfades), with its own level there; edits: the bars kept (from, 1/2/4/8), a shift (ms), gain (dB), the loop's seam faded; *Keep the changes* re-encodes it at the best rate that fits; undo; another file as the overlay (whole bars at a tempo given) | P1 | *Done (Nov 2026)* |
| PH-051 | **An overlay pack from one sample, on the hub** (MCP `pack_from_loop`, choppah-hub src/looppack.js): PH-049's split done by the server: a WAV of the library, its bars (all it holds, up to 32, or `bars` from `start_bar`) split once into drums and the rest; the rest (or the mix) the overlay, each different two-bar drum loop a break (the repeats named), Amens of the builder's library nearest its tempo beside them (`library_breaks`, default 2, or `library_names`); the overlay at the best rate that leaves room for `min_breaks` (default 2), as many breaks as fit, the sample's and the library's in turn. A new private pack | P1 | *Done (Nov 2026)* |
| PH-052 | **Upload links** (MCP `sample_upload_link`, choppah-hub `uploadLink`, migration 0007): a one-time link (15 minutes) that takes a file's bytes as they are (PUT / POST `/api/upload/<token>`, up to 30 MB: `curl -T`), so an assistant with the file on disk puts it in the library without base64 through MCP and without the user leaving the chat; the library's own checks (an access token made for that upload alone, deleted after it), a WAV listened to at once; one use (a file that isn't taken leaves it unused); GET: a page to pick the file, for a person | P1 | *Done (Nov 2026)* |
| PH-045 | One header on every page of choppah.app (the site's pages too: the hub's navigation and the account link); the front page is a Three.js presentation: an FM-1 running CHOPPAH, turning | P1 | *Done* |

### 10.9 The MATHCORE editor, scene sets, and samples in packs (24 Nov 2026) — the MATHCORE editor removed 6 Dec 2026

| ID | Requirement | Priority | Status |
| --- | --- | --- | --- |
| PH-050 | A **MATHCORE editor** in the browser (`/hub/mathcore`): all 16 scenes (name, phrase bars, RUN ON, ONCE) and each one's four lanes with every field the FM-1 keeps (on, role, the steps with hits and accents, length, rate, phase, probability, ratchet, pitch, mode, pick, gate, level, seed, rise, vary, reverse, free, swell); the **chain** (up to 64 scenes) and the **black keys'** scenes; copy, paste, clear, factory per scene | P0 | *Done; choppah-hub test/mathcore_ui.mjs* |
| PH-051 | It is heard as the FM-1 plays it: `mathcore.js` `Player` is brk.c's mc_tick (the same hash, picks, ratchets, VARY, RISE, DENSITY / MATH / SPEED / CHAOS), on a pack's break with its Slice Map (`autoRoles` = mc_auto_roles, the pack's roles set by hand over it); one scene round and round, or the chain | P0 | *Done; tests/mathcore.test.mjs* |
| PH-052 | A pack carries its **chain and black keys** (CHAN, 80 bytes, after SCNE; CHOPPAH 1.7 reads it in `mc_pack`, older ones skip it); the builder sends, exports, imports and pulls it with the scenes | P0 | *Done; tests/pack_v2.sh, tests/chpk.test.mjs* |
| PH-053 | Saved **to a pack** of yours (its SCNE and CHAN replaced, a new version) or **to your library** as a named **scene set**; opened from the factory's, a set of yours, or any pack you can see (its scenes: `/api/packs/:id/scenes`) | P0 | *Done* |
| PH-054 | Every sample shows **which packs it is in** (and which break), and how many: each pack break remembers the sample it was made from (library and builder), kept across a pack's new versions by the break's name and tempo | P1 | *Done* |

### 10.10 The editor live on the FM-1 (24 Nov 2026)

| ID | Requirement | Priority | Status |
| --- | --- | --- | --- |
| PH-060 | The MATHCORE editor **connects to the FM-1** (Web MIDI): it takes the FM-1's scenes, chain and keys (GETSET), or sends its own; from then **every edit is on the FM-1 at once** (PUTSET, 8: the scenes and the chain into RAM, playing or not; SAVE on the FM-1 keeps them) | P0 | *Done; tests/mc_live.sh, choppah-hub test/mathcore_ui.mjs* |
| PH-061 | Connected, **the FM-1 plays**: Scene, Chain, a scene launched as a black key would (a groove on the bar, a fill on the beat), Stop, the macros and each lane's mute and solo drive the FM-1 (MCCTL, 10); the editor shows what it plays, its scene, each lane's event and the chain's entry (STATUS, 9, ~8 times a second); the scene picked in the browser is the one the FM-1's own pages show | P0 | *Done* |
| PH-062 | Changes made elsewhere (a scene set or pack edited through the MCP server, another tab) reach the open editor and, connected, the FM-1 | P1 | *Done: the editor follows its set or pack (polled)* |
| PH-063 | INFO says version 4 (1.7 with these); older ones edit and play in the browser only | P0 | *Done* |
| PH-064 | **The editor looks like the FM-1** (26 Nov 2026): each scene a wheel as LIVE draws it (mc.c `mc_live_picture`): a ring a lane (the kick inside, the hat outside; the events from the top, clockwise; hits, accents, DENSITY's added and dropped, the event playing and its trail, CHAOS shaking it), and round them the break's waveform with its slices' roles, the slice sounding lit and its playhead running; the macros as LIVE's gauges and foot; a lane's fields as LANE's knob sets (RHYTHM SOUND FEEL MORE, and EXTRA for the hub's SEED FREE SWELL) on four knobs (drag, scroll, arrow keys); the scenes as pads. Shared look: choppah-hub `public/hub/fmui.js` | P1 | *Done; choppah-hub test/mathcore_ui.mjs, test/mathcore_live_ui.mjs* |

### 10.11 The MCP server (24 Nov 2026)

`https://choppah.app/mcp` (Streamable HTTP, JSON-RPC): an assistant (Claude, any MCP client) works on a user's hub.
Signed in by OAuth 2.1 (dynamic client registration, PKCE, the hub's own sign-in and a consent page) or a personal
token made on the Account page. Tools:

| Area | Tools |
| --- | --- |
| MATHCORE | read the scenes of a pack, a set or the factory's (readable: letters, names, patterns `X..x`); edit a scene (name, bars, run on, once) and its lanes (every field); set the chain and the black keys; scene sets: list, create (from the factory's, a set or a pack), rename, delete; put a set's scenes into a pack of yours |
| Packs | list yours, search the public ones, read one (breaks, room, settings, the overlay); change its name, description, tags, theme (the builder's presets), its picture (drawn from the theme and the breaks as the builder does, and drawn again when they change; an image of yours; none); each break's name and settings (loop, start, pitch, gain, swing, roles); reorder and remove breaks (their samples kept); the overlay from a sample (the rest or the mix, 4 / 8 / 16 bars), or none; publish, unpublish, allow downloads; delete; copy ("save as"); import a `.chpk` or `.chb` (a link or bytes); make a pack from samples or add samples to one, the breaks from the drums alone if asked and an overlay with them; rate, report, star a pack or a break, the starred ones |
| Samples | upload (a link or bytes; a WAV is listened to on the server at once: tempo, a track's first bar and best loop, the peaks, as the library does), list (with their edits and packs), rename, tag, star, change how its break is cut (the drums alone, tempo, start, bars, offset, hits or grid, level, warp, slices by hand), reset, delete |
| Fewer calls, more reach (26 Nov 2026) | `samples_list` a page at a time, in short (the half and double tempos it may be), in full on request; `pack_from_loop` `dry_run`, `pack_id` (rebuilt in place, its scenes, chain, pads and one-shots kept), `tempo_x`, `fill`, `drum_bars`, an overlay from one stem (bass, vocals, other), room kept for the scenes; `mathcore_edit_scenes` (many scenes, chain and keys in one version; a lane's `reset`); `sample_hits` (each hit's start, kind KICK / SNARE / HAT / PERC, a stem's too); `pack_add_shot` (one-shots from any stretch of any sample or stem, as many as wanted); `destem_status` (up, warm, used). The GPU endpoint serves each stem's htdemucs_ft specialist (`x-stem`) |

The tools do what the hub's pages do (24 Nov 2026: parity, choppah-hub test/e2e.mjs), except what needs the browser:
installing on an FM-1 (Web MIDI: the tools give the pack's page) and the MATHCORE editor live on one (PH-060), and
the account (sign-in, passkeys, email, tokens, deleting it: a token can't). The FM-1 follows through an editor open
and connected (PH-062). A sample's break, overlay and listening are made on the server only from WAV (the browser
makes them from anything it decodes). The destemming runs on the server for the tools: Demucs on the GPU endpoint (PB-003, src/stems.js), nothing else.

### 10.12 Snapshots: the whole FM-1, backed up, restored and shared (2 Dec 2026)

A **snapshot** is everything one FM-1 running CHOPPAH holds, in one file (`.chbk`), kept on the hub as an item of its
own (not a pack): private to its owner, made public to share like a pack. Taken and put back from the hub over Web
MIDI (USB; the emulator has its own Save backup / Load backup with the same file's backup part).

| ID | Requirement |
| --- | --- |
| SN-001 | The FM-1's saved objects over fm1-base's backup protocol (`fm1.toml` `backup = true`, device/backup.c): the settings, the 16 patterns, MATHCORE's scenes and its chain, keys and layer (`APP_BACKUP_OBJS`). Stopped, a backup first saves what isn't saved yet (SAVE's), so it is the RAM's state; playing, what is saved (flag bit 0). Never the panel's calibration (the unit's) nor Bluetooth's pairings (`OBJ_BLE`: the unit's, and a snapshot may be public). INFO version 8 says the firmware can |
| SN-002 | A restore is all or nothing: the FM-1 checks the whole image first, asks RESTORE FROM USB? (SEL yes, HOME no), refuses while playing, and reloads everything as at power-on (`app_backup_restored`) |
| SN-003 | The pack: both banks byte for byte (fm1link.js READ), written back first with `sendBank` (or emptied), so the restore's reload finds them; the restored OBJ_MQ keeps its per-break settings |
| SN-004 | The firmware: the package identity (the update handshake: `FM-1_86XXYYZZ` release X.Y.Z, `FM-1_8600` a dev / beta build) and its name (HELLO). The FM-1 can't send its firmware back: the hub pins that build's package beside the snapshot (a release's attested package, or the beta of the moment for a dev build) and, when the FM-1 runs another, has it installed first |
| SN-005 | The file: the backup image, then the sections `CHSM` (JSON: the firmware, the pack, the breaks, when), `BNK1`, `BNK2` (fm1-base's backup page's section format: tag, length, bytes, CRC-32). Every part checked before anything is written; the Backup page and the emulator restore the image alone |
| SN-006 | The hub: a snapshot's page (what it holds, the firmware, the pack), Restore (firmware first if needed, then the pack, then the rest, the FM-1 asking), Download, Make public / private, Delete; a public list; MCP tools to list, read, rename, publish and delete them (taking and restoring need the browser, as installing does) |

`app/site/snapshot.js` (MPL-2.0, no DOM; the protocol part from fm1-base web/backup/index.html) is the module the hub
vendors: `capture`, `restoreTo`, `readSnapshot`, `makeSnapshot`, `firmwareOf`. Tests: `tests/snapshot.sh` (the host
simulator's backup and restore: unsaved saved first, refused while playing, everything back, a damaged file changing
nothing; that real image through snapshot.js) and `tests/snapshot.test.mjs` (the file, every byte checked; capture and
restore end to end against a stand-in FM-1: banks and objects, HOME declining, another firmware and playing refused
before anything is written).

### 10.5 API (sketch)

```
POST /api/auth/email          {email}                → mails a link
POST /api/auth/link           {token}                → session; passkey registration options
POST /api/auth/passkey/*      register / login options and verify
GET  /api/packs?sort=&q=&tag=&bpm=                   public list
GET  /api/packs/:id           meta (+ private if owner)
GET  /api/packs/:id/file      .chpk (counted): the owner, an admin, or allow_download
GET  /api/packs/:id/preview   the breaks (a CHB1 bank) to listen to
GET  /api/packs/:id/install?proto=2|3   the FM-1's banks (CHIM; counted as an install)
POST /api/packs               upload (multipart .chpk) → private
PATCH /api/packs/:id          {visibility: public|private} | {allow_download: bool}
PUT  /api/packs/:id/rating    {stars: 1..5}
POST /api/packs/:id/report    {reason}
GET  /api/me/packs            the owner's packs
```

---

## 11. Open questions

| # | Question | Default if not decided |
| --- | --- | --- |
| Q1 | Theme switching mid-set: does a built-in break after a pack break bring amber back? | Yes, at the bar swap: the theme says whose break plays |
| Q2 | Which pads reach the overlay? | PO-004's default |
| Q3 | One pack on the FM-1 at a time, or several sharing the 16 slots (each slot its pack's id and theme)? | One pack (v1); several later if wanted |
| Q4 | Mail provider for the links | Resend (simple API, works from Workers) |
| Q5 | GPU provider for the destem fallback (Cloudflare has no Demucs runtime of its own that we know of: check) | **Decided 26 Nov 2026: Modal** (a T4, scales to zero; choppah-hub gpu/destem) |
| Q6 | Hub domain: the GitHub Pages site, or a subdomain on Cloudflare Pages? | A subdomain on Cloudflare, linked from the site |

---

## 12. Order of work

| Phase | Scope | Exit |
| --- | --- | --- |
| **P1 Pack v2** | Bank v2 + chunks, `.chpk`, slot settings and the loop window, edits keyed by pack, GETSET, pull edits | PK-*, PS-001/002, PM-001/002, PE-001–004 |
| **P2 Builder: any WAV** | Beat tracking, downbeat, loop finder, then destemming in the browser | PB-001–008 |
| **P3 Hub: read** (hub repo) | Worker, D1, R2, browse, pack pages, Open in builder | PH-015/016 with seeded packs |
| **P4 Hub: accounts and uploads** (hub repo) | Passkeys, email links, private uploads, publish, ratings, reports, admin | PH-001–023 |
| **P5 Theme** | Runtime palette (fm1-base), theme editor and preview | PT-* |
| **P6 Overlay** | Streaming voice, MIXER fader, builder overlay from stems, server destem fallback | PO-*, PB-010–012, PB-003 |

Flash: P1 and P5 and P6 each need code on the FM-1 (~25 KB left in all). Measure each against the last release;
when it doesn't fit, something leaves first (Laurens's call).

---

## 13. Non-goals (v1)

- Hosting full tracks or stems; only packs.
- Comments, follows, messages on the hub (ratings only).
- Paid packs.
- Synthesised sounds in packs (CHOPPAH stays sample-only).
- Breaks longer than 2 bars (`CH_PCM_MAX`); longer material is the overlay's.
