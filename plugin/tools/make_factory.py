#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build the plugin's factory break library from breaks/breaks.txt.

Every break in the catalogue (the ones marked * first, in the firmware's order, so MIDI notes 24..35 pick the same
breaks as on the FM-1; then the rest) goes through the firmware's own tools/prep_breaks.py prepare(): the same bars,
the same tempo, the same slice points and the same loudness as the hardware, but kept at 44.1 kHz and as 16-bit PCM
instead of 22.05 kHz IMA ADPCM.

    plugin/tools/make_factory.py OUTDIR [--catalogue breaks/breaks.txt]

OUTDIR gets NN.wav (16-bit mono) for each break and index.txt, one line a break:
    file|name|category|bpm|bars|nslices|slice0,slice1,...,len
Python 3 standard library only. Skips the work when index.txt is newer than the catalogue, the WAVs and this script.
"""
import argparse
import os
import struct
import sys
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import prep_breaks  # noqa: E402  (the firmware's own break preparation)

CATEGORY = {"classics": "CLASSICS", "cw": "CYBERWORM", "huge": "CYBERWORM XL"}
RATE = 44100


def read_catalogue(path):
    starred, rest = [], []
    for n, line in enumerate(Path(path).read_text().splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        f = line.split(None, 5)
        if len(f) < 6 or f[0] not in ("*", "-"):
            raise SystemExit(f"{path}:{n}: expected IN FILE BPM BARS OF NAME")
        item = (f[1], f[2], f[3], f[5].strip())
        (starred if f[0] == "*" else rest).append(item)
    return starred + rest


def write_wav16(path, x):
    pcm = bytearray()
    for v in x:
        s = int(round(max(-1.0, min(1.0, v)) * 32767.0))
        pcm += struct.pack("<h", s)
    hdr = b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVE"
    hdr += b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, RATE, RATE * 2, 2, 16)
    hdr += b"data" + struct.pack("<I", len(pcm))
    Path(path).write_bytes(hdr + bytes(pcm))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", type=Path)
    ap.add_argument("--catalogue", type=Path, default=REPO / "breaks" / "breaks.txt")
    args = ap.parse_args()
    cat = args.catalogue.resolve()
    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    index = out / "index.txt"
    if index.exists():
        t = index.stat().st_mtime
        newer = [p for p in [cat, Path(__file__), REPO / "tools" / "prep_breaks.py"] + list(cat.parent.rglob("*.wav"))
                 if p.stat().st_mtime > t]
        if not newer:
            print("make_factory: up to date")
            return
    prep_breaks.BANK_MAX_LEN = 1 << 30      # (the FM-1's PCM buffer limit: none in the plugin)
    opts = types.SimpleNamespace(bars=1, slices=16, break_slices=16, rate=RATE, loudness=-16.0, transients=True,
                                 name_prefix="")
    lines = []
    items = read_catalogue(cat)
    for file, bpm, bars, name in items:
        spec = f"{cat.parent / file}:{bpm}:{bars}:{name}"
        try:
            r = prep_breaks.prepare(spec, opts, shown=file)
        except SystemExit as e:                 # (a catalogue line the firmware never builds may not fit its own
            print(f"make_factory: skipped: {e}", flush=True)   # numbers)
            continue
        fn = f"{len(lines):02d}.wav"
        write_wav16(out / fn, r["pcm"])
        folder = file.split("/")[0]
        lines.append("|".join([fn, r["name"], CATEGORY.get(folder, folder.upper()), f"{r['bpm']:.2f}", str(r["bars"]),
                               str(r["nslices"]), ",".join(str(int(s)) for s in r["slices"])]))
        print(f"make_factory: {fn} {r['name']:<11} {r['bpm']:7.2f} BPM {r['bars']} bar(s)", flush=True)
    index.write_text("# CHOPPAH factory breaks (plugin/tools/make_factory.py): file|name|category|bpm|bars|nslices|"
                     "slices\n" + "\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
