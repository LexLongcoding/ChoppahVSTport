#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Break changes while playing, without a gap (PRD S-002): tests/scenarios/break_change.txt in the host simulator,
# its recording measured: no 4 ms of quiet anywhere while the breaks (and the split) change on the bar lines; a white key holding the
# new break's front across a change goes quiet just before the bar, under 45 ms. Needs ./build.sh --host first.
#   tests/break_change.sh
cd "$(dirname "$0")/.."
O=app/build/scenarios
mkdir -p "$O"
app/build/host/choppah_host tests/scenarios/break_change.txt "$O" > "$O/break_change.log" 2>&1 || true
if grep -q "EXPECTATIONS FAILED\|^FAIL" "$O/break_change.log"; then grep FAIL "$O/break_change.log"; exit 1; fi
python3 - "$O/break_change.wav" "$O/break_change_held.wav" "$O/break_change_split.wav" <<'PY' || exit 1
import sys, wave, array
def quiet(path, w=88, floor=100):        # runs of 2 ms windows under the floor: (start s, length ms)
    f = wave.open(path); a = array.array('h'); a.frombytes(f.readframes(f.getnframes())); x = a[0::f.getnchannels()]
    env = [max(abs(v) for v in x[i:i + w]) for i in range(0, len(x) - w, w)]
    runs, st = [], None
    for i, e in enumerate(env + [floor]):
        if e < floor:
            st = i if st is None else st
        else:
            if st is not None and i - st >= 2:
                runs.append((st * w / 44100.0, (i - st) * w / 44.1))
            st = None
    return runs
r = quiet(sys.argv[1])
if r:
    print("break_change: quiet while changing breaks: " + ", ".join("%.2f s %.0f ms" % q for q in r)); sys.exit(1)
r = quiet(sys.argv[3])
if r:
    print("break_change: quiet while changing the split: " + ", ".join("%.2f s %.0f ms" % q for q in r)); sys.exit(1)
h = quiet(sys.argv[2])
if len(h) > 1 or (h and h[0][1] > 45.0):
    print("break_change: held key, quiet: " + ", ".join("%.2f s %.0f ms" % q for q in h)); sys.exit(1)
PY
echo "break_change: four break changes while playing, at the loop's end and its middle, and three of the split's, in on the bar with no quiet; a held key's change quiet under 45 ms before the bar"
