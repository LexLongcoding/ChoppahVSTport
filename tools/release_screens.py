#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""CHOPPAH: every screen of the host scenarios, as JPEGs in one zip, for a release (choppah-screens-X.Y.zip).

  tools/release_screens.py OUT.zip [--quality 92]

Needs ./build.sh --host (with --release X.Y, so the screens carry the version). Runs each tests/scenarios/*.txt in
the host simulator into a folder of its own, converts the shots to JPEG (scenario/shot.jpg in the zip), adds the
manual's pictures that don't come from a scenario (the update loader's screen, the demo, GLO > PACK, ARP's keys)
under docs/, and a list of what is in it. A scenario that fails fails the run: no release of a build that crashes.
After LOAF BREAKER's screens step (FLEXOR-R/loaf-breaker, MPL-2.0).
"""
import io
import os
import subprocess
import sys
import tempfile
import zipfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOST = os.path.join(ROOT, "app/build/host/choppah_host")
SCEN = os.path.join(ROOT, "tests/scenarios")
DOC_ONLY = ["screen-updating", "screen-demo", "screen-global-pack", "screen-arp-keys"]   # tools/doc_shots.py's "not from
                                                                                       # the scenarios"


def jpeg(path, quality):
    buf = io.BytesIO()
    Image.open(path).convert("RGB").save(buf, "JPEG", quality=quality, optimize=True)
    return buf.getvalue()


def main():
    args = sys.argv[1:]
    quality = 92
    if "--quality" in args:
        k = args.index("--quality")
        quality = int(args[k + 1])
        del args[k:k + 2]
    if len(args) != 1:
        sys.exit(__doc__)
    out = args[0]
    if not os.path.exists(HOST):
        sys.exit("release_screens: no host simulator (./build.sh --host)")
    bad, index, n = [], [], 0
    with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(out, "w", zipfile.ZIP_STORED) as z:
        for f in sorted(os.listdir(SCEN)):
            if not f.endswith(".txt"):
                continue
            name = f[:-4]
            d = os.path.join(tmp, name)
            os.makedirs(d)
            r = subprocess.run([HOST, os.path.join(SCEN, f), d], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if r.returncode:
                bad.append(name)
                sys.stdout.write(r.stdout.decode(errors="replace")[-2000:])
            shots = sorted(s for s in os.listdir(d) if s.endswith(".png"))
            for s in shots:
                z.writestr(f"{name}/{s[:-4]}.jpg", jpeg(os.path.join(d, s), quality))
            n += len(shots)
            index.append(f"{name:20} {len(shots):3d}  " + " ".join(s[:-4] for s in shots))
            print(f"  {name:20} {len(shots):3d} screens" + ("  FAILED" if r.returncode else ""))
        docs = []
        for p in DOC_ONLY:
            src = os.path.join(ROOT, "app/docs/img", p + ".png")
            if os.path.exists(src):
                z.writestr(f"docs/{p}.jpg", jpeg(src, quality))
                docs.append(p)
        index.append(f"{'docs':20} {len(docs):3d}  " + " ".join(docs))
        z.writestr("SCREENS.txt", "CHOPPAH's screens: tests/scenarios/*.txt in the host simulator "
                   "(scenario/shot.jpg), and the manual's pictures that no scenario takes (docs/).\n\n"
                   + "\n".join(index) + "\n")
    print(f"release_screens: {n + len(docs)} screens from {len(index) - 1} scenarios -> {out} "
          f"({os.path.getsize(out):,d} B)")
    if bad:
        sys.exit("release_screens: scenarios failed: " + " ".join(bad))


if __name__ == "__main__":
    main()
