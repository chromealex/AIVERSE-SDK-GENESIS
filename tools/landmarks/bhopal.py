"""The works of Union Carbide in Bhopal, rusting since 1984: the open frame of the MIC unit with its vessels and columns, the Sevin frame, the scrubber, the flare, tank E610 lying in the weeds.
Places and outlines of the frames and of the tank from the map (OpenStreetMap by Overture Maps); heights, vessels, pipes and rust by eye. Metres from 23.28092 N 77.41006 E."""
import math

import numpy as np

from kit import Frame, rect, srgb
from works import *

RUST, DEEP, PALE, OLD, CONC, MOSS = (np.asarray(srgb(c)) for c in ('#7a4a30', '#54352a', '#8f7a62', '#8a8c84', '#8e897c', '#59603c'))
A = math.radians(-45)       # the works stand turned by 45 degrees


def rusty(r, base=RUST):
    return base * math.exp(r.normal(0, .16))


def column(B, x, y, z0, z1, r, color, seed=0):
    """A tall vessel with rings, man-holes, a pipe down its side."""
    tank(B, (x, y), r, z0, z1, color, dome=.5, n=28, rings=5, rail=True)
    if B.fine(.1):
        for z in np.arange(z0 + 1.6, z1 - .5, 3.4):
            a = seed + z; f = Frame((x + r * math.cos(a), y + r * math.sin(a), z), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); n = 14; B.slab(f, [(.32 * math.cos(t), .32 * math.sin(t)) for t in np.arange(n) * 2 * math.pi / n], -.1, .2, 'iron', DEEP)
        pipe(B, [(x - r - .3, y, z0 - .5), (x - r - .3, y, z1 + .5), (x, y, z1 + r * .5 + .5), (x, y, z1 + r * .3)], .11, rusty(np.random.default_rng(seed)), n=10, flanges=2.6)


def drum(B, x0, x1, y, z, r, color):
    """A lying vessel on two saddles."""
    n = B.round(28, 6); t = np.linspace(0, math.pi / 2, 6 if B.detail < 2 else 2); p = [(x0 - r * .45 * math.cos(a), r * math.sin(a)) for a in t] + [(x1 + r * .45 * math.sin(a), r * math.cos(a)) for a in t]
    B.tube([(x, y, z) for x, _ in p], [max(q, .01) for _, q in p], n, 'iron', color)
    for x in (x0 + .5, x1 - .5):
        B.prism(rect(.35, r * 1.6, x, y - r * .8), z - r - .5, z - r * .5, 'concrete', CONC)


def unit(B, w, d, floors, bays, seed, cols, count):
    """An open frame of steel storeys full of vessels and pipes, plates of its decks gone here and there."""
    r = np.random.default_rng(seed); top = floors[-1] + 1.1; X, Y = np.linspace(-w / 2, w / 2, bays[0] + 1), np.linspace(-d / 2, d / 2, bays[1] + 1); far = B.detail >= 3
    if far:
        X, Y = X[[0, len(X) // 2, -1]], Y[[0, -1]]
    for x in X:
        for y in Y:
            B.prism(rect(.3, .3, x, y - .15), 0, top if r.random() < .7 else floors[-1], 'iron', rusty(r))
            if B.fine(.3):
                B.prism(rect(.8, .8, x, y - .4), -.4, .35, 'concrete', CONC)
    for k, z in enumerate(floors):
        for y in Y:
            B.beam((X[0], y, z), (X[-1], y, z), .22, .4, 'iron', rusty(r))
        for x in X:
            B.beam((x, Y[0], z), (x, Y[-1], z), .22, .4, 'iron', rusty(r))
        for x0, x1 in zip(X, X[1:]):
            for y0, y1 in zip(Y, Y[1:]):
                if r.random() < .3 + .08 * k:
                    if B.fine(.3):      # the plate has rusted through, its joists are left
                        for t in np.linspace(0, 1, 6)[1:-1]:
                            B.beam((x0 + (x1 - x0) * t, y0, z), (x0 + (x1 - x0) * t, y1, z), .08, .18, 'iron', rusty(r, DEEP))
                    continue
                B.box(FLAT(z + .2), x0, x1, y0, y1, 0, .05, 'iron', rusty(r, DEEP), back=True); B.prism([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], z + .17, z + .2, 'iron', DEEP, False)
        if not far:
            rails(B, [(X[0], Y[0], z + .25), (X[-1], Y[0], z + .25), (X[-1], Y[-1], z + .25), (X[0], Y[-1], z + .25)], rusty(r, PALE), closed=True, step=1.8)
    if B.fine(.3):
        for z0, z1 in zip([0, *floors], floors):
            for y in (Y[0], Y[-1]):
                k = int(r.integers(len(X) - 1)); B.beam((X[k], y, z0), (X[k + 1], y, z1), .14, .14, 'iron', rusty(r)); B.beam((X[k + 1], y, z0), (X[k], y, z1), .14, .14, 'iron', rusty(r))
            y = Y[0] + .9; k = r.integers(0, 2); a, b = (X[0] + 1, X[0] + 1 + (z1 - z0) * 1.1)[::1 if k else -1]     # a flight of stairs outside
            for q in (y - .9 - .6, y - .9 - 1.4):
                B.beam((a, q, z0 + .2), (b, q, z1 + .2), .06, .24, 'iron', rusty(r)); B.beam((a, q, z0 + 1.2), (b, q, z1 + 1.2), .05, .05, 'iron', PALE)
            if B.fine(.12):
                for t in np.linspace(0, 1, int((z1 - z0) / .2)):
                    B.box(FLAT(z0 + .2 + (z1 - z0) * t), a + (b - a) * t - .13, a + (b - a) * t + .13, y - 2.3, y - 1.5, 0, .03, 'iron', DEEP, back=True)
    for x, y, z0, z1, rad, c in cols:
        column(B, x, y, z0, z1, rad, c, seed + int(x * 3) + 99)
    if B.fine(.8):
        for k, z in enumerate([.0, *floors[:-1]]):
            for _ in range(3):
                x, y = r.uniform(X[0] + 2, X[-1] - 4), r.uniform(Y[0] + 1.2, Y[-1] - 1.2); q = r.uniform(.5, .95); drum(B, x, x + r.uniform(1.8, 3.2), y, z + .8 + q, q, rusty(r, OLD if r.random() < .4 else RUST))
    if B.fine(.25):
        for _ in range(count if B.detail == 0 else count // 3):       # pipes along beams, up and down
            z = float(r.choice(floors)) - r.uniform(.4, 1.2); y0, y1 = r.uniform(Y[0], Y[-1], 2); x0, x1 = np.sort(r.uniform(X[0] - 1, X[-1] + 1, 2)); z1 = max(z + r.choice((-1, 1)) * r.uniform(1.5, 5), .4); q = r.choice((.04, .06, .09, .14)); g = r.random()
            path = [(x0, y0, z), (x1, y0, z), (x1, y0, z1), (x1, y1, z1)] if g < .6 else [(x0, y0, z1), (x0, y0, z), (x0, y1, z), (x1, y1, z)]
            if min(np.linalg.norm(np.subtract(a, b)) for a, b in zip(path, path[1:])) > .6:
                pipe(B, path, float(q), rusty(r, PALE if g < .25 else RUST), n=8, flanges=3.)


def build(B):
    # The MIC unit, where the map has the "Sevin structure", and the frame beside it.
    unit(Turned(B, .5, -.6, A), 26., 16.6, (4.6, 8.8, 13., 17.4, 21.8), (5, 3), 5, ((-9., 3.6, 0, 26.5, .8, RUST), (-3.4, 4.4, 4.8, 24., .55, OLD), (4.2, -3., 0, 19., 1.05, RUST), (9.6, 3.8, 0, 28.5, .62, PALE)), 95)
    unit(Turned(B, 25.5, -49, A), 17., 16.4, (4.4, 8.6, 12.8), (3, 3), 8, ((-4., 3., 0, 15.4, .9, RUST), (4.6, -2.6, 0, 11., 1.3, OLD)), 45)
    T = Turned(B, 42, -68.5, A); unit(T, 16., 12.6, (4.2, 8.), (3, 2), 12, ((3., 2., 0, 9.6, 1.2, RUST),), 25)
    # The scrubber of the vent gas and the flare: both were out of work that night.
    column(B, -18, -14, 0, 18., .9, PALE, 3); c = (-34, -6); B.lathe(c, [(.42, 0), (.3, 30.), (.42, 30.2), (.42, 31.4), (.3, 31.4)], B.round(20, 6), 'iron', RUST)
    if B.fine(1):
        for a in (0, 2.09, 4.19):
            B.beam((c[0] + 9 * math.cos(a), c[1] + 9 * math.sin(a), 0), (c[0] + .3 * math.cos(a), c[1] + .3 * math.sin(a), 24.), .05, .05, 'iron', DEEP)
        pipe(B, [(-34, -6, 1.2), (-26, -12, 1.2), (-18.8, -14, 1.2)], .3, RUST, flanges=3.)
        pipe(B, [(-17, -13.4, 5.2), (-10, -7, 5.2), (-6, -3, 5.2)], .16, PALE, flanges=3.)
    # E610, dug out of its mound: a vessel of 15000 gallons, 2.4 m wide, 12 m long.
    T = Turned(B, 76.4, -23.3, math.radians(20)); drum(T, -6., 6., 0, 1.28, 1.2, RUST * .95)
    if B.fine(.1):
        for x, q in ((-2.2, .35), (0, .5), (1.4, .16), (2.6, .12)):
            T.lathe((x, 0), [(q, 2.3), (q, 2.75), (q * 1.4, 2.75), (q * 1.4, 2.85), (.01, 2.85)], T.round(18, 6), 'iron', DEEP)
        letters(T, Frame((0, -1.22, 1.2), (1, 0, 0), (0, 0, 1)), 'E-610', .5, .01, 'paint', PALE)
