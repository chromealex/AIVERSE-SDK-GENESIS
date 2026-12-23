"""Houses, ways, ground and shores of the whole Earth for the application without a network, in one file (docs/desktop.md).

    python3 tools/desktop/towns.py WORK OUT --site GH_PAGES --shelf CITIES [--full 560000] [--hands 4]

Overture Maps come as vector tiles in PMTiles files over a quick net, 350 GB, and leave the disk as soon as towns.cpp has packed them: WORK holds the
packed squares, so a broken run goes on where it stopped. OUT gets towns.bin, the file of Shelf.h. --full: a tile of zoom 14 whose houses and ways take
as many bytes zipped, or more, is kept with the outline of every house; of the others the ways and the water stay, and how many houses stand where.
"""
import argparse
import concurrent.futures as cf
import gzip
import multiprocessing as mp
import random
import re
import struct
import subprocess
import urllib.request
from pathlib import Path

import numpy as np

from relief import around, join, places

STORE = "https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/"
SHELVES = {"buildings": 14, "transportation": 14, "base": 13, "shore": 11}


def get(name, at, size):
    for turn in range(6):
        try:
            b = urllib.request.urlopen(urllib.request.Request(STORE + name, headers={"Range": f"bytes={at}-{at + size - 1}"}), timeout=90).read()
            if len(b) == size:
                return b
        except OSError as e:
            print(name, e, flush=True)
    raise SystemExit("the net does not answer")


def directory(b):
    """Four columns of numbers of seven bits a byte: tile, run, size, place."""
    a = np.frombuffer(b, np.uint8)
    end = np.flatnonzero(a < 128)
    start = np.r_[0, end[:-1] + 1]
    n, v = end - start + 1, np.zeros(len(end), np.uint64)
    for k in range(int(n.max())):
        m = n > k
        v[m] |= (a[start[m] + k].astype(np.uint64) & np.uint64(127)) << np.uint64(7 * k)
    c = int(v[0])
    size, at = v[1 + 2 * c:1 + 3 * c].astype(np.int64), v[1 + 3 * c:1 + 4 * c].astype(np.int64)
    before = np.r_[0, np.cumsum(size)[:-1]]
    known = np.maximum.accumulate(np.where(at, np.arange(c), 0))            # a zero: right after the one before
    return np.cumsum(v[1:1 + c]).astype(np.int64), v[1 + c:1 + 2 * c].astype(np.int64), size, at[known] - 1 + before - before[known]


def places_of(name, z):
    """All tiles of one zoom: number on the curve, run, size, place in the file."""
    head = struct.unpack("<12Q", get(name, 8, 96))
    root = directory(gzip.decompress(get(name, head[0], head[1])))
    first, last = (4 ** z - 1) // 3, (4 ** (z + 1) - 1) // 3
    if (root[1] > 0).any():
        raise SystemExit(name + ": tiles in the root")
    ends = np.r_[root[0][1:], 1 << 62]
    leaves = np.flatnonzero((ends > first) & (root[0] < last))
    with cf.ThreadPoolExecutor(32) as pool:
        got = list(pool.map(lambda k: directory(gzip.decompress(get(name, head[4] + int(root[3][k]), int(root[2][k])))), leaves))
    i, run, size, at = (np.concatenate(c) for c in zip(*got))
    m = (i + run > first) & (i < last) & (run > 0)
    return i[m] - first, run[m], size[m], at[m] + head[6]


def xy(z, d):
    """The curve of Hilbert back to columns and rows."""
    d = np.asarray(d, np.int64).copy()
    x, y, s = np.zeros_like(d), np.zeros_like(d), 1
    for _ in range(z):
        a = 1 & (d >> 1)
        b = 1 & (d ^ a)
        f = b == 0
        g = f & (a == 1)
        x[g], y[g] = s - 1 - x[g], s - 1 - y[g]
        x[f], y[f] = y[f].copy(), x[f].copy()
        x += s * a
        y += s * b
        d >>= 2
        s *= 2
    return x, y


def fetch(theme, lo, hi):
    """{place in the directory: bytes} of the tiles from lo to hi, by ranges that run on."""
    i, run, size, at = shelves[theme]
    a = np.searchsorted(i, lo)
    if a and i[a - 1] + run[a - 1] > lo:
        a -= 1
    k = np.arange(a, np.searchsorted(i, hi))
    runs, out = [], {}
    for q in k[np.argsort(at[k], kind="stable")].tolist():
        o, n = int(at[q]), int(size[q])
        if runs and o - runs[-1][1] < 1 << 19 and o + n - runs[-1][0] < 16 << 20:
            runs[-1][1] = max(runs[-1][1], o + n)
            runs[-1][2].append(q)
        else:
            runs.append([o, o + n, [q]])

    def one(r):
        b = get(names[theme], r[0], r[1] - r[0])
        for q in r[2]:
            out[q] = b[int(at[q]) - r[0]:int(at[q]) - r[0] + int(size[q])]
    with cf.ThreadPoolExecutor(6) as pool:
        list(pool.map(one, runs))
    return out


def records(f, b0, b1, full, known):
    """What towns.cpp reads: the squares of zoom 10 from b0 to b1 along the curve."""
    tiles, whole = {}, set()
    for j, theme in enumerate(("buildings", "transportation")):
        i, run = shelves[theme][:2]
        for q, b in fetch(theme, b0 << 8, b1 << 8).items():
            for t in range(int(i[q]), int(i[q] + run[q])):
                tiles.setdefault(t, [b"", b""])[j] = b
    ids = sorted(tiles)
    for t, x, y in zip(ids, *(c.tolist() for c in xy(14, ids))):
        u, v = tiles[t]
        w = len(u) + len(v) >= full or (x, y) in known
        if w:
            whole.add(t >> 2)
        f.write(struct.pack("<5I", 14 + 256 * w, x, y, len(u), len(v)) + u + v)
    for theme in ("base", "shore"):
        z = SHELVES[theme]
        i, run = shelves[theme][:2]
        for q, b in sorted(fetch(theme, b0 << 2 * (z - 10), b1 << 2 * (z - 10)).items()):
            if run[q] == 1:                      # runs are open sea and desert
                x, y = xy(z, [i[q]])
                f.write(struct.pack("<5I", z + 256 * (z == 11 or int(i[q]) in whole), int(x[0]), int(y[0]), 0, len(b)) + b)


def one(job):
    b0, b1, out, tool, habits, full, known = job
    f = out / f"{b0}.bin"
    if f.exists():
        return
    raw, part = out / f"{b0}.raw", f.with_suffix(".part")
    with open(raw, "wb") as r:
        records(r, b0, b1, full, known)
    subprocess.run([tool, "pack", raw, habits, part], check=True, stdout=subprocess.DEVNULL)
    raw.unlink()
    part.rename(f)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    for n in ("work", "out"):
        ap.add_argument(n, type=Path)
    for n in ("site", "shelf"):
        ap.add_argument("--" + n, type=Path, required=True)
    ap.add_argument("--full", type=int, default=560000)
    ap.add_argument("--hands", type=int, default=4)
    a = ap.parse_args()
    global shelves, names
    here, parts = Path(__file__).resolve().parent, a.work / "parts"
    parts.mkdir(parents=True, exist_ok=True)
    tool, habits, kept = a.work / "towns", a.work / "habits", a.work / "release.txt"
    subprocess.run(["g++", "-std=c++20", "-O3", "-march=native", "-ffp-contract=off", "-Wno-misleading-indentation", f"-I{here.parents[1] / 'examples'}", here / "towns.cpp", "-lz", "-o", tool], check=True)
    if not kept.exists():                        # one release for the whole run
        listing = urllib.request.urlopen(STORE + "?list-type=2&prefix=tiles/&delimiter=/", timeout=60).read().decode()
        kept.write_text(sorted(re.findall(r"<Prefix>tiles/([\d.-]+)/</Prefix>", listing))[-1], encoding="utf-8")
    names = {t: f"tiles/{kept.read_text(encoding='utf-8')}/{'base' if t == 'shore' else t}.pmtiles" for t in SHELVES}
    shelves = {t: places_of(names[t], z) for t, z in SHELVES.items()}
    known = {(x, y) for _, x, y in around(places(a.site, a.shelf), 14)}
    weight = np.zeros(1 << 20)
    for t, z in SHELVES.items():
        i, run, size, _ = shelves[t]
        np.add.at(weight, i[run == 1] >> 2 * (z - 10), size[run == 1] + 100)
        np.add.at(weight, i[run > 1] >> 2 * (z - 10), 100)
    blocks = np.flatnonzero(weight)
    if not habits.exists():                      # learnt from squares of all kinds, wide deserts and large towns alike
        rng, some = random.Random(1), a.work / "some.raw"
        with open(some, "wb") as f:
            for lo, hi, n in ((0, 1e5, 40), (1e5, 1e6, 30), (1e6, 1e7, 12), (1e7, 1e12, 4)):
                for b in rng.sample(blocks[(weight[blocks] >= lo) & (weight[blocks] < hi)].tolist(), n):
                    records(f, b, b + 1, a.full, known)
        subprocess.run([tool, "learn", some, habits], check=True)
        some.unlink()
    jobs, start, size = [], int(blocks[0]), 0
    for b, after in zip(blocks.tolist(), blocks[1:].tolist() + [None]):
        size += weight[b] + 20000
        if size > 6e7 or after is None or b + 1 - start > 20000:
            jobs.append((start, b + 1, parts, tool, habits, a.full, known))
            start, size = after, 0
    random.Random(1).shuffle(jobs)
    with mp.get_context("fork").Pool(a.hands) as pool:
        for n, _ in enumerate(pool.imap_unordered(one, jobs)):
            if n % 100 == 0:
                print(n, "of", len(jobs), flush=True)
    finish(sorted(parts.glob("*.bin")), habits, a.work, a.out)


def finish(parts, habits, work, out):
    """The habits lie in front as tiles 0/0..3/0: the reader starts from them."""
    b = habits.read_bytes()
    n = len(b) // 4
    with open(work / "habits.bin", "wb") as f:
        for k in range(4):
            f.write(struct.pack("<4IB", 0, k, 0, n, 0) + b[k * n:k * n + n])
    out.mkdir(parents=True, exist_ok=True)
    (out / "towns.bin").unlink(missing_ok=True)
    join([work / "habits.bin", *parts], out / "towns.bin")


if __name__ == "__main__":
    main()
