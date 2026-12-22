"""The nuclear submarine Komsomolets (K-278, project 685) at 1 680 m in the Norwegian Sea: whole and upright, the forward part torn open.

Numbers: 117.5 m long, 10.7 m across, one screw (en.wikipedia.org). State (framsenteret.no, 2019 expedition with the Aegir 6000; physicsworld.com): holes and
cracks in the outer and the inner hull forward, the six torpedo tubes and some holes covered with plates in 1994 and 1995, still in place in 2019; a
ventilation pipe open to the sea beside the reactor. Both hulls are titanium, so there is no rust on them. The shape of the tears is drawn.
"""
import math

import numpy as np

from boats import TAU, Boat, kit, limber, steps, wob, wrecks

kit.MATERIALS["titanium"] = (wrecks.METAL, (.085, .09, .10))        # under black rubber


def build():
    m = Boat("komsomolets", 117.5, 5.35, (17, 2.2), (46, 1.75, .93), .2)
    m.hang = .1
    burst = lambda p: np.clip(1.30 - np.hypot((p[..., 2] - 47) / 6.0, (p[..., 1] - 9.0) / 3.0) + .55 * wob(p, 3.6, 3) + .3 * wob(p, 1.4, 5), 0, 1)
    crack = lambda p: np.where(p[..., 0] > 0, np.clip(1.15 - np.abs(p[..., 2] - 39.5 - 1.5 * wob(p, 5, 7)) / .8 - .10 * np.abs(p[..., 1] - 7.4), 0, 1), 0)
    tiles = lambda p: .06 + .3 * np.clip(wob(p, 6, 2) - .75, 0, 1)
    m.hull(m.a, m.b, worn=lambda p: np.maximum(np.maximum(burst(p), crack(p)), tiles(p)), welds=5.2)
    f = m.ring(.80)
    m.skin("aluminium", f, steps(30, 55, 1.2), np.linspace(-math.pi * m.R, math.pi * m.R, 33), True, worn=lambda p: np.clip(1.2 * burst(p) - .35, 0, 1), both=False)
    t = np.linspace(-1.5, 1.5, 25) * m.R
    for z in np.arange(38, 54, .8):                                                                     # frames in the tear
        m.sheet_("aluminium", np.stack([m.ring(.985)(z, t), m.ring(.88)(z, t)], 1), True)
    R = m.rng
    for _ in range(34):
        a, q = R.normal(0, .6), R.uniform(3.2, 4.8)
        p = np.array([q * math.sin(a), m.R + q * math.cos(a), R.uniform(42, 52)])
        m.line("iron", p + np.cumsum(R.normal(0, .35, (6, 3)), 0), R.choice([.02, .04, .08]), 5)
    for z, a, w, h in ((50.5, 4.6, 1.7, 1.2), (47.5, -6.0, 1.5, 1.6), (43, 6.4, 1.2, 1.2)):                      # plates laid over the holes
        m.panel(z, a, w, h, "aluminium", .07)
    for x in (-1.5, 0, 1.5):                                                                                # caps on the tubes
        for y in (5.1, 6.6):
            r = math.hypot(x, y - m.R)
            z = m.b - 17 + 17 * (1 - (r / m.R) ** 2) ** (1 / 2.2)
            u = np.linspace(0, TAU, 23)
            m.sheet_("aluminium", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(23, z + e)], 1) for q, e in ((.44, -.35), (.44, .06), (.3, .10), (0, .11))], 1), True)
    limber(m, -30, 36, 2.2, 1.9, .34, .11)
    limber(m, -34, 38, 9.3, 3.4, .42, .22)
    for z, g in ((-31, 0), (-18, 0), (30.5, 1), (36, 0)):
        m.lid(z, g, .45)
    y = m.top(10)
    m.tower(11, 13.5, 2.0, 4.6, None, .06, True, None, ((.62, .34), (.30, .30), (.05, .26), (-.22, .3), (-.48, .24)), ((.31, 2.6, .30, 1.4),), .05, .45)
    m.post("aluminium", (0, y + 3.8, 5.0), [(1.25, 0), (1.2, .9), (1.02, .95), (1.0, .1), (0, .1)], 30)               # the well the escape chamber rose from
    m.post("iron", (1.1, m.top(-10) - .2, -11), [(.26, 0), (.26, .55), (.32, .58), (.32, .66), (.2, .66), (.19, .1), (0, .1)], 18)      # the ventilation pipe by the reactor
    z = m.a + 9
    m.fins(z, m.mid(z), .8, 6.0, 5.2, .32, .22)
    m.fins(z, m.mid(z), .8, 6.2, 5.0, .30, .22, upright=True)
    m.screw((0, float(m.mid(m.a)), m.a - .55), 2.5, 1, 7, .50, .2, .9)
    m.bend(lambda p: p + np.stack([.05 * wob(p, 13, 3), .06 * wob(p, 11, 5) - .5 * np.exp(-((p[:, 2] - 47) / 6) ** 2) * np.clip((p[:, 1] - 7) / 3, 0, 1), 0 * p[:, 0]], 1))
    m.grown = []                                                                                           # titanium: nothing rusts, nothing hangs
    m.parts["titanium"], m.worn["titanium"] = m.parts.pop("hullblack"), m.worn.pop("hullblack")
    wrecks.lay(m, 4, 2.3)
    m.mound(m.a + 6, m.b + 4, .7, 5)
    m.scrap(16, (-13, 13, 30, 62), "titanium", 1.6)
    m.litter(60, (-12, 12, 26, 62))
    return m.done()
