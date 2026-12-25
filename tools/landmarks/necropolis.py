"""The Mausoleum (Shchusev, 1930), the stands for guests and the graves under the Kremlin wall. Metres in the frame of kremlin.py (from the Saviour tower: x out to the square, y along the
wall to the north-west), the plan and the steps of the Mausoleum from the map, the stones after photographs."""
import math

import numpy as np

from kit import Frame, grow, rect, srgb, wall

RED, DARK, BLACK = srgb('#74433b'), srgb('#5c332d'), srgb('#1b1c1c')
GRANITE, PALE, GREY, IRON = srgb('#a7a39b'), srgb('#bdb8ae'), srgb('#6e6d6a'), srgb('#4d463c')
AT = (35., 159.)
S = 'concrete'


def yard(x0, x1, y0, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


class Stones:
    def __init__(self, B, seed=24):
        self.B, self.r = B, np.random.default_rng(seed)

    def course(self, p, z0, z1, color, long=2.9, rows=None, gloss=1.6, spread=.10, top=True, stuff=S):
        """A storey of polished blocks, each of its own tone, thin joints between them."""
        B, r = self.B, self.r
        if not B.fine(.3):
            return B.prism(p, z0, z1, stuff, color, top, gloss)
        B.prism(p, z0, z1, S, tuple(np.multiply(color, .45)), False, gloss); q = [tuple(v) for v in p]
        for a, b in zip(q, q[1:] + q[:1]):
            f, l = wall(a, b); m = rows or max(1, int(round((z1 - z0) / 1.25))); h = (z1 - z0) / m
            for i in range(m):
                n = max(1, int(round(l / long))); w = l / n; e = [-l / 2] + [-l / 2 + w * (k + (.5 if i & 1 else 0)) for k in range(0 if i & 1 else 1, n)] + [l / 2]
                for u, v in zip(e, e[1:]):
                    if v - u > .05:
                        c = tuple(np.multiply(color, np.exp(r.normal(0, spread)) * np.exp(r.normal(0, spread * .25, 3)))); B.box(f, u + (.006 if u > -l / 2 else -.017), v - (.006 if v < l / 2 else -.017), z0 + i * h + (.006 if i else 0), z0 + (i + 1) * h, 0, .02, stuff, c, gloss=gloss)
        if top:
            self.floor(grow(p, .02), z1, color, gloss)

    def floor(self, p, z, color, gloss=1.3):
        self.B.face(Frame((0, 0, z), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in p], (), 0, S, color, gloss=gloss)


LETTERS = {'Л': ((0, 0, .16, .62), (.16, .62, .52, .62), (.52, .62, .52, 0)), 'Е': ((0, 0, 0, .62), (0, .04, .42, .04), (0, .31, .36, .31), (0, .58, .42, .58)), 'Н': ((0, 0, 0, .62), (.48, 0, .48, .62), (0, .31, .48, .31)), 'И': ((0, 0, 0, .62), (.48, 0, .48, .62), (0, .04, .48, .58))}


def polish(B):
    """Stone rubbed to a mirror: the stuff of glass, its picture standing still, in the colour of the stone. Rough stones stay as they are."""
    add = B.add

    def shine(p, n, uv, f, stuff, color, gloss=1.):
        if stuff == S and gloss >= 1.25:
            uv = np.asarray(uv, float); uv = (uv - uv.mean(0)) * .002 + .075; stuff, gloss = 'glass', 1.; color = np.minimum(np.asarray(color, float) * 2.4, 1)      # glass keeps less than half of the light
        return add(p, n, uv, f, stuff, color, gloss)
    B.add = shine
    return add


def mausoleum(B):
    add = polish(B); tomb(B); B.add = add


def tomb(B):
    K = Stones(B); y0, y1 = 147., 170.8; m = 158.8
    K.course(yard(23.2, 48., 145.9, 171.9), 0, .6, GREY, 2.4, 1, 1.2)      # the platform
    # The lower storey: red wings on both sides of the entrance, a black polished wall between them, the black belt over all.
    K.course(yard(25.6, 43.2, 149.6, 168.), .6, 4.9, BLACK, 2.6, 2, 1.9, .16, False)
    for a, b in ((y0, 151.6), (166., y1)):
        K.course(yard(26.6, 46.1, a, b), .6, 2.9, RED, 3.2, 1); K.course(yard(26., 45., a + (.5 if a == y0 else .3), b - (.3 if a == y0 else .5)), 2.9, 3.3, DARK, 3.2, 1)
    K.course(yard(25.2, 44.3, 148.5, 169.1), 4.7, 6.3, BLACK, 5., 1, 1.9, .18)
    B.face(Frame((0, 0, 4.7), (-1, 0, 0), (0, 1, 0)), [(-x, y) for x, y in yard(25.2, 44.3, 148.5, 169.1)], (), 0, S, BLACK, gloss=1.6)
    for x0, x1, a, b, z0, z1, k in ((27.1, 42.5, 151.3, 166.4, 6.3, 7.5, RED), (28.3, 39.6, 153., 164.6, 7.5, 9., RED), (29.4, 38.2, 154.2, 163.4, 9., 9.55, DARK), (30.1, 37.2, 155.1, 162.5, 9.55, 10.1, RED)):
        K.course(yard(x0, x1, a, b), z0, z1, k, 3.4, 1); B.moulding(yard(x0, x1, a, b), [(.02, z1 - .2), (.1, z1 - .19), (.1, z1 + .005), (0, z1 + .01)], S, k, 1.5) if B.fine(.12) else None
    # The porch on the top: dark square posts under a slab.
    for y in np.linspace(155.7, 161.9, 7):
        for x in (30.9, 36.4):
            B.prism(yard(x - .28, x + .28, y - .28, y + .28), 10.1, 11.7, S, DARK, False, 1.6)
    for x in np.linspace(30.9, 36.4, 6)[1:-1]:
        for y in (155.7, 161.9):
            B.prism(yard(x - .28, x + .28, y - .28, y + .28), 10.1, 11.7, S, DARK, False, 1.6)
    B.prism(yard(31.9, 35.4, 156.8, 160.8), 10.1, 11.7, S, BLACK, False, 1.6); K.course(yard(30.4, 36.9, 155.2, 162.4), 11.7, 12.35, RED, 3., 1); K.course(yard(31.1, 36.2, 155.9, 161.7), 12.35, 12.8, RED, 3., 1); B.face(Frame((0, 0, 11.7), (-1, 0, 0), (0, 1, 0)), [(-x, y) for x, y in yard(30.4, 36.9, 155.2, 162.4)], (), 0, S, DARK)
    f = Frame((43.22, m, 0), (0, 1, 0), (0, 0, 1))      # the front: portal, door, steps, the name
    for s in (-1, 1):
        B.box(f, s * 2.2 - .75, s * 2.2 + .75, .6, 4.7, 0, .7, S, srgb('#201f1f'), gloss=1.9); B.box(f, s * 1.3 - .14, s * 1.3 + .14, .6, 4.1, 0, .5, S, srgb('#5d4a37'), gloss=1.7)
        for j in range(12) if B.fine(.12) else ():      # bronze grilles by the wings
            B.box(f, s * 5.9 - .55 + j * .1, s * 5.9 - .5 + j * .1, 1.2, 4.2, .02, .1, 'iron', srgb('#22211f'))
    B.box(f, -1.5, 1.5, 4.1, 4.7, 0, .6, S, srgb('#201f1f'), gloss=1.9); B.box(f, -1.16, 1.16, .6, 4.1, -.02, .05, 'iron', srgb('#08090a')); B.box(f, -.62, -.58, .6, 3.6, .05, .1, 'iron', srgb('#6b563a')); B.box(f, .58, .62, .6, 3.6, .05, .1, 'iron', srgb('#6b563a'))
    for k in range(3):
        B.prism(yard(47.9, 48.4 + .38 * (2 - k), m - 4.6, m + 4.6), 0, .15 * (k + 1), S, srgb('#4b4a49') if k & 1 else srgb('#565453'), gloss=1.3)
    g = Frame((44.32, m, 5.18), (0, 1, 0), (0, 0, 1)); B.box(g, -4.4, 4.4, -.42, 1.06, 0, .07, S, srgb('#202120'), gloss=1.9) if B.fine(.05) or B.detail < 3 else None
    if B.fine(.16):
        x = -2.75
        for k in 'ЛЕНИН':
            for a, b, c, d in LETTERS[k]:
                B.beam(g(x + a * 1.5, b * 1.15, .09), g(x + c * 1.5, d * 1.15, .09), .13, .06, S, srgb('#8c4138'), up=g.z)
            x += 1.18
    # A low wall round the platform with its beds, piers at the entrance.
    for p in (yard(51.6, 52.4, 141., 155.6), yard(51.6, 52.4, 162., 176.4), yard(23., 52.4, 140.4, 141.1), yard(23., 52.4, 176.3, 177.)):
        K.course(p, 0, .95, GREY, 1.9, 1, 1.4)
    for y in (155.2, 162.4):
        K.course(yard(51.2, 53., y - .45, y + .45), 0, 1.75, RED, 2., 1); K.course(yard(47.8, 51.3, y - .2, y + .2), 0, .95, RED, 2., 1)
    for s in (-1, 1):      # stairs up to the stand on the side
        for k in range(14):
            y = m + s * (13.2 - k * .36); z = .6 + .2 * (k + 1); B.prism(yard(27.4, 30., *sorted((y - s * .36, y))), .6, z, S, DARK, True, 1.3) if B.fine(.3) else None


def stand(B, y0, y1, back, front, wide, low=.95, high=3.9, rows=9, seed=3):
    """A stand: a wall of granite blocks to the square, steps that rise to the wall, passages between its parts."""
    K = Stones(B, seed); n = max(1, int(round((y1 - y0) / 9.6))); w = (y1 - y0) / n
    K.course(yard(back - .5, back, y0, y1), 0, high + 1.0, GRANITE, 2.2, 4, 1., .07)
    for i in range(n):
        a, b = y0 + i * w, y0 + (i + 1) * w - 1.5; m = rows if B.fine(.3) else 3
        for k in range(m):
            x1 = front - (front - back) * k / m; x0 = front - (front - back) * (k + 1) / m; z = low + (high - low) * k / (m - 1); B.prism(yard(x0, x1, a, b), 0 if k == 0 else z - (high - low) / (m - 1) - .02, z, 'ashlar', PALE if k & 1 else GRANITE)
        for k in range(m * 2 if B.fine(.16) else m):      # the passage climbs twice as fine
            q = m * 2 if B.fine(.16) else m; x1 = front - (front - back) * k / q; x0 = front - (front - back) * (k + 1) / q; z = low * .3 + (high - low * .3) * k / (q - 1); B.prism(yard(x0, x1, b + .01, b + 1.49), max(0, z - .9), z, 'ashlar', GREY)
        K.course(yard(front, front + .36, a, b), 0, low + .85, GRANITE, 1.7, 2, 1., .08)
        for y in (a, b - .22):
            c = [(back, 0), (front + .3, 0), (front + .3, low + .85), (back, high + .8)]; f = Frame((0, y, 0), (1, 0, 0), (0, 0, 1)); g = Frame((0, y + .22, 0), (-1, 0, 0), (0, 0, 1)); B.face(f, c, (), 0, 'ashlar', GRANITE); B.face(g, [(-u, v) for u, v in c], (), 0, 'ashlar', GRANITE); B.quad((front + .3, y, low + .85), (front + .3, y + .22, low + .85), (back, y + .22, high + .8), (back, y, high + .8), 'ashlar', PALE)


def wallx(y):
    return 1.6 + (4.5 * y / 157.4 if y < 157.4 else 4.5 + 4.7 * (y - 157.4) / 157.4)


def bust(B, x, y, k, r):
    """A head and shoulders of stone on a tall block, a slab before it. No likeness: nobody is told apart at this distance."""
    stone = (srgb('#8d8a86'), srgb('#4a4848'), srgb('#7d5e55'), srgb('#a8a49c'))[k % 4]; B.prism(yard(x - .42, x + .42, y - .42, y + .42), 0, 1.75, S, (GREY, BLACK, RED)[k % 3], gloss=1.5); B.prism(yard(x + .7, x + 2.9, y - .55, y + .55), 0, .22, S, (GREY, BLACK, RED)[k % 3], gloss=1.6)
    n = B.round(20, 6); prof = [(.30, 1.75), (.26, 1.85), (.33, 2.02), (.36, 2.16), (.27, 2.27), (.115, 2.33), (.10, 2.42), (.12, 2.47), (.150, 2.56), (.158, 2.68), (.135, 2.80), (.07, 2.87), (0, 2.88)]; q = np.array(prof); a = np.linspace(0, 2 * math.pi, n + 1); out = 1 + .45 * np.exp(-((q[:, 1] - 2.12) / .16) ** 2)
    P = np.stack([x + q[:, None, 0] * np.cos(a) * np.where(q[:, None, 1] > 2.4, 1.12, .85), y + q[:, None, 0] * np.sin(a) * out[:, None], np.broadcast_to(q[:, None, 1], (len(q), n + 1))], -1); B.grid(P, np.stack(np.broadcast_arrays(a * .3, q[:, None, 1]), -1), S, stone, gloss=1.2)
    if B.fine(.05):
        B.beam((x + .165, y, 2.55), (x + .185, y, 2.64), .05, .05, S, stone); B.beam((x + .12, y - .09, 2.665), (x + .12, y + .09, 2.665), .05, .04, S, stone)


def graves(B):
    r = np.random.default_rng(7)
    for k in range(12):
        bust(B, 13.6, 142.5 + k * 2.75, k, r)
    f, l = wall((wallx(228) + .0, 228.), (wallx(88), 88.))
    if B.fine(.3):      # the boards of the niches: black, letters of gold too small to read
        n = 120; lo = 144.5; hi = 170.
        for k in range(n):
            y = 88.6 + k * 139 / n
            if abs(y - 157.4) < 6.2:
                continue
            for z in ((1.75,) if k % 5 else (1.75, 2.35)):
                g = Frame((wallx(y), y, z), (0, 1, 0), (0, 0, 1)); B.box(g, -.32, .32, 0, .42, 0, .05, S, BLACK, gloss=1.8)
                if B.fine(.08):
                    for j in range(3):
                        B.box(g, -.2 + .03 * j, .2 - .03 * j, .29 - j * .1, .315 - j * .1, .05, .056, 'gold', srgb('#a98a4a'))
    for y0, y1 in ((60., 139.), (180., 262.)):      # long beds of the common graves, edged with granite
        for x in (9.6, 12.4):
            B.prism(yard(x, x + .18, y0, y1), 0, .28, S, GREY, gloss=1.3)


def chain(B, pts, step=2.9, high=.95, color=IRON):
    """Posts and hanging chains along a line."""
    p = np.asarray(pts, float); cut = [p[0]]
    for a, b in zip(p, p[1:]):
        n = max(1, int(round(np.linalg.norm(b - a) / step))); cut += [a + (b - a) * k / n for k in range(1, n + 1)]
    for q in cut:
        B.lathe(tuple(q), [(.10, 0), (.10, .05), (.055, .08), (.05, high - .08), (.075, high - .06), (.075, high), (0, high + .02)], B.round(10, 4), 'iron', color)
    for a, b in zip(cut, cut[1:]):
        if B.fine(.04 if B.detail < 1 else .16) or B.detail < 2:
            t = np.linspace(0, 1, 9 if B.detail else 15); B.tube([(*(a + (b - a) * u), high - .12 - .30 * 4 * u * (1 - u)) for u in t], .022, 4 if B.detail else 5, 'iron', color)


def build(B):
    B.shift = (-AT[0], -AT[1], 0.); B.foot = 3.
    mausoleum(B)
    stand(B, 186.2, 196.2, 26., 33., 7); stand(B, 196.8, 258.6, 26., 38.6, 12, seed=4); stand(B, 259.2, 268., 26., 33., 7, seed=5)
    stand(B, 122.4, 131.4, 30.6, 38.2, 7, seed=6); stand(B, 59.4, 121.8, 30.6, 44.4, 12, seed=7); stand(B, 49.6, 58.8, 30.6, 41., 7, seed=8)
    graves(B)
    if B.detail < 3:
        chain(B, [(58., 178.5), (58., 139.)]); chain(B, [(58., 178.5), (46.5, 180.), (46.5, 270.)]); chain(B, [(58., 139.), (51.5, 137.), (51.5, 47.)])
