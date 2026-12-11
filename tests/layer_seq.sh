#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The layer in the pattern (docs/PRD_LAYER.md LY-040, LY-041, LY-042; issue #21; since 2 Dec 2026 the recorder's,
# docs/PRD.md 8.4) in the host simulator, on layer_controls.sh's pack (two loops, three shots; black keys 1-2 the
# loops, 3-5 the shots): REC and PLAY on ARP record a shot hit and a loop tapped on; played back, the shot fires and
# the loop comes on again where they were played; another pattern without them; SAVE and a reboot keep them.
# Needs ./build.sh --host first.
#   tests/layer_seq.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/layer_seq
mkdir -p "$O" app/build/scenarios
C=breaks/classics
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" $C/lyn_collins_think_about_it.wav 113.78 "P THINK" $C/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const tone = (n, rate, hz, a = 0.5) => P.adpcmEncode(Float32Array.from({ length: n }, (_, i) => a * Math.sin(2 * Math.PI * hz * i / rate)));
const l1 = Math.round(2 * 240 / 113.78 * 11025);
const loops = [{ name: "BASS", rate: 11025, len: l1, bpm: 113.78, bars: 2, quant: "bar", level: 90, data: tone(l1, 11025, 110) },
  { name: "PAD", rate: 11025, len: l1, bpm: 113.78, bars: 2, quant: "bar", level: 70, data: tone(l1, 11025, 330) }];
const sh = (name, n, hz, more = {}) => ({ name, rate: 16000, len: n, data: tone(n, 16000, hz, 0.7), ...more });
const shots = [sh("BOMBA", 8000, 600, { pitch: 2 }), sh("FILL", 30000, 200), sh("GATED", 30000, 900, { mode: "gate" })];
const keys = P.fxKeys();
keys[0] = { kind: "loop", index: 0 }; keys[1] = { kind: "loop", index: 1 };
keys[2] = { kind: "shot", index: 0 }; keys[3] = { kind: "shot", index: 1 }; keys[4] = { kind: "shot", index: 2 };
for (const [name, id] of [["a", P.uuid()], ["b", P.uuid()]]) {
  const meta = { id, name: "LAYER " + name.toUpperCase(), author: "CI", slots: [{}, {}] };
  const [b1, b2] = P.deviceBanks(bk.slots, 2, meta, { loopChunk: P.loopChunk(loops), shotChunk: P.shotChunk(shots),
    padsChunk: P.padsChunk(P.factoryPads()), keysChunk: P.keysChunk(keys) });
  writeFileSync(`${o}/${name}1.bin`, b1); if (b2) writeFileSync(`${o}/${name}2.bin`, b2);
}
N
up() {  # a bank image -> its upload frames
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
{
printf 'wait 2600\ntap HOME\nwait 300\n'
up "$O/a1.bin" 1; [ -f "$O/a2.bin" ] && up "$O/a2.bin" 2
cat <<S
expect ly_nl 2
expect ly_ns 3
wait 2700
expect page 3
expect gpage 6
tap ARP
wait 200
expect page 9
tap REC
wait 100
expect ly_starts 0
tap PLAY
wait 100
expect rec_on 1
wait 200
key b2 down
wait 40
key b2 up
wait 100
expect ly_starts 1
wait 200
key b1 down
wait 40
key b1 up
wait 2600
expect ly_on >1
tap REC
wait 100
expect rec_on 0
tap PLAY
wait 600
expect ly_on 0
expect pattern 0
expect pat_evs >3
tap PLAY
wait 100
expect rp_on 1
wait 300
expect ly_starts 2
wait 2700
expect ly_on >1
tap PLAY
wait 300
expect pattern 1
tap SEQ
wait 100
turn PRESET 1 10
wait 100
expect pat_evs 0
turn PRESET -2 10
wait 100
expect pattern 0
expect pat_evs >3
tap SAVE
wait 600
reboot
wait 2600
expect pat_evs >3
S
} > "$O/s.txt"
$H "$O/s.txt" app/build/scenarios > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/run.log" && { grep FAIL "$O/run.log"; exit 1; }
echo "layer_seq: REC recording a shot hit and a loop tapped on, played back where they were played, another pattern without them, SAVE and a reboot keeping them"
