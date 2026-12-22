"""The Transfiguration cathedral in Tver, built anew in 2015-2024 in the shapes of the end of the 17th century. Plan from the map; five domes, five apses, two tiers of windows, 22 round
kokoshniks, the porch in the west from descriptions. Heights and the gold of the domes are not in open data: by eye, after its likes. x to the east, y to the north."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall
from russian import cross, onion

WHITE, STONE, ROOF, GOLD = srgb('#e6e2d8'), srgb('#cfcabd'), srgb('#5f6f69'), srgb('#e0b04a')
X0, X1, Y, H = -14.4, 10.6, 12.85, 17.6


def drum(B, x, y, r, z0, high, R):
    n = B.round(40, 10); at = (x, y); z1 = z0 + high; B.lathe(at, [(r + .3, z0 - 1.2), (r + .3, z0), (r, z0 + .3), (r, z1 - .5), (r + .2, z1 - .4), (r + .25, z1 - .1), (r + .55, z1), (r + .55, z1 + .25), (r * .9, z1 + .4)], n, 'plaster', WHITE); k = 8
    for i in range(k):
        t = 2 * math.pi * (i + .5) / k; f = Frame((x + r * math.cos(t), y + r * math.sin(t), z0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); o = arch(r * .24, high * .5, 0, high * .16, B.round(10, 4)); B.face(f, o, (), .035, 'glass', PANE)
        if B.fine(.2):
            q = arch(r * .24 + .36, high * .5, 0, high * .16 - .18, B.round(10, 4)); B.slab(f, q, -.1, .14, 'plaster', STONE, [arch(r * .24, high * .5, 0, high * .16, B.round(10, 4))])
            for y_ in np.arange(high * .25, high * .7, .5):
                B.box(f, -r * .12, r * .12, y_, y_ + .04, 0, .07, 'iron', srgb('#33322f'))
        t += math.pi / k; g = Frame((x + r * math.cos(t), y + r * math.sin(t), z0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); B.box(g, -.13, .13, .3, high * .78, -.1, .2, 'plaster', STONE)
        if B.fine(.25):      # the belt of small arches on little columns
            m = 5
            for j in range(m):
                a = 2 * math.pi * (i + (j + .5) / m) / k; h = Frame((x + r * math.cos(a), y + r * math.sin(a), z0), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); w = math.pi * r / k / m * .92; B.hood(h, arc(w, 0, math.pi, 6, 0, high * .8), arc(w * .62, 0, math.pi, 6, 0, high * .8), 0, .12, 'plaster', STONE); B.box(h, w * .8, w * 1.15, high * .72, high * .8, 0, .12, 'plaster', STONE)
    rr, zz, _ = onion(R, None, B.round(44, 9)); z = z1 + .35; B.lathe(at, [(rr[0] * .98, z - .1)] + [(a, z + b) for a, b in zip(rr, zz)], B.round(48, 10), 'gold', GOLD)
    if B.fine(.12):      # seams of the sheets
        for i in range(24):
            t = 2 * math.pi * i / 24; B.tube([(x + a * math.cos(t), y + a * math.sin(t), z + b) for a, b in zip(rr[::3], zz[::3])], .025, 4, 'gold', GOLD)
    cross(B, x, y, z + zz[-1] + .25, R * 1.25, math.pi / 2)


def side(B, a, b, bays, door=False):
    f, l = wall(a, b); s = l / bays; holes = []
    for k in range(bays):
        x = -l / 2 + (k + .5) * s
        if door and k == bays // 2:
            o = arch(2.4, 3.2, x, 0, B.round(14, 5)); B.sides(f, o, -.6, 0, 'plaster', WHITE, True); B.face(f, o, (), -.6, 'wood', srgb('#4b3220')); B.hood(f, arc(1.75, 0, math.pi, B.round(14, 5), x, 3.2), arc(1.2, 0, math.pi, B.round(14, 5), x, 3.2), 0, .3, 'ashlar', STONE); [B.box(f, x + u - .27, x + u + .27, 0, 3.2, 0, .3, 'ashlar', STONE) for u in (-1.48, 1.48)]; holes.append(o)
        else:
            holes.append(opening(B, f, x, 3.4, 1.25, 3.4, WHITE, True, .5, .3, (2, 5), head=.5))
        holes.append(opening(B, f, x, 10.1, 1.15, 3.2, WHITE, True, .5, .28, (2, 5), head=.4))
    B.face(f, rect(l, H), holes, 0, 'plaster', WHITE); B.box(f, -l / 2 - .2, l / 2 + .2, 0, 1.2, 0, .22, 'ashlar', STONE); B.box(f, -l / 2 - .1, l / 2 + .1, 8.4, 8.75, 0, .22, 'plaster', STONE)
    for k in range(bays + 1):
        x = min(max(-l / 2 + k * s, -l / 2 + .45), l / 2 - .45); B.box(f, x - .45, x + .45, 1.2, H - 2.6, 0, .28, 'plaster', WHITE); B.box(f, x - .55, x + .55, H - 3., H - 2.6, 0, .38, 'plaster', STONE)
    B.box(f, -l / 2 - .3, l / 2 + .3, H - 2.6, H - 2.1, 0, .42, 'plaster', STONE); m = 6 if l > 25.5 else 5; w = l / m
    for k in range(m):      # kokoshniks under the eaves
        x = -l / 2 + (k + .5) * w; n = B.round(20, 6); r = w * .47
        if B.fine(.5):
            B.hood(f, arc(r, 0, math.pi, n, x, H - 2.05, 1.95), arc(r - .32, 0, math.pi, n, x, H - 2.05, 1.63), 0, .3, 'plaster', STONE)
        if B.fine(.2):
            B.hood(f, arc(r - .55, 0, math.pi, n, x, H - 2.05, 1.4), arc(r - .75, 0, math.pi, n, x, H - 2.05, 1.2), 0, .14, 'plaster', STONE)


def build(B):
    p = [(X0, -Y), (X1, -Y), (X1, Y), (X0, Y)]; side(B, p[0], p[1], 4, True); side(B, p[1], p[2], 4); side(B, p[2], p[3], 4, True); side(B, p[3], p[0], 4)
    B.moulding(p, [(0, H - .1), (.35, H), (.9, H + .15), (.9, H + .4), (.2, H + .7), (-4.5, H + 2.4), (-9.6, H + 4.)], 'seam', ROOF); B.face(Frame((0, 0, H + 4.), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in grow(p, -9.6)], (), 0, 'seam', ROOF)
    for y, r, h in ((0, 3.3, 11.4), (-5.6, 2.5, 10.6), (5.6, 2.5, 10.6), (-10., 2.1, 9.8), (10., 2.1, 9.8)):      # apses
        n = B.round(24, 8); q = arc(r, -math.pi / 2, math.pi / 2, n, X1, y); u = [(X1 - .3, y - r)] + q + [(X1 - .3, y + r)]; B.prism(u, 0, h, 'plaster', WHITE, False); B.prism(grow(u, .2), 0, 1.2, 'ashlar', STONE); B.moulding(u, [(0, h - .5), (.3, h - .3), (.5, h), (.5, h + .15)], 'seam', ROOF); B.lathe((X1, y), [(r + .5, h + .15), (r * .6, h + .9), (.05, h + 1.6)], B.round(48, 16), 'seam', ROOF)
        for t in (-.7, 0, .7) if r > 3 else (0,):
            f = Frame((X1 + r * math.cos(t), y + r * math.sin(t), 0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); o = arch(.95, 2.8, 0, 4.2, B.round(10, 4)); B.face(f, o, (), .06, 'glass', PANE)
            if B.fine(.3):
                B.slab(f, arch(1.5, 2.8, 0, 3.95, B.round(10, 4)), -.2, .2, 'plaster', STONE, [o])
    cx = (X0 + X1) / 2 + .8; drum(B, cx, 0, 3.3, H + 3.6, 7.2, 4.1)
    for sx in (-1, 1):
        for sy in (-1, 1):
            drum(B, cx + sx * 6.7, sy * 7.2, 2.15, H + 2., 5.8, 2.75)
    w = [(X0 - 6.4, -6.7), (X0, -6.7), (X0, 5.5), (X0 - 6.4, 5.5)]      # the porch
    for a, b, n in ((w[3], w[0], 3), (w[0], w[1], 1), (w[2], w[3], 1)):
        f, l = wall(a, b); s = l / n; holes = []
        for k in range(n):
            x = -l / 2 + (k + .5) * s
            if n == 3 and k == 1:
                o = arch(2.2, 2.9, x, .3, B.round(12, 5)); B.sides(f, o, -.5, 0, 'plaster', WHITE, True); B.face(f, o, (), -.5, 'wood', srgb('#4b3220')); holes.append(o)
            else:
                holes.append(opening(B, f, x, 1.8, 1.3, 2.4, WHITE, True, .4, .25, (2, 4)))
        B.face(f, rect(l, 6.2), holes, 0, 'plaster', WHITE); B.box(f, -l / 2 - .1, l / 2 + .1, 0, .8, 0, .15, 'ashlar', STONE)
        for k in range(n + 1):
            x = min(max(-l / 2 + k * s, -l / 2 + .35), l / 2 - .35); B.box(f, x - .35, x + .35, .8, 5.6, 0, .2, 'plaster', STONE)
        if n == 3:
            B.slab(f, [(-3., 6.3), (3., 6.3), (0, 8.2)], -1., .35, 'plaster', WHITE); [B.box(f, x - 2.2 + .2 * i, x + 2.2 - .2 * i, 0, .16 * (i + 1), 0, 1.6 - .35 * i, 'ashlar', STONE) for i in range(3) for x in (0,)]
    B.moulding(w, [(0, 5.6), (.3, 5.8), (.45, 6.2), (.45, 6.35), (-2.9, 7.7)], 'seam', ROOF); B.face(Frame((0, 0, 7.7), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in grow(w, -2.9)], (), 0, 'seam', ROOF)
