"""What is left after an earthquake: walls with torn tops, heaps of what fell, boards, weathered iron (docs/landmarks.md)."""
import math

import numpy as np

from gothic import plate
from kit import Frame, srgb

DUST = srgb('#8f887b')


def torn(l, tops, seed, step=.5, rough=.35, courses=0.):
    """The outline of a wall l long whose top runs through (x, height) points, broken along the stones."""
    r = np.random.default_rng(seed); x = np.arange(-l / 2, l / 2 + 1e-6, step); x[-1] = l / 2; q = np.asarray(tops, float)
    y = np.interp(x, q[:, 0], q[:, 1]) + r.normal(0, rough, len(x)); y = np.round(y / courses) * courses if courses else y; y = np.maximum(y, .3); out = [(-l / 2, 0.), (l / 2, 0.)]
    for a, b, h in list(zip(x, x[1:], y))[::-1]:
        out += [(b, h), (a, h)] if courses else [(b, h)]
    if not courses:
        out.append((-l / 2, y[0]))
    keep = [out[0]]
    for p in out[1:]:
        if math.dist(p, keep[-1]) > 1e-4:
            keep.append(p)
    return keep


def stand(B, f, outline, t, color, holes=(), stuff='ashlar'):
    """A plate that stands on the ground with doors in it (sills from .05 up). The kit draws the lowest points of a model down below uneven ground; pulling the corners of a wall with openings
    would fold its triangles, so only a plain sill under it reaches down."""
    e = .03; plate(B, f, [(x, max(y, e)) for x, y in outline], t, color, holes, stuff); x = [p[0] for p in outline if p[1] < e]; B.box(f, min(x), max(x), 0, e, -t / 2, t / 2, stuff, color, True)


def block(B, at, size, turn, tilt, stuff, color):
    """A loose stone or slab, whole on all sides."""
    c, s = math.cos(turn), math.sin(turn); k, m = math.cos(tilt), math.sin(tilt); x = np.array([c, s, 0.]); y = np.array([-s * k, c * k, m]); f = Frame(np.asarray(at, float), x, y); a, b, h = (v / 2 for v in size); B.box(f, -a, a, -b, b, -h, h, stuff, color, True)


def heap(B, at, rx, ry, h, n, seed, stuff='rubble', color=DUST, size=(.15, .9), bars=None):
    """A mound with n loose pieces on it."""
    r = np.random.default_rng(seed); k = B.round(26, 7); m = B.round(9, 3); a = np.linspace(0, 2 * math.pi, k + 1); t = np.linspace(1, 0, m + 1); w = 1 + .16 * np.sin(a * 3 + seed) + .1 * np.sin(a * 5 + 2 * seed); w[-1] = w[0]
    z = h * (1 - t[:, None] ** 1.5) * (1 + .12 * np.sin(a * 4 + t[:, None] * 6)) - .05; z[:, -1] = z[:, 0]; P = np.stack([at[0] + rx * t[:, None] * w * np.cos(a), at[1] + ry * t[:, None] * w * np.sin(a), z], -1)
    B.grid(P, np.stack(np.broadcast_arrays(a[None] * max(rx, ry), t[:, None] * max(rx, ry)), -1), stuff, color, True)
    for _ in range(n):
        s = size[0] + (size[1] - size[0]) * r.random() ** 2.5; u, v = math.sqrt(r.random()) * 1.12, r.random() * 2 * math.pi
        if not B.fine(s * 1.5):
            continue
        g = np.array(color) * r.uniform(.75, 1.25); block(B, (at[0] + rx * u * math.cos(v), at[1] + ry * u * math.sin(v), max(0, h * (1 - min(u, 1) ** 1.5)) + s * .12), (s, s * r.uniform(.5, .95), s * r.uniform(.3, .6)), r.random() * 6.3, r.normal(0, .35), stuff if stuff != 'rubble' else 'concrete', g)
    for _ in range(bars or 0):
        if B.fine(.1):
            u, v = r.random(), r.random() * 6.28; p = np.array([at[0] + rx * u * math.cos(v), at[1] + ry * u * math.sin(v), h * (1 - u ** 1.5) - .1]); d = np.array([math.cos(v), math.sin(v), 1.2]) * r.uniform(.4, 1.1); q = np.array([r.normal(0, .3), r.normal(0, .3), 0]); B.tube([p, p + d * .5, p + d + q], .012, 4, 'iron', srgb('#6b4a37'))


def board(B, a, b, w, t, seed, color=srgb('#7d7467'), stuff='wood', up=(0, 0, 1)):
    k = np.random.default_rng(seed).uniform(.8, 1.18); B.beam(a, b, t, w, stuff, np.array(color) * k, up)
