"""One World Trade Center: 417 m to the roof, 541 m to the tip. The plan from the map: a square of 65 m, over the podium eight tall triangles turn it by 45 degrees."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, grow, rect, ring, srgb, wall

GLASS, STEEL = srgb('#5d7486'), srgb('#c9cdd0')
H = 32.6; Z0, Z1 = 56.7, 417.


FAR = True      # detail 4 is built, not collapsed


def tri(B, a, b, c):
    """A facet of glass: rows of floors, panes a metre and a half wide; each a hair out of true."""
    a, b, c = (np.asarray(v, float) for v in (a, b, c)); n = np.cross(b - a, c - a); n /= np.linalg.norm(n)
    m = 88 if B.fine(.3) else 22 if B.fine(1) else 6 if B.fine(4) else 1; r = np.random.default_rng(int(abs(a[0] * 7 + b[1] * 3 + c[2])))
    for i in range(m):
        t0, t1 = i / m, (i + 1) / m; p, q, s, e = a + (c - a) * t0, b + (c - b) * t0, b + (c - b) * t1, a + (c - a) * t1; l0 = np.linalg.norm(q - p); k = max(1, int(l0 / (1.52 if B.fine(.12) else 6 if B.fine(1) else 80)))
        u = np.arange(k + 1) / k; lo, hi = p + (q - p) * u[:, None], e + (s - e) * u[:, None]; P = np.stack([lo[:-1], lo[1:], hi[1:], hi[:-1]], 1).reshape(-1, 3); j = np.arange(k)[:, None] * 4; N = np.repeat(n + r.normal(0, .0022, (k, 3)), 4, 0); C = np.repeat(np.clip(np.asarray(GLASS) * np.exp(r.normal(0, .06, k))[:, None], 0, 1), 4, 0); B.add(P, N, np.tile([(0, 0), (.03, 0), (.03, .03), (0, .03)], (k, 1)), np.concatenate([j + (0, 1, 2), j + (0, 2, 3)], 1), 'glass', C)
        if B.fine(.12):
            d = (q - p) / max(l0, 1e-6); B.beam(p + n * .03, q + n * .03, .1, .12, 'gold', STEEL, up=n) if l0 > .5 else None
            w = [(lo[v] + n * .02, hi[v] + n * .02) for v in range(1, k)]
            for g, h in w:
                B.quad(g - d * .03, g + d * .03, h + d * .03, h - d * .03, 'gold', STEEL)


def build(B):
    base = [(-H, -H), (H, -H), (H, H), (-H, H)]; top = [(0, -H), (H, 0), (0, H), (-H, 0)]
    for i in range(4):
        f, l = wall(base[i], base[(i + 1) % 4]); door = rect(20, 16, 0, 0); B.face(f, rect(l, Z0), [door], 0, 'concrete', srgb('#9aa0a4')); B.sides(f, door, -.8, 0, 'gold', STEEL, True); B.face(f, door, (), -.8, 'glass', PANE)
        if B.fine(.3):      # fins of glass on the podium
            for x in np.arange(-l / 2 + .5, l / 2, 1.5):
                a = 16.6 if abs(x) < 10.6 else 1.; n = 14
                for y in np.linspace(a, Z0 - 3.4, n):
                    q = [f(x, y, .1), f(x + .9, y, .55), f(x + .9, y + 3.3, .55), f(x, y + 3.3, .1)]
                    for v in (q, [q[1], q[0], q[3], q[2]]):
                        B.quad(*v, 'glass', srgb('#8fa3ad'), [(0, 0), (.02, 0), (.02, .03), (0, .03)])
        tri(B, (*base[i], Z0), (*base[(i + 1) % 4], Z0), (*top[i], Z1)); t = top[i - 1]; tri_down(B, (*t, Z1), (*top[i], Z1), (*base[i], Z0))
        for a, b in (((*base[i], Z0), (*top[i], Z1)), ((*base[i], Z0), (*t, Z1))):
            B.beam(a, b, .35, .35, 'gold', STEEL)
    B.prism(top, Z1 - 1, Z1 + 3, 'glass', GLASS); B.face(Frame((0, 0, Z1), (1, 0, 0), (0, 1, 0)), top, (), 0, 'concrete', srgb('#83868a'))
    for z in (417, 421.5, 426, 430.5):      # the ring of the aerials
        B.lathe((0, 0), [(21.4, z), (22.2, z), (22.2, z + .9), (21.4, z + .9), (21.4, z)], B.round(48, 12), 'iron', STEEL)
    if B.fine(.3):
        for k in range(48):
            t = 2 * math.pi * k / 48; B.beam((21.8 * math.cos(t), 21.8 * math.sin(t), 417), (21.8 * math.cos(t), 21.8 * math.sin(t), 431), .25, .25, 'iron', STEEL)
        for k in range(8):
            t = 2 * math.pi * k / 8; B.beam((21.4 * math.cos(t), 21.4 * math.sin(t), 418), (1.3 * math.cos(t), 1.3 * math.sin(t), 455), .14, .14, 'iron', STEEL)
    B.lathe((0, 0), [(2.6, 417), (2.2, 432), (1.7, 450), (1.35, 480), (.95, 510), (.7, 530), (.9, 531), (.9, 536), (.3, 538), (.05, 541.3)], B.round(16, 6), 'iron', STEEL)
    if B.fine(.3):
        for z in np.arange(436, 530, 7.5):
            r = float(np.interp(z, [432, 450, 480, 510, 530], [2.2, 1.7, 1.35, .95, .7])); B.lathe((0, 0), [(r, z), (r + .5, z + .1), (r + .5, z + .4), (r, z + .5)], 16, 'gold', STEEL)


def tri_down(B, a, b, c):
    """The same standing on its tip c."""
    tri(B, b, a, c)
