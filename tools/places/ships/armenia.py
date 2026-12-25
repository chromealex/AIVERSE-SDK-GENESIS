"""The motor ship Armenia some 1 500 m down in the Black Sea, off Yalta: whole, upright, the upper works crushed.

Numbers: 107.7 m long, 15.5 m across, two funnels (ru.wikipedia.org). State (Ministry of Defence of Russia, 2020): the hull has kept its shape and stands on an even keel; the upper decks
and houses are badly broken; no hole of a torpedo was seen in the part of the hull above the silt. In that depth the Black Sea has no oxygen: little rust, no life. The way the houses lie is drawn.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, tangle, wob, wrecks


def build():
    D = 8.6
    m = Liner("armenia").lines(107.7, 15.5, D, sheer=(1.0, 2.2), stem=.012, counter=.05, fore=(.92, .50), aft=(.85, .36), bilge=.22)
    m.hang, m.wear = .18, .55
    m.shell([(0, 5.2, "hullred"), (5.2, D - .02, "hullblack")], [(6.7, -44, 47, 2.1, .18, 10)], .06, hang=.6, rail=.55, decks=.3, step=1.)
    m.cutup(-38, -52, 3.0)
    m.drive(-45.5, 2.8, 2.2, 1.6, 3, [(-49.0, 4.6), (-48.9, 1.0), (-51.6, 1.0), (-52.2, 4.6)], .1)
    m.promenade(-28, 24, 7.6, D, D + 2.5, 2.4, 1.7)
    m.house_(-25, 23, 6.2, D + 2.5, D + 4.9, win=(1.8, .75, .95), roof="planks", rail=.3)
    y = D + 4.9
    m.house_(15, 21, 5.6, y, y + 2.3, win=(1.4, .85, .85), roof="rust")
    m.shaft(7, y + .05, 1.6); m.shaft(-7, y + .05, 1.6)
    for s in (-1, 1):
        for z in (11, 1, -3, -14):
            m.horn(s * 2.8, y, z, .32, 1.7, s * .5)
    m.skylight(-18, y, 1.2, 1.8, .7)
    m.falls(-20, 14, 7.3, y - 2.4, 8.5)
    mid = lambda p: sm(-27, -17, p[:, 2]) * (1 - sm(9, 21, p[:, 2]))

    def crush(p):
        up = np.maximum(p[:, 1] - D + .6, 0)
        k = mid(p) * np.clip(.80 + .22 * wob(p * [1, 0, 1], 11, 3), 0, .93)
        return np.stack([p[:, 0] * (1 + .16 * k * sm(0, 4, up)) + .5 * k * sm(0, 3, up) * wob(p, 7, 5), p[:, 1] - up * k + .42 * k * sm(0, 2, up) * wob(p, 4.5, 6), p[:, 2] + .4 * k * sm(0, 3, up) * wob(p, 6, 8)], 1)
    m.bend(crush)
    for z in (38, 30, -33, -41):
        m.hold(z, 1.6, 1.8, .8)
        m.winch(0, z - 3.6)
    m.bow_gear(44, .75)
    m.boom(34, m.y(34), 14, .26, (6.8, D + 1.4, 20))
    m.boom(-37, m.y(-37), 6, .26, None, 2)
    for i, (x, z) in enumerate(((10.5, 6), (-11, -9))):
        f = m.part(); f.hang, f.wear = .2, .8
        f.stack(0, 0, 1.6, 6.2, 0, "hullblack", "hullblack", worn=.6)
        f.bend(lambda p: p * [1, 1, .6])
        m.place(f, (x, 0, z), .5 + 1.4 * i, 0, .4, 88)
    tangle(m, (-6, 6, -19, 13), D + .5, 70, (.6, 2.8))
    wrecks.lay(m, 3, 2.8)
    m.mound(-52, 55, .5, 4)
    m.spill(90, (-16, 16, -46, 48), ("rust", "iron", "hullwhite"), 1.7)
    return m.done()
