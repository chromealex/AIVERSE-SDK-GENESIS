"""The Chrysler Building: 319 m. Outlines and heights of the setbacks and of the seven arches of the crown from the map."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, grow, rect, ring, srgb, wall

WHITE, GREY, STEEL, SPAN = srgb('#c9c5bb'), srgb('#6d6f73'), srgb('#c4c8cb'), srgb('#55595e')
AT = (.95, -.2)
CROWN = ((14.9, 6.5, 13.0, 227), (13.6, 7.15, 13.2, 228.4), (12.3, 7.7, 12.2, 231), (11.15, 8.6, 11., 235.5), (10.25, 9.65, 10.2, 242), (8.7, 8.7, 9.6, 249), (6.95, 6.95, 9., 256), (5.0, 5.0, 8., 262.5), (3.95, 3.95, 6.6, 267.6), (2.85, 2.85, 5.6, 272.6))


FAR = True      # detail 4 is built, not collapsed


def vault(r, rise, top, n):
    """A steep arch: half width, how high the curve stands, its top."""
    return [(r, 199.)] + [(r * math.cos(t), top - rise + rise * math.sin(t) ** .92) for t in np.linspace(0, math.pi, n + 1)] + [(-r, 199.)]


def build(B):
    x, y = AT; how = dict(stone=WHITE, spandrel=SPAN, floor=3.5, bay=2.7, share=.56, edge=1.5, stuff='brick', sill=.42, deep=.18)
    floors(B, [(-31.2, 31.9), (-31.5, -19.9), (-12.6, -22.8), (12.9, -29.1), (22.8, -31.9), (31.5, -31.9), (31.5, 31.9)], 11, 15, **how); B.prism([(-31.2, 31.9), (-31.5, -19.9), (-12.6, -22.8), (12.9, -29.1), (22.8, -31.9), (31.5, -31.9), (31.5, 31.9)], 0, 11, 'paint', srgb('#201f22'), False)
    for a, b, o in ((15, 50, [(12.9, -29.1), (22.8, -31.9), (31.5, -31.9), (31.5, 31.9), (13., 31.9), (12.9, 14.)]), (15, 50, [(-12.6, 31.9), (-31.2, 31.9), (-31.5, -19.9), (-12.6, -22.8), (-12.5, 14.)]), (50, 70, [(12.9, -26.1), (25.5, -26.0), (25.8, 26.3), (12.9, 26.2)]), (50, 70, [(-12.6, 26.1), (-25.1, 26.), (-25.2, -20.9), (-12.6, -22.8)]), (70, 80, [(12.9, -23.3), (23., -23.3), (23., 23.4), (12.9, 23.4)]), (70, 80, [(-12.6, 23.3), (-22.6, 23.3), (-22.2, -21.3), (-12.6, -22.8)]), (15, 90, [(-19.4, -14.6), (20., -14.6), (20., 14.), (-19.4, 14.)])):
        floors(B, o, a, b, parapet=1.1, **how)
    # The shaft: a cross, its corners darker strips of windows.
    floors(B, [(-16.8, -14.6), (18.3, -14.6), (18.3, 14.), (-16.8, 14.)], 90, 185, parapet=1., **how); cut = [(18.2, -9.5), (18.3, 9.6), (13.3, 9.6), (10.7, 12.5), (10.7, 14.), (-8.6, 14.), (-8.6, 12.4), (-11.8, 9.4), (-16.8, 9.3), (-16.8, -9.7), (-11.6, -9.8), (-9., -13.1), (-9., -14.6), (10.4, -14.6), (10.5, -13.1), (13.5, -9.9)]; floors(B, cut, 185, 199, parapet=1.2, **how)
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
            out += .12 + .1 * (k % 2); o = vault(r, rise, top, n); g = f.move(0, 0, out); band = min(2.5, r * .36)
            q = lambda t, d: ((r - d) * math.cos(t), top - rise + (rise - d) * math.sin(t) ** .92 if 0 < t < math.pi else top - rise); m = max(3, int(round(math.pi * r * .95 / 2.6)) | 1); e = max(2, n // m)
            if i > 1 and r > 2.5:      # windows shaped like wedges along the rim, a sector of the arch for each
                B.face(g, [(-r, 199.), (r, 199.), (r, top - rise), (-r, top - rise)], (), 0, 'gold', STEEL); B.face(g, [q(t, band + .15) for t in np.linspace(0, math.pi, e * m + 1)], (), 0, 'gold', STEEL)
                for j in range(m):
                    t = np.linspace(math.pi * j / m, math.pi * (j + 1) / m, e + 1); c0 = (t[0] + t[-1]) / 2; w = .4 * math.pi / m; h = [q(c0 - w, band), q(c0, .35), q(c0 + w, band)]; h = h if (h[1][0] - h[0][0]) * (h[2][1] - h[0][1]) > (h[1][1] - h[0][1]) * (h[2][0] - h[0][0]) else h[::-1]; deep = B.fine(.8)
                    B.face(g, [q(v, 0) for v in t] + [q(v, band + .15) for v in t[::-1]], [h] if deep else (), 0, 'gold', STEEL)
                    if deep:
                        B.sides(g, h, -.35, 0, 'gold', STEEL, True)
                    B.face(g, h, (), -.35 if deep else .04, 'glass', srgb('#2b343b'))
                o = [(r, 199.)] + [q(t, 0) for t in np.linspace(0, math.pi, e * m + 1)] + [(-r, 199.)]
            else:
                B.face(g, o, (), 0, 'gold', STEEL)
            B.sides(g, o, -out, 0, 'gold', STEEL, closed=False)
            if B.fine(.12):      # ribs of the sheets and the rolled edge
                for a, b in zip(o[1:-1], o[2:-1]):
                    B.beam(g(*a, .02), g(*b, .02), .16, .12, 'gold', STEEL)
                for t in np.linspace(.08, math.pi - .08, int(r * 5)):
                    u, v = r * math.cos(t), rise * math.sin(t) ** .92; B.beam(g(u * .985, top - rise + v * .985, .015), g(u * (1 - band / r), top - rise + v * (1 - band / rise), .015), .035, .05, 'gold', STEEL)
    B.lathe(AT, [(2.6, 270), (1.7, 274), (1.15, 279), (.8, 286), (.5, 296), (.28, 306), (.12, 314), (0, 319)], 4 if not B.fine(.3) else 8, 'gold', STEEL, turn=math.pi / 8 if B.fine(.3) else 0, smooth=False)
