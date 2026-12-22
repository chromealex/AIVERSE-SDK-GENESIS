"""The Kremlin as it stands on Red Square: the Saviour tower, the wall with its towers up to St Nicholas's, the mausoleum. Metres from the middle of the Saviour tower:
x out of the wall towards the square, y along it to the north-west. Plan and the heights of the tiers from the map; the white stone lace after photographs."""
import math

import numpy as np

from gothic import pinnacle, tip, foil
from kit import Frame, arc, arch, grow, keel, rect, ring, srgb, wall
from russian import BRICK, DARK, GOLD, GREEN, WHITE, slit, tent

ROOF, RUBY = srgb('#4c8a78'), srgb('#97101c')
ENDS = [(-35.6, -75.2), (-13.7, -29.2), (0., 0.), (4.5, 157.4), (9.2, 314.8)]


def square(at, a, b=None):
    b = a if b is None else b; return [(at[0] - a / 2, at[1] - b / 2), (at[0] + a / 2, at[1] - b / 2), (at[0] + a / 2, at[1] + b / 2), (at[0] - a / 2, at[1] + b / 2)]


def sides(p, z=0.):
    return [wall(a, b, z) for a, b in zip(p, list(p[1:]) + [p[0]])]


def swallow(w, h):
    """A merlon with a forked head."""
    return [(-w / 2, 0), (w / 2, 0), (w / 2, h), (w * .3, h), (0, h * .74), (-w * .3, h), (-w / 2, h)]


def merlons(B, f, x0, x1, y, h, t, step=2.62, w=1.75, z=0., white=True):
    n = max(1, round((x1 - x0) / step)); s = (x1 - x0) / n
    if not B.fine(w * .6):
        B.box(f, x0, x1, y, y + h * .8, z - t, z, 'brick', BRICK, True); return
    for k in range(n):
        g = f.move(x0 + (k + .5) * s, y, z); o = swallow(min(w, s * .7), h); hole = [rect(.16, .7, 0, h * .28)] if B.fine(.12) else []; B.slab(g, o, -t, 0, 'brick', BRICK, hole); b = Frame(g.at, -g.x, g.y); B.face(b, [(-u, v) for u, v in o], [[(-u, v) for u, v in q] for q in hole], t, 'brick', BRICK)
        if white and B.fine(.25):
            for u, v in zip(o[2:], o[3:]):      # white stone keeps the rain out
                a, c = g(*u, -t / 2), g(*v, -t / 2); B.beam(a, c, t + .12, .09, 'plaster', WHITE, up=g.y)


def lace(B, f, l, y, h, step):
    """A white arcade on little columns along a wall: the crown of the tower's body."""
    n = max(2, round(l / step)); s = l / n; o = [keel(s * .84, h * .42, B.round(10, 4), -l / 2 + (k + .5) * s, y + h * .5) for k in range(n)] if B.fine(.3) else []
    if not o:
        B.box(f, -l / 2, l / 2, y + h * .45, y + h, 0, .3, 'plaster', WHITE); return
    top = [(-l / 2, y + h * .5)]
    for q in o:
        top += [(q[-1][0], y + h * .5)] + q[::-1][1:-1] + [(q[0][0], y + h * .5)]
    B.slab(f, top + [(l / 2, y + h * .5), (l / 2, y + h), (-l / 2, y + h)], 0, .34, 'plaster', WHITE)
    for k in range(n + 1):
        x = min(max(-l / 2 + k * s, -l / 2 + .16), l / 2 - .16); q = f(x, 0, .2)
        if B.fine(.25):
            B.lathe(q[:2], [(.2, y), (.2, y + .12), (.12, y + .2), (.12, y + h * .22), (.2, y + h * .27), (.12, y + h * .32), (.12, y + h * .46), (.22, y + h * .5)], B.round(10, 5), 'plaster', WHITE, z=f.at[2])
    B.box(f, -l / 2, l / 2, y - .2, y, 0, .42, 'plaster', WHITE)
    for a, b, d in ((y + h, y + h + .25, .55), (y + h + .25, y + h + .45, .35)):
        B.box(f, -l / 2 - d, l / 2 + d, a, b, 0, d, 'plaster', WHITE)


def star(B, at, r, turn=0.):
    """A star of ruby glass in a gilded frame, its two faces along the wall."""
    f = Frame(at, (-math.sin(turn), math.cos(turn), 0), (0, 0, 1)); p = [(r * (1 if k % 2 == 0 else .40) * math.cos(math.pi / 2 + k * math.pi / 5), r * (1 if k % 2 == 0 else .40) * math.sin(math.pi / 2 + k * math.pi / 5)) for k in range(10)]; d = r * .2
    for s in (1, -1):
        for k in range(10):
            a, b = f(*p[k]), f(*p[(k + 1) % 10]); c = f(0, 0, s * d); q = (a, b, c) if s > 0 else (b, a, c); n = np.cross(q[1] - q[0], q[2] - q[0]); B.add(q, n / np.linalg.norm(n), [(0, 0), (1, 0), (.5, 1)], [(0, 1, 2)], 'glass', RUBY)
            if B.fine(.15):
                B.beam(a, c, .05, .05, 'gold', GOLD)
    for k in range(10):
        B.beam(f(*p[k]), f(*p[(k + 1) % 10]), .16, .12, 'gold', GOLD) if B.fine(.3) else None


def wing(B, a, b, inside=4.2, high=9.6):
    """The wall between two towers: loopholes, a string course, merlons; a walk behind them."""
    f, l = wall(b, a) if True else None; B.face(f, rect(l, high), (), 0, 'brick', BRICK); B.quad(f(l / 2, 0, -inside), f(-l / 2, 0, -inside), f(-l / 2, high - .6, -inside), f(l / 2, high - .6, -inside), 'brick', BRICK, [(0, 0), (l, 0), (l, high - .6), (0, high - .6)]); B.quad(f(-l / 2, high, 0), f(l / 2, high, 0), f(l / 2, high - .6, -inside), f(-l / 2, high - .6, -inside), 'rubble', srgb('#9a9184'))
    if B.fine(.12):
        B.box(f, -l / 2, l / 2, high - .5, high - .3, 0, .14, 'plaster', WHITE); B.box(f, -l / 2, l / 2, 0, 1.1, 0, .22, 'ashlar', srgb('#b7ad9a'))
    merlons(B, f, -l / 2, l / 2, high, 2.45, .68)


def saviour(B):
    p = square((0, 0), 16.6, 18.1); high = 28.5
    for k, (f, l) in enumerate(sides(p)):
        holes = [[(x + u, v) for u, v in slit(B, f.move(x), .8, 1.7, y)] for y in (13.5, 18.4) for x in (-4.2, 0, 4.2)] if B.fine(.3) else []
        B.face(f, rect(l, high), holes, 0, 'brick', BRICK)
        for x in (-l / 2 + .9, l / 2 - .9):      # corner strips
            B.box(f, x - .9, x + .9, 0, 22.4, 0, .32, 'brick', BRICK)
        if B.fine(.1):
            B.box(f, -l / 2 - .1, l / 2 + .1, 0, 1.4, 0, .5, 'ashlar', srgb('#c9bfa9'))
            for y in (11.4, 16.9, 22.2):
                B.box(f, -l / 2, l / 2, y, y + .28, 0, .42, 'plaster', WHITE)
            for x in np.arange(-l / 2 + 2.4, l / 2 - 2.3, 1.1):
                B.box(f, x - .25, x + .25, 21.3, 21.9, 0, .16, 'plaster', WHITE)
        lace(B, f, l, 22.7, 5.0, 1.42)
        # Four dials would hang above; between the pinnacles stands the white parapet.
        g = f.move(0, high, .1); n = 7; s = l / n
        for j in range(n):
            if B.fine(.3):
                B.slab(g.move(-l / 2 + (j + .5) * s), keel(s * .8, 1.5, B.round(10, 4)), -.3, 0, 'plaster', WHITE)
        B.box(g, -l / 2, l / 2, -.1, .35, -.35, .1, 'plaster', WHITE)
        for j in range(4):
            x = -l / 2 + .5 + j * (l - 1) / 4; q = f(x, 0, -.2); pinnacle(B, q[:2], high, 1.25, 2.5, 4.2 if j else 5.2, WHITE)
            if B.fine(.3) and j:      # a beast of stone with a gilded vane
                q = f(x, high + 7.0, -.2); B.globe(q, .16, 8, 'gold', GOLD); B.beam(q, q + (0, 0, 1.3), .04, .04, 'gold', GOLD); B.slab(Frame(q + (0, 0, .75), f.x, f.y), [(0, 0), (.7, .1), (.55, .25), (.7, .45), (0, .5)], -.02, .02, 'gold', GOLD)
    B.face(Frame((0, 0, high), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', ROOF)
    # The tier of the bells' storey under the clock, then the clock itself.
    c = (.3, .3); a = square(c, 11.4); B.moulding(square(c, 13.2), [(0, high), (-.9, 31.2)], 'seam', ROOF)
    for f, l in sides(a):
        B.face(f, rect(l, 6.6, 0, high), (), 0, 'brick', BRICK); B.box(f, -l / 2 - .3, l / 2 + .3, 34.8, 35.2, 0, .4, 'plaster', WHITE)
        for x in (-l / 2 + .4, -2.0, 2.0, l / 2 - .4):
            B.box(f, x - .3, x + .3, 31, 34.8, 0, .3, 'plaster', WHITE) if B.fine(.4) else None
    b = square(c, 9.6)
    for f, l in sides(b):
        B.face(f, rect(l, 6.8, 0, 35), (), 0, 'brick', BRICK); y = 38.6; top = [(-l / 2, 41.6), (l / 2, 41.6)] + arc(l / 2 * .86, 0, math.pi, B.round(20, 6), 0, 41.6, 2.6); B.slab(f, top, -.6, .15, 'plaster', WHITE)
        r = 3.06; n = B.round(48, 12); B.slab(f, arc(r + .28, 0, 2 * math.pi, n, 0, y)[:-1], 0, .34, 'gold', GOLD); B.slab(f, arc(r, 0, 2 * math.pi, n, 0, y)[:-1], .34, .38, 'paint', srgb('#15181b'))
        if B.fine(.3):
            for k in range(60):
                t = k * math.pi / 30; e = .12 if k % 5 else .3; u, v = math.cos(t), math.sin(t); B.beam(f(u * (r - .08), y + v * (r - .08), .4), f(u * (r - .08 - e), y + v * (r - .08 - e), .4), .06, .03, 'gold', GOLD, up=f.z) if B.fine(.1) or k % 5 == 0 else None
            numerals = ('XII', 'I', 'II', 'III', 'IIII', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI')
            for k, w in enumerate(numerals):      # seventy-two centimetres high
                t = math.pi / 2 - k * math.pi / 6; g = Frame(f(math.cos(t) * 2.15, y + math.sin(t) * 2.15, .4), f.x * math.sin(t) - f.y * math.cos(t), f.x * math.cos(t) + f.y * math.sin(t)); m = sum(.15 if q == 'I' else .36 for q in w); x = -m / 2
                for q in w:
                    d = .15 if q == 'I' else .36; bars = {'I': ((d / 2, 0, d / 2, .72),), 'V': ((.04, .72, d / 2, 0), (d - .04, .72, d / 2, 0)), 'X': ((.04, .72, d - .04, 0), (d - .04, .72, .04, 0))}[q]
                    for x0, y0, x1, y1 in bars:
                        B.beam(g(x + x0, y0), g(x + x1, y1), .075, .05, 'gold', GOLD, up=f.z)
                    x += d
            for t, k, w in ((math.radians(90 - 305), 1.95, .2), (math.radians(90 - 60), 2.75, .15)):
                u = (math.cos(t), math.sin(t)); B.beam(f(-u[0] * .6, y - u[1] * .6, .5), f(u[0] * k, y + u[1] * k, .5), w, .05, 'gold', GOLD, up=f.z)
        for x in (-l / 2 + .3, l / 2 - .3):
            q = f(x, 0, .1); pinnacle(B, q[:2], 41.8, .8, 1.2, 2.2, WHITE); B.lathe(q[:2], [(.3, 35), (.2, 35.4), (.2, 41.2), (.34, 41.7)], B.round(10, 5), 'plaster', WHITE)
    B.moulding(square(c, 9.6), [(0, 43.2), (-1.0, 45.)], 'seam', ROOF); B.prism(square(c, 9.6), 41.6, 43.2, 'brick', BRICK)
    # Open octagon with the chimes, gables, the tent, the star.
    r = 4.15; o = ring(8, r, math.pi / 8, c)
    for f, l in sides(o):
        w = l - 1.0; q = arch(w, 3.6, 0, 45.6, B.round(14, 4)); B.slab(f, rect(l, 6.6, 0, 43.4), -.7, 0, 'brick', BRICK, [q]); B.hood(f, arch(w + .5, 3.6, 0, 45.6, B.round(14, 4))[2:], q[2:], 0, .14, 'plaster', WHITE) if B.fine(.12) else None
        B.box(f, -l / 2 - .15, l / 2 + .15, 49.8, 50.15, 0, .35, 'plaster', WHITE); B.slab(f.move(0, 50.15), keel(l * .94, 2.0, B.round(12, 4)), -1.0, .12, 'plaster', WHITE); B.box(f, -l / 2, l / 2, 45.2, 45.6, 0, .22, 'plaster', WHITE)
        g = f(l / 2 - .02, 0, .05); B.lathe(g[:2], [(.26, 45.6), (.16, 45.9), (.16, 49.2), (.3, 49.8)], B.round(10, 5), 'plaster', WHITE)
    B.prism(ring(8, 1.2, 0, c), 43.4, 50, 'wood', DARK)
    for k in range(5 if B.fine(.3) else 0):
        t = 2 * math.pi * k / 5; q = (c[0] + 2.1 * math.cos(t), c[1] + 2.1 * math.sin(t)); B.lathe(q, [(.62, 46.9), (.5, 47.1), (.36, 47.6), (.3, 48.1), (.02, 48.3)], 16, 'copper', srgb('#6d5b38')); B.beam((*q, 48.3), (*c, 49.3), .12, .12, 'iron', DARK)
    tent(B, 8, math.pi / 8, c, 3.55, .42, 50.3, 66.2, 'scales', ROOF, (GOLD,), rib=.06)
    for k in range(8):      # dormers
        if k % 2 == 0 and B.fine(.4):
            t = math.pi / 4 * k; rr = lambda z: (3.55 + (.42 - 3.55) * (z - 50.3) / 15.9) * math.cos(math.pi / 8)
            for z, w in ((54.2, .9), (58.4, .6)):
                f = Frame((c[0] + math.cos(t) * (rr(z) + .12), c[1] + math.sin(t) * (rr(z) + .12), z), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); q = keel(w, w * 1.5, 10); B.slab(f, q, -.8, .05, 'plaster', WHITE); B.face(f, keel(w * .6, w, 8, 0, .08), (), .06, 'glass', DARK)
    B.lathe(c, [(.45, 66.1), (.62, 66.4), (.4, 66.8), (.3, 67.1), (.12, 67.5), (.12, 68.)], B.round(12, 5), 'gold', GOLD); star(B, (*c, 69.35), 1.88)


def barbican(B):
    p = square((12.5, .4), 9.4, 11.1); high = 14.
    for f, l in sides(p):
        out = f.z[0] > .5; hole = arch(4.2, 4.6, 0, 0, B.round(18, 6)); B.face(f, rect(l, high), [hole] if out else (), 0, 'brick', BRICK); B.box(f, -l / 2 - .1, l / 2 + .1, 0, 1.2, 0, .35, 'ashlar', srgb('#c9bfa9')) if not out else [B.box(f, a, b, 0, 1.2, 0, .35, 'ashlar', srgb('#c9bfa9')) for a, b in ((-l / 2 - .1, -2.3), (2.3, l / 2 + .1))]
        for y in (8.6, 12.7):
            B.box(f, -l / 2 - .1, l / 2 + .1, y, y + .3, 0, .34, 'plaster', WHITE)
        if B.fine(.3):
            for k in range(int(l / .95)):
                x = -l / 2 + .5 + k * .95; B.slab(f, keel(.72, .9, 8, x, 13.0), 0, .3, 'plaster', WHITE)
        merlons(B, f, -l / 2, l / 2, 14.0, 2.5, .55, 1.45, 1.0)
        if out:
            B.sides(f, hole, -2.4, 0, 'plaster', WHITE, True); B.face(f, hole, (), -2.4, 'wood', srgb('#4a3626')); B.hood(f, arch(5.3, 4.6, 0, 0, B.round(18, 6))[2:], hole[2:], 0, .3, 'plaster', WHITE)
            for x in (-3.7, 3.7):
                q = f(x, 0, .3); B.lathe(q[:2], [(.42, 1.2), (.3, 1.6), (.3, 4.2), (.42, 4.4), (.3, 4.6), (.3, 7.8), (.5, 8.6)], B.round(14, 5), 'plaster', WHITE)
            B.slab(f, keel(2.5, 3.9, B.round(16, 6), 0, 8.95), 0, .38, 'plaster', WHITE); B.face(f, keel(1.9, 3.2, B.round(16, 6), 0, 9.15), (), .4, 'flowers', srgb('#8c6b3a'))
    B.face(Frame((0, 0, high), (1, 0, 0), (0, 1, 0)), p, (), 0, 'rubble', srgb('#9a9184')); e = square((12.1, .4), 6.2); s = [((*a, 14.), (*b, 14.)) for a, b in zip(e, e[1:] + e[:1])]
    for a, b in s:
        t = (12.1, .4, 17.2); n = np.cross(np.subtract(b, a), np.subtract(t, a)); B.add([a, b, t], n / np.linalg.norm(n), [(0, 0), (6.2, 0), (3.1, 4.4)], [(0, 1, 2)], 'seam', ROOF)


def turret(B, at, tiers, spike, top=None, white=False):
    """A tower of the wall: tiers of (side, from, to), a tent over them."""
    for i, (w, a, b) in enumerate(tiers):
        p = square(at, w)
        for f, l in sides(p):
            holes = [[(x + u, v) for u, v in slit(B, f.move(x), .55 if w > 6 else .8, 1.4, a + (b - a) * (.62 if w > 6 else .45))] for x in ((-l / 4, l / 4) if w > 6 else (0,))] if B.fine(.3) and b - a > 3.2 else []
            B.face(f, rect(l, b - a, 0, a), holes, 0, 'brick', BRICK); B.box(f, -l / 2 - .12, l / 2 + .12, b - .35, b, 0, .3, 'plaster', WHITE)
            if i == 0:
                merlons(B, f, -l / 2, l / 2, b, 1.9, .5, 1.5, 1.05); B.box(f, -l / 2 - .1, l / 2 + .1, 0, 1.2, 0, .25, 'ashlar', srgb('#b7ad9a'))
        B.face(Frame((0, 0, b), (1, 0, 0), (0, 1, 0)), p, (), 0, 'rubble', srgb('#9a9184'))
    w, z = tiers[-1][0], tiers[-1][2]
    for r0, r1, z0, z1 in spike:
        tent(B, 4, math.pi / 4, at, r0 * .7071, r1 * .7071, z0, z1, 'scales', ROOF, (GOLD,), rib=.05)
    r0, r1, z0, z1 = spike[-1]; B.lathe(at, [(.2, z1 - .1), (.3, z1 + .2), (.08, z1 + .5), (.05, z1 + 1.9)], B.round(8, 4), 'gold', GOLD); B.slab(Frame((*at, z1 + 1.1), (0, 1, 0), (0, 0, 1)), [(0, 0), (1., .12), (.8, .35), (1., .6), (0, .7)], -.02, .02, 'gold', GOLD) if B.fine(.3) else None


def nicholas(B):
    """St Nicholas's tower: a red body under a white Gothic crown of 1806."""
    x, y = 6.8, 314.8
    p = square((x, y), 16.4, 15.)
    for f, l in sides(p):
        B.face(f, rect(l, 19.5), [[(u + q, v) for u, v in slit(B, f.move(q), .9, 1.9, 11)] for q in (-3.6, 3.6)] if B.fine(.3) else (), 0, 'brick', BRICK); lace(B, f, l, 14.8, 4.2, 1.3)
        for q in (-l / 2 + .5, l / 2 - .5):
            pinnacle(B, f(q, 0, -.3)[:2], 19.5, 1.5, 4.2, 6., WHITE)
    B.face(Frame((0, 0, 19.5), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', ROOF); at = (9.3, 314.8); at = (7.6, y)
    for f, l in sides(square(at, 12.6)):
        big = tip(3.2, 26.6, 20.6, .6, B.round(14, 6)); B.face(f, rect(l, 8., 0, 19.5), [big], 0, 'brick', BRICK); B.sides(f, big, -.5, 0, 'plaster', WHITE, True); B.face(f, big, (), -.5, 'glass', DARK); B.hood(f, tip(4.2, 27.4, 20.6, .6, B.round(14, 6))[2:], big[2:], 0, .3, 'plaster', WHITE); lace(B, f, l, 24.6, 2.9, 1.05) if False else B.box(f, -l / 2 - .3, l / 2 + .3, 27.4, 27.9, 0, .5, 'plaster', WHITE)
        for q in (-l / 2 + .4, l / 2 - .4):
            pinnacle(B, f(q, 0, 0)[:2], 27.6, 1.0, 2.6, 4.2, WHITE)
    for r, z0, z1, first in ((4.95, 27.6, 38.5, 1), (3.95, 38.5, 50.4, 0)):
        o = ring(8, r, math.pi / 8, at); B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), o, (), 0, 'seam', ROOF); B.face(Frame((0, 0, z0), (1, 0, 0), (0, 1, 0)), ring(8, r + 1.2, math.pi / 8, at), (), 0, 'seam', ROOF)
        for f, l in sides(o):
            w = l - .9; big = tip(w, z1 - 1.4, z0 + 1.0, .6, B.round(14, 6)); B.face(f, rect(l, z1 - z0, 0, z0), [big], 0, 'plaster', WHITE); B.sides(f, big, -.6, 0, 'plaster', WHITE, True); B.face(f, big, (), -.6, 'brick' if first else 'glass', BRICK if first else DARK); B.box(f, -l / 2 - .2, l / 2 + .2, z1 - .5, z1, 0, .4, 'plaster', WHITE)
            if B.fine(.2):
                B.slab(f, [(-l / 2, z1 - 1.8), (l / 2, z1 - 1.8), (0, z1 + 1.6)], .02, .25, 'plaster', WHITE, [foil(.42, 4, 0, z1 - .7)]); B.box(f, -.08, .08, z0 + 1, z1 - 2.6, -.4, -.2, 'plaster', WHITE); B.hood(f, tip(w + .36, z1 - 1.15, z0 + 1, .6, B.round(14, 6))[2:], big[2:], 0, .14, 'plaster', WHITE)
            pinnacle(B, f(l / 2, 0, .1)[:2], z1 - 1.2, .55, 1.4, 2.6, WHITE)
    tent(B, 8, math.pi / 8, at, 3.4, .35, 50.4, 65.6, 'scales', ROOF, (WHITE,), rib=.07); B.lathe(at, [(.4, 65.4), (.55, 65.8), (.3, 66.3), (.12, 66.8), (.12, 67.2)], B.round(10, 5), 'gold', GOLD); star(B, (*at, 68.6), 1.6)
    p = square((20.5, 314.4), 11.8, 13.4)
    for f, l in sides(p):
        out = f.z[0] > .5; hole = arch(4., 4.4, 0, 0, B.round(16, 6)); B.face(f, rect(l, 15.5), [hole] if out else (), 0, 'brick', BRICK); lace(B, f, l, 11.4, 3.2, 1.2); merlons(B, f, -l / 2, l / 2, 15.4, 2.3, .5, 1.45, 1.)
        if out:
            B.sides(f, hole, -2, 0, 'plaster', WHITE, True); B.face(f, hole, (), -2, 'wood', srgb('#4a3626')); B.hood(f, arch(5., 4.4, 0, 0, B.round(16, 6))[2:], hole[2:], 0, .25, 'plaster', WHITE); B.slab(f, keel(2., 3., 14, 0, 7.9), 0, .3, 'plaster', WHITE); B.face(f, keel(1.5, 2.4, 14, 0, 8.1), (), .32, 'flowers', srgb('#8c6b3a'))
    B.face(Frame((0, 0, 15.5), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', ROOF)


def tsar(B, at):
    """The little chamber on the wall, a tent on four fat columns."""
    p = square(at, 5.2); B.prism(p, 9.0, 10.6, 'brick', BRICK)
    for x, y in square(at, 4.0):
        B.lathe((x, y), [(.5, 10.6), (.36, 11.0), (.62, 11.9), (.5, 12.5), (.3, 12.9), (.5, 13.3)], B.round(14, 5), 'plaster', WHITE)
    B.moulding(p, [(-.4, 13.2), (0, 13.4), (.15, 14.), (0, 14.1)], 'plaster', WHITE); tent(B, 8, math.pi / 8, at, 2.75, .12, 14.0, 18.6, 'scales', ROOF, (WHITE,), rib=.05); B.lathe(at, [(.12, 18.4), (.2, 18.7), (.05, 19.), (.04, 20.)], 8, 'gold', GOLD)
    for x, y in p:
        pinnacle(B, (x, y), 13.9, .5, .7, 1.4, WHITE)


def mausoleum(B):
    """Red quartzite and granite in great blocks with a black belt, the front of labradorite; tones after photographs."""
    at = (41.5, 161.6); red, black = srgb('#7a453e'), srgb('#33332f'); s = 'concrete'; g = 1.6; r = np.random.default_rng(24)
    z = 0.

    def course(p, z0, z1, color):      # blocks, each of its own tone, thin joints between them
        B.prism(p, z0, z1, s, tuple(np.multiply(color, .6)), gloss=g)
        if not B.fine(.9):
            return B.prism(grow(p, .02), z0, z1, s, color, False, g)
        for a, b in zip(p, list(p[1:]) + [p[0]]):
            f, l = wall(a, b); rows = max(1, int(round((z1 - z0) / 1.3))); h = (z1 - z0) / rows
            for i in range(rows):
                n = max(1, int(round(l / 2.7))); w = l / n; e = [-l / 2] + [-l / 2 + w * (k + (.5 if i & 1 else 0)) for k in range(0 if i & 1 else 1, n)] + [l / 2]
                for u, v in zip(e, e[1:]):
                    c = tuple(np.multiply(color, np.exp(r.normal(0, .13)) * np.exp(r.normal(0, .03, 3)))); B.box(f, u + .008, v - .008, z0 + i * h + .008, z0 + (i + 1) * h - .008, 0, .02, s, c, gloss=g)
    for w, h, color in ((25.0, .9, black), (24.0, 3.4, red), (23.4, 1.7, black), (19.6, 2.1, red), (16.2, 1.7, red), (13.0, 1.5, red), (10.0, 1.1, red)):
        course(square(at, w), z, z + h, color); z += h
        if B.fine(.2):
            B.moulding(square(at, w), [(.02, z - .28), (.12, z - .26), (.12, z), (0, z)], s, color, g)
    for x in np.linspace(-3.6, 3.6, 5):      # the porch on the top
        for y in np.linspace(-3.6, 3.6, 5):
            if max(abs(x), abs(y)) > 3.5:
                B.prism(square((at[0] + x, at[1] + y), .55), z, z + 1.9, s, red, gloss=g)
    B.prism(square(at, 6.), z, z + 1.9, s, black); B.prism(square(at, 8.2), z + 1.9, z + 2.6, s, red, gloss=g); B.face(Frame((at[0], at[1], z + 1.9), (-1, 0, 0), (0, 1, 0)), rect(8.2, 8.2, 0, -4.1), (), 0, s, red); B.prism(square(at, 7.), z + 2.6, z + 3., s, red, gloss=g)
    f = Frame((at[0] + 12.02, at[1], 0), (0, 1, 0), (0, 0, 1)); B.box(f, -5.2, 5.2, 0, 6., -.6, .56, s, black, gloss=1.8); B.box(f, -1.5, 1.5, 0, 3.5, .5, .6, s, srgb('#1a1a1a'), gloss=1.8); B.box(f, -1.1, 1.1, 0, 3.2, .5, .64, s, srgb('#0b0c0d')); f = f.move(0, 5.05, .56)
    if B.fine(.3):      # the name over the door, letters 60 cm high
        B.box(f, -3.6, 3.6, -.55, .55, 0, .03, s, black); x = -1.95
        for k in ('Л', 'Е', 'Н', 'И', 'Н'):
            for a, b in {'Л': ((0, 0, .18, .6), (.18, .6, .5, .6), (.5, .6, .5, 0)), 'Е': ((0, 0, 0, .6), (0, 0, .42, 0), (0, .3, .36, .3), (0, .6, .42, .6)), 'Н': ((0, 0, 0, .6), (.48, 0, .48, .6), (0, .3, .48, .3)), 'И': ((0, 0, 0, .6), (.48, 0, .48, .6), (0, .02, .48, .58))}[k] and [((q[0], q[1]), (q[2], q[3])) for q in {'Л': ((0, 0, .18, .6), (.18, .6, .5, .6), (.5, .6, .5, 0)), 'Е': ((0, 0, 0, .6), (0, 0, .42, 0), (0, .3, .36, .3), (0, .6, .42, .6)), 'Н': ((0, 0, 0, .6), (.48, 0, .48, .6), (0, .3, .48, .3)), 'И': ((0, 0, 0, .6), (.48, 0, .48, .6), (0, .02, .48, .58))}[k]]:
                B.beam(f(x + a[0], a[1] - .3, .05), f(x + b[0], b[1] - .3, .05), .1, .05, s, srgb('#8a3f36'), up=f.z)
            x += .84
    for sgn in (-1, 1):      # stands for guests
        B.prism([(at[0] - 9, at[1] + sgn * (13.5 if sgn > 0 else 60)), (at[0] - 4, at[1] + sgn * (13.5 if sgn > 0 else 60)), (at[0] - 4, at[1] + sgn * (60 if sgn > 0 else 13.5)), (at[0] - 9, at[1] + sgn * (60 if sgn > 0 else 13.5))], 0, 2.6, 'ashlar', srgb('#b4aca1'))
        B.prism([(at[0] - 13, at[1] + sgn * (13.5 if sgn > 0 else 60)), (at[0] - 9, at[1] + sgn * (13.5 if sgn > 0 else 60)), (at[0] - 9, at[1] + sgn * (60 if sgn > 0 else 13.5)), (at[0] - 13, at[1] + sgn * (60 if sgn > 0 else 13.5))], 0, 4.0, 'ashlar', srgb('#b4aca1'))


def build(B):
    B.foot = 6.      # the wall is long, the square is not level
    saviour(B); barbican(B); nicholas(B); mausoleum(B); tsar(B, ENDS[1])
    gap = {0: 6.0, 1: 0., 2: 8.8, 3: 4.7, 4: 7.4}
    for i, (a, b) in enumerate(zip(ENDS, ENDS[1:])):
        a, b = np.array(a), np.array(b); d = (b - a) / np.linalg.norm(b - a); wing(B, a + d * gap[i] + (1.6, 0), b - d * gap[i + 1] + (1.6, 0))
    turret(B, ENDS[0], ((12.3, 0, 12.5), (8.7, 12.5, 17.), (4.2, 20.5, 26.5)), ((10.2, 4.2, 17., 23.), (4.8, .3, 26.5, 34.5)))
    turret(B, ENDS[3], ((9.4, 0, 16.), (6.4, 16., 20.), (5.0, 20., 23.)), ((5.8, .3, 23., 33.),))
