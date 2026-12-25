"""What is left of the platform Piper Alpha on the bed of the North Sea at 144 m.

Numbers: a jacket of eight legs 165 m high, 144.5 m of it under water, 14 000 tonnes, four clusters of piles, 36 wells; four process modules of plate
(en.wikipedia.org). State: burnt down on 6 July 1988, the living quarters raised in the autumn, the rest toppled on 28 March 1989 and left where it lay; the bed
is surveyed every two years (Hansard, 19 November 1992). No survey is published: how the pieces lie, how much of the jacket stands and the growth on it, after
other platforms of that sea, are drawn.
"""
import math

import numpy as np

from rigs import TAU, Rig, kit, sm, steps, stump, tangle, wob, wrecks


def frame(m, z, y0, y1, w0, w1, r=.55, gone=.1, legs=(-1, -.33, .33, 1)):
    """One face of the jacket: legs, horizontals and crosses between two heights."""
    R = m.rng
    x = lambda q, y: q * (w0 + (w1 - w0) * (y - y0) / (y1 - y0))
    rows = np.linspace(y0, y1, max(2, round((y1 - y0) / 17) + 1))
    for q in legs:
        for a, b in zip(rows, rows[1:]):
            m.tube((x(q, a), a, z), (x(q, b), b, z), .95, "rust", 18)
    for a, b in zip(rows, rows[1:]):
        for p, q in zip(legs, legs[1:]):
            for u, v in (((x(p, a), a, z), (x(q, a), a, z)), ((x(p, a), a, z), (x(q, b), b, z)), ((x(q, a), a, z), (x(p, b), b, z))):
                if R.random() > gone:
                    m.tube(u, v, r, "rust", 12, bow=R.normal(0, .35))


def build():
    m = Rig("piper-alpha")
    m.hang, m.beards = .5, 0.
    R = m.rng
    # the foot of the jacket still stands: eight legs, piles in their sleeves round the corners, cut and torn above
    legs = [(sx * 26, sz * 17) for sx in (-1, -.36, .36, 1) for sz in (-1, 1)]
    high = {}
    for x, z in legs:
        h = high[x, z] = R.uniform(11, 23)
        top = np.array([x * .955, h, z * .955])
        torn = lambda p, h=h: np.clip(1.1 - (h - p[:, 1]) / 2.6 + .6 * wob(p, 2.2, h), 0, .97)
        m.tube((x, -1, z), top, 1.15, "rust", 26, worn=torn, open_=True)
        for i in range(4 if abs(x) > 20 else 2):
            a = TAU * i / 4 + .6
            p = np.array([x + 2.6 * math.cos(a), 0, z + 2.6 * math.sin(a)])
            t = R.uniform(5.5, 8.5)
            m.tube(p - [0, 1, 0], p + [0, t, 0], .82, "rust", 20, open_=True)
            m.tube(p - [0, 1, 0], p + [0, t + R.uniform(.5, 1.8), 0], .62, "iron", 16, open_=True)
            for y in (1.6, 4.6):
                m.box_("rust", (p + [x, 0, z]) / 2 + [0, y, 0], (.9, .35, .06), kit.turn(-a, "Y"))
    X = sorted({x for x, _ in legs})
    for z in (-17, 17):
        for a, b in zip(X, X[1:]):
            m.tube((a, 1.2, z), (b, 1.2, z), .6, "rust", 14)
            h = min(high[a, z], high[b, z]) * .8
            m.tube((a, 1.2, z), (b * .97, h, z * .97), .5, "rust", 12, bow=R.normal(0, .3))
            if R.random() < .7:
                m.tube((b, 1.2, z), (a + (b - a) * .45, h * .55, z * .98), .5, "rust", 12, open_=True)
    for x in X:
        m.tube((x, 1.2, -17), (x, 1.2, 17), .6, "rust", 14, bow=.2)
        m.tube((x, 1.2, -17), (x * .97, min(high[x, 17], 13), 16), .45, "rust", 12, bow=.5)
    # the conductors of the wells, bent over where the platform fell
    for i in range(6):
        for j in range(5):
            if R.random() < .85:
                p = np.array([-6 + 2.3 * i, 0, -5 + 2.3 * j])
                h, a = R.uniform(4, 17), R.normal(.4, .35)
                n = np.linspace(0, 1, 9)
                L = h * 1.5
                way = np.stack([p[0] + math.sin(a) * L * .55 * n ** 2.6, h * np.sin(n * 1.45), p[2] + math.cos(a) * L * .55 * n ** 2.6], 1)
                m.line("rust", way, .34, 12)
                m.bar("iron", way[-2], way[-1] + (way[-1] - way[-2]) * .12, .17, 9)
    # the upper jacket on its side, half sunk
    with m.at(kit.move(4, 9.5, 62) @ kit.turn(.22, "Y") @ kit.turn(math.radians(84), "X")):
        for z in (-11, 11):
            frame(m, z, -26, 30, 19, 14, gone=.14)
        for y in (-26, -8, 11, 30):
            for x in (-17, -6, 6, 17):
                if R.random() < .8:
                    m.tube((x, y, -11), (x, y, 11), .5, "rust", 12, bow=R.normal(0, .3))
    # modules: boxes of stiffened plate, burst
    for c, s, yaw, roll, seed, mat in (((44, 5.2, 18), (9.5, 5.0, 14), .5, .30, 3, "hullgrey"), ((-44, 4.6, 26), (8, 4.6, 11), -.8, -.42, 6, "hullwhite"), ((-30, 3.6, -40), (11, 4.0, 8), .2, .16, 8, "hullgrey")):
        with m.at(kit.move(c) @ kit.turn(yaw, "Y") @ kit.turn(roll, "Z") @ kit.turn(roll * .5, "X")):
            s = np.array(s, float)
            eat = lambda p, k=seed: np.clip(.18 + .62 * wob(p, 7, k) + .32 * wob(p, 2.4, k + 2), 0, 1)
            m.box(-s, s, mat, .5, eat, 1.5, ribs=2.4, seed=seed)
            for q in np.linspace(-1, 1, 5):
                for e in (-1, 1):
                    m.bar("rust", (e * s[0], -s[1], q * s[2]), (e * s[0], s[1], q * s[2]), (.22, .16), 4)
                    m.bar("rust", (-s[0], e * s[1], q * s[2]), (s[0], e * s[1], q * s[2]), (.22, .16), 4)
            for _ in range(24):
                p = R.uniform(-.8, .8, 3) * s
                d = np.eye(3)[R.integers(3)] * R.uniform(2, 7)
                m.line("iron" if R.random() < .5 else "hullwhite", [p, p + d * .5 + R.normal(0, .2, 3), p + d], R.choice([.08, .15, .28]), 9)
            for x in (-.45, .35):
                m.tube((x * s[0], -s[1] * .4, -s[2] * .6), (x * s[0], -s[1] * .4, s[2] * .5), 1.25, "hullwhite", 24)
    m.lattice((18, 1.6, -26), (52, 1.2, -58), 6, 2.4, 13, .17, "rust", .25)                                  # the derrick
    m.lattice((-52, 1.2, -4), (-76, .8, 22), 2.2, 1.1, 13, .10, "hullwhite", .2)                               # the jib of a crane
    m.pipes([(-34, 1.4, 8), (-50, .4, 6), (-70, .2, -10), (-92, .2, -16)], 7, 1.6, (.22, .46))                   # the gas and oil risers
    tangle(m, (-40, 40, -30, 40), 0, 130, (1, 5))
    tangle(m, (-60, 60, -60, 90), 0, 120, (1, 4))
    # cuttings of thirty-six wells
    x, z = steps(-26, 28, 1.6), steps(-24, 24, 1.6)
    g = np.stack(np.broadcast_arrays(x[:, None], 0., z[None]), -1)
    r = np.hypot(g[..., 0] / 27, g[..., 2] / 23)
    g[..., 1] = 3.4 * np.clip(1 - r, 0, 1) ** 1.3 * (1 + .25 * wob(g, 12, 3)) + .16 * wob(g, 3, 6) * np.clip(1.1 - r, 0, 1) - .10
    keep = r[:-1, :-1] < 1.05
    m.sheet_("mud", g[:, ::-1], True, keep[:, ::-1])
    P = np.concatenate([m.flat(p) for k, (p, _) in m.parts.items() if k in ("rust", "iron")])
    P = P[P[:, 1] > 2]
    m.life(P[R.integers(0, len(P), 480)], None, 2.0)                                                          # plumose anemones, sponges, cups
    m.crumbs(500, np.array([[x, z] for x, z in zip(R.uniform(-60, 60, 50), R.uniform(-50, 80, 50))]), 1.4)
    return m.done()
