"""The Seine by the Eiffel Tower: the walls of both quays and of the low ones by the water, stairs, the landing stage of the river boats, boats and barges at their moorings.
Lines of the quays and places of the piers from the open map; heights and boats after photographs, the boats are types without names or marks of a company."""
import math

import numpy as np

from kit import Frame, srgb
from places_kit import *

STONE, PALE, WORN, SETTS, IRON = srgb('#b3a78f'), srgb('#c0b59d'), srgb('#8f8570'), srgb('#8e887c'), srgb('#39433f')
WHITE, GREY, PANE, DECK, TIMBER = srgb('#d9d8d3'), srgb('#8b9094'), srgb('#4e6068'), srgb('#8a8378'), srgb('#7a5b41')
REACH = 425


def hull(B, place, long, wide, high, draught, color, sharp=2.2, stuff='paint', keel=None):
    """A ship's body along the line of `place`; returns the outline of its deck."""
    n, m = B.round(26, 6), B.round(8, 3); s = np.linspace(-1, 1, n + 1); w = wide / 2 * (1 - np.abs(s) ** (sharp * 2.4)) ** .55; w = np.maximum(w, .02); sheer = high + .55 * np.abs(s) ** 4
    t = np.linspace(0, 1, m + 1)
    for e in (1, -1):
        P = np.array([[place(x * long / 2 * (1 - .035 * (1 - v)), e * k * (.72 + .28 * v ** .5), -draught + (draught + z) * v) for x, k, z in zip(s, w, sheer)] for v in t]); P = P if e < 0 else P[:, ::-1]
        U = np.stack(np.broadcast_arrays(np.linspace(0, long, n + 1)[None], (t * (draught + high))[:, None]), -1); B.grid(P, U, stuff, color)
    o = [(x * long / 2, k) for x, k in zip(s, w)] + [(x * long / 2, -k) for x, k in zip(s[::-1], w[::-1])]; return o, sheer


def ship(b0, off, turn=0.):
    """Coordinates of a boat moored along the left quay: (along, across, up) to the axes of the place."""
    d = np.array([along(LEFT_EDGE, b0 + 20) - along(LEFT_EDGE, b0 - 20), 40.]); d /= np.linalg.norm(d); n = np.array([-d[1], d[0]]); c = np.array([along(LEFT_EDGE, b0), b0]) + n * off
    if turn:
        d, n = -d, -n
    return lambda x, y, z: np.array([*(c + d * x + n * y), WATER + z])


def body(B, place, x0, x1, half, z0, z1, stuff, color, slope=0.):
    """A house on the deck; its ends lean in by slope."""
    q = [(x0, -half), (x1, -half), (x1, half), (x0, half)]; r = [(x0 + slope, -half + slope * .25), (x1 - slope, -half + slope * .25), (x1 - slope, half - slope * .25), (x0 + slope, half - slope * .25)]
    for i in range(4):
        a, b, c, d = q[i], q[(i + 1) % 4], r[(i + 1) % 4], r[i]; B.quad(place(*a, z0), place(*b, z0), place(*c, z1), place(*d, z1), stuff, color)
    B.quad(*(place(*p, z1) for p in r), stuff, color)


def bars(B, place, x0, x1, half, z0, z1, step, color, w=.09, both=True):
    if B.fine(.16):
        for x in np.arange(x0, x1 + .01, step):
            for y in (-half, half):
                B.beam(place(x, y, z0), place(x, y, z1), w, w, 'paint', color)


def rails(B, place, pts, z, high, color):
    if not B.fine(.16):
        return
    for a, b in zip(pts, pts[1:]):
        for h in (high, high * .5):
            B.beam(place(*a, z + h), place(*b, z + h), .045, .045, 'iron', color)
        l = math.dist(a, b)
        for t in np.linspace(0, 1, max(1, round(l / 1.6)) + 1)[:-1]:
            p = np.add(a, np.subtract(b, a) * t); B.beam(place(*p, z), place(*p, z + high), .045, .045, 'iron', color)


def glassboat(B, place, long=60., wide=9.4, seed=0):
    """A boat for a view of the city: a low hull, a long saloon wholly of glass, an open deck astern."""
    r = np.random.default_rng(seed); band = (srgb('#38546e'), srgb('#7d3a34'), srgb('#3c5a48'), srgb('#c2a14a'))[seed % 4]; o, _ = hull(B, place, long, wide, 1.35, .9, WHITE, 2.6); B.face(at_deck(place, 1.3), o, (), 0, 'paint', srgb('#a7a59d')); h = wide / 2 - .75; x0, x1 = -long * .24, long * .36
    n, m = B.round(12, 4), max(1, round((x1 - x0) / 2.4)) if B.fine(1.) else 4; t = np.linspace(0, math.pi, n + 1); ring_ = [(h * np.sign(math.cos(k)) * abs(math.cos(k)) ** .55, 1.3 + 2.75 * abs(math.sin(k)) ** .6) for k in t]
    P = np.array([[place(x, y, z) for x in np.linspace(x0, x1, 5)] for y, z in ring_]); U = np.stack(np.broadcast_arrays(np.linspace(0, x1 - x0, 5)[None], np.linspace(0, 12, n + 1)[:, None]), -1); B.grid(P[::-1], U, 'glass', srgb('#53666c'))
    for x in (x0, x1):
        c = [place(x, y, z) for y, z in ring_]; f = Frame(place(x, 0, 0), place(x, 1, 0) - place(x, 0, 0), (0, 0, 1)) if x > 0 else Frame(place(x, 0, 0), place(x, -1, 0) - place(x, 0, 0), (0, 0, 1)); B.face(f, [((y if x > 0 else -y), z) for y, z in ring_] + [(-h if x > 0 else h, 1.3)], (), .01, 'glass', PANE)
    if B.fine(.12):
        for x in np.linspace(x0, x1, m + 1):
            B.tube([place(x, y * 1.006, z + .02) for y, z in ring_], .055, 4, 'paint', WHITE)
        for y, z in (ring_[2], ring_[-3], ring_[n // 2]):
            B.beam(place(x0, y, z + .03), place(x1, y, z + .03), .08, .08, 'paint', WHITE)
    e = np.linspace(-.90, .90, 19)
    for s in (-1, 1):      # the stripe on the hull
        q = [place(x * long / 2 * .995, s * (wide / 2 * (1 - abs(x) ** 6.24) ** .55 + .02), 0) for x in e]
        for a, b in zip(q, q[1:]):
            a, b = (a, b) if s < 0 else (b, a); B.quad(a + (0, 0, .75), b + (0, 0, .75), b + (0, 0, 1.12), a + (0, 0, 1.12), 'paint', band)
    body(B, place, long * .37, long * .425, h * .55, 1.3, 3.5, 'paint', WHITE, .3); body(B, place, long * .374, long * .421, h * .56, 2.4, 3.1, 'glass', PANE)
    a = -long * .43; body(B, place, a, x0 - 1.2, h * .9, 1.3, 1.5, 'wood', DECK); rails(B, place, [(x0, h + .3), (a, h + .1), (a - 1.5, h * .5), (a - 1.5, -h * .5), (a, -h - .1), (x0, -h - .3)], 1.3, 1.05, WHITE)
    if B.fine(.3):      # rows of seats
        for x in np.arange(a + .8, x0 - 1.6, 1.):
            for s in (-1, 1):
                body(B, place, x, x + .42, 0, 1.5, 1.5, 'paint', band) if False else B.beam(place(x, s * .5, 1.92), place(x, s * h * .82, 1.92), .42, .06, 'paint', band); B.beam(place(x - .22, s * .5, 2.2), place(x - .22, s * h * .82, 2.2), .05, .45, 'paint', band)


def at_deck(place, z):
    o = place(0, 0, z); return Frame(o, place(1, 0, z) - o, place(0, 1, z) - o)


def barge(B, place, long=38.5, wide=5.05, seed=0):
    """A barge made a dwelling: a black or green hull, a long low cabin with portholes, a wheelhouse, plants and a deck of planks."""
    r = np.random.default_rng(seed + 40); dark = (srgb('#2b2f33'), srgb('#2f4238'), srgb('#4a2d2a'), srgb('#2c3a50'))[seed % 4]; cab = (srgb('#cfc7b4'), srgb('#8d9a90'), srgb('#d6d3ca'), srgb('#b08f62'))[(seed * 3 + 1) % 4]
    o, _ = hull(B, place, long, wide, 1.5, 1., dark, 3.4); B.face(at_deck(place, 1.44), o, (), 0, 'wood', DECK); x0, x1 = -long * .20, long * .36; h = wide / 2 - .6; body(B, place, x0, x1, h, 1.44, 2.5, 'paint', cab, .12); body(B, place, x0 - .1, x1 + .1, h + .08, 2.5, 2.58, 'paint', dark)
    w = -long * .33; body(B, place, w - 1.7, w + 1.5, h * .8, 1.44, 2.5, 'wood', TIMBER); body(B, place, w - 1.66, w + 1.46, h * .79, 2.5, 3.35, 'glass', PANE); body(B, place, w - 1.9, w + 1.7, h * .92, 3.35, 3.47, 'paint', cab)
    for x in np.arange(x0 + 1.2, x1 - .6, 2.1) if B.fine(.5) else ():
        for s in (-1, 1):
            f = Frame(place(x, s * (h - .03), 2.0), place(x - s, 0, 0) - place(x, 0, 0), (0, 0, 1)); B.box(f, -.45, .45, -.26, .26, 0, .05, 'paint', WHITE); B.box(f, -.37, .37, -.19, .19, .05, .06, 'glass', PANE)
    if B.fine(.3):
        for x in (w - 1.7, w + 1.5, w - .1):
            for y in (-h * .8, h * .8):
                B.beam(place(x, y, 2.5), place(x, y, 3.4), .1, .1, 'wood', TIMBER)
        for k in range(9):      # pots with greenery, chairs, a table under a sunshade
            x, y = r.uniform(x0 + 1, x1 - 1), r.uniform(-h * .7, h * .7); p = place(x, y, 2.58); B.lathe(p[:2], [(.0, 0), (.16, 0), (.22, .36), (.0, .34)], 8, 'brick', srgb('#a2603f'), z=p[2]); B.globe((p[0], p[1], p[2] + .62), r.uniform(.28, .5), B.round(10, 5), 'flowers', srgb('#5f7a40'))
        p = place(x1 + 2.6, 0, 1.44); B.lathe(p[:2], [(.04, 0), (.04, 2.1), (.03, 2.4)], 6, 'wood', TIMBER, z=p[2]); B.lathe(p[:2], [(1.4, 2.0), (.0, 2.55)], 8, 'paint', srgb('#d8cfb6'), z=p[2]); B.lathe(p[:2], [(1.38, 1.98), (.0, 2.5)][::-1], 8, 'paint', srgb('#b8b09a'), z=p[2])
    rails(B, place, [(x0 - 1, wide / 2 - .15), (x1 + 3.2, wide / 2 - .18)], 1.44, .8, WHITE); rails(B, place, [(x0 - 1, -wide / 2 + .15), (x1 + 3.2, -wide / 2 + .18)], 1.44, .8, WHITE)
    if B.fine(.5):
        a = place(x0 - 1.6, -wide / 2 + .2, 1.5); b = place(x0 - 1.6, -wide / 2 - 2.4, LOW - WATER + .1); B.beam(a, b, 1., .1, 'wood', TIMBER)


def quays(B):
    for table, edge, high, s in ((RIGHT_WALL, RIGHT_EDGE, RIGHT, 1), (LEFT_WALL, LEFT_EDGE, LEFT, -1)):      # s: which way the river is
        for b0, b1 in ((-REACH, -17.6), (17.6, REACH), (-17.6, 17.6)):
            under = b0 == -17.6; p = line(table, b0, b1, 8 if B.detail < 3 else 40, .12 * s); u = 0.
            for a, b in zip(p, p[1:]):
                q = (a, b) if s > 0 else (b, a); q = [np.array([*v, 0.]) for v in q]; l = np.linalg.norm(q[1] - q[0]); d = (q[1] - q[0]) / l; n = np.array([d[1], -d[0], 0]) ; n = n if n[0] * s > 0 else -n; q = q if np.dot(np.cross(d, (0, 0, 1)), n) > 0 else q[::-1]; lift = lambda y: [v + (0, 0, y) for v in q]
                c = lift(26.); t = lift(high - (1.2 if under else 0)); B.quad(c[0], c[1], t[1], t[0], 'ashlar', STONE, [(u, 0), (u + l, 0), (u + l, high - 26), (u, high - 26)]); u += l
                if under:
                    continue
                e = lift(high); bar(B, *e, n, -.45, .03, -.05, .30, 'ashlar', PALE); bar(B, *e, n, .03, .98, -.42, .02, 'ashlar', STONE, False); r = [v - n * 1.6 for v in e]; B.quad(e[0] + (0, 0, .06), e[1] + (0, 0, .06), r[1] + (0, 0, .06), r[0] + (0, 0, .06), 'concrete', srgb('#a09a8c'))
                if B.fine(.16):
                    bar(B, *e, n, .98, 1.12, -.47, .07, 'ashlar', PALE, False)
        p = line(edge, -REACH, REACH, 8 if B.detail < 3 else 40); u = 0.
        for a, b in zip(p, p[1:]):      # the edge by the water: a wall, big coping stones, setts behind
            q = [np.array([*v, 0.]) for v in (a, b)]; l = np.linalg.norm(q[1] - q[0]); d = (q[1] - q[0]) / l; n = np.array([d[1], -d[0], 0]); n = n if n[0] * s > 0 else -n; q = q if np.dot(np.cross(d, (0, 0, 1)), n) > 0 else q[::-1]; lift = lambda y, k=0.: [v + n * k + (0, 0, y) for v in q]
            c, t = lift(24.5, .2), lift(LOW + .08, .1); B.quad(c[0], c[1], t[1], t[0], 'ashlar', WORN, [(u, 0), (u + l, 0), (u + l, LOW - 24.4), (u, LOW - 24.4)]); u += l
            i = lift(LOW + .08, -.7); B.quad(t[0], t[1], i[1], i[0], 'ashlar', PALE); i, j = lift(LOW + .06, -.7), lift(LOW + .06, -2.2); B.quad(i[0], i[1], j[1], j[0], 'rubble', SETTS)
            if B.fine(.16) and int(u / 8) % 3 == 0:      # a ring and a bollard
                p0 = (q[0] + q[1]) / 2; B.lathe(p0[:2] - n[:2] * 1.1, [(.18, 0), (.14, .1), (.12, .4), (.2, .48), (.18, .58), (0, .62)], 10, 'cast', IRON, z=LOW + .06); B.tube([p0 + n * .19 + d * .14 * math.cos(t) + (0, 0, LOW - .7 + .14 * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 11)], .025, 5, 'iron', IRON)
    # Stairs from the upper quay to the low one, along the wall, on both sides of the bridge.
    for table, high, s in ((LEFT_WALL, LEFT, -1), (RIGHT_WALL, RIGHT, 1)):
        wide = 2.6
        for e in (-1, 1):
            b0, b1 = e * 22.5, e * (22.5 + (high - LOW) * 2.05); f = lambda b: (along(table, b) + s * (.15 + wide / 2), b); stairs(B, f(b1), f(b0), wide, LOW, high, 26, 'ashlar', PALE); m = lambda b: np.array([along(table, b) + s * (.15 + wide + .16), b]); a, c = np.array([*m(b1), LOW]), np.array([*m(b0), high]); n = np.array([s, 0, 0.])
            q = (c, a) if np.dot(np.cross(c - a, (0, 0, 1)), n) < 0 else (a, c); z = [v + (0, 0, 1.) for v in q]; g = [np.array([v[0], v[1], LOW - .3]) for v in q]
            for k, w in ((.16, 1), (-.16, -1)):
                r = [g[0] + n * k, g[1] + n * k, z[1] + n * k, z[0] + n * k]; B.quad(*(r if w > 0 else r[::-1]), 'ashlar', STONE)
            bar(B, *z, n, 0, .1, -.2, .2, 'ashlar', PALE); solid(B, [(along(table, b0) + s * .1, b0), (along(table, b0) + s * (wide + .45), b0), (along(table, b0) + s * (wide + .45), b0 - e * 3.), (along(table, b0) + s * .1, b0 - e * 3.)], 26., high + .05, 'ashlar', STONE)


def landing(B):
    """The stage of the river boats below the tower: a long pontoon with a hall of glass, gangways, a row of flags without signs."""
    place = ship(120., 4.4); x0, x1 = -42., 42.; body(B, place, x0, x1, 3.6, -.6, .9, 'paint', srgb('#5b666c')); body(B, place, x0 + .1, x1 - .1, 3.5, .9, .94, 'wood', DECK); body(B, place, x0 + 6, x1 - 12, 2.5, .94, 3.7, 'glass', PANE); body(B, place, x0 + 5, x1 - 11, 3.3, 3.7, 4.0, 'paint', WHITE); bars(B, place, x0 + 6, x1 - 12, 2.52, .94, 3.7, 2.2, WHITE, .12)
    for y in (3.45, -3.45):
        rails(B, place, [(x0 + .2, y), (x1 - .2, y)], .94, 1.05, WHITE)
    for x in (-34., 0., 33.):
        a, b = place(x, -3.4, .95), place(x, -4.7, LOW - WATER + .12); a, b = place(x, -3.2, .95), place(x + 6.5, -4.9, LOW - WATER + .12); B.beam(a, b, 1.8, .14, 'iron', srgb('#6d7579'))
    if B.fine(.5):
        for x in np.arange(x0 + 2, x1, 10.):
            p = place(x, 3.3, .94); B.lathe(p[:2], [(.05, 0), (.04, 6.2), (.0, 6.3)], 6, 'paint', WHITE, z=p[2])
    for k, (b, off) in enumerate(((94., 13.), (157., 13.), (120., 23.2))):
        glassboat(B, ship(b, off, k == 1), seed=k)


def build(B):
    quays(B); landing(B)
    for k, (b, l) in enumerate(((-52., 38.5), (-95., 38.5), (-138., 36.), (-262., 38.5), (-304., 30.), (232., 38.5), (275., 38.5), (318., 34.))):
        barge(B, ship(b, 3.6, k % 3 == 1), l, seed=k)
    place = ship(-200., 5.6); glassboat(B, place, 48., 9., 6)
    # One boat under way in the middle of the river.
    glassboat(B, lambda x, y, z: np.array([-262. - y, 215. + x, WATER + z]), 62., 9.6, 1); settle(B)
