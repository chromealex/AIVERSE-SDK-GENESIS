"""The net of light on the bed of the sea is a net: no glassy sheets with hard folds (docs/sea.md). Renders the sea alone over a pale bed, at some depths and moments.

    python3 tools/world/sea_beds.py GENESIS_SEA_STILLS [--keep FOLDER]

Exit 77: no GLES 3 context here.
"""
import argparse
import pathlib
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

# Metres south of the beach, height of the eye, share of the picture that may jump.
PLACES = [(-60, -1.0, .01), (-110, -2.0, .015), (-150, -2.9, .015), (-300, -5.0, .12), (-600, -10.0, .05)]
MOMENTS = (20, 33, 47)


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

        with ThreadPoolExecutor(4) as pool:
            all_ = list(pool.map(one, [(p, t) for p in PLACES for t in MOMENTS]))
    if any(r[3] == 77 for r in all_):
        print("no GLES 3 context")
        return 77
    bad = 0
    for high, t, most, code, torn, error in all_:
        ok = code == 0 and torn is not None and torn <= most
        bad += not ok
        print(f"{'ok  ' if ok else 'FAIL'} {-high:g} m down, second {t}: {torn} of the picture jumps, at most {most} {error}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
