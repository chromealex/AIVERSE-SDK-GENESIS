"""The battleship Yamato, in two main pieces with a field of wreckage between them.

Numbers: 263 m long, 38.9 m across, draught 11 m (en.wikipedia.org). State (img.pacificwrecks.com/ship/ijn/yamato.html, survey of the city of Kure in 2016): the bow with its
torpedo damage broke off behind the second turret and lies on its starboard side, the crest of the chrysanthemum on its stem; the after part lies keel up with a crumpled
bottom, one of the four screws missing; turrets fell out and lie near, one was filmed by itself. How far the pieces lie apart, and the small damage, are drawn.
"""
import math

import numpy as np

from fleet import TAU, Hulk, gunhouse, kit, pit, sm, steps, tangle, wob, wrecks

D, WATER = 18.9, 11.


def flower(m, c, r=.75):
    """Sixteen petals, a second row between them."""
    for row, (off, h) in enumerate(((TAU / 32, .02), (0, .09))):
        for i in range(16):
            a = i * TAU / 16 + off
            u, v = np.linspace(.16, 1, 8), np.linspace(-1, 1, 7)
            w = .175 * np.minimum(1, u * 1.25) * np.sqrt(np.clip(1 - np.clip((u - .82) / .18, 0, 1) ** 2, 0, 1))
            x, y = u[:, None] * math.cos(a) - v[None] * w[:, None] * math.sin(a), u[:, None] * math.sin(a) + v[None] * w[:, None] * math.cos(a)
            m.sheet_("bronze", np.stack([x * r, y * r, h + .07 * (1 - v[None] ** 2) * np.sin(u[:, None] * 2.6)], -1) + c, True)
    m.sheet_("bronze", np.stack([np.stack([q * r * np.cos(t), q * r * np.sin(t), 0 * t + h], 1) for t in (np.linspace(0, TAU, 21),) for q, h in ((.2, .1), (.17, .2), (.1, .25), (0, .26))], 1) + c, True)


def bow(m):
    p = m.part()
    a, b = 27, 131.2
    R = p.rng
    blast = lambda q: np.where(q[..., 0] > 0, np.clip(1.25 - .8 * np.hypot((q[..., 2] - 84) / 5.5, (q[..., 1] - 6.2) / 3) + .4 * wob(q, 3, 5), 0, 1), np.clip(1.2 - .8 * np.hypot((q[..., 2] - 58) / 4.5, (q[..., 1] - 5.6) / 2.8) + .4 * wob(q, 3, 8), 0, 1))
    rot = p.eaten(5, .30, 7)
    p.plates(a, b, [(0, WATER - .4, "hullred"), (WATER - .4, D - .02, "hullgrey")], torn=(11, 0), worn=lambda q: np.maximum(rot(q), blast(q)))
    p.broken(a, 1, 11, (3.4, 6.2, 9.0, 11.8, 14.6, 17.0), 90)
    p.planking(a, 129.5, worn=.38, torn=(9, 0), pits=((66, 6.75), (44, 6.75)), cols=25)
    p.gunwale(a, 130.5, "hullgrey", 1.1, 1.6, .5, cut=(9, 1))
    p.ports(96, 124, 13.2, 3.0)
    p.ports(92, 126, 15.8, 2.7)
    v = np.linspace(0, 1, 16)
    p.line("hullgrey", np.stack([0 * v, float(p.top(1.)) * v, p.z(1., v)], 1), .20, 10)
    t, k = np.linspace(0, TAU, 33), np.linspace(-1, 1, 21)                                                  # the bulb under the stem
    r = np.sqrt(np.clip(1 - np.abs(np.clip(k, -1, 1)) ** 2.4, 0, 1))
    p.sheet_("hullred", np.stack([2.35 * r[:, None] * np.cos(t)[None], 3.3 + 3.2 * r[:, None] * np.sin(t)[None], 118.2 + 9.6 * k[:, None] + 0 * t[None]], -1)[::-1], True, worn=p.eaten(9, .2, 5))
    flower(p, np.array([0, 18.9, float(p.z(1., .87)) + .55]))
    for z, h in ((66, 1.0), (44, 3.6)):
        pit(p, z, h, r=6.8)
    for s in (-1, 1):
        c, e, g, n = p.frame_at(p.lift(s), 119.5, 15.0, s > 0)
        o = np.cos(t)[:, None] * e * 1.0 + np.sin(t)[:, None] * g * 1.2
        p.sheet_("hullgrey", np.stack([c + o * q + n * h for q, h in ((1.35, 0), (1.2, .25), (1., .28), (.85, 0))], 1), True)
        p.sheet_("hole", np.stack([c + o + n * .05, c + 0 * o + n * .05], 1), True)
        y = p.y_deck(108)
        p.post("iron", (s * 2.6, y, 108), [(1.2, 0), (1.2, .1), (.75, .2), (.68, .7), (1., 1.), (.95, 1.25), (0, 1.3)], 24)
        for z in (124, 114, 100, 84, 56):
            p.bollards((s * (float(p.half(p.s_of(z), 1)) - 1.), p.y_deck(z), z), r=.26, h=.75)
        for z in (112, 104, 97):
            p.cowl((s * 4.2, p.y_deck(z), z), .4, 1.1)
        u = np.linspace(0, 1, 12)                                                                              # breakwater
        e = p.deck_(90 - 7 * u, s * u * .86)
        p.sheet_("hullgrey", np.stack([e, e + [0, .8, -.2], e + [0, 1.4, -.4]], 1), True)
        if s > 0:                                                                                              # one anchor is left, to port, its cable on the deck
            w = np.linspace(0, 1, 34)[:, None]
            way = np.array([s * 2.6, y + .25, 109.3]) * (1 - w) + np.array([s * 3.4, p.y_deck(119) + .25, 119]) * w
            for i in range(33):
                p.link("iron", way[i], way[i + 1] - way[i], .24, .06, bool(i % 2))
            q = c + n * .5 - [0, 2.4, 0]
            p.bar("iron", c + n * .4, q, .22, 10)
            p.box_("iron", q - [0, .3, 0], (.35, .4, 1.5))
            for d in (-1.3, 1.3):
                p.bar("iron", q + [0, -.2, d], q + [.35, 1.6, d * 1.05], (.30, .10), 8)
    p.hatch((0, p.y_deck(94), 94), 1.1, 1.5, .5, True)
    for name, n, big in (("fresh", 200, .07), ("drip", 620, .09), ("pale", 420, .07)):                          # a crust on the stem and the edges of the deck
        for s in (-1, 0, 1):
            u = R.random(n)
            q = p.deck_(130.6 - 34 * u ** 1.6, s) if s else np.stack([0 * u, float(p.top(1.)) * u, p.z(1., u)], 1)
            S = big * R.uniform(.4, 1.6, n)
            p.grow("crust", q + R.normal(0, .05, (n, 3)), np.stack([S * 2.2, S * 1.6, S * .6], 1), [s, 0, .3 if s else 1], name)
    p.bend(lambda q: q + np.stack([.5 * wob(q, 19, 3), .45 * wob(q, 17, 5), 0 * q[:, 0]], 1))
    p.pose(kit.move(0, 0, -80))
    return p


def stern(m):
    """Keel up: built upright and turned over."""
    p = m.part()
    a, b = -131, -14
    eat = lambda q: np.clip(.12 + .55 * (wob(q, 13, 4) + .5 * wob(q, 4, 6) - .70) + .9 * sm(-46, -18, q[..., 2]) * np.clip(wob(q, 8, 9), 0, 1), 0, 1)
    p.plates(a, b, [(0, WATER - .4, "hullred"), (WATER - .4, D - .02, "hullgrey")], torn=(0, 12), worn=eat)
    p.broken(b, -1, 12, (3.0, 5.8, 8.6, 11.4, 14.2, 17.), 100)
    p.gunwale(a, b, "hullgrey", .6, 1.2, cut=(1, 10))
    c = np.linspace(-1, 1, 15)
    z = steps(a + 1, b - 10, 3)
    p.sheet_("planks", p.deck_(z[:, None], c[None])[:, ::-1], True, worn=p.eaten(8, .4, 6))
    p.cutup(-78, -122, 8.6)
    for s in (-1, 1):
        for x, y, z, long in ((3.6, 4.0, -101.5, 20), (9.2, 4.2, -88, 24)):                                    # four shafts with their brackets
            c = np.array([s * x, y - 1.4, z])
            p.bar("iron", c + [0, .0, 2.4], c - [0, 0, .2], (.72, .60), 20)
            p.bar("iron", c + [s * .3, 1.2, long], c, .36, 16)
            for d in ((s * 2.4, 4.4), (-s * 2.0, 4.8)):
                w = np.linspace(-1, 1, 9)
                e = c + [0, 0, 1.3] + np.linspace(0, 1, 5)[:, None, None] * np.array([d[0], d[1], .4])
                th = np.sqrt(1 - w ** 2) * .16
                for q in (-1, 1):
                    p.sheet_("hullred", e + np.stack([q * th, 0 * th, w * .85], 1)[None], True)
            if (s, x) != (1, 9.2):                                                                                 # the port outer screw is gone
                p.screw3(c - [0, 0, 1.6], 3.0, 3, 1.15, s)
            else:
                p.bar("iron", c, c - [0, 0, 1.5], (.32, .22), 14)
    p.slab("hullred", [(-108.5, 9.4), (-108.3, 1.0), (-116.4, .8), (-118.2, 4.0), (-117.8, 9.6)], 1.2, 0, .12)                 # the main rudder and the small one ahead of it
    p.slab("hullred", [(-90.0, 5.4), (-89.8, .6), (-94.0, .6), (-95.0, 5.2)], .8, 0, -.05)
    k = steps(-80, b - 9, 1.2)
    p.sheet_("hullred", np.stack([np.stack([0 * k + x, 0 * k + y, k], 1) for x, y in ((-1, .02), (-.95, -.12), (.95, -.12), (1, .02))], 1), True)
    for s in (-1, 1):
        q = steps(-66, b - 10, 1.2)
        e = p.lift(s)(q, np.full(len(q), 2.4))
        p.sheet_("hullred", np.stack([e, e + [s * .75, -.75, 0], e + [s * .80, -.72, 0], e + [s * .08, .06, 0]], 1)[::-s], True, worn=lambda r: np.clip(.1 + .8 * wob(r, 11, 3), 0, 1))
    dent = lambda q: sm(-62, -34, q[:, 2]) * (q[:, 1] < 9)
    p.bend(lambda q: q + np.stack([.45 * wob(q, 22, 3), .4 * wob(q, 19, 2) + dent(q) * (1.9 * np.clip(.35 + wob(q, 15, 6), 0, 2) + .5 * wob(q, 5, 8)), 0 * q[:, 0]], 1))
    p.pose(kit.move(0, 0, 72))
    return p


def build():
    m = Hulk("yamato").lines(263, 38.9, D, sheer=(.8, 4.4), stem=.05, counter=.05, fore=(1.15, .76), aft=(.95, .46), bilge=.18)
    m.hang, m.beards = .7, 3.
    m.place(bow(m), (12, 0, 62), .35, 97, 3.6)
    m.place(stern(m), (-10, 0, -66), -.12, 176, 5.)
    p = m.part()                                                                                                   # the turret: on its roof, its barrels in the mud
    gunhouse(p, (0, 0, 0), 0, 7.6, 8.6, 5.2, 3, 15.2, .56, .02, 3.05, rise=(0, .03, -.01))
    t = np.linspace(0, TAU, 49)
    o = np.stack([np.sin(t), 0 * t, np.cos(t)], 1)
    p.sheet_("iron", np.stack([o * r + [0, h, 0] for r, h in ((6.6, 0), (6.5, -1.2), (6.1, -1.25), (6.0, -4.6), (4.2, -4.8), (4.1, -8.4), (3.3, -8.6), (0, -8.6))], 1), True, worn=p.eaten(4, .25, 4))
    for a in np.arange(0, TAU, TAU / 20):
        d = np.array([math.sin(a), 0, math.cos(a)])
        p.bar("rust", d * 6.08 - [0, 1.3, 0], d * 6.05 - [0, 4.6, 0], .10, 5)
    m.place(p, (43, 0, -14), 2.3, 168, 4.4, 4)
    p = m.part()
    p.screw3((0, 0, 0), 3.0, 3, 1.15)
    p.pose(kit.turn(math.radians(72), "X"))
    m.place(p, (30, 0, -52), .8, 10, 1.3)
    tangle(m, (-26, 32, -4, 16), .0, 110, (.8, 4.4))
    m.spill(230, (-46, 52, -128, 108), ("hullgrey", "hullred", "rust", "iron"), 3.)
    return m.done()
