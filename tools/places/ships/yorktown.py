"""The aircraft carrier USS Yorktown (CV-5) some 5 000 m down north of Midway: upright, whole, leaning hard to starboard, part of her in the mud.

Numbers: 251.4 m over all, 33.4 m across the flight deck, 25.4 m on the waterline, draught 7.9 m (en.wikipedia.org). State (NOAA Ocean Exploration, dives of 2025;
nautiluslive.org, 2023): the flight deck falls away to starboard at the bow with a round tub of four 1.1 inch guns under it; planks mostly in place under silt; the pilot house with its windows
broken, the director by it; the funnel casing torn off its uptakes; a tub of 1.1 inch guns abaft the island, half its shield gone; the crane hangs down the starboard side; bomb
damage by the midship lift; the port side torn by torpedoes amidships; paint whole, rust in specks. Compared by eye with NOAA's picture of the bow of 2023, the photogrammetry of
the island and the summary of dive EX2503-06; nothing of them is in the model. The mast is not told of: a stump is drawn, like the shape of each hole and what stands in the hangar.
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
    return sm(72, 116, p[..., 2]) * (.7 + 3.0 * sm(8, -13, p[..., 0])) + .25 * sm(60, 100, p[..., 2]) * wob(p, 13, 4)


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
    ends = lambda p: 1.2 * sm(-112, -120, p[..., 2] - 3 * wob(p, 8, 4)) * sm(2, -6, p[..., 0])
    eat = m.eaten(21, .30, 7)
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


def tub(m, c, a, b, h, gone=(0, 0), seed=5, under=0.):
    """The round splinter shield of a gun mount on its platform; `gone`: the arc that is torn away. Paint holds, the plates are pitted by rust."""
    c = np.asarray(c, float)
    t = np.linspace(0, TAU, 57)
    o = np.stack([a * np.cos(t), 0 * t, b * np.sin(t)], 1)
    n = np.stack([np.cos(t) / a, 0 * t, np.sin(t) / b], 1)
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    mid, wide = (gone[0] + gone[1]) / 2, (gone[1] - gone[0]) / 2
    lost = lambda p: np.clip(1.3 - 2.2 * (np.abs((np.arctan2((p[:, 2] - c[2]) / b, (p[:, 0] - c[0]) / a) - mid + math.pi) % TAU - math.pi) - wide) + .5 * wob(p, 1.3, seed), 0, 1) if wide else m.eaten(seed, .16, 3)(p)
    for out in (0, .035):
        m.sheet_("hullgrey", (c + o + n * out)[:, None] + np.array([0, 1., 0]) * np.linspace(0, h, 5)[None, :, None], True, worn=lost)
    r = o + n * .02 + c + [0, h, 0]
    keep = lost(r) < .55
    for i in range(56):
        if keep[i] and keep[i + 1]:
            m.line("hullgrey", r[i:i + 2], .04, 6)
    for i in range(0, 56, 4):
        if keep[i]:
            m.sheet_("hullgrey", np.array([[c + o[i], c + o[i] - n[i] * .32], [c + o[i] + [0, h * .8, 0], c + o[i] - n[i] * .04 + [0, h * .8, 0]]]), True)
    m.sheet_("iron", np.stack([c + o * k + [0, .02, 0] for k in (1.04, .7, .35, 0)], 1)[::-1], True)
    m.sheet_("hullgrey", np.stack([c + o * 1.04 + [0, .02, 0], c + o * 1.04 - [0, .16, 0]], 1), True)
    if under:                                                                                                          # the drum it stands on
        m.sheet_("hullgrey", np.stack([c + o * .55, c + o * .55 - [0, under, 0]], 1), True, worn=m.eaten(seed + 1, .3, 2))
        for i in range(0, 56, 7):
            m.sheet_("hullgrey", np.array([[c + o[i] * .55, c + o[i]], [c + o[i] * .55 - [0, under * .8, 0], c + o[i] - [0, .1, 0]]]), True)
    m.tufts(c + o * 1.04 - [0, .16, 0], 26, .4, .02, (3, 7), .2)


def quad(m, c, yaw, up, shields=True):
    """The 1.1 inch gun in fours: pedestal, carriage, cradles, four barrels with their water jackets, hoppers, seats, two plates of a shield."""
    R = m.rng
    with m.at(kit.move(np.asarray(c, float)) @ kit.turn(yaw, "Y")):
        m.post("iron", (0, 0, 0), [(.95, 0), (.95, .10), (.62, .16), (.55, .5), (.75, .55), (.75, .66), (0, .68)], 24)
        for x in (-.62, .62):
            m.sheet_("iron", np.array([[(x, .62, -.55), (x, 1.55, -.22)], [(x, .62, .55), (x, 1.55, .22)]]), True)
            m.sheet_("iron", np.array([[(x * 1.12, .62, -.55), (x * 1.12, 1.55, -.22)], [(x * 1.12, .62, .55), (x * 1.12, 1.55, .22)]]), True)
            t = np.linspace(-1.2, 1.2, 9)
            m.line("iron", np.stack([0 * t + x * 1.2, 1.35 - .62 * np.cos(t), .62 * np.sin(t)], 1), .05, 5)               # the rack it is laid by
        m.bar("iron", (-.85, 1.4, 0), (.85, 1.4, 0), .10, 12)
        d, w = np.array([0, math.sin(up), math.cos(up)]), np.array([0, math.cos(up), -math.sin(up)])
        for x in (-.42, -.14, .14, .42):
            a = np.array([x, 1.42, 0])
            m.box_("iron", a - d * .25, (.10, .13, .50), kit.turn(-up, "X"))
            m.box_("iron", a - d * .30 + w * .27, (.07, .16, .13), kit.turn(-up, "X"))                                      # its hopper
            m.bar("iron", a + d * .25, a + d * 1.35, (.062, .055), 9)
            m.bar("iron", a + d * 1.35, a + d * 1.95, (.034, .028), 7)
            m.bar("iron", a + d * 1.95, a + d * 2.05, (.045, .05), 7)
            m.line("iron", [a - d * .5, a - d * .6 - [0, .35, 0], [x * 1.5, .7, -.4]], .018, 4)
        m.bar("iron", (-.5, 1.42 + d[1] * .8, d[2] * .8), (.5, 1.42 + d[1] * .8, d[2] * .8), .035, 6)
        for s in (-1, 1):                                                                                                 # the layers' seats, wheels and sights
            m.box_("iron", (s * 1.05, .75, -.45), (.17, .03, .17))
            m.bar("iron", (s * .8, .5, -.3), (s * 1.05, .73, -.45), .03, 5)
            t = np.linspace(0, TAU, 15)
            m.line("iron", np.stack([0 * t + s * .98, 1.2 + .2 * np.cos(t), .1 + .2 * np.sin(t)], 1), .018, 5)
            m.bar("iron", (s * .75, 1.2, .1), (s * 1., 1.2, .1), .03, 5)
            m.line("iron", [(s * .8, 1.3, .1), (s * .95, 1.95, .2), (s * .95, 2.15, .35)], .025, 5)
            if shields:
                g = np.array([[(s * .62, .75, .62), (s * .62, 1.95, .50)], [(s * 1.35, .75, .55), (s * 1.35, 1.95, .43)]])
                m.sheet_("hullgrey", g, True)
                m.sheet_("hullgrey", g - [0, 0, .03], True)
                m.line("hullgrey", [g[0, 0], g[0, 1], g[1, 1], g[1, 0], g[0, 0]], .02, 4)
        for _ in range(9):
            a = np.array([R.uniform(-.8, .8), R.uniform(.5, 1.5), R.uniform(-.6, .3)])
            m.line("iron", np.stack([a, a + R.normal(0, .25, 3), a + R.normal(0, .35, 3) - [0, .3, 0]]), R.uniform(.012, .03), 4)
        m.crumbs(60, np.array([(-.8, .1, -.8), (.8, .1, -.8), (.8, .1, .8), (-.8, .1, .8)]), .5, (.03, .12))


def forecastle(m):
    """The open bow under the flight deck: its rounded edge, the catwalk across below it, the gun tub on the deck."""
    R = m.rng
    fall = lambda p: p - sag(p)[..., None] * np.array([.18, 1, 0])
    k = np.linspace(-1, 1, 41)
    x = k * float(half(119))
    a = np.linspace(0, math.pi / 2, 8)
    lip = np.stack([np.repeat(x[:, None], 8, 1), FLIGHT + .02 - 1.5 * (1 - np.cos(a))[None] + 0 * x[:, None], 119 + 1.7 * np.sin(a)[None] - 1.2 * (k[:, None] ** 4)], -1)
    m.sheet_("hullgrey", fall(lip), True, worn=m.eaten(71, .16, 6))
    low = lip[:, -1]
    for q in range(0, 41, 2):                                                                                        # frames behind it
        m.sheet_("hullgrey", fall(np.stack([lip[q], lip[q] * [1, 0, 0] + [0, FLIGHT - 1.55, 117.6]], 1)), True)
    e = low + [0, -1.0, .15]                                                                                          # the catwalk: beam, deck, stanchions, rails
    m.sheet_("hullgrey", fall(np.stack([e, e - [0, .34, 0], e - [0, .34, .06], e - [0, 0, .9]], 1)), True)
    m.sheet_("hole", fall(np.stack([low - [0, .02, .5], low - [0, 1.0, .5]], 1)), True)
    for q in range(0, 41, 3):
        p = fall(np.array([low[q], e[q] + [0, .02, 0]]))
        m.bar("hullgrey", p[1], p[0], .05, 6)
        if q % 2 and q < 38:
            m.line("iron", fall(np.array([low[q], e[q + 3]])), .03, 5)
    for h in (.33, .66):
        g = fall(e + [0, h, 0] + np.stack([0 * k, .06 * wob(np.stack([9 * k, 0 * k + h, 0 * k], 1), 3, 2), 0 * k], 1))
        m.line("iron", g[2:-3], .02, 4)
    m.tufts(fall(e - [0, .34, 0]), 46, .5, .022, (3, 8), .2)
    m.tufts(fall(low), 24, .4, .02, (3, 7), .2)
    c = np.array([0, m.y_deck(118) + .35, 119.6])
    tub(m, c, 3.7, 2.2, 1.2, seed=81, under=1.3)
    for s in (-1, 1):
        quad(m, c + [s * 1.75, .02, .1], s * .12, R.uniform(.25, .5))
    m.line("iron", [c + [1.2, 1.2, 2.2], c + [1.1, 1.5, 2.6], c + [1.0, .4, 2.75], c + [1.0, -1.2, 2.9]], .045, 7)         # a pipe bent over the shield
    for s in (-1, 1):                                                                                                 # bulwark plates of the stem, bent out
        z = np.linspace(108, 121, 9)
        w = np.array([float(m.half(m.s_of(q), 1)) for q in z])
        g = np.stack([np.stack([s * (w + .02 + .35 * h), np.array([m.y_deck(q) for q in z]) + h, z + .1 * h], 1) for h in (0, .5, 1.05)], 1)
        m.sheet_("hullgrey", g, True, worn=m.eaten(90 + s, .45, 3))
        for q in range(9):
            m.sheet_("hullgrey", np.array([[g[q, 0], g[q, 0] - [s * .5, 0, 0]], [g[q, 2], g[q, 2] - [s * .05, 0, 0]]]), True)


def island(m):
    R, y = m.rng, FLIGHT + .05
    at = lambda zw: [(z, w) for z, w in zw]
    around = lambda zw, h, out: np.array([(s * (w + out), h, z) for s, r in ((1, zw), (-1, zw[::-1])) for z, w in r])
    with m.at(kit.move(X, 0, 0)):
        A = [(-6, .7), (-4, 2.2), (4, 2.5), (24, 2.5), (29, 1.9), (31, .8)]
        B = [(-3, 1.4), (0, 2.2), (22, 2.3), (26, 1.7), (28, .8)]
        C = [(13, 1.6), (15, 2.1), (23, 2.2), (26, 1.5), (27, .7)]
        E = [(14.5, 1.4), (16, 1.9), (21.5, 1.9), (24, 1.2)]
        m.block(at(A), y - 1.8, y + 3.2, shots=8, size=(.12, .3), eave=.25, worn=.10, seed=3, doors=5, ports=2.4, rail=.4)
        f, _ = m.block(at(B), y + 3.2, y + 5.9, shots=8, size=(.12, .35), eave=.95, worn=.12, seed=5, ports=2.2)
        g, d = m.block(at(C), y + 5.9, y + 8.5, shots=4, eave=1.05, worn=.12, seed=7, ports=0, doors=9)
        m.windows(g, [u for u in np.arange(.8, d[-1] - .6, .98) if min(abs(u - d)) > .42], y + 7.55, .66, .72, frame="hullgrey")          # the pilot house
        m.block(at(E), y + 8.5, y + 10.9, shots=2, eave=.7, worn=.14, seed=9, ports=1.4, rail=.5)
        m.bulwark(around(B[1:], y + 5.95, .9)[::-1], 1.15, seed=13, worn=.22, flare=.06)
        m.bulwark(around(C, y + 8.55, 1.0)[::-1], 1.2, seed=15, worn=.24, flare=.08)
        m.line("iron", [(-2.6, y + 9.6, 25.5), (-1.2, y + 8.75, 26.6), (.4, y + 8.7, 27.3), (2.2, y + 9.3, 26.4), (3.3, y + 9.2, 24.6), (3.5, y + 6, 24), (3.6, y + 1, 23.4)], .05, 7)     # a wire rope over the bridge
        m.post("bronze", (0, y + 6.35, 28.1), [(.26, 0), (.25, .05), (.18, .16), (.15, .34), (.07, .42), (0, .43)], 18)                       # the bell
        m.line("iron", [(0, y + 7.2, 27.2), (0, y + 7.05, 28.1), (0, y + 6.75, 28.1)], .03, 5)
        # the casing of the funnel, torn open round three uptakes, worst at its after end
        t = np.linspace(0, TAU, 73)
        e = np.stack([2.15 * np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .55, 0 * t, 4.2 + 6.8 * np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .75], 1)
        F = lambda u, h: np.stack(np.broadcast_arrays(np.interp(u, t, e[:, 0]) + .22 * (h - y - 5.9) / 5 * wob(np.stack(np.broadcast_arrays(9. * u, h, 0 * u), -1), 5, 3), h, np.interp(u, t, e[:, 2])), -1)
        edge = lambda z: y + 7.2 + 3.6 * sm(-1, 9, z)
        torn = lambda p: np.clip(1.0 + .55 * (p[..., 1] - edge(p[..., 2])) + .75 * wob(p, 2.4, 5), 0, 1)
        eat = m.eaten(41, .22, 5)
        m.skin("hullgrey", F, t, steps(y + 5.9, y + 12.2, .6), False, worn=lambda p: np.maximum(eat(p), torn(p)), both=True, plated=True)
        for q in np.linspace(0, TAU, 25)[:-1]:                                                                          # its frames, bent out of line
            h = steps(y + 5.9, float(edge(np.interp(q, t, e[:, 2]))) + R.uniform(-.5, 1.6), .7)
            p = F(np.full(len(h), q), h) * [.95, 1, 1]
            p[:, [0, 2]] += (R.normal(0, .35, 2)[None] * np.linspace(0, 1, len(h))[:, None] ** 2)
            m.line("rust", p, .05, 5)
        for q, top in ((-.6, 8.9), (4.2, 10.6), (9.0, 11.6)):
            a = np.linspace(0, TAU, 33)
            h = steps(y + 6.2, y + top, .6)
            o = np.stack([1.45 * np.cos(a), 0 * a, 1.75 * np.sin(a)], 1) + [0, 0, q - .4]
            g = o[:, None] + np.array([0, 1., 0]) * h[None, :, None]
            g[..., 0] += .12 * wob(g, 2.6, q)
            lip = lambda p, T=y + top: np.clip(.9 + .8 * (p[:, 1] - T) + .7 * wob(p, 1.7, 3), 0, 1)
            m.sheet_("rust", g, True, worn=lip)
            m.sheet_("hole", np.stack([o * [.93, 1, 1] + [0, y + top - 2.2, 0], o * [0, 1, 0] + [0, y + top - 2.2, q - .4]], 1), True)
            for k in (.35, .7):                                                                                        # hoops round the pipe
                m.line("rust", o * [1.02, 1, 1] + [0, y + 6.2 + (top - 6.2) * k, 0], .05, 5)
        m.post("bronze", (.0, y + 9.4, 11.6), [(.1, 0), (.1, .5), (.16, .55), (.3, 1.0), (.28, 1.0), (.05, .6), (0, .6)], 16)                 # the horn
        # what is left of the tripod: three legs broken off above the bridge
        for x, z, h in ((0, 19.2, 3.2), (-1.3, 15.6, 1.7), (1.3, 15.6, 2.3)):
            p = np.array([[x, y + 10.9, z], [x * .93, y + 10.9 + h * .6, z + .1 * h], [x * .85 + R.normal(0, .2), y + 10.9 + h, z + .25 * h]])
            a, r = np.linspace(0, TAU, 19), .36 if not x else .27
            q = np.linspace(0, 1, 9)
            mid = np.stack([np.interp(q, [0, .6, 1], p[:, k]) for k in range(3)], 1)
            g = mid[None] + np.stack([r * np.cos(a), 0 * a, r * np.sin(a)], 1)[:, None] * (1 + .25 * q[None, :, None] ** 4 * np.sin(2 * a + x)[:, None, None])
            m.sheet_("hullgrey", g[::-1], True, worn=lambda P, T=p[-1, 1]: np.clip(1.05 + 1.1 * (P[:, 1] - T) + .8 * wob(P, .7, 4), 0, 1))
        # the director on its drum before them: a box with the arms of its range finder and round openings
        c = np.array([0, y + 11.0, 21.9])
        m.post("hullgrey", c, [(1.25, 0), (1.25, .12), (.95, .18), (.92, .75), (1.45, .82), (1.45, .92), (0, .94)], 30)
        with m.at(kit.move(c + [0, .94, 0]) @ kit.turn(.35, "Y")):
            m.shell("hullgrey", [(0, [(-1.25, -1.1), (1.25, -1.1), (1.25, .8), (.7, 1.3), (-.7, 1.3), (-1.25, .8)]), (1.35, [(-1.2, -1.05), (1.2, -1.05), (1.2, .7), (.65, 1.1), (-.65, 1.1), (-1.2, .7)])], "iron")
            for s in (-1, 1):
                m.bar("hullgrey", (s * 1.2, .85, .0), (s * 2.35, .85, .0), .23, 14)
                m.bar("iron", (s * 2.25, .85, 0), (s * 2.45, .85, 0), .27, 14)
                m.box_("hole", (s * 2.36, .85, .25), (.09, .1, .04))
                m.post("iron", (s * .55, 1.36, -.3), [(.3, 0), (.3, .12), (.26, .16), (0, .18)], 16)
            m.box_("hole", (0, .8, 1.21), (.35, .22, .03))
            m.box_("hole", (0, .7, -1.12), (.38, .55, .02))
        # platforms at the side with their light guns, a searchlight thrown over
        for z in (11.5, 8.5):
            m.post("iron", (2.75, y + 5.95, z), [(.2, 0), (.09, .1), (.08, 1.0), (0, 1.05)], 10)
            m.bar("iron", (2.75, y + 6.95, z), (3.9, y + 7.6, z + .5), (.05, .025), 7)
            m.sheet_("hullgrey", np.array([[(3.0, y + 6.6, z - .4), (3.0, y + 7.4, z - .4)], [(3.0, y + 6.6, z + .45), (3.0, y + 7.4, z + .45)]]), True)
    tub(m, (X + .4, y + 1.0, -10.8), 2.75, 2.75, 1.25, (-1.3, 1.0), 61, 1.0)
    quad(m, (X + .4, y + 1.02, -10.8), -.5, 1.08, False)
    tub(m, (X + .2, y + 1.6, 34.2), 2.6, 2.6, 1.2, seed=63, under=1.6)
    quad(m, (X + .2, y + 1.62, 34.2), .4, .7)
    # the aircraft crane: its post stands, the jib has fallen over the side
    b, d = np.array([X - .5, y - 1.6, -16.4]), np.array([-.42, -.72, .50])
    m.post("hullgrey", b, [(1.2, 0), (1.15, .3), (.7, .4), (.62, 3.2), (.8, 3.4), (0, 3.5)], 24)
    d /= np.linalg.norm(d)
    x = np.cross(d, [0, 1., 0]); x /= np.linalg.norm(x); h = np.cross(x, d)
    n, L = 15, 14.5
    a0 = b + [-1.0, 1.2, .3]
    wide = lambda u: .30 + .75 * (1 - abs(u - .35)) ** 2
    rows = [[a0 + d * L * i / n + (x * p * .75 + h * q * .75) * wide(i / n) for i in range(n + 1)] for p, q in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for r in rows:
        m.line("hullgrey", r, .085, 6)
    for i in range(n):
        for j in range(4):
            u, v = rows[j], rows[(j + 1) % 4]
            m.bar("hullgrey", u[i], v[i + 1], .035, 5)
            m.bar("hullgrey", u[i], v[i], .035, 5)
    m.tufts(np.array(rows[0]), 40, .9, .025)
    tip = a0 + d * L
    m.box_("iron", tip, (.45, .5, .45), kit.turn(.4, "X"))
    m.line("iron", [b + [0, 3.4, 0], b + [-2.4, 1.2, 1.6], tip + [0, .4, 0]], .025, 5)
    m.line("iron", [tip, tip + [.2, -2.4, .3], tip + [.5, -4.0, .1]], .025, 5)
    tangle(m, (-8, 4, -30, -20), y, 16, (.6, 2.6))


def build():
    m = Hulk("yorktown").lines(246, 25.4, D, sheer=(.3, 1.4), stem=.045, counter=.05, fore=(1.02, .62), aft=(.85, .42), bilge=.20)
    m.hang = .55
    hull(m)
    m.cutup(-86, -118, 6.)
    hangar(m)
    flight(m)
    island(m)
    forecastle(m)
    m.bend(lambda p: p + np.stack([.18 * wob(p, 30, 3), .22 * sm(21, 26, p[:, 1]) * wob(p, 21, 2), 0 * p[:, 0]], 1))
    wrecks.lay(m, 22, 6.8)
    m.settle()
    m.spill(150, (-38, 34, -122, 122), ("hullgrey", "rust", "iron"), 2.6)
    return m.done()
