"""The Kazan cathedral on Red Square, built anew in 1993 after the church of 1636. Plan from the map, where its heights are plainly rough; these are drawn after photographs, by eye. x to the altar."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, keel, rect, ring, srgb, wall
from gum import icon
from russian import fresh, cross, onion, slit, tent

RED, WHITE, GREEN, GOLD, TILE = srgb('#b4604d'), srgb('#d9d3c6'), srgb('#557f73'), srgb('#e0b04a'), srgb('#33513a')
box4 = lambda x0, x1, y0, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def shell(B, f, w, h, deep, tip=.13, share=.56):
    """A broad white kokoshnik in three steps round a small red field, green tin over its back."""
    n = B.round(24, 6); e = [keel(w * k, h * (.1 + .9 * k), n, tip=tip) for k in (1., .88, .76, share)]; tin = keel(w * 1.03, h * 1.04, n, tip=tip); B.sides(f, tin, -deep, .16, 'seam', GREEN, closed=False)
    if B.fine(.1):
        B.hood(f, tin, e[0], .1, .16, 'seam', GREEN)
    [B.hood(f, o, i, -.22, z, 'plaster', WHITE) for o, i, z in (zip(e, e[1:], (.12, .04, -.05)) if B.fine(.1) else ((e[0], e[3], .06),))]; B.face(f, e[3], (), -.2, 'plaster', RED)


def pillar(B, f, x, w, y0, y1):
    """A white pilaster with a sunk red field and a head of three plates."""
    B.slab(f, rect(w, y1 - y0, x, y0), 0, .2, 'plaster', WHITE, [rect(w * .5, y1 - y0 - 1.15, x, y0 + .45)] if B.fine(.2) else ()); B.face(f, rect(w * .5, y1 - y0 - 1.15, x, y0 + .45), (), .06, 'plaster', RED)
    if B.fine(.12):
        B.sides(f, rect(w * .5, y1 - y0 - 1.15, x, y0 + .45), .06, .2, 'plaster', WHITE, True)
    for k in range(3) if B.fine(.12) else (2,):
        B.box(f, x - w * (.52 + .05 * k), x + w * (.52 + .05 * k), y1 - .42 + .14 * k, y1 - .28 + .14 * k, 0, .24 + .06 * k, 'plaster', WHITE)


def window(B, f, x, y, w, h, z=0., deep=.3):
    """An arched window in a stepped white case under a little gable."""
    o = arch(w, h - w / 2, x, y, B.round(12, 4)); W = w * 1.05; case = [(x - W, y - .3), (x + W, y - .3), (x + W, y + h + .35), (x, y + h + .35 + W * .95), (x - W, y + h + .35)]
    B.slab(f, case, z, z + .16, 'plaster', WHITE, [o]); B.sides(f, o, z - deep, z + .16, 'plaster', WHITE, True); B.face(f, o, (), z - deep, 'glass', PANE)
    if B.fine(.12):
        for a, b in ((case[1], case[2]), (case[2], case[3]), (case[3], case[4]), (case[4], case[0]), (case[0], case[1])):
            B.beam(f(*a, z + .2), f(*b, z + .2), .13, .1, 'plaster', WHITE, up=f.z)
        B.box(f, x - W, x + W, y + h + .28, y + h + .38, z, z + .24, 'plaster', WHITE); [B.box(f, x + u * w - .02, x + u * w + .02, y, y + h - .1, z - deep + .06, z - deep + .1, 'iron', srgb('#2a2c2a')) for u in (-.25, 0, .25)]; [B.box(f, x - w / 2, x + w / 2, y + v * h - .02, y + v * h + .02, z - deep + .06, z - deep + .1, 'iron', srgb('#2a2c2a')) for v in (.25, .5, .75)]


def mosaic(B, f, x, y, w, h, z):
    """Our Lady of Kazan on gold in a border of eyes and flowers."""
    n = B.round(20, 8); o = keel(w, h * .42, n, x, y + h * .58, .3); full = [(x + w / 2, y)] + o + [(x - w / 2, y)]; k = .74; q = keel(w * k, h * .36, n, x, y + h * .56, .3); inner = [(x + w * k / 2, y + h * .2)] + q + [(x - w * k / 2, y + h * .2)]
    B.slab(f, full, z - .1, z, 'paint', srgb('#46281f')); B.face(f, full if not B.fine(.12) else [((a - x) * .95 + x, (b - y) * .97 + y + h * .012) for a, b in full], (), z + .01, 'paint', srgb('#28443a')); B.face(f, inner, (), z + .02, 'paint', srgb('#a88a40'))
    if B.fine(.12):
        path = [np.array(v) for v in ([(x + w * .435, y + h * (.2 + .08 * i)) for i in range(5)] + [(x + (a - x) * .87, b - h * .025) for a, b in keel(w, h * .42, 12, x, y + h * .58, .3)[1:-1]] + [(x - w * .435, y + h * (.52 - .08 * i)) for i in range(5)])]
        dots = path + [np.array((x + w * u, y + h * .1)) for u in (-.36, -.12, .12, .36)]
        for i, (a, b) in enumerate(dots):
            big = w * (.1 if i >= len(path) else .062)
            for r, c in ((1., '#d8cba4'), (.72, ('#3f7a80', '#a5402f', '#4f7f4a')[i % 3] if i < len(path) else '#8fa79a'), (.36, '#e0c060')):
                B.face(f, [(a + big * r * math.cos(t), b + big * r * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 9)[:-1]], (), z + .03 + .008 * (1 - r), 'paint', srgb(c))
    if B.fine(.25):
        icon(B, f.move(0, 0, z + .03), x, y + h * .2, w * k * .94, h * .66, True)


def cube(B, p, z, bays, low=0., holes=True, west=None, rise=2.2):
    """Walls in bays: white pilasters with red fields, and between them the red wall that goes up into a kokoshnik; a window in a white case. west: the side with the mosaic."""
    B.face(Frame((0, 0, z), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', GREEN)
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b); s = l / bays; h = z - low; B.face(f, rect(l, h, 0, low), (), -.02, 'plaster', WHITE)
        for k in range(bays):
            x = -l / 2 + (k + .5) * s; wide = s * .58; n = B.round(20, 6); top = keel(wide, rise * .72, n, x, z - .25, .13); field = [(x + wide / 2, low + .3)] + top + [(x - wide / 2, low + .3)]
            B.face(f, field, (), .02, 'plaster', RED)
            for q, r, d in ((1.04, .9, .3), (.9, .78, .2), (.78, .58, .1)) if B.fine(.1) else ((1.04, .58, .2),):      # the moulding runs down to the heads of the pilasters
                B.hood(f, keel(s * q, rise * (.28 + .72 * q), n, x, z - .25, .13), keel(s * r, rise * (.28 + .72 * r) if r > .6 else rise * .72, n, x, z - .25, .13), -.1, d, 'plaster', WHITE)
            tin = keel(s * 1.06, rise * 1.05, n, x, z - .25, .13); B.sides(f, tin, -1.4, .34, 'seam', GREEN, closed=False)
            if B.fine(.12):
                [B.box(f, x + e * wide / 2 - .05, x + e * wide / 2 + .05, low + .3, z - .3, 0, .1, 'plaster', WHITE) for e in (-1, 1)]
            if west == i and k == bays // 2:
                mosaic(B, f, x, z - 2.6, wide * .92, 2.6 + rise * .58, .1)
            elif holes:
                window(B, f, x, z - min(h * .55, 2.1), min(s * .2, .62), min(h * .32, 1.25), .2, .15)
        for k in range(bays + 1):
            w = s * (.3 if 0 < k < bays else .34); x = min(max(-l / 2 + k * s, -l / 2 + w / 2 - .12), l / 2 - w / 2 + .12); pillar(B, f, x, w, low, z)
        if B.fine(.1):      # stone spouts between the arches
            [B.box(f.move(0, 0, 0), -l / 2 + k * s - .13, -l / 2 + k * s + .13, z + .12, z + .36, 0, .75, 'plaster', WHITE) for k in range(1, bays)]
        B.box(f, -l / 2 - .1, l / 2 + .1, low, low + .3, 0, .22, 'ashlar', WHITE)


def head(B, x, y, z, r, high, R, tall, stuff='gold', color=GOLD, onions=False, crown=0.):
    n = B.round(40, 10); at = (x, y); B.lathe(at, [(r + .2, z - .8), (r + .2, z + .2), (r, z + .3), (r, z + high - .8), (r + .12, z + high - .7), (r + .12, z + high - .5), (r + .3, z + high - .1), (r + .3, z + high), (r * .8, z + high + .1)], n, 'plaster', WHITE); m = 8
    for k in range(m):
        t = 2 * math.pi * (k + .5) / m; f = Frame((x + r * math.cos(t), y + r * math.sin(t), z), (-math.sin(t), math.cos(t), 0), (0, 0, 1)); B.face(f, arch(r * .2, high * .36, 0, high * .22, B.round(8, 4)), (), .04, 'glass', PANE)
        if B.fine(.12):
            u = t + math.pi / m; g = Frame((x + r * math.cos(u), y + r * math.sin(u), z), (-math.sin(u), math.cos(u), 0), (0, 0, 1)); B.slab(g, arch(r * .2, high * .4, 0, high * .18, 8), -.05, .05, 'plaster', RED); B.lathe((x + (r + .05) * math.cos(t + .28), y + (r + .05) * math.sin(t + .28)), [(.07, z + .3), (.07, z + high - .7)], 6, 'plaster', WHITE)
        if B.fine(.12):      # red beads up the columns, a pointed white brow over each window
            for e in (-1, 1):
                u = t + e * .28; [B.globe((x + (r + .1) * math.cos(u), y + (r + .1) * math.sin(u), z + high * (.24 + .1 * j)), .08, 6, 'plaster', RED) for j in range(5)]
            B.hood(f, keel(r * .62, high * .2, 10, 0, high * .6, .25), keel(r * .46, high * .15, 10, 0, high * .6, .25), 0, .1, 'plaster', RED)
    if crown:      # little kokoshniks round the foot of the drum
        for k in range(12) if B.fine(.3) else ():
            t = 2 * math.pi * k / 12; shell(B, Frame((x + crown * math.cos(t), y + crown * math.sin(t), z - .75), (-math.sin(t), math.cos(t), 0), (0, 0, 1)), crown * .52, 1.05, .35)
    q = z + high
    if onions:
        a, b, _ = onion(R, None, B.round(30, 8)); B.lathe(at, [(a[0], q - .05)] + [(u, q + v) for u, v in zip(a, b)], n, stuff, color); q += b[-1]
    else:      # a helmet
        p = [(r + .1, 0), (1. * R, .1), (1.03 * R, .22), (1.0 * R, .42), (.9 * R, .7), (.7 * R, .95), (.45 * R, 1.13), (.22 * R, 1.27), (.09 * R, 1.42), (.04 * R, 1.55)]; B.lathe(at, [(u, q + (v if i == 0 else v * R * .92)) for i, (u, v) in enumerate(p)], n, stuff, color); q += 1.55 * R * .92
    if not onions:      # the broad gilded eaves with their lace
        B.lathe(at, [(r + .1, z + high - .16), (R * 1.16, z + high - .02), (R * 1.18, z + high + .1), (R * .98, z + high + .26)], n, stuff, color)
    cross(B, x, y, q + .12, tall, math.pi / 2)


def tiers(B, x0, x1, y0, y1, z, rows):
    """Rows of kokoshniks: (how many, how high, how far in)."""
    for n, high, inset in rows:
        q = [tuple(v) for v in grow(box4(x0, x1, y0, y1), -inset)]; B.prism(q, z - .4, z + high * .8, 'plaster', WHITE); B.moulding(q, [(-.3, z + high * .8), (-1.6, z + high * 1.02)], 'seam', GREEN)
        for a, b in zip(q, q[1:] + q[:1]):
            f, l = wall(a, b, z); s = l / n; [shell(B, f.move(-l / 2 + (k + .5) * s, 0, .3), s * 1.0, high, 1.3) for k in range(n)]
            if B.fine(.3) and n < 4 and s > 2.4:
                [shell(B, f.move(-l / 2 + k * s, -.35, .55), s * .42, high * .5, .9) for k in range(1, n)]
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
                B.box(f, x + u * s - .03, x + u * s + .03, 1.9, 2.8 + 1.05 * math.sqrt(max(1 - (u / .37) ** 2, 0)), -.42, -.38, 'iron', srgb('#4c5a34'))
            for y in (2.3, 2.8, 3.3):
                B.box(f, x - s * .33, x + s * .33, y - .03, y + .03, -.42, -.38, 'iron', srgb('#4c5a34'))
        if B.fine(.2):
            for u in (-.28, -.09, .1, .29):      # sunk squares under the window
                B.slab(f, rect(s * .16, .62, x + u * s, .95), 0, .1, 'plaster', WHITE); B.face(f, rect(s * .1, .4, x + u * s, 1.06), (), .12, 'plaster', RED)
    B.face(f, rect(l, 4.9), holes, 0, 'plaster', RED); B.box(f, -l / 2 - .2, l / 2 + .2, 0, .75, 0, .25, 'ashlar', WHITE); B.box(f, -l / 2 - .1, l / 2 + .1, 1.66, 1.82, 0, .16, 'plaster', WHITE); B.box(f, -l / 2 - .2, l / 2 + .2, 4.5, 4.7, 0, .3, 'plaster', WHITE); B.box(f, -l / 2 - .4, l / 2 + .4, 4.8, 4.95, 0, .55, 'seam', GREEN)
    for k in range(n + 1):
        x = min(max(-l / 2 + k * s, -l / 2 + .3), l / 2 - .3); B.box(f, x - .3, x + .3, .75, 4.5, 0, .2, 'plaster', WHITE)


def build(B):
    fresh(B)
    main = box4(-4.4, 7., -7.2, 3.4); cube(B, main, 9.2, 3, 4.6, west=3, rise=2.25); z = tiers(B, -4.4, 7., -7.2, 3.4, 10.3, ((2, 2.5, .95), (3, 1.7, 2.2))); B.lathe((1.3, -1.9), [(3.6, z - .8), (2.5, z + .1), (2., z + .3)], B.round(24, 8), 'plaster', WHITE); head(B, 1.3, -1.9, z + .5, 1.85, 3.9, 2.1, 2.8, crown=2.5)
    side = box4(1., 8.3, 3.4, 10.9); cube(B, side, 6.2, 3, rise=1.8); z = tiers(B, 1., 8.3, 3.4, 10.9, 7.1, ((2, 1.5, .9),)); head(B, 4.65, 7.15, z + .5, .85, 2.4, 1.15, 1.8, 'seam', GREEN, True)
    south = box4(1.7, 7., -12.8, -7.2); cube(B, south, 5.8, 2, rise=1.8); z = tiers(B, 1.7, 7., -12.8, -7.2, 6.7, ((2, 1.2, .8),)); head(B, 4.35, -10., z + .3, .75, 2.1, 1., 1.6, 'seam', GREEN, True)
    apse(B, 6.9, -1.9, 4.9, 6.2); apse(B, 8.2, 7.1, 3.4, 5.); apse(B, 6.9, -10., 2.5, 4.6)
    gallery(B, (-12.1, 7.), (-12.1, -12.8), 0.); gallery(B, (-12.1, -12.8), (1.7, -12.8)); gallery(B, (1., 7.), (-4.2, 7.))
    # Roofs of the gallery: from the wall of the church down to its three sides.
    A, C, D, E = (-12.6, -13.3, 4.95), (-12.6, 7.3, 4.95), (-4.3, 7.3, 6.7), (-4.3, -7.1, 6.7); B.quad(A, E, D, C, 'seam', GREEN); B.quad(A, (1.9, -13.3, 4.95), (1.9, -7.1, 6.7), E, 'seam', GREEN); B.quad((1.1, 7.2, 5.), (-4.4, 7.2, 5.), (-4.4, 3.3, 6.3), (1.1, 3.3, 6.3), 'seam', GREEN)
    # The porch with its gilded gable, and the steps.
    p = [(-13.5, -4.7), (-11.8, -4.7), (-11.8, -1.1), (-13.5, -1.1)]; f, l = wall(p[3], p[0]); o = arch(1.9, 1.9, 0, .8, B.round(16, 6)); B.face(f, rect(l, 4.4), [o], 0, 'plaster', RED); B.sides(f, o, -1.2, 0, 'plaster', WHITE, True); B.face(f, o, (), -1.2, 'wood', srgb('#38492f')); B.hood(f, arch(2.7, 1.9, 0, .8, B.round(16, 6))[2:], o[2:], 0, .14, 'plaster', WHITE); [B.box(f, u - .28, u + .28, .8, 4.4, 0, .22, 'plaster', WHITE) for u in (-1.5, 1.5)]
    for a, b in ((p[0], p[1]), (p[2], p[3])):
        g, w = wall(a, b); B.face(g, rect(w, 4.4), (), 0, 'plaster', RED)
    g = f.move(0, 4.4, .1); n = B.round(20, 8); k0, k1 = keel(4.1, 2.5, n, tip=.3), keel(3.5, 2.05, n, tip=.3); B.sides(g, k0, -5.5, .2, 'seam', GREEN, closed=False); B.hood(g, k0, k1, 0, .24, 'paint', srgb('#c0953a')); B.face(g, k1, (), 0, 'plaster', RED); B.slab(g, rect(.8, 1.0, 0, .35), 0, .1, 'plaster', WHITE)
    if B.fine(.12):      # Christ over the door, the lace of the gable, the wrought canopy with its lamps
        icon(B, g.move(0, 0, .1), 0, .43, .62, .84); e = keel(4.2, 2.56, 40, tip=.3)
        for a, b in zip(e, e[1:]):
            m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); d = (0 - m[0], .6 - m[1]); q = .24 / math.hypot(*d); B.face(g, [b, a, (m[0] + d[0] * q, m[1] + d[1] * q)], (), .26, 'paint', srgb('#c0953a'))
        c = g.move(0, -1.75, .1); [B.hood(c, arc(r, 0, math.pi, 20), arc(r - .07, 0, math.pi, 20), .0, w, 'iron', srgb('#23302a')) for r, w in ((1.35, .8), (1., .1))]
        [B.hood(c, arc(.12, 0, math.pi, 8, 1.14 * math.cos(t), 1.14 * math.sin(t) - .03), arc(.08, 0, math.pi, 8, 1.14 * math.cos(t), 1.14 * math.sin(t) - .03), .02, .08, 'iron', srgb('#8d8f88')) for t in np.linspace(.2, math.pi - .2, 9)]; B.lathe(c(0, 1.12, .12)[:2], [(.0, c(0, 0, 0)[2] + .95), (.2, c(0, 0, 0)[2] + 1.05), (.2, c(0, 0, 0)[2] + 1.2), (0, c(0, 0, 0)[2] + 1.3)], 8, 'gold', GOLD)
    for i in range(5):
        B.prism(box4(-14.2 - .38 * i, -11.9, -5.4 - .3 * i, -.4 + .3 * i), 0, .8 - .16 * i, 'ashlar', srgb('#a8a196'))
    belfry(B, (-7.5, 9.9))


def belfry(B, c):
    """The bell tower: a red base of two storeys, an open octagon with bells, kokoshniks, a tent of glazed tiles with dormers, a neck and a gilded head."""
    t = box4(c[0] - 3.3, c[0] + 3.3, c[1] - 2.9, c[1] + 2.9); B.prism(t, 0, 7.6, 'plaster', RED); at = np.array(c); turn = math.pi / 8
    for a, b in zip(t, t[1:] + t[:1]):
        f, l = wall(a, b)
        for y0, y1 in ((.6, 3.7), (4.3, 7.2)):
            [pillar(B, f, e * (l / 2 - .42), 1., y0, y1) for e in (-1, 1)]
        for y, h, d in ((0, .6, .3), (3.7, .25, .3), (4.05, .25, .24), (7.2, .2, .3), (7.4, .25, .45)):
            B.box(f, -l / 2 - d, l / 2 + d, y, y + h, 0, d, 'plaster', WHITE)
        for x in (-.95, .95):      # square windows in sunk white cases
            B.slab(f, rect(1.15, 1.35, x, 5.0), 0, .14, 'plaster', WHITE, [rect(.5, .7, x, 5.32)]); B.face(f, rect(.5, .7, x, 5.32), (), .01, 'glass', PANE); B.fine(.12) and [B.slab(f, rect(1.0, 1.2, x, 5.07), .1, .2, 'plaster', WHITE, [rect(.8, 1.0, x, 5.17)])]
        B.hood(f, arc(1.75, 0, math.pi, B.round(20, 6), 0, 1.5, 1.6), arc(1.5, 0, math.pi, B.round(20, 6), 0, 1.5, 1.4), 0, .16, 'plaster', WHITE); B.face(f, arch(1.1, 1.5, 0, .6, 10), (), .03, 'wood', srgb('#38492f'))
    B.moulding(t, [(.45, 7.65), (-.4, 8.0)], 'seam', GREEN); B.face(Frame((0, 0, 8.), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in grow(t, -.4)], (), 0, 'seam', GREEN)
    o = ring(8, 2.95, turn, c); z0, z1 = 8., 12.3; B.prism(ring(8, 2.4, turn, c), z0, z0 + .9, 'plaster', WHITE); B.face(Frame((*c, z1 - .1), (-1, 0, 0), (0, 1, 0)), ring(8, 2.7, turn), (), 0, 'plaster', WHITE); n = B.round(16, 6)
    for i in range(8):
        f, l = wall(o[i], o[(i + 1) % 8], z0); w = l - .95; r = w / 2; y = 2.55; hole = [(r, .9)] + arc(r, 0, math.pi, n, 0, y) + [(-r, .9)]
        B.slab(f, rect(l, z1 - z0), 0, 0, 'plaster', RED, [hole]); B.sides(f, hole, -.55, .05, 'plaster', WHITE, True); B.hood(f, arc(r + .34, 0, math.pi, n, 0, y), arc(r, 0, math.pi, n, 0, y), 0, .2, 'plaster', WHITE); B.hood(f, arc(r + .46, 0, math.pi, n, 0, y), arc(r + .34, 0, math.pi, n, 0, y), 0, .28, 'plaster', WHITE)
        q, u = wall(*[tuple(at + (np.array(v) - at) * .81) for v in (o[i], o[(i + 1) % 8])], z0); B.face(Frame(q(0, 0, 0), -q.x, q.y), rect(u, z1 - z0), [[(-a * .92, b) for a, b in hole][::-1]], 0, 'plaster', WHITE)
        for x in (-.45, .45) if B.fine(.2) else ():      # the parapet
            B.slab(f, rect(.62, .56, x * w / 1.1, .22), 0, .08, 'plaster', WHITE, [rect(.36, .3, x * w / 1.1, .35)])
        B.lathe(tuple(at + (np.array(o[i]) - at) * .985), [(.5, z0), (.5, z0 + .2), (.42, z0 + .3), (.42, z0 + 2.25), (.52, z0 + 2.32), (.52, z0 + 2.42), (.6, z0 + 2.5), (.6, z0 + 2.62), (.3, z0 + 2.7)], B.round(14, 5), 'plaster', WHITE)
        if B.fine(.15):      # bells in the arches
            b = tuple(at + (np.array(f(0, 0, 0)[:2]) - at) * .68); B.lathe(b, [(.34, z0 + 1.75), (.31, z0 + 1.8), (.22, z0 + 2.05), (.18, z0 + 2.3), (.05, z0 + 2.4)], 12, 'copper', srgb('#5c4a2c')); B.beam((*b, z0 + 2.4), (*b, z0 + 2.9), .05, .05, 'iron', srgb('#222222'))
    B.lathe(c, [(.62, z0 + 1.7), (.58, z0 + 1.8), (.4, z0 + 2.3), (.33, z0 + 2.75), (.05, z0 + 2.95)], B.round(20, 6), 'copper', srgb('#5c4a2c')); B.moulding(o, [(0, 12.0), (.12, 12.05), (.2, 12.25), (.34, 12.35), (.34, 12.5), (0, 12.55)], 'plaster', WHITE); B.prism(ring(8, 2.6, turn, c), 12.3, 13.5, 'plaster', WHITE)
    for i in range(8):
        f, l = wall(o[i], o[(i + 1) % 8]); [shell(B, f.move((k - .5) * l / 2, 12.5, .1), l / 2, .95, .8) for k in range(2)] if B.fine(.2) else shell(B, f.move(0, 12.5, .1), l, 1., .8)
        q, w = wall(*[tuple(at + (np.array(v) - at) * .86) for v in (o[i], o[(i + 1) % 8])]); shell(B, q.move(0, 13.15, .1), w * .62, .85, .5)
        if i % 2 == 0 or B.fine(.3):      # dormers on the tent
            g = q.move(0, 13.7, -.35); B.box(g, -.42, .42, 0, 1.25, -.8, 0, 'plaster', RED); window(B, g, 0, .3, .34, .7, .17, .15); [B.quad(*(g(e * a, b, d) for a, b, d in ((0, 1.85, .25), (0, 1.85, -1.1), (.55, 1.2, -1.1), (.55, 1.2, .25))[::e]), 'seam', GREEN) for e in (-1, 1)]
    tent(B, 8, turn, c, 2.35, .6, 13.4, 18.2, 'scales', srgb('#3c4a22'), (srgb('#5c6a2c'),), rib=.1); head(B, *c, 18.5, .55, 1.9, .82, 1.8)
