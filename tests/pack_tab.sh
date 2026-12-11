#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# GLO > PACK (docs/PRD_LAYER.md 3.4a) in the host simulator: a pack with two themes, two loops (the overlay as L1),
# shots and its own pads comes in. When "PACK LOADED" goes, GLO shows PACK; ARP remains on its performance page.
# The pack is on: its overlay plays
# from PLAY with no key (L1's AUTO), and its theme, pads and overlay stay on under a built-in break too. K2 picks its
# second theme, K1 turns the whole pack off (the FM-1's own colours and pads, no layer) and on again, and both are
# kept through SAVE and a reboot. GLO opens PACK; its SELECT stops at the last pack item. ARP SELECT walks keys.
# Needs ./build.sh --host first.
#   tests/pack_tab.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/pack_tab
mkdir -p "$O"
C=breaks/classics
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" $C/lyn_collins_think_about_it.wav 113.78 "P THINK" $C/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const tone = (n, rate, hz, a = 0.5) => P.adpcmEncode(Float32Array.from({ length: n }, (_, i) => a * Math.sin(2 * Math.PI * hz * i / rate)));
const ovLen = Math.round(4 * 240 / 113.78 * 11025), l2 = Math.round(2 * 240 / 113.78 * 11025);
const ov = { rate: 11025, len: ovLen, bpm: 113.78, bars: 4, data: tone(ovLen, 11025, 110) };
const loops = [{ name: "BASS", rate: 11025, len: ovLen, bpm: 113.78, bars: 4, quant: "bar" },
  { name: "PAD", rate: 11025, len: l2, bpm: 113.78, bars: 2, quant: "bar", data: tone(l2, 11025, 330) }];
const shots = [{ name: "BOMBA", rate: 16000, len: 8000, data: tone(8000, 16000, 600, 0.7) }];
const pads = P.factoryPads(); pads[0] = { ...P.padDefaults(8), mix: 0.6 };
const themes = [
  { name: "RAGGA", bg: "#0a1a0a", panel: "#16301a", text: "#e8f0d8", dim: "#4a6a40", hi: "#ffd21e", mid: "#e83a1e", wave: "#3cc84a", warn: "#ff3a1e" },
  { name: "NIGHT", bg: "#05050f", panel: "#141430", text: "#c8c8f0", dim: "#40406a", hi: "#7ad0ff", mid: "#b46aff", wave: "#7ad0ff", warn: "#ff6a8a" }];
const meta = { id: P.uuid(), name: "RAGGA JUNGLE", author: "SELECTAH", slots: [{}, {}], themes };
const [b1, b2] = P.deviceBanks(bk.slots, 2, meta, { overlay: ov, loopChunk: P.loopChunk(loops, true),
  shotChunk: P.shotChunk(shots), padsChunk: P.padsChunk(pads), keysChunk: P.keysChunk(P.defaultKeys(loops.length, shots.length)) });
writeFileSync(`${o}/b1.bin`, b1); if (b2) writeFileSync(`${o}/b2.bin`, b2);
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
up "$O/b1.bin" 1; [ -f "$O/b2.bin" ] && up "$O/b2.bin" 2
cat <<S
expect n_user 2
expect ly_nl 2
expect pk_themes 2
wait 2700
expect page 3
expect gpage 6
expect pk_on 1
expect pk_theme 0
expect th_pack 1
tap PLAY
wait 2300
expect ly_on 1
expect ov_loud 1
tap HOME
wait 200
turn ALGO 1
turn ALGO 1
wait 400
expect brk 2
expect th_pack 1
expect ly_pads 1
expect ly_on 1
# Split composition must not bypass the installed pack's theme, pads or overlay.
tap HOME
wait 200
expect page 10
turn K1 1 10
wait 500
expect split 1
expect th_pack 1
expect ly_pads 1
expect ly_nl 2
turn K1 -1 10
wait 500
expect split 0
expect th_pack 1
expect ly_pads 1
expect ly_nl 2
# HOME exposes LOOP for a pack break, but skips it for a built-in break.
tap HOME
wait 100
tap HOME
wait 100
expect page 0
turn ALGO -2
wait 300
expect brk 0
tap HOME
wait 100
tap HOME
wait 100
turn SELECT 1
wait 100
expect page 7
turn ALGO 2
wait 300
expect brk 2
expect page 0
tap HOME
wait 100
tap HOME
wait 100
tap HOME
wait 100
expect page 0
turn SELECT 1
wait 100
expect page 10
turn SELECT 2
wait 100
expect page 1
turn SELECT 1
wait 100
expect page 1
tap HOME
wait 100
tap ARP
wait 200
expect pk_on 1
expect th_pack 1
tap PLAY
wait 300
tap ARP
wait 200
expect page 9
tap GLO
wait 100
tap GLO
wait 100
tap GLO
wait 100
tap GLO
wait 200
expect page 3
expect gpage 6
turn K2 1
wait 200
expect pk_theme 1
expect th_pack 1
turn K1 -1
wait 200
expect pk_on 0
expect th_pack 0
expect ly_nl 0
expect ly_pads 0
tap PLAY
wait 2300
expect ly_on 0
tap PLAY
wait 200
turn K1 1
wait 200
expect pk_on 1
expect th_pack 1
expect ly_nl 2
turn K1 -1
wait 200
tap SAVE
wait 500
reboot
wait 2600
tap HOME
wait 300
expect pk_on 0
expect pk_theme 1
expect th_pack 0
tap HOME
wait 200
tap GLO
wait 100
tap GLO
wait 100
tap GLO
wait 100
tap GLO
wait 200
expect page 3
expect gpage 6
turn K1 1
wait 200
expect pk_on 1
expect pk_theme 1
expect th_pack 1
wait 1500
shot pack_tab.png
# GLO > PACK is an accordion (PRD_LAYER 3.4a): SELECT walks every item of the sections the pack brings (PACK,
# THEMES 2, LOOPS 2, SHOTS 1, FX PADS 11, SLICES 16); SEL + SELECT changes an item's part; K1-K4 edit the item.
turn SELECT 1
wait 100
expect pk_section 1
expect pk_item 0
turn K1 1
wait 100
expect pk_theme 0
expect th_pack 1
turn SELECT 1
wait 100
expect pk_section 1
expect pk_item 1
turn SELECT 1
wait 100
expect pk_section 2
expect pk_item 0
tap PLAY
wait 300
shot pack_tab_loops.png
tap PLAY
turn SELECT 2
wait 100
expect pk_section 3
turn SELECT 4
wait 100
expect pk_section 4
expect pk_item 3
shot pack_tab_pads.png
turn SELECT 8
wait 100
expect pk_section 5
expect pk_item 0
turn SELECT 4
wait 100
expect pk_item 4
shot pack_tab_slices.png
turn SELECT 11
wait 100
expect page 3
expect gpage 6
expect pk_item 15
turn SELECT 1
wait 100
expect pk_item 15
tap ARP
wait 100
expect page 9
# ARP keeps its key focus across page changes; choose key 1 before checking SELECT's wrap.
key b0 down
wait 40
key b0 up
wait 100
expect arp_key 0
turn SELECT -1
wait 100
expect arp_key 10
turn SELECT 1
wait 100
expect arp_key 0

# The page guide starts on the active-pack ARP page, follows navigation and closes in place.
press SEL
tap ENV
release SEL
wait 100
expect guide_page 9
expect page 9
tap GLO
wait 100
expect guide_page 3
tap ARP
wait 100
expect guide_page 9
press SEL
tap ENV
release SEL
wait 100
expect guide_page -1
expect page 9
expect arp_kind 1
expect pk_on 1
S
} > "$O/s.txt"
$H "$O/s.txt" app/build/scenarios > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/run.log" && { grep FAIL "$O/run.log"; exit 1; }
echo "pack_tab: a pack with two themes comes in to GLO > PACK; the pack accordion and settings stay there, ARP remains the performance page; SAVE and reboot keep its theme and active state"
