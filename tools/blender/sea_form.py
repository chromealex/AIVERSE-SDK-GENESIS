"""Bodies grown as one skin for tools/blender/sea.py: limbs, head and trunk are sweeps (a path with two radii), joined with soft
fillets in a distance field and cut out by marching cubes. Every point of the skin knows its place on its sweep, so the picture
of the skin (uv), the share it bends (flex) and its part come out exact at every level of detail. Needs scikit-image.
"""
import math
import numpy as np
import bpy


def unit(v): return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


def smooth_path(p, n):  # Catmull-Rom through the points, n samples
    p = np.asarray(p, float)
    if len(p) < 3: return p[0] + (p[-1] - p[0]) * np.linspace(0, 1, n)[:, None]
    q = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]]); x = np.linspace(0, len(p) - 1, n); i = np.minimum(x.astype(int), len(p) - 2); t = (x - i)[:, None]; a, b, c, d = q[i], q[i + 1], q[i + 2], q[i + 3]
    return .5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t**2 + (3 * b - a - 3 * c + d) * t**3)


class Sweep:
    """path: k x 3; ra: radius to the side, rb: radius along `up`; numbers or lists spread evenly over the path.
    uv(a, b): a = angle from `up`, 0..1 over half the girth (both halves share the picture), b = place along the path."""
    def __init__(self, path, ra, rb=None, up=(0, 1, 0), uv=None, flex=(0, 0), kind=0, k=.02, n=14, cut=False, axis=None):
        self.p = smooth_path(path, n); at = np.linspace(0, 1, n); lay = lambda r: np.interp(at, np.linspace(0, 1, np.size(r)), np.atleast_1d(r)) if np.size(r) > 1 else np.full(n, float(np.ravel(r)[0]))
        self.ra = lay(ra); self.rb = lay(ra if rb is None else rb); t = unit(np.gradient(self.p, axis=0)); u = np.asarray(up, float) - t * (t @ np.asarray(up, float))[:, None]
        if np.linalg.norm(u, axis=1).min() < .05: x = np.array([1., 0, 0]) if abs(t[0, 0]) < .8 else np.array([0, 0, 1.]); u = x - t * (t @ x)[:, None]
        self.up = unit(u); self.uv, self.flex, self.kind, self.k, self.cut, self.axis = uv, flex, kind, k, cut, axis; r = np.maximum(self.ra, self.rb)[:, None]; self.lo, self.hi = (self.p - r).min(0), (self.p + r).max(0)

    def place(self, q):
        """Where along the path and at what angle a point lies: of one step to the next without jumps. axis: the body runs along it."""
        n = len(self.p) - 1
        if self.axis is not None:
            x = np.asarray(self.axis, float); a = self.p @ x; r = np.minimum(self.ra, self.rb); a = np.concatenate([[a[0] - r[0]], a, [a[-1] + r[-1]]]); t = np.clip((q @ x - a[0]) / (a[-1] - a[0]), 0, 1); at = np.interp(q @ x, a[1:-1], np.linspace(0, 1, n + 1))
        else:
            best = np.full(len(q), 1e9); t = np.zeros(len(q))
            for i in range(n): a = self.p[i]; ab = self.p[i + 1] - a; w = np.clip((q - a) @ ab / (ab @ ab), 0, 1); d = np.linalg.norm(q - a - w[:, None] * ab, axis=1); hit = d < best; best = np.where(hit, d, best); t = np.where(hit, (i + w) / n, t)
            at = t
        z = np.linspace(0, 1, n + 1); lay = lambda x: np.stack([np.interp(at, z, x[:, i]) for i in range(3)], -1); c, up, d = lay(self.p), lay(self.up), lay(unit(np.gradient(self.p, axis=0))); w = q - c; side = np.cross(d, up); return t, np.abs(np.arctan2((w * side).sum(1) / np.interp(at, z, self.ra), (w * up).sum(1) / np.interp(at, z, self.rb))) / math.pi

    def field(self, q, full=False):
        best = np.full(len(q), 1e9); n = len(self.p) - 1
        for i in range(n):
            a, b = self.p[i], self.p[i + 1]; ab = b - a; L = np.linalg.norm(ab) + 1e-12; d = ab / L; t = np.clip((q - a) @ d / L, 0, 1); w = q - a - t[:, None] * ab
            up = self.up[i] + (self.up[i + 1] - self.up[i]) * .5; up = unit(up - d * (up @ d)); side = np.cross(d, up); x, y, z = w @ side, w @ up, w @ d; ra = self.ra[i] + (self.ra[i + 1] - self.ra[i]) * t; rb = self.rb[i] + (self.rb[i + 1] - self.rb[i]) * t; rl = np.minimum(ra, rb)
            k0 = np.sqrt((x / ra)**2 + (y / rb)**2 + (z / rl)**2); k1 = np.sqrt((x / ra**2)**2 + (y / rb**2)**2 + (z / rl**2)**2); f = np.where(k0 < 1e-3, -rl, k0 * (k0 - 1) / (k1 + 1e-12)); hit = f < best; best = np.where(hit, f, best)
        return (best, *self.place(q)) if full else best


def smin(a, b, k):
    h = np.maximum(k - np.abs(a - b), 0) / k; return np.minimum(a, b) - h * h * k * .25


def grow(sweeps, cell, bump=None, relax=2):
    """The skin around all sweeps: vertices and triangles, about `cell` apart. bump(p) moves the surface outwards."""
    from skimage.measure import marching_cubes
    lo = np.min([s.lo for s in sweeps if not s.cut], 0) - 3 * cell; hi = np.max([s.hi for s in sweeps if not s.cut], 0) + 3 * cell; ax = [np.arange(a, b + cell, cell) for a, b in zip(lo, hi)]; D = np.full([len(a) for a in ax], 10 * cell, np.float32)
    for s in sweeps:
        reach = s.k + 3 * cell; sl = tuple(slice(max(0, int((s.lo[i] - reach - lo[i]) / cell)), max(1, int((s.hi[i] + reach - lo[i]) / cell) + 2)) for i in range(3)); g = np.stack(np.meshgrid(*[ax[i][sl[i]] for i in range(3)], indexing="ij"), -1); f = s.field(g.reshape(-1, 3)).reshape(g.shape[:3]); D[sl] = -smin(-D[sl], f, s.k) if s.cut else smin(D[sl], f, s.k)
    if bump is not None:
        near = np.abs(D) < 5 * cell; i = np.argwhere(near); D[near] -= bump(lo + i * cell)
    v, f, _, _ = marching_cubes(D, 0., spacing=(cell,) * 3); v = v + lo; f = f[:, ::-1]
    n = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]); c = v[f].mean(1)
    if (n * c).sum() < 0: f = f[:, ::-1]
    root = np.arange(len(v)); e = np.vstack([f[:, :2], f[:, 1:]])       # crumbs go
    while True:
        old = root.copy(); low = np.minimum(root[e[:, 0]], root[e[:, 1]]); np.minimum.at(root, e[:, 0], low); np.minimum.at(root, e[:, 1], low); root = root[root]
        if (old == root).all(): break
    keep = root == np.bincount(root).argmax(); new = np.cumsum(keep) - 1; return v[keep], new[f[keep[f[:, 0]]]]


def thin_out(v, f, triangles, relax=3):
    bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new("g"); me.from_pydata(v.tolist(), [], f.tolist()); ob = bpy.data.objects.new("g", me); bpy.context.collection.objects.link(ob)
    if relax: s = ob.modifiers.new("s", "SMOOTH"); s.iterations = relax; s.factor = .5
    if triangles < len(f): q = ob.modifiers.new("q", "DECIMATE"); q.ratio = triangles / len(f)
    e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); a = np.zeros(len(e.vertices) * 3); e.vertices.foreach_get("co", a); t = np.zeros(len(e.loop_triangles) * 3, np.int32); e.loop_triangles.foreach_get("vertices", t); return a.reshape(-1, 3), t.reshape(-1, 3)


def dress(m, v, f, sweeps):
    """Gives every point the picture, the flex and the part of the sweep it lies on, and adds the skin to the mesh m."""
    solid = [s for s in sweeps if not s.cut and s.uv]; got = [s.field(v, True) for s in solid]; own = np.argmin([g[0] for g in got], 0); tri = own[f]
    pick = np.where(tri[:, 1] == tri[:, 2], tri[:, 1], tri[:, 0])
    for i, s in enumerate(solid):
        g = f[pick == i]
        if not len(g): continue
        use, inv = np.unique(g, return_inverse=True); b, a = got[i][1][use], got[i][2][use]; uv = np.stack(s.uv(a, b), -1) if isinstance(s.uv(a, b), tuple) else s.uv(a, b); m.add(v[use], [tuple(q) for q in inv.reshape(-1, 3)], uv, np.interp(b, np.linspace(0, 1, len(s.flex)), s.flex), s.kind)


_kept = {}
def fuse(m, name, sweeps, cell, triangles, fine=1.0, bump=None, relax=3):
    if name not in _kept: _kept[name] = grow(sweeps, cell, bump)
    v, f = thin_out(*_kept[name], int(triangles * (1 if fine == 1 else fine**1.7)), relax); dress(m, v, f, sweeps); return m


def join_normals(p, n, half):
    """Points that lie on one another (seams of the picture) get one normal, unless they look apart (two sides of a sheet)."""
    key = np.round(p / half * 20000).astype(np.int64); _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.reshape(-1); s = np.zeros((inv.max() + 1, 3)); np.add.at(s, inv, n); s = unit(s)[inv]; ok = (s * n).sum(1) > .35; return np.where(ok[:, None], s, n)
