"""The Westerkerk in Amsterdam, 1631, its tower of 87 m under the crown of Maximilian. x from the tower eastwards. Plan and heights from the map, the orders after photographs."""
import math

import numpy as np

from facade import *
from gothic import pitched, shaft
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

BRICK, STONE, LEAD, SLATE, BLUE, GOLD, WOOD = srgb('#8a4a38'), srgb('#d3c8ae'), srgb('#8d949a'), srgb('#4b525b'), srgb('#1f4f9e'), srgb('#e0b04a'), srgb('#ded7c5')
T = (-30.6, -.3)


def cornice(B, p, z, out=.6, h=.9, color=STONE, stuff='plaster'):
    B.moulding(p, [(0, z), (out * .3, z + h * .2), (out * .35, z + h * .5), (out, z + h * .7), (out, z + h), (0, z + h)], stuff, color)


def field(B, f, l, z0, z1, w, y, h, stuff='brick', color=BRICK, trim=.22):
    o = opening(B, f, 0, y, w, h, STONE, True, .5, trim, (4, 7), bars=srgb('#cfcabd')); B.face(f, rect(l, z1 - z0, 0, z0), [o], 0, stuff, color)
    if B.fine(.3):
        for x in (-l / 2 + .4, l / 2 - .4):
            B.box(f, x - .4, x + .4, z0, z1, 0, .3, stuff, color); B.box(f, x - .5, x + .5, z1 - .5, z1, 0, .42, 'plaster', STONE); B.box(f, x - .5, x + .5, z0, z0 + .5, 0, .42, 'plaster', STONE)
        B.box(f, -.3, .3, y + h, y + h + .55, 0, .3, 'plaster', STONE)


def church(B):
    L, W, A = 25., 7., 14.9; low, high = 15., 26.
    for s in (-1, 1):
        xs = [-L, -17.6, -7.5, -1., 6.3, 16.4, L]
        for a, b in zip(xs, xs[1:]):
            arm = (a, b) in ((-17.6, -7.5), (6.3, 16.4)); d = A + .02; f, l = wall((a, -d), (b, -d)) if s < 0 else wall((b, d), (a, d))
            if arm:      # a gable of the transept: scrolls and a pediment
                field(B, f, l, 0, high, 4.6, 4.2, 15.5); g = [(-l / 2, high), (l / 2, high), (l / 2 - .6, high + 2.2), (l / 2 - 2.2, high + 3.6), (l / 2 - 2.6, high + 6.2), (-l / 2 + 2.6, high + 6.2), (-l / 2 + 2.2, high + 3.6), (-l / 2 + .6, high + 2.2)]; B.slab(f, g, -.6, 0, 'brick', BRICK); B.face(Frame(f(0, 0, -.6), -f.x, f.y), [(-x, y) for x, y in g], (), 0, 'brick', BRICK); B.box(f, -l / 2 - .3, l / 2 + .3, high - .8, high, 0, .55, 'plaster', STONE); u = [(-l / 2 + 2.1, high + 6.2), (l / 2 - 2.1, high + 6.2), (0, high + 8.)]; B.slab(f, u, -.7, .3, 'plaster', STONE); B.face(Frame(f(0, 0, -.7), -f.x, f.y), u, (), 0, 'plaster', STONE); B.slab(f, arc(1.2, 0, 2 * math.pi, B.round(20, 6), 0, high + 3.)[:-1], 0, .12, 'plaster', STONE, [arc(.9, 0, 2 * math.pi, B.round(20, 6), 0, high + 3.)[:-1]]); B.face(f, arc(.9, 0, 2 * math.pi, 12, 0, high + 3.)[:-1], (), .03, 'glass', PANE)
                if B.fine(.3):
                    for x, z in ((-l / 2 + .4, high), (l / 2 - .4, high), (-l / 2 + 2.5, high + 6.2), (l / 2 - 2.5, high + 6.2)):
                        q = f(x, 0, -.3); B.lathe(q[:2], [(.35, z), (.35, z + .5), (.15, z + .7), (.34, z + 1.2), (.1, z + 1.7), (0, z + 2.2)], B.round(12, 5), 'plaster', STONE)
                pitched(B, ((a + b) / 2, s * (A - .5)), ((a + b) / 2, 0), l / 2 - .3, high - .4, 33., SLATE, 'scales', False)
                for x in (a, b):
                    q, r = (x, s * W), (x, s * A); k = 1 if x == b else -1; h, m = wall(q, r) if s * k > 0 else wall(r, q); B.face(h, rect(m, high), (), 0, 'brick', BRICK)
            else:
                n = max(1, round(l / 7.2)); [field(B, f.move(-l / 2 + (k + .5) * l / n), l / n, 0, low, 3.4, 4., 8.6) for k in range(n)]; B.box(f, -l / 2, l / 2, low - .7, low, 0, .5, 'plaster', STONE)
                y0, y1 = (A, W) if s > 0 else (-A, -W); p = [(a, y0, low), (b, y0, low), (b, y1, low + 3.2), (a, y1, low + 3.2)]; B.quad(*(p if s < 0 else [p[1], p[0], p[3], p[2]]), 'scales', SLATE); e = [B.face(Frame((x, 0, 0), (0, d, 0), (0, 0, 1)), [(d * y0, low - .1), (d * y1, low - .1), (d * y1, low + 3.2)], (), 0, 'brick', BRICK) for x, d in ((a, -1), (b, 1))]; g, l = wall((a, -W), (b, -W)) if s < 0 else wall((b, W), (a, W)); n = max(1, round(l / 7.2)); [field(B, g.move(-l / 2 + (k + .5) * l / n), l / n, low + 3, high, 2.8, low + 4.2, 5.8) for k in range(n)]; B.box(g, -l / 2, l / 2, high - .7, high, 0, .5, 'plaster', STONE)
    for x, s in ((-L, -1), (L, 1)):
        f, l = wall((x, -A), (x, A)) if s > 0 else wall((x, A), (x, -A))
        for c, w, h in ((0, 2 * W, high), (-(A + W) / 2, A - W, low), ((A + W) / 2, A - W, low)):
            field(B, f.move(c), w, 0, h, 4.4 if c == 0 else 3.2, 4.2, 15 if c == 0 else 8.4)
        B.slab(f, [(-W, high), (W, high), (0, 34)], -.6, 0, 'brick', BRICK); B.box(f, -W - .3, W + .3, high - .7, high, 0, .5, 'plaster', STONE)
    pitched(B, (-L, 0), (L, 0), W + .3, high - .2, 34., SLATE, 'scales', False); B.beam((-L, 0, 34.05), (L, 0, 34.05), .4, .3, 'lead', LEAD)


def order(B, p, z0, z1, r, pairs=2, color=STONE):
    """Columns at the corners of a square storey."""
    for i in range(len(p)):
        f, l = wall(p[i], p[(i + 1) % len(p)])
        for s in (-1, 1):
            for k in range(pairs):
                shaft(B, f, s * (l / 2 - r * 1.8 - k * r * 3.6), z0, z1, r, r * 1.2, color)


def tower(B):
    q = lambda w: [(T[0] + x * w / 2, T[1] + y * w / 2) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; p = q(11.1)
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); holes = []
        for z, h in ((3.2 if i != 3 else 0, 5.6), (13.5, 4.6), (22., 4.6), (30., 6.)):
            holes.append(opening(B, f, 0, z, 2.2 if z else 2.6, h, STONE, True, .6, .22, (2, 4), bars=srgb('#6a5a44')))
        B.face(f, rect(l, 40), holes, 0, 'brick', BRICK)
        if B.fine(.3):
            for s in (-1, 1):      # corner stones
                for k in range(44):
                    w = .9 if k % 2 else .6; x = s * (l / 2 - w / 2); B.box(f, x - w / 2, x + w / 2, .2 + k * .9, .92 + k * .9, 0, .08, 'ashlar', STONE)
        for z in (11., 19.8, 28.4):
            B.box(f, -l / 2 - .1, l / 2 + .1, z, z + .45, 0, .3, 'plaster', STONE)
        if B.fine(.12):      # iron anchors
            for z in (12.5, 21, 29.5, 37.5):
                for x in (-3.3, 3.3):
                    B.box(f, x - .05, x + .05, z - .6, z + .6, 0, .07, 'iron', srgb('#22211f'))
    cornice(B, p, 39.2, .9, 1.2); B.prism(p, 40, 40.4, 'plaster', STONE)
    for i in range(4):      # balustrade
        f, l = wall(p[i], p[(i + 1) % 4])
        if B.fine(.3):
            for x in np.arange(-l / 2 + .4, l / 2, .45):
                g = f(x, 0, -.1); B.lathe(g[:2], [(.09, 40.4), (.14, 40.75), (.06, 41.2), (.1, 41.4)], 6, 'plaster', STONE)
        B.box(f, -l / 2, l / 2, 41.4, 41.65, -.35, .2, 'plaster', STONE, True)
        for s in (-1, 1):
            g = f(s * (l / 2 - .5), 0, -.4); B.lathe(g[:2], [(.5, 40.4), (.5, 41.9), (.25, 42.2), (.45, 42.9), (.12, 43.6), (0, 44.2)], B.round(12, 5), 'plaster', STONE)
    a = q(8.4)
    for i in range(4):      # sandstone storey with columns in pairs
        f, l = wall(a[i], a[(i + 1) % 4]); o = opening(B, f, 0, 42.6, 2.4, 6.6, STONE, True, .6, .2, (1, 9), bars=srgb('#6f6a5e')); B.face(f, rect(l, 12, 0, 40), [o], 0, 'ashlar', STONE)
    order(B, a, 40.4, 50.2, .36); cornice(B, grow(a, .5), 50.2, .7, 1.8); B.prism(grow(a, .5), 50.2, 52, 'plaster', STONE)
    b = q(7.); dial = 51.8
    for i in range(4):      # a storey of wood under lead: the clock, the chimes
        f, l = wall(b[i], b[(i + 1) % 4]); B.face(f, rect(l, 12, 0, 52), [arch(2.6, 3.2, 0, 57.6, B.round(14, 5))], 0, 'plaster', WOOD); o = arch(2.6, 3.2, 0, 57.6, B.round(14, 5)); B.sides(f, o, -.6, 0, 'plaster', WOOD, True); B.face(f, o, (), -.6, 'wood', srgb('#574836')); r = 1.75; n = B.round(36, 10); g = f.move(0, 0, .5); B.slab(g, arc(r, 0, 2 * math.pi, n, 0, 54.6)[:-1], -.5, .1, 'paint', srgb('#17305c')); B.hood(g, arc(r + .15, 0, 2 * math.pi, n, 0, 54.6), arc(r - .06, 0, 2 * math.pi, n, 0, 54.6), 0, .2, 'gold', GOLD)
        if B.fine(.2):
            for k in range(12):
                t = k * math.pi / 6; B.beam(g(1.2 * math.cos(t), 54.6 + 1.2 * math.sin(t), .13), g(1.58 * math.cos(t), 54.6 + 1.58 * math.sin(t), .13), .1, .04, 'gold', GOLD, up=f.z)
            for t, m in ((2.4, 1.05), (.5, 1.5)):
                B.beam(g(0, 54.6, .18), g(m * math.cos(t), 54.6 + m * math.sin(t), .18), .1, .04, 'gold', GOLD, up=f.z)
    order(B, b, 52, 61.8, .3, 1, WOOD); cornice(B, grow(b, .5), 61.8, .7, 1.7, WOOD); B.prism(grow(b, .5), 61.8, 63.5, 'plaster', WOOD); B.moulding(grow(b, .4), [(0, 63.5), (-.8, 64.4), (-1.3, 64.8)], 'lead', LEAD); B.prism(grow(b, -.4), 64, 64.8, 'lead', LEAD)
    c = q(5.)
    for i in range(4):
        f, l = wall(c[i], c[(i + 1) % 4]); o = arch(1.9, 3.8, 0, 65.8, B.round(14, 5)); B.slab(f, rect(l, 8., 0, 64.8), -.5, 0, 'plaster', WOOD, [o]); B.face(Frame(f(0, 0, -.5), -f.x, f.y), rect(l, 8., 0, 64.8), [o], 0, 'plaster', WOOD); shaft(B, f, l / 2 - .3, 65, 71.6, .24, .3, WOOD); shaft(B, f, -l / 2 + .3, 65, 71.6, .24, .3, WOOD)
    B.lathe(T, [(.9, 66.6), (.8, 67.), (.55, 68.), (.4, 68.8), (0, 69.)], B.round(14, 5), 'copper', srgb('#6a5a3a')); cornice(B, grow(c, .35), 71.6, .6, 1.3, WOOD); B.prism(grow(c, .35), 71.6, 72.9, 'plaster', WOOD); B.moulding(grow(c, .3), [(0, 72.9), (-.6, 74.), (-1.3, 75.2), (-1.7, 76.4)], 'lead', LEAD)
    B.lathe(T, [(1.4, 76.2), (1.4, 77.2), (1.9, 77.5)], B.round(16, 6), 'plaster', WOOD)      # the crown
    B.lathe(T, [(1.75, 77.5), (2.05, 77.6), (2.05, 78.3), (1.8, 78.4)], B.round(28, 8), 'gold', GOLD); B.lathe(T, [(1.75, 78.4), (2.15, 79.3), (2.2, 80.2), (1.9, 81.1), (1.2, 81.9), (.3, 82.3)], B.round(28, 8), 'paint', BLUE)
    for k in range(8):
        t = k * math.pi / 4; u = (math.cos(t), math.sin(t)); B.tube([(T[0] + r * u[0], T[1] + r * u[1], z) for r, z in ((1.9, 78.4), (2.26, 79.3), (2.3, 80.2), (2., 81.1), (1.3, 82.), (.2, 82.5))], .1, B.round(8, 4), 'gold', GOLD); B.globe((T[0] + 2.05 * u[0], T[1] + 2.05 * u[1], 78.75), .2, B.round(10, 5), 'gold', GOLD) if B.fine(.3) else None
    B.globe((*T, 82.95), .55, B.round(18, 6), 'gold', GOLD); B.lathe(T, [(.08, 83.4), (.06, 87.)], 6, 'iron', srgb('#2a2a2a')); B.beam((T[0], T[1] - .5, 84.3), (T[0], T[1] + .5, 84.3), .1, .1, 'gold', GOLD); v = Frame((*T, 85.4), (0, 1, 0), (0, 0, 1)); h = [(-.9, 0), (.5, .1), (.9, .5), (.5, .6), (0, .45), (-.6, .9)]; B.slab(v, h, -.03, .03, 'gold', GOLD); B.face(Frame(v(0, 0, -.03), -v.x, v.y), [(-x, y) for x, y in h], (), 0, 'gold', GOLD)


def build(B):
    church(B); tower(B)
