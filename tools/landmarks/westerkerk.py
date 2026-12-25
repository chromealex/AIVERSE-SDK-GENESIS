"""The Westerkerk in Amsterdam, 1631, its tower of 87 m under the crown of Maximilian. x from the tower eastwards. Plan and heights from the map, the orders after photographs."""
import math

import numpy as np

from facade import *
from gothic import pitched, shaft
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

BRICK, STONE, LEAD, SLATE, BLUE, GOLD = srgb('#614437'), srgb('#b9b2a1'), srgb('#878d91'), srgb('#4d535a'), srgb('#2f6fb4'), srgb('#d9a93f')
OLD, BLACK, PALE, RED, TILE = srgb('#6b6354'), srgb('#46484a'), srgb('#8f9598'), srgb('#a4402f'), srgb('#4a4340')      # sandstone of the tower gone dark, lead of the cornices, pillars painted grey
T = (-30.6, -.3)


def cornice(B, p, z, out=.6, h=.9, color=STONE, stuff='plaster'):
    B.moulding(p, [(0, z), (out * .3, z + h * .2), (out * .35, z + h * .5), (out, z + h * .7), (out, z + h), (0, z + h)], stuff, color)


def light(B, f, x, y, w, h, lights=3, stones=True, deep=.45):
    """A round-headed window as the church has them: long and short white stones round it, white bars, tracery in the head. Returns the hole."""
    r = w / 2; n = B.round(18, 6); o = arch(w, h - r, x, y, n); B.sides(f, o, -deep, 0, 'plaster', STONE, True); B.face(f, o, (), -deep, 'glass', PANE, at=(3., 3.)); top = y + h - r
    if B.fine(.2):
        a, b = arc(r + .42, 0, math.pi, n, x, top), arc(r, 0, math.pi, n, x, top); B.hood(f, a, b, 0, .12, 'plaster', STONE)
        k = 0; z = y
        while stones and z < top - .1:
            t = .62 if k % 2 else .34; e = min(z + .62, top)
            for s in (-1, 1):
                u = sorted((x + s * r, x + s * (r + t))); B.box(f, *u, z, e, 0, .12, 'plaster', STONE)
            z += .62; k += 1
        B.box(f, x - r - .5, x + r + .5, y - .3, y, 0, .3, 'plaster', STONE)
        for i in range(1, lights):
            u = x - r + w * i / lights; B.box(f, u - .08, u + .08, y, top + (.2 if lights == 2 else 0), -deep, -deep + .2, 'paint', STONE)
        q = w / lights / 2
        for i in range(lights):
            u = x - r + w * (i + .5) / lights; B.hood(f, arc(q, 0, math.pi, 8, u, top - .1), arc(q - .13, 0, math.pi, 8, u, top - .1), -deep, -deep + .2, 'paint', STONE)
        if lights > 2:
            B.hood(f, arc(r * .42, 0, 2 * math.pi, 16, x, top + r * .52), arc(r * .42 - .13, 0, 2 * math.pi, 16, x, top + r * .52), -deep, -deep + .2, 'paint', STONE)
    if B.fine(.1):
        for u in np.arange(x - r + .42, x + r - .1, .42):
            e = top + math.sqrt(max(r * r - (u - x) ** 2, 0)); B.box(f, u - .022, u + .022, y, e, -deep, -deep + .06, 'paint', STONE)
        for z in np.arange(y + .55, y + h - .2, .55):
            e = r if z < top else math.sqrt(max(r * r - (z - top) ** 2, 0)); B.box(f, x - e, x + e, z - .022, z + .022, -deep, -deep + .06, 'paint', STONE)
    return o


def field(B, f, l, z0, z1, w, y, h, lights=3):
    o = light(B, f, 0, y, w, h, lights); B.face(f, rect(l, z1 - z0, 0, z0), [o], 0, 'brick', BRICK)


def pier(B, f, x, z0, z1, wide=1.5):
    """A white pilaster on a tall foot with its own piece of cornice and a stone vase over it."""
    B.box(f, x - wide / 2 - .15, x + wide / 2 + .15, z0, z0 + 1.6, 0, .75, 'plaster', STONE)
    if B.fine(.5):
        for s in (-1, 1):
            shaft(B, f, x + s * wide * .24, z0 + 1.6, z1 - 1.5, .3, .42, STONE)
    B.box(f, x - wide / 2, x + wide / 2, z0 + 1.6, z1 - 1.5, 0, .28, 'plaster', STONE)
    for a, h0, h1 in ((.62, 1.5, 1.1), (.72, 1.1, .5), (.95, .5, 0)):
        B.box(f, x - wide / 2 - a * .25, x + wide / 2 + a * .25, z1 - h0, z1 - h1, 0, a, 'plaster', STONE)
    if B.fine(.3):
        q = f(x, 0, .4); B.lathe(q[:2], [(.42, z1), (.42, z1 + .5), (.2, z1 + .7), (.46, z1 + 1.2), (.5, z1 + 1.5), (.2, z1 + 1.9), (.26, z1 + 2.1), (0, z1 + 2.7)], B.round(12, 5), 'plaster', STONE)


def gable(B, f, l, z, top):
    """The end of a transept: a steep brick point in white courses, steps of scrolls, a pediment on top."""
    h = top - z; w = l / 2 - .9; u = [(-w, z), (w, z), (1.25, top - 1.6), (-1.25, top - 1.6)]; o = arch(1.1, 1.7, 0, z + h * .36, 8); B.slab(f, u, -.6, 0, 'brick', BRICK, [o]); B.face(f, o, (), -.4, 'wood', srgb('#4a463f')); B.face(Frame(f(0, 0, -.6), -f.x, f.y), [(-x, y) for x, y in u][::-1], (), 0, 'brick', BRICK)
    at = lambda t: w + (1.25 - w) * t
    for s in (-1, 1):
        a, b = f(s * w, z, .1), f(s * 1.25, top - 1.6, .1); B.beam(a, b, .85, .42, 'plaster', STONE)
        if B.fine(.3):
            for t in (.0, .34, .66):
                x = s * (at(t) + .15); y = z + (h - 1.6) * t; B.slab(f, [(x - .7, y), (x + .7, y), (x + .7, y + .45), (x + .35, y + 1.1), (x - .35, y + 1.1), (x - .7, y + .45)], -.5, .3, 'plaster', STONE)
    for t in (.3, .58, .8):
        y = z + (h - 1.6) * t; x = at(t) - .2; B.fine(.3) and B.box(f, -x, x, y, y + .32, 0, .1, 'plaster', STONE)
    if B.fine(.3):
        B.hood(f, arc(.85, 0, math.pi, 8, 0, z + h * .36 + 1.15), arc(.55, 0, math.pi, 8, 0, z + h * .36 + 1.15), 0, .14, 'plaster', STONE)
        for s in (-1, 1):
            B.box(f, *sorted((s * .55, s * .85)), z + h * .36, z + h * .36 + 1.15, 0, .14, 'plaster', STONE)
    B.box(f, -1.7, 1.7, top - 1.6, top - 1., -.6, .3, 'plaster', STONE, True); q = [(-1.9, top - 1.), (1.9, top - 1.), (0, top)]; B.slab(f, q, -.7, .4, 'plaster', STONE); B.face(Frame(f(0, 0, -.7), -f.x, f.y), [(1.9, top - 1.), (0, top), (-1.9, top - 1.)][::-1], (), 0, 'plaster', STONE)


def church(B):
    L, W, A = 25., 7., 14.9; low, high = 13., 23.
    for s in (-1, 1):
        xs = [-L, -17.6, -7.5, -1., 6.3, 16.4, L]
        for a, b in zip(xs, xs[1:]):
            arm = (a, b) in ((-17.6, -7.5), (6.3, 16.4)); d = A + .02; f, l = wall((a, -d), (b, -d)) if s < 0 else wall((b, d), (a, d))
            if arm:      # low door bay, the tall window over it, the gable
                o = light(B, f, 0, 12., 4.6, 13.2, 4); p = light(B, f, 0, 2.6, 3.6, 5.4, 3); B.face(f, rect(l, 11.2), [p], 0, 'brick', BRICK); B.face(f, rect(l, 15.4, 0, 11.2), [o], 0, 'brick', BRICK)
                B.slab(f, [(-3.2, 9.4), (3.2, 9.4), (3.2, 9.9), (0, 11.2), (-3.2, 9.9)], 0, .5, 'plaster', STONE)
                B.sides(f, rect(l, 26.6 - high, 0, high), -.6, 0, 'brick', BRICK)
                gable(B, f, l, 26.6, 34.6)
                for x in (-1, 1):
                    pier(B, f, x * (l / 2 - .95), 9.4, 24.4); B.box(f, x * (l / 2 - .95) - .8, x * (l / 2 - .95) + .8, 0, 9.4, 0, .55, 'brick', BRICK); B.box(f, x * (l / 2 - .95) - .95, x * (l / 2 - .95) + .95, 8.8, 9.4, 0, .75, 'plaster', STONE)
                pitched(B, ((a + b) / 2, s * (A - .5)), ((a + b) / 2, 0), l / 2 - .3, high - .4, 33., SLATE, 'scales', False)
                for x in (a, b):
                    q, r = (x, s * W), (x, s * A); k = 1 if x == b else -1; h, m = wall(q, r) if s * k > 0 else wall(r, q); B.face(h, rect(m, high), (), 0, 'brick', BRICK); B.box(h, -m / 2, m / 2, high - .7, high, 0, .5, 'plaster', STONE)
            else:
                n = max(1, round(l / 7.2)); [field(B, f.move(-l / 2 + (k + .5) * l / n), l / n, 0, low, 3.6, 2.6, 8.2) for k in range(n)]; B.box(f, -l / 2, l / 2, low - .8, low, 0, .55, 'plaster', STONE); B.box(f, -l / 2, l / 2, 0, 1.1, 0, .12, 'ashlar', STONE)
                for k in range(n + 1):
                    x = -l / 2 + k * l / n; q = a + x + l / 2 if s < 0 else b - x - l / 2
                    if abs(q + 1) < .1 and a < -1.5:      # two bays meet here: one pier
                        continue
                    x = x if abs(q + 1) < .1 else min(max(x, -l / 2 + .6), l / 2 - .6); B.box(f, x - .6, x + .6, 0, low - .8, 0, .4, 'brick', BRICK); B.box(f, x - .75, x + .75, low - 1.4, low, 0, .8, 'plaster', STONE)
                    if B.fine(.5):      # a scroll stone over each
                        B.slab(f, [(x - .8, low), (x + .8, low), (x + .8, low + .5), (x + .3, low + .7), (x, low + 1.3), (x - .3, low + .7), (x - .8, low + .5)], -.2, .5, 'plaster', STONE)
                y0, y1 = (A, W) if s > 0 else (-A, -W); p = [(a, y0, low), (b, y0, low), (b, y1, low + 3.2), (a, y1, low + 3.2)]; B.quad(*(p if s < 0 else [p[1], p[0], p[3], p[2]]), 'scales', SLATE); [B.face(Frame((x, 0, 0), (0, d, 0), (0, 0, 1)), [(d * y0, low - .1), (d * y1, low - .1), (d * y1, low + 3.2)], (), 0, 'brick', BRICK) for x, d in ((a, -1), (b, 1))]
                g, l = wall((a, -W), (b, -W)) if s < 0 else wall((b, W), (a, W)); [field(B, g.move(-l / 2 + (k + .5) * l / n), l / n, low + 2.6, high, 3.2, low + 3.6, 5.2) for k in range(n)]; B.box(g, -l / 2, l / 2, high - .8, high, 0, .55, 'plaster', STONE)
                if B.fine(.5):      # small dormers in the roof
                    for k in range(n):
                        c = g(-l / 2 + (k + .5) * l / n, 27.2, -2.4); F = Frame(c, g.x, g.y); B.box(F, -.55, .55, 0, 1.2, -1.2, 0, 'paint', STONE); B.face(F, rect(.7, .85, 0, .18), (), .02, 'glass', PANE); B.slab(F, [(-.75, 1.2), (.75, 1.2), (0, 1.9)], -1.4, .15, 'lead', LEAD)
    for x, s in ((-L, -1), (L, 1)):
        f, l = wall((x, -A), (x, A)) if s > 0 else wall((x, A), (x, -A))
        for c, w, h in ((0, 2 * W, high), (-(A + W) / 2, A - W, low), ((A + W) / 2, A - W, low)):
            field(B, f.move(c), w, 0, h, 4.4 if c == 0 else 3.2, 3.4, 15 if c == 0 else 7.6)
        B.slab(f, [(-W, high), (W, high), (0, 34)], -.6, 0, 'brick', BRICK); B.box(f, -W - .3, W + .3, high - .7, high, 0, .5, 'plaster', STONE)
        for u in (-1, 1):
            pier(B, f, u * (W - .4), 9.4, 24., 1.3); B.beam(f(u * (W + .1), high + .1, .1), f(0, 34.2, .1), .8, .4, 'plaster', STONE)
    pitched(B, (-L, 0), (L, 0), W + .3, high - .2, 34., SLATE, 'scales', False); B.beam((-L, 0, 34.05), (L, 0, 34.05), .4, .3, 'lead', LEAD)


def arms(B, f, y, h):
    """The arms of the city under the crown of the emperor: a red shield with a black pale and three white crosses, in a blue cartouche."""
    k = h / 6.; B.slab(f, [(-1.25 * k, y + 1. * k), (-.7 * k, y + .2 * k), (0, y), (.7 * k, y + .2 * k), (1.25 * k, y + 1. * k), (1.05 * k, y + 2.2 * k), (1.3 * k, y + 3.3 * k), (.8 * k, y + 3.9 * k), (-.8 * k, y + 3.9 * k), (-1.3 * k, y + 3.3 * k), (-1.05 * k, y + 2.2 * k)], 0, .22, 'paint', BLUE)
    if not B.fine(.3):
        return
    B.slab(f, [(-.72 * k, y + 1.1 * k), (0, y + .6 * k), (.72 * k, y + 1.1 * k), (.72 * k, y + 3.5 * k), (-.72 * k, y + 3.5 * k)], .22, .36, 'paint', RED); B.box(f, -.25 * k, .25 * k, y + .9 * k, y + 3.5 * k, .36, .42, 'paint', srgb('#1c1b1b'))
    for i in range(3):
        for t in (.785, -.785):
            c, s = .2 * k * math.cos(t), .2 * k * math.sin(t); m = y + (1.35 + i * .75) * k; B.beam(f(-c, m - s, .44), f(c, m + s, .44), .05, .09 * k, 'paint', srgb('#e6e2d8'), up=f.y)
    q = f(0, 0, .3); B.lathe(q[:2], [(.62 * k, y + 3.9 * k), (.72 * k, y + 4.2 * k), (.62 * k, y + 4.35 * k), (.75 * k, y + 4.8 * k), (.55 * k, y + 5.3 * k), (.1, y + 5.6 * k), (.16, y + 5.8 * k), (0, y + 6. * k)], B.round(16, 6), 'gold', GOLD)


def balusters(B, p, z, h=1.25, color=OLD, posts=(-1, -.34, .34, 1)):
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4], z); B.box(f, -l / 2, l / 2, h - .22, h, -.4, .06, 'plaster', color, True); B.box(f, -l / 2, l / 2, 0, .2, -.4, .06, 'plaster', color)
        if B.fine(.2):
            for x in np.arange(-l / 2 + .4, l / 2 - .2, .36):
                g = f(x, 0, -.17); B.lathe(g[:2], [(.09, .2), (.14, .5), (.06, .85), (.1, h - .22)], B.round(8, 5), 'plaster', color, z=z)
        for u in posts[:-1]:
            x = u * (l / 2 - .3); B.box(f, x - .32, x + .32, 0, h + .12, -.55, .15, 'plaster', color, True); g = f(x, 0, -.2)
            B.fine(.4) and B.lathe(g[:2], [(.14, h + .12), (.12, h + .3), (.34, h + .6), (.2, h + .92), (0, h + 1.)], B.round(14, 5), 'plaster', color, z=z)


def twin(B, f, l, z0, z1, y, w, h, color, inside, stuff='plaster', slats=False):
    """A wall with two round-headed openings side by side; bells or slats behind them."""
    a = [arch(w, h - w / 2, s * (w / 2 + .22), y, B.round(12, 5)) for s in (-1, 1)]; B.face(f, rect(l, z1 - z0, 0, z0), a, 0, stuff, color)
    for o, s in zip(a, (-1, 1)):
        B.sides(f, o, -.55, 0, stuff, color, True); slats and B.face(f, o, (), -.55, 'wood', inside); x = s * (w / 2 + .22)
        if B.fine(.3):
            B.hood(f, arc(w / 2 + .18, 0, math.pi, 10, x, y + h - w / 2), arc(w / 2, 0, math.pi, 10, x, y + h - w / 2), 0, .12, stuff, color)
            for u in np.arange(y + .4, y + h - w / 2, .62) if slats else ():
                B.quad(f(x - w / 2, u - .24, -.02), f(x + w / 2, u - .24, -.02), f(x + w / 2, u + .16, -.45), f(x - w / 2, u + .16, -.45), 'wood', srgb('#3c3833'))


def storey(B, w, z0, z1, y, a, h, r, color, bells):
    """An open storey: pillars before the corners, paired arches, bells inside, a dark cornice that breaks forward over the pillars."""
    p = [(T[0] + x * w / 2, T[1] + s * w / 2) for x, s in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); twin(B, f, l, z0, z1, y, a, h, color, BLACK); b = Frame(f(0, 0, -.55), -f.x, f.y); B.face(b, rect(l - 1.1, z1 - z0, 0, z0), [arch(a, h - a / 2, s * (a / 2 + .22), y, B.round(12, 5)) for s in (-1, 1)], 0, 'plaster', BLACK)
        for s in (-1, 1):
            B.box(f, *sorted((s * (l / 2 - r * 3.4), s * (l / 2 + .02))), z0, z1, 0, .25, 'plaster', color)
            for k in range(2 if r > .3 else 1):
                shaft(B, f, s * (l / 2 - r * 1.3 - k * r * 2.5), z0 + .9, z1, r, r * .9 + .25, color)
            B.box(f, *sorted((s * (l / 2 - r * 5.2), s * (l / 2 + .1))), z0, z0 + .9, 0, r * 2 + .45, 'plaster', BLACK)
    B.face(Frame((0, 0, z0 + .4), (1, 0, 0), (0, 1, 0)), p, (), 0, 'lead', LEAD); B.face(Frame((0, 0, z1 - .05), (1, 0, 0), (0, -1, 0)), [(x, -y) for x, y in p][::-1], (), 0, 'wood', BLACK)
    B.beam((T[0] - w / 2, T[1], z1 - .9), (T[0] + w / 2, T[1], z1 - .9), .3, .4, 'wood', BLACK)
    for dx, dy, k in bells:
        m = [(1., 0), (.98, .06), (.72, .45), (.55, 1.1), (.5, 1.35), (.3, 1.5), (0, 1.55)]; B.lathe((T[0] + dx, T[1] + dy), [(u * k, v * k) for u, v in m], B.round(20, 6), 'copper', srgb('#6a5f48'), z=z1 - 1.1 - 1.55 * k)
    return p


def heavy(B, p, z, out, h, color=BLACK):
    """A cornice whose corners stand forward."""
    cornice(B, p, z, out, h, color, 'lead'); B.prism(p, z, z + h, 'lead', color)
    for x, y in p:
        s, t = np.sign(x - T[0]), np.sign(y - T[1]); w = 1.15; q = [(x - s * w, y - t * w), (x + s * .35, y - t * w), (x + s * .35, y + t * .35), (x - s * w, y + t * .35)]; q = q if s * t > 0 else q[::-1]; cornice(B, q, z - .04, out, h + .08, color, 'lead'); B.face(Frame((0, 0, z + h + .04), (1, 0, 0), (0, 1, 0)), q, (), 0, 'lead', color)


def tower(B):
    q = lambda w: [(T[0] + x * w / 2, T[1] + y * w / 2) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; p = q(11.1)
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); c = l / 2 - 2.9; deep = .3      # corner piers, the middle sunk between them in tall round-headed fields
        if i == 3:
            door = [opening(B, f, 0, 0, 2.6, 5., STONE, True, .6, .3, (2, 4), bars=srgb('#6a5a44'))]
        else:
            door = [opening(B, f, 0, 4.2, 1.5, 1.7, STONE, False, .4, .2, (2, 2))]
        B.face(f, rect(l, 9.6), door, 0, 'brick', BRICK); hollow = [arch(3.9, 13.4, 0, 11.4, B.round(16, 6)), [(-2.7, 28.6), (2.7, 28.6), (2.7, 38.4), (-2.7, 38.4)]]; B.face(f, rect(l, 29.8, 0, 9.6), hollow, 0, 'brick', BRICK); [B.sides(f, o, -deep, 0, 'brick', BRICK, True) for o in hollow]
        g = f.move(0, 0, -deep); small = [opening(B, g, 0, y, 1.3, 1.2, STONE, False, .2, .12, (2, 2)) for y in (14.6, 20.6)]; B.face(g, hollow[0], small, 0, 'brick', BRICK); twin(B, g, 5.4, 28.6, 38.4, 32., 1.7, 5.9, BRICK, srgb('#2a2724'), 'brick', True)
        if B.fine(.3):
            for s in (-1, 1):
                B.slab(g, arch(1.5, 1.7, s * 1.2, 29., 8), 0, .08, 'brick', BRICK); B.box(g, s * 1.2 - .3, s * 1.2 + .3, 29.5, 30.2, .08, .16, 'plaster', STONE)
                for k in range(52):      # corner stones, and those along the middle bay
                    y = .2 + k * .75; w = .75 if k % 2 else .45; y < 38.6 and B.box(f, *sorted((s * (l / 2 - w), s * (l / 2 + .02))), y, y + .5, 0, .06, 'ashlar', OLD)
                    y > 27.8 and y < 38 and B.box(f, *sorted((s * 2.7, s * (2.7 + w * .8))), y, y + .5, 0, .05, 'ashlar', srgb('#938b78'))
        for z in (9.6, 27.2):
            B.box(f, -l / 2 - .1, l / 2 + .1, z, z + .4, 0, .3, 'ashlar', OLD)
        B.box(f, -l / 2 - .06, l / 2 + .06, 0, 1.2, 0, .14, 'ashlar', OLD)
        if B.fine(.12):      # iron anchors
            for z in (8.2, 13, 21, 26, 31, 37):
                for x in (-4.1, 4.1):
                    B.box(f, x - .05, x + .05, z - .6, z + .6, 0, .07, 'iron', srgb('#22211f'))
    cornice(B, p, 38.6, .7, 1.5, OLD, 'ashlar'); B.prism(p, 40, 40.1, 'ashlar', OLD); balusters(B, grow(p, .35), 40.1)
    a = q(8.9)
    for i in range(4):      # dark sandstone with the arms of the city between pillars in pairs
        f, l = wall(a[i], a[(i + 1) % 4]); n = arch(3., 4.4, 0, 43., B.round(16, 6)); B.face(f, rect(l, 10.6, 0, 40.1), [n], 0, 'ashlar', OLD); B.sides(f, n, -.35, 0, 'ashlar', OLD, True); B.face(f, n, (), -.35, 'ashlar', srgb('#7d7461')); arms(B, f.move(0, 0, -.3), 43.1, 5.6); B.fine(.3) and B.hood(f, arc(1.85, 0, math.pi, 14, 0, 47.4), arc(1.5, 0, math.pi, 14, 0, 47.4), 0, .2, 'ashlar', OLD)
        for s in (-1, 1):
            for x in (l / 2 - .55, l / 2 - 1.75):
                B.box(f, s * x - .45, s * x + .45, 40.1, 41.7, 0, .7, 'ashlar', OLD); shaft(B, f, s * x, 41.7, 49.2, .36, .35, OLD, 'ashlar'); B.box(f, s * x - .5, s * x + .5, 49.2, 50.7, 0, .75, 'ashlar', OLD)
        B.fine(.12) and letters(B, f, 'ANNO MDCXXXVII', 0, 49.8, .34, 0, .06, 'gold', GOLD)
    heavy(B, a, 50.7, 1., 1.5)
    for x, y in q(9.3):      # the blue vases
        B.lathe((x, y), [(.5, 0), (.5, .3), (.22, .45), (.62, 1.), (.72, 1.5), (.5, 1.95), (.18, 2.1), (.22, 2.3)], B.round(18, 6), 'paint', BLUE, z=52.2); B.fine(.3) and B.lathe((x, y), [(.2, 2.3), (.3, 2.45), (.12, 2.8), (0, 3.)], B.round(10, 5), 'gold', GOLD, z=52.2)
    b = storey(B, 6.7, 52.2, 61.8, 56.4, 1.5, 3.9, .34, PALE, [(-1.2, -1.2, .75), (1.2, 1.2, .7), (1.2, -1.2, .6), (-1.2, 1.2, .55), (0, 0, .9)])
    for i in range(4):      # the clock: a red square, golden figures, a small gable
        f, l = wall(b[i], b[(i + 1) % 4], 54.); f = f.move(0, 0, .75); B.box(f, -1.75, 1.75, -1.75, 1.75, -1., .0, 'paint', BLACK); B.box(f, -1.55, 1.55, -1.55, 1.55, 0, .06, 'paint', RED); B.slab(f, [(-2., 1.75), (2., 1.75), (0, 2.75)], -1., .2, 'lead', BLACK)
        if B.fine(.2):
            for k in range(60 if B.fine(.05) else 12):
                m = B.fine(.05) and k % 5; t = k * math.pi * 2 / (60 if B.fine(.05) else 12); r0, r1 = (1.36, 1.42) if m else (1.02, 1.42); B.beam(f(r0 * math.cos(t), r0 * math.sin(t), .08), f(r1 * math.cos(t), r1 * math.sin(t), .08), .05 if m else .13, .03, 'gold', GOLD, up=f.z)
            for t, m in ((2.4, .8), (.5, 1.2)):
                B.beam(f(-.2 * math.cos(t), -.2 * math.sin(t), .13), f(m * math.cos(t), m * math.sin(t), .13), .11, .03, 'gold', GOLD, up=f.z)
    heavy(B, b, 61.8, .8, 1.3); balusters(B, grow(b, .2), 63.1, 1.05, BLACK, (-1, 1))
    c = storey(B, 4.9, 63.4, 71.6, 65.6, 1.15, 4.2, .24, PALE, [(0, 0, .95)]); heavy(B, c, 71.6, .65, 1.2)
    B.moulding(grow(c, -.2), [(0, 72.8), (-.5, 73.8), (-1., 75.), (-1.2, 76.4)], 'lead', LEAD); B.lathe(T, [(1.35, 76.2), (1.35, 77.2), (1.9, 77.5)], B.round(16, 6), 'lead', PALE)      # the crown
    B.lathe(T, [(1.75, 77.5), (2.05, 77.6), (2.05, 78.3), (1.8, 78.4)], B.round(28, 8), 'gold', GOLD); B.lathe(T, [(1.75, 78.4), (2.15, 79.3), (2.2, 80.2), (1.9, 81.1), (1.2, 81.9), (.3, 82.3)], B.round(28, 8), 'paint', BLUE)
    for k in range(8):
        t = k * math.pi / 4; u = (math.cos(t), math.sin(t)); B.tube([(T[0] + r * u[0], T[1] + r * u[1], z) for r, z in ((1.9, 78.4), (2.26, 79.3), (2.3, 80.2), (2., 81.1), (1.3, 82.), (.2, 82.5))], .1, B.round(8, 4), 'gold', GOLD); B.globe((T[0] + 2.05 * u[0], T[1] + 2.05 * u[1], 78.75), .2, B.round(10, 5), 'gold', GOLD) if B.fine(.3) else None
        if B.fine(.3):      # lilies on the rim
            m = Frame((T[0] + 2.12 * u[0], T[1] + 2.12 * u[1], 78.3), (-u[1], u[0], 0), (0, 0, 1)); B.slab(m, [(-.12, 0), (.12, 0), (.38, .55), (.12, .5), (0, 1.), (-.12, .5), (-.38, .55)], -.04, .05, 'gold', GOLD)
    B.globe((*T, 82.95), .55, B.round(18, 6), 'gold', GOLD); B.lathe(T, [(.08, 83.4), (.06, 87.)], 6, 'iron', srgb('#2a2a2a')); B.beam((T[0], T[1] - .5, 84.3), (T[0], T[1] + .5, 84.3), .1, .1, 'gold', GOLD); v = Frame((*T, 85.4), (0, 1, 0), (0, 0, 1)); h = [(-.9, 0), (.5, .1), (.9, .5), (.5, .6), (0, .45), (-.6, .9)]; B.slab(v, h, -.03, .03, 'gold', GOLD); B.face(Frame(v(0, 0, -.03), -v.x, v.y), [(-x, y) for x, y in h], (), 0, 'gold', GOLD)


def annex(B, x0, x1, y0, y1, front):
    """The houses at the foot of the tower: brick, white sashes, a steep roof of dark pantiles with dormers."""
    p = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; e, r = 4.4, 8.4
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); n = max(1, int(l / 2.3)); xs = [-l / 2 + l * (k + .5) / n for k in range(n)] if i != front else []; o = [opening(B, f, x, 1.1, 1.15, 2.2, STONE, False, .16, .12, (2, 4)) for x in xs]; B.face(f, rect(l, e), o, 0, 'brick', BRICK); B.box(f, -l / 2 - .2, l / 2 + .2, e - .3, e, 0, .35, 'paint', STONE, True); B.box(f, -l / 2, l / 2, 0, .5, 0, .06, 'ashlar', OLD)
        if i != front and B.fine(.5) and l > 5:
            for x in (0,) if l < 9.5 else (-l / 4, l / 4):
                g = Frame(f(x, e + .5, -.7), f.x, f.y); B.box(g, -.75, .75, 0, 1.6, -1.6, 0, 'paint', STONE); w = opening(B, g, 0, .25, .95, 1.15, STONE, False, .02, .05, (2, 2)); B.slab(g, [(-.95, 1.6), (.95, 1.6), (.95, 1.72), (0, 2.1), (-.95, 1.72)], -1.8, .15, 'lead', LEAD)
    hipped(B, grow(p, .3), e, r, 3.2, 'scales', TILE)


def pink(B, m, turn, z):
    """A triangle of the Homomonument (1987): plates of pink granite, ten metres a side."""
    p = ring(3, 5.77, turn, m); B.prism(p, 0, z, 'panel', srgb('#97695f'))
    if B.fine(.05) and z > .2:
        B.moulding(p, [(0, z), (.03, z + .004), (-.12, z + .012)], 'panel', srgb('#a37569'))


def build(B):
    pink(B, (36.5, -26.5), .35, .6)
    church(B); tower(B); annex(B, -36.1, -26.4, -15., -5.86, 2); annex(B, -35.2, -28., 5.3, 18.4, 0)
