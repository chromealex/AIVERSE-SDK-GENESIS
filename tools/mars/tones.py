#!/usr/bin/env python3
"""What the pictures of the Viking orbiters show between the pixels of our colour map of Mars, for examples/planet/MoonHeights.h.

    python3 tools/mars/tones.py OUT        # after heights.py, into the same files; reads 0.6 GB from USGS, needs numpy, scipy and Pillow

examples/planets/mars-color.jpg has a pixel of 5.2 km and is smoothed besides. A tone says how many times brighter than that map
a place is: 1.85 km between the points on the whole planet, 232 m in COUNTRY. Its mean over some tens of kilometres is one, so the
map keeps its colours and a tile with tones is no brighter than its neighbour without them.

The Sun stood low over Viking. What follows the slopes that the altimeter has measured is taken out, since the viewer lights them
itself; light and shade on ground finer than the altimeter sees stay, and so do its flows of lava.

Sources: Viking Colorized Global Mosaic 925 m and Viking MDIM2.1 Global Mosaic 232 m, NASA/JPL/USGS Astrogeology, public domain,
https://astrogeology.usgs.gov/search/map/mars_viking_colorized_global_mosaic_925m,
https://astrogeology.usgs.gov/search/map/mars_viking_global_mosaic_232m
"""
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, uniform_filter1d

sys.path[:0] = [str(Path(__file__).resolve().parents[1] / "moon"), str(Path(__file__).resolve().parent)]
from heights import SIZE, even, squeeze  # noqa: E402  (tools/moon)
from usgs import BASE, MOLA, fine_heights, rows, sample, start  # noqa: E402

COLOUR = (BASE + "Mars_Viking_ClrMosaic_global_925m.tif", 23059, 11530)             # red, green and blue one after another
SHADE = (BASE + "Mars_Viking_MDIM21_Mosaic_global_232m.tif", 92160, 46080)
ROOT = Path(__file__).resolve().parents[2]
WHOLE, FINE = 32, 256                       # points a degree
UNIT = 1 / 32                               # of a natural logarithm of the brightness: 3 %
STRIDE = SIZE - 56                          # as in heights.py
COUNTRY = [(26, 12, -141, -127)]            # north, south, west, east: Olympus Mons
DEPTH = .11                                 # how far the ground finer than the altimeter differs in brightness
SOFT = .62                                  # the mosaics are stretched: our map has this share of their contrast


def blur(a, sigma):
    return gaussian_filter(a, sigma, mode=("nearest", "wrap") if a.shape[1] == 2 * a.shape[0] else "nearest", truncate=3)


def lit(tone, height, near):
    """The part of the tone that follows the slopes, with the Sun of each frame: least squares in windows of `near` points."""
    gy, gx = np.gradient(height)
    xx, yy, xy = (blur(a, near) for a in (gx * gx, gy * gy, gx * gy))
    tx, ty = blur(tone * gx, near), blur(tone * gy, near)
    more = .02 * (xx + yy) + 1e-3 * float(np.mean(xx + yy)) + 1e-9
    xx, yy = xx + more, yy + more
    det = xx * yy - xy * xy
    return (tx * yy - ty * xy) / det * gx + (ty * xx - tx * xy) / det * gy


def whole():
    """The logarithm of the tone on the whole planet, 32 points a degree."""
    url, width, height = COLOUR
    offsets = start(url, height, 3)
    seen = np.zeros((180 * WHOLE, 360 * WHOLE), np.float32)
    for band, share in ((0, .7), (1, .3)):  # blue holds the clouds
        a = rows(url, offsets, width, 0, height, band=band, height=height).astype(np.float32)
        a[:, 0] = a[:, 1]
        a = np.asarray(Image.fromarray(a, "F").resize((360 * WHOLE, 180 * WHOLE), Image.Resampling.BOX))
        seen += share * np.maximum(a, 8)
    seen = SOFT * 2 * np.log(seen / 255)
    ours = np.asarray(Image.open(ROOT / "examples/planets/mars-color.jpg").convert("RGB"), np.float32) / 255
    ours = np.log(ours * ours @ np.float32([.2126, .7152, .0722]) + 1e-3)
    ours = sample(ours, (np.arange(180 * WHOLE) + .5) / (180 * WHOLE) * ours.shape[0] - .5, (np.arange(360 * WHOLE) + .5) / (360 * WHOLE) * ours.shape[1] - .5)
    height = np.zeros_like(seen)
    url, w, h, first = MOLA
    for top in range(0, h, 1920):
        a = rows(url, first + np.arange(h, dtype=np.int64) * w * 2, w, top, 1920, "<i2")
        height[top // 4:top // 4 + 480] = a.reshape(480, 4, w // 4, 4).mean((1, 3), dtype=np.float32)
    detail = seen - blur(seen, 20)          # 37 km
    detail -= lit(detail, height, 40)
    tone = detail - (ours - blur(ours, 20))
    tone -= blur(tone, 20)
    lat = np.abs(90 - (np.arange(180 * WHOLE) + .5) / WHOLE)
    return np.clip(tone, -.6, .6) * np.clip((86 - lat) / 6, 0, 1)[:, None].astype(np.float32)


def seams(a):
    """1 along the edges of the frames, long straight steps within 16 degrees of a meridian or a parallel."""
    out = np.zeros_like(a)
    for turned in (False, True):
        b = a.T if turned else a
        step = np.clip(np.diff(b, axis=1, append=b[:, -1:]), -.2, .2)
        rowsOf, line = np.arange(b.shape[0]), np.arange(b.shape[1])
        best = np.zeros_like(b)

        def lean(angle):
            shift = np.rint(rowsOf * np.tan(np.radians(angle))).astype(int)
            slanted = np.stack([np.take(step[y], line + shift[y], mode="wrap") for y in rowsOf])
            slanted = np.abs(uniform_filter1d(slanted, 81, axis=0))
            return np.stack([np.take(slanted[y], line - shift[y], mode="wrap") for y in rowsOf])
        with ThreadPoolExecutor(4) as pool:
            for r in pool.map(lean, range(-16, 17)):
                np.maximum(best, r, out=best)
        out = np.maximum(out, best.T if turned else best)
    lone = out / (4 * blur(out, 25) + .01)     # flows of lava run side by side, a frame has one edge
    return np.clip(blur(np.clip(lone * 2 - 1, 0, 1), 3) * 4, 0, 1)


def country(tone, north, south, west, east):
    """The same, 256 points a degree."""
    n, s, w, e = north + 1, south - 1, west - 1, east + 1
    url, width, height = SHADE
    seen = rows(url, start(url, height), width, (90 - n) * FINE, (n - s) * FINE)[:, (w + 180) * FINE:(e + 180) * FINE].astype(np.float32)
    seen = np.log(np.maximum(seen, 8) / 255) * SOFT * 2
    fine = seen - blur(seen, 12)            # 2.8 km: wider than that the colour mosaic has fewer seams
    fine -= lit(np.clip(fine, -.5, .5), blur(fine_heights(n, s, w, e, FINE), .7), 60)
    # Frames differ in haze and in the height of the Sun: each is brought to the same contrast, and black shadows are let go.
    haze = np.sqrt(blur((fine - blur(fine, 1.5)) ** 2, 40) / (blur(fine ** 2, 40) + 1e-5))      # a frame without fine lines saw dust in the air
    fine *= DEPTH / np.sqrt(blur(np.clip(fine, -.2, .2) ** 2, 40) + (.5 * DEPTH) ** 2)
    fine = .25 * np.tanh(fine / .25) * np.clip((haze - .22) / .05, 0, 1) * (1 - seams(fine))
    wide = sample(tone, (90 - n) * WHOLE + (np.arange(seen.shape[0]) + .5) / FINE * WHOLE - .5, (w + 180) * WHOLE + (np.arange(seen.shape[1]) + .5) / FINE * WHOLE - .5)
    return (wide + fine)[FINE:-FINE, FINE:-FINE]


def main(out):
    listed = json.loads((out / "heights.json").read_text(encoding="utf-8"))
    listed.pop("tones", None)
    blob = bytearray((out / "heights.bin").read_bytes()[:listed["at"][-1]])
    at, levels, corners = [], [], []

    def add(v):
        at.append(len(blob))
        blob.extend(squeeze(v))
    tone = whole()
    a = even(tone)
    for _ in range(3):
        h, w = a.shape
        down, across = -(-h // SIZE), -(-w // SIZE)
        q = np.pad(np.pad(np.rint(a / UNIT), ((0, down * SIZE - h), (0, 0)), mode="edge"), ((0, 0), (0, across * SIZE - w)), mode="wrap")
        levels.append({"width": w, "height": h, "columns": across, "rows": down, "first": len(at)})
        for y in range(down):
            for x in range(across):
                add(q[y * SIZE:(y + 1) * SIZE, x * SIZE:(x + 1) * SIZE])
        a = a.reshape(h // 2, 2, w // 2, 2).mean((1, 3))
    first, before = len(at), len(blob)
    for north, south, west, east in COUNTRY:
        fine = np.rint(country(tone, north, south, west, east) / UNIT)
        for y in range(0, fine.shape[0] - SIZE + 1, STRIDE):
            for x in range(0, fine.shape[1] - SIZE + 1, STRIDE):
                add(fine[y:y + SIZE, x:x + SIZE])
                corners += [(90 - north) * FINE + y, (west + 180) * FINE + x]
    at.append(len(blob))
    listed["tones"] = {"source": "Viking Colorized Global Mosaic 925 m, MDIM2.1 232 m, NASA/JPL/USGS", "size": SIZE, "unitM": UNIT, "radiusM": listed["radiusM"], "levels": levels,
                       "places": {"first": first, "perDegree": FINE, "unitM": UNIT, "nearM": 1000, "corners": corners}, "at": at}
    (out / "heights.bin").write_bytes(blob)
    (out / "heights.json").write_text(json.dumps(listed, separators=(",", ":")) + "\n", encoding="utf-8")
    print(f"tones: {first} pieces of the planet, {len(at) - 1 - first} of places, {(before - at[0]) / 1e6:.1f} and {(len(blob) - before) / 1e6:.1f} MB; {len(blob) / 1e6:.1f} MB in all")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(Path(sys.argv[1]))
