#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Prepare breaks for CHOPPAH (PRD A-61): WAV in -> whole bars -> slices -> resample -> IMA ADPCM -> a bank image.

    tools/prep_breaks.py amen.wav:136.9:4 think.wav --bars 2 -o build/bank.bin
    tools/prep_breaks.py --dry-run loops/*.wav           # what fits, without writing anything
    tools/prep_breaks.py --header app/bank_data.h ...    # the bank as a C array, built into the firmware
    tools/prep_breaks.py --list breaks/breaks.txt --header app/bank_data.h   # what ./build.sh does

Each input is FILE[:BPM[:BARS[:NAME]]]. BARS is a count (the file's first bars) or the bars to take, joined by "+": 3+4
is the file's bars 3 and 4 (a BPM: the file's), cut where the drummer played the bar lines, at his tempo there. Without a BPM, the tempo comes from the length and --bars (the file is taken to be
whole bars). Slices are an equal grid (--slices 16 a bar by default, at most 32 a break) or, with --transients,
the grid's markers moved to the nearest drum hit. Python 3 standard library only.

--list reads a catalogue (breaks/breaks.txt): one WAV a line, "IN FILE BPM BARS OF NAME", FILE relative to the
catalogue; the lines whose IN is * become the bank, in order. Paths in the manifest stay relative, so nothing generated
points outside the repo.

The bank layout is app/dsp/brk_bank.h's. Uploading it to the FM-1 arrives in milestone M5 (tools/fm1_breaks.py).
"""
import argparse
import array
import json
import math
import struct
import sys
import wave
import zlib
from pathlib import Path

BANK_MAGIC = 0x31424843          # "CHB1"
BANK_VERSION = 1
BANK_SLOTS = 16
BANK_SLICES = 32
SLOT_FMT = "<12sIIIIIBBH33I"      # brk_bank.h bank_slot_t
HDR_FMT = "<IHHII"
# flash for breaks (PRD 8.2): 0x97000..0xD9FFF and PLAT_XDATA1 0xE5000..0xFBFFF, less a sector of headroom
BANK_CAPACITY = (0xDA000 - 0x97000) + (0xFC000 - 0xE5000) - 0x1000
# a bank built into the firmware (--header) shares fm1-base's app slot (581,564 B) with the code (~155 KB with
# Bluetooth MIDI): 400 KB keeps ~20 KB for the code to grow. The build checks the image against the slot as well.
IMAGE_CAPACITY = 0x64000
# a break decodes into the firmware's PCM buffer (app.h CH_PCM_MAX): no break longer than that
BANK_MAX_LEN = 106496
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
        4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
        22385, 24623, 27086, 29794, 32767]
ADJ = [-1, -1, -1, -1, 2, 4, 6, 8]


def read_wav(path):
    """mono floats -1..1 and the rate. RIFF read by hand: integer PCM (8, 16, 24, 32 bit), IEEE float (32, 64 bit) and
    WAVE_FORMAT_EXTENSIBLE holding either (the wave module reads integer PCM only)"""
    data = Path(path).read_bytes()
    if data[0:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise SystemExit(f"{path}: not a RIFF WAVE file")
    fmt = raw = None
    i = 12
    while i + 8 <= len(data):
        cid, size = data[i:i + 4], struct.unpack_from("<I", data, i + 4)[0]
        body = data[i + 8:i + 8 + size]
        if cid == b"fmt ":
            fmt = body
        elif cid == b"data":
            raw = body
        i += 8 + size + (size & 1)
    if fmt is None or raw is None:
        raise SystemExit(f"{path}: no fmt or data chunk")
    tag, ch, rate = struct.unpack_from("<HHI", fmt, 0)
    bits = struct.unpack_from("<H", fmt, 14)[0]
    if tag == 0xFFFE and len(fmt) >= 26:     # extensible: the real format is the sub-format GUID's first two bytes
        tag = struct.unpack_from("<H", fmt, 24)[0]
    width = bits // 8
    raw = raw[:len(raw) - len(raw) % (width * ch)]
    if tag == 3 and width == 4:
        a, scale = array.array("f", raw), 1.0
    elif tag == 3 and width == 8:
        a, scale = array.array("d", raw), 1.0
    elif tag == 1 and width == 2:
        a, scale = array.array("h", raw), 32768.0
    elif tag == 1 and width == 3:
        a = [int.from_bytes(raw[k:k + 3], "little", signed=True) for k in range(0, len(raw), 3)]
        scale = 8388608.0
    elif tag == 1 and width == 4:
        a, scale = array.array("i", raw), 2147483648.0
    elif tag == 1 and width == 1:
        a, scale = [b - 128 for b in raw], 128.0
    else:
        raise SystemExit(f"{path}: WAV format {tag}, {bits}-bit, not supported")
    if sys.byteorder == "big" and isinstance(a, array.array):
        a.byteswap()
    mono = [max(-1.0, min(1.0, sum(a[k:k + ch]) / (ch * scale))) for k in range(0, len(a) - ch + 1, ch)]
    return mono, rate


def resample(x, src, dst):
    """windowed-sinc (8 zero crossings each side), with a low-pass at the lower Nyquist"""
    if src == dst:
        return list(x)
    ratio = dst / src
    cut = min(1.0, ratio)
    n_out = int(len(x) * ratio)
    half = 8
    out = []
    for i in range(n_out):
        t = i / ratio
        c = int(t)
        acc = 0.0
        norm = 0.0
        for k in range(c - int(half / cut), c + int(half / cut) + 1):
            if 0 <= k < len(x):
                d = (t - k) * cut
                s = 1.0 if d == 0 else math.sin(math.pi * d) / (math.pi * d)
                win = 0.5 + 0.5 * math.cos(math.pi * d / half) if abs(d) < half else 0.0
                acc += x[k] * s * win
                norm += s * win
        out.append(acc / norm if norm else 0.0)
    return out


def onsets(x, rate):
    """an energy-flux curve, one value per 256 samples"""
    hop = 256
    env = []
    prev = 0.0
    for i in range(0, len(x) - hop, hop):
        e = sum(v * v for v in x[i:i + hop])
        env.append(max(0.0, e - prev))
        prev = e
    return env, hop


def slice_points(x, rate, nslices, transients, steps=32):
    n = len(x)
    pts = [n * i // nslices for i in range(nslices + 1)]
    if transients:
        env, hop = onsets(x, rate)
        reach = n // steps // 3              # at most a third of a 16th: onto its own hit, not the 16th next door
        for i in range(1, nslices):
            lo, hi = max(0, (pts[i] - reach) // hop), min(len(env) - 1, (pts[i] + reach) // hop)
            if hi > lo:
                best = max(range(lo, hi + 1), key=lambda j: env[j])
                pts[i] = best * hop
        pts = sorted(set(pts))
        if len(pts) != nslices + 1:          # two markers met: back to the grid
            pts = [n * i // nslices for i in range(nslices + 1)]
    return pts


def adpcm_encode(x):
    pred, idx = 0, 0
    out = bytearray((len(x) + 1) // 2)
    for i, v in enumerate(x):
        s = max(-32768, min(32767, int(round(v * 32767.0))))
        d, step, code = s - pred, STEP[idx], 0
        diff = step >> 3
        if d < 0:
            code, d = 8, -d
        if d >= step:
            code |= 4; d -= step; diff += step
        if d >= step >> 1:
            code |= 2; d -= step >> 1; diff += step >> 1
        if d >= step >> 2:
            code |= 1; diff += step >> 2
        pred = max(-32768, min(32767, pred - diff if code & 8 else pred + diff))
        idx = max(0, min(88, idx + ADJ[code & 7]))
        out[i >> 1] |= code << (4 * (i & 1))
    return bytes(out)


def adpcm_decode(data, n):
    pred, idx, out = 0, 0, []
    for i in range(n):
        code = (data[i >> 1] >> (4 * (i & 1))) & 15
        step = STEP[idx]
        diff = step >> 3
        if code & 4: diff += step
        if code & 2: diff += step >> 1
        if code & 1: diff += step >> 2
        pred = max(-32768, min(32767, pred - diff if code & 8 else pred + diff))
        idx = max(0, min(88, idx + ADJ[code & 7]))
        out.append(pred)
    return out


def loudness_db(x, rate):
    """the break's level: the RMS of its 50 ms windows, the windows 20 dB under the plain mean left out (quiet gaps
    don't make a sparse break look quiet), in dBFS"""
    w = max(1, int(rate * 0.05))
    win = [sum(v * v for v in x[i:i + w]) / w for i in range(0, max(1, len(x) - w + 1), w)]
    mean = sum(win) / len(win)
    loud = [e for e in win if e > mean * 0.01] or win
    return 10.0 * math.log10(max(1e-12, sum(loud) / len(loud)))


def limit(y, rate, ceiling):
    """a look-ahead limiter (2 ms ahead, 40 ms release, no clipping): -> the samples, its most gain off (a factor)"""
    n, la = len(y), max(1, int(rate * 0.002))
    req = [min(1.0, ceiling / abs(v)) if v else 1.0 for v in y]
    ahead, q, h = [1.0] * n, [], 0              # the least gain any sample in the next la wants (a sliding minimum)
    for i in range(n - 1, -1, -1):
        while len(q) > h and req[q[-1]] >= req[i]:
            q.pop()
        q.append(i)
        while q[h] > i + la - 1:
            h += 1
        ahead[i] = req[q[h]]
    rel = 1.0 - math.exp(-1.0 / (rate * 0.04))
    env, held = 1.0, [1.0] * n                  # down at once (it looks ahead), back up slowly
    for i in range(n):
        env = ahead[i] if ahead[i] < env else env + (1.0 - env) * rel
        held[i] = env
    out, acc, most = [0.0] * n, float(la), 1.0   # a la-long average: the gain glides down onto each peak (as if
    for i in range(n):                           # la samples at 1 came before)
        acc += held[i] - (held[i - la] if i >= la else 1.0)
        gi = min(acc / la, req[i])               # (never over the ceiling)
        most = min(most, gi)
        out[i] = y[i] * gi
    return out, most


def level(x, rate, target_db, ceiling=0.98):
    """brings the break to target_db (loudness_db) and holds its peaks under the ceiling (limit): every break as loud
    as the others, whatever its few loudest hits. The limiter takes some level too, so the gain is found again until
    the result is within 0.2 dB. -> the samples, the gain (dB) and the most the limiter took off (dB)"""
    g = 10.0 ** ((target_db - loudness_db(x, rate)) / 20.0)
    for _ in range(5):
        out, most = limit([v * g for v in x], rate, ceiling)
        err = target_db - loudness_db(out, rate)
        if abs(err) < 0.2:
            break
        g *= 10.0 ** (err / 20.0)
    return out, 20.0 * math.log10(g), -20.0 * math.log10(most)


def read_list(path):
    """the catalogue's lines marked *, as specs FILE:BPM:BARS:NAME (FILE resolved) and the FILE as written"""
    specs = []
    for n, line in enumerate(Path(path).read_text().splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        f = line.split(None, 5)
        if len(f) < 6 or f[0] not in ("*", "-"):
            raise SystemExit(f"{path}:{n}: expected IN FILE BPM BARS OF NAME, IN * or -")
        if f[0] == "*":
            specs.append((f"{Path(path).parent / f[1]}:{f[2]}:{f[3]}:{f[5].strip()}", f[1]))
    if not specs:
        raise SystemExit(f"{path}: no line marked *")
    return specs


def played_slices(x, rate, nslices, steps):
    """slice points for bars cut from a live recording (pick_bars): each one 1 ms before the attack of its hit, to the
    sample. An attack: the next 5 ms at least twice as loud as the 5 ms before. Each slice's hit is sought around where
    the drummer has got to (the drift of the hits before it, so a rushed crash is still its 8th's), half a 16th either
    way: of the attacks there at least half as sharp as the sharpest, the first (a flam's first stroke, not its second
    or a ring); where none stands out, the grid line moved by that drift"""
    n, h, j = len(x), 32, int(rate * 0.005)
    rms = lambda i, k: (sum(v * v for v in x[max(0, i):max(0, i) + k]) / max(1, k)) ** 0.5
    pre = int(rate * 0.001)
    cand = []
    for i in range(j, n - 2 * j, h):
        a, b = rms(i - j, j), rms(i, j)
        if b > 2.0 * a + 1e-6:
            cand.append((i, b - a))
    hits = []                                        # each run of frames: its sharpest, the attack found in it
    for i, jump in cand:
        if hits and i - hits[-1][2] <= h:
            if jump > hits[-1][1]:
                hits[-1][0], hits[-1][1] = i, jump
            hits[-1][2] = i
        else:
            hits.append([i, jump, i])
    keep = []
    for i, jump, _ in hits:
        peak = max(abs(v) for v in x[i:i + 2 * j])
        k = max(0, i - j)
        while k < i + j and abs(x[k]) < 0.2 * peak:
            k += 1
        keep.append((k, jump))
    floor = rms(0, n)
    g, s16 = n / nslices, n / steps
    pts, drift = [0], 0.0
    for i in range(1, nslices):
        pred = i * g + drift
        near = [(k, l) for k, l in keep if abs(k - pred) <= 0.5 * s16 and l > 0.15 * floor]
        if near:
            top = max(l for k, l in near)
            k = min(k for k, l in near if l >= 0.5 * top) - pre
            drift = k - i * g
        else:
            k = int(round(pred))
        pts.append(max(pts[-1] + int(s16 / 2), k))
    return pts + [n]


def downbeat(x, rate, at, win):
    """where the drummer played the bar line near sample at: the strongest attack within win samples of it, 3 ms
    before it so the attack is whole; at itself when nothing there stands out (a bar that starts without a hit)"""
    h = 64
    lo, hi = max(h, at - win), min(len(x) - 2 * h, at + win)
    rms = lambda i, n: (sum(v * v for v in x[i:i + n]) / max(1, n)) ** 0.5
    best, bi = 0.0, None
    for i in range(lo, hi, h):
        before, after = rms(i - h, h), rms(i, h)
        if after > 4.0 * before + 1e-6:              # a rise of 6 dB+ in 1.5 ms: an attack
            loud = rms(i, int(rate * 0.03))
            if loud > best:
                best, bi = loud, i
    if bi is None or best < rms(0, len(x)):           # no hit louder than the break on average
        return at
    peak = max(abs(v) for v in x[bi:bi + int(rate * 0.01)])
    k = bi - h
    while k < bi + h and abs(x[k]) < 0.2 * peak:
        k += 1
    return max(0, k - int(rate * 0.003))


def pick_bars(x, rate, bar_len, pick):
    """the file's bars pick (from 1), in that order, each run of bars that follow in the file in one piece, from where
    the drummer played its first bar line (downbeat) to where he played the bar line after it: a live recording drifts
    off an even grid (the Amen's drummer speeds up, bars 3 and 4 at ~144.7 BPM in a file at 141.82), and a run cut to
    the file's average tempo drags at its end. A run at the file's end ends where its sound does (the Amen's WAV goes
    silent 71 ms before its end: where the next downbeat would come). Where a run follows one that isn't before it in
    the file, its first 1.5 ms fade in from what followed that one, so the join doesn't click. Returns the samples and
    the tempo they make (the bars picked, end to end)"""
    runs = []
    for b in pick:
        if runs and runs[-1][-1] + 1 == b:
            runs[-1].append(b)
        else:
            runs.append([b])
    win = int(bar_len / 32)                          # half a 16th
    sound = len(x)
    while sound > 1 and abs(x[sound - 1]) < 1e-5:
        sound -= 1
    out = []
    for j, r in enumerate(runs):
        s = downbeat(x, rate, int(round((r[0] - 1) * bar_len)), win)
        nxt = int(round(r[-1] * bar_len))
        e = sound if nxt >= sound - rate * 0.1 else downbeat(x, rate, nxt, win)
        seg = list(x[s:e])
        if j:                                        # a join
            n = int(rate * 0.0015)
            for i in range(min(n, len(x) - prev_end, len(seg))):
                w = (i + 0.5) / n
                seg[i] = x[prev_end + i] * (1.0 - w) + seg[i] * w
        prev_end = e
        out += seg
    return out, 240.0 * len(pick) * rate / len(out)


def prepare(spec, args, shown=None):
    parts = spec.split(":")
    path = Path(parts[0])
    bpm = float(parts[1]) if len(parts) > 1 and parts[1] else None
    pick = [int(b) for b in parts[2].split("+")] if len(parts) > 2 and "+" in parts[2] else None
    bars = len(pick) if pick else int(parts[2]) if len(parts) > 2 and parts[2] else args.bars
    given = parts[3] if len(parts) > 3 else None
    x, rate = read_wav(path)
    if bpm is None:                          # the file is whole bars
        if pick:
            raise SystemExit(f"{path}: bars {parts[2]} need the loop's BPM")
        bpm = 240.0 * bars / (len(x) / rate)
    bar_len = rate * 240.0 / bpm
    if pick:                                 # the bars asked for, in that order
        if max(pick) * bar_len > len(x) + 2 or min(pick) < 1:
            raise SystemExit(f"{path}: has no bar {max(pick)} at {bpm:.2f} BPM")
        x, bpm = pick_bars(x, rate, bar_len, pick)   # the drummer's own tempo in those bars
        bar_len = rate * 240.0 / bpm
    else:
        x = x[:int(round(bar_len * bars))]   # exactly the bars asked for
    if len(x) < int(bar_len * bars) - 2:
        raise SystemExit(f"{path}: shorter than {bars} bar(s) at {bpm:.2f} BPM")
    if args.loudness:                        # every break as loud as the others (its peaks limited)
        x, gain_db, lim_db = level(x, rate, args.loudness)
    else:                                    # the loudest sample at full scale
        peak = max(1e-9, max(abs(v) for v in x))
        gain_db, lim_db = 20.0 * math.log10(0.98 / peak), 0.0
        x = [v * (0.98 / peak) for v in x]
    x = resample(x, rate, args.rate)
    if len(x) > BANK_MAX_LEN:
        raise SystemExit(f"{shown or path}: {bars} bar(s) at {bpm:.2f} BPM are {len(x)} samples, the firmware's buffer "
                         f"holds {BANK_MAX_LEN} (fewer bars)")
    nslices = min(BANK_SLICES, args.break_slices or args.slices * bars)
    if pick:                                 # a live recording's bars: on its hits, to the sample
        pts = played_slices(x, args.rate, nslices, 16 * bars)
    else:
        pts = slice_points(x, args.rate, nslices, args.transients, 16 * bars)
    data = adpcm_encode(x)
    name = (given or (args.name_prefix + path.stem)).upper()[:11]
    return {"name": name, "file": shown or str(path), "bpm": round(bpm, 2), "bars": bars, "rate": args.rate,
            "len": len(x), "nslices": nslices, "slices": pts, "data": data, "pcm": x,
            "gain_db": round(gain_db, 1), "limit_db": round(lim_db, 1)}


def build_bank(slots):
    """the bank: the header, the slot table and the slots' ADPCM"""
    table = bytearray()
    data = bytearray()
    off = 16 + 168 * len(slots)
    for s in slots:
        pad = (-len(data)) % 4
        data += b"\0" * pad
        sl = s["slices"] + [s["len"]] * (BANK_SLICES + 1 - len(s["slices"]))
        table += struct.pack(SLOT_FMT, s["name"].encode("ascii", "replace"), int(round(s["bpm"] * 100)), s["rate"],
                             s["len"], off + len(data), len(s["data"]), s["bars"], s["nslices"], 0, *sl)
        data += s["data"]
    body = bytes(table + data)
    return struct.pack(HDR_FMT, BANK_MAGIC, BANK_VERSION, len(slots), len(body), zlib.crc32(body)) + body


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("inputs", nargs="*", help="FILE[:BPM[:BARS[:NAME]]]")
    ap.add_argument("--list", type=Path, help="a catalogue (breaks/breaks.txt): its lines marked * instead of inputs")
    ap.add_argument("--bars", type=int, default=1, help="bars per break when not given (default 1)")
    ap.add_argument("--slices", type=int, default=16, help="slices a bar (default 16)")
    ap.add_argument("--break-slices", type=int, default=0,
                    help="slices a break whatever its bars (16: one per white key) instead of --slices a bar")
    ap.add_argument("--rate", type=int, default=22050, help="sample rate in the bank (default 22050, PRD Q4)")
    ap.add_argument("--transients", action="store_true", help="move markers to the nearest hit")
    ap.add_argument("--loudness", type=float, default=-16.0,
                    help="every break to this level, dBFS RMS of its loud parts, its peaks limited (default -16; "
                         "0: peaks to full scale instead)")
    ap.add_argument("--name-prefix", default="", help="put before each name")
    ap.add_argument("-o", "--out", type=Path, default=Path("build/bank.bin"))
    ap.add_argument("--dry-run", action="store_true", help="report what fits, write nothing")
    ap.add_argument("--header", type=Path, help="also write the bank as a C header (CH_BANK[]) for the firmware")
    ap.add_argument("--verify", action="store_true", help="decode again and report the ADPCM's SNR")
    args = ap.parse_args()
    specs = read_list(args.list) if args.list else [(i, None) for i in args.inputs]
    if not specs:
        ap.error("inputs or --list")
    if len(specs) > BANK_SLOTS:
        raise SystemExit(f"{len(specs)} breaks: at most {BANK_SLOTS}")
    slots = [prepare(s, args, shown) for s, shown in specs]
    capacity = IMAGE_CAPACITY if args.header else BANK_CAPACITY
    bank = build_bank(slots)
    for s in slots:
        line = (f"{s['name']:<12} {s['bpm']:7.2f} BPM  {s['bars']} bar(s)  {s['nslices']:2} slices  "
                f"{s['len'] / s['rate']:5.2f} s  {len(s['data']) / 1024:6.1f} KB  {s['gain_db']:+5.1f} dB"
                f"{'  peaks -%.1f dB' % s['limit_db'] if s['limit_db'] >= 0.1 else ''}")
        if args.verify:
            d = adpcm_decode(s["data"], s["len"])
            sig = sum((v * 32767.0) ** 2 for v in s["pcm"])
            err = sum((v * 32767.0 - q) ** 2 for v, q in zip(s["pcm"], d)) + 1.0
            line += f"  SNR {10 * math.log10(sig / err):5.1f} dB"
        print(line)
    print(f"bank: {len(bank) / 1024:.1f} KB of {capacity / 1024:.0f} KB "
          f"({100 * len(bank) / capacity:.0f} %){' (built into the firmware)' if args.header else ''}")
    if len(bank) > capacity:
        raise SystemExit("does not fit: fewer bars, a lower --rate, or fewer breaks")
    if args.dry_run:
        return
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(bank)
    manifest = [{k: v for k, v in s.items() if k not in ("data", "pcm")} for s in slots]
    args.out.with_suffix(".json").write_text(json.dumps(manifest, indent=2))
    print(f"wrote {args.out} and {args.out.with_suffix('.json')}")
    if args.header:
        rows = ",\n".join("    " + ",".join(f"0x{b:02x}" for b in bank[i:i + 24]) for i in range(0, len(bank), 24))
        names = ", ".join(s["name"] for s in slots)
        args.header.write_text(
            "/* Generated by tools/prep_breaks.py: don't edit (./build.sh makes it again from breaks/breaks.txt, and\n"
            f" * git ignores it). Slots: {names} */\n"
            "#pragma once\n#include <stdint.h>\n"
            f"#define CH_BANK_SIZE {len(bank)}u\n"
            "static const uint8_t CH_BANK[CH_BANK_SIZE] __attribute__((aligned(4))) = {\n" + rows + "\n};\n")
        print(f"wrote {args.header} ({len(bank)} bytes)")


if __name__ == "__main__":
    main()
