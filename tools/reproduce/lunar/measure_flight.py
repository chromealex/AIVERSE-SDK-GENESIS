"""Measure complete native Metal flights and stationary views without image readback."""
import argparse
import csv
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

LIMIT = 1_000_000_000
CASES = (
    ("Copernicus", ["--tour", "--profile-motion"]),
    ("Apollo11", ["--tour", "--profile-motion", "--site", "A11_LM", "--glide", "80"]),
    ("orbit", ["--profile", "4200000"]),
    ("summit", ["--profile", "64"]),
    ("module", ["--profile", "16", "--site", "A11_LM"]),
    ("horizon", ["--profile", "16", "--site", "A11_LM", "--horizon"]),
    ("macro3", ["--profile", "0.02"]),
)


def read_profile(log, frames, size):
    def one(pattern):
        found = re.findall(pattern, log, re.M)
        if len(found) != 1:
            raise ValueError("missing or duplicate measurement")
        return found[0]

    fields = dict(s.split("=") for s in one(r"^Lunar profile (.+)$").split())
    if (fields["status"] != "complete" or fields["viewport"] != size or fields["readback"] != "0"
            or int(fields["frames"]) != frames or fields["warmup"] != "10"):
        raise ValueError("incomplete or unexpected run")
    peak = int(one(r"^\s*(\d+)\s+peak memory footprint$"))
    rss = int(one(r"^\s*(\d+)\s+maximum resident set size$"))
    if not (0 < int(fields["peakBytes"]) <= peak and rss > 0):
        raise ValueError("invalid memory counters")
    bands = re.findall(r"^Lunar band .*? frames=(\d+) .*? maxMs=([0-9.]+) ", log, re.M)
    if sum(int(n) for n, _ in bands) != frames:
        raise ValueError("incomplete distance trace")
    return peak, rss, fields["fps"], max(float(t) for _, t in bands), int(peak <= LIMIT)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True, help="external scratch directory")
    parser.add_argument("--size", type=int, nargs=2, default=(960, 540))
    parser.add_argument("--motion-only", action="store_true")
    args = parser.parse_args()
    if sys.platform != "darwin" or not args.run.is_file():
        parser.error("requires macOS and the native flight executable")
    args.out.mkdir(exist_ok=True, parents=True)
    size = "%dx%d" % tuple(args.size)
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("case", "viewport", "cache", "frames", "peak_bytes", "max_rss_bytes",
                     "fps_after_warmup", "longest_frame_ms", "within_1GB"))
    passed = True
    for name, options in CASES[:2] if args.motion_only else CASES:
        frames = 300 if "--tour" in options else 60
        with tempfile.TemporaryDirectory(dir=args.out) as folder:
            env = {k: v for k, v in os.environ.items() if not k.startswith("GENESIS_LUNAR_")}
            env.update(LC_ALL="C", AIVERSE_BACKGROUND="1", AIVERSE_BENCH_UNCAPPED="1",
                       GENESIS_LUNAR_CACHE=folder)
            for phase in ("cold", "warm"):
                command = ["/usr/bin/time", "-l", str(args.run.resolve()), "docs/lunar",
                           *options, "--frames", str(frames), "--size", *map(str, args.size)]
                result = subprocess.run(command, env=env, stdout=subprocess.PIPE,
                                        stderr=subprocess.STDOUT, text=True, errors="replace")
                if result.returncode or "Lunar flight: Renderer3D PRISMA Metal" not in result.stdout:
                    raise ValueError(f"{name} {phase} native run failed")
                row = read_profile(result.stdout, frames, size)
                writer.writerow((name, size, phase, frames, *row))
                sys.stdout.flush()
                passed &= bool(row[-1])
    return int(not passed)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, KeyError) as error:
        print(f"Invalid measurement: {error}", file=sys.stderr)
        sys.exit(2)
