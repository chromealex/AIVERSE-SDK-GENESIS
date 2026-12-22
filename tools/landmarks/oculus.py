"""The hall of the station at the World Trade Center: an oval of steel ribs that meet in a ridge and go on as two wings. x along the ridge to the
south-east; plan from the map, 107 by 35 m, wings 51 m high; the bend of the ribs by eye after photographs."""
import math

import numpy as np

from facade import PANE
from kit import srgb

WHITE, GLASS = srgb('#b9bbb8'), srgb('#8fa0aa'); A, W = 53.5, 17.6
FAR = True
oval = lambda u: W * math.sqrt(max(1 - (u / A) ** 2, 0))
ridge = lambda u: 29.5 - 15.5 * (u / A) ** 2 - 3 * abs(u / A) ** 6
gap = lambda u: .25 + 1.5 * max(1 - (u / (A * .86)) ** 2, 0)


def rib(u, t, inside=0.):
    """A point of the body over station u: t 0 on the ground, 1 at the ridge."""
    b, g = oval(u) - inside, gap(u); a = t * math.pi / 2; return np.array([u, g + (b - g) * math.cos(a) ** .74, (ridge(u) - inside) * math.sin(a) ** .92])


def wing(u):
    """Tip of the wing's rafter seen from its root: along, outwards, up."""
    s = max(math.cos(math.pi / 2 * min(abs(u - 4) / 56, 1)), 0) ** .6; return np.array([-.10 * (u - 4) * s - 3 * s, 25.5 * s, 22 * s])


def build(B):
    n = {0: 56, 1: 56, 2: 56, 3: 28}.get(B.detail, 14); m = {0: 14, 1: 9, 2: 6, 3: 4}.get(B.detail, 3); U = np.linspace(-A * .985, A * .985, n + 1); wide = .34 * (56 / n) ** .6
    for side in (1, -1):
        turn = np.array([1, side, 1.]); T = np.linspace(0, 1, m + 1)
        # Glass and steel plates between the ribs; towards the ends the skin closes.
        V = np.linspace(-A * .999, A * .999, (n if B.detail < 3 else 14) + 1); P = np.stack([[rib(u, t, .75) * turn for t in T] for u in V], 1); P = P if side < 0 else P[:, ::-1]
        end = np.abs(P[..., 0]) > A * .80; col = np.where(end[..., None], WHITE, GLASS); q = np.stack([P[..., 0] * .03, P[..., 2] * .03], -1)
        for j in range(P.shape[1] - 1):
            solid = end[0, j] and end[0, j + 1]; B.grid(P[:, j:j + 2], q[:, j:j + 2], 'paint' if solid else 'glass', WHITE if solid else GLASS, B.detail > 2)
        for u in U:
            R = [rib(u, t) for t in T]; root, tip = R[-1], R[-1] + wing(u); s = np.linalg.norm(tip - root)
            for a, b, t in zip(R, R[1:], T):      # flat bars on edge
                x = np.array([wide / 2, 0, 0]); d = b - a; o = np.cross((1, 0, 0), d); o /= max(np.linalg.norm(o), 1e-9); o = o if o[1] > 0 or o[2] > 0 else -o; w0 = .95 - .35 * t; bar(B, (a - o * w0) * turn, (a + o * .1) * turn, (b + o * .1) * turn, (b - o * (w0 - .35 / m)) * turn, x)
            if s > 2:      # the rafter: deep at the root, a blade at its tip, bent a little upwards
                k = {0: 7, 1: 5, 2: 3}.get(B.detail, 2); f = np.linspace(0, 1, k + 1); L = [root + (tip - root) * v + np.array([0, 0, -2.6 * math.sin(math.pi * v)]) for v in f]; h = [1.25 * (1 - v) ** .8 + .16 for v in f]
                for i in range(k):
                    d = L[i + 1] - L[i]; o = np.cross((1, 0, 0), d); o /= np.linalg.norm(o); o = o if o[2] > 0 else -o; bar(B, (L[i] - o * h[i]) * turn, (L[i] + o * .1) * turn, (L[i + 1] + o * .1) * turn, (L[i + 1] - o * h[i + 1]) * turn, np.array([wide / 2 * (1 - .4 * f[i]), 0, 0]))
        # The beam that carries the wing along the ridge, thin sheets between the first metres of the rafters.
        S = np.linspace(-A * .97, A * .97, {0: 60, 1: 40, 2: 24}.get(B.detail, 12) + 1); top = [rib(u, 1) * turn + (0, 0, .05) for u in S]
        for a, b, u, v in zip(top, top[1:], S, S[1:]):
            B.beam(a, b, 1.1, 1.3, 'paint', WHITE); c, d = (rib(k, 1) + wing(k) * .20 + (0, 0, -.9) for k in (u, v)); quad2(B, a, b, d * turn, c * turn)
    # The opening of the ridge under glass; doors at both ends.
    S = np.linspace(-A * .84, A * .84, 24 if B.detail < 3 else 6)
    for u, v in zip(S, S[1:]):
        B.quad((u, -gap(u), ridge(u) - .4), (v, -gap(v), ridge(v) - .4), (v, gap(v), ridge(v) - .4), (u, gap(u), ridge(u) - .4), 'glass', GLASS, [(0, 0), (.03, 0), (.03, .03), (0, .03)])
    for s in (1, -1):
        x = s * (A - 1.2); w = 4.6; q = [(x, -w * s, 0), (x, w * s, 0), (x, w * s, 4.2), (x, -w * s, 4.2)]; B.quad(*q, 'glass', PANE, [(0, 0), (.03, 0), (.03, .03), (0, .03)])
        B.beam((x, -w - .3, 4.5), (x, w + .3, 4.5), 1.6, .7, 'paint', WHITE)
        for k in np.linspace(-w, w, 7 if B.fine(.2) else 3):
            B.beam((x + s * .05, k, 0), (x + s * .05, k, 4.2), .12, .12, 'paint', WHITE)
        for k in (-1, 1):      # the ends of the shell run out as two feet
            B.beam((x - s * 2, k * (w + .4), 4.4), (x + s * .2, k * (w + 1.6), 0), 1.1, 1.1, 'paint', WHITE)


def quad2(B, a, b, c, d):
    B.quad(a, b, c, d, 'paint', WHITE)


def bar(B, a, b, c, d, x):
    """A plate on edge with corners a b c d and the thickness 2x."""
    n = np.cross(b - a, d - a); flip = np.dot(n, x) < 0; r = (a, b, c, d) if not flip else (d, c, b, a)
    B.quad(*(p + x for p in r), 'paint', WHITE); B.quad(*(p - x for p in r[::-1]), 'paint', WHITE)
    for p, q in ((b, c), (d, a)):
        k = (p - x, p + x, q + x, q - x); m = (a + b + c + d) / 4; k = k if np.dot(np.cross(k[2] - k[0], k[3] - k[1]), (p + q) / 2 - m) > 0 else k[::-1]; B.quad(*k, 'paint', WHITE)
