#!/usr/bin/env python3
"""What the pictures of Viking and Mars Odyssey show between the pixels of our colour map of Mars, for examples/planet/MoonHeights.h.

    python3 tools/mars/tones.py OUT        # after heights.py, into the same files; reads 2 GB from USGS, needs numpy, scipy and Pillow

examples/planets/mars-color.jpg has a pixel of 5.2 km and is smoothed besides. A tone says how many times brighter than that map
a place is: 1.85 km between the points on the whole planet, 232 m in COUNTRY. Its mean over some tens of kilometres is one, so the
map keeps its colours and a tile with tones is no brighter than its neighbour without them.

The finer one is the heat of the day by THEMIS on Mars Odyssey, whose mosaic has no seams: at such sizes it is warm where the Sun
shines, cold in the shade. What follows the slopes that are measured is taken out, since the viewer lights them itself; light and
shade on finer ground stay, and so do its flows of lava.

Sources: Viking Colorized Global Mosaic 925 m, NASA/JPL/USGS Astrogeology, public domain,
https://astrogeology.usgs.gov/search/map/mars_viking_colorized_global_mosaic_925m;
THEMIS-IR Day Global Mosaic 100 m v12, NASA/JPL/ASU, public domain, https://www.mars.asu.edu/data/thm_dir_100m
"""
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

sys.path[:0] = [str(Path(__file__).resolve().parents[1] / "moon"), str(Path(__file__).resolve().parent)]
from heights import SIZE, even, squeeze  # noqa: E402  (tools/moon)
from usgs import BASE, MOLA, fine_heights, rows, sample, start  # noqa: E402

COLOUR = (BASE + "Mars_Viking_ClrMosaic_global_925m.tif", 23059, 11530)             # red, green and blue one after another
WARMTH = (BASE + "Mars_MO_THEMIS-IR-Day_mosaic_global_100m_v12.tif", 213390, 106696)    # from 0 E, not from 180 W
ROOT = Path(__file__).resolve().parents[2]
WHOLE, FINE = 32, 256                       # points a degree
UNIT = 1 / 32                               # of a natural logarithm of the brightness: 3 %
CLOSE = 1 / 80                              # the same of COUNTRY, where coarser steps are seen as terraces
STRIDE = SIZE - 56                          # as in heights.py
COUNTRY = [(26, 12, -141, -127)]            # north, south, west, east: Olympus Mons
DEPTH = .14                                 # how far the ground finer than the altimeter differs in brightness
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


def warm(n, s, w, e):
    """The logarithm of the heat of the day, 256 points a degree."""
    url, width, height = WARMTH
    per = width / 360
    top, left = int((90 - n) * per), int((w % 360) * per)
    seen = rows(url, start(url, height), width, top, int((n - s) * per))[:, left:left + int((e - w) * per)]
    seen = np.asarray(Image.fromarray(seen).convert("F").resize(((e - w) * FINE, (n - s) * FINE), Image.Resampling.BOX))
    return np.log(np.maximum(seen, 8) / 255)


def country(tone, north, south, west, east, seen=None, heights=None, sheer=0):
    """The same, 256 points a degree. The heat, the heights and `sheer`, if they are given, reach a degree further to all sides.

    sheer: 1 on walls whose shade is in their heights already. What is left there is shade too, by another Sun than ours, and it would put out the light."""
    n, s, w, e = north + 1, south - 1, west - 1, east + 1
    seen = warm(n, s, w, e) if seen is None else seen
    heights = fine_heights(n, s, w, e, FINE) if heights is None else heights
    fine = seen - blur(seen, 26)            # 6 km: what is wider the colour mosaic has
    fine -= lit(np.clip(fine, -.5, .5), blur(heights, .7), 60)
    # The contrast of the frames and the hours differ: each place is brought to the same, and black shadows are let go.
    fine *= DEPTH / np.sqrt(blur(np.clip(fine, -.2, .2) ** 2, 40) + .07 ** 2)
    fine = .15 * np.arcsinh(fine / .15)
    wide = sample(tone, (90 - n) * WHOLE + (np.arange(seen.shape[0]) + .5) / FINE * WHOLE - .5, (w + 180) * WHOLE + (np.arange(seen.shape[1]) + .5) / FINE * WHOLE - .5)
    return (wide + fine * (1 - .85 * sheer))[FINE:-FINE, FINE:-FINE]


def main(out):
    listed = json.loads((out / "heights.json").read_text(encoding="utf-8"))
    listed.pop("tones", None)
    blob = bytearray((out / "heights.bin").read_bytes()[:listed["closer"]["at"][-1]])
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
        fine = np.rint(country(tone, north, south, west, east) / CLOSE)
        for y in range(0, fine.shape[0] - SIZE + 1, STRIDE):
            for x in range(0, fine.shape[1] - SIZE + 1, STRIDE):
                add(fine[y:y + SIZE, x:x + SIZE])
                corners += [(90 - north) * FINE + y, (west + 180) * FINE + x]
    at.append(len(blob))
    listed["tones"] = {"source": "Viking Colorized Global Mosaic 925 m, NASA/JPL/USGS; THEMIS-IR Day 100 m, NASA/JPL/ASU", "size": SIZE, "unitM": UNIT, "radiusM": listed["radiusM"], "nearM": 1600, "levels": levels,
                       "places": {"first": first, "perDegree": FINE, "unitM": CLOSE, "corners": corners}, "at": at}
    (out / "heights.bin").write_bytes(blob)
    (out / "heights.json").write_text(json.dumps(listed, separators=(",", ":")) + "\n", encoding="utf-8")
    print(f"tones: {first} pieces of the planet, {len(at) - 1 - first} of places, {(before - at[0]) / 1e6:.1f} and {(len(blob) - before) / 1e6:.1f} MB; {len(blob) / 1e6:.1f} MB in all")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(Path(sys.argv[1]))
