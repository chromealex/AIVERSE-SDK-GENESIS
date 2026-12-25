"""Steel of the oil platforms: long tubes with their welds, boxes of stiffened plate, lattice, bundles of pipes."""
import math

import numpy as np

from fleet import stump, tangle  # noqa: F401
from yard import TAU, Yard, kit, sm, steps, wob, wrecks  # noqa: F401

from wooden import Wood


class Rig(Yard):
    life = Wood.life

    def tube(self, a, b, r, material="rust", sides=16, bow=0., worn=None, open_=False, r1=None, dent=.02):
        """A tube from a to b in lengths of at most two metres; `bow`: how far it has bent under its load."""
        a, b = np.asarray(a, float), np.asarray(b, float)
        long = np.linalg.norm(b - a)
        k = steps(0, 1, min(2.2, max(4 * r, 1.)) / long)
        d = (b - a) / long
        x = np.cross(d, [0, 1., 0] if abs(d[1]) < .9 else [1., 0, 0]); x /= np.linalg.norm(x)
        y = np.cross(x, d)
        t = np.linspace(0, TAU, sides + 1)
        c = a + k[:, None] * (b - a) + bow * np.sin(math.pi * k)[:, None] * (y * .8 + x * .6)
        rr = r + ((r1 or r) - r) * k[:, None]
        g = c[:, None] + (np.cos(t)[None, :, None] * x + np.sin(t)[None, :, None] * y) * rr[..., None]
        g += (g - c[:, None]) * (dent * wob(g, 5 * r + 1, 3))[..., None]
        self.sheet_(material, g[::-1], open_, worn=worn)
        for q in np.arange(3.2, long - 1, 6.1):
            i = min(len(k) - 1, int(round(q / long * (len(k) - 1))))
            self.sheet_(material, np.stack([c[i] + (g[i] - c[i]) * h + d * e for h, e in ((1, -.09), (1.02, 0), (1, .09))], 1), True, worn=worn)
        for i in (0, -1) if worn is None else (0,):
            self.sheet_("hole" if open_ else material, np.stack([g[i] + (d * .4 if i == 0 else -d * .4) * open_, c[i] + 0 * g[i] + (d * .4 if i == 0 else -d * .4) * open_], 1), True)
        return c

    def box(self, lo, hi, material, bulge=.05, worn=None, cell=1.8, ribs=0., skip=(), round_=0., seed=1):
        """Six plated walls between two corners, pushed in between their stiffeners. ribs: distance of stiffeners that stand out."""
        lo, hi = np.asarray(lo, float), np.asarray(hi, float)
        for a in range(3):
            for s in (0, 1):
                if (a, s) in skip:
                    continue
                u, v = [i for i in range(3) if i != a]
                U, V = steps(lo[u], hi[u], cell), steps(lo[v], hi[v], cell)

                def f(p, q, a=a, s=s, u=u, v=v):
                    p, q = np.broadcast_arrays(np.asarray(p, float), np.asarray(q, float))
                    g = np.zeros(p.shape + (3,))
                    g[..., a], g[..., u], g[..., v] = (lo, hi)[s][a], p, q
                    inner = np.minimum(np.minimum(p - lo[u], hi[u] - p), np.minimum(q - lo[v], hi[v] - q))
                    g[..., a] += (1 if s else -1) * bulge * wob(g, 5.3, seed + a + 3 * s) * np.clip(inner / 1.5, 0, 1)
                    if round_:                                                  # upright edges with a radius
                        r = round_
                        mid, half = (lo + hi) / 2, (hi - lo) / 2 - r
                        o = g - mid
                        q = np.maximum(np.abs(o) - half, 0) * [1, 0, 1]
                        n = np.linalg.norm(q, axis=-1)
                        k = np.where((q[..., 0] > 0) & (q[..., 2] > 0) & (n > r), r / np.maximum(n, 1e-9), 1)[..., None]
                        g = mid + np.where(q > 0, np.sign(o) * (half + q * k), o)
                    return g
                flip = (np.cross(np.eye(3)[u], np.eye(3)[v])[a] > 0) != bool(s)
                self.skin(material, f, U, V, flip, plated=a != 1, worn=worn)
                if ribs and a != 1:
                    w = u if u != 1 else v
                    for q in np.arange(lo[w] + ribs, hi[w] - .2, ribs):
                        y = steps(lo[1], hi[1], cell)
                        c = f(np.full(len(y), q), y) if u != 1 else f(y, np.full(len(y), q))
                        n = np.eye(3)[a] * (1 if s else -1)
                        self.sheet_(material, np.stack([c, c + n * .22], 1), True, worn=worn)

    def lattice(self, a, b, w0, w1, bays, r=.11, material="rust", worn=0.):
        """A mast of four legs between a and b."""
        a, b, R = np.asarray(a, float), np.asarray(b, float), self.rng
        d = (b - a) / np.linalg.norm(b - a)
        x = np.cross(d, [0, 1., 0] if abs(d[1]) < .9 else [1., 0, 0]); x /= np.linalg.norm(x)
        y = np.cross(x, d)
        k = np.linspace(0, 1, bays + 1)
        bent = np.cumsum(R.normal(0, .10, (bays + 1, 3)), 0) * w0 * .5
        P = [[a + (b - a) * q + bent[i] + (x * sx + y * sy) * (w0 + (w1 - w0) * q) / 2 for i, q in enumerate(k)] for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for j in range(4):
            for i in range(bays):
                if R.random() > worn * .4:
                    self.line(material, np.linspace(P[j][i], P[j][i + 1], 3), r, 7)
                for p, q in ((P[j][i], P[(j + 1) % 4][i]), (P[j][i], P[(j + 1) % 4][i + 1])):
                    if R.random() > worn:
                        m = (p + q) / 2 + R.normal(0, .06, 3) * w0 * .3
                        self.line(material, [p, m, q], r * .55, 5)
        self.beard(np.array(P[0]), 1.5, .7)
        return P

    def pipes(self, path, count, wide, r=(.12, .38), material=("rust", "iron", "hullgrey")):
        """A bundle that has gone down together, every pipe a little on its own way."""
        R, p = self.rng, np.asarray(path, float)
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        u = np.linspace(0, d[-1], max(8, int(d[-1] / 1.6)))
        c = np.stack([np.interp(u, d, p[:, i]) for i in range(3)], 1)
        for _ in range(4):
            c[1:-1] = (c[:-2] + 2 * c[1:-1] + c[2:]) / 4
        for _ in range(count):
            o = R.normal(0, wide, 3) * [1, .5, 1]
            way = c + o * np.linspace(.5, 1.6, len(c))[:, None] + .5 * wide * np.stack([wob(c + o, 19, 3), .5 * wob(c + o, 15, 5), wob(c + o, 17, 7)], 1)
            q = R.uniform(*r)
            way[:, 1] = np.maximum(way[:, 1], q * .5)
            i, j = int(R.integers(0, 3)), len(way) - int(R.integers(0, len(way) // 3))
            self.line(material[R.integers(len(material))], way[i:j], q, 9)
