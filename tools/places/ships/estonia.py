"""The ferry Estonia at 85 m in the Baltic: far over on her starboard side, the bow open.

Numbers: 155.4 m long, 24.2 m across, draught 5.6 m, two screws (en.wikipedia.org). State (Wikipedia; the survey of 2021): she lies on her starboard side heeled some 120 to 130 degrees; the visor
of the bow is gone (it was raised), the ramp behind it stands ajar; a tear 22 m long and 4 m high in the starboard side has come into sight as the bed moved. The colours of the
bottom and the small damage are drawn. Diving to her is forbidden by law: this is a model.
"""
import math

import numpy as np

from liners import TAU, Liner, kit, sm, steps, wob, wrecks


def build():
    D = 13.6
    m = Liner("estonia").lines(155.4, 24.2, D, sheer=(.2, .8), stem=.045, counter=.02, fore=(.72, .40), aft=(.42, .07), bilge=.20)
    m.hang, m.wear = .22, .30
    tear = lambda p: np.where(p[..., 0] < 0, np.clip(1.3 - .75 * np.maximum(np.abs(p[..., 2] - 4 + (p[..., 1] - 8) * 1.2) / 10.5, np.abs(p[..., 1] - 8) / 2.) + .25 * wob(p, 3, 5), 0, 1), 0)
    m.shell([(0, 5.9, "hullblue"), (5.9, D - .02, "hullwhite")], [(7.4, -58, 40, 2.6, .20, 8)], .05, hang=.5, rail=.6, decks=.12, holes=tear, z1=71.0, deck="iron")
    m.cutup(-44, -76, 3.4)
    m.drive(-64, 5.0, 2.6, 2.0, 4, None, long=14)
    for s in (-1, 1):
        m.slab("hullblue", [(-68.6, 5.2), (-68.5, .9), (-71.2, .9), (-71.8, 5.2)], .5, s * 5.0, .1)
        for z in (52, 48):                                                                                    # tunnels of the bow thrusters
            f = m.lift(s)
            c, u, v, n = m.frame_at(f, z, 2.6, s > 0)
            t = np.linspace(0, TAU, 25)
            o = np.cos(t)[:, None] * u + np.sin(t)[:, None] * v
            m.sheet_("iron", np.stack([c + o * 1.12, c + o * 1.05 + n * .06, c + o + n * .05, c + o * .98 - n * .3], 1), True)
            m.sheet_("hole", np.stack([c + o + n * .03, c + 0 * o + n * .03], 1), True)
        e = m.lift(s)(steps(-24, 26, 1.2), np.full(43, 2.0)) if False else m.lift(s)(np.linspace(-24, 26, 42), np.full(42, 2.0))
        m.sheet_("hullblue", np.stack([e, e + [s * .5, -.45, 0], e + [s * .54, -.42, 0], e + [s * .06, .05, 0]], 1)[::-s], True)
        z = steps(-70, 66, 1.4)                                                                                # the rubbing strake
        p = m.lift(s, .02)(z, np.full(len(z), 8.9))
        m.sheet_("hullblue", np.stack([p - [0, .16, 0], p + [s * .22, -.1, 0], p + [s * .22, .1, 0], p + [0, .16, 0]], 1)[::-s], True)
    # the open bow: a collar where the visor sat, the dark car deck, the ramp ajar
    x, y = np.linspace(-1, 1, 21), np.linspace(5.4, D + 1.0, 9)
    w = np.maximum(m.half(m.s_of(np.full(9, 71.)), np.clip(y / D, 0, 1)), 3.4)
    face = np.stack([x[:, None] * w[None], np.repeat(y[None], 21, 0), np.full((21, 9), 71.0) + .9 * (1 - x[:, None] ** 2)], -1)
    m.sheet_("hullwhite", face[::-1], True, worn=lambda p: np.where((np.abs(p[:, 0]) < 2.9) & (p[:, 1] > 6.4) & (p[:, 1] < 12.6), 1., .05))
    frame = np.array([(-3., 6.3, 71.95), (3., 6.3, 71.95), (3., 12.7, 71.95), (-3., 12.7, 71.95), (-3., 6.3, 71.95)])
    m.line("iron", frame, .22, 8)
    m.sheet_("hole", np.array([[(a, b, 69.6) for b in (6.2, 9.5, 12.8)] for a in (-3.2, 0, 3.2)]), True)
    r = np.stack(np.meshgrid(np.linspace(-2.7, 2.7, 9), np.linspace(0, 1, 11), indexing="ij"), -1)
    m.sheet_("hullblue", np.stack([r[..., 0], 6.4 + 6.0 * r[..., 1], 72.2 + 1.5 * r[..., 1]], -1), True, worn=m.eaten(4, .3, 4))
    for q in np.linspace(-2.5, 2.5, 6):
        m.bar("hullblue", (q, 6.4, 72.05), (q, 12.4, 73.5), .11, 5)
    for s in (-1, 1):                                                                                           # hinges and the arms of the visor, torn
        m.box_("iron", (s * 2.0, D + 1.2, 69.5), (.18, .5, .9))
        m.line("iron", [(s * 4.0, 9, 71.4), (s * 4.1, 9.3, 72.4), (s * 3.7, 9.8, 73.0)], .13, 8)
    # five decks of cabins above
    win = [(1.9, .75, .65), (1.75, .7, .7), (1.75, .7, .7), (2.0, 1.2, .9), (2.6, 1.4, 1.0)]
    for k in range(5):
        z0, z1 = -73 + 2.0 * k, 62 - 3.6 * k - (6 if k > 2 else 0)
        m.house_(z0, z1, 12.05 - .12 * k, D + 2.6 * k, D + 2.6 * (k + 1), win=win[k], roof="iron" if k < 4 else "rust", curve=1.6, rail=.5 if k > 2 else 0)
    y = D + 13.0
    m.house_(30, 41, 12.6, y, y + 2.7, win=(1.35, 1.1, .95), roof="iron", curve=1.)                                      # the bridge
    m.house_(-46, -28, 5.4, y, y + 3.0, win=(3., .8, .8), roof="iron")
    f = m.part(); f.wear = .3
    f.stack(-37, y + 3.0, 3.6, 7.6, .16, "hullblue", "hullwhite", 1.75, worn=.4, cap=.12)
    for k, (P, N) in f.parts.items():
        m.tris(k, f.flat(P), f.flat(N))
    m.boom(35, y + 2.7, 9, .22, None, 0, "hullwhite")
    m.falls(-44, 22, 12.0, y - 2.6, 13., .25, 1.4)
    for x in (-3.4, 3.4):
        for z in (-12, 4, 18):
            m.cowl((x, y, z), .7, 1.6)
    m.bow_gear(60, .8)
    m.bend(lambda p: p + np.stack([-.5 * sm(D + 2, y, p[:, 1]) * (1 + wob(p, 27, 4)) * .8, .12 * wob(p, 19, 5) * sm(D, y, p[:, 1]), 0 * p[:, 0]], 1))
    m.lie(124, 5.2)
    m.spill(70, (-30, 24, -74, 82), ("hullwhite", "iron", "rust"), 1.7)
    return m.done()
