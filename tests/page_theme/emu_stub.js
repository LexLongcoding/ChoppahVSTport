/* SPDX-License-Identifier: MPL-2.0 */
/* tests/page_theme.sh: in place of fm1-base's emu/parts/port_client.js, one emulator whose output keeps what it gets
   (window.EMU_SENT): the builder's side of the port, without the emulator itself (tests/emu_install.sh runs that) */
let shared = null;
export function emuAccess() {
  if (shared) return shared;
  const out = { id: "emu-out", name: "CHOPPAH (emulator)", type: "output", state: "connected",
    send(d) { (window.EMU_SENT = window.EMU_SENT || []).push(Array.from(d)); } };
  shared = { inputs: new Map(), outputs: new Map([[out.id, out]]), addEventListener() {}, onstatechange: null };
  return shared;
}
