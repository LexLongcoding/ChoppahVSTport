# CHOPPAH — LINK SESSION

**Shared product and interaction authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This feature spec is subordinate to its global control and visual rules.

**Feature PRD** · v0.1 · 7 Dec 2026 · Owner: Laurens  
**Parent:** `docs/STATUS.md` M-007, `docs/PRD_LAYER.md`, `app/ui/global.c`  
**Status:** architecture and protocol contract. No physical multi-device sign-off.

## 1. Purpose

LINK SESSION turns the existing one-to-one LINK into a coordinated performance session. The lead owns session tempo and coordination; every follower remains the owner and playback authority for its own breaks, loops and one-shots.

The UI must never make a remote asset look locally owned. A remote pad is a remote trigger endpoint, not an implicit copy of its sample into the lead's flash.

## 2. Non-negotiable hardware constraint

Choppah selects fm1-base's **own** BLE stack (`app/fm1.toml`: `ble_stack = "own"`). At the pinned base revision, `bt/ble/ble_ll.c` has one link-layer context (`bll`) and one connection state; the central role shares it. Choppah can therefore hold one BLE peer total: it cannot keep a computer link alongside LINK, nor can a middle device hold upstream and downstream peers simultaneously. This is a stack limitation, not a proven FM-1 hardware ceiling. MIDIMON demonstrates peripheral + central roles concurrently using a different stack configuration, but does not establish support for multiple peers in the same role. The source-level investigation and migration budget are documented in `docs/BLE_MULTI_CONNECTION_AUDIT.md`.

**Product scope is exactly two FM-1 devices: one lead and one follower.** Multi-follower, daisy-chain, mesh, peer slots and relay behavior are out of scope. Keep the existing one-peer transport; do not add reconnect hand-offs or imply that more than two devices can join.

## 3. Roles and ownership

- **LEAD:** publishes authoritative tempo and transport; owns session configuration and per-follower compensation.
- **FOLLOWER:** follows the lead's tempo/transport and publishes its own asset catalogue.
- **LOCAL:** this device's own breaks and layers.
- **REMOTE / device label:** a follower-owned break or layer. Keep its owner ID visible in every browser row and pad label.
- A disconnect marks remote assets unavailable; it must not silently remap them to local assets or leave a pad that triggers the wrong source.

The current LINK role negotiation remains the initial leader election for a two-device session. A later multi-device connection manager must assign a stable session leader and a unique peer slot to every device.

## 4. Session protocol

Keep MIDI clock (24 PPQN) and Start / Continue / Song Position / Stop. Add a versioned, 7-bit-clean SysEx control protocol over the existing BLE-MIDI channel. Every message is bounded, validated and ignored if its version, length, owner or checksum is invalid.

Message families:

| Family | Direction | Payload |
| --- | --- | --- |
| HELLO / CAPS | both | protocol version, stable device ID, role, supported features, firmware version |
| SESSION | lead → follower | session ID, BPM × 10, running state, song position, tempo revision |
| LATENCY | lead → follower | per-peer signed compensation in milliseconds and revision |
| PING / PONG | both | sequence and sender tick for RTT / link-health measurement |
| CATALOG_REQ / CATALOG_PAGE | both | paged, bounded list of remote break and layer descriptors |
| BREAK_SELECT | lead → follower | owner asset ID, quantization (NOW / BEAT / BAR), request ID |
| SPLIT_B_SWAP | both | each device's selected Break B asset ID, split revision, request ID; exchange selections atomically |
| PAD_ASSIGN / PAD_CLEAR | lead → follower | lead pad, owner ID, remote asset ID, kind, assignment revision |
| PAD_TRIGGER / PAD_RELEASE | lead → owner | assignment ID, velocity, event sequence, transport tick |
| ACK / NACK | both | request ID, result, bounded error code |

All integer fields are explicitly little-endian or 7-bit packed as documented in the implementation. Keep real-time clock, trigger and session-control traffic separate from bulk asset transfer: a transfer must be throttled, resumable and never block audio rendering or clock forwarding. Do not send sample PCM as an unbounded SysEx message.

Each peer message carries protocol version, session ID, sender ID, monotonically increasing sequence, and a checksum. Reject stale/replayed event sequences. Control/catalog traffic must never block the audio render or the MIDI clock path.

## 5. Tempo and latency

- The lead sends BPM × 10 on connect, on every tempo edit, and whenever the tempo revision changes.
- Continue sending MIDI clock as the phase/timing reference; numeric BPM is authoritative metadata and supports immediate tempo display / lock validation. It does not replace clock pulses.
- Followers display the received BPM, not a locally estimated rounded value, while following.
- The lead exposes a per-follower latency compensation setting in milliseconds. Store it by stable device ID, not by transient scan-list row.
- Manual compensation is applied to scheduled transport / remote trigger timing, never by changing the advertised BPM or corrupting the 24-PPQN clock interval.
- PING/PONG may show measured RTT and link quality, but RTT/2 is only a diagnostic estimate, not a claim of one-way latency. Manual compensation remains authoritative until a reliable calibration method exists.
- Define and test the sign convention before UI: positive compensation means the follower is intentionally scheduled earlier by that many milliseconds to offset its later output path. Clamp to a safe documented range and show the effective value.

## 6. Remote break browser

The lead's LINK SESSION browser has explicit sections:

1. **YOUR BREAKS** — local catalogue and local selection.
2. **FOLLOWER: <device name>** — remote break catalogue, grouped by owner.
3. **FOLLOWER LAYERS** — loops and one-shots published by each owner.

Catalogues are paged and metadata-only: stable asset ID, kind, display name, BPM (for breaks/loops), length/bars and availability. Selecting a remote break sends BREAK_SELECT to its owner; the owner loads its own break at the requested quantization point and reports success/failure. The lead must not pretend the remote sample was copied locally.

A catalog refresh is explicit/on connect and can be requested again. No continuous full-bank scans on the render path. The header shows a persistent LINK indicator on every page while connected, including HOME/PERFORM, SPLIT, GLOBAL, FX and other subpages. It must distinguish disconnected, connecting, linked/lead and linked/follower states; never hide connection state merely because the user left GLOBAL > LINK.

## 7. Remote layers on pads

A follower can publish its installed loops and one-shots. The lead can assign a remote layer to an available performance pad. The lead's pad shows both the layer name and owner marker, for example `F2 · SNARE`; local assignments show `YOU · SNARE`.

Press sends PAD_TRIGGER to the owner; release sends PAD_RELEASE. The owner plays the layer locally using its existing layer engine and reports unavailable / busy / invalid asset errors. Preserve velocity where supported. Assignment records contain owner ID + stable asset ID + assignment revision; never identify a remote asset by its current list index alone.

A remote pad is not automatically a local sample. Provide an explicit **INSTALL / SHARE BREAK** action so either device can copy a break from the other and use it independently after transfer. Keep remote browsing/triggering available without installing a copy.

## 8. Shared split Break B exchange

When both devices are linked and both have Split enabled, expose a dedicated **LINK B SWAP** mode/action in the Split page.

- Each device continues to render and output its own audio locally. There is no audio mirroring, remote playback, or routing of one device's output into the other.
- The action exchanges the two devices' selected **Break B** choices: device A takes the Break B selected on device B, and device B takes the Break B selected on device A.
- Break A, split mode/options, tempo/pitch/gain settings and transport ownership are not exchanged.
- Exchange is a single transaction: both devices validate the requested asset and split state, acknowledge readiness, then apply at the same quantized boundary (default next bar). If either side rejects or disconnects before commit, neither side changes.
- Preserve each device's local Split B settings unless the user explicitly enables a separate “swap B settings” option; default is to exchange the break selection only.
- Show a clear owner/source label before and after the exchange, and a short confirmation on both screens. The persistent header LINK indicator remains visible.
- Asset identity must be stable (pack ID + asset ID or equivalent), never a transient bank index.
- If the other device's Break B is not installed locally, offer **RECEIVE BREAK** as part of the swap flow. Transfer and verify the actual break before preparing the atomic swap; do not commit either side until both devices have a valid local copy and both are ready.
- Add an explicit **SHARE BREAK** action in the remote break browser. The sender publishes the break's metadata and payload; the receiver reviews the bank-2 contents and explicitly confirms replacing the whole bank before any erase.
- Transfer the break's audio and required break metadata (slice/role map and relevant per-break settings) as a bounded, versioned asset package. Prefer the existing pack/chunk representation where it can be safely reused; do not invent a second incompatible break format. The transfer protocol needs BEGIN / CHUNK / ACK / RESUME / VERIFY / COMMIT / ABORT semantics, a stable transfer ID, total length, chunk offsets, and end-to-end integrity check. Retry lost chunks and resume from the last acknowledged offset while the current receiver session and partial bank contents remain valid; do not promise resume after power loss or a receiver reboot.
- Keep bulk transfer off the real-time clock/trigger path. Chunk and throttle writes; audio rendering and MIDI clock must retain priority. Never write directly over the currently playing asset.
- **First implementation storage policy (approved):** use bank 2 (92 KiB) as a LINK-managed shared-break area and preserve bank 1 (252 KiB) untouched. Bank 2 is a whole-bank install target, not a per-break slot. Before receiving, show the current bank-2 contents and require the user to confirm clearing/replacing *all* of them. Never erase bank 2 silently, and never modify the sender's source pack.
- A single maximum-size break fits in bank 2 (approximately 53 KiB of ADPCM plus its descriptor/package, subject to exact package validation). The receiver must reject any package that exceeds bank-2 capacity or violates the XDATA1 reserved-byte rules.
- **Failure limitation:** the existing flash writer erases the destination bank at BEGIN. A disconnect, cancellation, checksum failure or power loss after erase can leave bank 2 empty/invalid. Bank 1 remains intact, but the previous bank-2 contents are not rollback-safe. Do not describe this as atomic replacement or promise that the old bank-2 content survives an interrupted install. A future journal/second staging area would be required for that guarantee.
- Preserve source/owner metadata so the receiver can identify who shared the break. The installed copy is local and remains playable after LINK disconnects.
- Once the asset exists on both devices, the atomic Break B exchange proceeds at the agreed quantized boundary. If transfer or install fails, neither device changes its Break B selection.

## 9. Disconnect and recovery

- Mark a peer offline after a bounded timeout; keep its assignments visibly unavailable rather than silently reassigning them.
- On reconnect, exchange CAPS and refresh catalogues; reconcile assignments by stable IDs and revisions.
- A stale PAD_RELEASE must not release a newer trigger; use event sequence numbers.
- If the lead disappears, followers stop accepting session tempo updates and follow the existing safe clock-loss behavior. Do not elect a new lead mid-bar without a defined handover protocol.
- Explicitly clear remote assignments only after user confirmation or a deliberate clear action.

## 10. Implementation phases

### Phase A — protocol foundation (two physical devices)

- Versioned session message encoder/decoder and strict parser tests.
- Numeric BPM publication and follower display.
- Per-device manual latency compensation, persisted by peer ID.
- PING/PONG diagnostics and reconnect-safe session revisions.
- Preserve existing MIDI clock / transport forwarding and loop prevention.

### Phase B — remote catalogue and break selection (two physical devices)

- Metadata-only catalog request/page/response.
- Remote break selection with NOW / BEAT / BAR and ACK/NACK.
- UI clearly separates YOUR BREAKS from each named follower.

### Phase C — remote layer pads and shared Split B (two physical devices)

- Publish layer metadata, assign remote assets to pads, owner-labelled pad UI.
- Trigger/release with velocity, event sequencing and disconnect behavior.
- Add persistent header LINK state on every page.
- Add explicit break sharing/receiving with resumable, integrity-checked bulk transfer, user-selected destination and safe staged installation.
- Add atomic Split B exchange: if the peer's selected Break B is missing locally, offer to receive/install it first; only after both local copies are verified do both devices adopt the other's Break B at a quantized boundary.
- Handle storage with an explicit bank-2 replacement prompt naming all affected content; preserve bank 1, but clearly warn that bank 2 is not rollback-safe once erased.
- Tests proving local pads/content cannot be confused with remote content and failed swaps leave both devices unchanged.

## 11. Acceptance

- Host tests cover malformed/truncated messages, checksum, stale sequence, version mismatch, BPM revisions, latency sign/range, clock-loop prevention, catalog paging, remote break ACK/NACK, pad owner identity, trigger/release ordering and disconnect/reconnect.
- Existing MIDI clock, transport, link and layer suites stay green.
- Firmware image, RAM and pool budgets are reported; no double precision, 64-bit division, allocation or blocking in the render.
- Two physical FM-1s prove BPM changes, compensation direction, break selection and remote layer triggering. Record the exact firmware SHA and device evidence in `docs/HARDWARE_CHECK.md`.
- All linked features are tested with exactly two physical FM-1s; no multi-device acceptance target exists.

## 12. Transport feasibility

See `docs/BLE_MULTI_CONNECTION_AUDIT.md`. Decision: preserve the existing one-to-one transport. Multi-follower, daisy-chain and lead-to-many topologies are out of product scope.

## 13. UX rules

- The lead screen always labels local content `YOU` and remote content with the single linked device's stable name.
- A compact LINK state indicator remains visible in the header on every screen and page.
- A remote asset never appears as a local break or local layer until the user explicitly installs a verified local copy.
- Show follower online/offline and sync status independently.
- Display received BPM, configured compensation and measured RTT as distinct values.
- No new synth/sequencer subsystem; this is a control and collaboration layer over existing breaks, layers and pads.

## 14. Pairing UX (8 Dec 2026)

LINK is a deliberate two-device pairing flow, not a configurable Bluetooth manager.

- Opening LINK shows an animated discovery state. Discovery never connects automatically.
- When one Choppah is found, show one prominent device card and one action: **Link** (SEL).
- The receiving FM-1 interrupts to show the incoming device and asks for explicit approval (SEL). HOME declines. Approval is only permission to establish the non-destructive link; it does not authorize pack or bank installation.
- After approval, show one clear linked-device state. Do not expose device-row selection, role, AUTO-reconnect or other pairing configuration in the normal flow.
- If no device is found, show a distinct **No Choppahs found** state and a retry action.
- Keep the scope at exactly two FM-1s. Do not connect on discovery or silently reconnect to a remembered device.
- The discovery, incoming-request, connecting, linked and not-found states must be visually distinct and use the existing CHOPPAH visual language rather than debug-style device lists.

The receiver's separate confirmation before replacing bank 2 remains mandatory. Pairing approval must never authorize destructive installation.
