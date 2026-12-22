"""Tokyo Tower: 333 m, decks at 150 and 250 m, the house between its feet. Plan and turn from the map; the map's heights of the decks (120 and 130 m) are not those of the
owner, who gives 150 and 249.6. Bands of orange and white as painted since 1989, the number and place of the bands by eye from photographs."""
import math

import numpy as np

from iron import *
from kit import Frame, grow, rect, ring, srgb, wall

FAR = True
ORANGE, WHITE, PANE, GREY = srgb('#d2492a'), srgb('#e8e6e0'), srgb('#4a5a66'), srgb('#c9cbca')
OUT = ([0, 20, 40, 60, 80, 100, 125, 145, 160, 190, 220, 248, 256], [44., 34.6, 26.6, 20.8, 16.8, 13.9, 11.3, 9.9, 9.0, 7.0, 5.2, 3.7, 3.2])
o = lambda z: float(np.interp(z, *OUT)); w = lambda z: 4.6 - 3.0 * z / 145
SIGNS = ((1, 1), (-1, 1), (-1, -1), (1, -1)); SIDE = ((1, 0), (0, 1), (-1, 0), (0, -1))
paint = lambda z: ORANGE if z < 143 or 178 < z < 205 or 230 < z < 256 else WHITE


def build(B):
    # Four feet, each a thin tower of its own, up to where they meet.
    zs = [1, 10, 19, 28, 37, 46]
    for sx, sy in SIGNS:
        P = lambda a, b, z: np.array([sx * (o(z) - (0 if a else w(z))), sy * (o(z) - (0 if b else w(z))), z]); q = [(0, 0), (1, 0), (1, 1), (0, 1)]; q = q if sx * sy > 0 else q[::-1]
        for z0, z1 in zip(zs, zs[1:]):
            for k in range(4):
                a, b = q[k], q[(k + 1) % 4]; B.beam(P(*a, z0), P(*a, z1), .6, .6, S, ORANGE, up=(sx, 0, 0)); cross(B, P(*a, z0), P(*b, z0), P(*b, z1), P(*a, z1), .4, .3, ORANGE); truss(B, P(*a, z1), P(*b, z1), .5, .3, np.cross(P(*b, z0) - P(*a, z0), P(*a, z1) - P(*a, z0)), ORANGE)
        c = np.array([sx * (o(0) - 2.3), sy * (o(0) - 2.3)]); B.prism([(c[0] + u * 4, c[1] + v * 4) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))], 0, 1.4, 'concrete', GREY)
    z = [46.]
    while z[-1] < 246:
        z.append(z[-1] + max(4.4, 9.6 - 5.4 * (z[-1] - 46) / 190))
    z[-1] = 248.
    for z0, z1 in zip(z, z[1:]):
        C = paint((z0 + z1) / 2)
        for sx, sy in SIGNS:
            B.beam((sx * o(z0), sy * o(z0), z0), (sx * o(z1), sy * o(z1), z1), .7 if z0 < 150 else .5, .7 if z0 < 150 else .5, S, C, up=(sx, 0, 0))
        for c, s in SIDE:
            at = lambda x, h: np.array([-s * x + c * o(h), c * x + s * o(h), h]); m = (c, s, 0); truss(B, at(-o(z1), z1), at(o(z1), z1), .6, .3, m, C); n = 3 if z0 < 60 else 2 if z0 < 150 else 1
            for j in range(n):
                x0, x1 = -1 + 2 * j / n, -1 + 2 * (j + 1) / n; cross(B, at(x0 * o(z0), z0), at(x1 * o(z0), z0), at(x1 * o(z1), z1), at(x0 * o(z1), z1), .46, .24, C)
                if j:
                    truss(B, at(x0 * o(z0), z0), at(x0 * o(z1), z1), .45, .3, m, C)
    for c, s in SIDE:      # the arch between the feet
        at = lambda x, h: np.array([-s * x + c * o(h), c * x + s * o(h), h]); e = [at((o(h) - w(h)) * math.cos(t), h) for t in np.linspace(.12, math.pi - .12, 17) for h in [22 + 23 * math.sin(t)]]
        for u, v in zip(e, e[1:]):
            truss(B, u, v, .8, .35, (c, s, .3), ORANGE)
    B.prism([(-3.2, -3.2), (3.2, -3.2), (3.2, 3.2), (-3.2, 3.2)], 20, 145, 'glass', PANE, False)      # lifts
    if B.fine(.3):
        for x, y in SIGNS:
            B.beam((x * 3.25, y * 3.25, 20), (x * 3.25, y * 3.25, 145), .35, .35, S, WHITE)
        for h in np.arange(24, 145, 4.):
            for k in range(4):
                (a, b), (c, d) = SIGNS[k], SIGNS[(k + 1) % 4]; B.beam((a * 3.25, b * 3.25, h), (c * 3.25, d * 3.25, h), .22, .22, S, WHITE)
    cut = lambda r, c: [(r, -r + c), (r, r - c), (r - c, r), (-r + c, r), (-r, r - c), (-r, -r + c), (-r + c, -r), (r - c, -r)]
    # Main deck: two storeys of glass that lean a little, white bands.
    a = cut(12.6, 3.); B.moulding(cut(10, 2.4), [(0, 141.8), (2.6, 144.2)], 'paint', WHITE)
    for z0 in (144.2, 149.2):
        B.moulding(a, [(0, z0), (.35, z0 + .1), (.35, z0 + 1.2), (0, z0 + 1.3)], 'paint', WHITE); B.moulding(a, [(0, z0 + 1.3), (.25, z0 + 4.0)], 'glass', PANE)
        if B.fine(.12):
            for u, v in zip(a, a[1:] + a[:1]):
                l = np.hypot(*np.subtract(v, u))
                for t in np.arange(0, 1, 1.35 / l):
                    p = np.array(u) + np.subtract(v, u) * t; n = np.array([v[1] - u[1], u[0] - v[0]]) / l; B.beam((*(p + n * .04), z0 + 1.3), (*(p + n * .29), z0 + 4), .1, .14, 'paint', WHITE)
    B.moulding(a, [(0, 153.2), (.5, 153.3), (.5, 154.4), (0, 154.5)], 'paint', WHITE); B.prism(a, 153.2, 154.5, 'paint', WHITE); B.prism(cut(8.8, 2), 154.5, 157.4, 'paint', WHITE); rail(B, 10.2, 154.5, 1.3, WHITE, 1.)
    # Top deck: a round-cornered drum.
    B.lathe((0, 0), [(3.4, 246.4), (5.6, 248.6), (5.9, 248.8), (5.9, 249.9)], B.round(24, 8), 'paint', WHITE); B.lathe((0, 0), [(5.8, 249.9), (5.9, 252.2)], B.round(24, 8), 'glass', PANE); B.lathe((0, 0), [(5.9, 252.2), (6.1, 252.4), (6.1, 253.3), (4.8, 254.2), (3.0, 254.4), (3., 257), (.2, 257.2)], B.round(24, 8), 'paint', WHITE)
    # The mast: a lattice, then the thin aerials.
    for z0, z1, h, C in ((257, 270, 1.55, ORANGE), (270, 284, 1.35, WHITE), (284, 298, 1.1, ORANGE), (298, 310, .8, WHITE)):
        for x, y in SIGNS:
            B.beam((x * h, y * h, z0), (x * h, y * h, z1), .22, .22, S, C)
        for u in np.arange(z0, z1 - .1, (z1 - z0) / (8 if B.fine(.3) else 3)):
            for k in range(4):
                (a, b), (c, d) = SIGNS[k], SIGNS[(k + 1) % 4]; v = u + (z1 - z0) / (8 if B.fine(.3) else 3); flat(B, (a * h, b * h, u), (c * h, d * h, v), .12, .08, (a + c, b + d, 0), C); flat(B, (c * h, d * h, u), (a * h, b * h, v), .12, .08, (a + c, b + d, 0), C); flat(B, (a * h, b * h, v), (c * h, d * h, v), .14, .1, (a + c, b + d, 0), C)
        if B.fine(.4):
            for u in np.arange(z0 + 1.2, z1 - 1.4, 2.6):
                for c, s in SIDE:
                    B.box(Frame((c * (h + .5), s * (h + .5), u), (-s, c, 0), (0, 0, 1)), -.65, .65, 0, 1.9, -.1, .1, 'paint', WHITE, True)
    B.lathe((0, 0), [(.55, 310), (.55, 318), (.38, 318.3), (.38, 325), (.2, 325.3), (.08, 333)], B.round(12, 5), 'paint', ORANGE)
    # Foot Town: five storeys on a cut square.
    a = cut(27, 6.); B.prism(a, 0, 20.4, 'concrete', WHITE, True); B.moulding(a, [(0, 19.8), (.5, 20), (.5, 21.2), (0, 21.2)], 'concrete', WHITE)
    for k in range(5):
        y = .6 + 4 * k; q = grow(a, .06)
        for u, v in zip(q, np.roll(q, -1, 0)):
            f, l = wall(u, v); B.box(f, -l / 2 + .6, l / 2 - .6, y + .9, y + 3.1, 0, .03, 'glass', PANE)
            if B.fine(.2):
                for x in np.arange(-l / 2 + .6, l / 2 - .5, 1.8):
                    B.box(f, x - .06, x + .06, y + .9, y + 3.1, 0, .14, 'paint', WHITE)
                B.box(f, -l / 2 + .5, l / 2 - .5, y + .75, y + .9, 0, .25, 'concrete', WHITE)
    B.prism(cut(12, 3), 20.4, 24.5, 'concrete', WHITE)
