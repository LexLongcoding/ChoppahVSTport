# BLE multi-connection feasibility audit

**Date:** 7 Dec 2026  
**Scope:** Choppah's pinned fm1-base submodule and publicly available FM-1 firmware implementations.  
**Result:** Choppah's current BLE stack is definitively single-connection. The FM-1 radio is not limited to one connection by hardware: another FM-1 firmware demonstrates simultaneous peripheral + central links using the JieLi stack. That does not demonstrate multiple central links or a lead with several direct followers.

## 1. What Choppah actually builds

`app/fm1.toml` selects:

```toml
ble = true
ble_stack = "own"
ble_central = 3
```

The `base` submodule is pinned to `charlesvestal/fm1-base@c8e05997ce970875038156d2bbd69e712eac1543`.

This means Choppah is **not using JieLi's Bluetooth stack**. It uses fm1-base's own BLE implementation, with central mode enabled for the LINK page.

## 2. Source-level reason for the one-link limit

At the pinned base revision:

- `bt/ble/ble_ll.c` describes itself as a link layer for **one connection** and stores the entire link state in one static `bll` structure. Its state is a single enum: OFF, ADV, CONN, SCAN or INIT.
- `bt/ble/ble_ll_central.c` shares that same `bll` state. Starting a scan stops advertising; initiating and connected states occupy the same state machine.
- `device/bt_own.c` documents the radio as one link at a time: either the computer's peripheral link or the device's central link. Its `own_role` is a single value, and `ble_midi_connected(link)` exposes only the active role.
- `device/bt_own_central.c` independently documents that a central device connection prevents a computer from connecting to the FM-1.

This is not a missing Choppah UI feature or a setting that can be enabled. The base stack has one link-layer context. Supporting multiple connections in this stack requires a real multi-connection link-layer and radio-event scheduler, plus per-connection host/GATT/MIDI state. It is not a safe small patch.

## 3. What other FM-1 firmware proves

[MIDIMON](https://github.com/ignis32/midimonitor_fm1) has a physical-FM-1 implementation that runs BLE peripheral and central roles in parallel. Its `app/fm1.toml` enables `ble = true` and `ble_central = true` without selecting `ble_stack = "own"`; it also carries patches against fm1-base.

This proves the FM-1 radio can support at least a peripheral link and a central link concurrently under a different stack configuration. It does **not** prove that the stack supports multiple peripheral connections, multiple central connections, or an arbitrary number of peers.

## 4. Implications for LINK SESSION

There are three distinct targets:

1. **One-to-one:** already possible with Choppah's own stack, one peer total.
2. **Three-device daisy chain:** each middle device needs an upstream peripheral connection and a downstream central connection at the same time. MIDIMON demonstrates that this role combination is possible on the FM-1 with a different stack. Choppah's current own stack cannot do it.
3. **Lead-to-many star:** the lead needs multiple simultaneous peripheral connections. No evidence found that the available alternative stack supports this on the FM-1. Do not promise this topology.

## 5. Recommended technical path

- Do not attempt to turn the current `bll` singleton into a multi-link stack as a quick feature patch.
- Prototype a separate **two-link daisy-chain build** using the same non-own/JieLi stack configuration and the MIDIMON precedent. First prove one device can maintain both roles and route MIDI clock/transport without drops.
- Measure flash, RAM, CPU/IRQ load, connection intervals and clock jitter on physical devices before considering migration into Choppah.
- Choppah's recorded image budget is tight: the latest notes in `CLAUDE.md` report about 24 KB free at the 6 Dec build. fm1-base's published measurements put its own BLE stack at roughly 41–46 KB incremental flash, while the JieLi-stack BLE build is roughly 124 KB before central mode (central adds about 8 KB). A direct stack switch therefore appears to exceed the current flash headroom by a wide margin; confirm with a real build before making any change.
- If the two-link prototype works but cannot fit, the options are freeing substantial app flash/RAM, a small external BLE coordinator/bridge, or a connectionless broadcast design. Do not simulate disconnect/reconnect hand-offs during playback.

## 6. Decision

**Product scope is limited to exactly two FM-1s.** Keep the current one-to-one Choppah LINK implementation. Do not pursue a daisy-chain, mesh, or lead-to-many topology as part of LINK SESSION. The alternative-stack findings are retained as technical context only; they do not create a roadmap item.
