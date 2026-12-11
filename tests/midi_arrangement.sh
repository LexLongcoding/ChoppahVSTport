#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# MIDI pack playback, transport recovery, routing and malformed chunk acceptance (issue #82).
# Needs ./build.sh --host first.
set -eu
cd "$(dirname "$0")/.."
O=app/build/midi_arrangement
H=app/build/host/choppah_host
mkdir -p "$O" app/build/scenarios
python3 tools/cu_frames.py --out "$O/source.bin" breaks/classics/lyn_collins_think_about_it.wav 113.78 "P MIDI TEST" >/dev/null

node --input-type=module - "$O" <<'NODE'
import { readFileSync, writeFileSync } from "node:fs";
import * as P from "./app/site/chpk.js";
const o = process.argv[2];
const bank = P.readBank(new Uint8Array(readFileSync(`${o}/source.bin`)));
const make = (loop, version = 1) => {
  const meta = { id: P.uuid(), name: "MIDI STATUS", author: "CI", theme: { bg: "#101820", hi: "#33ffcc" }, slots: bank.slots };
  const midi = P.makeMidiChunk([
    { timeMs: 0, status: 0x90, data1: 60, data2: 100, track: 0 },
    { timeMs: loop ? 500 : 2500, status: 0x80, data1: 60, data2: 0, track: 0 }
  ], { loop, durationMs: loop ? 1000 : 3000, tempoUs: 500000 });
  if (version !== 1) new DataView(midi.buffer).setUint16(0, version, true);
  const [b1] = P.deviceBanks(bank.slots, bank.slots.length, meta, { midiChunk: midi });
  return b1;
};
for (const [name, bytes] of [["once", make(false)], ["loop", make(true)], ["invalid", make(false, 2)]])
  writeFileSync(`${o}/${name}.bin`, bytes);
NODE

up() {
  python3 - "$1" "$2" <<'PY'
import sys
sys.path.insert(0, "tools")
import cu_frames as c
for kind, frame in c.frames(open(sys.argv[1], "rb").read(), int(sys.argv[2])):
    print("sysex " + c.hexs(frame))
    print("wait 20" if kind == "data" else "wait 200")
PY
}

{
  printf 'wait 2600\ntap GLO\nwait 100\nexpect gpage 0\nexpect midi_present 0\n'
  up "$O/once.bin" 1
  cat <<'SCENARIO'
wait 150
expect midi_present 1
expect midi_invalid 0
expect midi_tracks 1
expect midi_run 0
expect midi_dest 11
# The arrangement sends notes even with CHANNEL NOTES / CC / PC masks all off.
tap PLAY
wait 150
expect midi_run 1
expect midi_ev 1
expect_out USB 90 3C 64
# STOP recovers sustained notes and does not leave the MIDI scheduler running.
tap PLAY
wait 80
expect midi_run 0
expect midi_recovered 1
expect_out USB B0 7B 00
# Restart and allow the finite arrangement to end; audio transport remains running.
tap PLAY
wait 3200
expect midi_done 1
expect midi_run 0
expect midi_recovered 1
expect_out USB 80 3C 00
# Pack uploads are stopped-only; stop the transport before replacing this arrangement.
tap PLAY
wait 80
expect midi_run 0
# Select USB then BT; the reported destination follows midi_dest(), not CHANNEL masks.
spin K4 1
wait 80
expect midi_dest 1
spin K4 1
wait 80
expect midi_dest 10
expect midi_bt_ready 0
# Swap to a looping arrangement. The loop stays in the shared transport and never reports DONE.
SCENARIO
  up "$O/loop.bin" 1
  cat <<'SCENARIO'
wait 150
expect midi_present 1
expect midi_invalid 0
expect midi_loop 1
spin K4 -1
wait 80
expect midi_dest 1
tap PLAY
wait 2400
expect midi_run 1
expect midi_done 0
expect midi_ev >0
# Stop first so recovery is sent before the invalid pack replaces the active bank.
tap PLAY
wait 80
expect midi_run 0
expect midi_recovered 1
SCENARIO
  up "$O/invalid.bin" 1
  cat <<'SCENARIO'
wait 150
expect midi_run 0
expect midi_recovered 1
expect midi_present 0
expect midi_invalid 1
# Delete the pack: invalid status must not survive a no-MIDI pack.
sysex F0 7D 43 48 06 F7
wait 200
expect midi_present 0
expect midi_invalid 0
SCENARIO
} > "$O/midi_arrangement.txt"

"$H" "$O/midi_arrangement.txt" app/build/scenarios > "$O/midi_arrangement.log" 2>&1 || {
  cat "$O/midi_arrangement.log"
  exit 1
}
if grep -Eq "EXPECTATIONS FAILED|^FAIL" "$O/midi_arrangement.log"; then
  cat "$O/midi_arrangement.log"
  exit 1
fi
echo "midi_arrangement: status, USB/BT route, mask-independent output, STOP/end/pack-swap recovery, loop and invalid/no-MIDI states"
