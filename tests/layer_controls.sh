#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The layer played deeper (docs/PRD_LAYER.md L3, issues #19, #20) in the host simulator, on layer.sh's pack (two
# loops, three shots, its pads, its key map: black keys 1-2 the loops, 3-5 the shots): a loop's GROUP on its MORE part
# (LY-004) and two loops of one group never sounding together; SEL + a loop key restarting it, latched (LY-003); SEL +
# a knob bringing back the pack's value (LY-022); SEL + PRESETS giving a black key another of the pack's loops (LY-021);
# SEL + FX giving an effect pad its TARGET (LY-035); GETSET reading all of it back where chpk.js looks, PUTSET writing
# a loop's level live (LY-039, LY-063); SAVE and a reboot keeping it, and another pack bringing its own (no leak).
# Needs ./build.sh --host first.
#   tests/layer_controls.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/layer_controls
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
gs() {  # GETSET: the layer (1604 + 728 .. 1604 + 1520), 256 bytes a frame
python3 - <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
for off in range(2332, 3124, 256):
    print("sysex " + c.hexs(c.frame(7, off.to_bytes(4, 'little') + min(256, 3124 - off).to_bytes(4, 'little'))))
    print("wait 30")
P
}
putset() {  # PUTSET {offset, bytes}: $1 the GETSET offset, the rest the bytes
python3 - "$@" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
off = int(sys.argv[1]); b = bytes(int(x) for x in sys.argv[2:])
print("sysex " + c.hexs(c.frame(8, off.to_bytes(4, 'little') + b))); print("wait 50")
P
}
{
printf 'wait 2600\ntap HOME\nwait 300\nlisten\n'
up "$O/a1.bin" 1; [ -f "$O/a2.bin" ] && up "$O/a2.bin" 2
cat <<S
expect ly_nl 2
expect ly_ns 3
expect ly_l0_level 90
expect ly_l1_level 70
expect ly_l0_group 0
wait 2700
expect page 3
expect gpage 6
tap ARP
wait 200
expect page 9
key b0 down
wait 40
key b0 up
wait 100
expect arp_kind 1
tap ARP
wait 100
turn K3 1 10
wait 100
expect ly_l0_group 1
turn K3 -1 10
wait 100
expect ly_l0_group 0
tap ARP
wait 100
turn K1 -10 10
wait 100
expect ly_l0_level 70
press SEL
turn K1 1 10
release SEL
wait 100
expect ly_l0_level 90
expect bk_x0 0
press SEL
turn PRESET 1 10
release SEL
wait 100
expect ly_key0 2
expect bk_x0 1
wait 400
said L2 PAD
press SEL
turn PRESET 1 10
release SEL
wait 100
expect ly_key0 0
expect bk_x0 0
press SEL
turn PRESET 1 10
release SEL
wait 100
expect ly_key0 2
key b6 down
wait 40
key b6 up
wait 100
expect pfx6_to 0
press SEL
tap FX
release SEL
wait 100
expect pfx6_to 1
wait 400
said PAD 7 ON LAYER
expect page 9
shot lc_pad_target.png
S
printf 'sysex_log %s/gs.syx\nsysex_out\n' "$PWD/$O"
gs
printf 'wait 100\n'
putset 2344 37
cat <<S
expect ly_l1_level 37
tap GLO
wait 100
tap GLO
wait 100
turn SELECT 1 10
wait 200
expect gpage 3
turn K1 1
wait 100
tap GLO
wait 100
tap GLO
wait 100
wait 200
expect page 3
expect gpage 6
turn SELECT 1
wait 40
expect pk_section 2
turn SELECT -1
wait 40
expect pk_section 0
tap ARP
wait 100
expect page 9
key b0 down
wait 40
key b0 up
wait 40
expect arp_key 0
turn SELECT -1
wait 40
expect arp_key 10
turn SELECT -10
wait 40
expect arp_key 0
turn SELECT 1
wait 100
expect arp_key 1
tap ARP
wait 100
turn K3 -1 10
wait 100
tap ARP
wait 100
# Earlier key-map checks latched both loops; a stop clears those latches before AUTO is checked.
tap PLAY
wait 300
tap PLAY
wait 300
expect ly_on 0
expect ly_lat 0
tap PLAY
wait 500
expect ly_on 1
key b1 down
wait 40
key b1 up
wait 3000
expect ly_on 2
tap ARP
wait 100
turn K3 1 10
wait 100
tap ARP
wait 100
tap PLAY
wait 300
expect ly_on 0
tap PLAY
wait 500
expect ly_on 1
key b1 down
wait 40
key b1 up
wait 3000
expect ly_on 3
press SEL
key b1 down
wait 40
key b1 up
release SEL
wait 100
expect ly_lat 3
tap PLAY
wait 200
tap SAVE
wait 600
reboot
wait 2600
tap HOME
wait 300
expect ly_key0 2
expect ly_l1_level 37
expect pfx6_to 1
S
up "$O/b1.bin" 1; [ -f "$O/b2.bin" ] && up "$O/b2.bin" 2
cat <<S
expect ly_key0 0
expect ly_l1_level 70
expect ly_l0_group 0
expect pfx6_to 0
S
} > "$O/s.txt"
$H "$O/s.txt" app/build/scenarios > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/run.log" && { grep FAIL "$O/run.log"; exit 1; }
python3 - "$O/gs.syx" <<'P'
import sys, struct
raw, out = open(sys.argv[1], "rb").read(), bytearray(4096)
for f in raw.split(b"\xf0")[1:]:
    f = f.split(b"\xf7")[0]
    if f[:4] != bytes([0x7D, 0x43, 0x48, 0x47]) or f[4] != 0:
        continue
    p, u = f[5:], bytearray()
    for i in range(0, len(p), 8):
        u += bytes(p[i + j] | ((p[i] >> (j - 1)) & 1) << 7 for j in range(1, min(8, len(p) - i)))
    off = int.from_bytes(u[:4], "little"); out[off:off + len(u) - 4] = u[4:]
L = out[2332:3124]
assert L[4 + 0] == 90 and L[4 + 6] == 0, f"loop 1: level 90, group A: {list(L[4:12])}"
assert L[12 + 0] == 70, f"loop 2's level 70: {list(L[12:20])}"
assert struct.unpack("b", bytes([L[36 + 4]]))[0] == 2, f"shot 1's pitch +2: {list(L[36:44])}"
assert L[164 + 6 * 20 + 2] == 1, "pad 7 to the LAYER"
assert L[780] == 2 and all(v == 0 for v in L[781:791]), f"black key 1: loop 2 (PRESETS): {list(L[780:791])}"
P
echo "layer_controls: a loop's GROUP on MORE, two of a group never together, SEL + a loop key restarted and latched, SEL + a knob the pack's value back, SEL + PRESETS another of the pack's loops on a key (and back), SEL + FX a pad's TARGET, GETSET reading all of it where chpk.js looks, PUTSET a loop's level live, SAVE and a reboot keeping it, another pack its own"
