"""The Empress of Ireland at 40 m in the Saint Lawrence: whole, on her starboard side, silt up to the decks.

Numbers: 173.7 m long, 20 m across, two screws, two funnels (en.wikipedia.org). State (Wikipedia, dives): she lies on her starboard side at some 65 degrees; the collier's hole
amidships to starboard is under her; funnels and masts are gone, the wooden parts of the upper houses have fallen, a hole was blown in the port side for the salvage of 1914. Its place and
the small damage are drawn.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, tangle, wob, wrecks


def build():
    D = 14.2
    m = Liner("empress-of-ireland").lines(173.7, 20.0, D, sheer=(1.6, 2.8), stem=.012, counter=.05, fore=(.95, .52), aft=(.85, .34), bilge=.22)
    m.hang, m.wear = .8, .8
    salvage = lambda p: np.where(p[..., 0] > 0, np.clip(1.4 - .85 * np.hypot((p[..., 2] - 12) / 2.2, (p[..., 1] - 11.6) / 1.5) + .2 * wob(p, 2, 5), 0, 1), 0)
    m.shell([(0, 7.6, "hullred"), (7.6, D - .02, "hullblack")], [(9.4, -70, 74, 2.5, .18, 9), (11.8, -74, 78, 2.4, .19, 8)], .22, hang=1.1, aprons=.2, rail=.5, decks=.45, holes=salvage)
    m.cutup(-60, -83, 4.6)
    m.drive(-74, 3.9, 3.2, 2.35, 4, [(-80.6, 7.2), (-80.4, 1.6), (-84.4, 1.5), (-85.4, 7.2)], .12)
    m.promenade(-40, 36, 9.9, D, D + 2.6, 2.6, 2.1)
    m.house_(-37, 34, 8.2, D + 2.6, D + 5.1, win=(2.1, .8, 1.), roof="planks")
    y = D + 5.1
    m.house_(24, 32, 5.4, y, y + 2.4, win=(1.7, .8, .9), roof="rust")
    for z in (12, -12):
        m.shaft(z, y + .05, 2.6)
    for s in (-1, 1):
        for z in (18, 6, -4, -20, -30):
            m.horn(s * 3.8, y, z, .42, 2.3, s * .4)
    m.skylight(0, y); m.skylight(-24, y)
    m.falls(-34, 30, 9.6, y - 2.5, 10., .12)
    for z in (62, 51, -50, -62):
        m.hold(z, 2.1, 2.3, .9)
        for s in (-1, 1):
            m.winch(s * 2.8, z - 4.6)
    m.bow_gear(74, .9)
    m.boom(56, m.y(56), 20, .34, (-9, D + 2, 38))
    m.boom(-56, m.y(-56), 18, .32, (-10, D + 1, -70))
    top = lambda p: sm(D, D + 5, p[:, 1])
    m.bend(lambda p: p + np.stack([-1.4 * top(p) * (.6 + .6 * wob(p, 21, 4)), -.7 * top(p) * np.clip(.6 + wob(p, 17, 6), 0, 2), 0 * p[:, 0]], 1))
    m.lie(64, 3.6, .10)
    tangle(m, (-19, -11, -46, 42), .0, 70, (.7, 3.2))
    m.spill(110, (-24, 18, -78, 80), ("hullblack", "rust", "iron", "planks"), 2.)
    return m.done()
