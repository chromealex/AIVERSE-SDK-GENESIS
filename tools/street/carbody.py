"""The shell of a car as a distance field: two silhouettes, two plans, a tumblehome. Metres, x forward, y left, z up, the road at z=0.

A field is asked at |y|. From it come the mesh, its normals, and the pictures of the shell: every texel is a ray that hits the field, so a door gap or a lamp
is drawn where it lies on the body, whatever chart shows it.
"""
import numpy as np
from scipy.ndimage import map_coordinates, spline_filter

STEP = .01


def rounded(points, steps=10):
    """A closed outline of (x, z, how far from the corner the bend begins)."""
    p = np.array([q[:2] for q in points], float)
    bend = [q[2] if len(q) > 2 else 0. for q in points]
    n, out = len(p), []
    for i in range(n):
        a, b, c = p[i - 1], p[i], p[(i + 1) % n]
        la, lc = np.linalg.norm(a - b), np.linalg.norm(c - b)
        if bend[i] <= 0:
            out.append(b[None])
            continue
        u, v = b + (a - b) / la * min(bend[i], la * .5), b + (c - b) / lc * min(bend[i], lc * .5)
        t = np.linspace(0, 1, steps)[:, None]
        s = t * t * t * (t * (t * 6 - 15) + 10)
        out.append((u + (b - u) * t * (2 - t)) * (1 - s) + (v + (b - v) * (1 - t) * (1 + t)) * s)
    return np.vstack(out)


def outline(poly, x, y):
    """Signed distance to a closed outline, negative inside."""
    x, y = np.asarray(x, float), np.asarray(y, float)
    d, inside = np.full(x.shape, 1e9), np.zeros(x.shape, bool)
    for a, b in zip(poly, np.roll(poly, -1, 0)):
        e = b - a
        l = e @ e
        if l < 1e-14:
            continue
        t = np.clip(((x - a[0]) * e[0] + (y - a[1]) * e[1]) / l, 0, 1)
        d = np.minimum(d, (x - a[0] - e[0] * t) ** 2 + (y - a[1] - e[1] * t) ** 2)
        if a[1] != b[1]:
            inside ^= ((a[1] > y) != (b[1] > y)) & (x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0])
    return np.where(inside, -1, 1) * np.sqrt(d)


def along(line, x, y):
    """Distance to an open line of points."""
    d = np.full(np.shape(x), 1e9)
    line = np.asarray(line, float)
    for a, b in zip(line[:-1], line[1:]):
        e = b - a
        t = np.clip(((x - a[0]) * e[0] + (y - a[1]) * e[1]) / max(e @ e, 1e-12), 0, 1)
        d = np.minimum(d, np.hypot(x - a[0] - e[0] * t, y - a[1] - e[1] * t))
    return d


class Sheet:
    """An outline on a grid with a smooth interpolant."""
    def __init__(self, poly, pad=.35):
        self.lo = poly.min(0) - pad
        n = np.ceil((poly.max(0) + pad - self.lo) / STEP).astype(int) + 1
        x, y = np.meshgrid(self.lo[0] + np.arange(n[0]) * STEP, self.lo[1] + np.arange(n[1]) * STEP, indexing='ij')
        self.c = spline_filter(outline(poly, x, y).astype(np.float32), order=3).astype(np.float32)

    def __call__(self, x, y):
        return map_coordinates(self.c, [(x - self.lo[0]) / STEP, (y - self.lo[1]) / STEP], order=3, prefilter=False, mode='nearest')


def cut(a, b, r):
    """Both at once, the edge between them rounded."""
    u, v = np.maximum(a + r, 0), np.maximum(b + r, 0)
    return np.where((u > 0) & (v > 0), np.hypot(u, v) - r, np.maximum(a, b))


def melt(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


class Shell:
    def __init__(self, s):
        self.s = s
        self.low, self.cab = Sheet(rounded(s['low'])), Sheet(rounded(s['cabin']))
        half = s['plan']
        self.plan = Sheet(rounded([(x, y, r) for x, y, r in half] + [(x, -y, r) for x, y, r in reversed(half) if y > 1e-6]))
        self.belt, self.half, self.lean = s['belt'], s['cabinHalf'], np.tan(np.radians(s.get('lean', 19)))
        self.mid = s.get('middle', -.3)

    def side(self, x, z):
        """How far the flank stands in from the widest line at a height."""
        s = self.s
        t = np.interp(z, [.15, .22, .36, .52, .70, .86, 1.0, 1.2, 1.6, 2.4], s.get('tumble', [.10, .055, .022, .010, 0, .008, .035, .08, .14, .2]))
        c = s.get('crease')
        if c is not None:       # a line pressed into the flank, sharp above and soft below
            zc = np.interp(x, [c[0][0], c[1][0]], [c[0][1], c[1][1]])
            u = (z - zc) / .16
            fade = np.clip((x - c[0][0]) / .4 + .5, 0, 1) * np.clip((c[1][0] - x) / .5 + .5, 0, 1)
            t = t + fade * c[2] * np.where(u > 0, np.exp(-(u * 2.2) ** 2) * 1., np.exp(-(u * 1.1) ** 2)) * np.clip(1 - np.exp(-np.abs(u) * 9), 0, 1)
        for ax in s['axles']:
            q = np.hypot(x - ax, z - s['wheel'][0])
            t = t - s.get('flare', .018) * np.exp(-((q - s['arch']) / .085) ** 2) * (z > .1)
        return t

    def cabin_half(self, x, z):
        return self.half - self.lean * np.maximum(z - self.belt, -.05) - self.s.get('taper', .05) * np.clip((self.mid - x) / 1.4, 0, 1.3) ** 2 - .03 * np.clip((x - self.mid) / 1.2, 0, 1.2) ** 2

    def cabin_x(self, x, y):
        k = np.clip((x - self.mid) / .5, -1, 1)
        return x + self.s.get('bow', .22) * y * y * k

    def parts(self, p):
        x, y, z = p[..., 0], np.abs(p[..., 1]), p[..., 2]
        s = self.s
        a = self.low(x, z + s.get('crown', .075) * y * y * np.clip((z - .5) * 4, 0, 1))
        b = self.plan(x, y + self.side(x, z))
        c = self.cab(self.cabin_x(x, y), z + s.get('roofCrown', .10) * y * y)
        d = (y - self.cabin_half(x, z)) / np.hypot(1, self.lean)
        return cut(a, b, s.get('edge', .07)), cut(c, d, s.get('roofEdge', .06))

    def __call__(self, p):
        a, c = self.parts(p)
        return melt(a, c, self.s.get('join', .03))

    def slope(self, p, e=.004):
        g = np.stack([self(p + d) - self(p - d) for d in np.eye(3) * e], -1)
        return g / np.maximum(np.linalg.norm(g, axis=-1, keepdims=True), 1e-9)

    def settle(self, p, rounds=4):
        for _ in range(rounds):
            p = p - self.slope(p) * self(p)[..., None] * .9
        return p

    def hit(self, origin, way, far=3.2):
        """Where rays along one axis meet the shell; and which do."""
        t = np.zeros(origin.shape[0])
        for _ in range(36):
            t += np.clip(self(origin + way * t[:, None]), -.05, .6) * .85
        p = origin + way * t[:, None]
        return p, (np.abs(self(p)) < .01) & (t < far)

    def mesh(self, cell=.02):
        from skimage.measure import marching_cubes
        lo = np.array([min(q[0] for q in self.s['low']) - .06, -max(q[1] for q in self.s['plan']) - .08, .08])
        hi = np.array([max(q[0] for q in self.s['low']) + .06, -lo[1], max(q[1] for q in self.s['cabin']) + .06])
        n = np.ceil((hi - lo) / cell).astype(int) + 1
        g = np.stack(np.meshgrid(*[lo[i] + np.arange(n[i]) * cell for i in range(3)], indexing='ij'), -1)
        f = np.concatenate([self(q) for q in np.array_split(g, 12)])
        v, t, _, _ = marching_cubes(f.astype(np.float32), 0)
        return self.settle(v * cell + lo, 2), t[:, ::-1]
