"""Two looks at the sea alone before a release (docs/sea.md). The net of light on the bed is a net, no glassy sheets with hard folds: a pale bed at some depths and moments. And no wall of
water stands up where a finer ground comes than the one the sea has learnt: pictures some frames after that against the one when all is known. Needs Pillow.

    python3 tools/world/sea_beds.py GENESIS_SEA_STILLS [--keep FOLDER]

Exit 77: no GLES 3 context here.
"""
import argparse
import os
import pathlib
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

from PIL import Image, ImageChops

# Metres south of the beach, height of the eye, share of the picture that may jump.
PLACES = [(-60, -1.0, .01), (-110, -2.0, .015), (-150, -2.9, .015), (-300, -5.0, .12), (-600, -10.0, .05)]
MOMENTS = (20, 33, 47)
FRAMES = (1, 10, 30)      # after a ground three metres lower has come
AWAY = .04                # share of the picture that may look otherwise than when all is known: the edge of the surf comes last


def main():
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument("stills")
    args.add_argument("--keep")
    a = args.parse_args()
    with tempfile.TemporaryDirectory() as own:
        out = pathlib.Path(a.keep or own)
        out.mkdir(parents=True, exist_ok=True)

        def one(job):
            (y, high, most), t = job
            run = subprocess.run([a.stills, str(out / f"bed{-high:g}-{t}.jpg"), "0", str(y), str(high), "-50", "180", "50", "120", "480", "270", str(t)], capture_output=True, text=True)
            found = re.search(r"torn ([0-9.]+)", run.stdout)
            return high, t, most, run.returncode, float(found[1]) if found else None, run.stderr.strip()

        def late(frames):
            file = out / f"late{frames}.jpg"
            subprocess.run([a.stills, str(file), "0", "-70", "1.6", "-4", "60", "50", "120", "480", "270"], env={**os.environ, "STALE": f"3 {frames}"}, capture_output=True, check=False)
            return Image.open(file).convert("L") if file.exists() else None

        with ThreadPoolExecutor(4) as pool:
            all_ = list(pool.map(one, [(p, t) for p in PLACES for t in MOMENTS]))
            shots = list(pool.map(late, (*FRAMES, 600))) if all(r[3] == 0 for r in all_) else []
    if any(r[3] == 77 for r in all_):
        print("no GLES 3 context")
        return 77
    bad = 0
    for high, t, most, code, torn, error in all_:
        ok = code == 0 and torn is not None and torn <= most
        bad += not ok
        print(f"{'ok  ' if ok else 'FAIL'} {-high:g} m down, second {t}: {torn} of the picture jumps, at most {most} {error}")
    for frames, shot in zip(FRAMES, shots):
        off = 1.0
        if shot and shots[-1]:
            far = ImageChops.difference(shot, shots[-1]).histogram()
            off = sum(far[40:]) / sum(far)
        bad += off > AWAY
        print(f"{'ok  ' if off <= AWAY else 'FAIL'} {frames} frames after a finer ground: {off:.4f} of the picture is another, at most {AWAY}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
