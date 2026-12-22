"""The dam of Vajont as it has stood since 1963: a double curved arch 261.6 m high, 3.4 m thick at the crest (722.5 m above the sea) and 27 m at its foot (en.wikipedia.org/wiki/Vajont_Dam).
The arc of the crest and how far the wall bulges towards the lake from the outline of the map (OpenStreetMap by Overture Maps). By eye: the curve between, the piers of the crest whose road
the wave took, joints, stains. Metres from 46.26723 N 12.32894 E, z from 461 m above the sea."""
import math

import numpy as np

from kit import Frame, srgb
from works import FLAT, ladder, rails

H, CREST = 261.5, 3.4; CY, UP = 4.6, 19.8
CONC, DARK, LIGHT, RUST = (np.asarray(srgb(c)) for c in ('#a39c8c', '#6f695e', '#b9b3a4', '#6b4a38'))


def upstream(t):
    return UP + 17.4 * (1 - np.clip((t - .35) / .65, 0, 1) ** 2)


def thick(t):
    return CREST + (27 - CREST) * (1 - t) ** 1.1


def radius(t):
    return 76.2 * (.72 + .28 * t)


def ends(t):
    """Angles at which the arc has gone well into the rock of both sides; the cleft is 3.4 m high for a metre aside."""
    w = 8 + H * t / 3.4 + 9; r = radius(t); soft = lambda q, m: m * (q / m) / (1 + (q / m) ** 8) ** .125; return -math.asin(soft((w - 3) / r, .95)), math.asin(soft((w + 4) / r, .998))


def point(t, u, side):
    a0, a1 = ends(t); a = a0 + (a1 - a0) * u; r = radius(t); x = upstream(t) - r; k = r - (0 if side else thick(t)); return x + k * math.cos(a), CY + k * math.sin(a), H * t


def build(B):
    r = np.random.default_rng(63); nu, nt = ((96, 66), (64, 34), (32, 18), (14, 8), (8, 4))[B.detail]; top = 1 - 2.6 / H       # the sill over which the water goes
    T, U = np.linspace(0, top, nt + 1), np.linspace(0, 1, nu + 1); stain = np.clip(np.cumsum(r.normal(0, .25, nu + 1)) * .3, -1, 1)
    for side in (0, 1):
        P = np.array([[point(t, u, side) for u in U] for t in T]); L = np.array([[u * radius(t) * (ends(t)[1] - ends(t)[0]) for u in U] for t in T]); uv = np.stack([L, P[..., 2]], -1)
        drip = np.clip(np.sin(U * 190) * .5 + np.sin(U * 71 + 1) * .5 + stain, 0, 1.4)[None] * np.clip((T[:, None] - .15) / .85, 0, 1) ** 1.5; c = CONC[None, None] * (1 - .30 * drip[..., None]) * (1 + .05 * np.sin(T * H / 11.)[:, None, None]) * (1 - .18 * (1 - T[:, None, None]))
        B.grid(P if side else P[:, ::-1], uv if side else uv[:, ::-1], 'concrete', c if side else c[:, ::-1])
    for u, d in ((0, -1), (1, 1)):
        for t0, t1 in zip(T, T[1:]):
            q = [point(t0, u, 0), point(t0, u, 1), point(t1, u, 1), point(t1, u, 0)]; B.quad(*q[::-d], 'concrete', DARK)
    if B.detail < 4:        # lifts of the pouring and the joints between its blocks on the side of the valley
        S = np.linspace(0, 1, B.round(60, 12) + 1)
        if B.fine(.12):
            for z in np.arange(6, H - 4, 6. if B.detail == 0 else 18.):
                q = [np.array(point(z / H, u, 0)) for u in S]; B.tube([p + (-.0, 0, 0) for p in q], .07, 3, 'concrete', DARK)
        if B.fine(.3):
            for u in np.linspace(.06, .94, 13):
                q = [np.array(point(t, u, 0)) for t in np.linspace(max(0, .02), top, 24)]; B.tube(q, .10, 3, 'concrete', DARK)
    # The crest: a sill in the middle, whole ends, piers of the lost road.
    def arc(u0, u1, z0, z1, a, b, color):
        n = max(2, int((u1 - u0) * nu)); us = np.linspace(u0, u1, n + 1); a0, a1 = ends(1.); rr = radius(1.); x = upstream(1.) - rr
        f = lambda u, d, z: (x + (rr - d) * math.cos(a0 + (a1 - a0) * u), CY + (rr - d) * math.sin(a0 + (a1 - a0) * u), z)
        for v, w in zip(us, us[1:]):
            B.quad(f(v, a, z0), f(w, a, z0), f(w, a, z1), f(v, a, z1), 'concrete', color); B.quad(f(w, b, z0), f(v, b, z0), f(v, b, z1), f(w, b, z1), 'concrete', color); B.quad(f(v, b, z1), f(v, a, z1), f(w, a, z1), f(w, b, z1), 'concrete', color * 1.08)
        for v, s in ((u0, 1), (u1, -1)):
            q = [f(v, b, z0), f(v, a, z0), f(v, a, z1), f(v, b, z1)]; B.quad(*q[::s], 'concrete', color * .9)
        return f
    s = H * top; f = arc(0, 1, s - .6, s + .1, -.15, CREST + .15, CONC); arc(0, .2, s, H, 0, CREST, LIGHT); arc(.8, 1, s, H, 0, CREST, LIGHT)
    if B.fine(.8):
        for k in range(11):
            u = .2 + .06 * k; arc(u - .0035, u + .0035, s, H - .1 - r.uniform(0, .7) * (k % 3 == 1), .2, CREST - .1, CONC * r.uniform(.85, 1.05))
            if B.fine(.04):
                for d in (.6, 1.4, 2.6):
                    p = np.array(f(u + r.uniform(-.002, .002), d, H - .4)); B.tube([p, p + (r.uniform(-.1, .1), r.uniform(-.1, .1), .5), p + (r.uniform(-.4, .4), r.uniform(-.4, .4), r.uniform(.6, 1.2))], .012, 3, 'iron', RUST)
        for u0, u1 in ((.01, .2), (.8, .99)):       # rails for the visitors
            for d in (.25, CREST - .25):
                rails(B, [np.array(f(u, d, H + .02)) for u in np.linspace(u0, u1, 9)], step=2.)
        for d, z in ((.4, s + 1.2), (.4, s + .6)):      # a rope across the sill
            B.tube([f(u, d, z) for u in np.linspace(.2, .8, 41)], .02, 3, 'iron', RUST)
    if B.fine(.5):      # mouths of the outlets low in the wall
        for u, z in ((.42, 96.), (.58, 96.), (.5, 60.)):
            p = np.array(point(z / H, u, 0)); a0, a1 = ends(z / H); a = a0 + (a1 - a0) * u; g = Frame(p, (math.sin(a), -math.cos(a), 0), (0, 0, 1)); n = 20
            B.slab(g, [(1.7 * math.cos(q), 1.7 * math.sin(q)) for q in np.arange(n) * 2 * math.pi / n], -1., .5, 'concrete', DARK); B.slab(g, [(1.2 * math.cos(q), 1.2 * math.sin(q)) for q in np.arange(n) * 2 * math.pi / n], .5, .53, 'iron', DARK * .3)
