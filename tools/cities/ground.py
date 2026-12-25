"""What streets and yards are covered with, close by: tiles of 2 x 2 m, 512 x 512, for examples/world/Cities.h.

    python ground.py OUT

street_<name>_look.png: rgb = the colour as a share of that of the sheet, .5 is the same; a = height. _form.png: rg = normal to the
right and upwards, b = how smooth, a = how high it stands (grass). Every tile repeats. Drawn from numbers, no photograph in it.
"""
import os
import sys

import numpy as np
from PIL import Image
from scipy import ndimage, spatial

N, W = 512, 2.0
Y, X = np.mgrid[0:N, 0:N] * (W / N)


def noise(seed, low, high=1e9):
    """Even noise that repeats, of waves between low and high to the tile, deviation 1."""
    f = np.fft.rfft2(np.random.default_rng(seed).normal(size=(N, N))); k = np.hypot(np.fft.fftfreq(N)[:, None], np.fft.rfftfreq(N)[None]) * N
    o = np.fft.irfft2(f * np.exp(-(k / high) ** 2) * (1 - np.exp(-(k / low) ** 2)) / np.maximum(k, 1), (N, N)); return o / o.std()


def pebbles(seed, count):
    """Stones side by side: distance to the edge of the own one in metres, its number."""
    p = np.random.default_rng(seed).random((count, 2)) * W; q = np.concatenate([p + [i * W, j * W] for i in (0, 1, -1) for j in (0, 1, -1)])
    d, i = spatial.cKDTree(q).query(np.stack([X, Y], -1).reshape(-1, 2), 2); return ((d[:, 1] - d[:, 0]) / 2).reshape(N, N), (i[:, 0] % count).reshape(N, N)


def asphalt():
    r = np.random.default_rng(1); e, i = pebbles(2, 26000); tone = r.normal(1, .22, 26000).clip(.5, 2); tone[r.random(26000) < .06] *= 1.7; h = np.clip(e / .004, 0, 1)
    return (tone[i] * (.72 + .28 * h) * (1 + .05 * noise(3, 3, 20)))[..., None] * [1, .995, .98], h * .0016 + .0004 * noise(4, 4, 30), .3, 0


def slabs():
    r = np.random.default_rng(5); a, b = .5, .5; row = (Y / b).astype(int); u = X / a + (row % 2) * .5; col = u.astype(int) % 4
    e = np.minimum(np.minimum(u % 1, 1 - u % 1) * a, np.minimum(Y / b % 1, 1 - Y / b % 1) * b) + .0012 * noise(6, 20, 120); t = np.clip((e - .003) / .005, 0, 1)
    tone = r.normal(1, .075, (4, 4))[row % 4, col]; g = 1 + .055 * noise(7, 60) + .05 * noise(8, 2, 14); dirt = np.exp(-e / .02) * .16
    return (tone * g * (.42 + .58 * t) * (1 - dirt))[..., None] * [1, .99, .965], t * .005 + .0003 * noise(9, 40), .45, 0


def setts():
    r = np.random.default_rng(10); a, b = .125, .1; row = (Y / b).astype(int); u = X / a + (row % 2) * .5 + .10 * r.normal(size=20)[row % 20]; col = u.astype(int) % 16
    w = Y / b + .05 * noise(11, 3, 10); e = np.minimum(np.minimum(u % 1, 1 - u % 1) * a, np.minimum(w % 1, 1 - w % 1) * b) + .0015 * noise(12, 14, 60); t = np.clip((e - .004) / .022, 0, 1) ** .6
    tone = r.normal(1, .15, (20, 16))[(w.astype(int)) % 20, col]; warm = r.normal(0, .035, (20, 16))[(w.astype(int)) % 20, col]; g = 1 + .10 * noise(13, 80)
    k = tone * g * (.35 + .65 * t); return np.stack([k * (1 + warm), k, k * (1 - warm) * .97], -1), t * .012 + .0006 * noise(14, 30), .5, 0


def lawn():
    r = np.random.default_rng(15); h = np.zeros((N, N)); c = np.ones((N, N, 3)) * [.50, .52, .42]; n = 26000
    x, y, a, l, z = r.random(n) * N, r.random(n) * N, r.random(n) * 6.283, r.gamma(6, 2.6, n), np.sort(r.random(n)); dry = r.random(n) < .10; tone = r.normal(1, .16, n).clip(.55, 1.6)
    for s in range(26):     # a blade from its foot to its tip, higher ones over lower ones
        t = s / 25; on = t * 26 < l; px, py = ((x + np.cos(a) * t * 26 + np.cos(a * 3) * t * t * 4)[on] % N).astype(int), ((y + np.sin(a) * t * 26)[on] % N).astype(int); up = z[on] * (.35 + .65 * np.sin(np.pi * np.minimum(t * 26 / l[on], 1) * .75))
        o = np.argsort(up); px, py, up, k = px[o], py[o], up[o], np.nonzero(on)[0][o]; m = up > h[py, px]; px, py, up, k = px[m], py[m], up[m], k[m]
        h[py, px] = up; c[py, px] = (np.where(dry[k, None], [1.75, 1.35, .95], [1.0, 1.08, .85]) * (tone[k] * (.45 + .75 * up))[:, None])
    c /= c.mean((0, 1)); return c * (1 + .06 * noise(16, 2, 8))[..., None], h * .03, .1, 1


def earth():
    r = np.random.default_rng(17); e, i = pebbles(18, 5200); size = r.random(5200); on = (size > .55)[i]; t = np.clip(e / .006, 0, 1) * on; tone = r.normal(1.12, .24, 5200).clip(.6, 2)[i]; g = 1 + .10 * noise(19, 3, 60) + .09 * noise(20, 80)
    k = np.where(on, tone, .92) * g * np.where(on, .62 + .38 * t, 1); return k[..., None] * [1.01, 1, .97], np.sqrt(t) * .009 + .003 * noise(21, 3, 40) + .0008 * noise(22, 60), .12, 0


def main():
    os.makedirs(sys.argv[1], exist_ok=True)
    for make in (asphalt, slabs, setts, lawn, earth):
        k, h, smooth, tall = make(); k = k / k.mean((0, 1)); m = N / W
        dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * m / 2, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * m / 2; z = 1 / np.sqrt(1 + dx * dx + dy * dy); q = (h - h.min()) / np.ptp(h)
        put = lambda a: Image.fromarray(np.clip(np.round(a * 255), 0, 255).astype(np.uint8), 'RGBA'); one = np.ones((N, N))
        put(np.dstack([np.clip(k * .5, 0, 1), q])).save(f'{sys.argv[1]}/street_{make.__name__}_look.png'); put(np.dstack([.5 - .5 * dx * z, .5 + .5 * dy * z, one * smooth, one * tall])).save(f'{sys.argv[1]}/street_{make.__name__}_form.png')


main()
