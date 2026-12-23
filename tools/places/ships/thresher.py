"""The submarine USS Thresher (SSN-593) at 2 560 m: crushed on the way down, five large pieces in a field of wreckage.

Numbers: 85 m long, 9.8 m across; sail, sonar dome, bow, engineering spaces, operations spaces and stern planes were found over some 134 000 square metres
(en.wikipedia.org). Here the pieces lie much closer together than on the bed, so that they can be seen from one place; their shapes are drawn.
"""
import math

import numpy as np

from boats import Boat, kit, wob


def build():
    m = Boat("thresher", 84.9, 4.85, (17, 2.0), (42, 1.6, .95))
    m.hang = .45
    R = m.rng
    rot = lambda s: lambda p: np.clip(.16 + .75 * (wob(p, 4.2, s) + .55 * wob(p, 1.7, s + 1) - .52), 0, 1)
    dome = m.part()
    dome.hull(31.5, m.b, worn=rot(2), torn=2.8)
    dome.crush(.13, 3.5, 3)
    m.place(dome, (2, 0, 34), .35, 40, 1.6, -9)
    for z0, z1, at, yaw, roll, much, s in ((8, 21, (19, 0, 5), 1.25, 55, .24, 5), (-14, -1, (-17, 0, -7), 2.4, 110, .20, 9)):
        part = m.part()
        part.hull(z0, z1, worn=rot(s), torn=4.)
        part.crush(much, 4.5, s)
        part.bend(lambda p: p + .35 * np.stack([wob(p, 5, s), wob(p, 6, s + 1), 0 * p[:, 0]], 1))
        part.pose(kit.move(0, 0, -(z0 + z1) / 2))
        m.place(part, at, yaw, roll, 1.4)
    aft = m.part()
    aft.hull(m.a, -25, worn=rot(7), torn=3.2)
    z = m.a + 5.6
    aft.fins(z, m.R, .5, 5.2, 3.6, .24)
    aft.fins(z, m.R, .5, 5.0, 3.6, .24, upright=True)
    aft.screw((0, m.R, m.a - .4), 2.3, 1, 7, .5, .2, .8)
    aft.crush(.06, 4, 6)
    aft.pose(kit.move(0, 0, 34))
    m.place(aft, (5, 0, -36), .75, 24, 1.7)
    sail = m.part()
    sail.tower(0, 2.9, .95, 4.7, 0, 0, False, (2.7, 4.6, 1.9), ((.3, .2), (-.3, .22)), ((.68, 2., .35, 1.3),), .16, .2)
    m.place(sail, (-20, 0, 22), .9, -80, .5)
    for q in range(3):                                                                                  # rings of the hull that came out whole
        ring = m.part()
        t = np.linspace(-2.6, 2.6 - .5 * q, 45) * m.R
        for z in (0, .75, 1.5):
            ring.sheet_("rust", np.stack([ring.ring(1.)(z, t), ring.ring(.93)(z, t)], 1), True)
        ring.skin("hullblack", ring.ring(), np.linspace(-.3, 1.8, 5), t, True, worn=rot(q + 20))
        ring.crush(.22, 4, q)
        m.place(ring, ((-6, 0, 16), (11, 0, -16), (-25, 0, -28))[q], R.uniform(0, 6), 0, .7, 74 + 8 * q)
    m.scrap(130, (-44, 44, -56, 54), big=2.7)
    m.litter(420, (-46, 46, -58, 56))
    m.spill(110, (-42, 42, -56, 52), ("hullblack", "rust", "iron", "aluminium"), 1.8)
    return m.done()
