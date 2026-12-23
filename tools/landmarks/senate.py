"""The Senate Palace of the Kremlin (Kazakov, 1787) and the Arsenal behind the wall of Red Square: ochre walls, a white giant order, a dark dome over the round hall.
Plan from the map, heights and order after photographs. Metres east and north of the middle of the palace."""
import math

import numpy as np

from facade import PANE, hipped, many, opening
from gothic import shaft
from russian import fresh
from kit import Frame, arc, grow, rect, ring, srgb, wall

WALL, WHITE, STONE, ROOF, DOME, TIN = srgb('#c79a45'), srgb('#e6e1d3'), srgb('#b3ab9b'), srgb('#4d5a55'), srgb('#3f4d47'), srgb('#6e7a74')
AT = (-76., -52.)          # the middle in metres from 55.7537 37.6199
BAY = [(-19.4 + 7.2 * math.cos(t) - .6, -53. + 8.6 * math.sin(t)) for t in np.linspace(-1.3, 1.3, 7)]
OUT = [(-110.4, -139.8), (-104., -137.4), (-93.6, -128.), (-68.8, -106.8), (-54., -94.4), (-32.6, -76.2), (-20.6, -66.6)] + BAY + [(-21.6, -39.), (-32., -29.5), (-58., -5.4), (-66.4, 2.4), (-89.6, 23.7), (-104., 36.3), (-108., 35.6), (-120.7, 29.4), (-123., 25.), (-124.4, 9.6), (-125.6, -43.3), (-125.6, -56.5), (-126.8, -110.9), (-126.2, -129.), (-123.5, -131.7)]
COURTS = [[(-83.2, -99.5), (-85.6, -93.4), (-105.1, -82.), (-112.4, -84.7), (-113.1, -115.6), (-106.1, -119.)], [(-69.4, -25.2), (-64.1, -19.2), (-66.4, -16.8), (-108.1, -37.), (-108.4, -65.2), (-68.8, -87.7), (-65.4, -85.), (-71.1, -78.), (-60., -68.6), (-60., -34.)], [(-105.7, -8.7), (-100., -11.8), (-100.4, -17.1), (-82.5, -8.4), (-80.9, -4.4), (-103.7, 17.1), (-109.4, 14.4), (-110.1, -10.8)]]
ARSENAL = [(-311.4, -121.3), (-317.1, -136.1), (-310., -140.8), (-226., -128.), (-147., 90.), (-207.9, 150.5), (-210.9, 149.9)]
YARD = [(-251.6, -29.6), (-281.5, -112.6), (-243.2, -106.2), (-219.3, -41.), (-174.6, 83.), (-201.5, 109.9), (-235.1, 15.8)]


def ccw(p):
    q = np.asarray(p, float); a = np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]); return [tuple(v) for v in (q if a > 0 else q[::-1])]


def front(B, a, b, z, step=3.5, order=True, plain=False):
    """One wall: a rusticated ground floor, tall windows and small ones over them between white pilasters."""
    f, l = wall(a, b); n = max(1, int(round(l / step))) if l > 2.2 else 0; s = l / max(n, 1); holes = []
    rows = ((1.7, 2.1, 0, 0), (7.3, 3.3, .45, 0), (12.9, 1.7, 0, 0)) if not plain else ((2.2, 1.7, 0, 0), (10.4, 3.0, 0, 1))
    if B.detail < 3 and n:
        for y, h, head, r in rows:
            holes += [opening(B, f, -l / 2 + (k + .5) * s, y, 1.45, h, WHITE, bool(r), .34, .22, (2, 4 if h > 2 else 2), head=head) for k in range(n)]
    B.face(f, rect(l, z), holes, 0, 'plaster', WALL)
    if B.detail >= 3 and n:
        x = -l / 2 + (np.arange(n) + .5) * s - .72
        for y, h, _, _ in rows:
            many(B, f, x, y, 1.45, h, .03, 'glass', PANE)
    if n and B.fine(.35):      # white fields round the windows, bands between the storeys
        for y0, y1, d in ((0, .9, .22), (5.6, 6.1, .3), (6.1, 6.5, .16)) if not plain else ((0, 1.2, .3), (6.6, 7.1, .2)):
            B.box(f, -l / 2, l / 2, y0, y1, 0, d, 'plaster', WHITE)
        if order:
            for k in range(n + 1):
                x = min(max(-l / 2 + k * s, -l / 2 + .5), l / 2 - .5); B.box(f, x - .46, x + .46, 6.5, 16.2, 0, .3, 'plaster', WHITE); B.box(f, x - .6, x + .6, 6.5, 7.0, 0, .42, 'plaster', WHITE); B.box(f, x - .58, x + .58, 15.5, 16.2, 0, .46, 'plaster', WHITE)
                if B.fine(.12):
                    for j in (-1, 1):
                        B.beam(f(x + j * .5, 15.75, .1), f(x + j * .5, 15.75, .55), .3, .3, 'plaster', WHITE)
    if B.fine(.12) and n:      # courses of the ground floor, dentils of the cornice
        for y in np.arange(1.35, 5.4, .62) if order else ():
            for k in range(n + 1):
                u0 = -l / 2 + (k - .5) * s + .98; u1 = -l / 2 + (k + .5) * s - .98; B.box(f, max(u0, -l / 2), min(u1, l / 2), y, y + .54, 0, .09, 'plaster', WHITE) if min(u1, l / 2) - max(u0, -l / 2) > .2 else None
        m = int(l / .72); x = -l / 2 + (np.arange(m) + .5) * l / m
        for q in x:
            B.box(f, q - .17, q + .17, z - 1.55, z - 1.1, .2, .62, 'plaster', WHITE)
    if B.fine(.45):
        B.box(f, -l / 2, l / 2, 16.2, 17.1, 0, .32, 'plaster', WHITE) if order else None


def palace(B):
    p = ccw(OUT); z = 19.6
    for a, b in zip(p, p[1:] + p[:1]):
        front(B, a, b, z)
    B.moulding(p, [(0, z - 2.5), (.34, z - 2.4), (.34, z - 1.7), (.7, z - 1.1), (1.1, z - .9), (1.2, z - .2), (1.3, z), (0, z + .12)], 'plaster', WHITE)
    holes = [ccw(c) for c in COURTS]; top = z + 3.6; into = 6.5
    B.moulding(p, [(1.0, z + .1), (-into, top)], 'seam', ROOF); inner = [tuple(q) for q in grow(p, -into)]
    B.face(Frame((0, 0, top), (1, 0, 0), (0, 1, 0)), inner, holes, 0, 'seam', ROOF)
    for h in holes:      # the walls of the courts look inwards
        for a, b in zip(h, h[1:] + h[:1]):
            front(B, b, a, top, 4., False, True)
        B.face(Frame((0, 0, .1), (1, 0, 0), (0, 1, 0)), h, (), 0, 'rubble', srgb('#7c7972'))
    if B.fine(.3):      # chimneys and dormers along the ridge, the rail at the eaves
        for a, b in zip(p, p[1:] + p[:1]):
            f, l = wall(a, b)
            for k in range(int(l / 11)):
                g = f.move(-l / 2 + (k + .5) * l / int(l / 11), z + 1.6, -4.2); B.box(g, -.5, .5, 0, 3.2, -.8, .2, 'plaster', WHITE, True); B.box(g, -.62, .62, 3.2, 3.4, -.92, .32, 'seam', ROOF, True)
            if B.fine(.12):
                for y in (z + .55, z + 1.0):
                    B.beam(f(-l / 2, y, .6), f(l / 2, y, .6), .04, .04, 'iron', srgb('#2c3231'))
                for x in np.arange(-l / 2, l / 2, 2.4):
                    B.beam(f(x, z + .05, .6), f(x, z + 1.0, .6), .04, .04, 'iron', srgb('#2c3231'))
    c = (-45.2, -52.2); r = 13.4; n = B.round(64, 16)      # the drum of the round hall with its columns, and the dome
    B.lathe(c, [(r, z - 1), (r, 25.6)], n, 'plaster', WALL); B.lathe(c, [(r + .9, z + 2.6), (r + .9, 21.8), (r, 22.0)], n, 'plaster', WHITE)
    for k in range(24):
        t = 2 * math.pi * k / 24
        if B.fine(.5):
            B.lathe((c[0] + (r + .35) * math.cos(t), c[1] + (r + .35) * math.sin(t)), [(.42, 21.8), (.36, 22.1), (.33, 25.), (.46, 25.4)], B.round(10, 5), 'plaster', WHITE)
            f = Frame((c[0] + r * math.cos(t + .131), c[1] + r * math.sin(t + .131), 0), (-math.sin(t + .131), math.cos(t + .131), 0), (0, 0, 1)); B.box(f, -.62, .62, 22.5, 24.7, 0, .06, 'glass', PANE)
    B.lathe(c, [(r + .5, 25.4), (r + .6, 26.2), (r + 1.3, 26.6), (r + 1.3, 27.), (r + .2, 27.1), (r + .1, 28.3), (r - .3, 28.4)], n, 'plaster', WHITE)
    B.lathe(c, [((r - .4) * math.cos(t), 28.3 + 10.4 * math.sin(t)) for t in np.linspace(0, 1.44, B.round(18, 7))], n, 'seam', DOME)
    if B.fine(.12):
        for k in range(32):
            t = 2 * math.pi * k / 32; B.tube([(c[0] + (r - .36) * math.cos(u) * math.cos(t), c[1] + (r - .36) * math.cos(u) * math.sin(t), 28.32 + 10.44 * math.sin(u)) for u in np.linspace(0, 1.4, 14)], .05, 4, 'seam', DOME)
    B.lathe(c, [(2.6, 38.3), (2.6, 38.9), (2.2, 39.), (2.2, 40.2), (2.5, 40.4), (1.2, 41.2), (.3, 41.6), (.12, 41.8), (.09, 49.5), (.2, 49.7), (.02, 50.)], B.round(20, 8), 'plaster', WHITE)
    if B.fine(.3):      # the rail round the foot of the staff, the flag
        for k in range(16):
            t = 2 * math.pi * k / 16; B.beam((c[0] + 2.4 * math.cos(t), c[1] + 2.4 * math.sin(t), 40.3), (c[0] + 2.4 * math.cos(t), c[1] + 2.4 * math.sin(t), 41.3), .05, .05, 'iron', srgb('#2c3231'))
    flag = [[(c[0] + .1 + .30 * i, c[1] + .22 * math.sin(i * .9) * min(1, i / 3), 46.3 + 1.0 * j - .02 * i * i) for i in range(12)] for j in range(4)]
    for j, k in enumerate(('#a02a2a', '#2f4a8c', '#e4e2dc')):
        P = np.array([flag[j], flag[j + 1]]); U = np.stack(np.meshgrid(np.arange(12) * .3, [0., 1.]), -1); B.grid(P, U, 'paint', srgb(k)); B.grid(P[:, ::-1] + (0, 0, 0), U, 'paint', srgb(k))
    w = (-118., -50.6); B.lathe(w, [(8.6, z), (8.6, 24.6), (9.4, 25.), (9.4, 25.4), (8.4, 25.5)], B.round(40, 12), 'plaster', WHITE); B.lathe(w, [(8.4 * math.cos(t), 25.4 + 5.2 * math.sin(t)) for t in np.linspace(0, 1.5, 9)], B.round(40, 12), 'seam', DOME)


def arsenal(B):
    p = ccw(ARSENAL); z = 17.6
    for a, b in zip(p, p[1:] + p[:1]):
        front(B, a, b, z, 9.2, False, True)
    B.moulding(p, [(0, z - 1.4), (.3, z - 1.3), (.4, z - .7), (.9, z - .4), (1., z), (0, z + .1)], 'plaster', WHITE); B.moulding(p, [(.8, z + .05), (-9., z + 4.6)], 'seam', TIN)
    q = [tuple(v) for v in grow(p, -9.)]; h = ccw(YARD); B.face(Frame((0, 0, z + 4.6), (1, 0, 0), (0, 1, 0)), q, (h,), 0, 'seam', TIN)
    for a, b in zip(h, h[1:] + h[:1]):      # the court, its walls look inwards
        front(B, b, a, z + 4.5, 9.2, False, True)


def build(B):
    fresh(B)
    B.shift = (-AT[0], -AT[1], 0.); B.foot = 6.
    palace(B); arsenal(B)
