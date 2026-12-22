"""Tokyo Tower: 333 m, decks at 150 and 250 m, the house between its feet. Plan and turn from the map; the map's heights of the decks (120 and 130 m) are not those of the
owner, who gives 150 and 249.6. Bands of orange and white as painted since 1989, the number and place of the bands by eye from photographs."""
import math

import numpy as np

from facade import letters, pane
from iron import *
from kit import Frame, grow, rect, ring, srgb, wall

FAR = True
ORANGE, WHITE, PANE, GREY = srgb('#c85c40'), srgb('#d9d8d3'), srgb('#4a5a66'), srgb('#b4b5b2')
BROWN, SCREEN, TILES = srgb('#3f3430'), srgb('#b9bcbd'), srgb('#c3beb4')
OUT = ([0, 20, 40, 60, 80, 100, 125, 145, 160, 190, 220, 248, 256], [44., 34.6, 26.6, 20.8, 16.8, 13.9, 11.3, 9.9, 9.0, 7.0, 5.2, 3.7, 3.2])
o = lambda z: float(np.interp(z, *OUT)); w = lambda z: 4.6 - 3.0 * z / 145
SIGNS = ((1, 1), (-1, 1), (-1, -1), (1, -1)); SIDE = ((1, 0), (0, 1), (-1, 0), (0, -1))
paint = lambda z: ORANGE if z < 181 or 215 < z < 235 or 257 < z < 261 else WHITE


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
    B.prism([(-3.3, -5.4), (3.3, -5.4), (3.3, -3.4), (-3.3, -3.4)], 20, 133, 'paint', srgb('#a04c38'), False)      # the stairs in their red case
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
            for h in (2., 2.75, 3.45):
                B.moulding(a, [(.05 + (h - 1.3) / 2.7 * .25, z0 + h - .05), (.13 + (h - 1.3) / 2.7 * .25, z0 + h - .04), (.13 + (h - 1.3) / 2.7 * .25, z0 + h + .04), (.05 + (h - 1.3) / 2.7 * .25, z0 + h + .05)], 'paint', WHITE)
            for u, v in zip(a, a[1:] + a[:1]):
                l = np.hypot(*np.subtract(v, u))
                for t in np.arange(0, 1, 1.35 / l):
                    p = np.array(u) + np.subtract(v, u) * t; n = np.array([v[1] - u[1], u[0] - v[0]]) / l; B.beam((*(p + n * .04), z0 + 1.3), (*(p + n * .29), z0 + 4), .1, .14, 'paint', WHITE)
    B.moulding(a, [(0, 153.2), (.5, 153.3), (.5, 154.4), (0, 154.5)], 'paint', WHITE); B.prism(a, 153.2, 154.5, 'paint', WHITE); B.prism(cut(8.8, 2), 154.5, 157.4, 'paint', WHITE); rail(B, 10.2, 154.5, 1.3, WHITE, 1.)
    # Top deck: a round-cornered drum.
    B.lathe((0, 0), [(3.4, 246.4), (5.6, 248.6), (5.9, 248.8), (5.9, 249.9)], B.round(24, 8), 'paint', WHITE); B.lathe((0, 0), [(5.8, 249.9), (5.9, 252.2)], B.round(24, 8), 'glass', PANE); B.lathe((0, 0), [(5.9, 252.2), (6.1, 252.4), (6.1, 253.3), (4.8, 254.2), (3.0, 254.4), (3., 257), (.2, 257.2)], B.round(24, 8), 'paint', WHITE)
    # The mast: a lattice, then the thin aerials.
    for z0, z1, h, C in ((257, 268, 1.5, ORANGE), (268, 280, 1.3, ORANGE), (280, 294, 1.0, WHITE), (294, 307, .75, WHITE)):
        for x, y in SIGNS:
            B.beam((x * h, y * h, z0), (x * h, y * h, z1), .22, .22, S, C)
        for u in np.arange(z0, z1 - .1, (z1 - z0) / (8 if B.fine(.3) else 3)):
            for k in range(4):
                (a, b), (c, d) = SIGNS[k], SIGNS[(k + 1) % 4]; v = u + (z1 - z0) / (8 if B.fine(.3) else 3); flat(B, (a * h, b * h, u), (c * h, d * h, v), .12, .08, (a + c, b + d, 0), C); flat(B, (c * h, d * h, u), (a * h, b * h, v), .12, .08, (a + c, b + d, 0), C); flat(B, (a * h, b * h, v), (c * h, d * h, v), .14, .1, (a + c, b + d, 0), C)
        if B.fine(.4):
            for u in np.arange(z0 + 1.2, z1 - 1.4, 2.6):
                for c, s in SIDE:
                    B.box(Frame((c * (h + .5), s * (h + .5), u), (-s, c, 0), (0, 0, 1)), -.65, .65, 0, 1.9, -.1, .1, 'paint', WHITE, True)
    B.lathe((0, 0), [(.55, 306.9), (.55, 318), (.38, 318.3), (.38, 325), (.2, 325.3), (.08, 333)], B.round(12, 5), 'paint', ORANGE)
    works(B); foot(B)


def works(B):
    """What hangs in the lattice: the red house of machines under the main deck, drums under the top one, platforms and dishes of the radio people."""
    B.prism([(-7.6, -7.6), (7.6, -7.6), (7.6, 7.6), (-7.6, 7.6)], 132.5, 141.6, 'paint', srgb('#a8503a'), False)
    for z, r in ((236.5, 5.2), (241.5, 4.6)):
        B.lathe((0, 0), [(r - 1.6, z - .7), (r, z), (r, z + 1.), (r - .3, z + 1.05), (r - 1.8, z + 1.3)], B.round(24, 8), 'paint', WHITE)
    B.lathe((0, 0), [(3.05, 254.5), (4.7, 254.6), (4.7, 257.4), (1.4, 258)], B.round(24, 8), 'paint', ORANGE)
    rng = np.random.default_rng(5)
    for z in np.arange(161, 234, 6.4):
        h = o(z); C = paint(z)
        if B.fine(.4):
            rail(B, h + 1.1, z, 1., C, 1.3)
            for c, s in SIDE:
                f = Frame((c * (h + .6), s * (h + .6), z), (-s, c, 0), (c, s, 0)); B.box(f, -h - 1.1, h + 1.1, -.55, .55, -.08, 0, S, C, True)
        for c, s in SIDE:
            for x in rng.uniform(-1, 1, 3):
                if not B.fine(.8):
                    continue
                p = np.array([-s * x * h + c * (h + 1.5), c * x * h + s * (h + 1.5), z + 1.4 + rng.uniform(0, 2)]); r = rng.uniform(.5, .95); a = np.array([-s, c, 0.]); q = np.linspace(0, 2 * math.pi, B.round(16, 6) + 1); n = np.array([c, s, 0.])
                P = np.stack([p + n * (.32 * u * u - .3) + r * u * (np.cos(q)[:, None] * a + np.sin(q)[:, None] * np.array([0, 0, 1.])) for u in (0.02, .5, .8, 1)]); U = np.zeros(P.shape[:2] + (2,)); B.grid(P[::-1], U, 'paint', srgb('#c9cac7')); B.grid(P - n * .04, U, 'paint', srgb('#a9aaa8')); B.beam(p - n * .3, p - n * 1.5, .12, .12, S, C)


def foot(B):
    """Foot Town: brown panels, a screen of upright slats over each entrance, tiles at the street; walls of the yard side have rows of windows."""
    H = 19.6; a = [(-38.6, -23.7), (-1, -30.2), (38.1, -29.9), (37.9, 22.5), (-38., 22.5)]; B.prism(a, 0, H, 'concrete', BROWN, False); B.face(Frame((0, 0, H), (1, 0, 0), (0, 1, 0)), a, (), 0, 'concrete', srgb('#8d8c87')); B.moulding(a, [(0, H - .3), (.18, H - .3), (.18, H + 1.1), (-.3, H + 1.1), (-.3, H)], 'paint', WHITE)
    for i in range(5):
        f, l = wall(a[i], a[(i + 1) % 5]); main = i in (2, 3); base = 5.2
        B.box(f, -l / 2, l / 2, 0, base, 0, .12, 'panel', TILES)
        if B.fine(.16):      # joints of the brown panels
            for x in np.arange(-l / 2 + 2.4, l / 2 - 1, 2.4):
                B.box(f, x - .04, x + .04, base, H - .3, 0, .05, 'paint', srgb('#2b2422'))
            for y in np.arange(base + 2.9, H - 1, 2.9):
                B.box(f, -l / 2, l / 2, y - .04, y + .04, 0, .05, 'paint', srgb('#2b2422'))
        if main:
            w = 11.; B.box(f, -w, w, base + 1.2, H + 2.4, .3, .5, 'paint', srgb('#8f9294'), True)
            for x in np.arange(-w, w + .1, .34 if B.fine(.16) else 1.4):
                B.fine(.45) and B.box(f, x - .07, x + .07, base + 1.2, H + 2.4, .5, .78, 'paint', SCREEN)
            B.fine(.45) and letters(B, f, 'TOKYO TOWER', 0, H - 3.4, 1.7, .78, .98, 'paint', srgb('#8e3024'))
            B.box(f, -l / 2 + 3, l / 2 - 3, base - .3, base + .35, 0, 4.2, 'paint', srgb('#c4c5c3'), True)
            for x in np.arange(-l / 2 + 6, l / 2 - 5, 5.):
                door = abs(x) < 9; pane(B, f, x, .05, 4.1, 3.5 if door else 2.6, .15, srgb('#5c5648') if door else srgb('#47525a'))
                if B.fine(.2):
                    for u in (-2.05, -1.02, 0, 1.02, 2.05):
                        B.box(f, x + u - .05, x + u + .05, 0, 3.6 if door else 2.7, .15, .26, 'paint', srgb('#54585a'))
                    B.box(f, x - 2.1, x + 2.1, 2.45, 2.56, .15, .27, 'paint', srgb('#54585a'))
        else:
            for y in (6.6, 10.4, 14.2):
                for x in np.arange(-l / 2 + 3, l / 2 - 2, 3.4):
                    pane(B, f, x, y, 2.5, 1.9, .03)
                    if B.fine(.2):
                        for u in (-1.25, 0, 1.25):
                            B.box(f, x + u - .05, x + u + .05, y, y + 1.9, .03, .14, 'paint', WHITE)
                        for v in (0, 1.9):
                            B.box(f, x - 1.3, x + 1.3, y + v - .05, y + v + .05, .03, .16, 'paint', WHITE)
    # On the roof: the hall of the lifts, tanks and coolers behind a screen.
    B.prism([(-11, -9), (11, -9), (11, 9), (-11, 9)], H, H + 5, 'concrete', srgb('#9c9a94')); rng = np.random.default_rng(3)
    for i in range(26):
        x, y = rng.uniform(-33, 33), rng.uniform(-19, 18); w, d, h = rng.uniform(.9, 2.6), rng.uniform(.8, 1.8), rng.uniform(1, 2.4)
        if abs(x) > 13 and abs(abs(x) - 30) > 3.5:
            B.prism([(x - w, y - d), (x + w, y - d), (x + w, y + d), (x - w, y + d)], H + .3, H + .3 + h, 'paint', srgb('#a4a7a7') if i % 3 else srgb('#7e8384')); B.fine(.4) and B.lathe((x, y), [(.55, h + .3), (.6, h + .5), (.5, h + .55), (.45, h + .4)], B.round(14, 6), 'paint', srgb('#55595b'), z=H)
