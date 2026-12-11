#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# A pack's sound and patterns (INFO 13, docs/PRD_PACKS.md §3.5) in the host simulator. A fresh FM-1 gives its sound
# (GETSND: the FX chain, the slices); the test changes it (a DELAY in the chain's first slot, a BAND GATE in its fifth, the first key two slices
# long and down 5, the second slice an ECHO, the chain wetter) and builds a pack with it and the recorder's patterns
# (tests/recorder.sh's take: PATN). Onto another fresh FM-1: as the pack comes in, its chain, slices and patterns are
# the FM-1's (GETSND and GETREC read back what the pack carried, PLAY plays the take); after a reboot too. A pack
# without them leaves the FM-1's own.
# Needs ./build.sh --host first (and runs tests/recorder.sh when its recordings aren't there).
#   tests/pack_sound.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/pack_sound
H=app/build/host/choppah_host
C=breaks/classics
mkdir -p "$O"
[ -f app/build/recorder/rec.img ] || tests/recorder.sh > /dev/null
get() {   # GETSND (15) of the whole sound, GETREC (12) of the recordings: script lines
python3 - <<'P'
def pack7(b):
    o = []
    for i in range(0, len(b), 7):
        g = b[i:i + 7]; hi = 0
        for j, v in enumerate(g): hi |= (v >> 7) << j
        o += [hi] + [v & 0x7F for v in g]
    return o
u32 = lambda v: [v & 255, v >> 8 & 255, v >> 16 & 255, v >> 24 & 255]
def fr(cmd, d): print("sysex " + " ".join("%02X" % x for x in [0xF0, 0x7D, 0x43, 0x48, cmd] + pack7(d) + [0xF7])); print("wait 5")
for off in range(0, 1400, 256): fr(15, u32(off) + u32(min(256, 1400 - off)))
for off in range(0, 272 + 7664, 256): fr(12, u32(off) + u32(min(256, 272 + 7664 - off)))
P
}
read() {   # a sysex log -> the sound (1400 B, INFO 13) and the recordings' image
python3 - "$1" "$2" "$3" <<'P'
import sys
raw = open(sys.argv[1], "rb").read(); snd = bytearray(1400); img = bytearray(272 + 7664); i = 0
def unpack7(p):
    o = []
    for k in range(0, len(p), 8):
        for j in range(1, 8):
            if k + j < len(p): o.append(p[k + j] | ((p[k] >> (j - 1)) & 1) << 7)
    return o
while True:
    a = raw.find(b"\xF0\x7D\x43\x48", i)
    if a < 0: break
    b = raw.find(b"\xF7", a); c = raw[a + 4]; i = b
    if c not in (0x4F, 0x4C) or raw[a + 5] != 0: continue
    d = unpack7(raw[a + 6:b]); off = d[0] | d[1] << 8 | d[2] << 16 | d[3] << 24
    (snd if c == 0x4F else img)[off:off + len(d) - 4] = bytes(d[4:])
nev = int.from_bytes(img[4:8], "little")
open(sys.argv[2], "wb").write(snd); open(sys.argv[3], "wb").write(img[:272 + 4 * nev])
P
}
up() {  # a bank image -> its upload frames
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
# 1. a fresh FM-1's sound
{ echo "wait 2600"; echo "sysex_log $O/a.log"; get; echo "wait 200"; } > "$O/a.txt"
$H "$O/a.txt" "$O" > "$O/a.out" 2>&1 || { grep -E "FAIL|host:" "$O/a.out"; exit 1; }
read "$O/a.log" "$O/fresh.snd" "$O/fresh.rec"
# 2. the pack: the sound changed, the take's patterns; and one without them
python3 tools/cu_frames.py --out "$O/v1.bin" $C/the_winstons_amen_brother.wav 136.9 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const { fxch, slce } = P.soundChunks(new Uint8Array(readFileSync(`${o}/fresh.snd`)));
const fx = P.readFxChain(fxch), sl = P.readSlices(slce);
const fx2 = P.fxChainChunk({ slots: [{ type: 9, on: 1, mix: 0.4 }, {}, {}, {}, { type: 14, on: 1, mix: 0.6 }], wet: 0.7 }, fxch);   /* (slot 5: BAND GATE) */
const sl2 = P.slicesChunk({ keys: [{ len: 4, pitch: -5 }], slicefx: [{}, { type: "ECHO", amount: 40 }] }, slce);
const patn = P.patternsChunk(new Uint8Array(readFileSync("app/build/recorder/rec.img")));
const meta = { id: P.uuid(), name: "SOUND PACK", author: "TEST", slots: [{}] };
const pk = P.parsePack(P.buildPack({ meta, bank: P.buildBank(bk.slots), fxchChunk: fx2, slceChunk: sl2, patnChunk: patn }));
const [b1] = P.installImages(pk, 13);
writeFileSync(`${o}/b1.bin`, b1); writeFileSync(`${o}/want.snd`, new Uint8Array([...fx2.subarray(0, 852), ...sl2, ...fx2.subarray(852)])); writeFileSync(`${o}/want.rec`, patn);
const bare = P.parsePack(P.buildPack({ meta: { ...meta, id: P.uuid(), name: "BARE PACK" }, bank: P.buildBank(bk.slots) }));
writeFileSync(`${o}/bare.bin`, P.installImages(bare, 13)[0]);
console.log(`pack_sound: fresh chain ${fx.slots.map((s) => s.name).join(" ")}, key 1 ${sl.keys[0].slices} slice(s); the pack's: DELAY first, BAND GATE fifth, key 1 2 slices -5`);
N
# 3. onto another fresh FM-1: as it comes in, the pack's; played; a reboot; then a pack without them
{
printf 'wait 2600\n'
up "$O/b1.bin" 1
cat <<S
expect n_user 1
expect fx1_type 9
expect klen0 4
expect pat_evs >20
wait 2700
shot ps_pack.png
tap FX
wait 200
shot ps_fx.png
tap EDIT
wait 200
expect page 4
shot ps_take.png
tap HOME
wait 200
tap PLAY
wait 60
expect rp_on 1
wait 1500
tap PLAY
wait 200
sysex_log $O/b.log
S
get
cat <<S
wait 200
reboot
wait 2600
expect fx1_type 9
expect klen0 4
expect pat_evs >20
sysex_log $O/c.log
S
get
echo "wait 200"
up "$O/bare.bin" 1
cat <<S
expect n_user 1
expect fx1_type 9
expect pat_evs >20
S
} > "$O/b.txt"
$H "$O/b.txt" "$O" > "$O/b.out" 2>&1 || { grep -E "FAIL|host:" "$O/b.out"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/b.out" && { grep FAIL "$O/b.out"; exit 1; }
for x in b c; do
  read "$O/$x.log" "$O/$x.snd" "$O/$x.rec"
  cmp -s "$O/$x.snd" "$O/want.snd" || { echo "pack_sound: GETSND ($x) isn't the pack's sound"; exit 1; }
  cmp -s "$O/$x.rec" "$O/want.rec" || { echo "pack_sound: GETREC ($x) isn't the pack's patterns"; exit 1; }
done
echo "pack_sound: a pack's FX chain, slices and patterns are the FM-1's as it comes in (and after a reboot); a pack without them leaves them"
