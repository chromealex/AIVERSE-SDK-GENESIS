"""Audit macOS Metal still captures. Run at SDK root with Pillow installed.

python3 tools/reproduce/lunar/measure_demo.py --run "$BUILD_ROOT/genesis_lunar_flight" \
  --out "$BUILD_ROOT/demo" --cases A11_LM:16 Copernicus:0.02 Copernicus:4200000
python3 tools/reproduce/lunar/measure_demo.py --logs "$BUILD_ROOT/demo"/*.log

Each case starts with an empty application cache. Warm means a second
process in the same cache directory. No OS, shader or driver cache is
flushed. Still captures cannot certify memory during a continuous flight.
The gate uses peak process footprint. Maximum RSS is reported separately.
"""
import argparse
import csv
import hashlib
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from PIL import Image, ImageStat

LIMIT = 1_000_000_000
HEADER = ("site", "distance_m", "width", "height", "run", "pages", "strata",
          "samples_per_axis", "macro3", "grains3", "live_known_bytes", "pending_known_bytes",
          "unknown_textures", "peak_footprint_bytes", "max_rss_bytes", "wall_s",
          "footprint_pass", "rss_warning")
NUMBER = r"\d+(?:\.\d+)?(?:[eE][+-]?\d+)?"
TIMING = rf"^\s*({NUMBER})\s+real\s+{NUMBER}\s+user\s+{NUMBER}\s+sys$"
MEMORY = r"^\s*(\d+)\s+(peak memory footprint|maximum resident set size)$"
FRAME = rf"^Frame 0 d=({NUMBER}) m MACRO \d+/\d+/(\d+) grains3=(\d+) pages=(\d+) strata=([01])$"
PRISMA = r"^PRISMA liveBytes=(\d+) pendingBytes=(\d+) unknownTextures=(\d+) samplesPerAxis=(\d+)$"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse_case(case):
    site, sep, value = case.partition(":")
    require(site in ("A11_LM", "Copernicus") and sep and re.fullmatch(NUMBER, value),
            "expected A11_LM:metres or Copernicus:metres")
    d = float(value)
    require((2 if site == "A11_LM" else .02) <= d <= 4200000, "distance outside flight range")
    return site, d


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def audit(path):
    log = path.read_text(encoding="utf-8")

    def one(pattern):
        hits = re.findall(pattern, log, re.M)
        require(len(hits) == 1, "missing or repeated measurement field " + pattern)
        return hits[0]

    name, value, w, h, phase = one(
        rf"^Demo site=(A11_LM|Copernicus) distance=({NUMBER}) width=(\d+) height=(\d+) run=(cold|warm)$")
    site, distance = parse_case(name + ":" + value)
    width, height = int(w), int(h)
    require(320 <= width <= 4096 and 180 <= height <= width <= 2 * height, "invalid dimensions")
    one(r"^Lunar flight: Renderer3D PRISMA Metal$")
    one(r"^\[metal-assets\] .*pipelineFailures=0\b.*$")
    sites = re.findall(r"^Lunar site: (.+)$", log, re.M)
    require(sites == (["Apollo 11"] if site == "A11_LM" else []), "unexpected landing site")
    require(len(re.findall("^Frame ", log, re.M)) == 1, "not a single still")
    d, macro, grains, pages, strata = one(FRAME)
    require(math.isclose(float(d), distance, rel_tol=5e-6), "wrong capture distance")
    live, pending, unknown, axis = map(int, one(PRISMA))
    require(axis in (1, 2, 4) and live > 0, "invalid renderer statistics")
    require(int(macro) >= int(grains), "invalid MACRO counter")
    if distance >= 2:
        require(int(macro) == int(grains) == 0, "subpixel MACRO3 at distance")
    if distance <= .02:
        require(int(grains) > 0, "missing MACRO3 grains")
    counters = re.findall(MEMORY, log, re.M)
    fields = {k: int(v) for v, k in counters}
    require(len(counters) == len(fields) == 2, "invalid time -l counters")
    footprint, rss = fields["peak memory footprint"], fields["maximum resident set size"]
    wall = float(one(TIMING))
    require(min(footprint, rss, wall) > 0, "nonpositive time -l value")
    frame = path.with_suffix(".png")
    require(digest(frame) == one(r"^PNG sha256=([0-9a-f]{64})$"), "image checksum mismatch")
    with Image.open(frame) as img:
        require(img.format == "PNG" and img.size == (width, height), "wrong PNG dimensions")
        # Exclude HUD text so an otherwise blank capture cannot pass.
        stats = ImageStat.Stat(img.crop((0, max(40, height // 10), width, height)).convert("L"))
        require(stats.stddev[0] > 2, "blank or flat image")
    return (site, distance, width, height, phase, pages, strata, axis, macro, grains, live, pending,
            unknown, footprint, rss, wall, int(footprint <= LIMIT), int(rss > LIMIT))


def measure(binary, folder, size, cases):
    require(sys.platform == "darwin", "capture requires macOS")
    folder.mkdir(exist_ok=True, parents=True)
    require(not any(folder.iterdir()), "choose an empty capture directory")
    width, height = size
    for site, distance in cases:
        with tempfile.TemporaryDirectory(dir=folder) as cache:
            env = dict(os.environ, LC_ALL="C", AIVERSE_BACKGROUND="1", AIVERSE_BENCH_UNCAPPED="1",
                       GENESIS_LUNAR_CACHE=cache)
            env.pop("GENESIS_LUNAR_AUDIT", None)
            for phase in ("cold", "warm"):
                stem = f"{site}-{distance:.12g}-{phase}"
                png = folder / (stem + ".png")
                path = folder / (stem + ".log")
                command = ["/usr/bin/time", "-l", str(binary.resolve()), "docs/lunar"]
                if site == "A11_LM":
                    command.extend(["--site", site])
                command.extend(["--still", str(distance), str(png), "--size", str(width), str(height)])
                result = subprocess.run(command, env=env, stdout=subprocess.PIPE,
                                        stderr=subprocess.STDOUT, text=True, errors="replace")
                require(result.returncode == 0, f"{stem} failed with status {result.returncode}")
                # Save only known fields. Driver logs may contain private paths.
                lines = [f"Demo site={site} distance={distance:.12g} width={width} height={height} run={phase}"]
                for line in result.stdout.splitlines():
                    if re.fullmatch(r"\[metal-assets\] .*pipelineFailures=0\b.*", line):
                        lines.append("[metal-assets] pipelineFailures=0")
                    elif line.startswith("Lunar site: "):
                        require(line == "Lunar site: Apollo 11", "unknown landing site")
                        lines.append(line)
                    elif line.startswith("Frame ") or line.startswith("PRISMA liveBytes="):
                        require(re.fullmatch(FRAME, line) or re.fullmatch(PRISMA, line), "invalid frame log")
                        lines.append(line)
                    elif (line == "Lunar flight: Renderer3D PRISMA Metal" or
                          re.fullmatch(TIMING, line) or re.fullmatch(MEMORY, line)):
                        lines.append(line.strip())
                lines.append("PNG sha256=" + digest(png))
                path.write_text("\n".join(lines) + "\n", encoding="utf-8")
                yield path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--logs", type=Path, nargs="+")
    source.add_argument("--run", type=Path)
    parser.add_argument("--out", type=Path)
    parser.add_argument("--size", type=int, nargs=2, default=(960, 540))
    parser.add_argument("--cases", nargs="+", default=["A11_LM:16", "Copernicus:0.02", "Copernicus:4200000"])
    args = parser.parse_args()
    pairs = {}
    failed = False
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(HEADER)
    try:
        if args.run:
            require(args.out, "supply --out with --run")
            cases = [parse_case(c) for c in args.cases]
            require(len(set(cases)) == len(cases), "duplicate case")
            logs = measure(args.run, args.out, args.size, cases)
        else:
            logs = args.logs
        for path in logs:
            row = audit(path)
            seen = pairs.setdefault(row[:4], set())
            require(row[4] not in seen, "duplicate phase")
            seen.add(row[4])
            writer.writerow(row)
            sys.stdout.flush()
            if row[-1]:
                print("Warning: maximum RSS exceeded 1 GB", file=sys.stderr)
            failed |= not row[-2]
        require(pairs and all(p == {"cold", "warm"} for p in pairs.values()), "incomplete cold/warm pair")
    except OSError:
        parser.error("cannot read measurement, executable or PNG")
    except ValueError as exc:
        parser.error(str(exc))
    if failed:
        parser.exit(1, "Peak memory footprint exceeded 1,000,000,000 bytes\n")


if __name__ == "__main__":
    main()
