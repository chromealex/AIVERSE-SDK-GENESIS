"""The Historical Museum on Red Square, 1883, by Sherwood: brick, towers with tents, belts of small arches. Plans, heights and tops of its parts are the map's (from, to, height of the
roof, outline); the carving after photographs. x to the north-east, minus y to Red Square."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall
from russian import kokoshnik

BRICK, TRIM, SILVER, GOLD = srgb('#b84038'), srgb('#c04e44'), srgb('#d2d1cc'), srgb('#d9a942')
pairs = lambda s: [tuple(map(float, q.split(','))) for q in s.split()]
PARTS = (
    (0, 11, 0, '-21.2,-55.6 -21.2,-60.1 -16.8,-60.1 -16.7,-55.6'),
    (0, 11, 0, '12.8,56.5 12.9,44.2 26,44.3 26,56.3'),
    (0, 12, 0, '-5.2,60.1 -5.2,53.8 4.7,53.9 4.7,60.2'),
    (0, 13, 2.5, '-16.7,-55.6 -16.7,-59.3 -11.3,-59.3 -11.3,-55.6'),
    (0, 13, 2.5, '15.1,-55.6 10.3,-55.6 10.3,-59.3 15.1,-59.3'),
    (0, 16, 0, '-17.7,-55.7 -17.7,-46.8 -27.3,-46.7 -27.3,-55.6'),
    (0, 17, 0, '-6,-55.7 -11.3,-55.6 -11.3,-60.1 -6,-60.2'),
    (0, 17, 0, '17,-54.5 -17.7,-54.6 -17.7,-55.7 17,-55.6'),
    (0, 17, 0, '5.4,-59.2 5.4,-55.6 -6,-55.7 -6,-59.3'),
    (0, 18, 0, '17,-46.7 25.7,-46.7 25.8,-30.6 24.7,-30.6 24.7,-45.6 17,-45.7'),
    (0, 18, 0, '24.6,3.6 24.6,-15.3 26.6,-15.3 26.7,3.6'),
    (0, 20, 2, '24.7,-30.6 17.1,-30.6 17,-45.7 24.7,-45.6'),
    (0, 20, 2, '24.8,28.4 12.9,28.4 13.3,11.9 14.4,11.8 14.3,-14 12.7,-14 12.8,-36.4 24.7,-36.4'),
    (0, 20.5, 0, '-13.7,25.8 -26.3,25.8 -26.2,13.2 -25.5,13.2 -25.5,-11.5 -26.2,-11.5 -26.2,-22.8 -25.8,-22.8 -25.7,-46.7 -17.7,-46.8 -17.7,-30.7 -16.2,-30.7 -16.4,-25.5 -12.3,-25.6 -12.3,-13.9 -14.6,-13.9 -14.6,11.9 -13.3,11.9'),
    (0, 22, 0, '-24.9,-21.9 -15.4,-21.9 -15.4,-12.1 -24.9,-12.1'),
    (0, 22, 0, '-25,14.9 -15.6,15 -15.7,24.8 -25.2,24.7'),
    (0, 24, 0, '-13.9,44 -26,43.9 -25.7,25.8 -13.7,25.8'),
    (0, 24, 0, '12.9,28.4 27.3,28.4 27.3,44.3 12.9,44.2'),
    (0, 26, 0, '-5.2,53.8 -5.2,55 -14,54.9 -13.8,36.2 12.9,36.4 12.8,55.1 4.7,55.1 4.7,53.9'),
    (0, 26, 0, '17,-46.7 17.1,-30.6 -17.7,-30.7 -17.7,-46.8'),
    (0, 28, 3.5, '-24.8,26.9 -14.5,27.1 -14.7,43 -25,42.8'),
    (0, 30, 5, '-14.6,11.9 -14.6,-13.9 14.3,-14 14.4,11.8'),
    (0, 30, 6, '26.2,29.4 26.2,43.3 13.9,43.3 13.9,29.4'),
    (0, 33, 3, '-10.7,-46.7 -10.7,-54.6 9.9,-54.5 9.9,-46.6'),
    (0, 37, 1, '9.9,-46.6 9.9,-54.5 17,-54.5 17,-46.7'),
    (11, 19, 0, '-21.9,55.3 -24.8,52.4 -24.9,48.3 -22,45.4 -17.9,45.3 -14.9,48.2 -14.9,52.3 -17.7,55.2'),
    (11, 19, 0, '17.4,55.4 14.4,52.6 14.4,48.5 17.2,45.5 21.3,45.5 24.3,48.3 24.3,52.4 21.5,55.4'),
    (12, 23, 0, '-3.7,53.8 3.4,53.9 3.4,59.1 -3.7,59.1'),
    (16, 26, 0, '-23.6,-54.1 -21.3,-54.2 -19.7,-52.6 -19.7,-50.3 -21.3,-48.7 -23.5,-48.6 -25.1,-50.2 -25.2,-52.5'),
    (16, 26, 0, '20.6,-54 22.8,-54.1 24.5,-52.5 24.5,-50.2 22.9,-48.6 20.6,-48.6 19,-50.2 19,-52.4'),
    (17, 19, 0, '-6.9,-58.7 -6.9,-57.1 -8,-56.1 -9.5,-56.1 -10.6,-57.2 -10.5,-58.7 -9.5,-59.8 -8,-59.7'),
    (19, 26, 0, '-21.7,54.8 -24.3,52.2 -24.4,48.5 -21.8,45.9 -18.1,45.8 -15.4,48.4 -15.4,52.1 -18,54.7'),
    (19, 26, 0, '17.6,54.9 14.9,52.4 14.9,48.7 17.4,46 21.1,46 23.8,48.5 23.8,52.2 21.3,54.9'),
    (20.5, 24, 3, '-18,-22.7 -24.8,-22.8 -24.8,-38.5 -17.7,-38.7 -17.7,-30.7'),
    (20.5, 32, 11, '-23.9,-20.9 -16.4,-20.9 -16.4,-13.1 -23.9,-13.1'),
    (20.5, 32, 11, '-24,15.9 -16.6,16 -16.7,23.8 -24.2,23.7'),
    (20.5, 32, 11, '-24.3,-11.5 -15.5,-11.6 -15.4,13 -24.2,13.1'),
    (23, 30, 6, '-2.7,53.8 -1.2,52.3 0.9,52.3 2.4,53.8 2.4,56 0.7,57.6 -1.3,57.5 -2.7,56'),
    (24, 26, 0, '2.4,53.8 2.4,56 0.7,57.6 -1.3,57.5 -2.7,56 -2.7,53.8'),
    (26, 27, 1, '-2.7,56 -2.7,53.8 2.4,53.8 2.4,56'),
    (26, 28, 0, '-21.5,54.3 -23.8,52 -23.8,48.7 -21.6,46.4 -18.3,46.3 -15.9,48.6 -15.9,51.9 -18.2,54.3'),
    (26, 28, 0, '17.8,54.4 15.4,52.1 15.4,48.9 17.7,46.5 20.9,46.5 23.3,48.8 23.3,52 21,54.4'),
    (26, 30, 3, '-10.6,-30.7 -10.7,-46.7 9.9,-46.6 10,-30.6'),
    (26, 31, 5, '-23.3,-53.6 -21.5,-53.7 -20.2,-52.4 -20.2,-50.5 -21.5,-49.2 -23.3,-49.1 -24.6,-50.5 -24.7,-52.3'),
    (26, 31, 5, '20.8,-53.6 22.6,-53.6 24,-52.3 24,-50.4 22.7,-49.1 20.8,-49.1 19.5,-50.4 19.5,-52.2'),
    (26, 34, 8, '-12.7,53.8 -12.6,37.4 11.9,37.5 11.8,53.9'),
    (28, 34, 0, '-21.3,53.8 -23.3,51.8 -23.3,48.9 -21.3,46.9 -18.5,46.8 -16.4,48.8 -16.4,51.7 -18.4,53.8'),
    (28, 34, 0, '18,53.9 15.9,51.9 15.9,49.1 17.9,47 20.8,47 22.8,49 22.8,51.8 20.8,53.9'),
    (30, 37, 5, '-6.7,-51.2 -6.7,-55.2 5.9,-55.1 5.9,-51.1'),
    (33, 40, 10, '7.5,-54.5 7.5,-46.6 -9,-46.7 -9.1,-54.6'),
    (34, 46, 15, '-21,53.3 -22.8,51.6 -22.8,49.1 -21.1,47.4 -18.7,47.3 -16.9,49 -16.9,51.5 -18.6,53.3'),
    (34, 46, 15, '18.2,53.4 16.4,51.7 16.4,49.3 18.1,47.5 20.6,47.5 22.3,49.2 22.3,51.6 20.6,53.4'),
    (37, 43, 0, '-15.1,-52.7 -13.5,-52.6 -12.4,-51.5 -12.4,-49.9 -13.5,-48.8 -15.1,-48.8 -16.3,-49.9 -16.2,-51.5'),
    (37, 43, 0, '12.8,-52.8 14.4,-52.8 15.5,-51.6 15.5,-50 14.3,-48.9 12.7,-48.9 11.6,-50.1 11.6,-51.7'),
    (43, 57, 10, '-14.9,-52.1 -13.7,-52.1 -12.9,-51.3 -12.9,-50.1 -13.7,-49.3 -14.9,-49.3 -15.8,-50.1 -15.7,-51.3'),
    (43, 57, 10, '13,-52.3 14.2,-52.3 15,-51.4 15,-50.2 14.1,-49.4 12.9,-49.4 12.1,-50.3 12.1,-51.4'),
)
BASE = '-25.5,-11.5 -26.2,-11.5 -26.2,-22.8 -25.8,-22.8 -25.7,-46.7 -27.3,-46.7 -27.3,-55.6 -26.3,-55.6 -26.3,-57.6 -21.2,-57.6 -21.2,-60.1 -16.8,-60.1 -16.7,-59.3 -11.3,-59.3 -11.3,-60.1 -6,-60.2 -6,-59.3 -4.8,-59.3 -4.8,-60.2 3.8,-60.1 3.9,-59.2 5.4,-59.2 5.4,-59.9 10.3,-60 10.3,-59.3 15.1,-59.3 15.1,-59.9 19.4,-59.9 19.4,-57.4 23.7,-57.4 23.7,-55.6 26.1,-55.6 26.1,-46.7 25.7,-46.7 25.8,-30.6 24.7,-30.6 24.6,-15.3 26.6,-15.3 26.7,3.6 24.6,3.6 24.8,28.4 27.3,28.4 27.3,44.3 26,44.3 26,56.3 12.8,56.5 12.8,55.1 4.7,55.1 4.7,60.2 -5.2,60.1 -5.2,55 -14,54.9 -14,56.8 -26.1,56.7 -26,43.9 -25.7,25.8 -26.3,25.8 -26.2,13.2 -25.5,13.2'      # the whole house, under its parts


def within(p, q):
    n, hit = len(q), False
    for i in range(n):
        (x0, y0), (x1, y1) = q[i - 1], q[i]
        if (y0 > p[1]) != (y1 > p[1]) and p[0] < (x1 - x0) * (p[1] - y0) / (y1 - y0) + x0:
            hit = not hit
    return hit


def roof(B, p, z0, z1, stuff='seam', color=SILVER, ribs=True):
    """Over four corners a ridge, over more a tent."""
    q = np.asarray(p, float); c = (q.min(0) + q.max(0)) / 2; half = (q.max(0) - q.min(0)) / 2; w = half.min() * .97; e = grow(p, .35)
    t = c + np.sign(q - c) * np.maximum(half - w, .12) if len(p) == 4 else c + (q - c) * .04
    for i in range(len(p)):
        j = (i + 1) % len(p); a, b, d, g = (*e[i], z0), (*e[j], z0), (*t[j], z1), (*t[i], z1); l = math.dist(a, b); h = math.dist(a, g); B.quad(a, b, d, g, stuff, color, [(0, 0), (l, 0), (l, h), (0, h)])
        if ribs and B.fine(.2):
            B.beam(a, g, .16, .16, stuff, color)
    return c


def finial(B, c, z, high):
    B.lathe(c, [(.3, z - .3), (.22, z + high * .2), (.34, z + high * .27), (.12, z + high * .36), (.05, z + high * .5)], B.round(12, 5), 'gold', GOLD); B.globe((*c, z + high * .5), high * .1, B.round(12, 5), 'gold', GOLD); B.beam((*c, z + high * .5), (*c, z + high), .07, .07, 'gold', GOLD)
    if B.fine(.3):      # an eagle, much simplified
        for s in (-1, 1):
            B.slab(Frame((*c, z + high * .62), (1, 0, 0), (0, 0, 1)), [(s * u, v) for u, v in ((0, 0), (high * .2, high * .16), (high * .24, high * .34), (high * .1, high * .2), (0, high * .26))][::s], -.04, .04, 'gold', GOLD); B.slab(Frame((*c, z + high * .62), (-1, 0, 0), (0, 0, 1)), [(-s * u, v) for u, v in ((0, 0), (high * .2, high * .16), (high * .24, high * .34), (high * .1, high * .2), (0, high * .26))][::-s], -.04, .04, 'gold', GOLD)


def side(B, f, l, z0, z1, rich):
    """Brick between two corners: tiers of arched windows, belts of small arches, a cornice of teeth."""
    n = max(1, int(round(l / 3.5))) if l > 2.1 else 0; s = l / max(n, 1); tiers = max(1, int(round((z1 - z0) / 5.6))); h = (z1 - z0) / tiers; holes = []
    for t in range(tiers):
        y = z0 + t * h
        for k in range(n):
            if h > 3.2:
                w = min(1.25, s * .42); holes.append(opening(B, f, -l / 2 + (k + .5) * s, y + h * .24, w, h * .56, TRIM, True, .45, .2 if s > 2.6 else 0, (2, 4), stuff='brick', bars=srgb('#c9b28f')))
    B.face(f, rect(l, z1 - z0, 0, z0), holes, 0, 'brick', BRICK)
    for t in range(tiers + 1):
        y = z0 + t * h; B.box(f, -l / 2 - .1, l / 2 + .1, y - .45, y - .15, 0, .24, 'brick', TRIM) if t else None
        if t and B.fine(.25) and rich:      # little arches under the belt
            m = max(1, int(l / .8)); w = l / m
            for k in range(m):
                x = -l / 2 + (k + .5) * w; B.hood(f, arc(w * .5, 0, math.pi, B.round(8, 4), x, y - .95), arc(w * .32, 0, math.pi, B.round(8, 4), x, y - .95), 0, .18, 'brick', TRIM); B.box(f, x - w * .5, x - w * .34, y - 1.5, y - .95, 0, .18, 'brick', TRIM)
    if n and B.fine(.35):
        for k in range(n + 1):      # half columns
            x = min(max(-l / 2 + k * s, -l / 2 + .28), l / 2 - .28); B.box(f, x - .24, x + .24, z0, z1 - 1.5, 0, .26, 'brick', BRICK)
            for t in range(tiers):
                B.box(f, x - .32, x + .32, z0 + (t + .45) * h, z0 + (t + .55) * h, 0, .36, 'brick', TRIM)


def snow(B, p, z, out=.5):
    """A cornice with its white tin on top."""
    B.moulding(p, [(0, z - 1.1), (.18, z - 1.), (.2, z - .7), (out * .7, z - .5), (out, z - .25), (out, z - .1)], 'brick', TRIM); B.moulding(p, [(out + .05, z - .1), (out + .05, z), (-.1, z + .3)], 'seam', SILVER)


def spike(B, c, r, z0, z1, n=8, bird=0.):
    """A white tent, bent outwards at its foot."""
    p = ring(n, r, math.pi / n, c); B.moulding(p, [(.5, z0), (0, z0 + (z1 - z0) * .16), (-r * .5, z0 + (z1 - z0) * .55), (-r + .1, z1)], 'scales', SILVER); B.moulding(p, [(-.4, z0 - .02), (.5, z0)], 'brick', TRIM)
    if B.fine(.2):
        for q in p:
            v = np.subtract(q, c) / r; B.tube([(*(np.array(c) + v * (r + d)), z0 + (z1 - z0) * k) for d, k in ((.5, .01), (.02, .16), (-r * .5 + .02, .55), (-r + .12, 1))], .07, 5, 'seam', SILVER)
    if bird:
        finial(B, c, z1, bird)


def tier(B, c, r, z0, z1, n=8, crown=True):
    p = ring(n, r, math.pi / n, c)
    for i in range(n):
        f, l = wall(p[i], p[(i + 1) % n]); w = l * .4; o = [opening(B, f, 0, z0 + (z1 - z0) * .22, w, (z1 - z0) * .55, TRIM, True, .3, .1, (2, 3), stuff='brick', bars=srgb('#c9b28f'))]; B.face(f, rect(l, z1 - z0, 0, z0), o, 0, 'brick', BRICK); B.box(f, -l / 2 - .05, -l / 2 + .16, z0, z1, 0, .14, 'brick', TRIM); B.box(f, l / 2 - .16, l / 2 + .05, z0, z1, 0, .14, 'brick', TRIM)
        if crown:
            kokoshnik(B, f.move(0, z1 + .1, .15), l * .96, l * .62, .8, 'brick', SILVER, .15)
    snow(B, p, z1 + .1, .35)


def front(B):
    """Red Square's side, y below -44: the map has its parts too rough. Heights are read off a photograph from the square."""
    low = [(-26.6, -44.), (-26.6, -57.5), (-21.2, -57.5), (-21.2, -59.6), (-8.5, -59.6), (-8.5, -60.6), (8.5, -60.6), (8.5, -59.6), (21.2, -59.6), (21.2, -57.5), (26.6, -57.5), (26.6, -44.)]; high = [(-17.4, -44.), (-17.4, -55.), (17.4, -55.), (17.4, -44.)]
    for p, z0, z1 in ((low, 0, 15.6), (high, 15.6, 29.)):
        for a, b in zip(p, p[1:]):
            f, l = wall(a, b); side(B, f, l, z0, z1, True)
        B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', SILVER); snow(B, p, z1 + .1)
    snow(B, low, 8.4, .4); snow(B, high, 22.6, .35)
    for s in (-1, 1):
        c = (s * 12.3, -51.4); q = [(c[0] - 4.4, c[1] - 4.4), (c[0] + 4.4, c[1] - 4.4), (c[0] + 4.4, c[1] + 4.4), (c[0] - 4.4, c[1] + 4.4)]      # the two great towers
        for i in range(4):
            f, l = wall(q[i], q[(i + 1) % 4]); side(B, f, l, 15.6, 34.6, True); [kokoshnik(B, f.move(x, 34.7, .3), 2.8, 1.9, 1.2, 'brick', SILVER, .15) for x in (-2.9, 0, 2.9)]
        snow(B, q, 29.1); snow(B, q, 34.8, .7); B.face(Frame((0, 0, 34.9), (1, 0, 0), (0, 1, 0)), q, (), 0, 'seam', SILVER); [spike(B, (c[0] + a * 3.7, c[1] + b * 3.7), .55, 35.6, 38.4, 6) for a in (-1, 1) for b in (-1, 1)]
        tier(B, c, 3.35, 34.8, 40.8); tier(B, c, 2.5, 40.8, 45.8); spike(B, c, 2.05, 46.4, 55.2, 8, 3.6)
        c = (s * 21.6, -51.6); tier(B, c, 4.3, 15.6, 24.4, 8); spike(B, c, 3.7, 25., 31.4, 8, 2.8)      # the corners
        c = (s * 6.7, -56.6); B.lathe(c, [(1.5, 13.), (1.5, 17.4), (1.8, 17.7), (1.8, 18.2)], B.round(20, 8), 'brick', BRICK); spike(B, c, 1.5, 18.2, 23.6)      # little turrets on the wall
        c = (s * 17.4, -59.); q = [(c[0] - 2.5, c[1] - 2.2), (c[0] + 2.5, c[1] - 2.2), (c[0] + 2.5, c[1] + 2.2), (c[0] - 2.5, c[1] + 2.2)]
        for i in (0, 1, 3):
            f, l = wall(q[i], q[(i + 1) % 4]); side(B, f, l, 0, 9.4, True)
        snow(B, q, 9.6); B.moulding(q, [(.4, 9.6), (-.6, 10.8), (-2.1, 13.8)], 'scales', SILVER); B.globe((*c, 13.9), .22, 8, 'gold', GOLD)
    p = [(-8.4, -54.), (8.4, -54.), (8.4, -40.), (-8.4, -40.)]; B.moulding(p, [(.4, 29.), (0, 29.4), (-3.6, 38.2), (-3.5, 38.5)], 'seam', SILVER); t = grow(p, -3.55); B.face(Frame((0, 0, 38.45), (1, 0, 0), (0, 1, 0)), t, (), 0, 'seam', SILVER)
    if B.fine(.3):
        for i in range(4):
            f, l = wall(t[i], t[(i + 1) % 4], 38.5); B.box(f, -l / 2, l / 2, .75, .82, -.04, 0, 'iron', srgb('#6a6d70'), True); [B.beam(f(x, 0), f(x, 1.1), .05, .05, 'iron', srgb('#6a6d70')) for x in np.arange(-l / 2, l / 2, .5)]
    f = Frame((0, -55.2, 29.), (1, 0, 0), (0, 0, 1)); g = [(-4.9, 0), (4.9, 0), (4.9, 1.8), (3.9, 1.8), (3.6, 3.6), (2.5, 3.8), (2.1, 5.2), (1., 5.6), (0, 7.), (-1., 5.6), (-2.1, 5.2), (-2.5, 3.8), (-3.6, 3.6), (-3.9, 1.8), (-4.9, 1.8)]; B.slab(f, g, -1.2, .25, 'brick', BRICK); B.face(Frame(f(0, 0, -1.2), (-1, 0, 0), (0, 0, 1)), [(-x, y) for x, y in g][::-1], (), 0, 'brick', BRICK)      # the stepped gable
    for x in (-2.4, 0, 2.4):
        o = arch(1.2, 1.7 if x else 2.6, x, .9, B.round(12, 4)); B.face(f, o, (), .28, 'glass', srgb('#2a3138')); B.hood(f, arch(1.9, 1.7 if x else 2.6, x, .9, B.round(12, 4))[2:], o[2:], .2, .45, 'brick', TRIM)
    for x in (-3.4, 3.4):      # shells over the middle
        kokoshnik(B, Frame((x, -60.7, 15.7), (1, 0, 0), (0, 0, 1)), 5.2, 3., 1.4, 'brick', SILVER, .1)


def build(B):
    p = pairs(BASE); area = sum(p[k - 1][0] * p[k][1] - p[k - 1][1] * p[k][0] for k in range(len(p))); p = p if area > 0 else p[::-1]; k = [i for i in range(len(p)) if p[i][1] > -44.2 and p[i - 1][1] <= -44.2][0]; around = [q for q in p[k:] + p[:k] if q[1] > -44.2]
    parts = [(a, b, r, pairs(o)) for a, b, r, o in PARTS]; parts = [q for q in parts if np.mean(q[3], 0)[1] > -44.5] + [(0, 16.6, 0, [tuple(q) for q in grow([(-25.7, -44.2), (25.8, -44.2)] + around, -.2)])]; front(B)
    for i, (z0, h, r, p) in enumerate(parts):      # a part that hangs in the map goes down to what stands under it
        c = np.mean(p, 0); under = [b2 - r2 for j, (a2, b2, r2, p2) in enumerate(parts) if j != i and a2 < z0 - .1 and within(c, p2)]; parts[i] = (min(z0, max(under)) if under else z0, h, r, p)
    for i, (z0, h, r, p) in enumerate(parts):
        z1 = max(h - r, z0 + .3)
        B.prism([tuple(q) for q in grow(p, -.6)], z0, z1 - .06, 'brick', BRICK)      # behind the windows, so that no gap between parts shows the inside
        for a, b in zip(p, p[1:] + p[:1]):
            f, l = wall(a, b)
            if l < .3:
                continue
            q = f(0, 0, .5)[:2]; low = max([z0] + [b2 - r2 for j, (a2, b2, r2, p2) in enumerate(parts) if j != i and a2 <= z0 + .5 and within(q, p2)])
            if low < z1 - .4:
                side(B, f, l, low, z1, l > 3)
        if r > 1.4:
            B.moulding(p, [(-.7, z1 - .02), (.34, z1 - .02)], 'brick', TRIM)      # the underside of the eaves
            c = roof(B, p, z1, h, 'scales' if len(p) > 4 else 'seam'); high = 5.5 if h > 40 else 3.2
            if len(p) > 4 and h > 24:
                finial(B, tuple(c), h, high)
            elif len(p) == 4 and h - r < 27 and r > 5 and B.fine(.3):      # cresting along the ridge
                q = np.asarray(p); lo, hi = q.min(0), q.max(0); k = int(hi[1] - lo[1] > hi[0] - lo[0]); w = (hi - lo).min() / 2
                for t in np.arange(lo[k] + w, hi[k] - w, .5):
                    at = [c[0], c[1]]; at[k] = t; B.beam((*at, h), (*at, h + .9), .07, .07, 'iron', srgb('#4a4b4d'))
        else:
            B.face(Frame((0, 0, h), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', SILVER); B.moulding(p, [(0, z1 - .3), (.25, z1 - .2), (.3, h + .1), (0, h + .12)], 'brick', TRIM) if len(p) < 9 else None
