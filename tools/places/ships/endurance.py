"""The Endurance, Shackleton's ship, at 3 008 m in the Weddell Sea: upright, clear of the bed, the timber whole.

Numbers: 43.9 m long, 7.6 m across, three masts, one funnel (en.wikipedia.org). State (Endurance22, 2022: Wikipedia and the reports on it): masts down and lying across the deck in a tangle of rigging, the hull whole
but for damage at the bow where she met the bed, her name on the round stern with the five-pointed star under it, the wheel standing abaft the after house, the taffrail on
its iron stanchions, the chain hanging from the bow, planks still painted; no worms live in those waters, sponges and anemones sit on every edge. Compared by eye with the
three stills of the wreck given out by the Falklands Maritime Heritage Trust; nothing of them is in the model. The way of each rope is drawn.
"""
import math

import numpy as np

from wooden import TAU, Wood, kit, sm, steps, wob, wrecks

STROKES = {"E": [((1, 1), (0, 1), (0, 0), (1, 0)), ((0, .5), (.8, .5))], "N": [((0, 0), (0, 1), (1, 0), (1, 1))], "D": [((0, 0), (0, 1), (.6, 1), (1, .7), (1, .3), (.6, 0), (0, 0))],
           "U": [((0, 1), (0, .25), (.3, 0), (.7, 0), (1, .25), (1, 1))], "R": [((0, 0), (0, 1), (.7, 1), (1, .8), (.7, .5), (0, .5)), ((.5, .5), (1, 0))],
           "A": [((0, 0), (.5, 1), (1, 0)), ((.2, .4), (.8, .4))], "C": [((1, .8), (.7, 1), (.3, 1), (0, .7), (0, .3), (.3, 0), (.7, 0), (1, .2))]}


def build():
    D = 5.6
    m = Wood("endurance").lines(43.9, 7.6, D, sheer=(1.6, 1.8), stem=.065, counter=.07, fore=(.66, .36), aft=(.74, .30), bilge=.42)
    hurt = lambda p: np.where(p[:, 0] < 0, np.clip(1.25 - .8 * np.hypot((p[:, 2] - 15.4) / 1.8, (p[:, 1] - 1.9) / 1.1) + .3 * wob(p, 1.2, 5), 0, 1), 0)
    AFT = -19.4
    away = lambda p: np.where((p[:, 2] < AFT - .25) & (p[:, 1] > .30 * m.top(m.s_of(AFT))), 1., 0.)
    m.planked(.23, 6.5, .5, gone=lambda p: np.maximum(hurt(p), away(p)), colours=("timberdark",) * 11 + ("timbergrey",) + ("timberpale",) * 7 + ("timber",))
    y = lambda z: float(m.top(m.s_of(z)))
    m.bulwark(m.s_of(AFT), .985, 1.05, gone=.24)
    m.floor(AFT, 20.2, holes=((4.8, 7.2, 1.0), (-1.0, -.2, .0)))
    v = np.linspace(0, 1, 13)
    stem = np.stack([0 * v, float(m.top(1.)) * v, m.z(1., v)], 1)
    m.sheet_("timber", np.stack([stem + [x, 0, q] for x, q in ((-.16, -.35), (-.13, .22), (.13, .22), (.16, -.35))], 1), True)
    m.sheet_("iron", np.stack([stem[:9] + [x, 0, q] for x, q in ((-.17, -.2), (-.14, .235), (.14, .235), (.17, -.2))], 1), True)                 # ice plate on the stem
    k = steps(-18, 18.4, .8)
    m.sheet_("timber", np.stack([np.stack([0 * k + x, 0 * k + h, k], 1) for x, h in ((-.18, .12), (-.17, -.34), (.17, -.34), (.18, .12))], 1), True)
    m.slab("timber", [(-20.0, 4.2), (-19.8, -.2), (-21.0, -.2), (-21.5, 1.6), (-21.0, 4.2)], .20)
    m.bar("iron", (0, 1.5, -17.6), (0, 1.5, -18.9), .16, 12)
    m.screw3((0, 1.5, -19.1), 1.15, 2, .9)
    # the name on the stern, letters on an arch, the star of the Polaris under it
    face, taff = m.round_stern(AFT, 2.75, post=.4)
    pitch = .165                                                                                                   # radians between letters, about 45 cm
    for i, c in enumerate("ENDURANCE"):
        for st in STROKES[c]:
            q = np.array([((4 - i) * pitch - pitch * .32 * (2 * p - 1), -.72 + .30 * h) for p, h in st])
            for (a0, h0), (a1, h1) in zip(q, q[1:]):
                u = np.linspace(0, 1, 3)
                A, H = a0 + (a1 - a0) * u, h0 + (h1 - h0) * u
                d = np.array([(a1 - a0) * 2.7, h1 - h0]); d /= np.linalg.norm(d)
                w = np.array([-d[1] / 2.7, d[0]]) * .020
                A, H = A + d[0] / 2.7 * .02 * (2 * u - 1), H + d[1] * .02 * (2 * u - 1)
                m.sheet_("brass", np.stack([face(A - w[0], H - w[1], .0), face(A - w[0], H - w[1], .022), face(A + w[0], H + w[1], .022), face(A + w[0], H + w[1], .0)], 1), True)
    q = [(math.sin(TAU * i / 10) * (.50 if i % 2 == 0 else .17), math.cos(TAU * i / 10) * (.50 if i % 2 == 0 else .17)) for i in range(11)]
    star = np.stack([face(p[0] / 2.7 * 1.25, -1.22 + p[1] * .85, .015) for p in q])
    m.sheet_("brass", np.stack([star, np.repeat(face(0., -1.22, .085)[None], 11, 0)], 1), True)
    # houses, hatches, the wheel
    m.cabin(0, y(-12.6), -12.6, 1.75, 3.5, 1.95, 4, round_=True)
    m.cabin(0, y(-3.2), -3.2, 1.35, 1.6, 1.9, 2)
    m.cabin(0, y(12.4), 12.4, 1.5, 1.5, 1.75, 2)
    m.grating(0, y(6), 6, 1.0, 1.2)
    m.grating(0, y(16.6), 16.6, .55, .55, .25)
    for z, h in ((-16.9, .5), (1.6, .45)):
        with m.at(kit.move(0, 0, z)):
            m.box_("timber", (0, y(z) + h / 2, 0), (.8, h / 2, .9))
            for s in (-1, 1):
                m.sheet_("timber", np.array([[(s * .84, y(z) + h, d), (0, y(z) + h + .45, d)] for d in (-.94, .94)]), True)
                for d in np.linspace(-.68, .68, 4):
                    c = np.array([s * .42, y(z) + h + .245, d])
                    m.sheet_("hole", np.array([[c + [s * .24, -.13, e], c - [s * .24, -.13, -e]] for e in (-.13, .13)]) + [0, .012, 0], True)
    w = np.array([0, y(-18.9) + 1.35, -19.35])
    m.wheel(w, .74, m="timberpale")
    m.heap((-1.1, y(-19) + .1, -19.9), (1.0, .4, 1.1), 15)
    m.heap((1.2, y(-19) + .1, -20.2), (1.0, .3, 1.0), 15)
    m.bar("iron", w - [0, 0, .1], w + [0, 0, .9], .05, 8)
    m.box_("timber", w - [0, .85, -.45], (.26, .50, .30))
    m.post("timber", (0, y(-17.9), -17.95), [(.20, 0), (.20, .9), (.24, .92), (.24, 1.1), (.12, 1.25), (0, 1.27)], 16)                         # the binnacle
    m.post("timber", (0, y(17.8), 17.7), [(.42, 0), (.40, .1), (.26, .2), (.24, .7), (.36, .8), (.36, 1.0), (0, 1.02)], 18)
    m.bar("timber", (-1.3, y(14.6) + .5, 14.7), (1.3, y(14.6) + .5, 14.7), .22, 14)                                                        # windlass
    for s in (-1, 1):
        m.box_("timber", (s * 1.35, y(14.6) + .45, 14.7), (.09, .5, .18))
        m.anchor((s * 3.0, y(15.5) + 1.0, 14.6), s * .15, 2.2, 1.45)
        for z in (9, 3, -6, -14.5):                                                                                                    # davits and pin rails
            e = m.at_(m.s_of(z), 1., s)
            t = np.linspace(0, 1.9, 9)
            if m.rng.random() < .8:
                m.line("iron", np.concatenate([[e + [-s * .3, 0, 0]], e + np.stack([-s * .3 + s * .75 * (1 - np.cos(t)), 1.6 + .75 * np.sin(t), 0 * t], 1)]), .045, 7)
    # the masts: stumps, the rest over the side
    for z, end, r in ((12.9 - 3.6, (3.6, 1.4, -7.5), .27), (-.6, (-3.9, 1.3, -15.5), .27), (-8.3, (3.0, 1.9, -21.0), .22)):
        h = 1.7
        m.spar((0, y(z) - .2, z), (.06, y(z) + h, z - .05), r, r * .97, bands=(.5,))
        for j in range(7):                                                                                                              # splinters of the break
            q = TAU * j / 7
            c = np.array([.06 + r * .7 * math.cos(q), y(z) + h, z + r * .7 * math.sin(q)])
            m.bar("timber", c - [0, .3, 0], c + [m.rng.normal(0, .05), m.rng.uniform(.1, .55), m.rng.normal(0, .05)], (.06, .01), 5)
        way = m.spar((.35 * np.sign(end[0]), y(z) + 1.35, z - .5), (end[0], y(end[2]) + end[1] - .4, end[2]), r * .96, .13, bands=(.3, .62, .9))
        for j, (f, half) in enumerate(((.45, 3.6), (.72, 2.9))[:2 if z > 0 else 1]):
            c = way[int(f * 13)] + [0, .15, 0]
            d = np.array([math.cos(.5 + j), .06, math.sin(.5 + j)]) * half
            m.spar(c - d, c + d, .09, .06)
            m.rope([c - d, c + [0, -.6, .8], c + d], .02, .3)
        m.heap(way[7] - [0, .5, 0], (1.5, .5, 1.9), 13)
        for j in range(9):
            s = np.sign(end[0]) * (1 if j % 3 else -1)
            e = m.at_(m.s_of(z + m.rng.uniform(-2.5, 2)), 1., s) + [s * .12, 1.05, 0]
            m.rope([way[2 + j % 6], e, e + [s * .12, -m.rng.uniform(.8, 4.2), m.rng.normal(0, .3)]], .022, .3, 20)
    m.spar((0, y(18) + .75, 18.6), (.08, y(20) + 1.25, 21.7), .27, .24, bands=(.2, .8))                                                     # the bowsprit has gone but for its heel
    m.spar((2.6, y(12) + 1.2, 9.5), (-1.9, y(17) + 1.3, 17.4), .19, .11, "timbergrey", bands=(.3, .7))
    m.heap((0, y(18.6) + .7, 18.8), (1.1, .5, 1.3), 12)
    f = np.linspace(0, TAU, 29)                                                                                                        # the funnel leans on the deck
    with m.at(kit.move(.9, y(-6.4) + .45, -7.2) @ kit.turn(.35, "Y") @ kit.turn(1.25, "X")):
        c = np.stack([.52 * np.cos(f), 0 * f, .52 * np.sin(f)], 1)
        m.sheet_("iron", np.stack([c * q + [0, h, 0] for q, h in ((1, 0), (1, .9), (1, 1.8), (1, 2.7), (1.06, 2.72), (1.06, 2.8), (.98, 2.8), (.97, 1.5))], 1)[::-1], True)
        m.sheet_("hole", np.stack([c * .96 + [0, 2.3, 0], 0 * c + [0, 2.3, 0]], 1), True)
    for s in (-1, 1):                                                                                                                    # portholes of the cabins aft, channels with deadeyes
        g = m.lift(s, .03)
        for z in (-17.2, -15.6, -13.8, -12., -10., 10.4, 13.):
            m.eye(g, z, D * .80, .14, s > 0, "bronze")
        for z in (9, -.8, -8.4):
            e = m.at_(m.s_of(np.linspace(z - 1.6, z + .6, 5)), .97, s)
            m.box_("timber", e.mean(0) + [s * .14, 0, 0], (.18, .05, 1.25))
            for p in e:
                m.bar("iron", p + [s * .30, .02, 0], p + [s * .05, -.9, 0], .022, 5)
                m.post("timber", p + [s * .30, .05, 0], [(.0, 0), (.09, .03), (.10, .09), (.08, .16), (0, .18)], 10)
    # the chain hangs over the bow from its hawse to a clump of rust, nets and ropes over the broken rail
    for s, z, h in ((1, 17.6, .62), (-1, 17.2, .55)):
        a, b = m.at_(m.s_of(z - 2.2), 1., s) + [s * .16, 1.0, 0], m.at_(m.s_of(z + 1.3), h, s) + [s * .12, 0, 0]
        c = m.at_(m.s_of(z - .8), .84, s) + [s * .16, 0, 0]
        m.chain([a - [s * .5, .1, 1.2], a, c, b])
        m.chain([a + [0, .05, .25], c + [s * .05, .35, .2], c + [s * .05, -.9, .1]])
        t = np.linspace(0, TAU, 17)
        o = np.stack([0 * t, .23 * np.cos(t), .23 * np.sin(t)], 1)
        m.sheet_("iron", np.stack([b - [s * .1, 0, 0] + o * 1.25, b + o * 1.2, b + o * .85, b - [s * .15, 0, 0] + o * .8], 1), True)
        m.tufts(b + o[4:13] + [s * .05, 0, 0], 14, .75, .05, (6, 14), .1)
        m.heap(a - [s * .3, .1, .2], (.5, .5, 1.4), 9)
    R = m.rng
    m.life(taff[R.integers(0, 41, 16)] + [0, .09, 0])
    m.life(face(R.uniform(-1.45, 1.45, 34), R.uniform(-1.6, .5, 34), .02), None, .9)
    for s in (-1, 1):
        z = R.uniform(-18, 19.5, 46)
        m.life(m.at_(m.s_of(z), 1., s) + np.stack([0 * z + s * .02, 0 * z + 1.12, 0 * z], 1))
        z = R.uniform(-18, 19, 30)
        m.life(m.at_(m.s_of(z), R.uniform(.45, .98, 30), s) + [s * .03, 0, 0], [s, .15, 0])
    z = R.uniform(-18, 18, 50)
    m.life(np.stack([R.uniform(-2.4, 2.4, 50), m.top(m.s_of(z)) + .08, z], 1))
    m.bend(lambda p: p + np.stack([.05 * wob(p, 9, 3), .05 * wob(p, 8, 5), 0 * p[:, 0]], 1))
    wrecks.lay(m, 5, .75)
    m.spill(36, (-9, 9, -22, 24), ("timber",), 1.2)
    m.heap((-6.2, .1, 4), (1.6, .25, 2.2), 8)
    m.anchor((6.4, .3, 17), 1.0, 2.6, 1.5)
    return m.done()
