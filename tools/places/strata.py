#!/usr/bin/env python3
"""At what height the rocks of the Grand Canyon lie: the numbers of kBase in examples/planet/Strata.h.

    python3 tools/places/strata.py FOLDER        (numpy, Pillow, curl; FOLDER keeps the 570 downloaded tiles)

The rocks, their order, thickness and which of them make walls are known: Billingsley, USGS I-2688 (2000). Their height is read off the relief: hard rocks stand
steep and soft ones lie in slopes and shelves, so around every place the mean slope at each height is laid against the column, moved up and down until it fits.
Places where the fit is plain by eye (ANCHORS: top of the Redwall Limestone, metres) lead the rest, and what fits badly counts for little.
"""
import math, os, subprocess, sys
import numpy as np
from PIL import Image

Z, N = 12, 256 * 2 ** 12
SOUTH, WEST, CELL, HIGH, WIDE = 35.65, -114.05, .05, 27, 51
# From the top of the Redwall up and down: metres thick at 112.25 W and at 113.25 W, how steep it stands beside the others, -1..1.
UP = [(45, 70, -.2), (60, 60, .1), (45, 40, .1), (105, 140, .6), (85, 230, -1), (110, 30, 1), (10, 17, -.2), (14, 40, .6), (38, 60, -.4), (80, 95, .7), (40, 60, -.3), (150, 150, -1.6)]
DOWN = [(160, 215, 1), (10, 84, .4), (130, 180, .2), (110, 145, -1), (60, 75, .4), (300, 300, .4)]
ANCHORS = [(36.075, -112.09, 1520), (36.205, -112.055, 1820), (36.09, -112.22, 1350), (36.25, -112.42, 1300), (36.30, -112.75, 900), (36.21, -113.07, 950), (36.25, -111.97, 1560),
           (36.05, -111.87, 1590), (36.30, -111.83, 1190), (36.50, -111.84, 980), (36.68, -111.70, 760), (36.22, -112.36, 1390), (36.45, -112.63, 950), (36.22, -112.7, 940),
           (36.15, -113.2, 1010), (35.8, -113.35, 1090), (36.03, -113.8, 960), (36.05, -113.5, 920)]


def pixel(lat, lon): return (lon / 360 + .5) * N, (.5 - math.asinh(math.tan(math.radians(lat))) / (2 * math.pi)) * N


def relief(folder):
    a, b = pixel(36.95, WEST), pixel(35.70, -111.50)
    xs, ys = range(int(a[0]) // 256, int(b[0]) // 256 + 1), range(int(a[1]) // 256, int(b[1]) // 256 + 1)
    os.makedirs(folder, exist_ok=True); name = lambda x, y: os.path.join(folder, f'{Z}_{x}_{y}.png')
    ask = [f'url="https://elevation-tiles-prod.s3.us-east-1.amazonaws.com/terrarium/{Z}/{x}/{y}.png"\noutput="{name(x, y)}"\nfail\nsilent\n' for x in xs for y in ys if not os.path.exists(name(x, y))]
    if ask: subprocess.run(['curl', '-Z', '--parallel-max', '24', '-K', '-'], input='next\n'.join(ask), text=True, check=True)
    h = np.zeros((len(ys) * 256, len(xs) * 256), np.float32)
    for i, x in enumerate(xs):
        for j, y in enumerate(ys):
            q = np.asarray(Image.open(name(x, y)).convert('RGB')).astype(np.float32); h[j * 256:j * 256 + 256, i * 256:i * 256 + 256] = q[..., 0] * 256 + q[..., 1] + q[..., 2] / 256 - 32768
    gy, gx = np.gradient(h, 2 * math.pi * 6378137 / N * math.cos(math.radians(36.3)))
    return h, np.degrees(np.arctan(np.hypot(gx, gy))), xs[0] * 256, ys[0] * 256


def column(lon):
    t = min(max(-112.25 - lon, 0), 1); beds, z = [], 0
    for e, w, hard in UP: beds.append((z, z + e + (w - e) * t, hard)); z = beds[-1][1]
    z = 0
    for e, w, hard in DOWN: beds.insert(0, (z - e - (w - e) * t, z, hard)); z = beds[0][0]
    return beds


TRIED, STEPS = np.arange(500, 2100, 10), 140


def score(land, lat, lon, half=.035):
    """How well the column fits with the top of the Redwall at each of TRIED; None where the land is too flat to tell."""
    h, s, x0, y0 = land; c, r = pixel(lat, lon); w = int(half / 360 * N); cut = np.s_[max(int(r - y0 - w), 0):int(r - y0 + w), max(int(c - x0 - w), 0):int(c - x0 + w)]
    h, s = h[cut].ravel(), s[cut].ravel()
    if h.size < 500 or np.percentile(h, 99) - np.percentile(h, 1) < 420: return None
    b = (h // 20).astype(int).clip(0, STEPS - 1); n = np.bincount(b, minlength=STEPS); mean = np.bincount(b, np.minimum(s, 65), minlength=STEPS) / np.maximum(n, 1); known = n > 40; out = []
    for top in TRIED:
        t, w = np.zeros(STEPS), np.zeros(STEPS)
        for lo, hi, hard in column(lon):
            i, j = (top + lo) / 20, (top + hi) / 20
            for k in range(max(int(i), 0), min(int(j) + 1, STEPS)): o = min(j, k + 1) - max(i, k); t[k] += hard * o; w[k] += o
        v = known & (w > .5); t = np.where(w > .5, t / np.maximum(w, 1e-6), 0)
        if v.sum() < 18: out.append(-1); continue
        a, b = mean[v] - mean[v].mean(), t[v] - t[v].mean(); out.append((a * b).sum() / np.sqrt((a * a).sum() * (b * b).sum() + 1e-9) * v.sum() / known.sum())
    return np.array(out)


def main(folder):
    land = relief(folder); lats, lons = SOUTH + CELL * np.arange(HIGH), WEST + CELL * np.arange(WIDE); la, lo = np.meshgrid(lats, lons, indexing='ij')

    def blend(points, reach):
        w = s = 0
        for a, o, v, c in points: d = ((la - a) ** 2 + ((lo - o) * .8) ** 2) / reach ** 2; k = c * (np.exp(-d) + .002 / (d + .2)); w = w + k; s = s + k * v
        return s / w
    base = blend([(*a, 1) for a in ANCHORS], .13); fits = {(j, i): f for j in range(HIGH) for i in range(WIDE) if (f := score(land, lats[j], lons[i])) is not None}
    for wide, reach in zip((160, 130, 110, 90, 80, 70), (.12, .10, .08, .07, .06, .055)):
        points = []
        for (j, i), f in fits.items():
            q = f - ((TRIED - base[j, i]) / wide) ** 2 * .35; k = int(q.argmax())
            if 0 < k < len(TRIED) - 1 and f[k] > .45: points.append((lats[j], lons[i], TRIED[k], (f[k] - .35) ** 2 * 4, j, i))
        base = blend([p[:4] for p in points] + [(*a, .4) for a in ANCHORS], reach)
    off = [abs(base[p[4], p[5]] - p[2]) for p in points]; print(f'// {len(points)} squares fit; misfit {np.median(off):.1f} m, nine of ten under {np.percentile(off, 90):.0f} m')
    for line in np.rint(base / 10).astype(int): print('    ' + ','.join(map(str, line)) + ',')


if __name__ == '__main__': main(sys.argv[1]) if len(sys.argv) == 2 else sys.exit(__doc__)
