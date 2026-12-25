"""The battlecruiser HMS Hood at 2 800 m in the Denmark Strait, in three pieces, with the conning tower by itself.

Numbers: 262.3 m long, 31.8 m across, draught 9.8 m (en.wikipedia.org). State (expedition of 2001; Wikipedia, liquisearch.com, pbs.org/hood): the bow broke off
just ahead of turret A and lies on its port side; the longest piece, the middle, lies keel up in a crater, its starboard side gone down to the inner wall of
the fuel tanks, the plates curled outwards; a small piece of the stern rises from the bed at an angle, the rudder locked 20 degrees to port; screws lie in the field of
wreckage; the armoured conning tower lies alone. In truth hundreds of metres are between them, here they lie closer. The small damage is drawn.
"""
import math

import numpy as np

from fleet import TAU, Hulk, gunhouse, kit, sm, steps, tangle, wob, wrecks

D, WATER = 15.8, 9.8


def bow(m):
    p = m.part()
    a, b = 79, 130.6
    p.plates(a, b, [(0, WATER - .4, "hullred"), (WATER - .4, D - .02, "hullgrey")], torn=(6, 0), worn=p.eaten(5, .16, 7))
    p.broken(a, 1, 6, (4.2, 7.2, 10.2, 13.0), 46)
    p.planking(a, 129.5, worn=.36, torn=(5, 0), cols=17)
    p.gunwale(a, 130, "hullgrey", .5, 1.0, cut=(5, 1))
    p.ports(88, 124, 11.6, 3.1)
    p.ports(88, 126, 13.9, 2.6)
    v = np.linspace(0, 1, 14)
    p.line("hullgrey", np.stack([0 * v, float(p.top(1.)) * v, p.z(1., v)], 1), .16, 9)
    for s in (-1, 1):
        f = p.lift(s)
        for z in (118, 112) if s < 0 else (117,):                                                # hawse pipes: two to starboard, one to port
            c, e, g, n = p.frame_at(f, z, 13.0, s > 0)
            t = np.linspace(0, TAU, 25)
            o = np.cos(t)[:, None] * e * .8 + np.sin(t)[:, None] * g
            p.sheet_("hullgrey", np.stack([c + o * q + n * h for q, h in ((1.35, 0), (1.2, .18), (1., .2), (.85, 0))], 1), True)
            p.sheet_("hole", np.stack([c + o + n * .05, c + 0 * o + n * .05], 1), True)
            q = np.linspace(0, 1, 26)[:, None]                                                          # the cable hangs out of it
            way = c + n * .4 + q * [0, -9, 0] + np.stack([0 * q[:, 0], 0 * q[:, 0], 1.5 * np.sin(3 * q[:, 0])], 1)
            for i in range(25):
                p.link("iron", way[i], way[i + 1] - way[i], .20, .05, bool(i % 2))
        for z in (122, 108, 96):
            p.bollards((s * (float(p.half(p.s_of(z), 1)) - .8), p.y_deck(z), z))
        y = p.y_deck(104)
        p.post("iron", (s * 2.2, y, 106), [(1., 0), (1, .1), (.62, .2), (.56, .6), (.8, .85), (.75, 1.05), (0, 1.1)], 22)
    u = np.linspace(-1, 1, 21)                                                                           # the breakwater
    e = p.deck_(94 - 5 * np.abs(u), u * .82)
    p.sheet_("hullgrey", np.stack([e, e + [0, .7, -.15], e + [0, 1.25, -.35]], 1), True)
    for z in (100, 90):
        p.hatch((0, p.y_deck(z), z), .8, 1.1, .4, z == 90)
    p.bend(lambda q: q + np.stack([.35 * wob(q, 15, 3), .3 * wob(q, 13, 5), 0 * q[:, 0]], 1))
    p.pose(kit.move(0, 0, -105))
    return p


def middle(m):
    """Built upright and turned over: the bottom is what one sees."""
    p = m.part()
    a, b = -46, 61
    eat = lambda q: np.clip(.10 + .5 * (wob(q, 12, 4) + .5 * wob(q, 4, 6) - .75), 0, 1)
    p.plates(a, b, [(0, 4.6, "hullred")], torn=(9, 8), worn=eat, step=1.2)
    p.plates(a, b, [(4.6, WATER, "hullred"), (WATER, D - .02, "hullgrey")], torn=(9, 8), worn=eat, sides=(1,))
    # to starboard the plates end in tongues that curl outwards; behind the empty tanks stands their inner wall
    f = p.lift(-1)
    z, h = steps(a + 6, b - 6, .8), np.linspace(0, 1, 9)
    long = 1.2 + 1.7 * np.clip(.5 + wob(np.stack([z, 0 * z, 0 * z], 1), 7, 8) + .5 * wob(np.stack([z, 0 * z, 0 * z], 1), 2.2, 9), 0, 1.6)
    g = f(z[:, None], 4.6 + long[:, None] * h[None])
    g[..., 0] -= (long[:, None] * h[None] ** 2.2) * .85
    p.sheet_("hullred", g, True, worn=lambda q: np.clip(.15 + .5 * wob(q, 2.4, 6), 0, .9))
    wall = lambda z, y: p.lift(-1)(z, np.maximum(y, 3.5)) * [0, 1, 1] - np.stack(np.broadcast_arrays(np.maximum(p.half(p.s_of(z), .55) - 3.7, 0) + .12 * wob(np.stack(np.broadcast_arrays(0. * np.asarray(z), y, z), -1), 5, 2), 0., 0.), -1)
    p.skin("rust", wall, steps(a + 8, b - 7, 1.3), steps(3.0, 14.6, 1.1), False, worn=p.eaten(31, .30, 7))
    p.sheet_("hole", wall(steps(a + 11, b - 10, 4)[:, None], steps(3.4, 14.4, 3)[None]) + [1.2, 0, 0], True)
    for q in np.arange(a + 9, b - 8, 1.22):                                                                # frames of the tanks
        top = 4.4 + 7.5 * np.clip(.35 + .8 * wob(np.array([[q, 0, 0.]]), 23, 3)[0] + p.rng.normal(0, .18), .05, 1)
        y = np.linspace(3.2, top, 8)
        inner = wall(np.full(8, q), y)
        outer = inner - np.stack([.35 + (float(p.half(p.s_of(q), .3)) - np.abs(inner[:, 0]) - .5) * np.linspace(1, .15, 8) ** .8, 0 * y, 0 * y + .1 * wob(inner, 3, q)], 1)
        p.sheet_("rust", np.stack([inner, (inner + outer) / 2, outer], 1), True, worn=lambda r: np.clip(.16 + .4 * wob(r, 2.6, 3), 0, .9))
        p.sheet_("rust", np.stack([outer, outer + [0, 0, .16]], 1), True)
    for y in (6.3, 8.9):                                                                                   # stringers between them, broken here and there
        zz = steps(a + 9, b - 8, .7)
        e = wall(zz, np.full(len(zz), y))
        p.sheet_("rust", np.stack([e, e - [1.0, 0, 0], e - [2.0, .1, 0]], 1), True, worn=lambda r, y=y: np.clip(.30 + .8 * wob(r, 9, y), 0, 1))
    for z_, s, t in ((a, 1, 9), (b, -1, 8)):
        p.broken(z_, s, t, (3.2, 6.4, 9.2, 12.0), 60)
    for s in (-1, 1):                                                                                      # bilge keels, docking keels, the inlets of the condensers
        z = steps(-28, 44, 1.2)
        e = p.lift(s)(z, np.full(len(z), 2.0))
        p.sheet_("hullred", np.stack([e, e + [s * .62, -.62, 0], e + [s * .66, -.60, 0], e + [s * .06, .06, 0]], 1)[::-s], True, worn=lambda r: np.clip(.1 + .7 * wob(r, 11, 3), 0, 1))
        p.sheet_("hullred", np.stack([np.stack([0 * z + s * 5.2 + x, 0 * z + y, z], 1) for x, y in ((-.45, .18), (-.4, -.24), (.4, -.24), (.45, .18))], 1), True, worn=lambda r: np.clip(.05 + .6 * wob(r, 13, 5), 0, 1))
        for q in (-22, -8, 6):
            t = np.linspace(0, TAU, 25)
            c = p.lift(s)(np.float64(q), np.float64(.55))
            o = np.stack([.9 * np.cos(t), 0 * t - .3, 1.3 * np.sin(t)], 1)
            p.sheet_("iron", np.stack([c + o * [1.12, 0, 1.12] + [0, .05, 0], c + o * [1.1, 1, 1.1], c + o, c + o * [.98, -1, .98]], 1), True)
            p.sheet_("hole", np.stack([c + o * [1, .5, 1], c + o * [0, .5, 0]], 1), True)
    z = steps(a + 8, b - 7, 1.1)                                                                              # the flat keel plate
    p.sheet_("hullred", np.stack([np.stack([0 * z + x, 0 * z + y, z], 1) for x, y in ((-.85, .02), (-.8, -.10), (.8, -.10), (.85, .02))], 1), True)
    p.bend(lambda q: q + np.stack([.35 * wob(q, 21, 3), .55 * wob(q, 24, 2) - 1.4 * sm(-22, -46, q[:, 2]) * (q[:, 1] < 6) * -1, 0 * q[:, 0]], 1))
    return p


def stern(m):
    p = m.part()
    a, b = -130.4, -97
    p.plates(a, b, [(0, WATER - .4, "hullred"), (WATER - .4, D - .02, "hullgrey")], torn=(0, 6), worn=p.eaten(7, .18, 7))
    p.broken(b, -1, 6, (7.4, 10.2, 13.0), 40)
    p.planking(a + 1, b, worn=.40, torn=(0, 5), cols=17)
    p.gunwale(a + .5, b, "hullgrey", .5, 1.0, cut=(.5, 5))
    p.ports(-127, -106, 13.6, 2.7)
    y = lambda z: p.y_deck(z)
    p.cutup(-92, -122, 6.4)
    p.slab("hullred", [(-118.2, 8.0), (-118.0, 1.2), (-124.5, 1.0), (-126.0, 3.2), (-125.6, 8.2)], .75, 0, math.radians(20))
    p.bar("iron", (0, 6, -119.4), (0, 10.5, -119.4), .34, 14)
    for s in (-1, 1):                                                                                            # shafts broken off, their brackets
        for x, z in ((3.0, -113.5), (6.6, -104)):
            c = np.array([s * x, 3.1, z])
            p.bar("iron", c + [0, 0, 1.0], c - [0, 0, .9], (.55, .42), 16)
            p.bar("iron", c + [0, .35, 8], c - [0, 0, 1.5], .24, 12)
            for d in ((s * 1.6, 5.2), (-s * 1.4, 5.0)):
                p.bar("hullred", c, c + [d[0], d[1], .4], (.34, .26), 8)
        for z in (-124, -112):
            p.bollards((s * (float(p.half(p.s_of(z), 1)) - .8), y(z), z))
        p.post("hullgrey", (s * 2.6, y(-118), -118), [(.30, 0), (.28, .8), (.5, .85), (.45, 1.05), (0, 1.1)], 14)
    p.post("iron", (0, y(-121), -121), [(.95, 0), (.95, .1), (.6, .2), (.55, .6), (.76, .85), (.7, 1.0), (0, 1.05)], 22)
    p.hatch((0, y(-109), -109), .9, 1.2, .4, True)
    p.line("iron", [(0, y(-130) + .0, -129.6), (.05, y(-130) + 1.6, -129.9), (.6, y(-130) + 2.6, -130.6)], .07, 7)            # the stump of the ensign staff
    p.bend(lambda q: q + np.stack([.25 * wob(q, 13, 3), .25 * wob(q, 11, 5), 0 * q[:, 0]], 1))
    p.pose(kit.move(0, 0, 113))
    return p


def tower(m):
    """The conning tower: rings of armour 280 mm thick, on its side."""
    p = m.part()
    f = lambda u, h: np.stack(np.broadcast_arrays(3.1 * np.sin(u / 3.6), h, 4.1 * np.cos(u / 3.6)), -1)
    p.skin("hullgrey", f, steps(0, TAU * 3.6, .5), steps(0, 8.4, .6), False)
    t = np.linspace(0, TAU, 45)
    e = np.stack([3.1 * np.sin(t), 0 * t, 4.1 * np.cos(t)], 1)
    for y, s in ((2.7, .03), (5.5, .03)):
        p.seam("iron", e * 1.002 + [0, y, 0], s)
    p.sheet_("hullgrey", np.stack([e * q + [0, h, 0] for q, h in ((1, 8.4), (1.05, 8.42), (1.05, 8.7), (.9, 8.8), (0, 8.86))], 1)[::-1], True)
    p.sheet_("rust", np.stack([e * q + [0, h, 0] for q, h in ((1, 0), (.90, 0), (.89, .9))], 1), True)
    p.sheet_("hole", np.stack([e * .9 + [0, .7, 0], e * 0 + [0, .7, 0]], 1), True)
    for a in np.linspace(-2.2, 2.2, 11):
        p.box_("hole", (3.12 * math.sin(a), 7.5, 4.12 * math.cos(a)), (.42, .08, .05), kit.turn(math.atan2(math.sin(a) / 3.1, math.cos(a) / 4.1), "Y"))
    for _ in range(26):
        a = p.rng.uniform(0, TAU)
        c = np.array([2.5 * math.sin(a), .5, 3.3 * math.cos(a)])
        p.line("iron", np.stack([c, c - [p.rng.normal(0, .3), .8, p.rng.normal(0, .3)], c - [p.rng.normal(0, 1), p.rng.uniform(1, 2.4), p.rng.normal(0, 1)]]), p.rng.choice([.04, .07, .12]), 6)
    p.tufts(e * 1.05 + [0, 8.4, 0], 26, .8, .03)
    return p


def build():
    m = Hulk("hood").lines(262.3, 31.8, D, sheer=(1.0, 3.2), stem=.022, counter=.035, fore=(1.12, .78), aft=(.95, .50), bilge=.22)
    m.hang = .45
    m.place(middle(m), (0, 0, -4), 0, 172, 4.6)
    m.place(bow(m), (30, 0, 84), -.75, -97, 3.6)
    m.place(stern(m), (-26, 0, -92), .55, 6, 5.2, 24)
    m.place(tower(m), (40, 0, 14), .9, 82, 1.0)
    for x, z, w, r in ((-27, 58, .5, 78), (-33, -44, 2.2, 88), (30, -52, 1.2, 70)):                                    # screws lie in the field
        p = m.part()
        p.screw3((0, 0, 0), 2.28, 3, 1.05)
        p.pose(kit.turn(math.radians(r), "X"))
        m.place(p, (x, 0, z), w, 8, 1.0)
    b = np.linspace(0, 1, 46)                                                                                 # the cable of an anchor
    way = np.stack([14 + 15 * b + 3 * np.sin(5 * b), .10 + 0 * b, 74 - 16 * b + 3 * np.cos(7 * b)], 1)
    for i in range(45):
        m.link("iron", way[i], way[i + 1] - way[i], .24, .06, bool(i % 2))
    tangle(m, (-24, -15, -46, 50), .0, 60, (.8, 4.))
    tangle(m, (15, 24, -46, 50), .0, 36, (.8, 4.))
    m.spill(210, (-44, 48, -106, 104), ("hullgrey", "hullred", "rust", "iron"), 2.8)
    return m.done()
