"""Heights of the Earth for the application without a network (docs/desktop.md).

    python3 tools/desktop/relief.py CACHE OUT --site GH_PAGES --shelf CITIES [--whole 6]

The open Terrain Tiles (Mapzen, AWS Open Data) are downloaded once into CACHE and written into OUT/terrarium/z/x/y.png:
the whole Earth down to the zoom --whole, and the finer ones around the places of the site, its famous buildings, its ready towns.
Heights are rounded to a step far below what a tile of that zoom can show: the last bits are noise and hold most of the file.
OUT/sources.json keeps the names of the sources of every tile: the scene needs them (planet/Heights.h), the licences ask for them.
"""
import argparse
import concurrent.futures as cf
import io
import json
import math
import re
import time
import urllib.error
import urllib.request
from pathlib import Path

import numpy as np
from PIL import Image

STORE = "https://s3.amazonaws.com/elevation-tiles-prod/"


def fetch(cache, name):
    """The tile and its sources; the cache keeps both."""
    f, by = cache / (name + ".png"), cache / (name + ".txt")
    if not by.exists():
        f.parent.mkdir(parents=True, exist_ok=True)
        for turn in range(6):
            try:
                with urllib.request.urlopen(STORE + name + ".png", timeout=30) as r:
                    data, sources = r.read(), r.headers.get("x-amz-meta-x-imagery-sources") or ""
                break
            except (urllib.error.URLError, OSError) as e:
                if turn == 5 or getattr(e, "code", 0) == 404:
                    raise
                time.sleep(1 + 2 * turn)
        f.write_bytes(data)
        by.write_text(sources, encoding="utf-8")
    return f.read_bytes(), by.read_text(encoding="utf-8")


def step(z):
    """Metres: 4 on the map of the whole Earth, 1/8 in the finest tiles."""
    return 4 if z < 7 else 2 if z < 9 else 1 if z < 11 else .5 if z < 13 else .125


def pack(data, z):
    a = np.asarray(Image.open(io.BytesIO(data)).convert("RGB")).astype(np.int64)
    v, k = (a[..., 0] << 16) + (a[..., 1] << 8) + a[..., 2], int(step(z) * 256)
    q = (v + k // 2) // k * k
    zero = 32768 << 8                            # zero is the sea for the scene: nothing may become it or leave it
    q = np.where((q == zero) & (v != zero), np.where(v > zero, zero + k, zero - k), q)
    out = np.stack([q >> 16, q >> 8 & 255, q & 255], -1).astype(np.uint8)
    b = io.BytesIO()
    Image.fromarray(out).save(b, "PNG", compress_level=6)
    return min(b.getvalue(), data, key=len)


def one(job):
    cache, out, z, x, y = job
    name = f"terrarium/{z}/{x}/{y}"
    data, by = fetch(cache, name)
    f = out / (name + ".png")
    if not f.exists():
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_bytes(pack(data, z))
    return name, by, f.stat().st_size


def tile(lat, lon, z):
    s = math.sin(math.radians(lat))
    return (lon / 360 + .5) * 2 ** z, (.5 - math.log((1 + s) / (1 - s)) / (4 * math.pi)) * 2 ** z


def places(site, shelf):
    """[lat, lon, finest zoom] of all that the site shows of the Earth from near."""
    out = {(-2.65, 37.26, 14)}                       # the walk in Amboseli
    for p in json.loads((site / "places" / "earth.json").read_text(encoding="utf-8"))["places"]:
        out |= {(round(q["lat"], 4), round(q["lon"], 4), 14) for q in [p.get("at"), *p.get("parts", []), *p.get("sights", [])] if q and "lat" in q}
    marks = (Path(__file__).resolve().parents[2] / "examples" / "planet" / "Landmarks.h").read_text(encoding="utf-8")
    out |= {(round(float(a), 4), round(float(o), 4), 14) for a, o in re.findall(r'\{"\w+",\s*(-?[\d.]+),\s*(-?[\d.]+)', marks)}
    for f in (shelf / "cells").glob("*.bin"):
        x, y = map(int, f.stem.split("-"))
        out.add((round(math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * (y + .5) / 16384)))), 4), round((x + .5) / 16384 * 360 - 180, 4), 14))
    return sorted(out)


def chosen(whole, sites):
    want = {(z, x, y) for z in range(whole + 1) for x in range(2 ** z) for y in range(2 ** z)}
    for lat, lon, finest in sites:
        if abs(lat) > 84:
            continue
        for z in range(whole + 1, int(finest) + 1):
            x, y = tile(lat, lon, z)
            for i in (-1, 0, 1):
                for j in (-1, 0, 1):
                    a, b = int(x) + i, int(y) + j
                    if 0 <= b < 2 ** z:
                        want.add((z, a % 2 ** z, b))
    return sorted(want)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("cache", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--site", type=Path, required=True)
    ap.add_argument("--shelf", type=Path, required=True)
    ap.add_argument("--whole", type=int, default=6)
    a = ap.parse_args()
    jobs = [(a.cache, a.out, *t) for t in chosen(a.whole, places(a.site, a.shelf))]
    with cf.ThreadPoolExecutor(32) as pool:          # the net first: it waits, the packing computes
        for i, _ in enumerate(pool.map(lambda j: fetch(j[0], f"terrarium/{j[2]}/{j[3]}/{j[4]}"), jobs)):
            if i % 2000 == 0:
                print(i, "of", len(jobs), flush=True)
    names, size, by_zoom = {}, 0, {}
    with cf.ProcessPoolExecutor() as pool:
        for name, by, n in pool.map(one, jobs, chunksize=32):
            names.setdefault(by, []).append(name[10:])
            size += n
            z = int(name.split("/")[1])
            by_zoom[z] = by_zoom.get(z, 0) + n
    (a.out / "sources.json").write_text(json.dumps(names, separators=(",", ":")), encoding="utf-8")
    print(len(jobs), "tiles,", round(size / 1e6), "MB,", {z: round(n / 1e6, 1) for z, n in by_zoom.items()})


if __name__ == "__main__":
    main()
