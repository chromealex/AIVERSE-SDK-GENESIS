"""The hole in the ice of Lake Chebarkul on 15 February 2013: some 8 m across in ice 0.7 to 0.8 m thick (NHESS 17, 671, 2017); splinters of ice lay round it, the largest half a metre and more. The rim, the
splinters and the thin new ice are drawn by eye. Zero is the snow on the ice; the water is painted on, since the ground of the scene has no hole."""
import math

import numpy as np

from kit import srgb

ICE, WHITE, WATER = srgb('#a9c0c4'), srgb('#dfe5e8'), srgb('#0a2430')


def build(B):
    B.foot = .0; r = np.random.default_rng(15); n = B.round(72, 14); a = np.linspace(0, 2 * math.pi, n + 1); rag = lambda s, k: sum(k / (i + 1) * np.sin(a * (3 + 4 * i) + s * (i + 1.7)) for i in range(5 if B.fine(.1) else 2))
    R = 3.95 + rag(1, .16); L = .34      # the rim is heaped up so that the water lies below it
    B.grid(np.stack([np.stack([R * k * np.cos(a), R * k * np.sin(a), np.full(n + 1, .035)], -1) for k in (1.02, .5, .001)]), np.stack([np.stack([R * k * np.cos(a), R * k * np.sin(a)], -1) for k in (1.02, .5, .001)]), 'cast', WATER, True, 1.)
    rows = [(R, .03, ICE), (R + .03 + .03 * np.sin(a * 23), .15, ICE), (R + .02, .30 + .05 * np.sin(a * 11), ICE), (R + .35, L + .07 * np.sin(a * 7 + 1), WHITE), (R + 1.1 + rag(3, .25), .2 + .05 * np.sin(a * 9), WHITE), (R + 2.4 + rag(5, .4), .06, WHITE), (R + 3.6 + rag(7, .5), -.05, WHITE)]
    P = np.stack([np.stack([q * np.cos(a), q * np.sin(a), np.broadcast_to(z, a.shape)], -1) for q, z, _ in rows]); C = np.stack([np.broadcast_to(c, (n + 1, 3)) for *_, c in rows]); U = np.stack(np.broadcast_arrays(a[None] * 4, np.linspace(0, 4, len(rows))[:, None]), -1); B.grid(P[::-1], U[::-1], 'cast', C[::-1], True, .8)
    for i in range(1500):      # splinters, thick near the hole
        u = r.random(); d = 4.15 + (r.random() ** 2.2) * 15; s = .05 + .62 * r.random() ** 5 * (1.2 if d < 8 else .6)
        if not B.fine(s * 1.2):
            continue
        t = r.random() * 6.283; z = max(0, .33 * (1 - (d - 4) / 3.6)); k = int(r.integers(4, 7)); w = np.sort(r.random(k)) * 6.283; q = np.stack([np.cos(w), np.sin(w) * r.uniform(.5, 1), np.zeros(k)], 1) * s * r.uniform(.7, 1, (k, 1)); h = min(s * r.uniform(.18, .55), .4)
        tilt, turn = r.normal(0, .5), r.random() * 6.283; M = np.array([[1, 0, 0], [0, math.cos(tilt), -math.sin(tilt)], [0, math.sin(tilt), math.cos(tilt)]]); T = np.array([[math.cos(turn), -math.sin(turn), 0], [math.sin(turn), math.cos(turn), 0], [0, 0, 1]]); at = np.array([d * math.cos(t), d * math.sin(t), z + h * .4])
        lo, hi = ((q * c + (0, 0, z0)) @ (T @ M).T + at for c, z0 in ((1, -h / 2), (.86, h / 2))); c = np.array(ICE) * (1 - u * .6) + np.array(WHITE) * u * .6
        for j in range(k):
            m = (j + 1) % k; B.quad(lo[j], lo[m], hi[m], hi[j], 'cast', c, gloss=1.)
        for j in range(1, k - 1):
            B.quad(hi[0], hi[j], hi[j + 1], hi[j + 1] * .999 + hi[0] * .001, 'cast', np.array(WHITE), gloss=1.)
