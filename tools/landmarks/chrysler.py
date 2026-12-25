"""The Chrysler Building: 319 m. Outlines and heights of the setbacks and of the seven arches of the crown from the map."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, grow, rect, ring, srgb, wall

WHITE, GREY, STEEL, SPAN = srgb('#c9c5bb'), srgb('#6d6f73'), srgb('#c4c8cb'), srgb('#55595e')
AT = (.95, -.2)
CROWN = ((14.9, 6.5, 13.0, 227), (13.6, 7.15, 13.2, 228.4), (12.3, 7.7, 12.2, 231), (11.15, 8.6, 11., 235.5), (10.25, 9.65, 10.2, 242), (8.7, 8.7, 9.6, 249), (6.95, 6.95, 9., 256), (5.0, 5.0, 8., 262.5), (3.95, 3.95, 6.6, 267.6), (2.85, 2.85, 5.6, 272.6))


FAR = True      # detail 4 is built, not collapsed
BLACK = srgb('#26262a')


def shaft(B, f, l, z0, z1, k, floor=3.5):
    """A side of the shaft: strips of paired windows that climb without a break in the middle, corners in level bands of white and grey brick."""
    side = min(l * .2, 6.2); w = l - 2 * side; m = w / 3 if w > 13 else w / 2; n = 3 if w > 13 else 2
    if B.detail == 4 or l < 6:
        strips(B, f, l, z0, z1, floor, 2.7, .5, WHITE, SPAN, stuff='brick', sill=.42, deep=.18, edge=1., seed=k); return
    y = z0 + np.arange(int(round((z1 - z0) / floor))) * (z1 - z0) / round((z1 - z0) / floor); h = (z1 - z0) / len(y)
    for d in (-1, 1):
        a, b = sorted((d * l / 2, d * w / 2)); c = (a + b) / 2; many(B, f, [a], y, [b - a], h * .5, 0, 'brick', WHITE, False); rows(B, f, a, b, y + h * .5, h * .5, [c - (b - a) * .22, c + (b - a) * .22], 1.45, 'brick', GREY, seed=k + d)
    for i in range(n):
        x = -w / 2 + (i + .5) * m; g = Frame(f(x, 0, 0), f.x, f.y, f.z); e = m * .27
        for q in (-1, 1):
            u = sorted((q * m / 2, q * e)); many(B, g, [u[0]], [z0], [u[1] - u[0]], [z1 - z0], 0, 'brick', WHITE, False)
        rows(B, g, -e, e, y + h * .42, h * .58, [-e / 2, e / 2], e * .8, 'brick', WHITE, z=-.35, deep=.15, seed=k + i); many(B, g, [-e], y, [2 * e], h * .42, -.35, 'brick', GREY, False)
        for q in (-1, 1):
            t = (g(q * e, z0, -.35), g(q * e, z0, 0), g(q * e, z1, 0), g(q * e, z1, -.35)); B.quad(*(t if q < 0 else (t[1], t[0], t[3], t[2])), 'brick', WHITE, [(0, 0), (.35, 0), (.35, z1 - z0), (0, z1 - z0)])


def tower(B, o, z0, z1, parapet=1.1):
    for i, (a, b) in enumerate(zip(o, o[1:] + o[:1])):
        shaft(B, *wall(a, b), z0, z1, i * 7 + int(z0))
    B.moulding(o, [(0, z1), (.06, z1 + .01), (.06, z1 + parapet), (-.45, z1 + parapet), (-.45, z1)], 'brick', WHITE); B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), o, (), 0, 'concrete', srgb('#8b8880'))


def vault(r, rise, top, n):
    """A steep arch: half width, how high the curve stands, its top."""
    return [(r, 199.)] + [(r * math.cos(t), top - rise + rise * math.sin(t) ** .92) for t in np.linspace(0, math.pi, n + 1)] + [(-r, 199.)]


def street(B, o):
    """Black polished granite to the third floor, shops, and on two streets an entrance as high as the granite."""
    for a, b in zip(o, o[1:] + o[:1]):
        f, l = wall(a, b); gate = l > 50
        if not gate:
            shops(B, f, l, 11, BLACK, bay=6.4, pier=1.3, steel=STEEL); continue
        for d in (-1, 1):
            r = l / 2 - 6; shops(B, Frame(f(d * (6 + r / 2), 0, 0), f.x, f.y, f.z), r, 11, BLACK, bay=6.4, pier=1.3, steel=STEEL)
        g = [(-4.2, 0), (4.2, 0), (4.2, 6.6), (2.9, 9.4), (-2.9, 9.4), (-4.2, 6.6)]; B.face(f, rect(12, 11), [g], 0, 'panel', BLACK); B.sides(f, g, -2.4, 0, 'panel', srgb('#3a3236'), True); B.face(f, [(x * .01, y * .01) for x, y in g], (), -2.41, 'glass', PANE)
        pane(B, f, 0, 0, 8.4, 9.4, -2.4, srgb('#66583c'))
        if B.fine(.2):
            for x in np.linspace(-4.2, 4.2, 7):
                B.box(f, x - .07, x + .07, 0, 9.4, -2.4, -2.2, 'gold', STEEL)
            for y in np.arange(3., 9.2, .9):      # zigzags of steel over the doors
                q = np.linspace(-4.2, 4.2, 13); [B.beam(f(u, y + (.35 if i % 2 else 0), -2.15), f(v, y + (0 if i % 2 else .35), -2.15), .08, .08, 'gold', STEEL) for i, (u, v) in enumerate(zip(q, q[1:]))]
            B.box(f, -4.2, 4.2, 2.6, 2.95, -2.4, -2.05, 'gold', STEEL); letters(B, f, 'CHRYSLER BUILDING', 0, 9.75, .62, 0, .07, 'gold', STEEL, 1.2)


def build(B):
    x, y = AT; how = dict(stone=WHITE, spandrel=SPAN, floor=3.5, bay=2.7, share=.56, edge=1.5, stuff='brick', sill=.42, deep=.18)
    floors(B, [(-31.2, 31.9), (-31.5, -19.9), (-12.6, -22.8), (12.9, -29.1), (22.8, -31.9), (31.5, -31.9), (31.5, 31.9)], 11, 15, **how); street(B, [(-31.2, 31.9), (-31.5, -19.9), (-12.6, -22.8), (12.9, -29.1), (22.8, -31.9), (31.5, -31.9), (31.5, 31.9)])
    for a, b, o in ((15, 50, [(12.9, -29.1), (22.8, -31.9), (31.5, -31.9), (31.5, 31.9), (13., 31.9), (12.9, 14.)]), (15, 50, [(-12.6, 31.9), (-31.2, 31.9), (-31.5, -19.9), (-12.6, -22.8), (-12.5, 14.)]), (50, 70, [(12.9, -26.1), (25.5, -26.0), (25.8, 26.3), (12.9, 26.2)]), (50, 70, [(-12.6, 26.1), (-25.1, 26.), (-25.2, -20.9), (-12.6, -22.8)]), (70, 80, [(12.9, -23.3), (23., -23.3), (23., 23.4), (12.9, 23.4)]), (70, 80, [(-12.6, 23.3), (-22.6, 23.3), (-22.2, -21.3), (-12.6, -22.8)])):
        floors(B, o, a, b, parapet=1.1, **how)
    tower(B, [(-19.4, -14.6), (20., -14.6), (20., 14.), (-19.4, 14.)], 15, 90)
    # The shaft: a cross, its corners darker strips of windows.
    tower(B, [(-16.8, -14.6), (18.3, -14.6), (18.3, 14.), (-16.8, 14.)], 90, 185); cut = [(18.2, -9.5), (18.3, 9.6), (13.3, 9.6), (10.7, 12.5), (10.7, 14.), (-8.6, 14.), (-8.6, 12.4), (-11.8, 9.4), (-16.8, 9.3), (-16.8, -9.7), (-11.6, -9.8), (-9., -13.1), (-9., -14.6), (10.4, -14.6), (10.5, -13.1), (13.5, -9.9)]; floors(B, cut, 185, 199, parapet=1.2, **how)
    if B.fine(.4):
        for o, z in (([(-19.4, -14.6), (20., -14.6), (20., 14.), (-19.4, 14.)], 88.2), ([(-16.8, -14.6), (18.3, -14.6), (18.3, 14.), (-16.8, 14.)], 182.)):
            for a, b in zip(o, o[1:] + o[:1]):      # a frieze of wheels and mudguards in grey brick
                f, l = wall(a, b); B.box(f, -l / 2, l / 2, z, z + 1.3, 0, .06, 'brick', GREY)
                for q in np.arange(-l / 2 + 1.4, l / 2 - 1, 2.7):
                    B.slab(f, arc(.55, 0, 2 * math.pi, B.round(14, 6), q, z + .65)[:-1], 0, .14, 'gold', STEEL)
    for sx in (-1, 1):      # radiator caps with wings at the thirty-first floor
        for sy in (-1, 1):
            c = np.array((x + sx * 20.0, y + sy * 14.9)); B.lathe(c, [(1.5, 89), (1.7, 90.2), (1.2, 91.4), (.7, 92.2), (.3, 92.8), (0, 93)], B.round(18, 6), 'gold', STEEL)
            for k in (0, 1):
                d = np.array(((sx, 0), (0, sy))[k]) * -1; B.slab(Frame((*c, 0), (*d, 0), (0, 0, 1)), [(1., 90.2), (4.2, 91.6), (4.4, 92.2), (1., 91.6)], -.15, .15, 'gold', STEEL)
    for px, py, dx, dy in ((18.6, 9.6, 1, .75), (18.6, -9.7, 1, -.75), (-17.1, 9.6, -1, .75), (-17.1, -9.9, -1, -.75), (10.7, 14.3, .75, 1), (-8.7, 14.3, -.75, 1), (10.4, -14.9, .75, -1), (-9., -14.9, -.75, -1)):      # eagles of the sixty-first
        d = np.array((dx, dy)) / math.hypot(dx, dy); p = np.array((px, py)); at = lambda u, z: (*(p + d * u), z); B.tube([at(-1.05, 198.6), at(-1, 198.6), at(.8, 198.9), at(2.2, 199.3), at(3.1, 199.5), at(3.7, 199.3), at(4.1, 198.8)], [.05, 1.05, 1.0, .82, .7, .45, .1], B.round(12, 5), 'gold', STEEL)
        if B.fine(.3):
            n = np.array((-d[1], d[0]))
            for s in (-1, 1):
                B.slab(Frame((*(p + n * s * .9), 0), (*d, 0), (0, 0, 1)), [(-1, 198.2), (1.8, 198.8), (1.2, 199.6), (-1, 200.4)], -.08, .08, 'gold', STEEL); B.globe((*(p + d * 3.1 + n * s * .5), 199.75), .16, 8, 'gold', srgb('#3a3d40'))
    # The crown: seven sunbursts one behind another on each side.
    n = B.round(40, 10)
    for k in range(4):
        c, s = ((1, 0), (0, 1), (-1, 0), (0, -1))[k]; f = Frame((x, y, 0), (-s, c, 0), (0, 0, 1), (c, s, 0))
        for i, (out, r, rise, top) in enumerate(CROWN):
            out += .12 + .1 * (k % 2); o = vault(r, rise, top, n); g = f.move(0, 0, out); band = min(4.4, r * .44)
            q = lambda t, d: ((r - d) * math.cos(t), top - rise + (rise - d) * math.sin(t) ** .92 if 0 < t < math.pi else top - rise); m = max(3, int(round(math.pi * r * .95 / 3.7)) | 1); e = max(2, n // m)
            if i > 1 and r > 2.5:      # windows shaped like wedges along the rim, a sector of the arch for each
                B.face(g, [(-r, 199.), (r, 199.), (r, top - rise), (-r, top - rise)], (), 0, 'gold', STEEL); B.face(g, [q(t, band + .15) for t in np.linspace(0, math.pi, e * m + 1)], (), 0, 'gold', STEEL)
                for j in range(m):
                    t = np.linspace(math.pi * j / m, math.pi * (j + 1) / m, e + 1); c0 = (t[0] + t[-1]) / 2; w = .4 * math.pi / m; h = [q(c0 - w, band), q(c0, .35), q(c0 + w, band)]; h = h if (h[1][0] - h[0][0]) * (h[2][1] - h[0][1]) > (h[1][1] - h[0][1]) * (h[2][0] - h[0][0]) else h[::-1]; deep = B.fine(.8)
                    B.face(g, [q(v, 0) for v in t] + [q(v, band + .15) for v in t[::-1]], [h] if deep else (), 0, 'gold', STEEL)
                    if deep:
                        B.sides(g, h, -.35, 0, 'gold', STEEL, True)
                    B.face(g, h, (), -.35 if deep else .04, 'glass', srgb('#2b343b'))
                o = [(r, 199.)] + [q(t, 0) for t in np.linspace(0, math.pi, e * m + 1)] + [(-r, 199.)]
            elif i < 2 and B.detail < 3:      # the two lowest are gables of brick: a tall window with a round head, small ones beside it
                a = [(-1.7, 201.), (1.7, 201.)] + [(1.7 * math.cos(t), top - 6.2 + 1.7 * math.sin(t)) for t in np.linspace(0, math.pi, 11)]
                holes = [a] + [rect(1.3, 1.8, d * 4., z) for d in (-1, 1) for z in np.arange(201.4, top - 6.5, 3.5)] + [rect(.95, 1.1, d * 1.5, top - 3.3) for d in (-1, 1)] if i == 0 else []
                B.face(g, o, holes, 0, 'brick' if i == 0 else 'gold', WHITE if i == 0 else STEEL)
                for h in holes:
                    B.sides(g, h, -.3, 0, 'brick', GREY, True)
                    xs, ys = [q[0] for q in h], [q[1] for q in h]; B.face(g, [(u, v) for u, v in h], (), -.3, 'paint', srgb('#39424a'))
                    if B.fine(.1) and h is a:
                        [B.box(g, u - .09, u + .09, 201, top - 4.6, -.3, -.1, 'gold', STEEL) for u in (-.6, .6)]; [B.box(g, -1.7, 1.7, v, v + 1.2, -.3, -.2, 'paint', SPAN) for v in np.arange(203.4, top - 7, 3.5)]
            else:
                B.face(g, o, (), 0, 'gold', STEEL)
            B.sides(g, o, -out, 0, 'gold', STEEL, closed=False)
            if B.fine(.12):      # ribs of the sheets and the rolled edge
                for a, b in zip(o[1:-1], o[2:-1]):
                    B.beam(g(*a, .02), g(*b, .02), .16, .12, 'gold', STEEL)
                for t in np.linspace(.08, math.pi - .08, int(r * 5)):
                    u, v = r * math.cos(t), rise * math.sin(t) ** .92; B.beam(g(u * .985, top - rise + v * .985, .015), g(u * (1 - band / r), top - rise + v * (1 - band / rise), .015), .035, .05, 'gold', STEEL)
    B.lathe(AT, [(2.6, 270), (1.7, 274), (1.15, 279), (.8, 286), (.5, 296), (.28, 306), (.12, 314), (0, 319)], 4 if not B.fine(.3) else 8, 'gold', STEEL, turn=math.pi / 8 if B.fine(.3) else 0, smooth=False)
