"""The Andrea Doria at 73 m off Nantucket: on her starboard side, the upper works slid off, the hull broken.

Numbers: 213.8 m long, 27.5 m across, two screws, one funnel (en.wikipedia.org). State (Wikipedia, survey of 2016): she lies on her starboard side, the superstructure has gone to the
bottom beside her, decks have fallen in, a large part of the bow has broken away; the hole left by the Stockholm is under her. Where the plates have fallen is drawn.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, tangle, wob, wrecks

D = 16.8


def lines(name):
    m = Liner(name).lines(213.8, 27.5, D, sheer=(1.0, 3.6), stem=.055, counter=.03, fore=(1.05, .62), aft=(.80, .40), bilge=.18)
    m.hang, m.wear = .7, .9
    return m


BANDS = [(0, 8.6, "hullred"), (8.6, D - .02, "hullblack")]
ROWS = [(10.2, -92, 98, 2.3, .20, 11), (12.4, -94, 100, 2.2, .20, 9), (14.6, -95, 102, 2.2, .21, 12)]


def build():
    m = lines("andrea-doria")
    m.shell(BANDS, ROWS, .34, z1=72, torn=(0, 7), hang=1.2, aprons=.25, rail=.4, decks=.5)
    m.cutup(-74, -104, 5.6)
    m.drive(-90, 5.2, 3.7, 2.9, 3, [(-98.6, 8.4), (-98.4, 1.7), (-103, 1.6), (-104.4, 8.4)], .2)
    m.house_(-58, 50, 13.6, D, D + 2.7, win=(2., 1.0, 1.1), roof="rust")                                       # what is left of the houses
    m.house_(-46, 40, 12.6, D + 2.7, D + 5.3, win=(2., 1.1, 1.2), roof="rust")
    for z in (-68, -80):
        g = np.linspace(0, TAU, 41)                                                                          # swimming pools: basins in the after decks
        q = np.stack([3.4 * np.sign(np.cos(g)) * np.abs(np.cos(g)) ** .5, 0 * g, 2.6 * np.sign(np.sin(g)) * np.abs(np.sin(g)) ** .5], 1) + [0, m.y(z), z]
        m.sheet_("hullwhite", np.stack([q * [1.1, 1, 1] + [0, .02, 0], q + [0, .35, 0], q + [0, .33, 0], q - [0, 1.2, 0]], 1), True)
        m.sheet_("hullblue", np.stack([q + [0, .1, 0], q * [0, 1, 0] + [0, .1, z]], 1), True)
    m.falls(-50, 40, 13.4, D + 2.7, 11.)
    for s in (-1, 1):
        for z in (-90, 58, 66):
            m.bollards((s * (float(m.half(m.s_of(z), 1)) - .9), m.y(z), z))
    m.hold(60, 2.4, 2.4, .7)
    top = lambda p: sm(D - 1, D + 5, p[:, 1])
    m.bend(lambda p: p + np.stack([-5.5 * top(p) * (.8 + .5 * wob(p, 27, 4)), -1.8 * top(p) * np.clip(.8 + wob(p, 21, 6), 0, 2), 0 * p[:, 0]], 1))
    m.lie(77, 3.0, .50, 5)
    m.bend(lambda p: p + np.stack([0 * p[:, 0], sm(3, 10, p[:, 1]) * (1.1 * wob(p, 17, 4) + .35 * wob(p, 6, 7)) - 2.4 * sm(9, 16, p[:, 1]) * np.exp(-((p[:, 2] + 6) / 16) ** 2), 0 * p[:, 0]], 1))
    b = lines("bow")
    b.rng = m.rng
    b.shell(BANDS, ROWS, .26, z0=74, torn=(6, 0), hang=1.1, aprons=.2, rail=.55, decks=.45)
    b.bow_gear(92, 1.1)
    b.hold(82, 2.0, 2.0, .7)
    b.pose(kit.move(0, 0, -90))
    m.place(b, (-9, 0, 97), .30, 84, 3.4)
    f = m.part()                                                                                            # the one funnel, flattened: red over white with a green top
    f.stack(0, 0, 4.6, 11, 0, "hullwhite", "hullred", 1.45, worn=.8, cap=.3)
    f.bend(lambda p: p * [1, 1, .40])
    m.place(f, (-40, 0, 2), 1.1, 0, .8, 88)
    tangle(m, (-34, -15, -62, 56), .0, 220, (.9, 4.6))
    m.spill(230, (-42, 20, -100, 110), ("hullwhite", "hullblack", "rust", "iron"), 3.)
    return m.done()
