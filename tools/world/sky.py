#!/usr/bin/env python3
"""Stars and the Milky Way for the sky of the world viewer (examples/world/Sky.h).

    python3 tools/world/sky.py HYGDATA.csv MW.json examples/world/data

HYGDATA.csv  hyg/CURRENT/hygdata_v41.csv of github.com/astronexus/HYG-Database (Hipparcos, Yale, Gliese; CC BY-SA 4.0)
MW.json      data/mw.json of github.com/ofrohn/d3-celestial (BSD 3): five brightness contours of the Milky Way

stars.bin, 10 bytes a star, the brightest from here first, little endian, ICRF:
  int16 x, y, z     direction from the Sun, 32767 = 1
  uint16 distance   parsecs: 0.5 * 2^(n/2048)
  uint8 light       absolute visual magnitude: n/8 - 12
  uint8 colour      temperature, K: 2000 * 20^(n/255)
Stars without a measured parallax stand 1000 pc away, with the brightness they have in our sky.

milkyway.jpg, galactic coordinates, the centre in the middle, longitude grows to the left, north above. The contours are
measured; between them the light is smooth, and fine clouds are drawn. Both Magellanic Clouds and M31 have their places and sizes.
"""
import csv, json, math, sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw
from scipy.ndimage import gaussian_filter, map_coordinates, zoom

FAINT, NEAR = 7.8, 15       # stars down to this magnitude, and all that is known within so many parsecs
GAL = np.array([[-.0548755604, -.8734370902, -.4838350155], [.4941094279, -.4448296300, .7469822445], [-.8676661490, -.1980763734, .4559837762]])


def temperature(bv):        # Ballesteros 2012
    return 4600 * (1 / (.92 * bv + 1.7) + 1 / (.92 * bv + .62))


def stars(path):
    out = []
    for r in csv.DictReader(open(path, encoding="utf-8")):
        if r["proper"] == "Sol":
            continue
        mag, d = float(r["mag"]), float(r["dist"])
        if d <= 0 or d >= 1e5:
            d = 1000.0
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


def unit(ra, dec):
    a, d = np.radians(ra), np.radians(dec)
    return np.stack([np.cos(d) * np.cos(a), np.cos(d) * np.sin(a), np.sin(d)], -1)


def milkyway(path, w=2048):
    h, n = w // 2, 4096
    lon, lat = np.meshgrid(math.pi - (np.arange(w) + .5) / w * 2 * math.pi, math.pi / 2 - (np.arange(h) + .5) / h * math.pi)
    # Contours go all round the sky: they are filled on a disc around the galactic pole, where each is a closed line.
    r = (math.pi / 2 - lat) / math.pi * n / 2
    at = [n / 2 + r * np.sin(lon) - .5, n / 2 + r * np.cos(lon) - .5]
    light = np.zeros((h, w))
    for f, level in zip(json.load(open(path))["features"], (.10, .16, .22, .26, .26)):
        disc = Image.new("1", (n, n))
        for poly in f["geometry"]["coordinates"]:
            for ring in poly:
                g = unit(*np.array(ring).T) @ GAL.T
                l, q = np.arctan2(g[:, 1], g[:, 0]), (math.pi / 2 - np.arcsin(np.clip(g[:, 2], -1, 1))) / math.pi * n / 2
                one = Image.new("1", (n, n))
                ImageDraw.Draw(one).polygon(list(zip((n / 2 + q * np.cos(l)).tolist(), (n / 2 + q * np.sin(l)).tolist())), fill=1)
                disc = ImageChops.logical_xor(disc, one)
        light += level * map_coordinates(np.asarray(disc, np.float32), at, order=1)
    wrap = lambda a, s: gaussian_filter(a, s, mode=("nearest", "wrap"))
    light = .3 * wrap(light, w / 700) + .4 * wrap(light, w / 180) + .4 * wrap(light, w / 60)
    rng, clouds, a = np.random.default_rng(1610), np.zeros((h, w)), 1.0
    for k in range(5, 10):
        m = 2 ** k
        layer = rng.standard_normal((m // 2 + 1, m + 1))
        layer[:, -1] = layer[:, 0]
        clouds += a * zoom(layer, (h / (m // 2 + 1), w / (m + 1)), order=1)[:h, :w]
        a *= .72
    light *= np.exp(clouds / clouds.std() * .22)
    d = np.stack([np.cos(lat) * np.cos(lon), np.cos(lat) * np.sin(lon), np.sin(lat)], -1)
    for ra, dec, size, power in ((80.9, -69.8, 2.3, .42), (13.2, -72.8, 1.1, .3), (10.68, 41.27, .5, .3)):
        gap = np.degrees(np.arccos(np.clip(d @ (GAL @ unit(ra, dec)), -1, 1)))
        light += power * np.exp(-(gap / size) ** 1.3)
    warm = np.clip(np.exp(-(np.degrees(np.arccos(np.clip(d[..., 0], -1, 1))) / 38) ** 2), 0, 1)[..., None]
    rgb = light[..., None] * (np.array([.86, .93, 1.0]) * (1 - warm) + np.array([1.0, .86, .68]) * warm)
    return Image.fromarray((np.clip(rgb, 0, 1) ** (1 / 2.2) * 255 + .5).astype(np.uint8))


def main():
    hyg, mw, out = sys.argv[1:4]
    out = Path(out)
    s = stars(hyg)
    s.tofile(out / "stars.bin")
    milkyway(mw).save(out / "milkyway.jpg", quality=88)
    print(len(s), "stars,", (out / "stars.bin").stat().st_size, "+", (out / "milkyway.jpg").stat().st_size, "bytes")


if __name__ == "__main__":
    main()
