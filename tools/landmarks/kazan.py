"""The Kazan cathedral on Red Square, built anew in 1993 after the church of 1636. Plan from the map, where its heights are plainly rough; these are drawn after photographs, by eye. x to the altar."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall
from russian import cross, kokoshnik, onion, slit, tent

RED, WHITE, GREEN, GOLD, TILE = srgb('#b66a57'), srgb('#e8e2d4'), srgb('#41705a'), srgb('#e0b04a'), srgb('#4c7f66')
box4 = lambda x0, x1, y0, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def cube(B, p, z, tiers, step=2.6):
    B.face(Frame((0, 0, z), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', GREEN)
    for a, b in zip(p, p[1:] + p[:1]):
        f, l = wall(a, b); n = max(1, int(round(l / step))); s = l / n; holes = [slit(B, f.move(-l / 2 + (k + .5) * s), min(.85, s * .34), h, y, WHITE, .4) for k in range(n) for y, h in tiers]; holes = [[(u + (-l / 2 + (i // len(tiers) + .5) * s), v) for u, v in o] for i, o in enumerate(holes)]; B.face(f, rect(l, z), holes, 0, 'plaster', RED); B.box(f, -l / 2 - .1, l / 2 + .1, 0, .8, 0, .16, 'ashlar', WHITE); B.box(f, -l / 2 - .1, l / 2 + .1, z - .6, z - .2, 0, .25, 'plaster', WHITE); B.box(f, -l / 2 - .1, l / 2 + .1, z - .2, z, 0, .4, 'plaster', RED)
        for k in range(n + 1):
            x = min(max(-l / 2 + k * s, -l / 2 + .22), l / 2 - .22); B.box(f, x - .2, x + .2, .8, z - .6, 0, .16, 'plaster', WHITE)
        if B.fine(.2):
            for x in np.arange(-l / 2 + .3, l / 2 - .1, .5):
                B.box(f, x - .12, x + .12, z - 1.05, z - .75, 0, .1, 'plaster', WHITE)


def head(B, x, y, z, r, high, R, stuff, color, tall):
    n = B.round(32, 8); at = (x, y); B.lathe(at, [(r + .15, z - .6), (r + .15, z + .2), (r, z + .3), (r, z + high - .5), (r + .2, z + high - .4), (r + .2, z + high - .1), (r + .3, z + high), (r * .8, z + high + .2)], n, 'plaster', WHITE); m = 8
    for k in range(m):
        t = 2 * math.pi * (k + .5) / m; f = Frame((x + r * math.cos(t), y + r * math.sin(t), z), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); B.face(f, arch(r * .24, high * .4, 0, high * .22, B.round(8, 4)), (), .03, 'glass', PANE)
        if B.fine(.2):
            B.hood(f, arc(r * .36, 0, math.pi, 8, 0, high * .68), arc(r * .26, 0, math.pi, 8, 0, high * .68), 0, .1, 'plaster', RED)
    a, b, _ = onion(R, None, B.round(36, 8)); q = z + high + .15; B.lathe(at, [(a[0], q - .05)] + [(u, q + v) for u, v in zip(a, b)], n, stuff, color); cross(B, x, y, q + b[-1] + .15, tall, math.pi / 2)


def tiers(B, x0, x1, y0, y1, z, rows, n, high):
    """Kokoshniks in rows that step back like the scales of a cone."""
    for i in range(rows):
        p = box4(x0, x1, y0, y1); c = np.mean(p, 0); q = [tuple(c + (np.array(v) - c) * (1 - .17 * i)) for v in p]; m = n - (i & 1); B.prism(q, z - .3, z + high * .55, 'plaster', RED)
        for a, b in zip(q, q[1:] + q[:1]):
            f, l = wall(a, b, z); s = l / m; [kokoshnik(B, f.move(-l / 2 + (k + .5) * s, 0, .12), s * .98, high, .9, 'white', GREEN, .25) for k in range(m)]
        z += high * .78
    return z


def apse(B, x, y, r, h):
    n = B.round(28, 10); p = [(x + r * math.cos(t), y + r * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, n + 1)]; B.prism([(x - .5, y - r)] + p + [(x - .5, y + r)], 0, h, 'plaster', RED, False); B.lathe((x, y), [(r, h - .8), (r + .2, h - .7), (r + .2, h - .3), (r + .4, h), (r * .5, h + 1.1), (.05, h + 1.6)], B.round(40, 16), 'seam', GREEN)
    for t in (-.8, 0, .8):
        f = Frame((x + r * math.cos(t), y + r * math.sin(t), 0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); slit(B, f, .6, 1.5, h * .4, WHITE, -.04, bars=False)


def build(B):
    main = box4(-4.4, 7., -7.2, 3.4); cube(B, main, 10., ((3.2, 1.8), (6.6, 1.7)), 2.8); z = tiers(B, -4.2, 6.8, -7., 3.2, 10., 3, 4, 2.5); B.lathe((1.3, -1.9), [(4.2, z - 1.), (2.6, z + .4), (1.9, z + .9)], B.round(24, 8), 'seam', GREEN); head(B, 1.3, -1.9, z + .8, 1.95, 3.9, 2.5, 'gold', GOLD, 3.)
    side = box4(1., 8.3, 3.4, 10.9); cube(B, side, 6.4, ((2.4, 1.9),), 2.4); z = tiers(B, 1.3, 7.9, 4., 10.5, 6.4, 2, 3, 1.7); head(B, 4.6, 7.1, z + .1, 1., 2.6, 1.4, 'scales', TILE, 1.9)
    south = box4(1.7, 7., -12.8, -7.2); cube(B, south, 5.8, ((2.2, 1.7),), 2.4); z = tiers(B, 2., 6.7, -12.5, -7.5, 5.8, 2, 3, 1.4); head(B, 4.35, -10., z + .1, .8, 2.2, 1.15, 'scales', TILE, 1.7)
    apse(B, 6.9, -1.9, 4.9, 6.2); apse(B, 8.2, 7.1, 3.4, 5.); apse(B, 6.9, -10., 2.5, 4.6)
    # The gallery on three sides: arches on thick little pillars.
    for a, b in (((-12.1, 7.), (-12.1, -12.8)), ((-12.1, -12.8), (1.7, -12.8)), ((1., 7.), (-4.2, 7.))):
        f, l = wall(a, b); n = max(1, int(round(l / 2.5))); s = l / n; holes = [arch(s * .56, 1.7, -l / 2 + (k + .5) * s, .9, B.round(12, 4)) for k in range(n)]; B.face(f, rect(l, 5.), holes, 0, 'plaster', RED)
        for k, o in enumerate(holes):
            B.sides(f, o, -.6, 0, 'plaster', WHITE, True); B.face(f, o, (), -.6, 'glass', PANE); x = -l / 2 + (k + .5) * s; B.hood(f, arc(s * .38, 0, math.pi, B.round(12, 4), x, 2.6), arc(s * .28, 0, math.pi, B.round(12, 4), x, 2.6), 0, .16, 'plaster', WHITE)
        for k in range(n + 1):
            x = min(max(-l / 2 + k * s, -l / 2 + .25), l / 2 - .25); q = f(x, 0, .12); B.lathe(q[:2], [(.34, 0), (.34, .5), (.2, .7), (.36, 1.5), (.2, 2.3), (.3, 2.6), (.3, 2.9), (0, 2.95)], B.round(12, 5), 'plaster', WHITE)
        B.box(f, -l / 2 - .1, l / 2 + .1, 4.3, 4.7, 0, .3, 'plaster', WHITE)
    B.quad((-12.5, -13.1, 5.), (-4.3, -13.1, 6.6), (-4.3, 7.2, 6.6), (-12.5, 7.2, 5.), 'seam', GREEN); B.face(Frame((0, -13.1, 0), (1, 0, 0), (0, 0, 1)), [(-12.5, 4.9), (-4.3, 4.9), (-4.3, 6.6)], (), 0, 'plaster', RED); B.quad((-4.4, -13.1, 5.), (1.9, -13.1, 5.), (1.9, -7.1, 6.4), (-4.4, -7.1, 6.4), 'seam', GREEN); B.quad((1.1, 7.2, 5.), (-4.4, 7.2, 5.), (-4.4, 3.3, 6.3), (1.1, 3.3, 6.3), 'seam', GREEN)
    p = [(-12.4, -4.), (-10.4, -4.), (-10.4, .4), (-12.4, .4)]; B.prism(p, 4.6, 5.6, 'plaster', RED); f = Frame((-12.4, -1.8, 5.5), (0, -1, 0), (0, 0, 1)); kokoshnik(B, f, 4.2, 2.6, 5., 'white', GREEN, .2)
    # The bell tower.
    t = box4(-10.8, -4.2, 7., 12.8); cube(B, t, 7.6, ((3.2, 1.8),), 2.9); c = (-7.5, 9.9); o = ring(8, 3., math.pi / 8, c); B.prism(o, 7.6, 12.6, 'plaster', RED); B.moulding(o, [(0, 8.4), (.2, 8.5), (.2, 8.9), (0, 9.)], 'plaster', WHITE); B.moulding(o, [(0, 12.1), (.35, 12.4), (.35, 12.7), (0, 12.8)], 'plaster', WHITE)
    for i in range(8):
        f, l = wall(o[i], o[(i + 1) % 8]); a = arch(1.25, 1.7, 0, 9.3, B.round(12, 4)); B.face(f, a, (), .03, 'wood', srgb('#2d2622')); B.hood(f, arc(.85, 0, math.pi, B.round(12, 4), 0, 11.), arc(.62, 0, math.pi, B.round(12, 4), 0, 11.), 0, .16, 'plaster', WHITE); kokoshnik(B, f.move(0, 12.7, .1), l * .95, 1.1, .8, 'white', GREEN)
    tent(B, 8, math.pi / 8, c, 3.05, .75, 12.8, 20.4, 'plaster', RED, (WHITE,))
    if B.fine(.3):
        for i in range(0, 8, 2):      # dormers of the tent
            t = i * math.pi / 4; f = Frame((c[0] + 2.45 * math.cos(t), c[1] + 2.45 * math.sin(t), 14.3), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); B.slab(f, arch(.8, .8, 0, 0, 8), -1., 0, 'plaster', WHITE); B.face(f, arch(.45, .6, 0, .15, 8), (), .03, 'glass', PANE)
    head(B, *c, 20.4, .7, 1.4, 1.05, 'gold', GOLD, 1.8)
