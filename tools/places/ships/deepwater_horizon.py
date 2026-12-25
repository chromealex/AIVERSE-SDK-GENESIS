"""The drilling rig Deepwater Horizon at 1500 m in the Gulf of Mexico: upside down, four hundred metres from the well.

Numbers: 112 by 78 m, 41.5 m from the keel to the main deck, 23 m of draught (en.wikipedia.org). State: upside down where it collapsed into the sea, the metal
twisted like taffy, several kinds of anemones on one of the thrusters and hardly anything else living on it (hakaimagazine.com, "The Deepwater Horizon's Very
Unhappy Anniversary"); red crabs on the mud (Benfield and others, par.nsf.gov 10166876). No pictures of the whole wreck are published: the sizes of pontoons and
columns, the paint and the shapes of the torn deck are drawn.
"""
import math

import numpy as np

from rigs import TAU, Rig, kit, sm, steps, stump, tangle, wob, wrecks

KEEL = 0.


def thruster(m, x, z, yaw, gone=False):
    """A steerable screw in its nozzle under the pontoon; the rig is built the right way up."""
    m.post("hullgrey", (x, -1.9, z), [(1.9, 1.95), (1.75, 1.3), (1.25, .9), (1.1, .1), (1.3, -.4), (0, -.5)], 26)
    if gone:
        return
    with m.at(kit.move(x, -2.9, z) @ kit.turn(yaw, "Y")):
        m.tube((0, 0, -1.5), (0, 0, 1.3), .72, "hullgrey", 20, r1=.5)
        t = np.linspace(0, TAU, 45)
        c, s = np.cos(t), np.sin(t)
        m.sheet_("hullgrey", np.stack([np.stack([r * s, r * c - .0, 0 * t + h], 1) for r, h in ((2.0, .75), (2.14, .85), (2.30, .5), (2.26, -.3), (2.1, -.75), (2.02, -.7), (1.94, 0), (2.0, .75))], 1), True, worn=lambda p: np.clip(.3 * wob(p, 1.6, 4) - .02, 0, 1))
        for a in (.6, 2.2, 3.9, 5.5):
            m.bar("hullgrey", (.6 * math.sin(a), .6 * math.cos(a), -.35), (2.05 * math.sin(a), 2.05 * math.cos(a), -.35), (.20, .12), 8)
        for i in range(4):
            a = TAU * i / 4 + .3
            u, v = np.linspace(.3, 1.86, 10), np.linspace(-1, 1, 7)
            w = .52 * np.sin(np.clip(u / 2.0, 0, 1) * 2.7) ** .7
            d, e = np.array([math.sin(a), math.cos(a), 0]), np.array([math.cos(a), -math.sin(a), 0])
            m.sheet_("bronze", u[:, None, None] * d + (v[None] * w[:, None])[..., None] * (e * .8 + np.array([0, 0, .55])) + [0, 0, .3], True)


def build():
    m = Rig("deepwater-horizon")
    m.hang, m.beards = .4, 0.
    R = m.rng
    fire = lambda p: np.clip(.10 + .30 * wob(p, 9, 3) + .22 * wob(p, 3.1, 5) - .10, 0, .9)
    for s in (-1, 1):
        m.box((s * 31 - 8, 0, -56), (s * 31 + 8, 9, 56), "hullred", .10, None, 2.3, round_=2.6, seed=2 + s)
        for z in (-50, 50):
            for x in (-4.6, 4.6):
                if (s, z, x) != (1, 50, 4.6):
                    thruster(m, s * 31 + x * .55, z + x * 1.05, R.uniform(0, TAU), (s, z, x) == (-1, -50, 4.6))
        for z in np.arange(-44, 45, 5.5):                                                                 # keel blocks, anodes, sea chests with their gratings
            for x in (-7.2, 7.2):
                m.box_("aluminium", (s * 31 + x, -.12, z + R.uniform(-1, 1)), (.09, .10, .75))
        for z in (-30, -12, 14, 33):
            c = np.array([s * 31 + R.uniform(-4, 4), -.03, z])
            m.box_("hole", c, (.9, .02, .7))
            for q in np.linspace(-.8, .8, 9):
                m.box_("iron", c + [q, -.05, 0], (.025, .05, .72))
            for q in (-1, 1):
                m.box_("hullred", c + [q * .95, -.04, 0], (.07, .06, .78))
                m.box_("hullred", c + [0, -.04, q * .76], (.95, .06, .07))
        for z in (-27, 27):
            torn = lambda p, s=s, z=z: np.clip(1.15 - np.hypot(p[:, 1] - 27.0, (p[:, 2] - z) * .4) / 5.5 + .45 * wob(p, 4, s + z) + .2 * wob(p, 1.5, 4), 0, .97)
            m.box((s * 30 - 8, 9, z - 8), (s * 30 + 8, 23, z + 8), "hullred", .12, None, 2.1, skip=((1, 0), (1, 1)), round_=2.8, seed=5 + s)
            m.box((s * 30 - 8, 23, z - 8), (s * 30 + 8, 30, z + 8), "hullwhite", .22, torn, 1.4, skip=((1, 0), (1, 1)), round_=2.8, seed=5 + s)
            m.box((s * 30 - 6.6, 10, z - 6.6), (s * 30 + 6.6, 29, z + 6.6), "hole", 0, None, 6.5, skip=((1, 0), (1, 1)))
            for y in np.arange(10.2, 23, .5):                                                                # draught marks
                m.box_("hullwhite", (s * 38.06, y, z - 4 + .3 * (int(y * 2) % 2)), (.02, .11, .16 if int(y * 2) % 4 else .34))
            for h in (12, 18):                                                                                 # rubbing pipes, a ladder in its hoops
                m.tube((s * 38.35, h, z - 6), (s * 38.35, h, z + 6), .16, "hullred", 9)
            for y in np.arange(9.4, 29, .42):
                m.bar("iron", (s * 38.3, y, z + 6.2), (s * 38.3, y, z + 6.7), .018, 4)
            for q in (6.2, 6.7):
                m.line("iron", np.stack([np.full(12, s * 38.3), np.linspace(9.2, 29, 12), np.full(12, z + q)], 1), .03, 5)
    for z in (-27, 27):                                                                                     # braces from pontoon to pontoon
        for q in (-4, 4):
            m.tube((-24, 6.5, z + q), (24, 6.5, z + q), 1.15, "hullred", 22, bow=.4 if q > 0 else 1.6)
    # the box of the deck, crushed: walls folded, plating torn from its beams, the cellar open
    waste = lambda p: np.clip(.24 + .55 * wob(p, 8, 2) + .34 * wob(p, 2.8, 6) + .5 * sm(24, 4, np.hypot(p[:, 0], p[:, 2])) - .15, 0, 1)
    m.box((-38, 29, -38), (38, 37, 38), "hullwhite", .9, waste, 1.9, ribs=3.8, skip=((1, 1),), seed=9)
    m.box((-36.5, 30.2, -36.5), (36.5, 36.5, 36.5), "rust", 1.2, lambda p: np.clip(waste(p + 9) + .06, 0, 1), 2.6, skip=((1, 1),), seed=4)
    x = steps(-37, 37, 2.6)
    for y, seed in ((33.2, 3),):
        g = np.stack(np.broadcast_arrays(x[:, None], y, x[None]), -1)
        g[..., 1] += 1.1 * wob(g, 17, seed)
        m.sheet_("rust", g, True, worn=lambda p: np.clip(waste(p * 1.1 + 5), 0, 1))
    m.sheet_("hole", np.stack(np.broadcast_arrays(x[::3, None], 35.6, x[None, ::3]), -1), True)
    for q in np.arange(-34, 35, 4.25):                                                                       # beams under the deck
        for a, b in (((q, 29.4, -36), (q, 29.4, 36)), ((-36, 29.8, q), (36, 29.8, q))):
            n = np.linspace(0, 1, 28)[:, None]
            c = np.array(a) + (np.array(b) - np.array(a)) * n
            c[:, 1] += .8 * wob(c, 15, 2)
            w = np.array([.18, 0, 0]) if a[0] == b[0] else np.array([0, 0, .18])
            eat = lambda p: np.clip(1.3 * waste(p + 3) - .12, 0, 1)
            m.sheet_("rust", np.stack([c - [0, .45, 0], c + [0, .45, 0]], 1), True, worn=eat)
            m.sheet_("rust", np.stack([c - w - [0, .45, 0], c + w - [0, .45, 0]], 1), True, worn=eat)
    m.bend(lambda p: p + np.stack([.35 * wob(p, 27, 3) * sm(5, 28, p[:, 1]), -2.6 * sm(24, 40, p[:, 1]) * (np.clip(p[:, 0] + 8, 0, 60) / 46) + .16 * wob(p, 19, 6), .35 * wob(p, 24, 5) * sm(5, 28, p[:, 1])], 1))
    # what hung about the deck hangs down round it now: walkways, pipes, cables
    e = 38.4
    for s in (-1, 1):
        for a in np.arange(-34, 32, 5.2):
            for c, d in (((s * e, 31, a), (0, 0, 1)), ((a, 31, s * e), (1, 0, 0))):
                if R.random() < .7:
                    c, d = np.array(c, float), np.array(d, float)
                    out = np.array([s, 0, 0]) if d[2] else np.array([0, 0, s])
                    w = out * R.uniform(.9, 1.5) + [0, R.normal(0, .5), 0]
                    L = R.uniform(2.5, 5)
                    u = np.linspace(0, 1, 7)[:, None]
                    k = c + d * L * u + np.stack([0 * u[:, 0], .5 * wob(c + d * L * u, 6, a), 0 * u[:, 0]], 1)
                    m.sheet_("iron", np.stack([k, k + w * .5, k + w], 1), True, worn=m.eaten(int(a) % 13, .38, 2))
                    m.rail("iron", k + w, 1.05, 1.5, 2, .3)
    m.pose(kit.turn(math.pi, "Z") @ kit.move(0, 0, 0))
    m.pose(kit.turn(math.radians(4), "X") @ kit.turn(math.radians(-3), "Z"))
    P = np.concatenate([m.flat(p) for p, _ in m.parts.values()])
    m.pose(kit.move(0, -np.quantile(P[:, 1], .01) - 3.2, 0))
    m.settle()
    P = np.concatenate([m.flat(p) for p, _ in m.parts.values()])
    top = P[:, 1].max()
    # hanging cables and hoses, threads of rust along the edges
    for _ in range(80):
        s, a = R.choice([-1, 1]), R.uniform(-36, 36)
        x, z = (s * R.uniform(24, 38), a) if R.random() < .5 else (a, s * R.uniform(30, 38))
        y, L = R.uniform(7, 11), R.uniform(3, 11)
        n = np.linspace(0, 1, 9)[:, None]
        p = np.array([x, y, z]) + n * [R.normal(0, 2), -L, R.normal(0, 2)] + np.cumsum(R.normal(0, .16, (9, 3)), 0)
        p[:, 1] = np.maximum(p[:, 1], .05)
        m.line("iron", p, R.choice([.03, .05, .09]), 5)
    # derrick, cranes, drill pipe spread over the mud
    m.lattice((-10, 2.0, -40), (-24, 1.6, -88), 9, 3.2, 14, .20, "rust", .28)
    m.lattice((40, 3.5, 12), (76, 1.0, 34), 2.4, 1.2, 16, .10, "rust", .15)
    m.lattice((-40, 4, 22), (-64, .8, 52), 2.4, 1.0, 14, .10, "hullwhite", .2)
    m.pipes([(6, 2.5, 38), (14, .5, 52), (30, .2, 70), (38, .15, 92)], 22, 3.2, (.07, .16))
    m.pipes([(-38, 1.5, -20), (-52, .3, -30), (-70, .2, -28)], 12, 2.4, (.10, .30))
    tangle(m, (-46, 46, 38, 58), 0, 60, (1, 5))
    tangle(m, (-46, 46, -58, -38), 0, 60, (1, 5))
    tangle(m, (38, 56, -40, 40), 0, 60, (1, 5))
    tangle(m, (-56, -38, -40, 40), 0, 60, (1, 5))
    m.crumbs(700, np.array([[x, z] for x, z in R.uniform(-50, 50, (60, 2)) if max(abs(x), abs(z)) > 36]), 1.6)
    # the mud thrown up round the deck
    a, u = np.linspace(0, TAU, 120), np.linspace(0, 1, 11)
    q = 1 / np.maximum(np.abs(np.cos(a)), np.abs(np.sin(a))) ** .82
    r = 37 * q + 11 * u[:, None]
    g = np.stack([r * np.cos(a), 1.5 * (1 - u[:, None]) ** 1.6 * (1 + .55 * wob(np.stack([30 * np.cos(a), 0 * a, 30 * np.sin(a)], 1), 21, 3)) - .06 + 0 * a, r * np.sin(a)], -1)
    g[..., 1] += .16 * wob(g, 4, 5) * (1 - u[:, None])
    m.sheet_("mud", g[:, ::-1], True)
    # anemones on the thruster nearest the corner one comes to
    t = P[(P[:, 1] > top - 5.5) & (P[:, 0] > 20) & (P[:, 2] > 40)]
    if len(t):
        t = t[R.integers(0, len(t), 260)]
        m.life(t, None, 2.4)
    return m.done()
