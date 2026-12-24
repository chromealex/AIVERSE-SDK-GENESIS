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


def join(parts, out, take=False):
    """Puts the pieces relief.cpp and towns.cpp leave behind what is in `out` already, and writes the list of all tiles anew: what Shelf.h reads.
    take: every piece leaves the disk once it is in, where there is no room for two."""
    kinds = ("<u4", "<u8", "<u4", "u1")            # key, place, size, a byte
    held, end = [[np.zeros(0, k)] for k in kinds], 0
    with open(out, "r+b" if out.exists() else "w+b") as f:
        size = f.seek(0, 2)
        if size:
            f.seek(size - 8)
            tail = f.read()
            n = int(np.frombuffer(tail, "<u4", 1)[0])
            if tail[4:] != b"RLF2":
                raise SystemExit(f"{out}: it was not finished, begin anew")
            end = size - 8 - 17 * n
            f.seek(end)
            for h, k in zip(held, kinds):
                h.append(np.frombuffer(f.read(n * np.dtype(k).itemsize), k))
            f.truncate(end)
            f.seek(end)
        for p in parts:
            b, at, rows = p.read_bytes(), 0, []
            while at < len(b):
                z, x, y, m = np.frombuffer(b, "<u4", 4, at).tolist()
                rows.append((z << 28 | x << 14 | y, end + at + 17, m, b[at + 16]))
                at += 17 + m
            f.write(b)
            end += len(b)
            for h, k, c in zip(held, kinds, zip(*rows)):
                h.append(np.array(c, k))
            if take:
                f.flush()
                p.unlink()
        columns = [np.concatenate(h) for h in held]
        order = np.argsort(columns[0], kind="stable")
        if (np.diff(columns[0][order].astype(np.int64)) == 0).any():
            raise SystemExit("a tile twice")
        for c in columns:
            f.write(c[order].tobytes())
        f.write(np.uint32(len(order)).tobytes() + b"RLF2")
        print(out.name, len(order), "tiles,", round(f.tell() / 1e6), "MB")


def table(b):
    n = int(np.frombuffer(b[-8:-4], "<u4")[0])
    end = len(b) - 8 - 17 * n
    return [np.frombuffer(b[end + a * n:end + z * n], k) for a, z, k in ((0, 4, "<u4"), (4, 12, "<u8"), (12, 16, "<u4"), (16, 17, "u1"))]


def rewrite(b, keep, new):
    """The tiles `keep` of the mapped file `b` as a file of their own."""
    key, at, size, mark = table(b)
    keep = keep[np.argsort(at[keep])]
    end, place = 0, np.zeros(len(keep), "<u8")
    with open(new, "wb") as f:
        for j, i in enumerate(keep.tolist()):
            a, m = int(at[i]), int(size[i])
            f.write(b[a - 17:a + m])
            place[j] = end + 17
            end += 17 + m
        o = np.argsort(key[keep], kind="stable")
        for c in (key[keep][o], place[o], size[keep][o], mark[keep][o]):
            f.write(c.tobytes())
        f.write(np.uint32(len(keep)).tobytes() + b"RLF2")


def trim(old, new, lat=60, rms=5, worst=40):
    """`old` without the tiles of zoom 11 beyond `lat` degrees that zoom 10 tells as well: it is off by less than `rms` metres, nowhere by `worst`.
    A point of zoom 10 is 76 m at 60 degrees and 52 m at 70. Tiles that finer ones stand on stay."""
    b = np.memmap(old, mode="r")
    key = table(b)[0]
    z, x, y = key >> 28, key >> 14 & 16383, key & 16383
    edge = (.5 - math.asinh(math.tan(math.radians(lat))) / math.pi / 2) * 2048
    base = np.unique(np.concatenate([(x[z == q] >> q - 11) << 14 | y[z == q] >> q - 11 for q in range(12, 15)]))
    may = np.flatnonzero((z == 11) & (y + 1 <= edge) & ~np.isin(x << 14 | y, base))
    bare = Path(str(new) + ".bare")
    rewrite(b, np.setdiff1d(np.arange(len(key)), may), bare)

    tool = Path(str(new) + ".loss")
    subprocess.run(["c++", "-std=c++20", "-O3", "-ffp-contract=off", Path(__file__).with_name("loss.cpp"), "-lpthread", "-o", tool], check=True)
    said = subprocess.run([tool, old, bare], input="".join("%d %d\n" % t for t in zip(x[may].tolist(), y[may].tolist())), capture_output=True, text=True, check=True).stdout
    Path(str(new) + ".txt").write_text(said)      # for another choice of the limits
    off = np.array(said.split(), np.float32).reshape(-1, 4)
    drop = may[(off[:, 2] < rms) & (off[:, 3] < worst)]
    tool.unlink()
    bare.unlink()
    rewrite(b, np.setdiff1d(np.arange(len(key)), drop), new)
    print(len(drop), "of", len(may), "tiles left out,", round((Path(old).stat().st_size - Path(new).stat().st_size) / 1e6), "MB")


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
    file = a.out / "relief.bin"
    file.unlink(missing_ok=True)
    join(sorted(parts.glob("*.bin")), file)
    for z in range(a.last + 1, 15):              # every zoom stands on the ones before it
        want = a.work / "near.txt"
        want.write_text("".join("%d %d %d\n" % t for t in around(places(a.site, a.shelf), z)), encoding="utf-8")
        subprocess.run([tool, "near", a.work / "cache", a.work / "near", file, want], check=True)
        join([a.work / "near" / f"near{z}.bin"], file)


if __name__ == "__main__":
    main()
