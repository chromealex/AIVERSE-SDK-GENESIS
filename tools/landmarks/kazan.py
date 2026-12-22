"""The Kazan cathedral on Red Square, built anew in 1993 after the church of 1636. Plan from the map, where its heights are plainly rough; these are drawn after photographs, by eye. x to the altar."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, keel, rect, ring, srgb, wall
from russian import cross, onion, slit, tent

RED, WHITE, GREEN, GOLD, TILE = srgb('#b05f4f'), srgb('#d9d3c6'), srgb('#5f9584'), srgb('#e0b04a'), srgb('#33513a')
box4 = lambda x0, x1, y0, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def shell(B, f, w, h, deep, tip=.14, share=.62):
    """A broad white kokoshnik with a small red field, green tin over its back."""
    n = B.round(20, 6); o, m, i = keel(w, h, n, tip=tip), keel(w * .84, h * .84, n, tip=tip), keel(w * share, h * share, n, tip=tip); B.sides(f, o, -deep, .12, 'seam', GREEN, closed=False)
    B.hood(f, o, m, -.1, .12, 'plaster', WHITE); B.hood(f, m, i, -.2, 0, 'plaster', WHITE); B.face(f, i, (), -.2, 'plaster', RED)


def cube(B, p, z, bays, low=0., holes=True, icon=False):
    """Walls in bays: broad white pilasters, a red panel, a window in a white frame with a pointed head."""
    B.face(Frame((0, 0, z), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', GREEN)
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b); n = bays; s = l / n; cut = []
        for k in range(n):
            x = -l / 2 + (k + .5) * s; h = z - low
            if holes and not (icon and k == n // 2):
                o = arch(s * .2, h * .17, x, low + h * .4, B.round(10, 4)); cut.append(o); B.sides(f, o, -.35, 0, 'plaster', WHITE, True); B.face(f, o, (), -.35, 'glass', PANE); B.slab(f, [(x - s * .2, low + h * .3), (x + s * .2, low + h * .3), (x + s * .2, low + h * .68), (x, low + h * .84), (x - s * .2, low + h * .68)], 0, .1, 'plaster', WHITE, [o])
            elif icon and i in (0, 3):      # mosaics: only a field of colour in a frame
                o = arch(s * .42, h * .42, x, low + h * .24, B.round(12, 5)); B.slab(f, arch(s * .54, h * .42, x, low + h * .2, B.round(12, 5)), 0, .12, 'plaster', WHITE); B.face(f, o, (), .14, 'flowers', srgb('#7a6a3c')); B.globe(f(x, low + h * .62, .1), s * .11, 10, 'gold', GOLD)
        B.face(f, rect(l, z - low, 0, low), cut, 0, 'plaster', RED)
        for k in range(n + 1):
            w = min(.62, s * .2); x = min(max(-l / 2 + k * s, -l / 2 + w / 2), l / 2 - w / 2); B.box(f, x - w / 2, x + w / 2, low, z - .5, 0, .18, 'plaster', WHITE); B.box(f, x - w * .66, x + w * .66, z - .85, z - .5, 0, .3, 'plaster', WHITE)
        B.box(f, -l / 2 - .1, l / 2 + .1, z - .5, z - .1, 0, .2, 'plaster', WHITE); B.box(f, -l / 2 - .1, l / 2 + .1, low, low + .7, 0, .22, 'ashlar', WHITE)


def head(B, x, y, z, r, high, R, tall, stuff='gold', color=GOLD, onions=False):
    n = B.round(40, 10); at = (x, y); B.lathe(at, [(r + .2, z - .8), (r + .2, z + .2), (r, z + .3), (r, z + high - .8), (r + .12, z + high - .7), (r + .12, z + high - .5), (r + .3, z + high - .1), (r + .3, z + high), (r * .8, z + high + .1)], n, 'plaster', WHITE); m = 8
    for k in range(m):
        t = 2 * math.pi * (k + .5) / m; f = Frame((x + r * math.cos(t), y + r * math.sin(t), z), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); B.face(f, arch(r * .2, high * .36, 0, high * .22, B.round(8, 4)), (), .04, 'glass', PANE)
        if B.fine(.12):
            u = t + math.pi / m; g = Frame((x + r * math.cos(u), y + r * math.sin(u), z), (-math.sin(u), math.cos(u), 0), (0, 0, 1)); B.slab(g, arch(r * .2, high * .4, 0, high * .18, 8), -.05, .05, 'plaster', RED); B.lathe((x + (r + .05) * math.cos(t + .28), y + (r + .05) * math.sin(t + .28)), [(.07, z + .3), (.07, z + high - .7)], 6, 'plaster', WHITE)
    q = z + high
    if onions:
        a, b, _ = onion(R, None, B.round(30, 8)); B.lathe(at, [(a[0], q - .05)] + [(u, q + v) for u, v in zip(a, b)], n, stuff, color); q += b[-1]
    else:      # a helmet
        p = [(r + .1, 0), (1. * R, .1), (1.03 * R, .22), (1.0 * R, .42), (.9 * R, .7), (.7 * R, .95), (.45 * R, 1.13), (.22 * R, 1.27), (.09 * R, 1.42), (.04 * R, 1.55)]; B.lathe(at, [(u, q + (v if i == 0 else v * R * .92)) for i, (u, v) in enumerate(p)], n, stuff, color); q += 1.55 * R * .92
    cross(B, x, y, q + .12, tall, math.pi / 2)


def tiers(B, x0, x1, y0, y1, z, rows):
    """Rows of kokoshniks: (how many, how high, how far in)."""
    for n, high, inset in rows:
        q = [tuple(v) for v in grow(box4(x0, x1, y0, y1), -inset)]; B.prism(q, z - .4, z + high * .8, 'plaster', WHITE); B.moulding(q, [(-.3, z + high * .8), (-1.6, z + high * 1.02)], 'seam', GREEN)
        for a, b in zip(q, q[1:] + q[:1]):
            f, l = wall(a, b, z); s = l / n; [shell(B, f.move(-l / 2 + (k + .5) * s, 0, .3), s * 1.0, high, 1.3) for k in range(n)]
        z += high * .8
    return z


def apse(B, x, y, r, h):
    n = B.round(28, 10); p = [(x + r * math.cos(t), y + r * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, n + 1)]; B.prism([(x - .5, y - r)] + p + [(x - .5, y + r)], 0, h, 'plaster', RED, False); B.lathe((x, y), [(r, h - .8), (r + .2, h - .7), (r + .2, h - .3), (r + .4, h), (r * .5, h + 1.1), (.05, h + 1.6)], B.round(40, 16), 'seam', GREEN)
    for t in (-.8, 0, .8):
        f = Frame((x + r * math.cos(t), y + r * math.sin(t), 0), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); slit(B, f, .6, 1.5, h * .4, WHITE, -.04, bars=False)


def gallery(B, a, b, porch=None):
    """Broad arches with green lattices over a wall of white panels."""
    f, l = wall(a, b); n = max(1, int(round(l / 4.0))); s = l / n; holes = []
    for k in range(n):
        x = -l / 2 + (k + .5) * s
        if porch is not None and abs(x - porch) < 1.9:
            continue
        o = [(x - s * .37, 1.9), (x + s * .37, 1.9)] + [(x + s * .37 * math.cos(t), 2.8 + 1.05 * math.sin(t)) for t in np.linspace(0, math.pi, B.round(18, 6))]; holes.append(o); B.sides(f, o, -.5, 0, 'plaster', WHITE, True); B.face(f, o, (), -.5, 'glass', srgb('#22342c')); big = [(x + s * .46 * math.cos(t), 2.8 + 1.4 * math.sin(t)) for t in np.linspace(0, math.pi, B.round(18, 6))]; B.hood(f, big, o[2:], 0, .14, 'plaster', WHITE)
        if B.fine(.08):
            for u in np.linspace(-.3, .3, 9):
                B.box(f, x + u * s - .03, x + u * s + .03, 1.9, 2.8 + 1.05 * math.sqrt(max(1 - (u / .37) ** 2, 0)), -.42, -.38, 'iron', srgb('#6f7f3a'))
            for y in (2.3, 2.8, 3.3):
                B.box(f, x - s * .33, x + s * .33, y - .03, y + .03, -.42, -.38, 'iron', srgb('#6f7f3a'))
        if B.fine(.2):
            for u in (-.28, -.09, .1, .29):      # sunk squares under the window
                B.slab(f, rect(s * .16, .62, x + u * s, .95), 0, .1, 'plaster', WHITE); B.face(f, rect(s * .1, .4, x + u * s, 1.06), (), .12, 'plaster', RED)
    B.face(f, rect(l, 4.9), holes, 0, 'plaster', RED); B.box(f, -l / 2 - .2, l / 2 + .2, 0, .75, 0, .25, 'ashlar', WHITE); B.box(f, -l / 2 - .1, l / 2 + .1, 1.66, 1.82, 0, .16, 'plaster', WHITE); B.box(f, -l / 2 - .2, l / 2 + .2, 4.5, 4.7, 0, .3, 'plaster', WHITE); B.box(f, -l / 2 - .4, l / 2 + .4, 4.8, 4.95, 0, .55, 'seam', GREEN)
    for k in range(n + 1):
        x = min(max(-l / 2 + k * s, -l / 2 + .3), l / 2 - .3); B.box(f, x - .3, x + .3, .75, 4.5, 0, .2, 'plaster', WHITE)


def build(B):
    main = box4(-4.4, 7., -7.2, 3.4); cube(B, main, 9.2, 3, 4.6, icon=True); z = tiers(B, -4.4, 7., -7.2, 3.4, 9.1, ((3, 2.5, 0.), (2, 2.2, 1.), (3, 1.3, 2.3))); B.lathe((1.3, -1.9), [(3.6, z - .8), (2.5, z + .1), (2., z + .3)], B.round(24, 8), 'plaster', WHITE); head(B, 1.3, -1.9, z + .1, 1.85, 3.7, 2.35, 2.8)
    side = box4(1., 8.3, 3.4, 10.9); cube(B, side, 6.2, 3); z = tiers(B, 1., 8.3, 3.4, 10.9, 6.1, ((3, 1.8, 0.), (2, 1.5, .9))); head(B, 4.65, 7.15, z + .5, .85, 2.4, 1.15, 1.8, 'seam', GREEN, True)
    south = box4(1.7, 7., -12.8, -7.2); cube(B, south, 5.8, 2); z = tiers(B, 1.7, 7., -12.8, -7.2, 5.7, ((2, 1.7, 0.), (2, 1.2, .8))); head(B, 4.35, -10., z + .3, .75, 2.1, 1., 1.6, 'seam', GREEN, True)
    apse(B, 6.9, -1.9, 4.9, 6.2); apse(B, 8.2, 7.1, 3.4, 5.); apse(B, 6.9, -10., 2.5, 4.6)
    gallery(B, (-12.1, 7.), (-12.1, -12.8), 0.); gallery(B, (-12.1, -12.8), (1.7, -12.8)); gallery(B, (1., 7.), (-4.2, 7.))
    # Roofs of the gallery: from the wall of the church down to its three sides.
    A, C, D, E = (-12.6, -13.3, 4.95), (-12.6, 7.3, 4.95), (-4.3, 7.3, 6.7), (-4.3, -7.1, 6.7); B.quad(A, E, D, C, 'seam', GREEN); B.quad(A, (1.9, -13.3, 4.95), (1.9, -7.1, 6.7), E, 'seam', GREEN); B.quad((1.1, 7.2, 5.), (-4.4, 7.2, 5.), (-4.4, 3.3, 6.3), (1.1, 3.3, 6.3), 'seam', GREEN)
    # The porch with its gilded gable, and the steps.
    p = [(-13.5, -4.7), (-11.8, -4.7), (-11.8, -1.1), (-13.5, -1.1)]; f, l = wall(p[3], p[0]); o = arch(1.9, 1.9, 0, .8, B.round(16, 6)); B.face(f, rect(l, 4.4), [o], 0, 'plaster', RED); B.sides(f, o, -1.2, 0, 'plaster', WHITE, True); B.face(f, o, (), -1.2, 'wood', srgb('#38492f')); B.hood(f, arch(2.7, 1.9, 0, .8, B.round(16, 6))[2:], o[2:], 0, .14, 'plaster', WHITE); [B.box(f, u - .28, u + .28, .8, 4.4, 0, .22, 'plaster', WHITE) for u in (-1.5, 1.5)]
    for a, b in ((p[0], p[1]), (p[2], p[3])):
        g, w = wall(a, b); B.face(g, rect(w, 4.4), (), 0, 'plaster', RED)
    g = f.move(0, 4.4, .1); n = B.round(20, 8); k0, k1 = keel(4.1, 2.5, n, tip=.3), keel(3.5, 2.05, n, tip=.3); B.sides(g, k0, -5.5, .2, 'seam', GREEN, closed=False); B.hood(g, k0, k1, 0, .24, 'gold', GOLD); B.face(g, k1, (), 0, 'plaster', RED); B.slab(g, arch(.6, .55, 0, .35, 10), 0, .1, 'plaster', WHITE); B.face(g, arch(.42, .45, 0, .42, 10), (), .12, 'gold', GOLD)
    for i in range(5):
        B.prism(box4(-14.2 - .38 * i, -11.9, -5.4 - .3 * i, -.4 + .3 * i), 0, .8 - .16 * i, 'ashlar', srgb('#a8a196'))
    # The bell tower.
    t = box4(-10.8, -4.2, 7., 12.8); cube(B, t, 7.8, 2); c = (-7.5, 9.9); o = ring(8, 3., math.pi / 8, c); B.prism(o, 7.7, 11.8, 'plaster', RED); B.moulding(o, [(0, 7.8), (.25, 7.9), (.25, 8.3), (0, 8.4)], 'plaster', WHITE); B.moulding(o, [(0, 11.3), (.35, 11.6), (.35, 11.9), (0, 12.)], 'plaster', WHITE)
    for i in range(8):
        f, l = wall(o[i], o[(i + 1) % 8]); a = arch(1.2, 1.5, 0, 8.6, B.round(12, 4)); B.face(f, a, (), .03, 'wood', srgb('#1f1c1a')); B.hood(f, arc(.98, 0, math.pi, B.round(12, 4), 0, 10.1), arc(.6, 0, math.pi, B.round(12, 4), 0, 10.1), 0, .2, 'plaster', WHITE); [B.box(f, u - .2, u + .2, 8.4, 10.1, 0, .2, 'plaster', WHITE) for u in (-.85, .85)]; shell(B, f.move(0, 11.9, .3), l * .98, 1.5, .8)
        q, w = wall(*[tuple(np.array(c) + (np.array(v) - c) * .8) for v in (o[i], o[(i + 1) % 8])]); shell(B, q.move(0, 13., .3), w * .98, 1.1, .7)
    B.prism(ring(8, 2.4, math.pi / 8, c), 11.8, 13.2, 'plaster', WHITE); tent(B, 8, math.pi / 8, c, 2.45, .62, 13.1, 18.4, 'scales', TILE, (srgb('#9a8a4a'),), rib=.09)
    head(B, *c, 18.6, .6, 1.5, .95, 1.8)
