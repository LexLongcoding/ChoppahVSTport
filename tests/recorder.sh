#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The recorder (docs/PRD.md 8.4) in the host simulator. tests/scenarios/recorder.txt records a take (slice keys tapped
# and held, a pad, the DJ filter swept) across two patterns and plays it back: the playback must sound as the take
# (take.wav against replay.wav, sample for sample but for the audio block they land on). Then the recordings leave
# over SysEx (GETREC: their image) and go onto a fresh FM-1 (PUTREC, RECDONE), which plays them the same way.
# Needs ./build.sh --host first.
#   tests/recorder.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/recorder
H=app/build/host/choppah_host
mkdir -p "$O"
cmp() {   # two WAVs: the same sound over T seconds (best lag under a block), every quarter second alike
python3 - "$1" "$2" "$3" <<'P'
import sys, wave, struct
def rd(f):
    w = wave.open(f); n = w.getnframes(); ch = w.getnchannels(); sw = w.getsampwidth()
    raw = w.readframes(n); fmt = "<%d%s" % (n * ch, "h" if sw == 2 else "i")
    v = struct.unpack(fmt, raw)
    return [sum(v[i:i + ch]) / ch for i in range(0, len(v), ch)], w.getframerate()
a, r = rd(sys.argv[1]); b, _ = rd(sys.argv[2]); n = int(float(sys.argv[3]) * r)
a = a[:n]
def corr(x, y):
    sxy = sum(p * q for p, q in zip(x, y)); sxx = sum(p * p for p in x); syy = sum(q * q for q in y)
    return sxy / ((sxx * syy) ** 0.5 + 1e-9)
best = max(range(0, 300, 4), key=lambda l: corr(a[::7], b[l:l + n][::7]))
bb = b[best:best + n]; w = r // 4
wins = [corr(a[i:i + w], bb[i:i + w]) for i in range(0, n - w, w)]
c = corr(a, bb)
print("recorder: %s against %s: %.4f (lag %d), worst quarter %.3f" % (sys.argv[1].split("/")[-1], sys.argv[2].split("/")[-1], c, best, min(wins)))
sys.exit(0 if c > 0.99 and min(wins) > 0.95 else 1)
P
}
frames() {   # GETREC of the whole image, or (with a file) PUTREC of it and RECDONE: script lines
python3 - "$@" <<'P'
import sys
def pack7(b):
    o = []
    for i in range(0, len(b), 7):
        g = b[i:i + 7]; hi = 0
        for j, v in enumerate(g): hi |= (v >> 7) << j
        o += [hi] + [v & 0x7F for v in g]
    return o
u32 = lambda v: [v & 255, v >> 8 & 255, v >> 16 & 255, v >> 24 & 255]
def fr(cmd, d): print("sysex " + " ".join("%02X" % x for x in [0xF0, 0x7D, 0x43, 0x48, cmd] + pack7(d) + [0xF7])); print("wait 5")
if len(sys.argv) < 2:
    for off in range(0, 272 + 7664, 256):
        fr(12, u32(off) + u32(min(256, 272 + 7664 - off)))
else:
    img = open(sys.argv[1], "rb").read()
    for off in range(0, len(img), 448):
        fr(13, u32(off) + list(img[off:off + 448]))
    fr(14, [])
P
}
# 1. record, play back, and the recordings out
{ cat tests/scenarios/recorder.txt; echo "sysex_log $O/rec.log"; frames; echo "wait 200"; } > "$O/a.txt"
$H "$O/a.txt" "$O" > "$O/a.log" 2>&1 || { grep -E "FAIL|host:" "$O/a.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/a.log" && { grep FAIL "$O/a.log"; exit 1; }
cmp "$O/take.wav" "$O/replay.wav" 4.2
python3 - "$O/rec.log" "$O/rec.img" <<'P'
import sys
raw = open(sys.argv[1], "rb").read(); img = bytearray(272 + 7664); i = 0
def unpack7(p):
    o = []
    for k in range(0, len(p), 8):
        for j in range(1, 8):
            if k + j < len(p): o.append(p[k + j] | ((p[k] >> (j - 1)) & 1) << 7)
    return o
while True:
    a = raw.find(b"\xF0\x7D\x43\x48\x4C", i)
    if a < 0: break
    b = raw.find(b"\xF7", a); d = unpack7(raw[a + 6:b]); i = b
    off = d[0] | d[1] << 8 | d[2] << 16 | d[3] << 24
    img[off:off + len(d) - 4] = bytes(d[4:])
nev = int.from_bytes(img[4:8], "little")
assert img[:4] == b"PAT2" and 20 < nev < 1916, (img[:4], nev)
open(sys.argv[2], "wb").write(img[:272 + 4 * nev])
print("recorder: GETREC read %d events" % nev)
P
# 2. onto a fresh FM-1: the same take, the same sound
{ echo "wait 2600"; frames "$O/rec.img"; cat <<S
wait 300
expect pattern 0
expect pat_bars 2
expect pat_next_pat 1
expect pat_evs >20
wav replay2.wav
tap PLAY
wait 50
expect rp_on 1
wait 4150
tap PLAY
wavstop
wait 100
reboot
wait 2600
expect pat_evs >20
S
} > "$O/b.txt"
$H "$O/b.txt" "$O" > "$O/b.log" 2>&1 || { grep -E "FAIL|host:" "$O/b.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/b.log" && { grep FAIL "$O/b.log"; exit 1; }
cmp "$O/take.wav" "$O/replay2.wav" 4.2
echo "recorder: a take played back as it was played, here and on another FM-1 (GETREC, PUTREC, RECDONE)"
