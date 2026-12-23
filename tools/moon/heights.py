#!/usr/bin/env python3
"""Measured heights of the whole Moon for examples/planet/MoonHeights.h, from the laser altimeter LOLA of LRO.

    python3 tools/moon/heights.py OUT        # examples/solar/moon/heights; reads 8.5 GB from USGS, several minutes, needs numpy

OUT/heights.bin holds pieces of 256 x 256 heights, each a zlib stream of its own that the page fetches by its range:
the whole Moon at 32, 16 and 8 points a degree (950 m, 1.9 and 3.8 km) and 30 x 30 km around every landing place of
examples/craft/moon.json at 256 (118 m). OUT/heights.json tells where each piece begins.

Source: LOLA Global LDEM 118 m, LRO LOLA Team, GSFC/USGS Astrogeology, public domain,
https://astrogeology.usgs.gov/search/map/moon_lro_lola_dem_118m
"""
import json
import subprocess
import sys
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

URL = "https://asc-pds-services.s3.us-west-2.amazonaws.com/mosaic/Lunar_LRO_LOLA_Global_LDEM_118m_Mar2014.tif"
W, H, START = 92160, 46080, 738233          # rows of int16, half metres, from 90 N and 180 W; the picture begins after the header
SIZE, FINE, COARSE = 256, 256, 32           # side of a piece; points a degree of the source and of the finest whole level
UNIT = 2                                    # metres in one step of a whole level; the pieces of places keep half metres
ROOT = Path(__file__).resolve().parents[2]


def places():
    craft = json.loads((ROOT / "examples/craft/moon.json").read_text())["craft"]
    spots, out = sorted({(c["at"]["lat"], c["at"]["lon"]) for c in craft if c.get("at")}), []
    for lat, lon in spots:                  # one piece serves neighbours within 5 km
        y, x = int(np.clip((90 - lat) * FINE - SIZE / 2, 0, H - SIZE)), int(((lon + 180) * FINE - SIZE / 2) % W)
        narrow = max(np.cos(np.radians(lat)), .05)
        if not any(abs(y - b) < 42 and min(abs(x - a), W - abs(x - a)) * narrow < 42 * narrow and abs(x - a) < 42 for b, a in out):
            out.append((y, x))
    return out


def read(boxes):
    step = FINE // COARSE
    whole, near = np.zeros((H // step, W // step), np.float32), np.zeros((len(boxes), SIZE, SIZE), np.int16)
    row, count = step * W * 2, 40

    def part(first):
        n = min(count, H // step - first)
        for _ in range(6):
            data = subprocess.run(["curl", "-s", "-m", "600", "-r", f"{START + first * row}-{START + (first + n) * row - 1}", URL], capture_output=True).stdout
            if len(data) == n * row:
                break
        else:
            raise SystemExit(f"rows {first} do not come")
        for r in range(n):
            a, top = np.frombuffer(data, "<i2", step * W, r * row).reshape(step, W), (first + r) * step
            whole[first + r] = a.reshape(step, W // step, step).mean((0, 2), dtype=np.float32) * .5
            for k, (y, x) in enumerate(boxes):
                lo, hi = max(y, top), min(y + SIZE, top + step)
                if lo < hi:
                    near[k, lo - y:hi - y] = np.take(a[lo - top:hi - top], np.arange(x, x + SIZE) % W, axis=1)
    with ThreadPoolExecutor(12) as pool:
        list(pool.map(part, range(0, H // step, count)))
    return whole, near


def squeeze(v):
    """What is left after left + up - corner, zigzag, low bytes before high ones."""
    v = v.astype(np.int32)
    d = np.diff(np.diff(v, axis=0, prepend=0), axis=1, prepend=0)
    z = ((d << 1) ^ (d >> 31)).astype(np.uint32).ravel()
    if z.max() > 65535:
        raise SystemExit("a step too high")
    return zlib.compress((z & 255).astype(np.uint8).tobytes() + (z >> 8).astype(np.uint8).tobytes(), 9)


def even(a):
    """Towards a pole the columns crowd: a point there is the mean of its 950 m of the row, so the ground does not comb."""
    h, w = a.shape
    out = a.copy()
    for y in range(h):
        n = min(int(round(1 / np.cos(np.radians(90 - (y + .5) / h * 180)))), w // 2)
        if n > 1:
            for _ in range(2):
                r = np.concatenate([out[y], out[y, :n]]).astype(np.float64)
                c = np.concatenate([[0], np.cumsum(r)])
                out[y] = np.roll((c[n:n + w] - c[:w]) / n, n // 2)
    return out


def write(whole, near, boxes, out, unit=UNIT, fine=(FINE, .5), source="LOLA LDEM 118 m, LRO LOLA Team, GSFC/USGS", closer=None, **more):
    out.mkdir(parents=True, exist_ok=True)
    blob, levels, at = bytearray(), [], []

    def add(v):
        at.append(len(blob))
        blob.extend(squeeze(v))
    a = even(whole)
    for k in range(3):
        h, w = a.shape
        q = np.rint(a / unit)
        rows = -(-h // SIZE)
        q = np.pad(q, ((0, rows * SIZE - h), (0, 0)), mode="edge")
        levels.append({"width": w, "height": h, "columns": w // SIZE if w % SIZE == 0 else -(-w // SIZE), "rows": rows, "first": len(at)})
        q = np.pad(q, ((0, 0), (0, levels[-1]["columns"] * SIZE - w)), mode="wrap")
        for y in range(rows):
            for x in range(levels[-1]["columns"]):
                add(q[y * SIZE:(y + 1) * SIZE, x * SIZE:(x + 1) * SIZE])
        a = a.reshape(h // 2, 2, w // 2, 2).mean((1, 3))
    first = len(at)
    for v in near:
        add(v)
    at.append(len(blob))
    if closer:                              # pieces of another fineness, in a list of their own for the sake of older viewers
        begins, pieces = at, closer.pop("pieces")
        at = []
        for v in pieces:
            add(v)
        more["closer"] = {**closer, "at": at + [len(blob)]}
        at = begins
    (out / "heights.bin").write_bytes(blob)
    (out / "heights.json").write_text(json.dumps({"schema": 1, **more, "source": source, "size": SIZE, "unitM": unit, "levels": levels,
                                                  "places": {"first": first, "perDegree": fine[0], "unitM": fine[1], "corners": [c for b in boxes for c in b]}, "at": at}, separators=(",", ":")) + "\n")
    print(f"{len(at) - 1} pieces, {len(boxes)} of places, {len(blob) / 1e6:.1f} MB")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    spots = places()
    write(*read(spots), spots, Path(sys.argv[1]))
