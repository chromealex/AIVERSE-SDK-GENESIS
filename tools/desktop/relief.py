"""Heights of the whole Earth for the application without a network, in one file (docs/desktop.md).

    python3 tools/desktop/relief.py WORK OUT --site GH_PAGES --shelf CITIES [--last 11] [--hands 4]

Zoom 11 everywhere, a point of 40 to 75 m; down to zoom 14, 10 m, around the places the site shows from near. The open Terrain Tiles (Mapzen, AWS Open Data) come over a quick net, 60 GB down to zoom 11, and leave the disk as soon as relief.cpp has packed
them: WORK holds the packed squares, so a broken run goes on where it stopped. OUT gets relief.bin, the file of Shelf.h.
"""
import argparse
import concurrent.futures as cf
import json
import math
import re
import subprocess
from pathlib import Path

import numpy as np


def tile(lat, lon, z):
    s = math.sin(math.radians(lat))
    return int((lon / 360 + .5) * 2 ** z), int((.5 - math.log((1 + s) / (1 - s)) / (4 * math.pi)) * 2 ** z)


def places(site, shelf):
    """[lat, lon] of all that the site shows of the Earth from near."""
    out = {(-2.65, 37.26)}                       # the walk in Amboseli
    for p in json.loads((site / "places" / "earth.json").read_text(encoding="utf-8"))["places"]:
        out |= {(q["lat"], q["lon"]) for q in [p.get("at"), *p.get("parts", []), *p.get("sights", [])] if q and "lat" in q}
    marks = (Path(__file__).resolve().parents[2] / "examples" / "planet" / "Landmarks.h").read_text(encoding="utf-8")
    out |= {(float(a), float(o)) for a, o in re.findall(r'\{"\w+",\s*(-?[\d.]+),\s*(-?[\d.]+)', marks)}
    for f in (shelf / "cells").glob("*.bin"):
        x, y = map(int, f.stem.split("-"))
        out.add((math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * (y + .5) / 16384)))), (x + .5) / 16384 * 360 - 180))
    return sorted(q for q in out if abs(q[0]) < 84)


def around(sites, z):
    """The tile of every place and the eight beside it."""
    n = 2 ** z
    return sorted({(z, (x + i) % n, y + j) for x, y in (tile(*q, z) for q in sites) for i in (-1, 0, 1) for j in (-1, 0, 1) if 0 <= y + j < n})


def join(parts, out):
    """The pieces relief.cpp leaves, ordered by zoom, x, y: what Shelf.h reads."""
    keys, places, size = [], [], 0
    for n, f in enumerate(parts):
        b, at = f.read_bytes(), 0
        while at < len(b):
            z, x, y, m = np.frombuffer(b, "<u4", 4, at).tolist()
            keys.append(z << 28 | x << 14 | y)
            places.append((n, at + 17, m, b[at + 16]))
            at += 17 + m
    order = np.argsort(np.array(keys, dtype=np.uint32), kind="stable")
    key = np.array(keys, dtype=np.uint32)[order]
    if (key[1:] == key[:-1]).any():
        raise SystemExit("a tile twice")
    p = np.array(places, dtype=np.int64)[order]
    with open(out.with_suffix(".part"), "wb") as f:
        f.write(b"RLF1" + np.uint32(len(key)).tobytes() + key.tobytes() + np.cumsum(p[:, 2]).astype("<u8").tobytes() + p[:, 3].astype(np.uint8).tobytes())
        files = [np.memmap(q, mode="r") if q.stat().st_size else None for q in parts]
        for n, at, m, _ in p.tolist():
            f.write(files[n][at:at + m])
            size += m
    out.with_suffix(".part").rename(out)
    print(len(key), "tiles,", round(size / 1e6), "MB")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("work", type=Path)
    ap.add_argument("out", type=Path)
    for n in ("site", "shelf"):
        ap.add_argument("--" + n, type=Path, required=True)
    ap.add_argument("--last", type=int, default=11)
    ap.add_argument("--hands", type=int, default=4)
    a = ap.parse_args()
    a.work.mkdir(parents=True, exist_ok=True)
    tool, parts = a.work / "relief", a.work / "parts"
    subprocess.run(["g++", "-std=c++20", "-O3", "-march=native", "-ffp-contract=off", Path(__file__).with_name("relief.cpp"), "-lpng", "-lpthread", "-o", tool], check=True)
    if not (parts / "wide.bin").exists():
        subprocess.run([tool, "wide", a.work / "cache", parts], check=True)
    south = math.ceil((.5 + math.asinh(math.tan(math.radians(60))) / math.pi / 2) * 64)      # Antarctica has nothing finer than zoom 8
    todo = [(x, y) for x in range(64) for y in range(south) if not (parts / f"6_{x}_{y}.bin").exists()]
    with cf.ThreadPoolExecutor(a.hands) as pool:
        jobs = [pool.submit(subprocess.run, [tool, "part", a.work / "cache", parts, str(x), str(y), str(a.last)], check=True) for x, y in todo]
        for j in cf.as_completed(jobs):
            j.result()
    a.out.mkdir(parents=True, exist_ok=True)
    have, near, file = sorted(parts.glob("*.bin")), [], a.out / "relief.bin"
    join(have, file)
    for z in range(a.last + 1, 15):              # every zoom stands on the ones before it
        want = a.work / "near.txt"
        want.write_text("".join("%d %d %d\n" % t for t in around(places(a.site, a.shelf), z)), encoding="utf-8")
        subprocess.run([tool, "near", a.work / "cache", a.work / "near", file, want], check=True)
        near.append(a.work / "near" / f"near{z}.bin")
        join(have + near, file)


if __name__ == "__main__":
    main()
