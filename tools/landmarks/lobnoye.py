"""Lobnoye Mesto, the Place of Skulls (Kazakov, 1786) before Saint Basil's: a round platform of white stone, eleven steps up to an iron gate. Metres, x east, y north."""
import math

import numpy as np

from kit import Frame, arc, rect, srgb

STONE, OLD, IRON = srgb('#a9a498'), srgb('#8f8a80'), srgb('#23262a')


def build(B):
    B.foot = 2.; n = B.round(64, 16); R = 6.55; gate = math.radians(148); half = .17
    t = np.linspace(gate + half, gate + 2 * math.pi - half, n); r = np.random.default_rng(3)
    # The wall with its foot and coping, open at the gate; each block of its own tone.
    prof = [(R + .42, 0), (R + .42, .5), (R + .25, .62), (R + .06, .72), (R + .06, 2.55), (R + .22, 2.62), (R + .24, 2.86), (R + .1, 2.95), (R - .5, 2.95), (R - .52, 2.85), (R - .42, 2.6), (R - .42, 1.7)]
    B.lathe((0, 0), [(R + .05, .7), (R + .05, 2.56)], n, 'ashlar', tuple(np.multiply(OLD, .6))) if B.fine(.12) else None
    q = np.array(prof); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))]); P = np.stack([q[:, None, 0] * np.cos(t), q[:, None, 0] * np.sin(t), np.broadcast_to(q[:, None, 1], (len(q), n))], -1); U = np.stack(np.broadcast_arrays((t * R)[None], s[:, None]), -1); B.grid(P, U, 'ashlar', STONE, False)
    if B.fine(.12):      # courses of blocks standing out a little
        for i in range(3):
            z0 = .74 + i * .605; m = 26; w = (2 * math.pi - 2 * half) / m
            for k in range(m):
                a = gate + half + (k + (.5 if i & 1 else 0)) * w; b = min(a + w, gate + 2 * math.pi - half); c = np.multiply(STONE, math.exp(r.normal(0, .09))); u = np.linspace(a + .002, b - .002, 5); X = np.stack([np.stack([(R + .075) * np.cos(u), (R + .075) * np.sin(u), np.full(5, z)], -1) for z in (z0, z0 + .59)]); B.grid(X, np.stack(np.broadcast_arrays((u * R)[None], np.array([[z0], [z0 + .59]])), -1), 'ashlar', c)
    B.face(Frame((0, 0, 1.7), (1, 0, 0), (0, 1, 0)), arc(R - .4, 0, 2 * math.pi, n)[:-1], (), 0, 'ashlar', OLD)
    B.lathe((0, 0), [(1.75, 1.7), (1.75, 1.95), (1.5, 1.97), (1.5, 2.35), (1.62, 2.4), (1.62, 2.55), (0, 2.56)], B.round(32, 10), 'ashlar', STONE)      # the round stone in the middle
    # Steps between cheeks out to the gate.
    f = Frame((R * math.cos(gate), R * math.sin(gate), 0), (-math.sin(gate), math.cos(gate), 0), (0, 0, 1), (math.cos(gate), math.sin(gate), 0)); w = 1.08; m = 10
    for k in range(m):
        x = [f(-w, 0, .3 + 3.2 - .32 * k), f(w, 0, .3 + 3.2 - .32 * k), f(w, 0, -.5), f(-w, 0, -.5)]; q = [tuple(v[:2]) for v in x]; a = sum(q[i][0] * q[(i + 1) % 4][1] - q[(i + 1) % 4][0] * q[i][1] for i in range(4)); B.prism(q if a > 0 else q[::-1], 0, 1.7 * (k + 1) / m, 'ashlar', STONE if k & 1 else OLD)
    for s in (-1, 1):
        q = [tuple(f(u, 0, z)[:2]) for u, z in ((s * w, -.5), (s * (w + .42), -.5), (s * (w + .42), 3.9), (s * w, 3.9))]; a = sum(q[i][0] * q[(i + 1) % 4][1] - q[(i + 1) % 4][0] * q[i][1] for i in range(4)); q = q if a > 0 else q[::-1]; B.prism(q, 0, 1.15, 'ashlar', STONE); B.moulding(q, [(0, 1.15), (.07, 1.17), (.07, 1.32), (0, 1.36), (-.2, 1.37)], 'ashlar', STONE)
        q = [tuple(f(u, 0, z)[:2]) for u, z in ((s * w, -.55), (s * (w + .62), -.55), (s * (w + .62), .3), (s * w, .3))]; a = sum(q[i][0] * q[(i + 1) % 4][1] - q[(i + 1) % 4][0] * q[i][1] for i in range(4)); q = q if a > 0 else q[::-1]; B.prism(q, 0, 3.15, 'ashlar', STONE); B.moulding(q, [(0, 3.1), (.1, 3.16), (.1, 3.34), (0, 3.4), (-.3, 3.55)], 'ashlar', STONE)
    if B.fine(.05):      # the iron gate
        g = f.move(0, 1.7, .05)
        for x in np.linspace(-w + .06, w - .06, 17):
            B.beam(g(x, .08), g(x, 1.55 + .25 * math.cos(x / w * 1.5)), .025, .025, 'iron', IRON)
        for y in (.1, .75, 1.45):
            B.beam(g(-w, y), g(w, y), .04, .03, 'iron', IRON)
        for x in (-.6, .6):
            B.tube([g(x + .2 * math.cos(a), 1.1 + .2 * math.sin(a), .02) for a in np.linspace(0, 2 * math.pi, 17)], .012, 5, 'iron', IRON)
