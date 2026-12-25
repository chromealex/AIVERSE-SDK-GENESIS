"""The submarine ARA San Juan (S-42, type TR-1700) at 907 m in the Argentine Sea.

Numbers: 66 m long, 7.3 m across (en.wikipedia.org). State, from the pictures the Argentine Navy published in 2018 and the reports on them: the pressure hull
imploded but in one piece, bow, sail and screw torn off and lying near by in a field some 80 by 100 m. The folds of the hull are drawn.
"""
import math

import numpy as np

from boats import TAU, Boat, kit, wob


def build():
    m = Boat("san-juan", 66, 3.65, (9, 2.2), (24, 1.8, .92))
    m.hang = .25
    rot = lambda s: lambda p: np.clip(.08 + .6 * (wob(p, 4.6, s) + .5 * wob(p, 1.6, s + 1) - .78), 0, 1)
    hull = m.part()
    hull.hull(-27, 18, worn=rot(3), torn=3., welds=4.4)
    for z in (-15, 9):
        hull.lid(z, z > 0, .36)
    hull.crush(.23, 5.5, 4)
    hull.bend(lambda p: p - np.stack([0 * p[:, 0], .30 * np.maximum(p[:, 1] - 3.0, 0) * (1 + .5 * wob(p, 8, 2)), 0 * p[:, 0]], 1) + .22 * np.stack([wob(p, 3.4, 5), wob(p, 3.9, 6), 0 * p[:, 0]], 1))
    m.place(hull, (0, 0, 0), 0, 9, 1.0)
    nose = m.part()
    nose.hull(20, m.b, worn=rot(6), torn=2.4)
    for x in (-1.5, -.5, .5, 1.5):                                                                     # doors of the six tubes
        for y in (4.4, 5.4) if abs(x) < 1 else (4.4,):
            r = math.hypot(x, y - m.R)
            z = m.b - 9 + 9 * (1 - (r / m.R) ** 2.0) ** (1 / 2.2)
            u = np.linspace(0, TAU, 23)
            nose.sheet_("iron", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(23, z + e)], 1) for q, e in ((.40, -.4), (.40, .04), (.33, .05), (.31, -.03))], 1), True)
            nose.sheet_("hole", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(23, z + .03)], 1) for q in (.32, 0)], 1), True)
    nose.crush(.05, 3, 2)
    nose.pose(kit.move(0, 0, -26))
    m.place(nose, (-16, 0, 25), .9, 24, .9)
    sail = m.part()
    sail.tower(0, 5.0, 1.0, 4.9, 0, .05, True, None, ((.45, .2), (.15, .22), (-.15, .24), (-.45, .2)), ((.33, 1.4, .4, 1.5),), .08, .4)
    sail.post("iron", (0, 4.9, .6), [(.15, 0), (.15, 2.2), (.2, 2.25), (.2, 2.7), (0, 2.75)], 14)
    m.place(sail, (14, 0, 13), 2.0, 80, .4)
    tail = m.part()
    tail.hull(m.a, m.a + 3.4, worn=rot(8), torn=1.2)
    tail.screw((0, m.R, m.a - .35), 2.1, 1, 7, .50, .2, 1.0)
    tail.pose(kit.move(0, 0, -m.a))
    m.place(tail, (12, 0, -26), .6, 10, .8, 6)
    fins = m.part()                                                                                    # the cross of the rudders, thrown clear
    fins.fins(0, 0, .3, 3.4, 2.8, .2)
    fins.bar("hullblack", (0, 0, -1.6), (0, 0, 1.6), (.5, .7), 18)
    m.place(fins, (-11, 0, -21), 1.2, 18, .3)
    m.scrap(70, (-26, 26, -36, 36), big=1.9)
    m.litter(330, (-30, 30, -40, 40))
    m.spill(80, (-27, 27, -36, 36), ("hullblack", "rust", "iron", "aluminium"), 1.5)
    return m.fresh().done()
