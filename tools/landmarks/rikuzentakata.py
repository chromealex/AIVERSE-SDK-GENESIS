"""Rikuzentakata, Iwate: the one pine of some seventy thousand that the wave of 11 March 2011 left standing, 27 m high. It died of the salt in 2012; since 2013 its trunk stands
on a steel core with a crown of plastic needles. Beside it the broken youth hostel, kept as a memorial: outline from the map, storeys and breaks by eye."""
import math

import numpy as np

from kit import Frame, grow, srgb, wall
from ruin import heap, stand, torn

BARK, TOP, NEEDLE, CONCRETE, INSIDE = srgb('#5f4a3d'), srgb('#8a5a3f'), srgb('#3b4f2e'), srgb('#9b978d'), srgb('#7f7a70')
HOSTEL = [(-1.8, -51.1), (2.4, -57.2), (16.3, -46.9), (23.3, -56.7), (35.8, -47.9), (29.8, -39.5), (41.4, -30.7), (36.7, -23.7)]


def pine(B):
    r = np.random.default_rng(11); z = np.linspace(0, 26, 27); lean = lambda h: np.array([.9 * (h / 27) ** 1.6 + .12 * math.sin(h * .35), .5 * (h / 27) ** 2 + .1 * math.sin(h * .28 + 1), h]); rad = lambda h: .43 * (1 - .72 * h / 27) + .22 * math.exp(-h / .7)
    p = np.stack([lean(h) for h in z]); m = np.clip((z - 9) / 8, 0, 1)[:, None]; n = B.round(16, 5); a = np.linspace(0, 2 * math.pi, n + 1); R = np.array([rad(h) for h in z]); P = p[:, None] + np.stack([R[:, None] * np.cos(a), R[:, None] * np.sin(a), np.zeros((len(z), n + 1))], -1)
    B.grid(P, np.stack(np.broadcast_arrays(a[None] * .43, z[:, None]), -1), 'wood', np.repeat((np.array(BARK) * (1 - m) + np.array(TOP) * m)[:, None], n + 1, 1))
    ends = []
    for k in range(15):      # crooked boughs, only near the top
        h = 18.6 + k * .53; t = k * 2.4 + r.normal(0, .3); l = (4.6 - 2.9 * (k / 15) ** 1.4) * r.uniform(.75, 1.15); o = lean(h); d = np.array([math.cos(t), math.sin(t), 0]); q = [o + d * l * s + np.array([0, 0, l * (.05 * s + .16 * math.sin(s * 5 + k))]) + r.normal(0, .07, 3) * (s > 0) for s in np.linspace(0, 1, 6)]
        B.tube(q, np.linspace(.12, .025, 6), B.round(8, 4), 'wood', TOP); ends += [(q[i] + r.normal(0, .25, 3), .8 - .06 * i + .2 * r.random()) for i in (2, 3, 4, 5)]
        for s in (3, 4):
            e = np.array(q[s]) + np.array([-d[1], d[0], .2]) * r.choice((-1, 1)) * l * .3; B.tube([q[s], e], [.04, .02], 4, 'wood', TOP); ends.append((e, .75))
    ends += [(lean(26.2) + r.normal(0, .4, 3), .8) for _ in range(5)]
    count, long, wide = {0: (230, .2, .016), 1: (60, .3, .05), 2: (20, .5, .14), 3: (9, .7, .3), 4: (6, .8, .4)}[B.detail]
    for c, s in ends:      # tufts: flat clouds of needles
        u = r.normal(0, 1, (count, 3)); u /= np.linalg.norm(u, axis=1)[:, None]; q = c + u * np.array([s, s, s * .42]) * r.random((count, 1)) ** .4; d = u + np.array([0, 0, .7]); d /= np.linalg.norm(d, axis=1)[:, None]; x = np.cross(d, r.normal(0, 1, (count, 3))); x /= np.maximum(np.linalg.norm(x, axis=1), 1e-6)[:, None]
        g = np.array(NEEDLE) * r.uniform(.65, 1.4, (count, 1)); i = np.arange(count)[:, None] * 3
        for side in (1, -1):      # both sides of a needle, their light mostly that of the tuft
            T = np.stack([q - x * wide * side, q + x * wide * side, q + d * long], 1); g0 = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); g0 /= np.linalg.norm(g0, axis=1)[:, None]; n0 = u - np.minimum((u * g0).sum(1), 0)[:, None] * g0 + g0 * .35; n0 /= np.linalg.norm(n0, axis=1)[:, None]
            B.add(T.reshape(-1, 3), np.repeat(n0, 3, 0), np.zeros((count * 3, 2)), i + (0, 1, 2), 'paint', np.repeat(g, 3, 0), .6)


def hostel(B):
    p = HOSTEL; r = np.random.default_rng(5); c = np.mean(p, 0)
    for i in range(len(p)):
        f, l = wall(p[i], p[(i + 1) % len(p)]); low = (4.4, 6.7, 6.5, 3.6, 6.8, 6.6, 6.9, 5.8)[i]; tops = [(-l / 2, low), (-l * .1, low * r.uniform(.75, 1.05)), (l * .2, low * r.uniform(.8, 1.05)), (l / 2, low * r.uniform(.85, 1.02))]; o = torn(l, tops, i, 1.1 if B.fine(.4) else 3, .12); holes = []
        for y in (.0, 3.7):
            for x in np.arange(-l / 2 + 1.7, l / 2 - 1.2, 3.1):
                w, h = 1.9, 2.3 if y else 2.6; top = np.interp([x - w / 2, x + w / 2], [t[0] for t in tops], [t[1] for t in tops]).min() - .6
                if y + h < top and y + h < low - .5:
                    holes.append([(x - w / 2, y + .5), (x + w / 2, y + .5), (x + w / 2, y + h), (x - w / 2, y + h)])
        stand(B, f.move(z=-.12), o, .24, CONCRETE, holes, 'concrete')
        if B.fine(.3):
            B.box(f, -l / 2, l / 2, 3.25, 3.5, 0, .07, 'concrete', INSIDE)
    q = [tuple(v) for v in p]
    inner = [tuple(v) for v in grow(q, -.3)]; B.prism(inner, 3.2, 3.42, 'concrete', INSIDE); B.face(Frame((0, 0, 3.2), (1, 0, 0), (0, -1, 0)), [(x, -y) for x, y in inner[::-1]], (), 0, 'concrete', INSIDE)
    for x, y in ((8, -47), (14, -43), (20, -41), (26, -37), (31, -33), (24, -47), (29, -46)):
        B.prism([(x - .22, y - .22), (x + .22, y - .22), (x + .22, y + .22), (x - .22, y + .22)], 0, 3.2, 'concrete', CONCRETE)
    # A fallen half of the roof leans on the wall that stands.
    a = [np.array(v, float) for v in ((9, -45, 3.5), (18, -38.4, 3.5), (15.3, -34.9, .4), (6.3, -41.5, .4))]; B.quad(*[a[k] for k in (3, 2, 1, 0)], 'concrete', CONCRETE); B.quad(*[a[k] - (0, 0, .25) for k in (0, 1, 2, 3)], 'concrete', INSIDE)
    heap(B, (8, -39), 4, 2.4, .8, 60, 3, bars=30); heap(B, (22, -50.5), 3, 2, .6, 40, 4, bars=20); heap(B, (32, -28), 3, 1.6, .5, 30, 6, bars=12)


def build(B):
    pine(B); B.lathe((0, 0), [(3.2, 0), (3.2, .22), (2.9, .25), (0, .3)], B.round(32, 8), 'concrete', srgb('#8c867b'), smooth=False); hostel(B)
