"""The submarine KRI Nanggala (402, type 209/1300) at 838 m north of Bali: broken into three parts.

Numbers: 59.5 m long, 6.2 m across (en.wikipedia.org). State: the Indonesian Navy said in April 2021 that the boat lies in three parts and showed a rudder, a piece of
the hull, the anchor and other things from the camera of MV Swift Rescue (reports of benarnews.org, republika.co.id). How the parts lie is drawn.
"""
import math

import numpy as np

from boats import TAU, Boat, kit, wob


def build():
    m = Boat("nanggala", 59.5, 3.1, (8, 2.2), (22, 1.8, .92))
    m.hang = .15
    rot = lambda s: lambda p: np.clip(.04 + .5 * (wob(p, 4.6, s) + .5 * wob(p, 1.6, s + 1) - .85), 0, 1)
    for z0, z1, at, yaw, roll, much in ((13, m.b, (6, 0, 28), .5, 28, .05), (-15, 11, (0, 0, 0), 0, 12, .10), (m.a, -17, (-9, 0, -29), -.6, -24, .05)):
        part = m.part()
        part.hull(z0, z1, worn=rot(z0 + 40), torn=2.4, welds=4.2)
        if z0 < -20:
            z = m.a + 4.4
            part.fins(z, m.R, .4, 3.3, 2.4, .17)
            part.fins(z, m.R, .4, 3.3, 2.6, .17, upright=True)
            part.screw((0, m.R, m.a - .35), 1.75, 1, 5, .62, .2, .6)
        if z1 > 20:
            for x in (-1.35, -.45, .45, 1.35):
                for y in (3.0, 4.0):
                    r = math.hypot(x, y - m.R)
                    z = m.b - 8 + 8 * (1 - (r / m.R) ** 2) ** (1 / 2.2)
                    u = np.linspace(0, TAU, 21)
                    part.sheet_("iron", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(21, z + e)], 1) for q, e in ((.36, -.4), (.36, .03), (.30, .04), (.28, -.03))], 1), True)
                    part.sheet_("hole", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(21, z + .02)], 1) for q in (.29, 0)], 1), True)
            part.fins(20, 4.2, 2.4, 4.2, 1.5, .12, .1)
        if z0 == -15:
            part.lid(-9, False, .34)
            part.lid(8, True, .34)
        part.crush(much, 4.5, z0)
        part.pose(kit.move(0, 0, -(z0 + z1) / 2))
        m.place(part, at, yaw, roll, 1.0)
    sail = m.part()
    sail.tower(0, 3.9, .85, 4.1, 0, .05, True, None, ((.4, .18), (.1, .2), (-.2, .2)), (), .04, .4)
    m.place(sail, (-13, 0, 9), 1.9, 78, .3)
    c = np.array([9.5, .22, 14.])                                                                      # the anchor with a length of chain
    m.bar("iron", c, c + [1.1, .08, .5], (.09, .07), 10)
    for s in (-1, 1):
        m.line("iron", [c, c + [-.1, .05, s * .32], c + [.35, .16, s * .55 + .1]], .085, 8)
    p = np.stack([np.linspace(1.2, 5.2, 24), np.full(24, -.12), .55 + 1.1 * np.sin(np.linspace(0, 3.4, 24))], 1) + c
    for i in range(23):
        m.link("iron", p[i], p[i + 1] - p[i], .11, .025, bool(i % 2))
    m.scrap(40, (-22, 22, -36, 38), big=1.6)
    m.litter(200, (-24, 24, -38, 40))
    m.spill(50, (-22, 22, -36, 38), ("hullblack", "rust", "iron"), 1.4)
    return m.fresh().done()
