"""Santissima Annunziata dei Catalani in Messina, 12th century: one of the few buildings that stood through 28 December 1908. The rebuilt streets lie three metres above its floor. Plan (24 by
18 m) from the map; blind arcades, drum and heights by eye after descriptions. North of the model runs from the front to the apse."""
import math

import numpy as np

from facade import many
from gothic import course, drip, plate, shaft
from kit import Frame, arc, arch, grow, srgb, wall

STONE, DARK, ROSE, TILE, PANE = srgb('#93836a'), srgb('#5a4f47'), srgb('#9a6b52'), srgb('#96604a'), srgb('#39444c')


def banded(B, f, w, h, x, y, color, n, t=.32, z=.12):
    """A blind arch whose stones go light and dark."""
    i, o = arch(w, h, x, y, n), arch(w + 2 * t, h, x, y, n); i, o = i[2:], o[2:]
    for k in range(len(i) - 1):
        c = DARK if k % 2 else color; B.slab(f, [i[k], o[k], o[k + 1], i[k + 1]], 0, z, 'ashlar', c)


def column(B, f, x, y0, y1, r, z, color):
    shaft(B, f, x, y0, y1, r, z, color, 'ashlar'); B.box(f, x - r * 1.9, x + r * 1.9, y1 - .02, y1 + .1, 0, z + r * 1.9, 'ashlar', color)


def arcade(B, f, l, n, y, top, r=.13, color=STONE):
    """A row of n blind arches on thin columns."""
    d = l / n; k = B.round(12, 5)
    for i in range(n):
        x = -l / 2 + (i + .5) * d; h = top - y - d / 2
        if B.fine(.2):
            banded(B, f, d - .5, h, x, y, color, k, .22)
        column(B, f, x - d / 2, y, y + h, r, .16, color)
        if i % 2 == 0 and B.fine(.4):
            o = arch(d * .3, h * .55, x, y + .5, k); B.face(f, o, (), .015, 'glass', PANE)


def build(B):
    n = B.round(20, 8); w, y0, y1 = 8.9, -11.8, 8.; hall, side = 12.4, 7.4
    # Nave, aisles, crossing.
    f, l = wall((-w, y0), (w, y0)); doors = [arch(2.0, 3.0, 0, .05, n), arch(1.5, 2.5, -6., .05, n), arch(1.5, 2.5, 6., .05, n)]; B.slab(f, [(-w, .03), (w, .03), (w, side), (3.9, side + 1.6), (3.9, hall), (0, hall + 2.2), (-3.9, hall), (-3.9, side + 1.6), (-w, side)], -.8, 0, 'ashlar', STONE, doors + [arch(1.1, 1.8, 0, 8., n)]); B.box(f, -w, w, 0, .03, -.8, 0, 'ashlar', STONE); B.face(f, arch(1.1, 1.8, 0, 8., n), (), -.5, 'glass', PANE)
    for o, x, a, h in zip(doors, (0, -6., 6.), (2.0, 1.5, 1.5), (3.0, 2.5, 2.5)):
        B.face(f, o, (), -.6, 'wood', srgb('#5a4028'))
        for k in range(3):
            if B.fine(.25):
                banded(B, f, a + .1 + k * .7, h, x, 0, STONE, n, .33, .12 + .12 * k); [column(B, f, x + s * (a / 2 + .25 + k * .35), 0, h, .11, .22 + .12 * k, STONE) for s in (-1, 1)]
    for s in (-1, 1):
        a, b = ((s * w, y0), (s * w, y1)) if s > 0 else ((s * w, y1), (s * w, y0)); g, m = wall(a, b); B.box(g, -m / 2 + .8, m / 2 - .8, 0, side, -.8, -.004, 'ashlar', STONE); arcade(B, g, m - .6, 9, 2.4, 6.3); course(B, g, -m / 2, m / 2, drip(.3, side - .4), STONE, 'ashlar')
        a, b = ((s * 3.9, y0 + .8), (s * 3.9, y1 - .8)) if s > 0 else ((s * 3.9, y1 - .8), (s * 3.9, y0 + .8)); g, m = wall(a, b); wins = [arch(.8, 1.4, x, 9.4, n) for x in np.linspace(-m / 2 + 2, m / 2 - 2, 4)]; B.slab(g, [(-m / 2, side), (m / 2, side), (m / 2, hall), (-m / 2, hall)], -.6, 0, 'ashlar', STONE, wins); [B.face(g, o, (), -.35, 'glass', PANE) for o in wins]; course(B, g, -m / 2, m / 2, drip(.25, hall - .35), STONE, 'ashlar')
        q = [(s * (w + .3), y0 + .1, side), (s * (w + .3), y1, side), (s * 3.9, y1, side + 1.7), (s * 3.9, y0 + .1, side + 1.7)]; B.quad(*(q if s > 0 else q[::-1]), 'scales', TILE)
        q = [(s * 4.2, y0, hall), (s * 4.2, y1, hall), (0, y1, hall + 2.2), (0, y0, hall + 2.2)]; B.quad(*(q if s > 0 else q[::-1]), 'scales', TILE)
    g, m = wall((w, y1), (-w, y1)); B.slab(g, [(-w, 0), (w, 0), (w, side), (3.9, side + 1.6), (3.9, hall), (0, hall + 2.2), (-3.9, hall), (-3.9, side + 1.6), (-w, side)], -.8, 0, 'ashlar', STONE)
    # Three apses, the middle one with two rows of blind arches.
    for x, r, h, rows in ((0, 3.5, 11.2, ((1.6, 5.8), (6.2, 10.4))), (-6.2, 2., 6.8, ((1.4, 5.9),)), (6.2, 2., 6.8, ((1.4, 5.9),))):
        k = 9 if r > 3 else 5; p = [(x + r * math.cos(t), y1 + r * 1.05 * math.sin(t)) for t in np.linspace(0, math.pi, k + 1)]
        for a, b in zip(p, p[1:]):
            g, m = wall(a, b); B.box(g, -m / 2, m / 2, 0, h, -.3, 0, 'ashlar', STONE)
            for lo, hi in rows:
                arcade(B, g, m, 1, lo, hi, .1)
                if B.fine(.2):      # inlay of dark and rose stone over the arches
                    for q in np.arange(-m / 2 + .12, m / 2 - .15, .3):
                        B.box(g, q, q + .16, hi + .12, hi + .3, 0, .05, 'ashlar', DARK if int(q * 7) % 2 else ROSE)
            course(B, g, -m / 2, m / 2, drip(.28, h - .4), STONE, 'ashlar'); c = (x, y1); B.quad((*a, h), (*b, h), (c[0] + .02 * (b[0] - x), c[1], h + 1.5), (c[0] + .02 * (a[0] - x), c[1], h + 1.5), 'scales', TILE)
    # The drum with its ring of columns under a low dome.
    c = (0, 3.6); R = 3.55; k = 16; p = [(c[0] + R * math.cos(t), c[1] + R * math.sin(t)) for t in np.linspace(0, 2 * math.pi, k + 1)[:-1]]; z = hall + .2; B.prism([(-4.1, -.5), (4.1, -.5), (4.1, 7.7), (-4.1, 7.7)], hall, z + 1.7, 'ashlar', STONE)
    for i in range(k):
        g, m = wall(p[i], p[(i + 1) % k], z + 1.7); B.box(g, -m / 2, m / 2, 0, 4.1, -.4, 0, 'ashlar', STONE)
        if B.fine(.2):
            banded(B, g, m - .5, 2.2, 0, .3, STONE, n, .2, .16)
        column(B, g, -m / 2, .2, 2.6, .12, .16, STONE)
        if i % 2 == 0:
            B.face(g, arch(.55, 1.7, 0, .7, n), (), .012, 'glass', PANE)
        course(B, g, -m / 2, m / 2, drip(.3, 3.75), STONE, 'ashlar')
    B.lathe(c, [((R + .25) * math.cos(t), 2.0 * math.sin(t)) for t in np.linspace(0, math.pi / 2, B.round(10, 4))], B.round(32, 10), 'scales', TILE, z=z + 5.8); B.lathe(c, [(.22, 0), (.22, .4), (.05, .7), (.03, 1.6)], 6, 'iron', srgb('#4d4a45'), z=z + 7.7)
