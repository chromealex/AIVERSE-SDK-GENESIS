"""The aircraft carrier USS Yorktown (CV-5) some 5 000 m down north of Midway: upright, whole, leaning hard to starboard, part of her in the mud.

Numbers: 251.4 m over all, 33.4 m across the flight deck, 25.4 m on the waterline, draught 7.9 m (en.wikipedia.org). State (NOAA Ocean Exploration, dives of 2025;
nautiluslive.org, 2023): the flight deck falls away to starboard at the bow with a tub of anti-aircraft guns under it; the crane still stands at the after end of the island; bomb
damage by the midship lift and at the lower bridge; the port side torn by torpedoes amidships; paint still on the plates. The shape of each hole and what stands in the hangar are drawn.
"""
import math

import numpy as np

from fleet import TAU, Hulk, kit, sm, steps, tangle, wob, wrecks

D, WATER, FLIGHT = 16.6, 7.9, 24.4
X = -13.4                                               # the island stands outside the flight deck, to starboard


def half(z):
    """Half the breadth of the flight deck."""
    return 13.1 - 2.2 * sm(84, 118, z) - 1.6 * sm(-98, -120, z)


def sag(p):
    """How far the flight deck has fallen at the bow, most of all to starboard."""
    return sm(72, 116, p[..., 2]) * (1.6 + 5.6 * sm(6, -13, p[..., 0])) + .5 * sm(60, 100, p[..., 2]) * wob(p, 13, 4)


def hull(m):
    R = m.rng
    hit = lambda q: np.where(q[..., 0] > 0, np.clip(1.35 - .85 * np.minimum(np.hypot((q[..., 2] - 14) / 9.5, (q[..., 1] - 5.4) / 3.6), np.hypot((q[..., 2] + 8) / 6.5, (q[..., 1] - 5.0) / 3.2)) + .45 * wob(q, 4, 5), 0, 1), 0)
    rot = m.eaten(5, .14, 8)
    m.plates(-124, 122.6, [(0, WATER - .3, "hullred"), (WATER - .3, D - .02, "hullgrey")], worn=lambda q: np.maximum(rot(q), hit(q)))
    f = m.lift(1)                                                                                             # what the torpedoes laid bare
    for q in np.arange(-15, 25, 1.25):
        y = np.linspace(1.6, 10, 9)
        e = f(np.full(9, q), y) - [.5, 0, 0] + np.stack([-.9 * np.abs(wob(np.stack([0 * y, y, 0 * y + q], 1), 6, 3)), 0 * y, .25 * wob(np.stack([0 * y, y, 0 * y + q], 1), 3, 6)], 1)
        m.sheet_("rust", np.stack([e, e - [.6, 0, 0], e - [.6, 0, -.16]], 1), True, worn=lambda r: np.clip(.2 + .6 * wob(r, 3, 8), 0, .95))
    for y in (3.2, 6.0, 8.6):
        z = steps(-16, 26, .8)
        e = f(z, np.full(len(z), y)) - [.9, 0, 0]
        m.sheet_("rust", np.stack([e, e - [1.6, .2, 0], e - [3.2, .1, 0]], 1), True, worn=lambda r, y=y: np.clip(.35 + .7 * wob(r, 5, y), 0, 1))
    for _ in range(40):
        z, y = R.uniform(-13, 23), R.uniform(2, 9.5)
        c = f(np.float64(z), np.float64(y)) - [R.uniform(.4, 1.5), 0, 0]
        d = R.normal(size=3) * [1.0, 1.4, 1.6]
        m.line("iron", np.stack([c - d, c + R.normal(0, .3, 3), c + d]), R.choice([.05, .09, .15]), 6)
    m.gunwale(-122, 121.5, "hullgrey", .5, 1.1, .35, .25)
    m.ports(-108, 112, 14.6, 2.5, group=9)
    m.ports(-112, 116, 12.0, 2.5, group=7)
    m.ports(66, 108, 9.6, 2.7)
    m.planking(-122, 120.5, "iron", .20, cols=15, step=2.)
    v = np.linspace(0, 1, 14)
    m.line("hullgrey", np.stack([0 * v, float(m.top(1.)) * v, m.z(1., v)], 1), .15, 9)
    for s in (-1, 1):
        c, e, g, n = m.frame_at(m.lift(s), 112, 13.6, s > 0)
        t = np.linspace(0, TAU, 25)
        o = np.cos(t)[:, None] * e * .7 + np.sin(t)[:, None] * g * .9
        m.sheet_("hullgrey", np.stack([c + o * q + n * h for q, h in ((1.35, 0), (1.2, .2), (1., .22), (.85, 0))], 1), True)
        m.sheet_("hole", np.stack([c + o + n * .05, c + 0 * o + n * .05], 1), True)
        if s < 0:                                                                                              # an anchor sits in its pipe
            m.bar("iron", c + n * .5 + [0, .6, 0], c + n * .6 - [0, 1.9, 0], .2, 10)
            m.box_("iron", c + n * .6 - [0, 2.1, 0], (.32, .35, 1.3))
            for d in (-1.1, 1.1):
                m.bar("iron", c + n * .6 + [0, -2.1, d], c + n * .9 + [0, -.5, d], (.26, .09), 8)
        y = m.y_deck(106)
        m.post("iron", (s * 2.2, y, 106), [(1., 0), (1, .1), (.6, .2), (.55, .6), (.8, .85), (.75, 1.05), (0, 1.1)], 20)
        for z in (116, 100, -116):
            m.bollards((s * (float(m.half(m.s_of(z), 1)) - .9), m.y_deck(z), z))
        for x, z in ((3.2, -104.5), (8.2, -92)):
            c = np.array([s * x, 3.0, z])
            m.bar("iron", c + [0, .5, 15], c, .28, 14)
            m.bar("iron", c + [0, 0, 1.4], c - [0, 0, .1], (.55, .45), 16)
            m.bar("hullred", c + [0, 0, .8], c + [s * 1.2, 4.2, 1.0], (.30, .24), 8)
            m.screw3(c - [0, 0, .9], 2.0, 3, 1.0, s)


def hangar(m):
    """Two decks under the flight deck, open bays with roller doors, some of them up, some crumpled."""
    R, y0, y1 = m.rng, D + .1, FLIGHT - .7
    w = lambda z: np.minimum(11.9, m.half(m.s_of(z), .98) - .3)
    bays = [(-92, -74, 1), (-66, -50, 0), (-42, -26, 1), (-18, -2, 1), (6, 22, 1), (30, 46, 0), (54, 70, 1)]
    for s in (-1, 1):
        f = lambda z, y, s=s: np.stack(np.broadcast_arrays(s * w(z), y, z), -1)
        gap = lambda p: np.max([np.minimum((b - a) / 2 - np.abs(p[..., 2] - (a + b) / 2), 2.45 - np.abs(p[..., 1] - y0 - 2.95)) for a, b, _ in bays], 0)
        m.cut_sheet("hullgrey", f, steps(-104, 90, 1.6), steps(y0, y1, .9), gap, worn=m.eaten(11 + s, .24, 6), both=True, flip=s > 0)
        for a, b, up in bays:
            e = np.array([(s * w(q), y, q) for q, y in ((a, y0 + .5), (b, y0 + .5), (b, y0 + 5.4), (a, y0 + 5.4), (a, y0 + .5))], float)
            m.line("hullgrey", e + [s * .05, 0, 0], .13, 6)
            top = .8 if up else R.uniform(2.6, 4.8)                                                               # the shutter: slats of steel
            z, h = steps(a + .2, b - .2, .8), np.linspace(0, 1, max(4, int(top / .22)))
            g = np.stack([np.repeat((s * (w(z) - .25))[:, None], len(h), 1), y0 + 5.35 - top * np.repeat(h[None], len(z), 0), np.repeat(z[:, None], len(h), 1)], -1)
            g[..., 0] += s * (.05 * (np.arange(len(h)) % 2)[None] + (0 if up else .8) * h[None] ** 2 * wob(g, 7, a))
            m.sheet_("hullgrey", g, True, worn=lambda p: np.clip(.1 + .55 * (y0 + 5.4 - p[:, 1]) / 5 * (1 + wob(p, 5, 7)), 0, 1))
            m.tufts(e[2:4] + [0, .0, 0], 9, .8, .03)
        k = steps(-104, 90, 6.5)
        for q in k:                                                                                              # pillars and brackets under the edge of the flight deck
            if not any(a - .5 < q < b + .5 for a, b, _ in bays):
                m.bar("hullgrey", (s * (w(q) + .1), y0, q), (s * (w(q) + .1), y1, q), .16, 6)
            m.line("hullgrey", [(s * w(q), y1 - 2.4, q), (s * float(half(q)) * .97, y1 + .2, q)], .10, 5)
    for q, s in ((-104, -1), (90, 1)):                                                                            # the ends, a door in each
        g = np.stack(np.meshgrid(np.linspace(-1, 1, 17) * w(q), steps(y0, y1, .9), indexing="ij"), -1)
        g = np.stack([g[..., 0], g[..., 1], np.full(g.shape[:2], float(q))], -1)
        m.sheet_("hullgrey", g[::-s], True, worn=m.eaten(5, .3, 5))
    for a, b in ((-101, -22), (-4, 87)):                                                                          # small cells: the viewer bends long triangles
        m.sheet_("hole", np.stack(np.broadcast_arrays(0., steps(y0, y1, 3.5)[None], steps(a, b, 4)[:, None]), -1), True)
    for q in np.arange(-100, 88, 6.5):
        m.bar("rust", (-w(q) * .95, y1 - .9, q), (w(q) * .95, y1 - .9, q), (.22, .22), 4)
    for a, b, _ in bays:
        for s in (-1, 1):
            tangle(m, tuple(sorted((s * 3.5, s * 10.5))) + (a + 1, b - 1), y0 + .1, 13, (.8, 3.2))


def flight(m):
    R = m.rng
    lifts = ((62, 1.5, 7.3, 6.6), (-13, 0, 7.3, 6.6), (-68, 0, 7.3, 6.6))
    f = lambda z, k: np.stack(np.broadcast_arrays(half(z) * k, FLIGHT, z), -1)
    pit = lambda p: np.max([np.minimum(a - np.abs(p[..., 0] - x), b - np.abs(p[..., 2] - z)) for z, x, a, b in lifts[1:2]], 0)
    bomb = lambda p: np.max([1.30 - .62 * np.hypot((p[..., 2] - a) / r, (p[..., 0] - b) / r) + .22 * wob(p, 2.2, 5) for a, b, r in ((-24.5, 4.5, 2.6), (3, -6.8, 2.0), (55, -4.5, 1.6))], 0)
    ends = lambda p: 1.25 * sm(110, 119, p[..., 2] - 2.4 * wob(p, 9, 3)) + 1.2 * sm(-112, -120, p[..., 2] - 3 * wob(p, 8, 4)) * sm(2, -6, p[..., 0])
    eat = m.eaten(21, .42, 7)
    fall = lambda p: p - sag(p)[..., None] * np.array([.18, 1, 0])
    g = lambda z, k: fall(f(z, k) + np.stack(np.broadcast_arrays(0., .10 * wob(f(z, k), 12, 6), 0.), -1))
    m.cut_sheet("planks", g, steps(-120, 119, 1.2), np.linspace(-1, 1, 27), pit, worn=lambda p: np.clip(np.maximum(np.maximum(eat(p), bomb(p)), ends(p)), 0, 1))
    m.cut_sheet("rust", lambda z, k: g(z, k) - [0, .12, 0], steps(-119, 118, 2.), np.linspace(-.99, .99, 17), pit, worn=lambda p: np.clip(np.maximum(np.maximum(.5 * eat(p), bomb(p) - .12), ends(p) - .25), 0, 1), both=True)
    for q in np.arange(-117, 117, 2.45):                                                                            # beams across, a girder every fourth
        k = np.linspace(-.99, .99, 11)
        p = g(np.full(11, q), k) - [0, .14, 0]
        h = .75 if round((q + 117) / 2.45) % 4 == 0 else .36
        o = pit(p + [0, 0, 0]) <= 0
        m.sheet_("rust", np.stack([p, p - [0, h, 0]], 1), True, (o[1:] & o[:-1])[:, None])
    for s in (-1, 1):
        z = steps(-118, 116, 1.2)
        e = g(z, np.full(len(z), float(s)))
        r = np.stack([e + [0, .03, 0], e + [s * .16, .03, 0], e + [s * .16, -.55, 0], e + [s * .02, -.55, 0]], 1)
        m.sheet_("hullgrey", r if s < 0 else r[::-1], True, worn=lambda p: np.clip(np.maximum(ends(p), .12), 0, 1))
        m.tufts(e + [s * .16, -.52, 0], 170, 1.4, .034)
    for z in np.arange(-96, 100, 14.5):                                                                              # wires and barriers across the deck
        if not 48 < z < 76 and not -24 < z < -2:
            k = np.linspace(-.93, .93, 9)
            m.line("iron", g(np.full(9, z), k) + [0, .06, 0] + np.stack([0 * k, 0 * k, .5 * wob(np.stack([9 * k, 0 * k, 0 * k + z], 1), 7, 2)], 1), .02, 4)
    for z, x, a, b in lifts:                                                                                          # the lifts: a gap round the platform, amidships it has fallen in
        c = np.array([(-a, -b), (a, -b), (a, b), (-a, b), (-a, -b)], float)
        t = np.linspace(0, 4, 41)
        c = np.stack([np.interp(t, range(5), c[:, i]) for i in (0, 1)], 1)
        y = FLIGHT + .05
        q = np.stack([x + c[:, 0], 0 * t + y, z + c[:, 1]], 1)
        if (z, x, a, b) == lifts[1]:
            m.sheet_("rust", np.stack([q, q - [0, .8, 0], q - [0, 7.2, 0]], 1), True, worn=m.eaten(4, .3, 4))
            u, v = np.linspace(-1, 1, 11), np.linspace(-1, 1, 11)
            p = np.stack([x + a * .96 * u[:, None] + 0 * v[None], FLIGHT - 4.6 + 1.7 * u[:, None] - 1.2 * v[None], z + b * .96 * v[None] + 0 * u[:, None]], -1)
            p[..., 1] += .35 * wob(p, 5, 3)
            m.sheet_("planks", p[:, ::-1], True, worn=m.eaten(33, .45, 5))
            m.sheet_("hole", p - [0, 2.2, 0], True)
        else:
            m.sheet_("hole", np.stack([fall(q), fall(q + np.stack([.10 * np.sign(c[:, 0]), 0 * t, .10 * np.sign(c[:, 1])], 1))], 1), True)
    # galleries along the edge with their guns: 127 mm in fours at the corners, light guns between
    for s in (-1, 1):
        for a, b in ((-104, -86), (68, 86)):
            wide = 4.2
            z = steps(a, b, 1.5)
            e = np.stack([s * half(z), 0 * z + FLIGHT - 1.9, z], 1)
            tub = np.stack([e - [s * .4, 0, 0], e + [s * wide, 0, 0]], 1)
            low = lambda p: p - (sag(p) * 1.0)[..., None] * np.array([.18, 1, 0])
            m.sheet_("hullgrey", low(tub)[::-s], True, worn=m.eaten(9, .3, 5))
            m.sheet_("hullgrey", low(np.stack([e + [s * wide, 0, 0], e + [s * wide, 1.05, 0]], 1)), True, worn=m.eaten(19, .3, 4))
            for q in np.arange(a + 2, b, 3.2):
                h = s * float(half(q))
                m.line("hullgrey", low(np.array([(h + s * wide * .9, FLIGHT - 2., q), (h - s * .8, FLIGHT - 5.2, q)])), .12, 6)
            for q in (a + 4.4, b - 4.4):
                c = low(np.array([[s * float(half(q)) + s * 2.1, FLIGHT - 1.9, q]]))[0]
                m.post("hullgrey", c, [(1.15, 0), (1.1, .12), (.7, .2), (.62, 1.0), (0, 1.02)], 24)
                yaw = s * R.uniform(.7, 2.2)
                with m.at(kit.move(c + [0, 1.35, 0]) @ kit.turn(yaw, "Y")):
                    up = R.uniform(.05, .8)
                    d = np.array([0, math.sin(up), math.cos(up)])
                    m.box_("iron", (0, .12, -.3), (.34, .34, .75), kit.turn(-up, "X"))
                    m.barrel(np.array([0, .12, .0]), d, 4.3, .20, .10, .30)
                    for x in (-.5, .5):
                        m.box_("iron", (x, -.1, -.1), (.07, .5, .45))
        for q in np.arange(-78, 62, 7.):
            if s < 0 and -8 < q < 36:
                continue
            c = np.array([s * (float(half(q)) + 1.2), FLIGHT - 1.4, q])
            m.box_("hullgrey", c, (1.2, .05, 2.4))
            z = np.linspace(-2.4, 2.4, 7)
            m.sheet_("hullgrey", np.stack([c + np.stack([0 * z + s * 1.2, 0 * z + h, z], 1) for h in (0, .95)], 1), True, worn=m.eaten(int(q) + 90, .35, 3))
            m.line("hullgrey", [c + [s * 1., 0, 0], c + [-s * 1.3, -2.2, 0]], .08, 5)
            for d in (-1.1, 1.1):
                if R.random() < .75:
                    b = c + [0, 0, d]
                    m.post("iron", b, [(.22, 0), (.1, .1), (.09, .95), (0, 1.)], 10)
                    a, u = R.uniform(-1, 1) + s * math.pi / 2, R.uniform(.2, 1.1)
                    m.bar("iron", b + [0, 1., 0], b + np.array([math.sin(a) * math.cos(u), math.sin(u), math.cos(a) * math.cos(u)]) * 1.6 + [0, 1., 0], (.05, .025), 7)


def island(m):
    R, y = m.rng, FLIGHT + .05
    at = lambda zw: [(z, w) for z, w in zw]
    with m.at(kit.move(X, 0, 0)):
        m.block(at([(-6, .7), (-4, 2.2), (4, 2.5), (24, 2.5), (29, 1.9), (31, .8)]), y - 1.8, y + 3.2, shots=10, size=(.12, .4), eave=.25, worn=.20, seed=3, doors=5, ports=2.4, rail=.4)
        m.block(at([(-3, 1.4), (0, 2.2), (22, 2.3), (26, 1.7), (28, .8)]), y + 3.2, y + 5.9, shots=12, size=(.12, .4), eave=.7, worn=.28, seed=5, ports=2.2, rail=.4)
        m.block(at([(13, 1.6), (15, 2.1), (23, 2.2), (26, 1.5), (27, .7)]), y + 5.9, y + 8.5, shots=8, eave=.9, worn=.30, seed=7, ports=1.1, rail=.5)
        m.block(at([(14, 1.5), (16, 2.0), (22, 2.0), (25, 1.2)]), y + 8.5, y + 11.0, shots=4, eave=.8, worn=.36, seed=9, ports=1.0, rail=.5)
        # the funnel: flat sides, three uptakes under a torn casing
        t = np.linspace(0, TAU, 57)
        e = np.stack([2.15 * np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .55, 0 * t, 4.2 + 6.8 * np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .75], 1)
        F = lambda u, h: np.stack([np.interp(u, t, e[:, 0]) * (1 - .012 * (h - y - 6)), h + 0 * u, np.interp(u, t, e[:, 2]) - .05 * (h - y - 6)], -1)
        blow = lambda p: np.clip(1.2 - .8 * np.hypot((p[..., 2] - 8) / 2.2, (p[..., 1] - y - 8) / 1.6) + .4 * wob(p, 2.2, 5), 0, 1) * (p[..., 0] > 0)
        eat = m.eaten(41, .30, 5)
        m.skin("hullgrey", F, t, steps(y + 5.9, y + 15.6, .8), False, worn=lambda p: np.maximum(eat(p), blow(p)), both=True)
        for q in (-.6, 4.2, 9.0):
            a = np.linspace(0, TAU, 25)
            o = np.stack([1.6 * np.cos(a), 0 * a, 1.9 * np.sin(a)], 1) + [0, 0, q - .4]
            m.sheet_("rust", np.stack([o + [0, y + 6.2, 0], o + [0, y + 15.9, 0], o * [.96, 1, .99] + [0, y + 15.9, 0], o * [.96, 1, .99] + [0, y + 12, 0]], 1), True, worn=m.eaten(5, .2, 4))
            m.sheet_("hole", np.stack([o * [.95, 1, 1] + [0, y + 13, 0], o * 0 + [0, y + 13, q - .4]], 1), True)
        m.tufts(F(t, np.full(57, y + 15.6)), 60, 1.2, .034)
        # the tripod mast with its director platform, broken above it
        top = np.array([0, y + 19.5, 17.4])
        for x, z, r in ((0, 19.2, .42), (-1.3, 15.2, .30), (1.3, 15.2, .30)):
            m.bar("hullgrey", (x, y + 11, z), top + [x * .3, 0, (z - 17.4) * .3], r, 14)
        m.post("hullgrey", top, [(.4, -.2), (2.1, .3), (2.1, 1.4), (2.0, 1.4), (1.95, .4), (0, .4)], 26)
        m.line("rust", [top + [0, .4, 0], top + [.1, 3.0, .1], top + [1.0, 4.6, -.6], top + [2.8, 4.9, -1.6]], .16, 9)
        m.post("hullgrey", (0, y + 11.1, 21.5), [(1.5, 0), (1.5, .3), (1.35, .4), (1.35, 1.9), (1.1, 2.2), (0, 2.25)], 26)                     # the gun director
        m.bar("hullgrey", (-2.1, y + 12.6, 21.7), (2.1, y + 12.6, 21.7), .30, 12)
        for z in np.arange(16, 24.6, 1.15):                                                                                         # windows of the bridge
            for s in (-1, 1):
                m.box_("hole", (s * 2.18, y + 7.6, z), (.05, .30, .36))
    # the aircraft crane abaft the island: a tapered lattice jib still raised
    b, d = np.array([X + .3, y - .1, -10.5]), np.array([.22, .62, -.75])
    m.post("hullgrey", b, [(1.2, 0), (1.15, .3), (.7, .4), (.62, 3.2), (.8, 3.4), (0, 3.5)], 24)
    d /= np.linalg.norm(d)
    x = np.cross(d, [0, 1., 0]); x /= np.linalg.norm(x); h = np.cross(x, d)
    n, L = 13, 14.5
    rows = [[b + [0, 3., 0] + d * L * i / n + (x * p * .55 + h * q * .55) * (1 - .6 * abs(i / n - .3)) for i in range(n + 1)] for p, q in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for r in rows:
        m.line("rust", r, .07, 6)
    for i in range(n):
        for j in range(4):
            m.bar("rust", rows[j][i], rows[(j + 1) % 4][i + 1], .035, 5)
    m.tufts(np.array(rows[0]), 24, 1.0, .03)
    tip = b + [0, 3., 0] + d * L
    m.line("iron", [tip, tip - [0, 4, .1], tip - [-.2, 8.5, .3]], .03, 5)
    tangle(m, (-8, 4, -30, -20), y, 16, (.6, 2.6))


def build():
    m = Hulk("yorktown").lines(246, 25.4, D, sheer=(.3, 1.4), stem=.045, counter=.05, fore=(1.02, .62), aft=(.85, .42), bilge=.20)
    m.hang = .55
    hull(m)
    m.cutup(-86, -118, 6.)
    hangar(m)
    flight(m)
    island(m)
    m.bend(lambda p: p + np.stack([.18 * wob(p, 30, 3), .22 * sm(21, 26, p[:, 1]) * wob(p, 21, 2), 0 * p[:, 0]], 1))
    wrecks.lay(m, 22, 6.8)
    m.settle()
    m.spill(150, (-38, 34, -122, 122), ("hullgrey", "rust", "iron"), 2.6)
    return m.done()
