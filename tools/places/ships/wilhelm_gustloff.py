"""The Wilhelm Gustloff at 44 m in the Baltic, in three parts: bow and stern keep their shape, the middle has fallen flat.

Numbers: 208.5 m long, 23.6 m across, two screws (en.wikipedia.org). State (Wikipedia, dives): the bow lies on its port side, the stern stands almost upright, the middle was
blown up and has collapsed into a field of plates. How the plates lie is drawn. She is a war grave.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, tangle, wob, wrecks

D = 15.6
BANDS = [(0, 7.0, "hullred"), (7.0, D - .02, "hullgrey")]
ROWS = [(8.8, -88, 94, 2.4, .20, 10), (11.2, -92, 98, 2.4, .20, 9), (13.6, -96, 99, 2.3, .20, 12)]


def build():
    m = Liner("wilhelm-gustloff").lines(208.5, 23.6, D, sheer=(1.4, 2.6), stem=.035, counter=.035, fore=(.95, .55), aft=(.80, .40), bilge=.20)
    m.hang, m.wear = .8, 1.0
    p = m.part()                                                                                               # the stern
    p.shell(BANDS, ROWS, .34, z1=-40, torn=(0, 9), hang=1.3, aprons=.3, rail=.45, decks=.5)
    p.cutup(-74, -101, 5.2)
    p.drive(-90, 4.8, 3.4, 2.5, 4, [(-97.4, 8.0), (-97.2, 1.6), (-101, 1.5), (-102, 8.0)], .1)
    p.house_(-88, -52, 10.6, D, D + 2.6, win=(2., .8, 1.), roof="planks", rail=.4)
    p.house_(-84, -54, 8.6, D + 2.6, D + 5.1, win=(2., .8, 1.), roof="rust", rail=.3)
    p.hold(-95, 1.8, 1.8, .8)
    p.falls(-84, -56, 10.4, D + 2.6, 11.)
    p.pose(kit.move(0, 0, 72))
    m.place(p, (0, 0, -74), 0, 8, 2.6)
    p = m.part()                                                                                               # the bow
    p.shell(BANDS, ROWS, .30, z0=40, torn=(8, 0), hang=1.2, aprons=.3, rail=.45, decks=.5)
    p.house_(50, 60, 8.6, D, D + 2.6, win=(2., .8, 1.), roof="rust")
    p.hold(68, 2.2, 2.4, .9); p.hold(79, 1.9, 2.1, .9)
    for s in (-1, 1):
        p.winch(s * 2.6, 73.5)
    p.bow_gear(89, 1.1)
    p.boom(74, p.y(74), 22, .36, (9, D + 1.5, 52))
    p.pose(kit.move(0, 0, -72))
    m.place(p, (7, 0, 76), .16, -62, 3.0)
    q = m.part()                                                                                               # the middle: sides fallen outwards, decks upon each other
    q.plates(-38, 38, BANDS, worn=q.eaten(9, .62, 7), torn=(9, 9), dark=False)
    for y, w in ((3.4, .9), (6.4, .7), (9.4, .75), (12.4, .8), (15.2, .72)):
        z, x = steps(-34, 34, 1.4), np.linspace(-1, 1, 19)
        g = np.stack(np.broadcast_arrays(x[None] * 11.0, y + 0. * x[None], z[:, None]), -1)
        g[..., 1] += .7 * wob(g, 11, y)
        q.sheet_("rust", g[:, ::-1], True, worn=q.torn(-36, 36, 8, 8, q.eaten(int(y * 3), w, 7)))
        for b in np.arange(-31, 32, 3.1):
            k = np.linspace(-10.6, 10.6, 13)
            e = np.stack([k, 0 * k + y - .1, 0 * k + b], 1)
            e[:, 1] += .7 * wob(e, 11, y)
            q.sheet_("rust", np.stack([e, e - [0, .42, 0]], 1), True, worn=q.eaten(int(b) + 80, .5, 5))
    q.house_(-28, 28, 10.4, D + .2, D + 2.8, win=(2.1, .8, 1.), roof="rust")

    def flat(p):
        y = p[:, 1]
        low = .10 + .13 * np.clip(.5 + wob(p * [1, 0, 1], 17, 3), 0, 1.6)
        open_ = np.sign(p[:, 0]) * sm(2, 15, y) * sm(9, 11.5, np.abs(p[:, 0])) * (4.6 + 2.2 * wob(p * [0, 0, 1], 15, 5))
        return np.stack([p[:, 0] * 1.08 + open_ + .5 * wob(p, 9, 7), y * low + .3 * wob(p, 6, 2) * sm(0, 5, y), p[:, 2] + .4 * wob(p, 8, 9)], 1)
    q.bend(flat)
    q.settle()
    m.place(q, (0, 0, 1), 0, 0, .9)
    for x, z, w in ((5, 14, .3), (-4, 3, -.2), (3, -12, .1), (-5, -20, .25)):                                         # engines and boilers stand out of the heap
        b = m.part(); b.hang = .5
        t = np.linspace(0, TAU, 33)
        c = np.stack([2.3 * np.cos(t), 2.3 + 2.3 * np.sin(t), 0 * t], 1)
        b.sheet_("rust", np.stack([c * [0, 0, 1] + [0, 2.3, -2.7], c * [.97, 1, 1] - [0, 0, 2.7], c - [0, 0, 2.6], c + [0, 0, 0], c + [0, 0, 2.6], c * [.97, 1, 1] + [0, 0, 2.7], c * [0, 0, 1] + [0, 2.3, 2.7]], 1)[::-1], True)
        for x_, y_ in ((-1.1, 1.5), (0, 1.1), (1.1, 1.5)):
            o = np.stack([x_ + .5 * np.cos(t), y_ + .5 * np.sin(t), 0 * t + 2.71], 1)
            b.sheet_("iron", np.stack([o * [1, 1, 1] + [0, 0, -.02], o + [0, 0, .08], (o - [x_, y_, 0]) * [.86, .86, 1] + [x_, y_, .08], (o - [x_, y_, 0]) * [.86, .86, 1] + [x_, y_, 0]], 1), True)
            b.sheet_("hole", np.stack([o + [0, 0, .02], o * [0, 0, 1] + [x_, y_, .02]], 1), True)
        m.place(b, (x, .3, z), w + math.pi / 2, 0, .5)
    tangle(m, (-15, 15, -36, 38), .3, 260, (.9, 4.4))
    m.spill(200, (-24, 24, -44, 48), ("rust", "iron", "hullgrey"), 3.)
    return m.done()
