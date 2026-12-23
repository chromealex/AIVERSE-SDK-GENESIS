"""The passenger ship Admiral Nakhimov at 47 m off Novorossiysk: whole, on her starboard side.

Numbers: 174.3 m long, 21 m across, two funnels, two screws (en.wikipedia.org, "SS Admiral Nakhimov"). State: she lies on her starboard side; the hole made by the bulk carrier Pyotr Vasev, some 90 square metres
between the engine and the boiler rooms, is in that side (reports of the inquiry). The exact heel, the growth and the small damage are drawn. She is a grave.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, wob, wrecks


def build():
    D = 13.7
    m = Liner("admiral-nakhimov").lines(174.3, 21.0, D, sheer=(1.6, 2.8), stem=.012, counter=.05, fore=(.92, .50), aft=(.85, .34), bilge=.20)
    m.hang, m.wear = .5, .55
    ram = lambda p: np.where(p[..., 0] < 0, np.clip(1.4 - .8 * np.hypot((p[..., 2] + 4) / 5.2, (p[..., 1] - 5) / 4.2) + .3 * wob(p, 3, 5), 0, 1), 0)
    m.shell([(0, 7.2, "hullred"), (7.2, D - .02, "hullwhite")], [(8.8, -70, 74, 2.5, .19, 9), (11.3, -74, 78, 2.4, .20, 8)], .14, hang=.9, aprons=.1, rail=.6, decks=.35, holes=ram)
    m.cutup(-60, -83, 4.6)
    m.drive(-74, 4.0, 3.2, 2.4, 4, [(-80.6, 7.2), (-80.4, 1.6), (-84.4, 1.5), (-85.4, 7.2)], .1)
    m.house_(-46, 40, 10.4, D, D + 2.6, win=(2., .8, 1.), roof="planks")
    m.promenade(-43, 38, 10.3, D + 2.6, D + 5.2, 2.8, 2.2)
    y = D + 5.2
    m.house_(-34, 34, 6.4, y, y + 2.5, win=(2.1, .85, 1.), roof="planks", rail=.5)
    m.house_(24, 34, 9.4, y + 2.5, y + 5.0, win=(1.5, .95, .95), roof="planks", curve=.8, rail=.5)                       # the bridge
    for z in (10, -13):
        m.stack(z, y + 2.5, 2.7, 9.5, .08, "hullwhite", "hullblack", 1.35, worn=.45)
    for s in (-1, 1):
        for z in (19, 1, -5, -22, -30):
            m.horn(s * 3.8, y + 2.5, z, .40, 2.0, s * .4)
    m.skylight(-28, y + 2.5)
    m.falls(-38, 20, 10.1, y, 11., .55)
    for z in (62, 50, -54, -65):
        m.hold(z, 2.1, 2.2, .9)
        for s in (-1, 1):
            m.winch(s * 2.8, z - 4.4)
    m.bow_gear(75, .95)
    m.boom(56, m.y(56), 21, .34, None, 4)
    m.boom(-59, m.y(-59), 19, .32, None, 3)
    m.bend(lambda p: p + np.stack([-.35 * sm(D, D + 8, p[:, 1]) * (1 + wob(p, 21, 4)), .2 * wob(p, 17, 6) * sm(D, D + 8, p[:, 1]), 0 * p[:, 0]], 1))
    m.lie(62, 2.8, .05)
    m.spill(60, (-28, 20, -76, 78), ("hullwhite", "iron", "rust"), 1.6)
    return m.done()
