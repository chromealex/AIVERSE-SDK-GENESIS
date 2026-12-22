"""The hand-cranked submarine H. L. Hunley as archaeologists uncovered her at 8 m off Charleston in the summer of 2000, before she was raised.

Numbers: 12.0 m long, 1.17 m wide, 1.30 m high in the hull, two low towers with hatches, a ventilator box between them, frames every 25 inches
(en.wikipedia.org; vernianera.com/Hunley). State: over on her starboard side by 45 degrees, under several feet of silt, a crust of rust, sand and shell
6 to 19 mm thick over all of her. The trench round her is drawn, and so are the holes, which stand where the Navy's site assessment names them:
forward tower, forward and after tanks.
"""
import math

import numpy as np

from yard import TAU, Yard, kit, sm, steps, wob, wrecks

kit.MATERIALS["crusted"] = (wrecks.RUST, (.20, .125, .075))


def build():
    m = Yard("hunley")
    m.hang = .12
    R, half, H, W = m.rng, 5.75, .635, .56

    def size(z):                                                                                      # wedge-shaped ends: the hull tapers in height less than in breadth
        k = np.clip((np.abs(z) - 2.75) / (half - 2.75), 0, 1)
        return H * (1 - .52 * k ** 1.7), W * (1 - .955 * k ** 1.55)

    def f(z, t):
        z, t = np.broadcast_arrays(np.asarray(z, float), np.asarray(t, float))
        h, w = size(z)
        e = lambda q: np.sign(q) * np.abs(q) ** .86
        return np.stack([w * e(np.sin(t)), H + h * e(np.cos(t)), z], -1)
    lumps = lambda p: .010 * wob(p, .42, 3) + .008 * wob(p, .17, 6) + .005 * wob(p, .08, 9)
    holes = lambda p: np.max([1.6 - np.hypot((p[:, 2] - z) / a, (p[:, 1] - y) / b) * 1.0 + .3 * wob(p, .3, 5) for z, y, a, b in ((4.35, .75, .26, .20), (-4.35, .55, .42, .24))], 0) * (p[:, 0] > 0)
    z, t = np.unique(np.concatenate([steps(-half, half, .085), [-half, half]])), np.linspace(-math.pi, math.pi, 73)
    g = f(z[:, None], t[None])
    d = np.cross(np.gradient(g, axis=0), np.gradient(g, axis=1))
    d /= np.maximum(np.linalg.norm(d, axis=-1, keepdims=True), 1e-9)
    d *= np.sign((d * (g - np.stack([0 * g[..., 0], 0 * g[..., 0] + H, g[..., 2]], -1))).sum(-1, keepdims=True))
    m.sheet_("crusted", g + d * lumps(g)[..., None], True, worn=lambda p: np.clip(holes(p), 0, 1))
    m.sheet_("hole", (g * [.9, 1, .985] + [0, 0, 0])[::4, ::3], True)
    for s in (-1, 1):                                                                                   # stem and sternpost: cast wedges
        h, w = size(np.array(half))
        m.sheet_("crusted", np.array([[(-w, H - h, s * half), (0, H - h, s * (half + .06)), (w, H - h, s * half)], [(-w, H + h, s * half), (0, H + h, s * (half + .05)), (w, H + h, s * half)]]), True)
    for q in np.arange(-2.55, 2.6, .92):                                                                # butt straps, rivets under the crust
        m.line("crusted", f(q, np.linspace(-math.pi, math.pi, 41)) * [1.012, 1, 1] + [0, .002, 0], .016, 5)
    for a in (-1.35, 1.35):
        m.line("crusted", f(np.linspace(-2.9, 2.9, 40), a) * [1.01, 1, 1], .017, 5)
    for q in np.linspace(-2.5, 2.5, 5):                                                                 # pairs of deadlights along the top
        for s in (-1, 1):
            c = f(q + .1, s * .33)
            m.post("crusted", c - [0, .02, 0], [(.052, 0), (.050, .032), (.030, .034), (.028, .012)], 14)
            m.post("hole", c - [0, .02, 0], [(.028, .013), (0, .0135)], 14)
    # towers with their hatches, view ports, cutwater
    for q, s in ((2.42, 1), (-2.42, -1)):
        y = 2 * H - .03
        u = np.linspace(0, TAU, 41)
        rim = lambda k, h: np.stack([.205 * k * np.sin(u), 0 * u + y + h, q + .27 * k * np.cos(u)], 1)
        broke = (lambda p: np.clip(1.5 - np.hypot((p[:, 0] - .19) / .13, (p[:, 1] - y - .17) / .12), 0, 1)) if s > 0 else None
        body = np.stack([rim(k, h) + .006 * wob(rim(k, h), .15, 4)[:, None] for k, h in ((1.18, -.04), (1.03, .02), (1, .1), (1, .18), (1, .26), (1.13, .27), (1.13, .30))], 1)
        m.sheet_("crusted", body[::-1], True, worn=broke)
        m.sheet_("crusted", np.stack([rim(k, h) for k, h in ((1.08, .30), (1.08, .335), (.7, .365), (0, .375))], 1)[::-1], True)
        for x, dz in ((.215, 0), (-.215, 0), (0, .28 * s)):
            c = np.array([x, y + .16, q + dz])
            a = kit.turn(math.pi / 2, "Z") if x else kit.turn(math.pi / 2, "X")
            with m.at(kit.move(c) @ a):
                m.post("crusted", (0, -.02, 0), [(.066, 0), (.066, .04), (.044, .042), (.042, .015)], 14)
                m.post("hole", (0, -.02, 0), [(.042, .02), (0, .0205)], 14)
                m.post("hole", (0, .02, 0), [(.042, -.02), (0, -.0205)], 14)
        if s > 0:
            m.sheet_("crusted", np.array([[(e, y - .02, q + .28), (e, y + .2, q + .27)] for e in (-.012, .012)] + [[(0, y - .05, q + .95), (0, y - .02, q + .95)]]), True)
    # the box of the two air pipes, the pipes laid down aft
    m.box_("crusted", (0, 2 * H + .03, 1.62), (.17, .075, .12))
    for s in (-1, 1):
        m.line("crusted", [(s * .18, 2 * H + .05, 1.62), (s * .24, 2 * H + .05, 1.62), (s * .24, 2 * H + .06, 1.2), (s * .23, 2 * H + .03, .4)], .021, 8)
    # the diving planes forward, their pivots and guards
    for s in (-1, 1):
        m.box_("crusted", (s * (W + .13), .60, 3.05), (.10, .016, 1.05), kit.turn(.06, "X"))
        for q in (-1.05, 1.05):
            m.bar("crusted", (s * (W + .03), .60 - .06 * q, 3.05 + q), (s * (W + .23), .60 - .06 * q, 3.05 + q), .026, 8)
        m.bar("crusted", (s * (W - .05), .60, 3.05), (s * (W + .22), .60, 3.05), .045, 12)
    # the ballast of the keel: iron castings end to end
    for q in np.arange(-3.6, 3.61, .92):
        m.box_("crusted", (0, -.075 + R.normal(0, .004), q), (.13, .085, .452))
    # the spar on its pivot at the foot of the stem, the forked brace
    m.bar("crusted", (0, .12, half - .1), (0, .02, half + .5), .035, 10)
    m.line("crusted", [(0, .02, half + .5), (0, .0, half + 2.6), (.05, -.03, half + 4.6)], .032, 9)
    m.bar("crusted", (0, .98, half), (0, 1.06, half + .32), .03, 8)
    # the screw in its ring, what is left of the rudder's gear
    c = np.array([0, H - .02, -half - .34])
    u = np.linspace(0, TAU, 49)
    ring = np.stack([np.stack([c[0] + q * np.sin(u), c[1] + q * np.cos(u), np.full(49, c[2] + e)], 1) for q, e in ((.45, -.11), (.47, -.11), (.47, .11), (.45, .11), (.45, -.11))], 1)
    m.sheet_("crusted", ring, True, worn=lambda p: np.clip(1.4 - np.linalg.norm(p - (c + [.33, .33, 0]), axis=1) / .22, 0, 1))
    m.bar("crusted", c + [0, 0, .5], c - [0, 0, .1], (.05, .04), 12)
    for i in range(3):
        a = TAU * i / 3 + .4
        v, w = np.linspace(.03, .41, 9), np.linspace(-1, 1, 6)
        wide = .10 * np.sin(np.clip(v / .43, 0, 1) * 2.6)
        d0, d1 = np.array([math.sin(a), math.cos(a), 0]), np.array([math.cos(a), -math.sin(a), 0])
        m.sheet_("crusted", c + v[:, None, None] * d0 + (w[None] * wide[:, None])[..., None] * (d1 * .75 + np.array([0, 0, .6])), True)
    for s in (-1, 1):
        m.line("crusted", [(s * .03, H + .33, -half + .3), (s * .04, H + .5, -half - .3), (0, H + .47, -half - .62)], .018, 6)
    m.bend(lambda p: p + np.stack([.012 * wob(p, 2.3, 4), .010 * wob(p, 1.9, 6), 0 * p[:, 0]], 1))
    # shell and sand in the crust: barnacles, oysters
    n = 2600
    z, t = R.uniform(-half, half, n), R.uniform(-2.3, 2.3, n)
    keep = wob(np.stack([z, t, 0 * z], 1), 1.3, 7) > -.25
    p = f(z, t)[keep]
    S = R.uniform(.012, .045, len(p))
    m.grow("crust", p, np.stack([S * 1.4, S, S], 1), p - np.stack([0 * p[:, 0], 0 * p[:, 0] + H, p[:, 2]], 1), "pale")
    wrecks.lay(m, 45, .34)
    return trench(m)


def trench(m):
    """The silt the diggers left round her: a long shallow bank on either side."""
    z, u = np.linspace(-10, 12, 60), np.linspace(0, 1, 15)
    end = sm(12, 7, z) * sm(-10, -7, z)
    for s in (-1, 1):
        x = 1.15 + .25 * np.sin(z * .7 + s) + 4.4 * u[:, None]
        g = np.stack([s * x, .95 * end * np.sin(np.clip(u[:, None] * 1.0, 0, 1) * math.pi) ** .8 * (1 + .12 * np.sin(1.3 * z + 2 * s)) - .06 + 0 * x, z + 0 * x], -1)
        g[..., 1] += .05 * wob(g, 1.4, 3)
        m.sheet_("mud", g if s > 0 else g[::-1], True)
    m.spill(14, (-4, 4, -8, 9), ("crusted",), .25)
    return m.done()
