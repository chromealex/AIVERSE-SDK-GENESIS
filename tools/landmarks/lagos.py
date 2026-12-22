"""The National Arts Theatre in Lagos, 1976: a great peaked cap. The plan (a drum of 62 m with four halls that reach 93.5 m) from the map. Its heights are not in open
data: 31 m at the peaks is what the press gives, the sweep of the brim and the colours are drawn after photographs, by eye."""
import math

import numpy as np

from facade import *
from kit import Frame, grow, rect, ring, srgb, wall

WHITE, SAND, DARK = srgb('#d8d3c6'), srgb('#a99a80'), srgb('#4a3d31')
HALL = ((-1.5, 43.5), (88.2, 133.2), (178.3, 222.9), (268., 309.))      # degrees each hall takes


def rim(a):
    """The outline of the building at an angle, metres."""
    for p, q in HALL:
        if p <= a % 360 <= q or p <= a % 360 - 360 <= q:
            return 93.5
    return 62.


def outline(d=0.):
    out = []
    for i, (p, q) in enumerate(HALL):
        n = 8; out += [((93.5 + d) * math.cos(math.radians(t)), (93.5 + d) * math.sin(math.radians(t))) for t in np.linspace(p, q, n + 1)]; r = HALL[(i + 1) % 4][0] + (360 if i == 3 else 0); out += [((62. + d) * math.cos(math.radians(t)), (62. + d) * math.sin(math.radians(t))) for t in np.linspace(q + 1, r - 1, n + 1)]
    return out


def brim(x, y):
    """The brim swings: high over the front and the back halls, low over the others."""
    a = math.atan2(y, x) - math.radians(21); r = math.hypot(x, y); return 21.5 + 5.5 * math.cos(2 * a) + 4. * max(0, (r - 62) / 31.5)


def build(B):
    p = outline(); n = len(p); deep = 8.5; s = 0.; edge = grow(p, 1.6); lip = grow(p, 1.9); q = grow(p, -3.); hs = [brim(*v) for v in p]
    for i in range(n):
        # A fascia of upright ribs that leans out, under it glass set back behind columns.
        j = (i + 1) % n; a, b, c, d = np.array(p[i]), np.array(p[j]), q[j], q[i]; f, l = wall(a, b); ha, hb = hs[i], hs[j]
        B.quad((*a, ha - deep), (*b, hb - deep), (*edge[j], hb), (*edge[i], ha), 'concrete', WHITE, [(s, 0), (s + l, 0), (s + l, deep), (s, deep)]); B.quad((*d, ha - deep), (*c, hb - deep), (*b, hb - deep), (*a, ha - deep), 'concrete', SAND)
        if B.fine(.5):
            for u in np.linspace(0, 1, max(1, int(l / (1.1 if B.fine(.3) else 5.))) + 1)[:-1]:
                h = ha + (hb - ha) * u; o = f.z[:2] * .06; B.beam((*(a + (b - a) * u + o), h - deep), (*(edge[i] + (edge[j] - edge[i]) * u + o), h - .1), .32, .4, 'concrete', WHITE, up=f.x)
        B.beam((*edge[i], ha), (*edge[j], hb), .8, .7, 'concrete', WHITE); B.beam((*a, ha - deep), (*b, hb - deep), .6, .5, 'concrete', WHITE)
        g, m = wall(d, c); lo = min(ha, hb) - deep; B.quad((*d, 0), (*c, 0), (*c, hb - deep), (*d, ha - deep), 'concrete', SAND, [(s, 0), (s + m, 0), (s + m, hb - deep), (s, ha - deep)])
        if m > 3 and B.fine(.6):
            w = max(1, int(m / 3.2)); X = -m / 2 + (np.arange(w) + .5) * m / w
            for y in (1., 5.2, 9.4, 13.6):
                if y + 3.4 < lo:
                    many(B, g, X - m / w * .4, y, m / w * .8, 3.4, .04, 'glass', glow(w, i * 7 + int(y)))
        if B.fine(.8):
            B.prism([(v[0] * .5 + a[0] * .985, v[1] * .5 + a[1] * .985) for v in ((-1, -1), (1, -1), (1, 1), (-1, 1))], 0, ha - deep, 'concrete', WHITE, False)
        s += l
    # The roof: from the brim down to a ring, then up again to the lantern of the main hall.
    rows = 9 if B.fine(.5) else 4; P = np.empty((rows + 1, n + 1, 3))
    for j in range(n + 1):
        e = lip[j % n]; z = hs[j % n] + .3
        for i in range(rows + 1):
            t = i / rows; P[i, j] = (e[0] * (1 - t * .84), e[1] * (1 - t * .84), z + (18.5 - z) * math.sin(min(t * 1.5, 1) * math.pi / 2) + 9. * max(0, t - .55) / .45)
    u = np.arange(n + 1) * 5.; B.grid(P, np.stack(np.broadcast_arrays(u[None] % 100, np.arange(rows + 1)[:, None] * 9.), -1), 'concrete', srgb('#b9b3a6')); B.lathe((0, 0), [(15.6, 21), (15.6, 30.4), (16.2, 30.6), (16.2, 31.4), (0, 31.6)], B.round(48, 12), 'concrete', WHITE)
    for k, (a, b) in enumerate(HALL):      # steps before the doors
        t = math.radians((a + b) / 2); f = Frame((97 * math.cos(t), 97 * math.sin(t), 0), (-math.sin(t), math.cos(t), 0), (0, 0, 1), (math.cos(t), math.sin(t), 0))
        for i in range(5):
            B.box(f, -16, 16, 0, .9 - .18 * i, -4, .4 * i + 1, 'concrete', SAND)
