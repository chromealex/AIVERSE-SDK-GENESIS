"""HMS Terror at 24 m in Terror Bay: a bomb vessel fitted out for the ice, upright, the decks whole.

Numbers: 31.6 m long, 8.2 m across (en.wikipedia.org). State (Wikipedia; Parks Canada, 2016 to 2019): in fine order, hatches shut, the three masts broken but standing, the bowsprit in place, the long pipe of the
engine above the deck, the wheel at the stern, the windows of the great cabin nearly whole, iron plates on the bow. Growth and the way of the small things are drawn.
"""
import math

import numpy as np

from wooden import TAU, Wood, kit, sm, steps, wob, wrecks


def build():
    D = 6.4
    m = Wood("terror").lines(31.6, 8.2, D, sheer=(1.2, 1.1), stem=.045, counter=.055, fore=(.44, .22), aft=(.62, .22), bilge=.40)
    m.planked(.25, 6., .45, colours=("timber", "timber", "timber", "hullblack", "hullblack"))
    y = lambda z: float(m.top(m.s_of(z)))
    m.bulwark(-.985, .985, 1.15, .6)
    m.floor(-14.8, 14.6, holes=())
    for s in (-1, 1):                                                                                                                 # iron on the bows, plate by plate
        for i in range(6):
            for j in range(5):
                a, b = np.linspace(.70 + .05 * i, .748 + .05 * i, 4), np.linspace(.14 + .13 * j, .265 + .13 * j, 4)
                g = m.at_(np.minimum(a, .995)[:, None], b[None], s) + [s * (.045 + .012 * ((i + j) % 2)), 0, .03]
                m.sheet_("iron", g if s < 0 else g[::-1], True, worn=m.eaten(3 * i + j, .25, 2))
        for v, r in ((.80, .10), (.92, .08)):                                                                                              # wales
            m.line("hullblack", m.at_(np.linspace(-.97, .97, 50), v, s) + [s * .05, 0, 0], r, 7)
    v = np.linspace(0, 1, 12)
    stem = np.stack([0 * v, float(m.top(1.)) * v, m.z(1., v)], 1)
    m.sheet_("iron", np.stack([stem + [x, 0, q] for x, q in ((-.2, -.35), (-.15, .22), (.15, .22), (.2, -.35))], 1), True)
    k = steps(-13, 13.4, .8)
    m.sheet_("timber", np.stack([np.stack([0 * k + x, 0 * k + h, k], 1) for x, h in ((-.2, .12), (-.19, -.4), (.19, -.4), (.2, .12))], 1), True)
    m.slab("timber", [(-14.6, 4.4), (-14.4, -.2), (-15.7, -.2), (-16.0, 4.4)], .26)
    # the stern: the windows of the great cabin
    board = m.transom(up=1.1)
    wide = float(m.half(-.99, .85)) * .92
    for i in range(7):
        x = (i - 3) / 3.4 * wide
        c = board(np.float64(x), np.float64(y(-15) - .85))
        m.box_("hole", c, (wide * .105, .42, .035))
        for q in (-wide * .035, wide * .035):
            m.box_("timber", c + [q, 0, -.04], (.014, .42, .02))
        for q in (-.2, 0, .2):
            m.box_("timber", c + [0, q, -.04], (wide * .105, .014, .02))
        for d in (-1, 1):
            m.box_("timber", c + [d * wide * .12, 0, -.05], (.035, .50, .04))
            m.box_("timber", c + [0, d * .47, -.05], (wide * .13, .035, .04))
    # on deck: shut hatches, skylights, the ladderway, the pipe of the engine, the capstan, the winch, the wheel
    for z, w, l in ((8.4, .85, .95), (3.6, .8, .7), (-1.8, .9, 1.1)):
        m.box_("timber", (0, y(z) + .17, z), (w + .06, .17, l + .06))
        for q in np.arange(-w, w - .01, .2):
            m.box_("planks", (q + .1, y(z) + .37 + m.rng.normal(0, .004), z), (.096, .03, l + .08))
        for q in (-l * .6, l * .6):
            m.box_("iron", (0, y(z) + .41, z + q), (w + .05, .012, .05))
    for z, h in ((-6.9, .45), (-10.6, .5)):
        m.box_("timber", (0, y(z) + h / 2, z), (.85, h / 2, 1.0))
        for s in (-1, 1):
            m.sheet_("timber", np.array([[(s * .9, y(z) + h, z + d), (0, y(z) + h + .5, z + d)] for d in (-1.05, 1.05)]), True)
            for d in np.linspace(-.76, .76, 4):
                c = np.array([s * .45, y(z) + h + .262, z + d])
                m.sheet_("hole", np.array([[c + [s * .26, -.145, e], c - [s * .26, -.145, -e]] for e in (-.14, .14)]) + [0, .012, 0], True)
    m.post("iron", (.9, y(-4.4), -4.4), [(.24, 0), (.22, .2), (.17, .25), (.17, 2.3), (.21, 2.32), (.21, 2.45), (.15, 2.45), (.15, 2.2)], 18)
    m.post("timber", (0, y(5.9), 5.9), [(.62, 0), (.60, .1), (.34, .18), (.30, .75), (.52, .85), (.52, 1.1), (0, 1.13)], 22)
    m.bar("timber", (-1.5, y(11.4) + .6, 11.4), (1.5, y(11.4) + .6, 11.4), .26, 16)
    for s in (-1, 1):
        m.box_("timber", (s * 1.55, y(11.4) + .5, 11.4), (.11, .55, .22))
        m.anchor((s * 3.55, y(11) + 1.1, 9.8), s * .1, 2.6, 1.45)
        for z in (-3.5, -8.5):
            e = m.at_(m.s_of(z), 1., s)
            t = np.linspace(0, 1.7, 9)
            m.line("iron", np.concatenate([[e + [-s * .3, 0, 0]], e + np.stack([-s * .3 + s * .9 * (1 - np.cos(t)), 1.8 + .8 * np.sin(t), 0 * t], 1)]), .055, 7)
    w = np.array([0, y(-12.6) + 1.1, -12.6])
    m.wheel(w, .60, 10)
    m.bar("timber", w + [0, 0, .1], w - [0, 0, .9], .13, 12)
    m.wheel(w - [0, 0, .85], .60, 10)
    for q in (.14, -.72):
        m.box_("timber", w - [0, .55, -q + .06], (.09, .55, .05))
    # masts: broken above the deck, the longest a few metres
    for z, h, r, end in ((9.9 - 3.2, 2.6, .30, (6.4, .5, -3)), (.7, 3.8, .32, (-7.0, .5, -6)), (-8.9, 2.0, .24, (5.8, .6, -13))):
        m.spar((0, y(z) - .2, z), (.12, y(z) + h, z - .15), r, r * .92, bands=(.35, .7))
        for j in range(8):
            q = TAU * j / 8
            c = np.array([.12 + r * .7 * math.cos(q), y(z) + h, z - .15 + r * .7 * math.sin(q)])
            m.bar("timber", c - [0, .3, 0], c + [m.rng.normal(0, .06), m.rng.uniform(.1, .7), m.rng.normal(0, .06)], (.07, .01), 5)
        for s in (-1, 1):                                                                                                                  # channels, deadeyes, the shrouds hanging down the side
            e = m.at_(m.s_of(np.linspace(z - 1.9, z + .5, 6)), .97, s)
            m.box_("timber", e.mean(0) + [s * .2, .02, 0], (.24, .05, 1.35))
            for p in e:
                m.bar("iron", p + [s * .38, .02, 0], p + [s * .05, -1.0, 0], .024, 5)
                m.post("timber", p + [s * .38, .06, 0], [(0, 0), (.10, .03), (.11, .10), (.09, .18), (0, .20)], 10)
                if m.rng.random() < .75:
                    m.rope([p + [s * .38, .2, 0], p + [s * .1, 1.0, 0], p + [-s * m.rng.uniform(.6, 2.), .1, m.rng.normal(0, .8)]], .022, .1)
        m.heap((0, y(z) + .15, z - 1), (1.2, .3, 1.3), 9)
    m.spar((0, y(13) + .55, 12.2), (.05, y(13) + 3.6, 21.6), .30, .16, bands=(.2, .5, .85))
    for s in (-1, 1):
        m.rope([(.05, y(13) + 3.2, 20.4), m.at_(.90, .75, s) + [s * .08, 0, 0]], .03, .2)
    m.post("bronze", (0, y(9.6) + .55, 9.95), [(.19, 0), (.17, .04), (.12, .2), (.10, .27), (0, .30)], 18)                                              # the bell
    m.bend(lambda p: p + np.stack([.04 * wob(p, 9, 3), .04 * wob(p, 8, 5), 0 * p[:, 0]], 1))
    wrecks.lay(m, 4, 1.2)
    for a, b, r in (((6.2, .15, 7.5), (7.6, .25, -5.0), .24), ((-6.6, .2, 3.0), (-8.4, .2, -7.5), .22), ((-5.6, .15, 10.5), (-9.4, .2, 5.6), .12)):                 # the upper masts lie beside her
        m.spar(a, b, r, r * .6, bands=(.1, .5, .9))
    m.heap((7, .08, 1), (1.3, .2, 2.4), 8)
    m.spill(16, (-8, 8, -15, 16), ("timber",), .9)
    return m.done()
