"""Measure one warm-cache Apollo 11 still on macOS, or audit saved log/PNG pairs.

Run from the SDK root. Set GENESIS_LUNAR_CACHE to an already populated
STRATA directory. Redirect stdout to CSV. Saved logs cannot prove the cache
was warm, so supply only logs from runs with that precondition.
"""
import argparse
import csv
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile


def parse(log, png):
    def one(pattern):
        matches = re.findall(pattern, log, re.MULTILINE)
        if len(matches) != 1:
            raise ValueError("missing or repeated measurement field " + pattern)
        return matches[0]

    one(r"^Lunar site: Apollo 11$")
    one(r"^Lunar flight: Renderer3D PRISMA Metal$")
    one(r"^\[metal-assets\] .*pipelineFailures=0\b.*$")
    pages = int(one(r"^Frame 0 d=16 m .* pages=(\d+) strata=1$"))
    footprint = int(one(r"^[ \t]*(\d+)\s+peak memory footprint$"))
    rss = int(one(r"^[ \t]*(\d+)\s+maximum resident set size$"))
    wall = float(one(r"^[ \t]*(\d+(?:\.\d+)?)\s+real\s+.* user\s+.* sys$"))
    if min(pages, footprint, rss, wall) <= 0 or len(re.findall(r"^Frame ", log, re.M)) != 1:
        raise ValueError("expected a single complete STRATA measurement")
    with png.open("rb") as stream:
        header = stream.read(24)
    if (header[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or
            header[16:] != struct.pack(">II", 960, 540)):
        raise ValueError("expected a 960 by 540 PNG")
    return "A11_LM", 16, 960, 540, pages, footprint, rss, wall


def measure(binary):
    if sys.platform != "darwin" or not os.environ.get("GENESIS_LUNAR_CACHE"):
        raise ValueError("requires macOS and a populated GENESIS_LUNAR_CACHE")
    cache = Path(os.environ["GENESIS_LUNAR_CACHE"])

    def archives():
        files = {}
        for ext in (".stratack", ".strataidx"):
            paths = [p for p in cache.glob("*" + ext) if p.is_file() and p.stat().st_size]
            if len(paths) < 2:
                raise ValueError("populate both STRATA archives before measuring")
            files.update((p.name, p.stat().st_mtime_ns) for p in paths)
        return files

    before = archives()
    with tempfile.TemporaryDirectory(dir=cache) as folder:
        png = Path(folder) / "frame.png"
        result = subprocess.run(
            ["/usr/bin/time", "-l", str(binary.resolve()), "docs/lunar", "--site", "A11_LM",
             "--still", "16", str(png), "--size", "960", "540"],
            env=dict(os.environ, LC_ALL="C", AIVERSE_BACKGROUND="1", AIVERSE_BENCH_UNCAPPED="1"),
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode:
            raise ValueError("capture failed with status %d" % result.returncode)
        if archives() != before:
            raise ValueError("STRATA cache changed during measurement, repeat with a warm cache")
        return parse(result.stdout, png)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--logs", type=Path, nargs="+", help="time -l logs in output row order")
    source.add_argument("--run", type=Path, help="path to genesis_lunar_flight")
    args = parser.parse_args()
    try:
        rows = ([measure(args.run)] if args.run else
                [parse(p.read_text(encoding="utf-8"), p.with_suffix(".png")) for p in args.logs])
    except OSError as error:
        parser.error(error.strerror or "unable to read measurement")
    except ValueError as error:
        parser.error(str(error))
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("run", "site", "distance_m", "width", "height", "pages",
                     "peak_footprint_bytes", "max_rss_bytes", "wall_s"))
    for i, row in enumerate(rows, start=1):
        writer.writerow((i, *row))


if __name__ == "__main__":
    main()
