#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The pack builder in Chrome: a made-up track is analysed, cut into a pack, overlaid, exported and imported again.
# The emulator port is stubbed just as in page_theme.sh; the real emulator is covered by the firmware/web build.
# Needs node and Chrome (CHROME=path); puppeteer-core is shared with tests/page_send.sh.
set -e
cd "$(dirname "$0")/.."
O=app/build/page_pack
P=app/build/page_send
mkdir -p "$O/www/breaks" "$O/www/emu/parts" "$P"
[ -d "$P/node_modules/puppeteer-core" ] || (cd "$P" && npm init -y >/dev/null && npm i --silent puppeteer-core@23)
ln -sfn "$(pwd)/$P/node_modules" "$O/node_modules"
cp tests/page_pack/run.mjs "$O/page_pack.mjs"
cp app/site/*.html app/site/*.js app/site/*.css "$O/www/breaks/" 2>/dev/null || true
cp tests/page_theme/emu_stub.js "$O/www/emu/parts/port_client.js"
python3 - "$O/track.wav" <<'P'
import sys, math, struct
sys.path.insert(0, "tools")
import prep_breaks as pb
x, rate = pb.read_wav("breaks/classics/james_brown_funky_drummer.wav")
intro, outro = int(3.37 * rate), int(4 * rate)
n = intro + 2 * len(x) + outro
y = [0.08 * (math.sin(2 * math.pi * 220 * i / rate) + math.sin(2 * math.pi * 277.2 * i / rate) + math.sin(2 * math.pi * 329.6 * i / rate)) for i in range(n)]
for k in range(2):
    for i, v in enumerate(x): y[intro + k * len(x) + i] += v
pcm = b"".join(struct.pack("<h", max(-32768, min(32767, int(v * 32767)))) for v in y)
with open(sys.argv[1], "wb") as f:
    f.write(b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, 2 * rate, 2, 16) + b"data" + struct.pack("<I", len(pcm)) + pcm)
P
PORT=8768
python3 -m http.server "$PORT" -d "$O/www" >/dev/null 2>&1 &
SRV=$!
trap 'kill "$SRV"' EXIT
sleep 1
R=$(node "$O/page_pack.mjs" "http://localhost:$PORT/breaks/breaks.html" "$(pwd)/$O/track.wav" || true)
echo "$R"
echo "$R" | grep -q '"ok":true' && echo "page_pack: a track found, cut, an overlay, the pack out and back in" || { echo "page_pack: FAILED"; exit 1; }
