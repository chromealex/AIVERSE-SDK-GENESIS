"""Fukushima Daiichi as it stands in 2026: the four units with their covers, the halls of the turbines, the two stacks, the wall against the sea.
Outlines from the map (Overture). Unit 1: cover 66 x 56 x 68 m (tepco.co.jp, record_2024040102a), finished in January 2026. Unit 3: vault 57 m long, 19 m wide, top at 53.5 m (tepco.co.jp,
world-nuclear-news.org). Stacks 59 m and 120 m (tepco, kumanichi.com). Wall 13.5 to 16 m above the sea, about 1 km (tepco, rf_20240315_1). By eye: the other heights, the shape of the
covers of units 2 and 4, the places of the stacks and of the wall, windows and colours. Metres from 37.42242 N 141.03290 E, less MID."""
import math

import numpy as np

from kit import Frame, rect, srgb, wall
from works import *

MID = (20., -125.); LOW = -9.       # the measured ground is rough here, so the walls go down into it
WHITE, PALE, BLUE, GREY, CONC, ROOF, STEEL, RUST = srgb('#b9bcba'), srgb('#a5abad'), srgb('#8fa9b8'), srgb('#8d9091'), srgb('#8b877e'), srgb('#63625f'), srgb('#92999c'), srgb('#7a5a45')


def shift(p):
    a = sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(p, p[1:] + p[:1])); return [(x - MID[0], y - MID[1]) for x, y in (p if a > 0 else p[::-1])]


def box(x0, y0, x1, y1):
    return shift([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])


def at(x, y, z=None):
    return (x - MID[0], y - MID[1]) if z is None else (x - MID[0], y - MID[1], z)


def vault(B, x0, x1, y, half, spring, top, color, ribs=6.):
    """A half round roof along x between two gables."""
    n = B.round(32, 8); t = np.linspace(0, math.pi, n + 1); X = np.array([x0, x1]) - MID[0]; Y = y - MID[1] - half * np.cos(t); Z = spring + (top - spring) * np.sin(t)
    P = np.stack(np.broadcast_arrays(X[:, None], Y[None], Z[None]), -1); U = np.stack(np.broadcast_arrays(X[:, None], (t * half)[None]), -1); B.grid(P[::-1], U[::-1], 'seam', color)
    for x, s in ((X[0], -1), (X[1], 1)):
        f = Frame((x, y - MID[1], 0), (0, s, 0), (0, 0, 1)); B.face(f, [(-half * math.cos(a) * -1, spring + (top - spring) * math.sin(a)) for a in t], (), 0, 'seam', np.asarray(color) * .95)
    if B.fine(.3):
        for x in np.arange(X[0], X[1] + .1, ribs):
            B.tube([(x, y - MID[1] - (half + .1) * math.cos(a), spring + (top - spring + .1) * math.sin(a)) for a in t], .16, 4, 'paint', STEEL)


def lattice(B, x, y, h, r, shaft, cut=False):
    """A stack held by a tower of tubes."""
    c = at(x, y); n = B.round(28, 8); B.lathe(c, [(shaft, LOW), (shaft, h), (shaft + .15, h), (shaft - .15, h), (shaft - .15, h - 3)], n, 'iron', srgb('#a4a39d'))
    if not B.fine(2):
        return
    zs = np.linspace(LOW, h - 4, max(4, int(h / 13)) if B.detail < 3 else 4); R = lambda z: r * (1 - .72 * max(z, 0) / 120); P = [[(c[0] + R(z) * a, c[1] + R(z) * b, z) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for z in zs]; k = B.round(8, 4); red, white = srgb('#a5482f'), srgb('#b8b5ab')
    for i, (a, b) in enumerate(zip(P, P[1:])):
        col = red if i % 2 else white
        for j in range(4):
            m = (j + 1) % 4; mid = (np.array(b[j]) + b[m]) / 2; B.tube([a[j], b[j]], .38, k, 'paint', col); B.tube([b[j], b[m]], .18, k, 'paint', col); B.tube([a[j], mid], .16, k, 'paint', col); B.tube([a[m], mid], .16, k, 'paint', col)
        collar(B, c, b[0][2], shaft)
    ladder(B, (c[0], c[1] - shaft - .25, 0), (c[0], c[1] - shaft - .25, h), (0, -1, 0))


def first(B):
    """Unit 1 under its great cover."""
    p = box(-25, 33, 31, 99); block(B, p, LOW, 60., WHITE, ROOF, parapet=0, stuff='seam', bay=8., row=5.4, spread=.02)
    vault(B, -25, 31, 66, 33, 60., 68., PALE, 7.)
    if B.fine(.5):
        for a, b in zip(p, p[1:] + p[:1]):
            f, l = wall(a, b); k = round(l / 8)
            for i in range(k + 1):
                x = -l / 2 + l * i / k; B.box(f, x - .2, x + .2, LOW, 60., 0, .3, 'paint', STEEL)
            for z in (14., 30., 46., 59.4):
                B.box(f, -l / 2, l / 2, z - .25, z + .25, 0, .36, 'paint', STEEL)
        ladder(B, at(31.3, 50, 0), at(31.3, 50, 60.), (1, 0, 0))


def second(B):
    """Unit 2 kept its walls; on its south stands the new hall for taking out the fuel."""
    w = dict(stuff='concrete', bay=4., row=3.6, spread=.10, dirt=.16); block(B, box(-31, -47, 8, 1), LOW, 45., BLUE, ROOF, **w); block(B, box(-48, -39, -31, -6), LOW, 16., PALE, ROOF, sides={1: None}, **w); block(B, box(8, -47, 37, 1), LOW, 17., PALE, ROOF, sides={3: None}, **w)
    B.quad(at(-29, -47, 27.), at(6, -47, 27.), at(6, -76, 27.), at(-29, -76, 27.), 'seam', GREY); p = box(-29, -76, 6, -47); block(B, p, 27., 46.5, WHITE, ROOF, sides={2: None}, stuff='seam', bay=5., row=5.)
    if B.fine(1):
        frame(B, (-28.5 - MID[0], 5.5 - MID[0]), (-75.5 - MID[1], -48 - MID[1]), LOW, 27., (5 if B.detail < 3 else 2, 4 if B.detail < 3 else 2), (9., 18., 26.4), .8, STEEL, decks=B.detail < 3)
    vents(B, -27 - MID[0], 4 - MID[0], -43 - MID[1], -4 - MID[1], 45., 9., (2.4, 2., 1.6), seed=2, keep=.4)


def third(B):
    """Unit 3 lost its top; over the pool stands the vault on its own legs."""
    p = shift([(28, -126), (19, -126), (19, -149), (4, -149), (4, -126), (-34, -126), (-34, -178), (28, -178)]); w = dict(stuff='concrete', bay=5., row=4., spread=.12, dirt=.4)
    block(B, box(-34, -178, 19, -126), LOW, 30., CONC, ROOF, parapet=0, **w); block(B, box(19, -178, 28, -126), LOW, 14., CONC, ROOF, parapet=0, sides={3: None}, **w)
    r = np.random.default_rng(3)
    if B.fine(.6):      # plates against the rays laid on the cleared floor, stumps of the posts of the lost storey
        for i in range(7):
            for j in range(4):
                B.prism(rect(6.6, 4.8, -30 + i * 7.2 - MID[0], -149 + j * 5.4 - MID[1]), 30., 30.35 + r.uniform(0, .15), 'iron', np.asarray(GREY) * r.uniform(.8, 1.1))
        for x in np.arange(-33, 18, 8.4):
            for y in (-177.2, -127):
                h = r.uniform(.6, 6); B.prism(rect(1.3, 1.3, x - MID[0], y - .65 - MID[1]), 30., 30. + h, 'concrete', np.asarray(CONC) * .85)
                if B.fine(.05):
                    for _ in range(5):
                        a = np.array([x - MID[0] + r.uniform(-.5, .5), y - MID[1] + r.uniform(-.5, .5), 30. + h]); B.beam(a, a + (r.uniform(-.5, .5), r.uniform(-.5, .5), r.uniform(.4, 1.3)), .035, .035, 'iron', RUST)
    block(B, box(-36, -173, 21, -154), 35.5, 44., WHITE, ROOF, parapet=0, stuff='seam', bay=7., row=4.2); vault(B, -36, 21, -163.5, 9.5, 44., 53.5, WHITE, 7.1)
    B.quad(at(-36, -154, 35.5), at(21, -154, 35.5), at(21, -173, 35.5), at(-36, -173, 35.5), 'seam', GREY); frame(B, (-35.5 - MID[0], 20.5 - MID[0]), (-172.5 - MID[1], -154.5 - MID[1]), 30., 35.5, (8 if B.detail < 3 else 3, 2), (32.7,), .7, STEEL, decks=False)
    for x in (-36.4, 21.4):
        frame(B, tuple(sorted((x - MID[0], x + (4 if x > 0 else -4) - MID[0]))), (-171 - MID[1], -156 - MID[1]), LOW, 44., (1, 3), (6., 14., 22., 30., 36., 42.), .5, STEEL)


def fourth(B):
    """Unit 4 is empty since 2014: the torn house and the cover that leans over it."""
    w = dict(stuff='concrete', bay=5., row=4., spread=.12, dirt=.4); block(B, box(-36, -304, 7, -256), LOW, 31., CONC, ROOF, parapet=0, **w); block(B, box(-15, -256, 2, -251), LOW, 12., CONC, ROOF, sides={0: None}, **w)
    block(B, box(-27, -341, 4, -304), LOW, 53., WHITE, ROOF, sides={2: None}, stuff='seam', bay=6., row=4.4, spread=.025); block(B, box(-27, -304, 4, -272), 31., 53., WHITE, ROOF, sides={0: None}, stuff='seam', bay=6., row=4.4, spread=.025)
    if B.fine(.5):
        for x0, x1, y, z0 in ((-27, 4, -341, LOW),):
            f, l = wall(at(x0, y), at(x1, y))
            for z in (8., 19., 30., 41., 52.5):
                B.box(f, -l / 2, l / 2, z - .2, z + .2, 0, .3, 'paint', STEEL)
        ladder(B, at(-27.3, -330, 0), at(-27.3, -330, 53.), (-1, 0, 0))
        r = np.random.default_rng(9)
        for x in np.arange(-35, 6, 7.):
            h = r.uniform(1, 9); B.prism(rect(1.2, 1.2, x - MID[0], -257.4 - MID[1]), 31., 31. + h, 'concrete', np.asarray(CONC) * .9)


def halls(B):
    """The halls of the turbines between the reactors and the sea."""
    w = dict(stuff='concrete', bay=6., row=3.6, spread=.07, dirt=.2)
    for k, (x0, y0, x1, y1, h) in enumerate(((37, 22, 73, 120, 22.), (37, -83, 71, 22, 24.), (35, -231, 71, -104, 24.), (34, -337, 70, -232, 24.))):
        block(B, box(x0, y0, x1, y1), LOW, h, BLUE if k in (1, 2) else PALE, ROOF, ribbons=((h - LOW - 4.6, h - LOW - 2.8),), **w); vents(B, x0 + 3 - MID[0], x1 - 3 - MID[0], y0 + 4 - MID[1], y1 - 4 - MID[1], h, 12., (2.8, 2.4, 1.8), seed=k)
    block(B, box(8, -126, 34, -104), LOW, 15., PALE, ROOF, **w); block(B, box(71, -200, 81, -143), LOW, 9., GREY, ROOF, sides={3: None}, **w); block(B, box(73, 37, 84, 88), LOW, 9., GREY, ROOF, sides={3: None}, **w)
    for x, y in ((96, 112), (99, 13), (97, -112), (97, -240)):
        tank(B, at(x, y), 9., LOW, 13., srgb('#a7b4b9'), dome=.12); collar(B, at(x, y), 13., 9., .7)


def sea(B):
    """The wall of 2024 against the wave: blocks of slabs, filled."""
    p = [at(*q) for q in ((60, 175), (108, 160), (116, 130), (118, -120), (116, -330), (104, -372), (52, -392))]; top = 6.5
    for i, (a, b) in enumerate(zip(p, p[1:])):
        f, l = wall(a, b); panels(B, f, l, LOW - 6, top, srgb('#a6a49b'), bay=1.5 if B.detail < 1 else 3., row=1.5, spread=.05, dirt=.2)
        g, _ = wall(b, a); panels(B, g.move(0, 0, 5.), l, LOW - 6, top, srgb('#a6a49b'), bay=1.5 if B.detail < 1 else 3., row=1.5, spread=.05, dirt=.2)
        u, v = f(-l / 2, top, 0), f(l / 2, top, 0); c, d = f(l / 2, top, -5.), f(-l / 2, top, -5.); B.quad(u, v, c, d, 'concrete', srgb('#97958d')); rails(B, [f(-l / 2, top, -.3), f(l / 2, top, -.3)], step=2.)


def build(B):
    first(B); second(B); third(B); fourth(B); halls(B); sea(B); lattice(B, -62, 14, 59., 9., 1.65); lattice(B, -66, -214, 120., 11., 1.65)
