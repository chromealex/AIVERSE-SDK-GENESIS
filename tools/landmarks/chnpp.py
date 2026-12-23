"""The Chernobyl station beside the arch: the turbine hall 626 m long, the third unit and the first two, the red and white chimney. Outlines from the map (Overture), heights:
the reactor block 74 m and the new chimney 125 m from skyscraperpage.com, the arch side from the map; the rest, the windows and the colours by eye. Metres from 51.38972 N 30.09917 E, less MID."""
import math

import numpy as np

from kit import rect, srgb
from works import *

MID = (372., -60.)
PALE, GREY, WARM, ROOF, RED, WHITE, STEEL = srgb('#a9a9a2'), srgb('#8f918d'), srgb('#a39d8e'), srgb('#4a4846'), srgb('#a8392e'), srgb('#bfbeb7'), srgb('#9aa0a2')


def box(x0, y0, x1, y1):
    return [(x0 - MID[0], y0 - MID[1]), (x1 - MID[0], y0 - MID[1]), (x1 - MID[0], y1 - MID[1]), (x0 - MID[0], y1 - MID[1])]


def at(x, y, z=None):
    return (x - MID[0], y - MID[1]) if z is None else (x - MID[0], y - MID[1], z)


def hall(B):
    """Turbines: a wall of the south with three ribbons of glass, posts every twelve metres, lamps of the roof across it."""
    south = dict(ribbons=((3.4, 7.), (12.6, 18.6), (22.8, 27.6)), bay=6., row=1.8, lost=.05); p = box(59, -142, 685, -91); f, l = wall(p[0], p[1])
    gates = [(x - 372 - 3.2, x - 372 + 3.2, 0, 6.2) for x in (150, 300, 462, 610)]
    block(B, p, 0, 31.5, PALE, ROOF, sides={0: south, 1: dict(ribbons=((12.6, 18.6),)), 2: None, 3: None}); block(B, box(59, -91, 685, -75), 0, 39., GREY, ROOF, sides={0: dict(ribbons=((33.6, 36.6),)), 2: dict(ribbons=((9., 11.4), (18., 20.4), (27., 29.4), (33.6, 36.6))), 3: None}, bay=6.)
    if B.fine(.5):
        for x in np.arange(-312, 312.1, 12.):
            B.box(f, x - .35, x + .35, 0, 31.2, 0, .45, 'concrete', PALE)
        for a, b, _, h in gates:
            B.box(f, a - .3, b + .3, 0, h + .4, 0, .5, 'concrete', GREY); B.box(f, a, b, 0, h, .5, .58, 'seam', srgb('#5e6d74'))
    if B.fine(1.5):
        for x in np.arange(80, 680, 24.):       # the lamps of the roof
            q = box(x, -137, x + 8, -97); block(B, q, 31.5, 34.1, GREY, ROOF, 0, ribbons=((.6, 2.1),), bay=8., lost=.2)
        vents(B, 66 - 372, 676 - 372, -27, -20, 39., 13., (2.6, 2.2, 1.9), seed=3)
    if B.fine(.3):
        for x in np.arange(95, 680, 48.):
            ladder(B, at(x, -142.4, 0), at(x, -142.4, 32.4), (0, -1, 0))
        rails(B, [at(60, -91.4, 31.6), at(684, -91.4, 31.6)], step=3.)
        for z, r, c in ((9.4, .32, STEEL), (10.6, .22, WARM)):       # pipes along the wall
            pipe(B, [at(62, -143.1, z), at(683, -143.1, z)], r, c, n=10, flanges=12.)


def third(B):
    """The third unit steps up to its hall; the fourth stood behind it and lies under the arch."""
    windows = dict(ribbons=((6., 7.8), (14., 15.8), (24., 25.8)), lost=.08)
    block(B, box(56, -75, 96, 52), 0, 51., PALE, ROOF, sides={3: None}, **windows)
    block(B, box(96, -75, 148, 3), 0, 51., PALE, ROOF, sides={3: None}, **windows); block(B, box(104, -72, 137, 0), 51., 74.4, WHITE, ROOF, ribbons=((17.4, 20.4),), bay=6.)
    block(B, box(96, 3, 137, 17), 0, 27., WARM, ROOF, sides={3: None}, **{**windows, 'ribbons': ((6., 7.8), (14., 15.8))}); block(B, box(148, -75, 161, -61), 0, 39., GREY, ROOF, sides={3: None})
    block(B, box(60, 20, 88, 48), 51., 58., GREY, ROOF); block(B, box(62, -70, 90, -36), 51., 66., PALE, ROOF, ribbons=((9., 11.),))
    vents(B, 58 - 372, 94 - 372, 28, 74, 51., 9., (2.4, 2., 2.2), seed=5); vents(B, 106 - 372, 134 - 372, -8, 54, 74.4, 9., (2., 2., 1.4), seed=6, keep=.4)
    # The chimney of 2013 that took the place of the old one.
    c = at(73, -53); B.lathe(c, [(3.2, 66.), (3.2, 124.6), (3.4, 124.6), (3.4, 125.), (2.9, 125.), (2.9, 121.)], B.round(36, 8), 'iron', STEEL)
    for z in (78., 95., 112., 122.):
        collar(B, c, z, 3.2)
    ladder(B, (c[0], c[1] - 3.45, 66.), (c[0], c[1] - 3.45, 122.), (0, -1, 0))
    if B.fine(.3):
        rails(B, [at(*q, 74.4) for q in ((104.5, -71.5), (136.5, -71.5), (136.5, -.5), (104.5, -.5))], closed=True, step=2.)
        for y in (-60, -34, -10):      # outer stairs of steel
            ladder(B, at(148.4, y, 0), at(148.4, y, 52.), (1, 0, 0))
    if B.fine(1):
        pipe(B, [at(96, 20, 6), at(140, 20, 6), at(140, 8, 6), at(152, 8, 6), at(152, -58, 6)], .6, STEEL, flanges=8.)


def pair(B):
    """The first two units, 1977 and 1978, mirror one another about their chimney."""
    w = dict(ribbons=((5.4, 7.2), (13.2, 15.), (21., 22.8)), lost=.12)
    for x0, y0, x1, y1, z, c in ((340, -75, 401, -25, 36., PALE), (401, -65, 443, -25, 36., PALE), (452, -65, 502, -25, 36., PALE), (502, -75, 569.5, -25, 36., PALE), (569.5, -58.7, 627.5, -25.5, 36., PALE), (607.2, -75, 627.5, -58.7, 36., WARM), (569.5, -75, 607.2, -58.7, 47., GREY), (401, -75, 502, -65, 40., GREY), (443, -65, 452, -16, 42., WARM)):
        block(B, box(x0, y0, x1, y1), 0, z, c, ROOF, **w)
    for x in (366, 532):
        block(B, box(x, -66, x + 27, -3), 0, 52., WHITE, ROOF, ribbons=((46., 49.),)); vents(B, x + 3 - 372, x + 22 - 372, -2, 52, 52., 9., (2.2, 2., 1.5), seed=x, keep=.5)
    for x0, x1, y0, y1 in ((342, 364, 0, 32), (404, 440, 0, 32), (455, 500, 0, 32), (572, 625, 8, 32)):
        vents(B, x0 - 372, x1 - 372, y0, y1, 36., 9., (2.6, 2.2, 2.), seed=x0)
    c = at(447.5, -40); bands(B, c, 42., 150., 4.4, 3.2, (WHITE, RED), 12)
    for z in (70., 97., 124., 147.):
        collar(B, c, z, 4.4 - 1.2 * (z - 42) / 108)
    ladder(B, (c[0], c[1] - 4.6, 42.), (c[0], c[1] - 3.5, 147.), (0, -1, 0))
    if B.fine(3):      # the frame of pipes that carries it
        zs = np.linspace(42, 118, 8 if B.detail < 3 else 3); n = 6; R = lambda z: 9.5 - 4.2 * (z - 42) / 76; P = [[(c[0] + R(z) * math.cos(t), c[1] + R(z) * math.sin(t), z) for t in np.arange(n) * 2 * math.pi / n] for z in zs]; k = B.round(8, 4)
        for i, (a, b) in enumerate(zip(P, P[1:])):
            col = RED if i % 2 else WHITE
            for j in range(n):
                B.tube([a[j], b[j]], .26, k, 'paint', col); B.tube([b[j], b[(j + 1) % n]], .14, k, 'paint', col); B.tube([a[j], b[(j + 1) % n]], .12, k, 'paint', col)
                if i % 2:
                    q = (c[0] + 4 * math.cos(j * 2 * math.pi / n), c[1] + 4 * math.sin(j * 2 * math.pi / n), b[j][2]); B.tube([b[j], q], .12, k, 'paint', col)
    if B.fine(.3):
        for x in (340.3, 627.8):
            ladder(B, at(x + (.2 if x > 400 else -.5), -40, 0), at(x + (.2 if x > 400 else -.5), -40, 37.), (1 if x > 400 else -1, 0, 0))


def build(B):
    hall(B); third(B); pair(B)
