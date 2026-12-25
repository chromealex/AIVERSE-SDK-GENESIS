"""The Pont d'Iena in Paris, 1814, widened in 1937: five arches of stone, 28 m each, with eagles in wreaths over its piers and four horsemen at its ends. Plan and lamps are of
the open map; heights, the shape of the arches and the ornament after photographs. The horsemen are figures of our own, not copies of the statues."""
import math

import numpy as np

from kit import Frame, arc, srgb
from places_kit import *

STONE, PALE, WORN, IRON, GLASS, ROAD, WALK = srgb('#b9ad95'), srgb('#c6bba3'), srgb('#9d927c'), srgb('#3d4a44'), srgb('#d9d6c8'), srgb('#5d5c5a'), srgb('#a39c8e')
A0, A1, HALF, SPAN, PIER = -325.5, -169.5, 17.5, 28., 4.
SPRING, CROWN = 28.6, 32.35


def deck(a):
    t = np.clip((a - A0) / (A1 - A0), 0, 1); return RIGHT + (LEFT - RIGHT) * t + .35 * np.sin(np.pi * t)


def build(B):
    n = B.round(20, 5); first = A0 + (A1 - A0 - 5 * SPAN - 4 * PIER) / 2; arches = []
    for k in range(5):
        c = first + SPAN / 2 + k * (SPAN + PIER); r = ((SPAN / 2) ** 2 + (CROWN - SPRING) ** 2) / (2 * (CROWN - SPRING)); t = math.asin(SPAN / 2 / r); arches.append([(c + r * math.sin(u), CROWN - r + r * math.cos(u)) for u in np.linspace(-t, t, n + 1)])
    cut = np.linspace(A0, A1, 14); top = [(a, float(deck(a))) for a in cut]
    for s in (-1, 1):      # the faces over the river
        f = Frame((0, s * HALF, 0), (-s, 0, 0), (0, 0, 1)); low = []
        for q in arches:
            low += [(q[0][0], 22.)] + q + [(q[-1][0], 22.)]
        o = [(A0, 22.)] + low + [(A1, 22.)] + top[::-1]; B.face(f, [(-s * x, y) for x, y in o], (), 0, 'ashlar', STONE)
        for q in arches:      # voussoirs
            m = q[n // 2][0]; r = ((SPAN / 2) ** 2 + (CROWN - SPRING) ** 2) / (2 * (CROWN - SPRING)); out = [(m + (x - m) * (1 + 1. / r), y + 1. * (y - (CROWN - r)) / r) for x, y in q]; e = lambda p: [(-s * x, y) for x, y in p]
            B.hood(f, e(out) if s > 0 else e(out)[::-1], e(q) if s > 0 else e(q)[::-1], 0, .10, 'ashlar', PALE) if B.fine(.1) else None
        for a, b in zip(top, top[1:]):      # cornice on its blocks, parapet
            u, v = (np.array([a[0], s * HALF, a[1]]), np.array([b[0], s * HALF, b[1]])); w = (0, s, 0); q = (u, v) if s < 0 else (v, u); bar(B, *q, w, -.42, .02, -.3, .55, 'ashlar', PALE); bar(B, *q, w, .02, 1.02, -.02, .36, 'ashlar', STONE)
            if B.fine(.16):
                bar(B, *q, w, 1.02, 1.18, -.08, .42, 'ashlar', PALE)
        if B.fine(.3):
            for a in np.arange(A0 + .5, A1, 1.05):
                y = float(deck(a)); B.box(f, -s * a - .19, -s * a + .19, y - .86, y - .42, 0, .42, 'ashlar', PALE)
        for k in range(4):      # noses of the piers, over them the eagle in its wreath
            c = first + SPAN + PIER / 2 + k * (SPAN + PIER); nose = [(c + 2.0 * math.cos(t), s * (HALF - .4) + s * 2.6 * math.sin(t)) for t in np.linspace(0, math.pi, B.round(12, 4) + 1)]
            solid(B, nose, 22., 29.4, 'ashlar', WORN); level(B, [(c + (x - c) * 1.1, s * (HALF - .4) + (y - s * (HALF - .4)) * 1.08) for x, y in nose], 29.42, 'ashlar', PALE)
            if B.fine(.3):
                solid(B, [(c + (x - c) * 1.1, s * (HALF - .4) + (y - s * (HALF - .4)) * 1.08) for x, y in nose], 29.1, 29.42, 'ashlar', PALE, False); P = lambda x, y, z: (c + x, s * (HALF + z), 31.2 + y); m = B.round(28, 8)
                B.tube([P(1.05 * math.cos(t), 1.05 * math.sin(t), .10) for t in np.linspace(0, 2 * math.pi, m + 1)], [.17 + .03 * (j % 2) for j in range(m + 1)], B.round(8, 4), 'ashlar', PALE)
                B.tube([P(0, -.55, .16), P(0, -.1, .22), P(0, .3, .2), P(0, .5, .22), P(.12, .56, .24)], [.08, .22, .17, .09, .02], B.round(8, 4), 'ashlar', PALE)
                for e in (-1, 1):
                    for j in range(5):
                        t = .55 - .38 * j; B.tube([P(e * .1, .2, .14), P(e * (.45 + .1 * math.cos(t)), .28 + .3 * math.sin(t), .16), P(e * (.55 + .32 * math.cos(t)), .3 + .75 * math.sin(t) - .12, .1)], [.07, .09, .03], 5, 'ashlar', PALE)
    for q in arches:      # vaults, and the walls of the piers under them
        z = [(q[0][0], 22.)] + q + [(q[-1][0], 22.)]; s = 0
        for a, b in zip(z, z[1:]):
            l = math.dist(a, b); B.quad((a[0], -HALF, a[1]), (a[0], HALF, a[1]), (b[0], HALF, b[1]), (b[0], -HALF, b[1]), 'ashlar', WORN, [(0, s), (2 * HALF, s), (2 * HALF, s + l), (0, s + l)]); s += l
    strips = ((-HALF + .1, -11., .16, 'concrete', WALK), (-11., -10.7, .16, 'ashlar', PALE), (-10.7, 10.7, .0, 'concrete', ROAD), (10.7, 11., .16, 'ashlar', PALE), (11., HALF - .1, .16, 'concrete', WALK))
    for (a, za), (b, zb) in zip(top, top[1:]):
        for y0, y1, h, stuff, c in strips:
            B.quad((a, y0, za + h), (b, y0, zb + h), (b, y1, zb + h), (a, y1, za + h), stuff, c)
        for y, s in ((-10.7, 1), (10.7, -1)):
            p, q = ((a, y, za), (b, y, zb)) if s < 0 else ((b, y, zb), (a, y, za)); B.quad(p, q, np.add(q, (0, 0, .16)), np.add(p, (0, 0, .16)), 'ashlar', PALE)
    if B.fine(.16):      # lines of paint
        for x in np.arange(A0 + 3, A1 - 4, 7.):
            for y in (-3.6, 3.6):
                z = [float(deck(v)) + .015 for v in (x, x + 3)]; B.quad((x, y - .06, z[0]), (x + 3, y - .06, z[1]), (x + 3, y + .06, z[1]), (x, y + .06, z[0]), 'paint', srgb('#d8d6cf'))
        for y in (-.07, .07):
            for (a, za), (b, zb) in zip(top, top[1:]):
                B.quad((a, y * 2 - .06, za + .015), (b, y * 2 - .06, zb + .015), (b, y * 2 + .06, zb + .015), (a, y * 2 + .06, za + .015), 'paint', srgb('#d8d6cf'))
    for a in np.arange(A0 + 11, A1 - 5, 17.):
        for y in (-12.2, 12.2):
            lantern(B, (a, y, float(deck(a)) + .16), 6.2, IRON, GLASS)
    for k, (a, y) in enumerate(((-170.2, -20), (-170.2, 20), (-326., -20), (-326., 20))):      # a warrior beside his horse on a tall block
        z = LEFT if a > -250 else RIGHT; e = 1 if a > -250 else -1; box = lambda u, v: [(a - u, y - v), (a + u, y - v), (a + u, y + v), (a - u, y + v)]
        solid(B, box(2.9, 1.75), 24., z + .7, 'ashlar', STONE); solid(B, box(2.6, 1.45), z + .7, z + 4.6, 'ashlar', PALE, False); B.moulding(box(2.6, 1.45), [(0, z + 4.2), (.1, z + 4.35), (.32, z + 4.55), (.32, z + 4.8), (0, z + 4.86)], 'ashlar', PALE); level(B, box(2.6, 1.45), z + 4.86, 'ashlar', PALE)
        if B.fine(.3):
            B.moulding(box(2.6, 1.45), [(.3, z + .7), (.24, z + .95), (.05, z + 1.15), (0, z + 1.2)], 'ashlar', PALE)
        if B.fine(3.):
            t = 0 if e > 0 else 180; h = z + 4.86; solid(B, box(2.25, 1.1), h, h + .16, 'ashlar', STONE); figure(B, 'horse', (a - e * .45, y - .35 * e, h + .2), 3., t, 'ashlar', PALE); figure(B, 'man', (a + e * .75, y + .75 * e, h + .16), 2.75, t + (20 if k % 2 else -15), 'ashlar', PALE)
            if B.fine(.3):      # a stump between the legs carries the horse, as stone does
                B.tube([(a - e * .4, y - .35 * e, h), (a - e * .45, y - .35 * e, h + 1.5)], [.34, .26], B.round(8, 5), 'ashlar', PALE)
    settle(B)
