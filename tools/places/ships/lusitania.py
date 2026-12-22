"""The liner Lusitania at 93 m off the Old Head of Kinsale: fallen in on herself.

Numbers: 239.9 m long, 26.8 m across, four screws (en.wikipedia.org). State (Wikipedia): she lies on her starboard side at some 30 degrees, badly collapsed, the keel bent
into a curve, funnels rotted away, the superstructure slid off to starboard, the bow the best part of her. Three of the screws were raised in 1982; one is on her. Where the plates have fallen is drawn.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, tangle, wob, wrecks


def build():
    D = 18.4
    m = Liner("lusitania").lines(239.9, 26.8, D, sheer=(1.8, 3.2), stem=.012, counter=.05, fore=(1.0, .56), aft=(.85, .34), bilge=.20)
    m.hang, m.wear = 1.0, 1.0
    blast = lambda p: np.where(p[..., 0] < 0, np.clip(1.3 - .8 * np.hypot((p[..., 2] - 62) / 7, (p[..., 1] - 6) / 4) + .4 * wob(p, 4, 5), 0, 1), 0)
    m.shell([(0, 9.6, "hullred"), (9.6, D - .02, "hullblack")], [(11.4, -96, 104, 2.6, .19, 9), (13.8, -100, 108, 2.5, .19, 10), (16.4, -102, 110, 2.4, .20, 8)], .46, hang=1.6, aprons=.5, rail=.35, decks=.55, holes=blast)
    m.cutup(-86, -116, 6.)
    m.drive(-102, 4.2, 4.0, 2.6, 4, [(-112.4, 9.5), (-112.2, 2.2), (-116.5, 2.0), (-117.6, 9.5)], -.15)
    m.house_(-72, 56, 13.2, D, D + 2.7, win=(2.2, .8, 1.), roof="rust")
    m.promenade(-68, 54, 13.0, D + 2.7, D + 5.4)
    y = D + 5.4
    for z0, z1, w in ((40, 53, 8.5), (-14, 32, 5.0), (-60, -30, 5.2)):
        m.house_(z0, z1, w, y, y + 2.5, win=(2.2, .8, 1.), roof="rust")
    for z in (36, 13, -10, -33):
        m.shaft(z, y + 2.6 if z != 36 and z != -33 else y + .1, 3.7)
    for s in (-1, 1):
        for z in np.arange(-56, 50, 9.):
            m.horn(s * 6.6, y, z, .55, 2.7, s * .4)
    m.falls(-60, 50, 12.8, y, 11.)
    for z in (88, 76, -84):
        m.hold(z, 1.9, 2.1, .8)
        m.winch(0, z - 4.6)
    m.bow_gear(103, 1.2)
    m.boom(68, m.y(68), 26, .42, (-14, D + 3, 44))
    roof = lambda p: sm(D - 2, D + 7, p[:, 1])
    m.bend(lambda p: p + np.stack([-4.5 * roof(p) * (.7 + .5 * wob(p, 31, 4)), -2.6 * roof(p) * np.clip(.7 + wob(p, 26, 6), 0, 2), 0 * p[:, 0]], 1))
    m.lie(58, 2.4, .62, 3)
    m.bend(lambda p: p + np.stack([2.4 * np.cos(p[:, 2] / 42) + .7 * wob(p, 23, 3), sm(1.5, 7, p[:, 1]) * (.9 * wob(p, 13, 4) + .35 * wob(p, 5, 7)), 0 * p[:, 0]], 1))
    tangle(m, (-26, -13, -66, 58), .0, 170, (.9, 4.6))
    m.spill(230, (-32, 24, -108, 104), ("hullblack", "rust", "rustpale", "iron", "hullwhite"), 3.)
    return m.done()
