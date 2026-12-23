"""Shatter cones, the print that a blow leaves in rock and that nothing else on Earth makes: fine ridges that spread like a horse's tail from the top of each cone. An example of an outcrop near the Vaal, where they were
first described in 1937 at Vredefort, not a measured stone: quartzite blocks with cones from five centimetres to a metre."""
import math

import numpy as np

from kit import srgb

ROCK, RUST, PALE = np.array(srgb('#6d5f4f')), np.array(srgb('#5f4130')), np.array(srgb('#85796a'))


def face(B, x0, x1, top, y0, seed, many):
    """A broken face of rock looking to the south, all of it one relief: cones stand in it one beside and one inside another, their tops up."""
    r = np.random.default_rng(seed); step = (.011, .035, .11, .3, .5)[B.detail]; X, Z = np.meshgrid(np.arange(x0, x1 + step, step), np.arange(-.6, top + step, step)); smooth = lambda f, s: sum(s / (i + 1) * np.sin(X * f * (1.7 ** i) + r.random() * 6) * np.sin(Z * f * (1.6 ** i) * 1.3 + r.random() * 6) for i in range(4))
    D = .18 * (1 - (2 * Z / top - .7) ** 2) + smooth(2.1, .11); G = np.full(X.shape, .5) + smooth(9, .2)
    for n in range(many):
        l = max(.12, 1.25 * (1 - n / many) ** 1.6 * r.uniform(.75, 1.1)); x, z = r.uniform(x0 + .2, x1 - .2), top * .22 + (top * .74) * r.random() ** .7; w = r.uniform(.36, .46); lean = r.normal(0, .1); d = z - Z; u = (X - x - lean * d) / np.maximum(w * d, 1e-6); a = np.arcsin(np.clip(u, -1, 1)); t = d / l; at = int(np.clip((z + .1) / step, 0, len(Z) - 1)), int(np.clip((x - x0) / step, 0, X.shape[1] - 1)); base = D[at] - .015
        g = np.zeros_like(X)
        for i in range(5):      # ridges fork as the face grows wide: finer ones come in farther down
            f = 7 * 1.9 ** i
            if w * l / f > step * .45:
                g += (np.abs(np.sin(a * f + r.random() * 6 + .5 * np.sin(a * 5 + i) + t * r.normal(0, .5))) - .6) * .62 ** i * np.clip(t * 2.6 - i * .16, 0, 1)
        end = 1 + .12 * np.sin(a * 2.3 + n) + .06 * np.sin(a * 13 + n); Q = np.where((d > 0) & (np.abs(u) < 1), base + w * d * np.cos(a) * 1.05 + l * .016 * g - np.maximum(t - end, 0) * l * 3.5, -9); m = Q > D; D = np.where(m, Q, D); G = np.where(m, np.clip(.45 + .3 * g, 0, 1), G)
    edge = np.minimum(np.minimum(X - x0, x1 - X), top + smooth(3, .12)[0] - Z); D = np.where(edge < .34, D - (.34 - edge) ** 2 * 7, D); c = np.clip(np.sin(X * 1.9 + seed) * np.sin(Z * 2.7 + 1) - .1, 0, 1)[..., None] * .55; q = np.clip(G, 0, 1)[..., None]; C = (ROCK * .82 * (1 - q) + PALE * q) * (1 - c) + RUST * (.7 + .5 * q) * c
    B.grid(np.stack([X, y0 - np.maximum(D, -1.), Z], -1), np.stack([X, Z], -1), 'cast', C, True, .3)


def lump(B, at, size, seed):
    """A weathered block."""
    r = np.random.default_rng(seed); m, k = B.round(22, 5), B.round(40, 8); v, u = np.meshgrid(np.linspace(-math.pi / 2, math.pi / 2, m + 1), np.linspace(0, 2 * math.pi, k + 1), indexing='ij'); d = np.stack([np.cos(v) * np.cos(u), np.cos(v) * np.sin(u), np.sin(v)], -1)
    e = np.abs(d) ** .55 * np.sign(d); e /= np.maximum(np.linalg.norm(e, axis=-1, keepdims=True) ** .45, .1); f = 1 + sum(.09 / (i + 1) * np.sin((d @ r.normal(0, 2 + 2.4 * i, 3)) + r.random() * 6) for i in range(5)); P = np.asarray(at, float) + e * np.asarray(size) * f[..., None]; t = r.random() * 6.28
    c = P - at; P = at + np.stack([c[..., 0] * math.cos(t) - c[..., 1] * math.sin(t), c[..., 0] * math.sin(t) + c[..., 1] * math.cos(t), c[..., 2]], -1); g = np.clip(.5 + .5 * np.sin(d @ r.normal(0, 3, 3) * 2), 0, 1)[..., None]
    B.grid(P, np.stack([u * max(size), v * max(size)], -1), 'cast', (ROCK * (1 - g * .5) + RUST * g * .5) * r.uniform(.8, 1.1), True, .3)


def build(B):
    r = np.random.default_rng(37); B.foot = 0.; B.shift = (0, 0, .35)
    for i, (x, y, s) in enumerate([(0, 1.75, 1.6), (-2.6, 1.85, 1.2), (2.6, 1.95, 1.3), (-4.6, .9, .8), (4.7, .9, .75), (-1.2, 3.1, 1.2), (1.6, 3.6, 1.0), (-3.6, 3.4, .9), (6.4, 2.2, .55), (-6.6, 2.2, .5)]):
        lump(B, np.array([x, y, s * .28]), (s, s * .8, s * .72), 100 + i)
    face(B, -1.9, 1.7, 1.45, .15, 1, 70); face(B, -4.3, -2.2, .95, .45, 2, 40); face(B, 2.0, 4.1, 1.1, .5, 3, 40)
    for i in range(70):
        s = .04 + .26 * r.random() ** 2.4
        if B.fine(s * 1.5):
            lump(B, np.array([r.uniform(-8, 8), r.uniform(-4, .2), s * .3 - .3]), (s, s * .8, s * .6), 400 + i)
