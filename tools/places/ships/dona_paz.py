"""The ferry Doña Paz some 500 m down in the Tablas Strait: whole and upright, burnt out.

Numbers: 93.1 m long, 13.6 m across, two screws (en.wikipedia.org). State (Wikipedia; found by RV Petrel in 2019): upright, in good order. She burnt before she sank, so paint is
left only low on the hull. The houses follow pictures of the ship, the small damage is drawn.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, tangle, wob, wrecks


def build():
    D = 7.8
    m = Liner("dona-paz").lines(93.1, 13.6, D, sheer=(.8, 2.6), stem=.055, counter=.03, fore=(1.0, .58), aft=(.75, .36), bilge=.22)
    m.hang, m.wear = .5, .7
    m.shell([(0, 4.9, "hullred"), (4.9, D - .02, "hullwhite")], [(6.3, -38, 38, 1.9, .18, 9)], .16, hang=1., aprons=.15, rail=.5, decks=.3, step=.9, deck="iron")
    m.cutup(-34, -45, 2.6)
    m.drive(-39.5, 2.5, 1.9, 1.4, 4, [(-42.6, 4.0), (-42.5, .9), (-44.8, .9), (-45.4, 4.0)], .15)
    m.house_(-36, 25, 6.7, D, D + 2.4, "hullwhite", (1.7, 1.0, .9), "iron", rail=.4)
    m.promenade(-34, 24, 6.7, D + 2.4, D + 4.8, 2.2, 1.5)
    m.house_(-31, 23, 6.3, D + 4.8, D + 7.1, "hullwhite", (1.7, .8, .8), "iron", rail=.5)
    y = D + 7.1
    m.house_(13, 22, 6.0, y, y + 2.4, "hullwhite", (1.25, .95, .85), "iron", .8, rail=.6)
    m.house_(-24, -12, 3.0, y, y + 2.0, "hullwhite", (2.4, .7, .7), "rust")
    m.stack(-18, y + 2.0, 1.55, 4.8, .14, "hullwhite", "hullblack", 1.7, worn=.45, cap=.25)
    m.boom(17, y + 2.4, 6.5, .16, None, 0, "hullwhite")
    m.boom(33, m.y(33), 12, .24, None, 2)
    m.hold(29.6, 1.7, 1.7, .8); m.hold(36.5, 1.4, 1.4, .8)
    m.winch(0, 33)
    m.bow_gear(39.5, .65)
    m.falls(-26, 10, 6.3, y - 2.3, 9., .3, 1.3)
    for s in (-1, 1):
        for z in (-8, 1, 8):
            m.horn(s * 2.2, y, z, .28, 1.4, s * .5)
    m.bend(lambda p: p + np.stack([.12 * sm(D, y, p[:, 1]) * wob(p, 9, 4), -.28 * sm(D + 2, y, p[:, 1]) * np.clip(.5 + wob(p * [1, 0, 1], 9, 6), 0, 2), 0 * p[:, 0]], 1))
    wrecks.lay(m, 2, 1.6)
    m.mound(-44, 48, .45, 3.6)
    m.spill(50, (-14, 14, -44, 46), ("rust", "iron", "hullwhite"), 1.4)
    return m.done()
