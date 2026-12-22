"""The Dome of the Invalides, 1706, by Hardouin-Mansart, 107 m, and the church of Saint-Louis behind it. Plans and most heights from the map, orders and gold after photographs.
x to the north (the river), minus x is the front."""
import math

import numpy as np

from facade import *
from gothic import pitched, shaft
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

STONE, PALE, LEAD, GOLD, SLATE = srgb('#c8b995'), srgb('#d5c9aa'), srgb('#6f777c'), srgb('#e2b049'), srgb('#59616a')


def order(B, f, l, y0, y1, n, r=.62, columns=False, edge=0.):
    for k in range(n):
        x = -l / 2 + edge + (l - 2 * edge) * (k + .5) / n
        if columns:
            shaft(B, f, x, y0, y1, r, r * 1.6, PALE, 'ashlar')
        elif B.fine(.4):
            B.box(f, x - r, x + r, y0, y1 - 1.4, 0, .3, 'ashlar', PALE); B.box(f, x - r * 1.3, x + r * 1.3, y1 - 1.4, y1, 0, .5, 'plaster', PALE)


def body(B):
    a = 25.3; q = [(-a, -a), (a, -a), (a, a), (-a, a)]
    for i in range(4):
        f, l = wall(q[i], q[(i + 1) % 4]); holes = []
        for x in (-20.6, -13.6, 13.6, 20.6) if i != 1 else (-20.6, 20.6):
            holes.append(opening(B, f, x, 4., 2.4, 5.4, PALE, True, .7, .4, (3, 5), 'ashlar')); holes.append(opening(B, f, x, 17.6, 2.3, 4.6, PALE, True, .6, .35, (3, 5), 'ashlar', head=.8))
        B.face(f, rect(l, 26.6), holes, 0, 'ashlar', STONE); B.box(f, -l / 2 - .2, l / 2 + .2, 0, 1.6, 0, .4, 'ashlar', PALE); B.box(f, -l / 2 - .3, l / 2 + .3, 12.6, 13.4, 0, .6, 'plaster', PALE); B.box(f, -l / 2 - .3, l / 2 + .3, 13.4, 14.4, 0, .9, 'plaster', PALE)
        for y0, y1 in ((1.6, 12.6), (14.4, 24.6)):
            order(B, f, l, y0, y1, 8)
        B.box(f, -l / 2 - .3, l / 2 + .3, 24.6, 25.6, 0, .6, 'plaster', PALE); B.box(f, -l / 2 - .3, l / 2 + .3, 25.6, 26.6, 0, 1.1, 'plaster', PALE)
        if B.fine(.3):      # balustrade
            for x in np.arange(-l / 2 + .5, l / 2, .55):
                g = f(x, 0, -.2); B.lathe(g[:2], [(.12, 26.6), (.2, 27.), (.08, 27.6), (.14, 27.9)], 6, 'plaster', PALE)
        B.box(f, -l / 2, l / 2, 27.9, 28.25, -.5, .1, 'plaster', PALE, True)
        # A part that comes forward with its gable; on the south side the great front of two orders.
        w, deep = (13.4, 6.4) if i == 3 else (16.4, 3.4); g = f.move(0, 0, deep); o = [opening(B, g, 0, 1.6 if i == 3 else 3., 3.4, 7., PALE, True, .9, .5, (3, 5), 'ashlar'), opening(B, g, 0, 16.4, 3., 5.6, PALE, True, .8, .4, (3, 5), 'ashlar')]; B.face(g, rect(w, 26.6), o, 0, 'ashlar', STONE)
        for s in (-1, 1):
            B.quad(*((g(w / 2, 0), f(w / 2, 0), f(w / 2, 26.6), g(w / 2, 26.6)) if s > 0 else (f(-w / 2, 0), g(-w / 2, 0), g(-w / 2, 26.6), f(-w / 2, 26.6))), 'ashlar', STONE)
        for y0, y1 in ((1.6, 12.6), (14.4, 24.6)):
            order(B, g, w, y0, y1, 6 if i == 3 else 4, .55, True)
            B.box(g, -w / 2 - .3, w / 2 + .3, y1, y1 + 1.8, -deep, 1.9, 'plaster', PALE)
        B.slab(g, [(-w / 2 - .6, 26.4), (w / 2 + .6, 26.4), (0, 31.6)], -deep - 3., 2.1, 'plaster', PALE); B.slab(g, [(-w / 2 + 1., 26.9), (w / 2 - 1., 26.9), (0, 30.7)], 2., 2.14, 'ashlar', STONE)
        if i == 3 and B.fine(.4):
            [B.box(g, -w / 2 - 2 - k * .4, w / 2 + 2 + k * .4, 0, 1.6 - k * .26, 0, 3. + k * .5, 'ashlar', PALE) for k in range(6)]
    B.face(Frame((0, 0, 26.7), (1, 0, 0), (0, 1, 0)), q, (), 0, 'seam', LEAD); B.lathe((0, 0), [(18.6, 26.6), (18.6, 28.2), (17.2, 31.2)], B.round(48, 16), 'seam', LEAD)


def drum(B):
    n = B.round(96, 24); B.lathe((0, 0), [(17., 31.), (17., 34.4), (16.6, 34.6), (14.6, 34.7), (14.6, 45.), (16.6, 45.2), (16.9, 46.4), (16.9, 47.), (14.4, 47.3), (14.4, 54.4), (15.2, 54.8), (15.4, 55.8), (15.4, 56.2), (14.2, 56.5)], n, 'ashlar', STONE)
    for k in range(12):
        t = 2 * math.pi * (k + .5) / 12; e = (math.cos(t), math.sin(t)); f = Frame((14.6 * e[0], 14.6 * e[1], 0), (-e[1], e[0], 0), (0, 0, 1)); o = arch(2.9, 6.4, 0, 36., B.round(14, 5)); B.face(f, o, (), .06, 'glass', PANE); B.slab(f, rect(4., 9.6, 0, 35.2), -.6, .22, 'plaster', PALE, [o]); up = Frame((14.4 * e[0], 14.4 * e[1], 0), f.x, f.y); u = arch(2.1, 3., 0, 48.8, B.round(12, 4)); B.face(up, u, (), .06, 'glass', PANE); B.slab(up, rect(3., 5.2, 0, 48.2), -.5, .2, 'plaster', PALE, [u])
        if B.fine(.12):
            for y in np.arange(37., 43.5, 1.1):
                B.box(f, -1.4, 1.4, y, y + .07, .06, .12, 'paint', PALE)
        a = 2 * math.pi * k / 12
        for d in (-.055, .055):      # columns in pairs
            c = (15.75 * math.cos(a + d), 15.75 * math.sin(a + d)); r = .58; B.lathe(c, [(r * 1.4, 34.6), (r * 1.4, 35.1), (r, 35.5), (r * .92, 43.6), (r * 1.1, 43.8), (r * 1.6, 45.1)], B.round(12, 5), 'ashlar', PALE)
        g = Frame((14.4 * math.cos(a), 14.4 * math.sin(a), 0), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); B.slab(Frame(g(0, 0, 0), (math.cos(a), math.sin(a), 0), (0, 0, 1)), [(0, 47.), (2.3, 47.), (1.9, 49.), (.9, 51.), (.5, 54.), (0, 54.4)], -.7, .7, 'ashlar', PALE); B.face(Frame(g(0, 0, 0), (-math.cos(a), -math.sin(a), 0), (0, 0, 1)), [(-x, y) for x, y in [(0, 47.), (2.3, 47.), (1.9, 49.), (.9, 51.), (.5, 54.), (0, 54.4)]], (), .7, 'ashlar', PALE)
        if B.fine(.4):
            B.lathe((15. * math.cos(a), 15. * math.sin(a)), [(.45, 56.2), (.45, 57.), (.2, 57.2), (.5, 58.), (.15, 58.7), (0, 59.2)], B.round(10, 5), 'plaster', PALE)


def dome(B):
    R, z = 14.1, 56.4; high = 21.5; T = np.linspace(0, 1.36, B.round(28, 7)); r = lambda t: R * math.cos(t) ** .92; h = lambda t: z + high * math.sin(t); n = B.round(96, 24)
    B.lathe((0, 0), [(r(t), h(t)) for t in T], n, 'lead', LEAD)
    for k in range(12):
        a = 2 * math.pi * k / 12; e = np.array((math.cos(a), math.sin(a), 0)); s = np.array((-e[1], e[0], 0)); m = len(T)
        for i in range(m - 1):      # gilded ribs, narrower towards the top
            q = []
            for t, d in ((T[i], -1), (T[i], 1), (T[i + 1], 1), (T[i + 1], -1)):
                q.append(e * (r(t) + .32) + s * d * (.95 * math.cos(t) + .22) + (0, 0, h(t) + .12))
            B.quad(*q, 'gold', GOLD); down = e * .45
            B.quad(q[1] - down, q[2] - down, q[2], q[1], 'gold', GOLD) if False else B.quad(q[1], q[1] - down, q[2] - down, q[2], 'gold', GOLD); B.quad(q[0] - down, q[0], q[3], q[3] - down, 'gold', GOLD)
        a += math.pi / 12; e = np.array((math.cos(a), math.sin(a), 0)); s = np.array((-e[1], e[0], 0))
        def leaf(t, d, out=.22):
            v = e * r(t) + s * d; l = np.hypot(v[0], v[1]); v = v * (r(t) + out) / l; v[2] = h(t) + out * .4; return v
        for t0, t1, w0, w1 in ((.1, .16, 2.1, 2.1), (.18, .5, 1.5, 1.9), (.5, .62, 1.9, .5), (.66, .74, .9, .7), (.76, 1.1, .5, .3)):      # trophies of arms: their gilded mass
            B.quad(leaf(t0, -w0), leaf(t0, w0), leaf(t1, w1), leaf(t1, -w1), 'gold', GOLD)
        if B.fine(.3):
            for t, d, u in ((.26, 0, .75), (.36, -.8, .5), (.36, .8, .5), (.45, 0, .6), (.56, 0, .4), (.9, 0, .25)):
                B.globe(leaf(t, d, .25), u, B.round(12, 6), 'gold', GOLD)
            c = leaf(.045, 0, .3); B.globe(c, .55, 10, 'gold', GOLD)
    top = h(T[-1]); B.lathe((0, 0), [(r(T[-1]) + .3, top - .3), (4.1, top), (4.1, top + .8), (3., top + 1.)], B.round(32, 10), 'gold', GOLD); z = top + 1.
    B.lathe((0, 0), [(1.9, z), (1.9, z + 7.4)], B.round(24, 8), 'glass', PANE)      # the lantern
    for k in range(8):
        a = math.pi * k / 4 + math.pi / 8; B.lathe((2.6 * math.cos(a), 2.6 * math.sin(a)), [(.42, z), (.3, z + .5), (.28, z + 6.4), (.5, z + 7.2)], B.round(10, 5), 'gold', GOLD)
    B.lathe((0, 0), [(3.1, z + 7.2), (3.4, z + 7.6), (3.4, z + 8.1), (2.5, z + 8.4), (2.2, z + 9.6), (1.5, z + 11.2), (.75, z + 13.), (.35, z + 17.), (.12, z + 21.)], B.round(24, 8), 'gold', GOLD); t = z + 21.; B.globe((0, 0, t + .3), .5, B.round(14, 6), 'gold', GOLD); B.beam((0, 0, t), (0, 0, 107.), .16, .16, 'gold', GOLD); B.beam((0, -.9, 105.6), (0, .9, 105.6), .16, .16, 'gold', GOLD)


def saint_louis(B):
    x0, x1, c = 42.8, 103.3, .1
    for s in (-1, 1):
        for y, z0, z1, n, w, h in ((12.5, 0, 15., 9, 2.2, 4.6), (7.6, 15., 25.8, 9, 2.2, 4.)):
            a, b = (x0, c + s * y), (x1, c + s * y); f, l = wall(a, b) if s < 0 else wall(b, a); st = l / n; holes = [opening(B, f, -l / 2 + (k + .5) * st, z0 + (4.2 if z0 == 0 else 3.4), w, h, PALE, True, .6, .3, (3, 5), 'ashlar') for k in range(n)]; B.face(f, rect(l, z1 - z0, 0, z0), holes, 0, 'ashlar', STONE); B.box(f, -l / 2, l / 2, z1 - .9, z1, 0, .7, 'plaster', PALE); order(B, f, l, z0, z1 - .9, n + 1, .45, edge=-st / 2 + .5)
        B.quad(*([(x0, c - 12.9, 15.), (x1, c - 12.9, 15.), (x1, c - 7.5, 17.6), (x0, c - 7.5, 17.6)] if s < 0 else [(x1, c + 12.9, 15.), (x0, c + 12.9, 15.), (x0, c + 7.5, 17.6), (x1, c + 7.5, 17.6)]), 'scales', SLATE)
    pitched(B, (x0, c), (x1, c), 8., 25.8, 35.6, SLATE, 'scales', False)
    for x, s in ((x0, -1), (x1, 1)):
        f, l = wall((x, c - 12.5), (x, c + 12.5)) if s > 0 else wall((x, c + 12.5), (x, c - 12.5)); B.face(f, [(-12.5, 0), (12.5, 0), (12.5, 15), (7.6, 17.5), (7.6, 25.8), (0, 35.5), (-7.6, 25.8), (-7.6, 17.5), (-12.5, 15)], (), 0, 'ashlar', STONE)
    n = B.round(24, 10); B.lathe((34., -.5), [(7.6, 0), (7.6, 28.), (8.1, 28.4), (8.1, 29.6), (6.2, 33.), (3., 35.4), (0, 36.)], n * 2, 'ashlar', STONE)
    B.prism([(25.2, -8.), (43.5, -8.), (43.5, 7.5), (25.2, 7.5)], 0, 26., 'ashlar', STONE)


def build(B):
    B.foot = 4.; body(B); drum(B); dome(B); saint_louis(B)
