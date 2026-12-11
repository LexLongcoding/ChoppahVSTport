#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# A theme previewed (PT-004, issue #23) in the host simulator, as the builder sends it (fm1link.js previewTheme, chpk.js
# themeBytes): SysEx THEME puts the screen in it at once, over the built-in look and over a pack's own; THEME {} brings
# the pack's (or the factory's) back; a pack sent ends a preview; nothing of it is saved (a reboot: the pack's). The
# screen is shot in each, and its colours checked where the firmware keeps them (th_bg, pal_hi). Needs ./build.sh --host.
#   tests/theme_preview.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/theme_preview
mkdir -p "$O" app/build/scenarios
C=breaks/classics
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" $C/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" > "$O/themes.txt" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const own = { bg: "#102030", panel: "#203040", text: "#c0c8d0", dim: "#506070", hi: "#40e0ff", mid: "#8090a0", wave: "#ffffff", warn: "#ff3030" };
const acid = { bg: "#000000", panel: "#1a2a10", text: "#b0d090", dim: "#405030", hi: "#a0ff00", mid: "#70a050", wave: "#c0ff40", warn: "#ff4040" };
const meta = { id: P.uuid(), name: "THEMED", author: "CI", theme: own, slots: [{}] };
const [b1] = P.deviceBanks(bk.slots, 2, meta, {});
writeFileSync(`${o}/p1.bin`, b1);
const w = (b, i) => b[2 * i] | b[2 * i + 1] << 8, hex = (b) => [...b].map((x) => x.toString(16).padStart(2, "0")).join("");
const a = P.themeBytes(acid), p = P.themeBytes(own);
console.log(hex(a), w(a, 0), w(a, 4), w(p, 0), w(p, 4));
N
read TB ABG AHI PBG PHI < "$O/themes.txt"
up() {
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
theme() {  # THEME {16 bytes}, or {} with no argument
python3 - "$@" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
b = bytes.fromhex(sys.argv[1]) if len(sys.argv) > 1 else b""
print("sysex " + c.hexs(c.frame(11, b))); print("wait 100")
P
}
{
printf 'wait 2600\ntap HOME\nwait 300\nexpect th_prev 0\nexpect th_bg 0\nshot tp_factory.png\n'
theme "$TB"
printf 'expect th_prev 1\nexpect th_bg %s\nexpect pal_hi %s\nshot tp_preview.png\n' "$ABG" "$AHI"
theme
printf 'expect th_prev 0\nexpect th_bg 0\n'
up "$O/p1.bin" 1
printf 'wait 2700\ntap HOME\nwait 300\nexpect th_bg %s\nexpect pal_hi %s\nshot tp_pack.png\n' "$PBG" "$PHI"
theme "$TB"
printf 'expect th_prev 1\nexpect th_bg %s\nexpect pal_hi %s\n' "$ABG" "$AHI"
theme
printf 'expect th_prev 0\nexpect th_bg %s\nexpect pal_hi %s\n' "$PBG" "$PHI"
theme "$TB"
printf 'reboot\nwait 2600\nexpect th_prev 0\nexpect th_bg %s\n' "$PBG"
theme "$TB"
up "$O/p1.bin" 1
printf 'wait 2700\nexpect th_prev 0\nexpect th_bg %s\n' "$PBG"
} > "$O/s.txt"
$H "$O/s.txt" app/build/scenarios > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/run.log" && { grep FAIL "$O/run.log"; exit 1; }
cmp -s app/build/scenarios/tp_factory.png app/build/scenarios/tp_preview.png && { echo "the preview drew nothing new"; exit 1; }
echo "theme_preview: THEME over the built-in look and over a pack's, THEM {} the own back, a pack sent and a reboot ending it, the colours where the firmware keeps them"
