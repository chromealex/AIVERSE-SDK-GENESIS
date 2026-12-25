"""The Transfiguration cathedral in Tver, built anew in 2015-2024 in the shapes of the end of the 17th century. Plan from the map, heights measured on photographs against its width: 21 m to the
eaves, 42 to the middle cross. Four blue domes with stars, a gilded one, five apses, 22 round kokoshniks. x to the east, y to the north."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall
from russian import Skin, cross, onion

WHITE, STONE, ROOF, GOLD, BLUE, BASE, DARK, COPPER = srgb('#e9e7e1'), srgb('#cdc3b1'), srgb('#4b4340'), srgb('#e0b04a'), srgb('#2c4482'), srgb('#75594b'), srgb('#33322f'), srgb('#8a5a42')
X0, X1, Y, H = -14.4, 10.6, 12.85, 21.


def drum(B, x, y, r, z0, high, R, blue):
    n = B.round(44, 10); at = (x, y); z1 = z0 + high; k = 8
    B.lathe(at, [(r + .3, z0 - 2.2), (r + .3, z0), (r, z0 + .2), (r, z1 - .5), (r + .2, z1 - .4), (r + .22, z1 - .15), (r + .42, z1), (r + .42, z1 + .2), (r * .9, z1 + .3)], n, 'lime', WHITE); wide = r * .16; y0 = high * .22
    for i in range(k):
        t = 2 * math.pi * i / k; f = Frame((x + r * math.cos(t), y + r * math.sin(t), z0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); o = rect(wide * 2, high * .42, 0, y0); B.face(f, o, (), .035, 'glass', PANE)
        if B.fine(.2):
            B.slab(f, rect(wide * 2 + .5, high * .42 + .5, 0, y0 - .25), -.1, .13, 'lime', STONE, [o]); B.box(f, -.03, .03, y0, y0 + high * .42, 0, .08, 'paint', WHITE); [B.box(f, -wide, wide, y0 + high * .42 * q - .03, y0 + high * .42 * q + .03, 0, .07, 'lime', WHITE) for q in (.33, .67)]
            B.slab(f, [(-wide - .35, y0 + high * .42 + .25), (wide + .35, y0 + high * .42 + .25), (0, y0 + high * .42 + .62)], -.1, .16, 'lime', STONE)
        if B.fine(.18):      # an arcade round the drum on thin half columns
            g = Frame((x + r * math.cos(t0 := 2 * math.pi * (i + .5) / k), y + r * math.sin(t0), z0), (-math.sin(t0), math.cos(t0), 0), (0, 0, 1)); B.box(g, -.1, .1, .2, high * .72, -.1, .16, 'lime', WHITE); w = math.pi * r / k
            f2 = Frame((x + r * math.cos(2 * math.pi * i / k), y + r * math.sin(2 * math.pi * i / k), z0), f.x, f.y); m = 9; outer = [(w * 1.04 * math.cos(a), high * .72 + w * .5 * math.sin(a)) for a in np.linspace(0, math.pi, m)]; inner = [(w * .86 * math.cos(a), high * .72 + w * .36 * math.sin(a)) for a in np.linspace(0, math.pi, m)]
            P = lambda q, h: [(x + (r + h) * math.cos(a), y + (r + h) * math.sin(a), z0 + v) for u, v in q for a in (2 * math.pi * i / k + u / r,)]; a, b, c, d = P(inner, .14), P(outer, .14), P(outer, 0), P(inner, 0)
            for j in range(m - 1):
                B.quad(a[j], b[j], b[j + 1], a[j + 1], 'lime', WHITE); B.quad(b[j], c[j], c[j + 1], b[j + 1], 'lime', WHITE); B.quad(d[j], a[j], a[j + 1], d[j + 1], 'lime', WHITE)
    z = z1 + .2; tall = 2.02 * R; rr, zz, _ = onion(R, tall, B.round(48, 9)); B.lathe(at, [(rr[0] * .98, z - .1)] + [(a, z + b) for a, b in zip(rr, zz)], B.round(56, 12), 'paint' if blue else 'gold', BLUE if blue else GOLD, gloss=1.)
    neck = [(a, z + b) for a, b in zip(rr, zz) if b > tall * .74]
    if blue:
        B.lathe(at, [(a + .03, b) for a, b in neck], B.round(32, 8), 'gold', GOLD)
    if B.fine(.09):      # joints of the sheets
        for i in range(24):
            t = 2 * math.pi * i / 24; B.tube([(x + a * math.cos(t), y + a * math.sin(t), z + b) for a, b in zip(rr[::3], zz[::3])], .02, 4, 'paint' if blue else 'gold', BLUE if blue else GOLD)
    if blue and B.detail < 3:      # gilded stars of eight points, in turn
        s = Skin(x, y, z, R, tall)
        for row, (share, m, w) in enumerate(((.1, 9, .27), (.25, 9, .3), (.4, 9, .3), (.54, 9, .24), (.66, 7, .17))):
            for i in range(m):
                a = 2 * math.pi * (i + .5 * (row % 2)) / m; q = s.long * share; c = s.at(a, q, .05); e = s.at(a + .02, q, .05) - s.at(a - .02, q, .05); u = s.at(a, q + .05, .05) - s.at(a, q - .05, .05); e /= np.linalg.norm(e); u /= np.linalg.norm(u)
                o = [((w if j % 2 == 0 else w * .42) * math.cos(math.pi * j / 8 + math.pi / 2), (w if j % 2 == 0 else w * .42) * math.sin(math.pi * j / 8 + math.pi / 2)) for j in range(16)]; B.slab(Frame(c, e, u), o, -.06, .01, 'gold', GOLD)
    cross(B, x, y, z + zz[-1] + .3, R * 1.45, math.pi / 2, chains=0. if not B.fine(.05) else R)


def frame_(B, f, x, y, w, h, two):
    """A window in carved stone: half columns, a sill on brackets, one pediment or a pair of small ones."""
    o = opening(B, f, x, y, w, h, WHITE, False, .4, 0, (2, 4 if h > 2 else 3), bars=WHITE, stuff='lime')
    if B.fine(.3):
        t = y + h; a = w / 2 + .12; B.box(f, x - a - .1, x + a + .1, t + .04, t + .32, 0, .14, 'lime', STONE); B.box(f, x - a - .5, x + a + .5, t + .5, t + .72, 0, .34, 'lime', STONE); B.box(f, x - a - .42, x + a + .42, y - .5, y - .28, 0, .34, 'lime', STONE); B.box(f, x - a - .3, x + a + .3, y - .28, y - .02, 0, .16, 'lime', STONE)
        for s in (-1, 1):
            c = x + s * (a + .2); B.box(f, c - .2, c + .2, y - .28, t + .5, 0, .12, 'lime', STONE)
            if B.fine(.12):
                p = f(c, 0, .13); z = f.at[2]; B.lathe(tuple(p[:2]), [(.16, z + y - .2), (.16, z + y), (.11, z + y + .08), (.12, z + y + h * .45), (.17, z + y + h * .5), (.12, z + y + h * .55), (.11, z + t - .02), (.17, z + t + .1), (.17, z + t + .5)], 10, 'lime', STONE); B.box(f, c - .14, c + .14, y - .8, y - .5, 0, .2, 'lime', STONE)
        for c, u in (((x - a / 2 - .24, a / 2 + .25), (x + a / 2 + .24, a / 2 + .25)) if two else ((x, a + .5),)):
            q = [(c - u, t + .72), (c + u, t + .72), (c, t + .72 + u * (.95 if two else .78))]; B.slab(f, q, 0, .26, 'lime', STONE)
            if B.fine(.12):
                B.beam(f(c - u - .05, t + .74, .2), f(c, q[2][1] + .06, .2), .1, .36, 'seam', ROOF, up=tuple(f.z)); B.beam(f(c, q[2][1] + .06, .2), f(c + u + .05, t + .74, .2), .1, .36, 'seam', ROOF, up=tuple(f.z)); B.globe(f(c, t + .72 + u * .3, .26), .16, 8, 'lime', WHITE)
    return o


def side(B, a, b, panes, piers, arcs, door=None, low=True):
    """A front: windows and pilasters at shares of its length, a carved belt, round kokoshniks over it."""
    f, l = wall(a, b); holes = []
    for u in panes:
        x = (u - .5) * l; holes.append(frame_(B, f, x, 13.3, 1.15, 1.95, True))
        if low:
            holes.append(frame_(B, f, x, 7.6, 1.4, 2.7, False))
    if door is not None:
        x = (door - .5) * l; n = B.round(18, 6); o = arch(2.1, 2.7, x, 1.1, n); B.sides(f, o, -.9, 0, 'lime', STONE, True); B.face(f, o, (), -.9, 'iron', DARK); holes.append(o); base = lambda r: [(x + r, 1.1)] + arc(r, 0, math.pi, n, x, 3.8) + [(x - r, 1.1)]
        for i in range(3):      # the portal: three arches one in another
            B.hood(f, base(1.42 + .36 * i + .3), base(1.05 + .37 * i), 0, .54 - .13 * i, 'lime', WHITE if i % 2 else STONE)
        for i in range(6):
            B.box(f, x - 3.6 + .32 * i, x + 3.6 - .32 * i, 0, .18 * (i + 1), 0, 3.6 - .36 * i, 'ashlar', STONE)
    B.face(f, rect(l, H), holes, 0, 'lime', WHITE); B.box(f, -l / 2 - .22, l / 2 + .22, 0, 1.1, 0, .24, 'ashlar', BASE); B.box(f, -l / 2 - .12, l / 2 + .12, 1.1, 1.3, 0, .14, 'ashlar', STONE); y = 16.75
    for u in piers:
        x = min(max((u - .5) * l, -l / 2 + .5), l / 2 - .5); B.box(f, x - .5, x + .5, 1.3, y, 0, .2, 'lime', STONE); B.box(f, x - .58, x + .58, y - .55, y + 1.3, 0, .46, 'lime', STONE)
    # the belt: a shelf, small arches on brackets, a shelf
    for y0, y1, d in ((y - .06, y + .1, .22), (y + .1, y + .24, .32), (y + .98, y + 1.12, .28), (y + 1.12, y + 1.32, .44)):
        B.box(f, -l / 2 - d, l / 2 + d, y0, y1, 0, d, 'lime', STONE)
    if B.fine(.16):
        n = int(l / .44); s = l / n
        for i in range(n):
            x = -l / 2 + (i + .5) * s; B.box(f, x - s * .5, x - s * .18, y + .24, y + .98, 0, .2, 'lime', STONE)
            if B.fine(.1):
                B.box(f, x - s * .5, x + s * .5, y + .74, y + .98, 0, .15, 'lime', STONE); B.box(f, x - .06, x + .06, y + .3, y + .6, 0, .1, 'lime', STONE)
    w = l / arcs; n = B.round(24, 6)
    for i in range(arcs):
        x = -l / 2 + (i + .5) * w; r = w * .5 - .02; e = 2.45; g = lambda k, x=x: [(x + (r - k) * math.cos(t), y + 1.32 + (e - k) * math.sin(t)) for t in np.linspace(0, math.pi, n + 1)]
        if B.fine(.5):
            B.hood(f, g(0), g(.38), 0, .3, 'lime', STONE)
        if B.fine(.25):
            B.hood(f, g(.38), g(.6), 0, .16, 'lime', WHITE)
    return f, l


def pipe(B, f, x, top=H):
    if B.fine(.12):
        B.tube([f(x, top - .1, 1.), f(x, top - 1.1, .5), f(x, 1.4, .5), f(x, .5, .75)], .1, 8, 'copper', COPPER); B.box(f, x - .22, x + .22, top - .5, top - .1, .7, 1.1, 'copper', COPPER, True)


def build(B):
    p = [(X0, -Y), (X1, -Y), (X1, Y), (X0, Y)]; s = [.77, .575, .43, .23]; q = [1., .67, .5, .32, 0.]
    f, l = side(B, p[0], p[1], sorted(1 - u for u in s), sorted(1 - u for u in q), 6, .75); pipe(B, f, -.12 * l); pipe(B, f, l / 2 - .2)
    f, l = side(B, p[1], p[2], (), (0, .2, .4, .6, .8, 1.), 5); f, l = side(B, p[2], p[3], sorted(s), sorted(q), 6, .22); pipe(B, f, .12 * l); pipe(B, f, -l / 2 + .2)
    f, l = side(B, p[3], p[0], (.27, .5, .73), (0, .385, .615, 1.), 5); pipe(B, f, l / 2 - .2); pipe(B, f, -l / 2 + .2)
    B.moulding(p, [(0, H - .55), (.3, H - .5), (.42, H - .3), (1.05, H - .12), (1.15, H), (1.15, H + .14), (1.05, H + .16), (-4.5, H + 1.7), (-9.6, H + 2.6)], 'seam', ROOF); B.face(Frame((0, 0, H + 2.6), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in grow(p, -9.6)], (), 0, 'seam', ROOF)
    if B.fine(.08):      # snow guards along the eaves
        for a, b in zip(p, p[1:] + p[:1]):
            f, l = wall(a, b, H + .34); [B.beam(f(-l / 2, h, .3), f(l / 2, h, .3), .035, .035, 'iron', DARK) for h in (.15, .32)]; [B.beam(f(x, 0, .3), f(x, .4, .3), .035, .035, 'iron', DARK) for x in np.arange(-l / 2, l / 2, 1.6)]
    for y, r, h in ((0, 3.3, 10.2), (-5.6, 2.5, 9.8), (5.6, 2.5, 9.8), (-10., 2.1, 9.4), (10., 2.1, 9.4)):      # apses
        n = B.round(28, 8); X = X1 + (1.4 if r > 3 else .8 if r > 2.3 else 0); u = [(X1 - .3, y - r)] + arc(r, -math.pi / 2, math.pi / 2, n, X, y) + [(X1 - .3, y + r)]; B.prism(u, 0, h, 'lime', WHITE, False); B.prism(grow(u, .22), 0, 1.1, 'ashlar', BASE); B.moulding(u, [(0, h - 1.3), (.12, h - 1.25), (.12, h - 1.1), (0, h - 1.05)], 'lime', STONE)
        B.moulding(u, [(0, h - .6), (.25, h - .5), (.3, h - .3), (.62, h - .1), (.62, h + .06), (.5, h + .1)], 'lime', STONE); m = B.round(9, 4)
        rows = [grow(u, .66 - (r + .5) * (1 - math.cos(t))) for t in np.linspace(0, 1.3, m)]; up = [h + .08 + 2.5 * math.sin(t) * r / 3.3 ** .7 / 1.2 for t in np.linspace(0, 1.3, m)]
        for a, b, za, zb in zip(rows, rows[1:], up, up[1:]):
            for i in range(len(u)):
                j = (i + 1) % len(u); B.quad((*a[i], za), (*a[j], za), (*b[j], zb), (*b[i], zb), 'seam', ROOF)
        B.face(Frame((0, 0, up[-1]), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in rows[-1]], (), 0, 'seam', ROOF)
        for t in (-.8, 0, .8) if r > 3 else (0,):
            f = Frame((X + r * math.cos(t), y + r * math.sin(t), 0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); o = rect(.85, 2.1, 0, 4.9); B.face(f, o, (), .06, 'glass', PANE)
            if B.fine(.3):
                B.slab(f, rect(1.5, 2.75, 0, 4.6), -.25, .16, 'lime', STONE, [o]); B.box(f, -1., 1., 7.4, 7.6, -.3, .3, 'lime', STONE); B.box(f, -.95, .95, 4.3, 4.6, -.3, .3, 'lime', STONE); B.slab(f, [(-1., 7.6), (1., 7.6), (0, 8.35)], -.3, .24, 'lime', STONE)
            if B.fine(.1):
                B.box(f, -.03, .03, 4.9, 7., 0, .1, 'lime', WHITE); [B.box(f, -.42, .42, 4.9 + .7 * k - .03, 4.9 + .7 * k + .03, 0, .09, 'lime', WHITE) for k in (1, 2)]
        if B.fine(.12) and r > 2.3:
            for s_ in (-1, 1):
                B.tube([(X + .1, y + s_ * (r + .35), h - .2), (X + .25, y + s_ * (r + .12), h - 1.), (X + .25, y + s_ * (r + .12), .4)], .09, 6, 'copper', ROOF)
    cx = (X0 + X1) / 2 + .8; drum(B, cx, 0, 3.2, H + 1.9, 5.6, 4.05, False)
    for sx in (-1, 1):
        for sy in (-1, 1):
            drum(B, cx + sx * 6.9, sy * 7.2, 2.45, H + .9, 4.1, 3.2, True)
    # the porch: three arches with glazed doors under one gable
    w = [(X0 - 6.4, -6.9), (X0, -6.9), (X0, 5.7), (X0 - 6.4, 5.7)]; h = 6.5; n = B.round(18, 6)
    f, l = wall(w[3], w[0]); holes = []
    for k in (-1, 0, 1):
        x = k * 3.5; o = arch(2.35, 3.15, x, 1.1, n); holes.append(o); B.sides(f, o, -.6, 0, 'lime', WHITE, True); B.face(f, o, (), -.6, 'glass', srgb('#3a3026')); g = lambda r, x=x: arc(r, 0, math.pi, n, x, 4.25)
        if B.fine(.3):
            B.hood(f, g(1.72), g(1.18), 0, .22, 'lime', STONE); B.slab(f, [(x - .28, 5.9), (x + .28, 5.9), (x, 6.35)], 0, .24, 'lime', STONE)
        if B.fine(.12):      # bronze leaves, bars in the arch
            B.box(f, x - 1.18, x + 1.18, 1.1, 2.3, -.6, -.5, 'wood', srgb('#5a4327')); [B.box(f, x + u - .07, x + u + .07, 1.1, 4.25, -.6, -.48, 'wood', srgb('#5a4327')) for u in (-1.1, -.55, 0, .55, 1.1)]; B.box(f, x - 1.18, x + 1.18, 4.15, 4.35, -.6, -.46, 'wood', srgb('#5a4327')); [B.beam(f(x, 4.3, -.54), f(x + 1.15 * math.cos(t), 4.3 + 1.1 * math.sin(t), -.54), .06, .06, 'wood', srgb('#5a4327')) for t in np.linspace(.4, math.pi - .4, 5)]
    slope = lambda out, up: [(-l / 2 - out, h + up), (l / 2 + out, h + up), (0, h + up + (l / 2 + out) * .5)]
    B.face(f, [(-l / 2, 0), (l / 2, 0), (l / 2, h), (0, h + l * .25), (-l / 2, h)], holes, 0, 'lime', WHITE)
    for x in (-5.8, -1.75, 1.75, 5.8):
        B.box(f, x - .42, x + .42, 1.1, 4.0, 0, .2, 'lime', WHITE); B.box(f, x - .55, x + .55, 4.0, 4.45, 0, .32, 'lime', STONE)
    for s_ in (-1, 1):
        B.beam(f(s_ * (l / 2 + .5), h - .2, .2), f(0, h + l * .25 + .08, .2), .3, .5, 'lime', STONE, up=tuple(f.z)); B.beam(f(s_ * (l / 2 + .4), h - 1.1, .06), f(0, h + l * .25 - .85, .06), .14, .16, 'lime', STONE, up=tuple(f.z))
        r = [f(s_ * (l / 2 + .75), h - .22, .75), f(0, h + l * .25 + .3, .75), f(0, h + l * .25 + .3, -6.4), f(s_ * (l / 2 + .75), h - .22, -6.4)]; r = r if s_ > 0 else r[::-1]; B.quad(*r[::-1], 'seam', ROOF); d = np.array((0, 0, -.14)); B.quad(*[v + d for v in r], 'seam', ROOF); a, b = (r[0], r[1]) if s_ > 0 else (r[2], r[3]); B.quad(a + d, b + d, b, a, 'seam', ROOF); a, b = (r[3], r[0]) if s_ > 0 else (r[3], r[0]); B.quad(a + d, b + d, b, a, 'seam', ROOF)
    for a, b in ((w[0], w[1]), (w[2], w[3])):
        g, m = wall(a, b); B.face(g, rect(m, h), [opening(B, g, 0, 2.6, 1.3, 2.4, WHITE, True, .35, .25, (2, 4))], 0, 'lime', WHITE); B.box(g, -m / 2, m / 2, 0, 1.1, 0, .2, 'ashlar', BASE); [B.box(g, x - .4, x + .4, 1.1, h - .6, 0, .18, 'lime', STONE) for x in (-m / 2 + .42, m / 2 - .42)]; B.box(g, -m / 2 - .2, m / 2, h - .6, h - .3, 0, .3, 'lime', STONE)
    for i in range(6):
        B.box(f, -l / 2 + .8, l / 2 - .8, 0, 1.08 - .18 * i, 0, 1.9 + .36 * i, 'ashlar', STONE)
    for s_ in (-1, 1):
        B.box(f, *sorted((s_ * (l / 2 - .8), s_ * (l / 2 + .9))), 0, 1.35, 0, 3.6, 'ashlar', BASE)
    for x, y in ((X0 - 10.6, -8.1), (X0 - 10.6, 6.9)):
        lantern(B, x, y, 4, 5.2)
    for e, n in ((-30.5, -77.), (-28., -52.), (-52., -74.), (22., -82.), (-4., -92.), (40., -93.)):      # the posts of the square, metres of the map from the palace
        e, n = e + 2.2, n + 64.4; lantern(B, e * .99158 + n * .12948, n * .99158 - e * .12948)
