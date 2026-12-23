"""The nuclear submarine Kursk (K-141, project 949A) as she lay at 108 m in the Barents Sea from August 2000 until she was raised in October 2001.

Numbers: 154 m long, 18.2 m across, two screws of seven blades, 24 launchers outside the pressure hull, two and two under one door
(en.wikipedia.org, Oscar-class submarine). State (en.wikipedia.org, Kursk submarine disaster): the first 18 m are twisted metal, the damage reaches the sail,
the bow has ploughed into the clay, a periscope is up, she lists; pieces of the nose lie near and behind her. List and trim differ between the sources
(from 2 to 25 and from 2 to 7 degrees), here 12 and 2.5. After the pictures of the raised hull: black rubber lost in patches, a white ring and stripes
round the after escape hatch. The shape of the tears is drawn.
"""
import math

import numpy as np

from boats import TAU, Boat, kit, limber, sm, steps, wob, wrecks

kit.MATERIALS["mark"] = (wrecks.METAL, (.62, .62, .58))


def build():
    m = Boat("kursk", 154, 6.7, (22, 2.3), (58, 1.8, .90), .4)
    m.hang = 0.
    end = m.b - 20
    burst = lambda p: np.clip(1.25 - (end + 1 - p[..., 2]) / 11 + .55 * wob(p, 4.6, 3) + .35 * wob(p, 1.7, 5) - .05 * np.clip(6 - p[..., 1], 0, 6), 0, 1) * (p[..., 2] > end - 15)
    tiles = lambda p: .04 + .5 * np.clip(wob(p, 7, 2) + .4 * wob(p, 1.6, 8) - .95, 0, 1)
    m.hull(m.a, end, worn=lambda p: np.maximum(burst(p), tiles(p)), torn=6., welds=7., cell=1.15)
    m.skin("rust", m.ring(.985), steps(m.a + 12, end - 6, 2.6), np.linspace(-math.pi * m.R, math.pi * m.R, 41), True, worn=lambda p: np.clip(burst(p) - .25, 0, 1), both=False)
    m.skin("rust", m.ring(.72), steps(end - 26, end - 3, 1.3), np.linspace(-math.pi * m.R, math.pi * m.R, 37), True, worn=lambda p: np.clip(1.1 * burst(p) - .30, 0, 1))
    t = np.linspace(-math.pi, math.pi, 49) * m.R
    R = m.rng
    for z in np.arange(end - 13, end - .5, .9):                                                       # frames of the light hull in the tear, bent
        g = np.stack([m.ring(.985)(z, t), m.ring(.86)(z, t)], 1)
        g[..., 2] += .5 * wob(g, 6, z)
        m.sheet_("rust", g, True, worn=lambda p, z=z: np.clip(.1 + .75 * sm(end - 12, end, p[:, 2]) + .5 * wob(p, 3, z) * sm(end - 14, end - 3, p[:, 2]), 0, 1))
    for _ in range(90):                                                                                # pipes, air bottles, cables torn out forwards
        a, q = R.uniform(0, TAU), R.uniform(1.2, 6.1)
        p = np.array([q * math.sin(a), m.R + q * math.cos(a), end - R.uniform(0, 8)])
        n = np.linspace(0, 1, 7)[:, None]
        L = R.uniform(1.5, 7)
        m.line("iron" if R.random() < .6 else "rust", p + n * [R.normal(0, .3) * L, R.normal(-.1, .25) * L, L] + np.cumsum(R.normal(0, .06 * L, (7, 3)), 0) - n ** 2 * [0, R.uniform(0, .3) * L, 0], R.choice([.025, .05, .08, .16]), 6)
    for _ in range(16):                                                                                # curled plates of the light hull
        a = R.uniform(-2.4, 2.4)
        u, v = np.linspace(0, 1, 11), np.linspace(-1, 1, 8)
        w, L, k = R.uniform(.7, 1.9), R.uniform(2, 5.5), R.uniform(-.9, 1.4)
        base = np.array([m.R * math.sin(a), m.R + m.R * math.cos(a), end - 5])
        n, s = np.array([math.sin(a), math.cos(a), 0]), np.array([math.cos(a), -math.sin(a), 0])
        g = base + (v[None, :, None] * w * (1 - .35 * u[:, None, None])) * s + L * (np.sin(k * u) / k)[:, None, None] * [0, 0, 1.] + L * ((1 - np.cos(k * u)) / k)[:, None, None] * n
        g += .16 * wob(g, 1.7, a)[..., None] * n
        m.sheet_("hullblack", g, True, worn=lambda p, b=base, L=L: np.clip(.85 * np.linalg.norm(p - b, axis=1) / L - .05 + .35 * wob(p, 1.3, a), 0, .96))
    m.bend(lambda p: p * [1, 1, 1])
    # the doors of the launchers: six to a side, each over two
    f = m.ring()
    for s in (-1, 1):
        for i in range(6):
            z, a = 38 - i * 7.3, s * 5.6
            for w, h, up, mat in ((6.7, 3.5, .012, "hole"), (6.55, 3.36, .035, "hullblack")):
                m.panel(z, a, w, h, mat, up)
            for q in (-2.2, 2.2):
                m.panel(z + q, a - s * 1.75, .5, .22, "iron", .05)
    limber(m, -42, 44, 11.5, 2.3, .5, .16)
    limber(m, -46, 40, 2.6, 3.1, .3, .10)
    for z, g in ((-50, 0), (-20, 0), (-2.5, 0)):
        m.lid(z, g, .5)
    # the after escape hatch: a white ring, stripes fore and aft and across, so that a rescue craft can find it
    z0, t = -50, np.linspace(0, TAU, 41)
    for r0, r1 in ((1.35, 1.6), (.72, .80)):
        m.sheet_("mark", np.stack([f(z0 + r * np.cos(t), r * np.sin(t)) + [0, .035, 0] for r in (r0, r1)], 1), True)
    for dz, w, da, h in ((3.0, 2.4, 0, .22), (-3.0, 2.4, 0, .22), (0, .22, 3.0, 2.4), (0, .22, -3.0, 2.4)):
        m.panel(z0 + dz, da, w, h, "mark", .03)
    # the sail: long and low, the doors of its escape chamber, the periscope up
    y = m.top(18)
    m.tower(19, 14.5, 1.85, 5.4, None, .03, True, None, ((.62, .55), (.42, .32), (.22, .42), (.04, .3), (-.16, .42), (-.40, .5)), ((.30, 2.2, .35, 1.3), (.27, 3.6, .22, 1.)), .06, .55)
    for z, r, h in ((25.4, .11, 4.6), (22.9, .16, 1.4)):
        m.post("iron", (0, y + 5.2, z), [(r * 1.7, 0), (r * 1.6, .5), (r, .55), (r, h), (r * 1.25, h + .02), (r * 1.25, h + .4), (0, h + .45)], 16)
    m.rail("iron", np.stack([np.full(14, 1.2), [m.top(z) - .1 for z in np.linspace(4, -16, 14)], np.linspace(4, -16, 14)], 1), .9, 2., 2, .35)
    # the stern: planes, rudders, two screws on their shafts
    z = m.a + 12
    c = float(m.mid(z))
    m.fins(z, c, 1.4, 9.2, 6.2, .42, .28)
    m.fins(z - .5, c, 1.4, 7.0, 7.0, .42, .30, upright=True)
    for s in (-1, 1):
        x = s * 3.1
        m.bar("hullblack", (x * .82, c - .2, z + 7), (x, c - .5, z - 6.2), (.95, .42), 18)
        m.screw((x, c - .5, z - 6.8), 2.45, s, 7, .5, .2, .9)
        m.sheet_("hullblack", np.array([[(x * .2, c + e, z - 2.), (x * .2, c + e, z - 5.6)] for e in (-.12, .12)] + [[(x, c - .5 + e, z - 2.), (x, c - .5 + e, z - 5.6)] for e in (.12, -.12)]), True)
    # wider than high amidships
    m.bend(lambda p: p * np.stack([1 + .36 * np.clip((p[:, 2] - m.a - 8) / 40, 0, 1) * np.clip((y - .1 - p[:, 1]) / 1.2, 0, 1), 1 + 0 * p[:, 0], 1 + 0 * p[:, 0]], 1))
    m.bend(lambda p: p + np.stack([.04 * wob(p, 13, 3), .05 * wob(p, 11, 5) - 1.3 * sm(end - 14, end + 2, p[:, 2]) * np.clip((p[:, 1] - 5) / 7, 0, 1), 0 * p[:, 0]], 1))
    m.fresh()
    m.worn = {k: v for k, v in m.worn.items() if v is not None}
    wrecks.lay(m, 12, 5.4, 2.5)
    m.parts["hullblack"] = m.parts.pop("coat")                                                         # the bank of clay is laid along these
    m.worn["hullblack"] = m.worn.pop("coat")
    m.mound(m.a + 20, end + 4, 1.1, 8)
    m.parts["coat"], m.worn["coat"] = m.parts.pop("hullblack"), m.worn.pop("hullblack")
    m.scrap(34, (-19, 19, end - 12, end + 26), "coat", 2.6)
    m.scrap(5, (-9, 9, m.a - 52, m.a - 30), "coat", 1.8)                                                # a cover of a tube lay fifty metres behind her
    m.litter(170, (-17, 17, end - 14, end + 24))
    return m.done()
