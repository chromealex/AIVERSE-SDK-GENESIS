"""Saint Basil's Cathedral, Moscow, 1555-1561. Places, widths and heights of the chapels, drums and domes: 513 parts of the open map
(OpenStreetMap by way of Overture Maps, 2026-12-16), metres east and north of 55.75252 N 37.62309 E. Patterns and colours: photographs."""
import math

import numpy as np
import shapely

from kit import Frame, arc, arch, grow, rect, ring, srgb, wall
import russian
from russian import (DARK, GOLD, WHITE, Skin, cross, crown, foot, kokoshnik, lobes, neck, slit, spikes, tent, valance, zigzag)

# The bricks are painted, and so are the joints between them.
BRICK, GREEN, ROOF = srgb('#9e4936'), srgb('#2f7a5c'), srgb('#3d6350')
russian.BRICK, russian.GREEN = BRICK, GREEN

AXIS = math.atan2(2.47 + 10.82, 11.27 + 14.72)      # the way the church looks: its altar to the east by north
STONE, CREAM = srgb('#b9b2a2'), srgb('#d9d3ae')
BLUE, PURE = srgb('#2766a8'), srgb('#e9ebe6')
OCT = 1 / math.cos(math.pi / 8)
HALF = AXIS + math.pi / 8                           # turned so that a side, not a corner, looks along the axis

N, S, W, E, C = (-7.43, 8.27), (4.87, -16.26), (-14.72, -10.82), (11.27, 2.47), (-1.71, -3.75)
NW, NE, SE, SW, BASIL, BELL = (-12.53, -1.16), (2.63, 6.64), (9.49, -6.56), (-5.68, -14.32), (9.47, 10.32), (25.45, -7.17)


def octagon(at, area):
    """The eight corners round a circle of the same area, as the map's list gives it."""
    return ring(8, area / .9487, HALF, at)


def string(B, poly, z, out=.12, high=.22, color=WHITE, stuff='plaster'):
    B.moulding(poly, [(0, z), (out, z + high * .25), (out, z + high * .75), (0, z + high)], stuff, color)


def dentils(B, poly, z, high=.35, gap=.42, deep=.14, color=BRICK):
    """A row of brick teeth."""
    if not B.fine(.2):
        return
    for i in range(len(poly)):
        f, w = wall(poly[i], poly[(i + 1) % len(poly)], z); k = max(int(w / gap), 1); s = w / k
        for j in range(k):
            x = -w / 2 + s * (j + .5); B.box(f, x - s * .27, x + s * .27, 0, high, 0, deep, 'brick', color)


def panels(B, poly, z, high, k, back=.16, point=True):
    """A frieze of small blind arches."""
    for i in range(len(poly)):
        f, w = wall(poly[i], poly[(i + 1) % len(poly)], z)
        if not B.fine(.3):
            B.face(f, rect(w, high), (), 0, 'brick', BRICK); continue
        s = w / k; holes = [arch(s * .62, high * .62 - s * .31, -w / 2 + s * (j + .5), high * .12, B.round(10, 4)) for j in range(k)]
        B.face(f, rect(w, high), holes, 0, 'brick', BRICK)
        for h in holes:
            B.sides(f, h, -back, 0, 'brick', BRICK, True); B.face(f, h, (), -back, 'brick', BRICK)


def plain(B, poly, z0, z1, windows=(), stuff='brick', color=BRICK, w=.42, h=1.6, y=.7, deep=.4):
    """Walls round an outline; windows: which sides have a slit."""
    for i in range(len(poly)):
        f, l = wall(poly[i], poly[(i + 1) % len(poly)], z0); holes = [slit(B, f, w, h, y, deep=deep)] if i in windows and B.fine(.3) else []
        B.face(f, rect(l, z1 - z0), holes, 0, stuff, color)


def big(B, at, dome):
    """One of the four great chapels: a tall octagon of gables, round hoods, a drum of sixteen sides."""
    x, y = at; p = octagon(at, 4.02); z = 12.2
    B.moulding(p, [(.55, z), (.55, z + .35), (.35, z + .55)], 'seam', GREEN); B.moulding(p, [(.35, z + .55), (.42, z + .7), (.36, z + .85), (.1, z + 1.0)], 'plaster', WHITE)
    for i in range(8):
        f, w = wall(p[i], p[(i + 1) % 8], z + .3); high = 5.35; top = 4.55; holes = [slit(B, f, .5, 1.75, 1.15)] if i % 2 == 0 and B.fine(.3) else []
        if i % 2 and B.fine(.3):
            o = arch(.42, 1.75, 0, 1.15, B.round(10, 4)); B.sides(f, o, -.12, 0, 'plaster', WHITE, True); B.face(f, o, (), -.12, 'plaster', WHITE); holes = [o]
            B.slab(f, [(-.40, .95), (.40, .95), (.40, 3.35), (-.40, 3.35)], 0, .07, 'plaster', WHITE, [o])
        B.face(f, rect(w, high), holes, 0, 'brick', BRICK)
        if B.fine(.3):      # a steep gable of brick rolls edged with white, and white panels in the corners
            r = w * .43
            for s0, s1, d, c, m in ((1., .86, .15, BRICK, 'brick'), (.86, .79, .09, WHITE, 'plaster')):
                a = [(-r * s0, .75), (0, .75 + (top - .75) * s0), (r * s0, .75)]; b = [(-r * s1, .75), (0, .75 + (top - .75) * s1), (r * s1, .75)]; B.hood(f, a[::-1], b[::-1], 0, d, m, c)
            for q in (-1, 1):
                B.box(f, q * w * .40 - .20, q * w * .40 + .20, 3.05, 4.75, 0, .10, 'plaster', WHITE); B.box(f, q * w * .40 - .26, q * w * .40 + .26, 2.85, 3.05, 0, .16, 'plaster', WHITE)
                if B.fine(.12):
                    B.globe(f(q * w * .27, 3.0, .02), .09, 10, 'plaster', WHITE)
    q = grow(p, .02); string(B, q, z + 5.65, .14, .22); panels(B, q, z + 5.85, .95, 4); string(B, q, z + 6.8, .16, .2)
    B.moulding(q, [(0, z + 7.0), (.12, z + 7.05), (.14, z + 7.15), (.36, z + 7.3), (.42, z + 7.4)], 'brick', BRICK); B.moulding(q, [(.42, z + 7.4), (.5, z + 7.45), (.5, z + 7.55), (.40, z + 7.6)], 'plaster', WHITE)
    c = octagon(at, 4.42); top = z + 7.6; B.prism(c, top - .1, top, 'seam', GREEN); crown(B, c, top, 1.95, 1.7, style='white' if dome == 'E' else 'brick', dots=dome == 'E', tip=0)
    # gables between the windows of the drum
    d = ring(16, 3.11 * 1.02, AXIS + math.pi / 16, at); foot_ = 19.6
    for i in range(16):
        f, w = wall(d[i], d[(i + 1) % 16], foot_); even = i % 2 == 0; holes = [slit(B, f, .36, 1.75, 2.55, deep=.3)] if even and B.fine(.3) else []
        B.face(f, rect(w, 5.9), holes, 0, 'brick', BRICK)
        if not even:
            g = [(-w * .52, 0), (w * .52, 0), (0, 4.1)]; k = f.move(0, .6, .75).lean(.17); B.slab(k, g, -.9, .0, 'brick', BRICK)
            if B.fine(.12):
                B.hood(k, [(w * .55, 0), (0, 4.22), (-w * .55, 0)], [(w * .43, 0), (0, 3.7), (-w * .43, 0)], 0, .05, 'plaster', WHITE)
    string(B, d, 25.0, .10, .18); dentils(B, d, 25.25, .25, .3, .12); string(B, d, 25.55, .22, .14); B.moulding(d, [(.05, 25.7), (.26, 25.8), (.30, 26.1), (.55, 26.3), (.6, 26.45)], 'brick', BRICK)
    if B.fine(.12):
        for i in range(16):
            f, w = wall(d[i], d[(i + 1) % 16], 25.78); B.slab(f.move(0, 0, .29), [(-.2, .13), (0, 0), (.2, .13), (0, .26)], 0, .03, 'plaster', WHITE)
    B.moulding(d, [(.6, 26.45), (.66, 26.5), (.66, 26.62), (-.3, 26.8)], 'plaster', WHITE); valance(B, grow(d, .52), 26.95, .45); skin = Skin(x, y, 27.0, 4.56, 9.5)
    if dome == 'N':
        lobes(B, skin, 32, (BLUE, PURE), .02, .075)
    elif dome == 'E':
        lobes(B, skin, 24, (srgb('#3f7d4a'), srgb('#c9b978')), .30, .10)
    else:
        zigzag(B, skin, 18, 21, (srgb('#a83a48'), PURE))
    foot(B, skin, 0); cross(B, x, y, 38.7, 5.0, AXIS + math.pi / 2, chains=4.56)


def podium(B, at, area, turn=0.):
    """The broad foot of a great chapel over the roof of the gallery: brick between courses of white."""
    p = octagon(at, area); B.prism(p, 9.6, 12.25, 'brick', BRICK, False)
    for z, out in ((10.55, .16), (11.15, .26), (11.75, .40)):
        string(B, p, z, out, .2)
    dentils(B, p, 11.42, .26, .36, .16); B.moulding(p, [(.40, 11.95), (.62, 12.2), (.62, 12.22)], 'brick', BRICK)


def west(B, at):
    """The entry chapel: hoods in two rows, a drum of eight sides, a dome of red and green pyramids."""
    x, y = at; p = octagon(at, 4.42); z = 12.2
    B.moulding(p, [(.45, z), (.45, z + .3), (.25, z + .5)], 'seam', GREEN); B.moulding(p, [(.25, z + .5), (.32, z + .65), (.26, z + .8), (.05, z + .95)], 'plaster', WHITE)
    for i in range(8):
        f, w = wall(p[i], p[(i + 1) % 8], z + .3); holes = [slit(B, f, .55, 1.8, 1.15)] if B.fine(.3) and i % 2 == 0 else []; B.face(f, rect(w, 5.3), holes, 0, 'brick', BRICK)
        if B.fine(.3):
            r = w * .42
            for s0, s1, d, c, m in ((1., .955, .08, WHITE, 'plaster'), (.955, .88, .13, BRICK, 'brick'), (.88, .84, .08, WHITE, 'plaster')):
                a = [(-r * s0, .75), (0, .75 + 4.1 * s0), (r * s0, .75)]; b = [(-r * s1, .75), (0, .75 + 4.1 * s1), (r * s1, .75)]; B.hood(f, a[::-1], b[::-1], 0, d, m, c)
            for q in (-1, 1):
                B.box(f, q * w * .42 - .24, q * w * .42 + .24, 2.9, 4.9, 0, .12, 'plaster', WHITE); B.box(f, q * w * .42 - .3, q * w * .42 + .3, 2.7, 2.9, 0, .2, 'plaster', WHITE); B.box(f, q * w * .42 - .27, q * w * .42 + .27, 4.9, 5.05, 0, .16, 'plaster', WHITE)
                if B.fine(.12):
                    B.globe(f(q * w * .23, 3.1, .02), .1, 10, 'plaster', WHITE)
    string(B, p, z + 5.55, .15, .22); panels(B, p, z + 5.75, 1.35, 5, .18); string(B, p, z + 7.1, .14, .16); B.moulding(p, [(0, z + 7.25), (.2, z + 7.4), (.24, z + 7.6)], 'brick', BRICK); B.moulding(p, [(.24, z + 7.6), (.36, z + 7.7), (.36, z + 7.85), (.2, z + 7.95)], 'plaster', WHITE)
    c = octagon(at, 4.62); B.prism(c, 20.05, 20.15, 'seam', GREEN); crown(B, c, 20.15, 2.15, 1.7, style='white', dots=True)
    c2 = ring(8, 3.55 * OCT, AXIS, at); B.prism(ring(8, 3.45 * OCT, AXIS, at), 20.1, 21.7, 'brick', BRICK, False); crown(B, c2, 21.4, 1.75, 1.2, style='white', tip=.3)
    d = octagon(at, 2.89); plain(B, d, 20.1, 27.4, range(8), h=1.9, w=.4, y=3.75)
    string(B, d, 26.0, .12, .16); dentils(B, d, 26.25, .22, .26, .1)
    if B.fine(.12):     # white triangles and small white-framed squares under the dome
        for i in range(8):
            f, w = wall(d[i], d[(i + 1) % 8], 26.55); k = 6
            for j in range(k):
                x0 = (j - (k - 1) / 2) * w / k; B.slab(f, [(x0 - .14, 0), (x0 + .14, 0), (x0, .3)], 0, .05, 'plaster', WHITE)
                g = f.move(x0, -1.15); B.slab(g, arc(.13, 0, 2 * math.pi, 10)[:-1], 0, .05, 'plaster', WHITE, [arc(.07, 0, 2 * math.pi, 8)[:-1]]); B.face(g, arc(.07, 0, 2 * math.pi, 8)[:-1], (), .01, 'paint', DARK)
    string(B, d, 26.95, .16, .16); B.moulding(d, [(.05, 27.1), (.2, 27.25), (.24, 27.6), (.5, 27.85), (.55, 28.05)], 'brick', BRICK); B.moulding(d, [(.55, 28.05), (.62, 28.1), (.62, 28.25), (-.2, 28.4)], 'plaster', WHITE)
    valance(B, grow(d, .5), 28.8, .5); B.prism(grow(d, .45), 28.2, 28.75, 'brick', BRICK); skin = Skin(x, y, 28.9, 4.32, 10.2); R1, G1 = srgb('#9c2f25'), srgb('#2c6a4c')
    spikes(B, skin, 22, lambda k, j: R1 if k % 2 else G1, .62); cross(B, x, y, 40.6, 5.2, AXIS + math.pi / 2, chains=4.3)


def small(B, at, kind):
    """One of the four little chapels: three rows of hoods, a round drum."""
    x, y = at; z = 12.2
    for k, (r, h, foot_) in enumerate(((3.55, 1.65, 0), (3.12, 1.55, 1.45), (2.68, 1.45, 2.8))):
        c = ring(8, r * OCT * .97, HALF if k % 2 == 0 else AXIS, at); B.prism(ring(8, r * OCT * .9, HALF if k % 2 == 0 else AXIS, at), z, z + foot_ + .15, 'brick', BRICK, False); B.prism(c, z + foot_, z + foot_ + .12, 'seam', GREEN)
        crown(B, c, z + foot_ + .1, h, .9, style='brick')
    n = B.round(32, 8); d = ring(n, 2.2, AXIS, at); B.lathe(at, [(2.75, z + 4.1), (2.45, z + 4.35), (2.35, z + 4.9), (2.25, z + 5.0)], n, 'seam', GREEN, smooth=False)
    if n % 8 == 0 and B.fine(.3):
        m = n // 8; q = ring(8, 2.2, AXIS, at); B.lathe(at, [(2.2, z + 4.2), (2.2, z + 5.5)], n, 'brick', BRICK, AXIS); B.lathe(at, [(2.2, z + 7.55), (2.2, z + 8.2)], n, 'brick', BRICK, AXIS)
        for i in range(n):
            f, w = wall(d[i], d[(i + 1) % n], z + 5.5)
            if i % m == 0:
                h = [slit(B, f, .24, 1.5, .2, deep=.25, frame=WHITE)]; B.face(f, rect(w, 2.05), h, 0, 'brick', BRICK)
            else:
                B.face(f, rect(w, 2.05), (), 0, 'brick', BRICK, at=(i * w, 0))
    else:
        B.lathe(at, [(2.2, z + 4.2), (2.2, z + 8.2)], n, 'brick', BRICK, AXIS)
    for zz in (z + 5.1, z + 7.5):
        B.lathe(at, [(2.2, zz), (2.3, zz + .05), (2.3, zz + .15), (2.2, zz + .2)], n, 'plaster', WHITE)
    dentils(B, d, z + 7.75, .25, .28, .09); B.lathe(at, [(2.2, z + 8.05), (2.36, z + 8.15), (2.38, z + 8.35)], n, 'brick', BRICK, AXIS); B.lathe(at, [(2.38, z + 8.35), (2.46, z + 8.42), (2.46, z + 8.55), (1.5, z + 8.7)], n, 'plaster', WHITE)
    valance(B, ring(B.round(24, 8), 2.3, AXIS, at), z + 8.62, .38); skin = Skin(x, y, 20.95, 2.95, 5.4); Y = srgb('#c08a2a'); G = srgb('#2b6b45')
    if kind == 'NW':
        spikes(B, skin, 14, lambda k, j: Y, .22, ribs=G, ratio=1.15)
    elif kind == 'SW':
        spikes(B, skin, 20, lambda k, j: srgb('#c7a548') if k % 2 else srgb('#3d6b3f'), .62)
    elif kind == 'SE':
        lobes(B, skin, 36, (srgb('#33714c'), srgb('#cfd9c6')), .16, .06)
    else:
        zigzag(B, skin, 16, 15, (srgb('#9b3a34'), srgb('#2b5f74')))
    foot(B, skin, 0); cross(B, x, y, 27.3, 5.0, AXIS + math.pi / 2)


def centre(B):
    """The middle church: two tiers of eight sides, hoods with stars, a tent of brick, a small dome of gold."""
    x, y = C; p = octagon(C, 7.4); plain(B, p, 11.8, 20.6, range(8), w=.7, h=3.0, y=3.2, deep=.6)
    string(B, p, 16.9, .2, .3); dentils(B, p, 17.3, .35, .45, .16)
    B.moulding(p, [(0, 19.7), (.3, 20.0), (.34, 20.35)], 'brick', BRICK); B.moulding(p, [(.34, 20.35), (.5, 20.5), (.5, 20.75), (.3, 20.9)], 'plaster', WHITE); B.moulding(p, [(.3, 20.9), (-.45, 21.9)], 'seam', GREEN)
    q = octagon(C, 6.6)
    for i in range(8):
        f, w = wall(q[i], q[(i + 1) % 8], 21.4); h = [slit(B, f, .95, 3.2, 1.0, deep=.7)] if B.fine(.3) else []; B.face(f, rect(w, 7.2), h, 0, 'brick', BRICK)
        if B.fine(.3):      # round pillars of brick and white drums in the corners, panels beside the window
            for s in (-1, 1):
                B.slab(f, rect(.75, 3.6, s * w * .27, 1.2), 0, .1, 'brick', BRICK, [rect(.45, 3.2, s * w * .27, 1.4)])
                B.slab(f, rect(.3, .3, s * w * .27, 5.35), 0, .06, 'plaster', WHITE)
            g = [(.95, 5.0), (0, 6.2), (-.95, 5.0)]; B.hood(f, g, [(.75, 5.0), (0, 5.9), (-.75, 5.0)], 0, .16, 'plaster', WHITE)
        c = np.array(q[i]); o = c + (c - C) / np.linalg.norm(c - C) * .05
        for k in range(8 if B.fine(.3) else 1):
            z0, z1 = (21.6 + k * .78, 21.6 + (k + 1) * .78) if B.fine(.3) else (21.6, 27.9); r = .42 if k % 2 else .36; B.lathe(o, [(r - .05, z0), (r, z0 + .07), (r, z1 - .07), (r - .05, z1)], B.round(16, 5), 'plaster' if k % 2 else 'brick', WHITE if k % 2 else BRICK)
    string(B, q, 27.9, .16, .2); dentils(B, q, 28.15, .4, .4, .2); B.moulding(q, [(.05, 28.6), (.3, 28.8), (.34, 29.05)], 'brick', BRICK); B.moulding(q, [(.34, 29.05), (.6, 29.25), (.6, 29.5), (.45, 29.6)], 'plaster', WHITE); B.prism(grow(q, .45), 29.55, 29.65, 'seam', GREEN)
    B.prism(octagon(C, 5.3), 29.6, 34.2, 'brick', BRICK, False)
    for r, z, h, t in ((6.75, 29.65, 2.55, 0), (6.05, 31.75, 2.35, 1), (5.4, 33.6, 2.1, 0)):
        crown(B, ring(8, r / .9487, HALF if not t else AXIS, C), z, h, 1.5, style='white', star=True)
    t = octagon(C, 4.5)
    for i in range(8):
        f, w = wall(t[i], t[(i + 1) % 8], 34.0); h = [slit(B, f, .5, 1.5, 2.1)] if B.fine(.3) else []; B.face(f, rect(w, 4.9), h, 0, 'brick', BRICK)
        for s in (-1, 1):
            if B.fine(.3):
                o = arch(.42, 1.2, s * w * .3, 2.3, B.round(10, 4)); B.slab(f, rect(.7, 2.1, s * w * .3, 2.0), 0, .06, 'plaster', WHITE, [o]); B.face(f, o, (), .01, 'brick', BRICK)
    crown(B, ring(8, 4.62 / .9487, HALF, C), 34.6, 1.5, .5, style='white', tip=.3)
    string(B, t, 38.6, .15, .18); dentils(B, t, 38.85, .3, .34, .14); B.moulding(t, [(.05, 39.2), (.3, 39.4), (.34, 39.6)], 'brick', BRICK); B.moulding(t, [(.34, 39.6), (.55, 39.75), (.55, 39.95), (.4, 40.05)], 'plaster', WHITE); B.prism(grow(t, .42), 40.0, 40.1, 'seam', GREEN)
    for r, z, h, turn in ((4.9, 40.1, 1.6, HALF), (4.45, 41.35, 1.5, AXIS)):
        crown(B, ring(8, r / .9487, turn, C), z, h, .9, style='brick', back=WHITE, tip=.35)
    # the tent: brick with ribs, tiles of colour and spirals of white
    a, b, z0, z1 = 4.45 / .9487, .92 / .9487, 40.1, 54.6; A, D = ring(8, a, HALF, C), ring(8, b, HALF, C); l = math.hypot(z1 - z0, a - b)
    for i in range(8):
        j = (i + 1) % 8; f, w = wall(A[i], A[j], z0); v = float(np.hypot(*np.subtract(D[j], D[i]))); lean = math.atan2((a - b) * math.cos(math.pi / 8), z1 - z0); g = f.lean(lean); high = math.hypot(z1 - z0, (a - b) * math.cos(math.pi / 8)); B.face(g, [(-w / 2, 0), (w / 2, 0), (v / 2, high), (-v / 2, high)], (), 0, 'brick', BRICK)
        if B.fine(.17):
            p0, p1 = np.array([*A[i], z0]), np.array([*D[i], z1]); B.tube([p0, p1], [.17, .11], 6, 'brick', BRICK)
            for k in np.arange(2.6, high - .3, .62):
                r = (w + (v - w) * k / high) / 2
                for s in (-1, 1):       # beads along the ribs, and the zigzag of white between them
                    B.box(g, s * r * .80 - .07, s * r * .80 + .07, k - .07, k + .07, 0, .07, 'gold' if int(k / .62) % 2 else 'paint', GOLD if int(k / .62) % 2 else srgb('#2f7a5c'))
                    if B.fine(.12):
                        q0 = g(-s * r * .62, k, .02); q1 = g(0, k + .31, .02); B.beam(q0, q1, .09, .09, 'plaster', WHITE, up=g.z)
                if B.fine(.12):
                    B.slab(g.move(0, k - .02), [(-.1, 0), (0, -.1), (.1, 0), (0, .1)], 0, .05, 'paint', srgb('#2f7a5c') if int(k / .62) % 3 else srgb('#c9a23c'))
    n = ring(8, .95 / .9487, HALF, C); B.prism(n, 54.4, 59.2 - 1.4, 'brick', BRICK); crown(B, ring(8, 1.2 / .9487, HALF, C), 54.5, .95, .3, style='white'); string(B, n, 55.7, .16, .16)
    for i in range(8):
        if B.fine(.15):
            f, w = wall(n[i], n[(i + 1) % 8], 55.95); o = arch(w * .55, .75, 0, .1, 8); B.slab(f, rect(w * .8, 1.2, 0, .05), 0, .06, 'plaster', WHITE, [o]); B.face(f, o, (), .005, 'brick', BRICK)
    B.moulding(n, [(0, 57.2), (.22, 57.4), (.24, 57.55)], 'plaster', WHITE); B.moulding(n, [(.24, 57.55), (.34, 57.65), (.34, 57.8), (-.3, 57.9)], 'plaster', WHITE); skin = Skin(x, y, 57.75, 1.78, 3.9)
    B.lathe(C, list(zip(skin.r, skin.z + 57.75))[::6 if B.detail < 2 else 24], B.round(48, 8), 'gold', GOLD); cross(B, x, y, 62.2, 4.8, AXIS + math.pi / 2, chains=1.78)


# ---- below: the gallery that ties the chapels together, its porches, the late additions
BODY = [[(-19.6, 5.1), (-14.7, 7.6), (-12.3, 8.0), (-11.6, 8.1), (-10.6, 11.1), (-7.7, 12.5), (-5.3, 11.8), (-5.0, 12.0), (-.3, 14.4), (6.6, 18.0), (8.4, 14.4), (8.7, 13.8), (5.2, 12.0), (8.4, 5.5), (11.0, 6.8), (14.1, 5.9), (15.5, 3.0), (14.9, 1.0), (14.6, .1), (12.3, -1.0), (14.7, -5.7), (16.9, -9.8), (11.8, -12.5), (13.2, -15.0), (11.4, -15.9), (9.3, -15.9), (8.2, -19.2), (5.2, -20.7), (2.0, -19.6), (1.4, -20.2), (-.1, -21.5), (-4.4, -23.8), (-8.8, -26.1), (-11.4, -21.3), (-14.0, -16.4), (-14.3, -15.8), (-18.0, -14.6), (-19.7, -11.2), (-18.5, -7.5), (-19.1, -7.0), (-19.8, -6.4), (-22.1, -2.1), (-24.6, 2.6)]]


def flowers(B, f, x0, x1, y0, y1, z=.0):
    B.face(f, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)], (), z, 'flowers', (1, 1, 1), at=(-x0, -y0))


def bay(B, f, w, first, open_):
    """One bay of the gallery, foot to eaves 10.2 m: an arch or a slit below, painted panels, an opening of the walk above."""
    x = 0; lo = 5.35
    if B.detail == 3:
        B.face(f, rect(w, lo), (), 0, 'brick', BRICK); B.face(f, rect(w, 2.1, 0, lo), (), 0, 'plaster', WHITE); B.face(f, rect(w, 2.75, 0, 7.45), (), 0, 'glass', srgb('#5a5650')); return
    if first == 'arch':
        o = arch(w * .62, 1.9, 0, .9, B.round(16, 5)); B.sides(f, o, -1.6, 0, 'brick', BRICK, True); B.face(f, o, (), -1.6, 'brick', BRICK); B.hood(f, arch(w * .62 + .5, 1.9, 0, .9, B.round(16, 5))[2:], o[2:], 0, .1, 'brick', BRICK)
    else:
        o = slit(B, f, .34, 1.2, 2.2, deep=.6)
    B.face(f, rect(w, lo - .9, 0, .9), [o] if B.fine(.3) or first == 'arch' else (), 0, 'brick', BRICK); B.box(f, -w / 2, w / 2, 0, .9, 0, .14, 'rubble', STONE)
    if B.fine(.12):
        k = int(w / .36)
        for j in range(k):
            B.box(f, -w / 2 + (j + .22) * w / k, -w / 2 + (j + .78) * w / k, 1.55, 1.85, 0, .06, 'plaster', WHITE)
    # the parapet
    y = lo + .3; B.face(f, rect(w, 1.85, 0, y), (), 0, 'plaster', WHITE); k = max(int(round(w / .85)), 1); s = w / k
    if B.fine(.3):
        for j in range(k):
            c = -w / 2 + s * (j + .5); a = [(c - s * .36, y + .45), (c + s * .36, y + .45), (c + s * .36, y + 1.4), (c - s * .36, y + 1.4)]; b = [(c - s * .27, y + .56), (c + s * .27, y + .56), (c + s * .27, y + 1.29), (c - s * .27, y + 1.29)]; B.slab(f, a, 0, .07, 'brick', BRICK, [b]); flowers(B, f, c - s * .27, c + s * .27, y + .56, y + 1.29, .015)
    # the walk: pillars striped with white, an arch, glass far back
    y = 7.5; pier = min(.62, w * .22); o = arch(w - pier * 2, 1.05 if w > 1.9 else 1.35, 0, y + .02, B.round(16, 5)); top = 10.0 - y; B.face(f, rect(w, top, 0, y), [o], 0, 'plaster', WHITE); B.sides(f, o, -.55, 0, 'plaster', WHITE, True)
    B.face(f, o, (), -.55, 'glass', srgb('#33475c')); g = o[2:]
    if B.fine(.3):
        B.hood(f, arch(w - pier * 2 + .3, 1.05 if w > 1.9 else 1.35, 0, y + .02, B.round(16, 5))[2:], g, 0, .07, 'brick', BRICK)
        for q in (-1, 1):
            for k in range(3):
                B.box(f, q * (w / 2 - pier / 2) - pier * .5, q * (w / 2 - pier / 2) + pier * .5, y + .1 + k * .36, y + .28 + k * .36, 0, .06, 'brick', BRICK)
        flowers(B, f, -w / 2, w / 2, y + top - .42, y + top - .06, .02)


def gallery(B):
    poly = BODY[0]; g = shapely.Polygon(poly).simplify(.3); g = shapely.geometry.polygon.orient(g if g.is_valid else g.buffer(0)); p = list(g.exterior.coords)[:-1]
    for i in range(len(p)):
        a, b = p[i], p[(i + 1) % len(p)]; f, w = wall(a, b)
        k = max(int(round(w / 2.7)), 1); s = w / k
        for j in range(k):
            q = f.move(-w / 2 + s * (j + .5));
            if s < 1.15:
                B.face(q, rect(s, 5.35), (), 0, 'brick', BRICK); B.face(q, rect(s, 1.85, 0, 5.65), (), 0, 'plaster', WHITE); B.face(q, rect(s, 2.5, 0, 7.5), (), 0, 'plaster', WHITE)
            else:
                bay(B, q, s, 'arch' if (i * 3 + j) % 5 < 2 and s > 2 else 'slit', True)
    B.moulding(p, [(0, 5.3), (.12, 5.35), (.16, 5.5), (.1, 5.6), (0, 5.68)], 'plaster', WHITE); B.moulding(p, [(0, 7.4), (.14, 7.44), (.16, 7.52), (0, 7.56)], 'plaster', WHITE)
    B.moulding(p, [(0, 9.95), (.1, 10.0), (.16, 10.12), (.3, 10.2)], 'brick', BRICK); B.moulding(p, [(.3, 10.2), (.5, 10.24), (.5, 10.34)], 'seam', ROOF)
    valance(B, grow(p, .36), 10.24, .3)
    # a green sheet climbs from the eaves to the terrace of the chapels
    eave = [tuple(v) for v in grow(p, .5)]; deck = shapely.geometry.polygon.orient(g.buffer(-2.3, join_style='mitre').simplify(.4)); deck = max(deck.geoms, key=lambda v: v.area) if deck.geom_type == 'MultiPolygon' else deck; d = list(deck.exterior.coords)[:-1]
    lid(B, eave, d, 10.34, 11.85, 'seam', ROOF); B.moulding(d, [(0, 11.7), (.0, 12.0), (.18, 12.05), (.18, 12.2), (0, 12.25)], 'plaster', WHITE); B.face(Frame((0, 0, 12.22), (1, 0, 0), (0, 1, 0)), d, (), 0, 'seam', GREEN)


def lid(B, outer, inner, z0, z1, stuff, color):
    """A sloping roof between two outlines."""
    from mathutils import Vector
    from mathutils.geometry import tessellate_polygon
    q = [(*v, z0) for v in outer] + [(*v, z1) for v in inner]; t = tessellate_polygon([[Vector((x, y, 0)) for x, y in outer], [Vector((x, y, 0)) for x, y in inner]])
    for a, b, c in t:
        a, b, c = (np.array(q[k], float) for k in (a, b, c)); n = np.cross(b - a, c - a)
        if n[2] < 0:
            b, c, n = c, b, -n
        l = np.linalg.norm(n)
        if l < 1e-6:
            continue
        n /= l; u = np.cross((0, 0, 1), n); u = u / max(np.linalg.norm(u), 1e-6) if np.linalg.norm(u) > 1e-3 else np.array([1., 0, 0]); v = np.cross(n, u); B.add([a, b, c], n, [(np.dot(k, u), np.dot(k, v)) for k in (a, b, c)], [(0, 1, 2)], stuff, color)


def hip(B, poly, z0, high, eave=.45, share=.12, color=ROOF):
    """A roof of sheet over an outline, drawn in towards its middle."""
    p = np.asarray(poly, float); c = p.mean(0); e = grow(p, eave); d = c + (p - c) * share; B.moulding(p, [(0, z0 - .55), (.12, z0 - .45), (.12, z0 - .3), (eave * .8, z0 - .12), (eave, z0 - .08)], 'plaster', WHITE); B.moulding(p, [(eave, z0 - .08), (eave, z0)], 'seam', color)
    for i in range(len(p)):
        j = (i + 1) % len(p); w, v = np.hypot(*(e[j] - e[i])), np.hypot(*(d[j] - d[i])); m = np.linalg.norm((e[i] + e[j] - d[i] - d[j]) / 2); l = math.hypot(m, high); B.quad((*e[i], z0), (*e[j], z0), (*d[j], z0 + high), (*d[i], z0 + high), 'seam', color, [(-w / 2, 0), (w / 2, 0), (v / 2, l), (-v / 2, l)])
    B.face(Frame((0, 0, z0 + high), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in d], (), 0, 'seam', color)


def annex(B, poly, high, roof, color=BRICK, y=1.6, h=1.4, w=.6):
    """A late low part: plain walls with small windows."""
    p = [tuple(v) for v in shapely.geometry.polygon.orient(shapely.Polygon(poly)).exterior.coords][:-1]
    for i in range(len(p)):
        f, l = wall(p[i], p[(i + 1) % len(p)]); hole = [slit(B, f, w, h, y + (high - 5) * .35, deep=.4)] if l > 1.9 and B.fine(.3) else []
        B.face(f, rect(l, high), hole, 0, 'brick' if color is BRICK else 'plaster', color); B.box(f, -l / 2, l / 2, 0, .8, 0, .12, 'rubble', STONE)
    string(B, p, high * .62, .1, .18); hip(B, p, high, roof)


def porch(B, at):
    """One of the two western porches: four thick pillars, double arches with a hanging weight, a tent of green tiles."""
    x, y = at; u = np.array([math.cos(AXIS), math.sin(AXIS)]); v = np.array([-u[1], u[0]]); hx, hy = 2.5, 3.6; c = [np.array(at) + u * a * hx + v * b * hy for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for q in c:
        t = AXIS; base = lambda r: [tuple(q + u * a * r + v * b * r) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        B.prism(base(.92), 0, .75, 'rubble', STONE); B.prism(base(.78), .75, 1.0, 'plaster', WHITE); B.prism(base(.70), 1.0, 4.4, 'brick', BRICK, False)
        for z in (1.0, 1.95, 2.9, 3.85):
            B.moulding(base(.70), [(0, z), (.1, z + .05), (.1, z + .17), (0, z + .22)], 'plaster', WHITE)
        for i in range(4):
            f, w = wall(base(.70)[i], base(.70)[(i + 1) % 4])
            if B.fine(.15):
                for z in (1.3, 2.25):
                    B.slab(f, rect(1.12, .68, 0, z - .05), 0, .05, 'plaster', WHITE); B.slab(f, rect(.86, .56, 0, z + .01), .05, .09, 'brick', BRICK, [rect(.62, .36, 0, z + .11)]); flowers(B, f, -.31, .31, z + .11, z + .47, .06)
    p = [tuple(q) for q in (np.array(at) + u * a * (hx + .62) + v * b * (hy + .62) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)))]
    for i in range(4):
        f, w = wall(p[i], p[(i + 1) % 4]); k = 2 if w > 5 else 1; s = (w - 2.6) / k; high = 7.0; y0 = 3.55; holes = [arch(s - .06, .2, (j - (k - 1) / 2) * s, y0, B.round(14, 5)) for j in range(k)]
        # The wall over the arches is a comb whose teeth are the pillars; between two arches a weight hangs free.
        r = (s - .06) / 2; out = [(-w / 2 + .62, y0), (-w / 2 + .62, high), (w / 2 - .62, high), (w / 2 - .62, y0)]
        for j in range(k)[::-1]:
            cx = (j - (k - 1) / 2) * s; out += [(cx + r, y0)] + [(a, b) for a, b in arc(r, 0, math.pi, B.round(14, 5), cx, y0 + .2)] + [(cx - r, y0)]
        out = out[::-1]; B.slab(f, out, -.7, 0, 'plaster', WHITE); B.face(Frame(f(0, 0, -.7), -f.x, f.y), [(-a, b) for a, b in out][::-1], (), 0, 'plaster', WHITE)
        for j in range(k):
            cx = (j - (k - 1) / 2) * s
            if B.fine(.12):
                B.hood(f, arc(r + .3, 0, math.pi, 14, cx, y0 + .2), arc(r + .12, 0, math.pi, 14, cx, y0 + .2), 0, .07, 'brick', BRICK)
        if k == 2 and B.fine(.15):
            B.lathe(f(0, 0, -.35)[:2], [(.05, y0 - .5), (.2, y0 - .35), (.26, y0 - .1), (.3, y0 + .05)], 12, 'plaster', WHITE); B.hood(f, arc(s * 1.02, 0, math.pi, 20, 0, y0 + .35, 2.2), arc(s * 1.02 - .22, 0, math.pi, 20, 0, y0 + .35, 2.0), 0, .1, 'brick', BRICK)
        if B.fine(.12):      # painted leaves over the arches, in a red frame
            o = [(x, y) for x, y in arc((w - 1.7) / 2, 0, math.pi, 20, 0, y0 + .5, 2.5)]; q = [(w / 2 - .85, y0 + 1.1), (w / 2 - .85, 6.72), (-w / 2 + .85, 6.72), (-w / 2 + .85, y0 + 1.1)]; up = [v for v in o if v[1] > y0 + 1.15]; B.face(f, [q[1], q[2], q[3]] + up[::-1] + [q[0]], (), .014, 'flowers', (1, 1, 1)); B.box(f, -w / 2 + .75, w / 2 - .75, 6.72, 6.82, 0, .06, 'brick', BRICK)
            [B.box(f, d * (w / 2 - .8) - .05, d * (w / 2 - .8) + .05, y0 + 1., 6.82, 0, .06, 'brick', BRICK) for d in (-1, 1)]
    hipz = 7.0; e = p; B.moulding(e, [(0, 6.8), (.14, 6.9), (.14, 7.02), (.42, 7.12)], 'plaster', WHITE); B.moulding(e, [(.42, 7.12), (.42, 7.22)], 'seam', ROOF); valance(B, grow(e, .3), 7.14, .3)
    o = ring(4, 1, 0); g = grow(e, .42); d = np.array(at) + (np.array(g) - at) * .55
    for i in range(4):
        j = (i + 1) % 4; B.quad((*g[i], 7.22), (*g[j], 7.22), (*d[j], 8.35), (*d[i], 8.35), 'seam', ROOF)
    B.face(Frame((0, 0, 8.3), (1, 0, 0), (0, 1, 0)), [tuple(q) for q in d], (), 0, 'seam', ROOF); tower(B, at, 7.9, 2.15, 5.9)


def tower(B, at, z, r, high):
    tent(B, 8, HALF, at, r, .13, z, z + high, 'scales', srgb('#2a4636'), (srgb('#d9b65a'), WHITE), rib=.05); B.lathe(at, [(.12, z + high - .1), (.2, z + high + .1), (.1, z + high + .25)], 8, 'gold', GOLD); B.globe((*at, z + high + .42), .2, B.round(14, 5), 'gold', GOLD); B.beam((*at, z + high + .5), (*at, z + high + 1.6), .05, .05, 'gold', GOLD)
    if B.fine(.12):
        for k in range(5):
            t = AXIS + math.pi / 2; q = np.array([*at, z + high + .9 + k * .13]); s = .28 * math.sin(k * 1.3 + .5); B.beam(q, q + (math.cos(t) * s, math.sin(t) * s, .12), .03, .03, 'gold', GOLD)


def stairs(B, a, b, low, up, wide=4.4):
    """The covered stairs from a porch to the gallery: a rising arch below, a painted parapet, arches of the walk, a leaning roof."""
    a, b = np.array(a, float), np.array(b, float); d = b - a; L = float(np.hypot(*d)); d /= L; s = np.array([d[1], -d[0]])
    for side in (1, -1):
        p, q = (a + s * wide / 2, b + s * wide / 2) if side > 0 else (b - s * wide / 2, a - s * wide / 2); f, w = wall(p, q); g = (lambda x: (x + L / 2) / L) if side > 0 else (lambda x: (L / 2 - x) / L); fl = lambda x: low + (up - low) * g(x)
        l, r = -L / 2, L / 2; base = [(l, 0), (r, 0), (r, fl(r)), (l, fl(l))]; hx = r - L * .27 if side > 0 else l + L * .27; h = [arch(L * .40, max(fl(hx) * .28, .3), hx, .5, B.round(16, 5))]; B.slab(f, base, -.5, 0, 'brick', BRICK, h); B.face(f, h[0], (), -1.5, 'brick', BRICK); B.sides(f, h[0], -1.5, -.5, 'brick', BRICK, True)
        B.box(f, l, r, 0, .5, 0, .12, 'rubble', STONE); par = [(l, fl(l)), (r, fl(r)), (r, fl(r) + 1.25), (l, fl(l) + 1.25)]; B.slab(f, par, -.45, .06, 'plaster', WHITE)
        B.face(f, [(l, fl(l) + .15), (r, fl(r) + .15), (r, fl(r) + 1.08), (l, fl(l) + 1.08)], (), .066, 'flowers', (1, 1, 1))
        k = 2; t = lambda x: fl(x) + 3.75; W = L / k; holes = []
        for j in range(k):
            c = l + W * (j + .5); y0 = max(fl(c - W * .36), fl(c + W * .36)) + 1.27; r0 = W * .36; hh = max(t(c) - y0 - r0 * .8 - .55, .3); lo = [(c - r0, fl(c - r0) + 1.27), (c + r0, fl(c + r0) + 1.27)]; holes.append(lo + arc(r0, 0, math.pi, B.round(16, 5), c, y0 + hh, r0 * .72))
        up_ = [(l, fl(l) + 1.25), (r, fl(r) + 1.25), (r, t(r)), (l, t(l))]; B.slab(f, up_, -.45, 0, 'plaster', WHITE, holes)
        for o in holes:
            if B.fine(.12):
                c = np.mean([v[0] for v in o[:2]]); B.hood(f, [(c + (x - c) * 1.12, y + .13) for x, y in o[2:]], o[2:], 0, .06, 'brick', BRICK)
    e = .45; lo, hi = a - d * .2, b + d * .2
    for side in (1, -1):
        p, q = lo + s * side * (wide / 2 + e), hi + s * side * (wide / 2 + e); z0, z1 = low + 3.6, up + 3.6; m0, m1 = (*lo, z0 + 1.35), (*hi, z1 + 1.35)
        if side > 0:
            B.quad((*p, z0), (*q, z1), m1, m0, 'seam', ROOF)
        else:
            B.quad((*q, z1), (*p, z0), m0, m1, 'seam', ROOF)
        B.beam((*p, z0 + .02), (*q, z1 + .02), .1, .22, 'seam', ROOF)
    B.quad((*(lo - s * wide / 2), low - .05), (*(lo + s * wide / 2), low - .05), (*(hi + s * wide / 2), up - .05), (*(hi - s * wide / 2), up - .05), 'rubble', STONE)
    m = wide / 2 - .5; n = int((up - low) / .165) if B.fine(.12) else 1      # the way up: from the ground in the porch, then between the walls
    if B.fine(.3):
        F = lambda t, x, z: (*(a + d * t + s * x), z); first = 12 if B.fine(.12) else 3; run = 3.7
        for i in range(first):
            t, h, z = -run + run * i / first, run / first, low * (i + 1) / first; B.quad(F(t, -m - .4, 0), F(t, m + .4, 0), F(t, m + .4, z), F(t, -m - .4, z), 'ashlar', STONE); B.quad(F(t, -m - .4, z), F(t, m + .4, z), F(t + h, m + .4, z), F(t + h, -m - .4, z), 'ashlar', STONE)
        [B.quad(*(F(t, x * (m + .4), z) for t, z in (((0, 0), (0, low), (-run, .1), (-run, 0)) if x < 0 else ((-run, 0), (-run, .1), (0, low), (0, 0)))), 'ashlar', STONE) for x in (-1, 1)]
        for i in range(n):
            t, h, z = L * i / n, L / n, low + (up - low) * (i + 1) / n; B.quad(F(t, -m, z - (up - low) / n), F(t, m, z - (up - low) / n), F(t, m, z), F(t, -m, z), 'ashlar', STONE); B.quad(F(t, -m, z), F(t, m, z), F(t + h, m, z), F(t + h, -m, z), 'ashlar', STONE)
        for x in (-1, 1):      # painted walls and the boards of the roof
            q = [F(0, x * m, low), F(L, x * m, up), F(L, x * m, up + 1.25), F(0, x * m, low + 1.25)]; B.quad(*(q if x < 0 else q[::-1]), 'plaster', srgb('#b9785a')); r = [F(-.4, x * (wide / 2 + .2), low + 3.55), F(-.4, 0, low + 4.8), F(L, 0, up + 4.8), F(L, x * (wide / 2 + .2), up + 3.55)]; B.quad(*(r if x < 0 else r[::-1]), 'wood', srgb('#5a4330'))
        B.quad(F(L, -m - .5, up - .1), F(L, m + .5, up - .1), F(L, m + .5, up + 4.6), F(L, -m - .5, up + 4.6), 'plaster', srgb('#8d5a43')); g = Frame(F(L - .03, 0, up), (*s, 0), (0, 0, 1)); B.face(g, arch(1.7, 1.7, 0, 0, 10), (), 0, 'wood', srgb('#2c2019'))


def saint(B):
    """The chapel over the grave of Basil the Blessed, 1588, in the corner to the north-east."""
    x, y = BASIL; annex(B, [(11.0, 6.8), (14.1, 5.9), (14.1, 6.7), (13.9, 8.5), (10.3, 15.3), (8.4, 14.4), (5.2, 12.0), (8.4, 5.5)], 8.5, 1.5, h=2.2, w=.8); p = ring(8, 2.25, HALF, BASIL)
    B.prism(ring(8, 2.7, HALF, BASIL), 8.4, 9.7, 'brick', BRICK); crown(B, ring(8, 2.75, HALF, BASIL), 9.4, 1.2, .5, style='white', tip=.25); n = B.round(24, 8); B.lathe(BASIL, [(1.97, 9.6), (1.97, 13.4)], n, 'brick', BRICK); B.lathe(BASIL, [(1.97, 12.8), (2.1, 12.9), (2.1, 13.0), (2.0, 13.1), (2.15, 13.3), (2.3, 13.5), (2.3, 13.65), (1.2, 13.8)], n, 'plaster', WHITE)
    valance(B, ring(B.round(20, 8), 2.12, HALF, BASIL), 13.75, .34); skin = Skin(x, y, 13.95, 2.64, 5.0); a, b = srgb('#9c332a'), srgb('#2c6448'); spikes(B, skin, 18, lambda k, j: a if (j + k // 2) % 2 else b, .5); foot(B, skin, 0); cross(B, x, y, 20.2, 5.0, AXIS + math.pi / 2)


def bell(B):
    """The bell tower of the 1680s: a square of arches, an open octagon, a tall tent of tiles with windows for the sound."""
    x, y = BELL; t = math.atan2(-10.2 + 12.4, 30.9 - 22.2); u, v = np.array([math.cos(t), math.sin(t)]), np.array([-math.sin(t), math.cos(t)]); sq = lambda a, b: [tuple(np.array(BELL) + u * i * a + v * j * b) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; p = sq(4.2, 4.0)
    for i in range(4):
        f, w = wall(p[i], p[(i + 1) % 4]); o = arch(2.5, 2.6, 0, .4, B.round(18, 5)); holes = [o] + [slit(B, f, .5, 1.3, 2.5) for _ in ()]
        B.face(f, rect(w, 9.0), holes, 0, 'brick', BRICK); B.sides(f, o, -1.4, 0, 'plaster', WHITE, True); B.face(f, o, (), -1.4, 'wood', srgb('#4a3322')); B.hood(f, arch(3.1, 2.6, 0, .4, B.round(18, 5))[2:], o[2:], 0, .14, 'plaster', WHITE)
        for s in (-1, 1):
            B.box(f, s * w * .42 - .32, s * w * .42 + .32, .5, 8.2, 0, .18, 'brick', BRICK); B.box(f, s * w * .42 - .2, s * w * .42 + .2, .9, 7.9, 0, .23, 'plaster', WHITE)
            if B.fine(.3):
                g = f.move(s * w * .25); B.slab(g, rect(1.3, 2.2, 0, 5.6), 0, .1, 'plaster', WHITE, [rect(1.0, 1.9, 0, 5.75)]); flowers(B, g, -.5, .5, 5.75, 7.65, .03)
        B.box(f, -w / 2, w / 2, 0, .8, 0, .25, 'rubble', STONE)
    string(B, p, 5.0, .16, .25); string(B, p, 8.2, .2, .25); hip(B, p, 9.0, 1.5, .5, .72); o = ring(8, 3.5 / .9487, t + math.pi / 8, BELL)
    for i in range(8):      # the ringers' floor
        f, w = wall(o[i], o[(i + 1) % 8], 9.6); h = arch(1.55, 1.55, 0, .95, B.round(16, 5)); B.slab(f, rect(w, 4.0), -.6, 0, 'brick', BRICK, [h]); B.hood(f, arch(1.95, 1.55, 0, .95, B.round(16, 5))[2:], h[2:], 0, .08, 'plaster', WHITE); B.box(f, -.775, .775, .35, .95, .0, .1, 'plaster', WHITE)
        for s in (-1, 1):
            B.lathe(f(s * w / 2, 0, .03)[:2], [(.24, 9.6), (.24, 10.4), (.3, 10.45), (.3, 10.6), (.22, 10.65), (.22, 12.2), (.3, 12.3), (.3, 12.5), (.24, 13.4)], B.round(12, 5), 'plaster', WHITE) if s > 0 else None
    if B.fine(.3):
        for a, r in ((.4, .75), (2.6, .55), (4.4, .45)):
            q = (x + 1.2 * math.cos(a), y + 1.2 * math.sin(a)); B.lathe(q, [(r, 10.9), (r * .82, 11.05), (r * .66, 11.45), (r * .58, 11.9), (r * .42, 12.1), (.05, 12.2)], 24, 'copper', srgb('#5b4a2c')); B.beam((*q, 12.15), (*q, 13.4), .08, .08, 'iron', DARK)
    B.face(Frame((0, 0, 9.9), (1, 0, 0), (0, 1, 0)), o, (), 0, 'wood', srgb('#4a3322')); B.face(Frame((0, 0, 13.5), (1, 0, 0), (0, -1, 0)), [(a, -b) for a, b in o], (), 0, 'plaster', WHITE)
    string(B, o, 13.1, .18, .2); B.moulding(o, [(.05, 13.3), (.3, 13.5), (.34, 13.65)], 'plaster', WHITE); B.prism(grow(o, .3), 13.55, 13.65, 'seam', ROOF); crown(B, ring(8, 3.75 / .9487, t + math.pi / 8, BELL), 13.65, 1.5, .7, style='white'); r0, r1, z0, z1 = 3.5, .5, 13.65, 28.2
    tent(B, 8, t + math.pi / 8, BELL, r0, r1, z0, z1, 'scales', srgb('#33553c'), (WHITE, srgb('#b04a34'), srgb('#d8b04e')), rib=.075)
    for row, (z, s) in enumerate(((16.2, 1.), (19.2, .82), (21.9, .66))):
        for i in range(8):
            if B.fine(.5 * s) and (row < 2 or i % 2 == 0):
                k = (z - z0) / (z1 - z0); r = (r0 + (r1 - r0) * k) * math.cos(math.pi / 8); a = t + math.pi / 4 * (i + 1); f = Frame((x + (r + .12) * math.cos(a), y + (r + .12) * math.sin(a), z - .2), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); f = Frame(f.at, f.x, f.y)
                h = arch(.42 * s, .62 * s, 0, .25 * s, 8); B.slab(f, [(-.5 * s, 0), (.5 * s, 0), (.5 * s, 1.35 * s), (0, 1.8 * s), (-.5 * s, 1.35 * s)], -.75, .08, 'plaster', WHITE, [h]); B.face(f, h, (), -.3, 'paint', DARK); B.hood(f, [(.62 * s, 1.3 * s), (0, 1.95 * s), (-.62 * s, 1.3 * s)], [(.5 * s, 1.3 * s), (0, 1.75 * s), (-.5 * s, 1.3 * s)], -.7, .14, 'brick', BRICK)
    n = B.round(16, 6); B.lathe(BELL, [(.52, 28.1), (.7, 28.2), (.7, 28.35), (.5, 28.45), (.5, 29.3), (.72, 29.45), (.72, 29.6), (.4, 29.7)], n, 'plaster', WHITE); skin = Skin(x, y, 29.65, .86, 1.8); B.lathe(BELL, list(zip(skin.r, skin.z + 29.65))[::12], B.round(28, 7), 'paint', GREEN); cross(B, x, y, 31.7, 2.9, AXIS + math.pi / 2)


def build(B):
    add = B.add; B.add = lambda p, n, uv, f, stuff, color, gloss=1.: add(p, n, uv, f, stuff, color, .4 if stuff == 'brick' else gloss)
    [podium(B, at, r) for at, r in ((N, 4.05), (S, 4.05), (E, 4.05), (W, 4.42))]; centre(B); big(B, N, 'N'); big(B, S, 'S'); big(B, E, 'E'); west(B, W)
    for at, k in ((NW, 'NW'), (NE, 'NE'), (SE, 'SE'), (SW, 'SW')):
        small(B, at, k)
    gallery(B); bell(B); saint(B)
    for p in ((-25.25, 9.94), (-4.02, -29.7)):
        porch(B, p)
    stairs(B, (-23.55, 6.7), (-20.7, 1.15), 2.0, 5.65); stairs(B, (-5.55, -26.7), (-8.4, -21.6), 2.0, 5.65)
    for p in ((-20.81, 1.42), (-7.86, -22.84)):
        tower(B, p, 10.6, 2.1, 6.0)
    annex(B, [(-.4, 14.6), (-.3, 14.4), (6.6, 18.0), (6.2, 18.7), (4.1, 22.7), (-2.8, 19.1)], 7.5, 1.6, h=1.8)
    annex(B, [(10.3, 15.3), (13.9, 8.5), (16.4, 10.0), (16.8, 11.0), (16.7, 12.8), (16.2, 14.2), (15.4, 15.6), (14.1, 16.4), (12.9, 16.5), (12.9, 18.1), (12.5, 19.1), (11.9, 20.0), (11.0, 20.5), (10.0, 20.7), (6.2, 18.7), (6.6, 18.0), (8.4, 14.4)], 5.5, 1.5)
    annex(B, [(14.6, .1), (12.3, -1.0), (14.7, -5.7), (17.6, -4.3), (19.0, -3.5), (19.9, -2.5), (20.2, -1.0), (19.8, .3), (19.0, 1.3), (17.7, 1.6), (15.8, 1.4), (14.9, 1.0)], 5.5, 1.5)
    annex(B, [(17.6, -4.3), (19.6, -11.9), (22.4, -12.2), (21.0, -4.0)], 6.5, .8)


PLACE = dict(name='basil', lat=55.75252, lon=37.62309, clear=36)
