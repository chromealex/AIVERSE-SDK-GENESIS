#!/usr/bin/env python3
"""Stars and the Milky Way for the sky of the world viewer (examples/world/Sky.h).

    python3 tools/world/sky.py HYGDATA.csv MILKYWAY.jpg examples/world/data
    python3 tools/world/sky.py HYGDATA.csv - examples/world/data                only the stars

HYGDATA.csv  hyg/CURRENT/hygdata_v41.csv of github.com/astronexus/HYG-Database (Hipparcos, Yale, Gliese; CC BY-SA 4.0)
MILKYWAY.jpg  the sky of Gaia EDR3 without foreground stars, galactic, rendered by Kevin Loch (bsrender; ESA/Gaia/DPAC;
             CC BY-SA 4.0): commons.wikimedia.org, "Milky Way 360 equirectangular rendering with foreground stars removed";
             3840x1920 also in the npm package astraeus-data, src/textures/milky-way.jpg

stars.bin, 10 bytes a star, the brightest from here first, little endian, ICRF:
  int16 x, y, z     direction from the Sun, 32767 = 1
  uint16 distance   parsecs: 0.5 * 2^(n/2048)
  uint8 light       absolute visual magnitude: n/8 - 12
  uint8 colour      temperature, K: 2000 * 20^(n/255)
Stars without a measured parallax stand 1000 pc away, with the brightness they have in our sky. Those of open clusters stand at the
distances of clusters/hipparcos.json (tools/world/clusters.py, Gaia DR3): Hipparcos had put some of them tens of parsecs off.

milkyway.jpg, galactic coordinates, the centre in the middle, longitude grows to the left, north above. Light and dust are
measured; the colours are half as strong as in the render, and bright dots off the band are taken out.
"""
import csv, json, math, sys
from pathlib import Path

import numpy as np
from PIL import Image

FAINT, NEAR = 7.8, 15       # stars down to this magnitude, and all that is known within so many parsecs


def temperature(bv):        # Ballesteros 2012
    return 4600 * (1 / (.92 * bv + 1.7) + 1 / (.92 * bv + .62))


def stars(path):
    out, places = [], json.loads((Path(__file__).resolve().parents[2] / "examples/world/clusters/hipparcos.json").read_text())
    for r in csv.DictReader(open(path, encoding="utf-8")):
        if r["proper"] == "Sol":
            continue
        mag, d = float(r["mag"]), float(r["dist"])
        if d <= 0 or d >= 1e5:
            d = 1000.0
        d = places.get(r["hip"], d)
        if mag > FAINT and d > NEAR:
            continue
        a, b = float(r["ra"]) * math.pi / 12, float(r["dec"]) * math.pi / 180
        k = temperature(min(max(float(r["ci"] or .6), -.35), 2.2))
        out.append((mag, [math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b)], d, mag - 5 * math.log10(d / 10), k))
    out.sort(key=lambda q: q[0])
    rec = np.zeros(len(out), np.dtype([("p", "<i2", 3), ("d", "<u2"), ("m", "u1"), ("t", "u1")]))
    rec["p"] = np.round(np.array([q[1] for q in out]) * 32767)
    rec["d"] = np.clip(np.round(np.log2(np.array([q[2] for q in out]) / .5) * 2048), 0, 65535)
    rec["m"] = np.clip(np.round((np.array([q[3] for q in out]) + 12) * 8), 0, 255)
    rec["t"] = np.clip(np.round(np.log(np.array([q[4] for q in out]) / 2000) / math.log(20) * 255), 0, 255)
    return rec


def milkyway(path):
    from scipy.ndimage import gaussian_filter, median_filter
    a = np.asarray(Image.open(path).convert("RGB"), np.float32) / 255
    # Clusters and leftovers of single stars away from the band: the catalogue draws stars.
    calm = np.stack([median_filter(a[..., k], 9, mode="wrap") for k in range(3)], -1)
    a = np.where((a.max(-1) > calm.max(-1) * 1.35 + .10)[..., None], calm, a)
    # Where there is little light the picture is mostly noise: smoothed there, untouched in the band.
    soft = np.stack([gaussian_filter(a[..., k], 5, mode=("nearest", "wrap")) for k in range(3)], -1)
    k = np.clip((soft.max(-1) - .10) / .22, 0, 1)[..., None]
    a = soft + (a - soft) * k * k * (3 - 2 * k)
    # The render stretches colours for beauty. Half of that is taken back, black goes down to black.
    a = np.clip(a - .012, 0, 1) ** 2.2
    grey = a @ np.array([.2126, .7152, .0722], np.float32)
    a = grey[..., None] + (a - grey[..., None]) * .5
    return Image.fromarray((np.clip(a, 0, 1) ** (1 / 2.2) * 255 + .5).astype(np.uint8))


def main():
    hyg, gaia, out = sys.argv[1:4]
    out = Path(out)
    s = stars(hyg)
    s.tofile(out / "stars.bin")
    if gaia != "-":
        milkyway(gaia).save(out / "milkyway.jpg", quality=90)
    print(len(s), "stars,", (out / "stars.bin").stat().st_size, "+", (out / "milkyway.jpg").stat().st_size, "bytes")


if __name__ == "__main__":
    main()
