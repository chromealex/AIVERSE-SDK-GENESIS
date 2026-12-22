"""The gardens of the Trocadero between the Palais de Chaillot and the river, 1937: the front of the terrace with its stairs, the walls along both drives, the platform of the water
cannons, the rims of the long basin, statues, lamps. Plan of the open map; heights and ornament after photographs. The figures are ours and only stand where the sculptures of
the thirties stand: their makers' rights are not touched."""
import math

import numpy as np

from kit import Frame, grow, rect, srgb, wall
from places_kit import *

STONE, PALE, WORN, GOLD, BRONZE, DOOR, PANE = srgb('#c4b79b'), srgb('#d2c7ae'), srgb('#a3977f'), srgb('#c49a45'), srgb('#5b5340'), srgb('#54483a'), srgb('#46545c')
IRON, GLASS, FOAM = srgb('#38423e'), srgb('#d9d6c8'), srgb('#e6ecec')
TOP, HALL, SIDE = 64.5, 52.6, 58.3
HILL = [(-690, 66), (-620, 63.5), (-585, 56), (-553, 49.5), (-520, 45.6), (-480, 43), (-440, 39.6), (-400, 36), (-345, 34)]
DRIVE = [(-553, 44.5), (-400, 34.6), (-345, 34)]
hill, drive = (lambda a: along(HILL, a)), (lambda a: along(DRIVE, a))


LAWN = srgb('#5a6e2c')      # grass where the ground has fallen away behind a wall


def standing(B, p, q, z0, z1, color=STONE, thick=0.):
    """A wall from p to q as seen from outside, p on the left; z0 and z1 numbers or a pair for the two ends."""
    y0, y1 = np.broadcast_to(z0, 2), np.broadcast_to(z1, 2); l = math.dist(p, q); B.quad((*p, y0[0]), (*q, y0[1]), (*q, y1[1]), (*p, y1[0]), 'ashlar', color, [(0, y0[0] - 20), (l, y0[1] - 20), (l, y1[1] - 20), (0, y1[0] - 20)])


def statue(B, kind, a, b, z, high, turn, block, wide, stuff='ashlar', color=PALE):
    q = lambda k: [(a - k, b - k), (a + k, b - k), (a + k, b + k), (a - k, b + k)]; solid(B, q(wide / 2), z - .6, z + block, 'ashlar', PALE)
    if B.fine(.3):
        B.moulding(q(wide / 2), [(.12, z), (.12, z + .22), (0, z + .34)], 'ashlar', PALE); B.moulding(q(wide / 2), [(0, z + block - .3), (.1, z + block - .18), (.1, z + block + .02), (-.1, z + block + .04)], 'ashlar', PALE)
    if B.fine(3.) or high > 4:
        figure(B, kind, (a, b, z + block), high, turn, stuff, color)


def floors(B):
    """What hides the ground where it falls behind the walls (Relief.h): the edge of the terrace, the landings, the platform of the cannons with its two basins."""
    slab, water = srgb('#d3c8b0'), srgb('#4d6a6c'); z = TOP + .04; B.quad((-626, -43.4, z), (-585.4, -43.4, z), (-585.4, 43.4, z), (-626, 43.4, z), 'ashlar', slab)
    B.quad((-586, -22.5, HALL), (-572.3, -22.5, HALL), (-572.3, 22.5, HALL), (-586, 22.5, HALL), 'ashlar', slab)
    for s in (-1, 1):
        level(B, [(-587, s * 42.6), (-572.3, s * 42.6), (-572.3, s * 55.6), (-587, s * 55.6)], SIDE, 'ashlar', slab); level(B, [(-586, s * 21.6), (-572.3, s * 21.6), (-572.3, s * 43), (-586, s * 43)], 48.5, 'ashlar', STONE)
        level(B, [(-531, s * 12.4), (-520.4, s * 12.4), (-520.4, s * 23.2), (-531, s * 23.2)], 41.45, 'glass', water)
    for y0, y1 in ((-56, -43.4), (43.4, 56)):
        B.quad((-626, y0, z), (-599, y0, z), (-599, y1, z), (-626, y1, z), 'ashlar', slab)
    for y0, y1, tint in ((-30.6, -2.6, LAWN), (-2.6, 2.6, srgb('#b3a88f')), (2.6, 30.6, LAWN)):
        lo, hi = drive(-550) + .05, drive(-544 if y0 == -2.6 else -538.9) + .05; x = -544 if y0 == -2.6 else -538.9; B.quad((-550, y0, lo), (x, y0, hi), (x, y1, hi), (-550, y1, lo), 'concrete', tint)
    z = 41.2; holes = [[(-531, s * 12.4), (-520.4, s * 12.4), (-520.4, s * 23.2), (-531, s * 23.2)] for s in (-1, 1)]; level(B, [(-538.9, -30.6), (-517.1, -30.6), (-517.1, -11.6), (-523.7, -11.6), (-523.7, 11.6), (-517.1, 11.6), (-517.1, 30.6), (-538.9, 30.6)], z, 'ashlar', slab, holes)
    top = drive(-538.9) + .12
    for y0, y1 in ((-30.6, -12), (12, 30.6)):
        standing(B, (-538.8, y0), (-538.8, y1), 40., top + .35); bar(B, (-538.8, y0, top + .35), (-538.8, y1, top + .35), (1, 0, 0), 0, .14, -.3, .1, 'ashlar', PALE)
    stairs(B, (-538.9, 0), (-544., 0), 23.6, z, top - .05, 18, 'ashlar', PALE)


def front(B):
    """Below the terrace: the doors of the theatre between piers, the flights to the side landings, the wall over the garden."""
    a0 = -585.4; f, l = wall((a0, -21.6), (a0, 21.6), HALL); holes = []; high = TOP - HALL
    for k in range(9):
        x = (k - 4) * 4.5; o = rect(3., 7.6, x, .02); holes.append(o); B.sides(f, o, -1., 0, 'ashlar', PALE, True); B.face(f, o, (), -1., 'glass', PANE)
        if B.fine(.3):
            for u in (-1.5, -.75, 0, .75, 1.42):
                B.box(f, x + u - .04, x + u + .08, 0, 7.6, -1., -.86, 'iron', DOOR)
            for y in (2.6, 5.1):
                B.box(f, x - 1.5, x + 1.5, y, y + .16, -1., -.84, 'iron', DOOR)
        B.box(f, x + 1.95, x + 2.55, 0, 8.6, 0, .35, 'ashlar', PALE) if k < 8 and B.fine(.5) else None
    B.face(f, rect(l, high), holes, 0, 'ashlar', STONE); B.box(f, -l / 2, l / 2, high - .9, high - .1, 0, .3, 'ashlar', PALE); B.box(f, -l / 2, l / 2, 8.7, 9.2, 0, .45, 'ashlar', PALE)
    for s in (-1, 1):
        o = lambda a, b: (a, s * b); side = lambda p, q, *r: standing(B, *((p, q) if s > 0 else (q, p)), *r)
        side(o(a0, 21.6), o(a0, 43.), HALL - .5, TOP); stairs(B, o(-579, 22.5), o(-579, 42.6), 12.4, HALL, SIDE, 34, 'ashlar', PALE)      # up from the hall to the side landing
        stairs(B, o(-586.4, 49.4), o(-599., 49.4), 11.6, SIDE, TOP, 38, 'ashlar', PALE)      # and on to the terrace
        for b in (43.4, 55.4):
            p, q = (np.array([-586., s * b, SIDE]), np.array([-599., s * b, TOP])); n = (0, s * (1 if b > 50 else -1), 0); bar(B, *((p, q) if (b > 50) == (s > 0) else (q, p)), n, -7., 1., -.25, .25, 'ashlar', STONE); bar(B, *((p, q) if (b > 50) == (s > 0) else (q, p)), n, 1., 1.14, -.32, .32, 'ashlar', PALE)
        side(o(a0, 43.), o(a0, 43.65), SIDE - .5, TOP); side(o(-586, 55.1), o(-572.3, 55.1)[::1], 40., SIDE + 1.); B.quad(*(lambda q: q if s > 0 else q[::-1])([(-572.3, s * 55.6, 40.), (-586, s * 55.6, 40.), (-586, s * 55.6, SIDE + 1.), (-572.3, s * 55.6, SIDE + 1.)]), 'ashlar', STONE)
        level(B, [o(-586, 55.1), o(-572.3, 55.1), o(-572.3, 55.6), o(-586, 55.6)], SIDE + 1., 'ashlar', PALE)
        standing(B, *((o(-572.3, 43), o(-572.3, 55.6)) if s > 0 else (o(-572.3, 55.6), o(-572.3, 43))), 42., SIDE); standing(B, *((o(-572.3, 21.6), o(-572.3, 43)) if s > 0 else (o(-572.3, 43), o(-572.3, 21.6))), 42., (HALL, SIDE) if s > 0 else (SIDE, HALL))
        for p, q, z in ((o(-572.4, 43), o(-572.4, 55.3), SIDE), (o(-572.4, 22.5), o(-572.4, 43), (HALL, SIDE))):
            z = np.broadcast_to(z, 2); balustrade(B, (p, q), z, 'ashlar', PALE)
        path = [o(a0 + .1, 21.6), o(a0 + .1, 43.2)]; parapet(B, path if s > 0 else path[::-1], TOP, .95, .5, 'ashlar', PALE, .1)
        statue(B, 'woman', -571.6, s * 22.4, HALL, 2.6, 0, 2.2, 1.5)
        for k, a in enumerate((-639, -650, -660.5, -671)):      # the eight golden figures of the terrace
            statue(B, 'man' if k % 3 == 2 else 'woman', a, s * 23.2, TOP, 2.35, -90 * s + (k * 23) % 40 - 20, 1.75, 1.05, 'gold', GOLD)
        statue(B, 'man', -619, s * 48.5, TOP, 6.4, 0, 3.1, 4.6, 'copper', BRONZE)      # the two bronze giants before the pavilions
    path = [(a0 + .1, -21.6), (a0 + .1, 21.6)]; parapet(B, path, TOP, .95, .5, 'ashlar', PALE, .1); standing(B, (-572.3, -21.6), (-572.3, 21.6), 44., HALL); balustrade(B, [(-572.4, -21.4), (-572.4, 21.4)], HALL, 'ashlar', PALE)
    for a in np.arange(-684, -592, 13.):
        for s in (-1, 1):
            lantern(B, (a, s * 34., TOP), 6.4, IRON, GLASS)


def walls(B):
    """Low walls that hold the gardens over the drives, their piers and flights of steps."""
    for s in (-1, 1):
        for b, a0, a1, lo, hi in ((46.3, -564., -402., drive, lambda a: min(drive(a) + 1.7, hill(a))), (54.5, -572., -410., lambda a: min(drive(a) + 1.7, hill(a)), hill)):
            cut = np.linspace(a0, a1, 15); gap = (-522.7, -433.6)
            for a, c in zip(cut, cut[1:]):
                if any(a < g < c for g in gap):
                    g = next(g for g in gap if a < g < c); parts = ((a, g - 1.7), (g + 1.7, c))
                    stairs(B, (g, s * (b - 1.6)), (g, s * (b + 1.)), 3.2, lo(g), max(hi(g), lo(g) + .3), max(3, round((hi(g) - lo(g)) / .16)), 'ashlar', PALE)
                else:
                    parts = ((a, c),)
                for p, q in parts:
                    if hi(p) - lo(p) < .15 and hi(q) - lo(q) < .15:
                        continue
                    u, v = np.array([p, s * b, hi(p) + .45]), np.array([q, s * b, hi(q) + .45]); n = np.array([0, -s, 0.]); e = (v, u) if s > 0 else (u, v); bar(B, *e, n, -4.2, 0, -.25, .25, 'ashlar', STONE)
                    if B.fine(.3):
                        bar(B, *e, n, 0, .16, -.33, .33, 'ashlar', PALE)
                    y, w_ = s * (b + .2), s * (b + 5.5); r = [(p, y, hi(p) + .03), (q, y, hi(q) + .03), (q, w_, hi(q) + .03), (p, w_, hi(p) + .03)]; B.quad(*(r if s > 0 else r[::-1]), 'concrete', LAWN if b > 50 else srgb('#b3a88f'))      # over the ground where it falls behind the wall
        # Hedges clipped square along the lawns of the basin have their own trees in the ground; here only the benches of stone between the stairs.
        for a in np.arange(-505, -400, 21.):
            z = drive(a); solid(B, [(a - 1.1, s * 43.4), (a + 1.1, s * 43.4), (a + 1.1, s * 43.95), (a - 1.1, s * 43.95)], z + .38, z + .5, 'ashlar', PALE); [solid(B, [(a + u - .12, s * 43.45), (a + u + .12, s * 43.45), (a + u + .12, s * 43.9), (a + u - .12, s * 43.9)], z - .2, z + .38, 'ashlar', STONE, False) for u in (-.8, .8)] if B.fine(.3) else None
        for a in np.arange(-545, -390, 19.):
            lantern(B, (a, s * 32.9, drive(a)), 5.6, IRON, GLASS)
        statue(B, 'horse', -525.7, s * 17.8, 41.2, 2.5, 0 if s < 0 else 180, 1., 2.2, 'copper', srgb('#a58a4a'))
        statue(B, 'man' if s < 0 else 'woman', -539, s * 12.4, 44., 3., 0, 1.3, 1.4)


def rim(B, outline, z, wide, high, water, closed=True):
    """A kerb of stone round a sheet of water: its top `high` over z, inside down to the water."""
    q = np.asarray(outline, float); area = np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]); q = q if area > 0 else q[::-1]; out = grow(q, wide); f = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0))
    B.face(f, [tuple(v) for v in out], [[tuple(v) for v in q]], z + high, 'ashlar', PALE); B.sides(f, out, z - .6, z + high, 'ashlar', STONE); B.sides(f, q, water - .5, z + high, 'ashlar', WORN, True)


def bow(half, end, deep, start, n):
    return [(start, half), (start, -half)] + [(end + deep * math.cos(t), half * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, n + 1)]


def basins(B):
    z = 35.2; n = B.round(48, 10); rim(B, bow(12.1, -414, 12.1, -522.6, n), z, 1.3, .42, z)
    # The platform of the cannons: its front falls to the basin in three sheets of water.
    for y0, y1, a in ((-11.6, 11.6, -523.7),):
        standing(B, (a, y0), (a, y1), 33., 41.2)
        for k, (h, d) in enumerate(((39.2, 1.1), (37.3, 2.4))):
            solid(B, [(a, y0 + .3), (a + d, y0 + .3), (a + d, y1 - .3), (a, y1 - .3)], 33., h, 'ashlar', PALE)
    for s in (-1, 1):
        o = lambda a, b: (a, s * b); w = lambda p, q, z0, z1: standing(B, *((p, q) if s > 0 else (q, p)), z0, z1)
        w(o(-517.1, 11.6), o(-517.1, 30.6), 33., 41.2); q = [(-523.7, s * 11.6, 33.), (-517.1, s * 11.6, 33.), (-517.1, s * 11.6, 41.2), (-523.7, s * 11.6, 41.2)]; B.quad(*(q if s > 0 else q[::-1]), 'ashlar', STONE)
        q = [(-517.1, s * 30.6, 33.), (-539, s * 30.6, 40.), (-539, s * 30.6, 41.3), (-517.1, s * 30.6, 41.3)]; B.quad(*(q if s > 0 else q[::-1]), 'ashlar', STONE)
        balustrade(B, [o(-517.3, 11.8), o(-517.3, 30.4)], 41.2, 'ashlar', PALE, .9); rim(B, [o(-531, 12.4), o(-520.4, 12.4), o(-520.4, 23.2), o(-531, 23.2)], 41.2, .5, .4, 41.2); rim(B, [o(-512.6, 14.6), o(-504.6, 14.6), o(-504.6, 29.6), o(-512.6, 29.6)], z, .5, .42, z)
        for b in np.arange(14.5, 29, 1.95):      # the cannons: bronze barrels that point over the basin at the tower
            p = np.array([-515.8, s * b, z]); solid(B, [(-516.9, s * b - .4), (-515.2, s * b - .4), (-515.2, s * b + .4), (-516.9, s * b + .4)], z - .5, z + 1.3, 'ashlar', PALE)
            B.tube([p + (-.7, 0, 1.5), p + (.2, -.0132 * s * b * .9, 2.), p + (1.5, -.0132 * s * b * 2.2, 2.75)], [.22, .19, .13], B.round(10, 5), 'copper', BRONZE) if B.fine(.2) else None
        for a in np.arange(-505, -414, 5.9):      # small round nozzles in pairs
            for b in (6., 8.6):
                B.lathe((a, s * b), [(.32, -.2), (.32, .1), (.12, .16), (.09, .34), (.0, .35)], B.round(10, 5), 'copper', BRONZE, z=z) if B.fine(.3) else None


def build(B):
    floors(B); front(B); walls(B); basins(B); settle(B)
