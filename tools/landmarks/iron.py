"""Lattice towers: bars that are trusses themselves, faces braced crosswise, square decks."""
import math

import numpy as np

from kit import Frame, rect, wall

S = 'iron'


def flat(B, a, b, w, t, n, color, stuff=S):
    """A flat bar from a to b, its wide side facing n."""
    B.beam(a, b, t, w, stuff, color, up=np.cross(np.subtract(b, a), n) if np.linalg.norm(np.cross(np.subtract(b, a), n)) > 1e-6 else (0, 0, 1))


def truss(B, a, b, w, t, n, color, stuff=S):
    """A bar w wide in the plane facing n: two edges and a zigzag between them; from afar one plain bar."""
    a, b, n = (np.asarray(v, float) for v in (a, b, n)); d = b - a; l = np.linalg.norm(d)
    if l < .05:
        return
    d /= l; s = np.cross(n, d); m = np.linalg.norm(s); s = s / m if m > 1e-6 else np.array([1., 0, 0]); n = np.cross(d, s)
    if not B.fine(.12) or w < .3:
        flat(B, a, b, w * (.62 if w > .3 else 1), t, n, color, stuff); return
    e = w * .16
    for k in (-1, 1):
        flat(B, a + s * k * (w - e) / 2, b + s * k * (w - e) / 2, e, t, n, color, stuff)
    c = max(1, round(l / (w * 1.15))); q = [a + d * l * i / c + s * (w * .36 if i % 2 else -w * .36) for i in range(c + 1)]
    for i in range(c):       # flats of a hand's width: one side of each is enough seen from both
        u = q[i + 1] - q[i]; u /= np.linalg.norm(u); v = np.cross(n, u) * w * .055; g = n * t * .32
        for k in (1, -1):
            p = [q[i] - v * k + g * k, q[i + 1] - v * k + g * k, q[i + 1] + v * k + g * k, q[i] + v * k + g * k]; B.quad(*p, stuff, color)


def cross(B, a, b, c, d, w, t, color, sub=True, stuff=S):
    """A field with corners a b (below), c d (above, c over b) braced crosswise."""
    a, b, c, d = (np.asarray(v, float) for v in (a, b, c, d)); n = np.cross(b - a, d - a); n /= np.linalg.norm(n); truss(B, a, c, w, t, n, color, stuff); truss(B, b, d, w, t, n, color, stuff)
    if sub and B.fine(.3):      # the plate over the crossing and small ties to the edges
        m = (a + b + c + d) / 4; u = (b - a) / np.linalg.norm(b - a); v = np.cross(n, u); r = w * 1.1
        for k in (1, -1):
            B.quad(m - u * r * k - v * r + n * t * .55 * k, m + u * r * k - v * r + n * t * .55 * k, m + u * r * k + v * r + n * t * .55 * k, m - u * r * k + v * r + n * t * .55 * k, stuff, color)
        for e, f in ((a, d), (b, c)):
            truss(B, (e * .5 + f * .5), m, w * .6, t * .7, n, color, stuff)


def deck(B, half, z, h, color, hole=0., stuff=S, floor='wood'):
    """A square floor with its edge h high."""
    o = [(-half, -half), (half, -half), (half, half), (-half, half)]; i = [(-hole, -hole), (hole, -hole), (hole, hole), (-hole, hole)]; B.prism(o, z, z + h, stuff, color, False)
    for y, s in ((z + h, 1), (z, -1)):
        f = Frame((0, 0, y), (1, 0, 0), (0, s, 0)); B.face(f, [(x, s * y) for x, y in o], [[(x, s * y) for x, y in i]] if hole else (), 0, floor if s > 0 else stuff, color)
    if hole:
        B.sides(Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)), i, z, z + h, stuff, color, True)


def rail(B, half, z, h, color, step=1.2, stuff=S, posts=.05):
    for k in range(4):
        a, b = [(-half, -half), (half, -half), (half, half), (-half, half)][k], [(half, -half), (half, half), (-half, half), (-half, -half)][k]; f, l = wall(a, b, z)
        for y in ((h, h * .5) if B.fine(.15) else (h,)):
            B.beam(f(-l / 2, y, 0), f(l / 2, y, 0), posts * 1.4, posts * 1.4, stuff, color) if B.fine(.2) else None
        if B.fine(.1):
            for x in np.arange(-l / 2, l / 2 + .01, step):
                B.beam(f(x, 0, 0), f(x, h, 0), posts, posts, stuff, color, up=f.z)
