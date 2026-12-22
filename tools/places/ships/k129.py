"""The submarine K-129 (project 629A) at 4 900 m: the after part, which stayed on the bed when the lift of 1974 tore the hull.

Numbers: 98.4 m long, 8.2 m across, three missile tubes in the fin, three screws (en.wikipedia.org, project 629). About two thirds of the lifted
part broke off on the way up; the CIA has never shown what is left on the bed, so the state of this piece is drawn from the reports alone.
"""
import math

import numpy as np

from boats import TAU, Boat, kit, limber, steps, wob


def build():
    m = Boat("k129", 98.4, 4.1, (11, 2.0), (44, 1.8, .94), .4)
    m.hang = .6
    rot = lambda p: np.clip(.20 + .62 * (wob(p, 4.6, 3) + .55 * wob(p, 1.7, 4) - .62), 0, 1)
    aft = m.part()
    aft.hull(m.a, 3, worn=rot, double=True, torn=4.6)
    z, k = steps(-40, -2, .8), np.linspace(-1, 1, 11)                                                  # the casing: planked deck with slots along its sides
    w = 1.55 * np.clip((z + 42) / 9, .12, 1)
    y = aft.mid(z) + aft.r(z) + .45
    g = np.stack([k[None] * w[:, None], np.repeat(y[:, None], 11, 1), np.repeat(z[:, None], 11, 1)], -1)
    worn = lambda p: np.clip(.24 + .6 * (wob(p, 3.4, 8) + .5 * wob(p, 1.3, 9) - .4) + .5 * np.clip((p[:, 2] + 8) / 6, 0, 1), 0, 1)
    aft.sheet_("planks", g[:, ::-1], True, worn=worn)
    for s in (-1, 1):
        e = g[:, 10 if s > 0 else 0]
        low = aft.mid(z) + np.sqrt(np.maximum(aft.r(z) ** 2 - (np.abs(e[:, 0]) + .35) ** 2, 0))
        side = np.stack([e, np.stack([e[:, 0] + s * .16, (e[:, 1] + low) / 2, z], 1), np.stack([e[:, 0] + s * .36, low - .05, z], 1)], 1)
        aft.sheet_("hullblack", side if s < 0 else side[::-1], True, worn=worn)
        aft.tufts(e, 60, .6, .024)
    limber(aft, -34, -3, 2.9, 1.15, .26, .10)
    for q, gone in ((-30, 0), (-17, 1)):
        with aft.at(kit.move(0, .42, 0)):
            aft.lid(q, bool(gone), .36)
    zz = m.a + 6
    aft.fins(zz, float(aft.mid(zz)), .6, 4.6, 3.8, .24)
    aft.fins(zz, float(aft.mid(zz)), .6, 3.6, 3.6, .22, upright=True)
    aft.screw((0, float(aft.mid(m.a)) - .9, m.a + 2.6), 1.1, 1, 5, .6)
    for s in (-1, 1):
        aft.line("rust", [(s * 1.9, 3.3, m.a + 19), (s * 1.9, 3.3, m.a + 9)], .26, 12)
        aft.screw((s * 1.9, 3.3, m.a + 8.4), 1.15, s, 5, .6)
    aft.crush(.035, 5, 2)
    aft.pose(kit.move(0, 0, 21))
    m.place(aft, (0, 0, -7), 0, 13, 1.7)
    sail = m.part()                                                                                    # the long fin with its three tubes
    f, d = sail.tower(0, 8.4, 1.7, 5.3, 0, .02, True, None, ((.62, .24), (.45, .2)), ((.30, 2.8, .5, 1.6), (.66, 3.4, .4, 1.3)), .20, .45, False)
    t = np.linspace(0, TAU, 31)
    for z_, open_ in ((-5.6, 1), (-2.9, 1), (-.2, 0)):
        sail.post("rust", (0, 5.36, z_), [(1.08, 0), (1.08, .14), (.95, .16), (.88, .15), (.86, -.6)], 34)
        if open_:
            sail.sheet_("hole", np.stack([np.stack([r * np.cos(t), np.full(31, 5.2), z_ + r * np.sin(t)], 1) for r in (.88, 0)], 1), True)
            sail.box_("hullblack", (1.75, 5.9, z_), (.10, .95, .95), kit.turn(-.35, "Z"))
        else:
            sail.post("hullblack", (0, 5.5, z_), [(1.02, 0), (1.0, .08), (.5, .16), (0, .17)], 34)
    m.place(sail, (13.5, 0, 25), .7, 72, .9)
    m.scrap(60, (-24, 24, -30, 50), big=2.2)
    m.litter(170, (-26, 26, -30, 52))
    m.spill(70, (-22, 22, -28, 46), ("hullblack", "rust", "iron"), 2.)
    return m.done()
