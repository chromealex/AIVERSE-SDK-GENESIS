"""The submarine USS Scorpion (SSN-589) at 3 000 m southwest of the Azores.

Numbers: 76.7 m long, 9.65 m across (en.wikipedia.org). State (the same): broken in two; the bow with the torpedo room intact but pinched by the pressure, the
hatch of the forward escape trunk missing, a trench where it slid; the operations compartment collapsed; the engine room driven some 15 m forward into the hull
like a telescope; the sail torn off and lying on the bed; the shaft drawn out, the screw short of a blade. The distances between the parts are drawn.
"""
import math

import numpy as np

from boats import TAU, Boat, kit, wob


def build():
    m = Boat("scorpion", 76.7, 4.82, (17, 2.0), (40, 1.6, .95))
    m.hang = .5
    rot = lambda p: np.clip(.12 + .55 * (wob(p, 4.4, 3) + .5 * wob(p, 1.6, 4) - .75), 0, 1)
    fore = m.part()
    fore.hull(8, m.b, worn=rot, torn=4.2)
    fore.lid(27.5, True, .38)
    fore.lid(17, False, .38)
    for x in (-1.0, 1.0):                                                                              # six tubes in the bow
        for y in (3.6, 4.8, 6.0):
            r = math.hypot(x, y - m.R)
            z = m.b - 17 + 17 * math.sqrt(1 - (r / m.R) ** 2)
            u = np.linspace(0, TAU, 23)
            fore.sheet_("iron", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(23, z + e)], 1) for q, e in ((.44, -.5), (.44, .03), (.36, .04), (.33, -.05))], 1), True)
            fore.sheet_("hole", np.stack([np.stack([x + q * np.cos(u), y + q * np.sin(u), np.full(23, z + .02)], 1) for q in (.34, 0)], 1), True)
    fore.crush(.07, 4, 2)
    m.place(fore, (0, 0, 7), .10, -58, 2.1, 1.5)
    aft = m.part()
    aft.hull(-20, -5, worn=rot, torn=3.6)                                                              # what the engine room was driven into
    aft.crush(.10, 5, 4)
    inner = m.part()
    inner.R = m.R * .86
    inner.hull(m.a, -23.5, worn=rot, torn=2.2)
    z = m.a + 6.3
    inner.fins(z, inner.R, .5, 4.6, 3.2, .22)
    inner.fins(z, inner.R, .5, 4.4, 3.4, .22, upright=True)
    inner.pose(kit.move(0, m.R * .14, 11.5))
    for k, (p, n) in inner.parts.items():
        P, w = inner.flat(p), inner.worn.get(k)
        aft.tris(k, P, inner.flat(n), None, None if w is None else np.concatenate([w, np.zeros(len(P) - len(w))]))
    m.place(aft, (5, 0, 0), -.38, -50, 1.9)
    sail = m.part()
    sail.tower(0, 3.7, .95, 5.6, 0, 0, False, (2.7, 4.7, 2.0), ((.45, .2), (0, .24), (-.5, .2)), ((.3, 2.2, .3, 1.4),), .10, .2)
    m.place(sail, (17, 0, 12), 1.1, 83, .5)
    tail = m.part()                                                                                    # the shaft and the screw
    tail.bar("iron", (0, 2.3, 9), (0, 2.3, 0), .24, 18)
    tail.screw((0, 2.3, 0), 2.3, 1, 5, .78, .2, .3, miss=(3,))
    m.place(tail, (-12, 0, -37), .7, 0, .7, 4)
    m.scrap(60, (-24, 24, -44, 44))
    m.litter(210, (-26, 26, -46, 46))
    m.spill(60, (-22, 22, -42, 42), ("hullblack", "rust", "iron"), 1.7)
    return m.done()
