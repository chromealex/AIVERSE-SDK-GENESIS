#!/usr/bin/env python3
"""The fine relief of spacecraft seen from a few metres (needs numpy, scipy, pillow):

    python3 tools/solar/skin.py examples/solar/skin.webp

Six pictures of 512 x 512 one under another, each repeats: 0 sheet metal with seams and rivets, 1 crumpled foil,
2 solar cells under glass, 3 quilted cloth of thermal blankets, 4 polished metal,
5 a stretched film. Red and green: the normal (green
looks up the picture); blue: brightness, 128 leaves it as it is; alpha: roughness, 128 leaves it as it is. It is
drawn, not measured: no public model of a craft goes down to millimetres.
"""
import math, pathlib, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree

N = 512; y, x = np.mgrid[0:N, 0:N] / N; rng = np.random.default_rng(3); soft = lambda s, k=1.: (lambda a: a / a.std() * k)(gaussian_filter(rng.normal(size=(N, N)), s, mode="wrap")); near = lambda a, n: np.abs((a * n + .5) % 1 - .5) / n            # distance to the nearest of n lines


def metal():                                   # a tile of .8 m: seams by the edge, rivets every 4 cm on both sides
    h = np.zeros((N, N)); seam = np.minimum(near(x, 1), near(y, 2)); h -= .0020 * np.exp(-(seam / .0022) ** 2)
    for along, across, n in ((y, x, 1), (x, y, 2)):
        d = np.hypot(near(along, 20), near(across, n) - .018); h += .0022 * np.clip(1 - (d / .0065) ** 2, 0, 1) ** .5
    s = gaussian_filter(rng.normal(size=(N, N)), (.5, 14), mode="wrap"); s /= s.std(); return h + soft(26, .0006), 1 + .025 * s + soft(30, .035) - .35 * np.exp(-(seam / .002) ** 2), 1 + .10 * s + soft(18, .10)


def foil():                                    # a tile of .45 m
    at = np.stack([y, x], -1).reshape(-1, 2); h = np.zeros(N * N)
    for count, deep in ((40, .0065), (260, .0026), (1500, .0008)):
        p = rng.random((count, 2)); g = rng.normal(size=(count, 2)) * deep * math.sqrt(count) * .55; q = np.concatenate([p + [i, j] for i in (-1, 0, 1) for j in (-1, 0, 1)]); d, i = cKDTree(q).query(at, k=3); w = np.exp(-(d - d[:, :1]) * math.sqrt(count) * 14); w /= w.sum(1, keepdims=True); h += (((at[:, None] - q[i]) * g[i % count]).sum(-1) * w).sum(1)
    return h.reshape(N, N), 1 + soft(20, .04), 1 + soft(9, .14)


def cells():                                   # a tile of .32 m: cells of 8 x 4 cm, silver threads under glass
    gap = np.minimum(near(x, 4), near(y, 8)); thread = near(y, 128) < .0012; bus = near(x - .125, 4) < .0035; b = np.ones((N, N)) + .05 * rng.normal(size=(8, 4))[(y * 8).astype(int), (x * 4).astype(int)]; b[thread] = 1.22; b[bus] = 1.75; b[gap < .004] = 1.55; h = -.0010 * np.exp(-(gap / .004) ** 2) + .0005 * bus; r = np.ones((N, N)); r[bus | (gap < .004)] = 1.7; return h + soft(40, .0004), b, r + soft(16, .06)


def cloth():                                   # a tile of .8 m: weave, stitches in squares of 10 cm, soft folds
    u, v = near(x, 8), near(y, 8); s = np.minimum(u, v); weave = np.where(((x * 128).astype(int) + (y * 128).astype(int)) % 2, np.sin(x * 128 * math.pi) ** 2, np.sin(y * 128 * math.pi) ** 2); pad = .0065 * (1 - np.exp(-(s / .017) ** 2)); stitch = (s < .0022) & (np.where(u < v, y, x) * 64 % 1 < .6); return pad + .00035 * weave + soft(13, .0016) + soft(5, .0004) + .0006 * stitch, .97 + .05 * weave + soft(24, .035) - .10 * np.exp(-(s / .004) ** 2), 1 + soft(12, .06)


def polished(): s = soft(1.2, 1.); return soft(30, .0005), 1 + soft(26, .02), 1 + .05 * s + soft(14, .12)


def film():                                    # a tile of 1.6 m: a stretched membrane with a few long shallow creases and a seam
    h = np.zeros((N, N))                       # no slow waves: 8 bits would show them as steps
    for _ in range(26):
        a = rng.integers(-2, 3); d = (x + a * y + rng.random() + .02 * np.sin(y * math.tau * rng.integers(1, 4))) % 1 - .5 if rng.random() < .6 else (y + rng.random()) % 1 - .5; h += rng.normal() * .00035 * np.exp(-(d / .004) ** 2) * np.clip(soft(30), 0, 1)
    seam = near(y, 1); return h + .0006 * np.exp(-(seam / .004) ** 2), 1 - .06 * np.exp(-(seam / .003) ** 2), np.ones((N, N))


def main():
    out = []
    for h, b, r in (metal(), foil(), cells(), cloth(), polished(), film()):
        gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * N / 2; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * N / 2; l = np.sqrt(gx * gx + gy * gy + 1); q = np.stack([-gx / l * 127 + 128, gy / l * 127 + 128, b * 128, r * 128], -1); out.append(np.round(q / 2) * 2)
    Image.fromarray(np.concatenate(out).clip(0, 255).astype(np.uint8)).save(pathlib.Path(sys.argv[1]), lossless=True, exact=True, method=6)


if __name__ == "__main__": main()
