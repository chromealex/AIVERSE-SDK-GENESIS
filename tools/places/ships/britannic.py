"""The hospital ship Britannic at 122 m off Kea: the largest liner on the sea floor, nearly whole on her starboard side.

Numbers: 269.1 m long, 28.7 m across, three screws, five sets of great gantry davits (en.wikipedia.org). State (Wikipedia, dives since 1976): she lies on her
starboard side which hides the hole of the mine; the bow is bent and hangs on by a few plates where it struck the bottom first; the funnels came off and lie near by; the hull was painted white with
a green band and red crosses. Growth covers her. The small damage and the place of the funnels are drawn.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, wob, wrecks


def gantry(m, x, y, z, s):
    """One of the huge lattice davits, its arms towards the side."""
    for d in (-1.3, 1.3):
        a, b, c = np.array([x, y, z + d]), np.array([x + s * .6, y + 8.4, z + d * .8]), np.array([x + s * 4.4, y + 12.6, z + d * .5])
        m.line("rust", [a, b, c], .17, 7)
        m.line("rust", [a - [s * 1.5, 0, 0], b - [s * .5, 0, 0], c], .13, 7)
        for k in np.linspace(.08, .92, 7):
            m.bar("rust", a + (b - a) * k, a - [s * 1.5, 0, 0] + (b - [s * .5, 0, 0] - a + [s * 1.5, 0, 0]) * min(1, k + .09), .05, 5)
    for k in (.3, .65, 1.):
        p = np.array([x + s * .6 * k, y + 8.4 * k, z])
        m.bar("rust", p - [0, 0, 1.3], p + [0, 0, 1.3], .08, 5)
    m.post("iron", (x - s * 1.6, y, z), [(.8, 0), (.8, .9), (.5, 1.1), (0, 1.12)], 16)


def build():
    D = 19.7
    m = Liner("britannic").lines(269.1, 28.7, D, sheer=(2.2, 3.4), stem=.012, counter=.035, fore=(.95, .55), aft=(.80, .34), bilge=.20)
    m.hang, m.wear = .55, .62
    # torn between the well deck and the bridge: the crack goes round most of the hull
    crack = lambda p: np.clip(1.25 - np.abs(p[..., 2] - 86 - 2.4 * wob(p, 9, 3)) / 1.7 + .3 * wob(p, 3, 5), 0, 1) * (sm(17, 11, p[..., 1]) if True else 1)
    m.shell([(0, 10.2, "hullred"), (10.2, 14.2, "hullwhite"), (14.2, 15.0, "hullblue"), (15.0, D - .02, "hullwhite")],
            [(12.2, -104, 116, 3.2, .19, 10), (14.6 + 1.3, -112, 120, 3.0, .19, 9), (18.2, -116, 124, 2.9, .20, 8)], .13, hang=.8, rail=.6, decks=.34, holes=crack, step=1.8)
    m.cutup(-96, -128, 6.5)
    m.drive(-113, 5.9, 4.6, 3.58, 3, [(-125.6, 11.5), (-125.4, 1.8), (-129.5, 1.5), (-131.6, 5.4), (-130.8, 11.5)], .1, (-119.6, 4.6, 2.5, 4))
    m.house_(-80, 74, 14.3, D, D + 2.7, win=(3.1, .7, .9), rail=0)
    m.promenade(-76, 72, 14.3, D + 2.7, D + 5.4, win=(3.4, .8, 1.))
    m.promenade(-72, 70, 14.1, D + 5.4, D + 8.1, win=(3.4, .8, 1.))
    y = D + 8.1
    for z0, z1, w in ((52, 66, 9.5), (7, 47, 5.2), (-44, 1, 5.2), (-66, -50, 5.4)):
        m.house_(z0, z1, w, y, y + 2.6, win=(2.2, .8, 1.), roof="rust", rail=.4)
    for z in (40, 14, -12, -38):
        m.shaft(z, y + 2.7 if z != 14 else y + 2.7, 3.5)
        for s in (-1, 1):
            m.horn(s * 4.4, y, z + 8, .5, 2.8, s * .5)
    for z in (28, 4, -54):
        m.skylight(z, y + 2.6 if z != 4 else y + 2.6)
    for z in (58, 44, -30, -44, -70):
        for s in (-1, 1):
            gantry(m, s * 11.2, y, z, s)
    m.falls(-62, 60, 13.9, y, 14.)
    for z in (106, 95, 83, -92, -103):
        m.hold(z)
        for s in (-1, 1):
            m.winch(s * 3.6, z - 5)
    m.bow_gear(118, 1.3)
    m.boom(92, m.y(92), 32, .5, (2, D + 11.5, 60))
    m.boom(-88, m.y(-88), 30, .45, None)
    k = sm(86, 88, np.array([0]))[0]
    m.bend(lambda p: p + np.stack([-5.5 * sm(86, 134, p[:, 2]) ** 1.3 + k, .6 * sm(86, 92, p[:, 2]) * wob(p, 13, 1), -3 * sm(96, 134, p[:, 2])], 1))
    m.bend(lambda p: p + np.stack([.16 * wob(p, 23, 3), .30 * sm(D, D + 9, p[:, 1]) * wob(p, 17, 2), 0 * p[:, 0]], 1))
    m.lie(83, 3.2, .06)
    for i, z in enumerate((64, 26, -22, -70)):                                                                  # funnels lie apart
        f = m.part()
        f.hang, f.wear = .5, .8
        f.stack(0, 0, 3.5, 19.5, 0, "hullwhite", "hullwhite", worn=.6)
        f.bend(lambda p: p * [1, 1, .62])
        m.place(f, (-36 - 6 * (i % 2), 0, z), 1.2 + .7 * i, 0, .9, 88)
    m.spill(110, (-44, -24, -118, 118), ("hullwhite", "rust", "iron"), 2.2)
    return m.done(longest=4.5)
