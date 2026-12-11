#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The builder's theme preview (PT-004, issue #23): breaks.html in Chrome with the stand-in FM-1 (fake_fm1.js) and a stub
# emulator port (tests/page_theme/emu_stub.js at emu/parts/port_client.js). The theme goes to the emulator as the page
# opens and to the FM-1 as it connects, follows a preset and a colour picked (the THEM record the pack writes, chpk.js
# themeBytes), and unticking gives both their own back; an FM-1 before INFO 6 is told nothing and the page says so; the
# pack file doesn't move with the preview. Needs node and Chrome (puppeteer-core as tests/page_send.sh installs it).
#   tests/page_theme.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/page_theme
P=app/build/page_send
mkdir -p "$O/www/emu/parts" "$P"
[ -d "$P/node_modules/puppeteer-core" ] || (cd "$P" && npm init -y >/dev/null && npm i --silent puppeteer-core@23)
ln -sfn "$(pwd)/$P/node_modules" "$O/node_modules"
cp tests/page_theme/run.js tests/page_send/fake_fm1.js "$O/"
mkdir -p "$O/www/breaks"
cp app/site/*.html app/site/*.js app/site/*.css "$O/www/breaks/" 2>/dev/null || true
cp tests/page_theme/emu_stub.js "$O/www/emu/parts/port_client.js"
[ -f "$O/pack.chb" ] || python3 tools/cu_frames.py --out "$O/pack.chb" breaks/classics/the_winstons_amen_brother.wav 141.82 AMEN > /dev/null
PORT=8771
python3 -m http.server $PORT -d "$O/www" >/dev/null 2>&1 &
SRV=$!
trap 'kill $SRV' EXIT
sleep 1
R6=$(node "$O/run.js" "http://localhost:$PORT/breaks/breaks.html" 6 "$(pwd)/$O/pack.chb")
R5=$(node "$O/run.js" "http://localhost:$PORT/breaks/breaks.html" 5 "$(pwd)/$O/pack.chb")
python3 - "$R6" "$R5" <<'P'
import json, sys
r6, r5 = json.loads(sys.argv[1]), json.loads(sys.argv[2])
bad = []
for r in (r6, r5):
    if "error" in r: print("FAIL", r["error"]); sys.exit(1)
s = {x["what"]: x for x in r6["steps"]}
if s["loaded"]["emu"] != s["loaded"]["want"]: bad.append("the emulator gets the theme as the page opens")
for k in ("connected", "ACID", "hi picked"):
    if s[k]["fm1"] != s[k]["want"] or s[k]["emu"] != s[k]["want"]: bad.append(f"{k}: the FM-1 and the emulator in it")
if s["ACID"]["want"] == s["connected"]["want"] or s["hi picked"]["want"] == s["ACID"]["want"]: bad.append("the theme changed")
if s["unticked"]["fm1"] is not None or s["unticked"]["emu"] != []: bad.append("unticked: THEME {} to both")
if "FM-1" not in s["connected"]["state"] or "emulator" not in s["connected"]["state"]: bad.append("it says where: " + s["connected"]["state"])
if not r6["export_same_untick"]: bad.append("the pack file moved with the preview")
t = {x["what"]: x for x in r5["steps"]}
if t["ACID"]["fm1"] != "none" or t["ACID"]["emu"] != t["ACID"]["want"]: bad.append("INFO 5: the FM-1 told nothing, the emulator still")
if "update" not in t["connected"]["state"]: bad.append("INFO 5: the page says to update: " + t["connected"]["state"])
for b in bad: print("FAIL", b)
if bad: sys.exit(1)
print("page_theme: the theme previewed on the emulator and the FM-1 as it opens, connects, takes a preset and a colour; unticked, their own back; a 1.9 told nothing (and the page says so); the pack file unmoved")
P
