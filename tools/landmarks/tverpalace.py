"""The travelling palace of Catherine II in Tver, by Kazakov and Rossi, as restored in 2017. The plan is the map's: a main house of 66 m to the Volga (plus x), two wings and two
pavilions with domes round a court open to the town. Heights are not in open data, they follow from the number of floors and photographs: 17 m to the cornice of the house, 10 of the wings."""
import math

import numpy as np

from facade import *
from gothic import shaft
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

WALL, WHITE, ROOF, STONE = srgb('#dcc48c'), srgb('#ece7db'), srgb('#6d7a78'), srgb('#a8a297')


def body(B, p, z, rows, step=3.4, w=1.35, base=1., skip=()):
    """A plastered house: a stone foot, rows of windows between flat pilasters, a cornice."""
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b); n = max(1, int(round(l / step))) if l > 2.4 and i not in skip else 0; holes = []
        for y, h, r, head in rows:
            holes += [opening(B, f, -l / 2 + (k + .5) * l / n, y, w, h, WHITE, r, .3, .2, (2, 4 if h > 2 else 2), head=head) for k in range(n)]
        B.face(f, rect(l, z), holes if B.detail < 3 else (), 0, 'plaster', WALL)
        if B.detail == 3 and n:
            [B.face(f, h, (), .03, 'glass', PANE) for h in holes]
        B.box(f, -l / 2, l / 2, 0, base, 0, .14, 'ashlar', STONE)
        if B.fine(.3) and l > 2.4:
            for k in range(n + 1):
                x = min(max(-l / 2 + k * l / n, -l / 2 + .28), l / 2 - .28) if n else -l / 2 + .28; B.box(f, x - .28, x + .28, base, z - .9, 0, .16, 'plaster', WHITE); B.box(f, x - .36, x + .36, z - 1.3, z - .9, 0, .24, 'plaster', WHITE)
            if len(rows) > 1:
                y = rows[1][0] - .75; B.box(f, -l / 2, l / 2, y, y + .28, 0, .2, 'plaster', WHITE)
    B.moulding(p, [(0, z - .9), (.12, z - .85), (.15, z - .5), (.5, z - .25), (.6, z), (0, z + .1)], 'plaster', WHITE)


def dome(B, p, z, h, round_=True):
    """A four-sided dome that swells, with a small lantern."""
    c = np.mean(p, 0); q = np.asarray(p); prof = [(1., 0), (.985, .12), (.93, .32), (.82, .55), (.66, .74), (.46, .88), (.26, .96)]
    for (a, u), (b, v) in zip(prof, prof[1:]):
        for i in range(len(p)):
            j = (i + 1) % len(p); P = [(*(c + (q[i] - c) * a), z + h * u), (*(c + (q[j] - c) * a), z + h * u), (*(c + (q[j] - c) * b), z + h * v), (*(c + (q[i] - c) * b), z + h * v)]; B.quad(*P, 'seam', ROOF)
    t = z + h * .96; s = c + (q - c) * .24; B.prism([tuple(v) for v in s], t, t + 1.8, 'plaster', WHITE); B.moulding([tuple(v) for v in s], [(0, t + 1.6), (.3, t + 1.8), (0, t + 2.3), (-.2 * h * .24, t + 3.)], 'seam', ROOF); B.lathe(tuple(c), [(.4, t + 2.6), (.15, t + 3.4), (.3, t + 3.8), (.05, t + 4.3), (.03, t + 6.4)], 8, 'gold', srgb('#d9b45a'))
    if B.fine(.4):
        for i in range(len(p)):      # round windows in the dome
            f, l = wall(p[i], p[(i + 1) % len(p)], z); g = f.move(0, h * .22, -.35); B.slab(g, arc(.75, 0, 2 * math.pi, 16, 0, .6)[:-1], -1.2, .1, 'plaster', WHITE); B.face(g, arc(.5, 0, 2 * math.pi, 16, 0, .6)[:-1], (), .12, 'glass', PANE)


def build(B):
    two = ((1.6, 2.3, False, 0), (5.6, 2.7, False, .35)); three = ((1.6, 2.2, False, 0), (5.6, 3.7, True, 0), (11.6, 1.7, False, 0))
    house = [(27., -36.7), (43.5, -36.7), (43.5, 31.6), (27., 31.6)]; y = -2.6
    body(B, [(28.2, -36.2), (42.6, -36.2), (42.6, 31.1), (28.2, 31.1)], 13.4, three[:2] + ((10.6, 1.3, False, 0),)); hipped(B, grow([(28.2, -36.2), (42.6, -36.2), (42.6, 31.1), (28.2, 31.1)], .6), 13.4, 16.8, 4.6, 'seam', ROOF)
    mid = [(27., y - 9.6), (43.9, y - 9.6), (43.9, y + 9.6), (27., y + 9.6)]; body(B, mid, 17., three)
    for s, x in ((1, 43.9), (-1, 27.)):      # columns and a pediment in the middle
        f, l = wall((x, y - 9.6), (x, y + 9.6)) if s > 0 else wall((x, y + 9.6), (x, y - 9.6)); B.box(f, -7.4, 7.4, 0, 4.9, 0, 1.6, 'ashlar', STONE)
        for k in range(6):
            shaft(B, f, -6.6 + k * 2.64, 4.9, 15.4, .42, 1.0, WHITE)
        B.box(f, -7.6, 7.6, 15.4, 16.6, 0, 1.6, 'plaster', WHITE); B.slab(f, [(-8., 16.6), (8., 16.6), (0, 19.8)], -.6, 1.7, 'plaster', WHITE); B.face(f, [(-6.6, 16.95), (6.6, 16.95), (0, 19.3)], (), 1.72, 'plaster', WALL)
        o = arch(2.6, 2.6, 0, .3, B.round(14, 5)); B.face(f, o, (), 1.62, 'wood', srgb('#5b4531'))
    dome(B, grow(mid, .3), 17., 6.4)
    for s in (-1, 1):
        a, b = (23.4, 34.9) if s > 0 else (-36.1, -24.4); w = [(-22.3, a), (28.2, a), (28.2, b), (-22.3, b)]; body(B, w, 10.2, two); hipped(B, grow(w, .6), 10.2, 13., 5.2, 'seam', ROOF)
        a, b = (19.4, 40.) if s > 0 else (-40., -19.4); v = [(-39.4, a), (-26.6, a), (-26.6, b), (-39.4, b)]; c = (a + b) / 2; cross_ = [(-43.2, c - 6.2), (-22.4, c - 6.2), (-22.4, c + 6.2), (-43.2, c + 6.2)]; body(B, cross_, 11.8, two); body(B, v, 11.8, two); q = [(-41.4, c - 8.2), (-24.4, c - 8.2), (-24.4, c + 8.2), (-41.4, c + 8.2)]; hipped(B, grow(v, .5), 11.8, 13.2, 2.6, 'seam', ROOF); hipped(B, grow(cross_, .5), 11.8, 13.2, 2.6, 'seam', ROOF); drum = [(-39., c - 6.), (-26.9, c - 6.), (-26.9, c + 6.), (-39., c + 6.)]; B.prism(drum, 11.8, 14.4, 'plaster', WALL); B.moulding(drum, [(0, 14.), (.4, 14.3), (.4, 14.5), (0, 14.6)], 'plaster', WHITE); dome(B, grow(drum, .2), 14.5, 5.8)
