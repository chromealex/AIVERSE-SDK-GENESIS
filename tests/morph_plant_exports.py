"""Sequential Q1 plant diagnostics on macOS and Linux, including native peak RSS."""
import argparse
import json
import os
from pathlib import Path
import resource
import subprocess
import sys
import tempfile
import time

import morph_q1_matrix as matrix


def supervise(command, limit, timeout):
    # Watch the whole process group (driver + native CLI or Python decoder).
    # Polling is a safety stop, not an instantaneous OS allocation limit.
    with subprocess.Popen(command, start_new_session=True) as process:
        deadline = time.monotonic() + timeout
        try:
            while process.poll() is None:
                rows = subprocess.check_output(["ps", "-axo", "pgid=,rss="], text=True)
                kib = sum(int(rss) for pgid, rss in (line.split() for line in rows.splitlines())
                          if int(pgid) == process.pid)
                if kib > limit * 1024 or time.monotonic() > deadline:
                    raise RuntimeError(f"stopped at {kib // 1024} MiB or {timeout} seconds")
                time.sleep(.15)
        finally:
            if process.poll() is None:
                os.killpg(process.pid, 9)
        return process.returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("morph", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--limit-mib", type=int, default=2048)
    parser.add_argument("--timeout", type=int, default=180)
    parser.add_argument("--grass-only", action="store_true",
                        help="run both grass seeds as a focused smoothness regression")
    parser.add_argument("--case", nargs=2, help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.case:
        name, seed = args.case
        start = time.monotonic()
        row = matrix.measure((args.morph, name, int(seed), args.scratch, args.timeout, True))
        rss = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
        row.update(peakNativeMiB=round(rss/(1024**2 if sys.platform=="darwin" else 1024), 1),
                   diagnosticSeconds=round(time.monotonic()-start, 2))
        print(json.dumps(row, sort_keys=True), flush=True)
        return 0 if row["status"] == "checked" else 1
    errors = 0
    references = ("grass",) if args.grass_only else ("grass", "shrub", "tree", "fern")
    for name in references:
        for seed in matrix.SEEDS:
            with tempfile.TemporaryDirectory(dir=args.scratch) as root:
                command = [sys.executable, "-B", __file__, str(args.morph), "--case", name, str(seed),
                           "--scratch", root, "--timeout", str(args.timeout)]
                errors += supervise(command, args.limit_mib, args.timeout) != 0
    return int(errors > 0)


if __name__ == "__main__":
    sys.exit(main())
