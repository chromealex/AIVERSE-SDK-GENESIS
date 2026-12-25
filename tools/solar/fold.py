#!/usr/bin/env python3
"""Lays the skin of a body that hangs over itself out on a ball.

    pip install numpy scipy bpy
    python3 tools/solar/fold.py --celestia CONTENT --pds OBJ [--out examples/solar] [id ...]

The viewer covers a body with square tiles of a cube. On most bodies the place of a tile is a direction from the middle, with one
height in it. The neck of comet 67P, the seam of Arrokoth and the hollows of Itokawa are met two or three times by one line from the
middle: one height cannot tell them, and the ground there was drawn as a fan of streaks. For these bodies every point of the mesh
gets a place of its own on the unit ball, so that no two triangles share one and all are stretched as little as possible.

Appends to shape.bin (tools/solar/rocks.py) uint16 x, y, z per vertex: its place on the ball, 0..65535 for -1..1. Whoever does not
know of them reads the file as before.

First the mean curvature flow of Kazhdan, Solomon and Ben-Chen (2012), which rounds a closed surface into a ball without folds, then
descent of the symmetric Dirichlet energy, which is infinite for a triangle that turns over.
"""
import argparse, pathlib, struct, sys
import numpy as np
import scipy.sparse as sp
from scipy.sparse.linalg import splu

BODIES = {"churyumov-gerasimenko": 104200, "itokawa": 49152, "arrokoth": 120000, "toutatis": 39996, "eros": 49152, "ida": 32040,
          "halley": 52000, "borrelly": 52000, "wild-2": 52000, "hartley-2": 52000, "selam": 31616, "donaldjohanson": 52000, "torifune": 49928}      # triangles


def laplacian(p, f, stiff=1.):
    """Cotangent weights, times those of the triangles, and the area of every vertex."""
    n = len(p); I, J, W = [], [], []; area = np.zeros(n)
    for k in range(3):
        a, b, c = f[:, k], f[:, (k + 1) % 3], f[:, (k + 2) % 3]; u, v = p[a] - p[c], p[b] - p[c]
        x = np.linalg.norm(np.cross(u, v), axis=1); w = np.clip((u * v).sum(1) / np.maximum(x, 1e-300), -20, 20) / 2
        I += [a, b]; J += [b, a]; w = w * stiff; W += [w, w]; area += np.bincount(c, x / 6, n)
    W = sp.csc_matrix((np.concatenate(W), (np.concatenate(I), np.concatenate(J))), (n, n))
    return sp.diags(np.asarray(W.sum(1)).ravel()) - W, area


def turned(p, f):
    a, b, c = p[f[:, 0]], p[f[:, 1]], p[f[:, 2]]; return (np.cross(a, b) * c).sum(1)


def flow(v, f, steps=60):
    """A place on the ball for every vertex, conformal."""
    L, _ = laplacian(v, f); p = v.copy()
    for i in range(steps):
        _, m = laplacian(p, f); p = p / np.sqrt(m.sum()); m = m / m.sum(); M = sp.diags(m)
        p = splu(sp.csc_matrix(M + 2e-3 * L)).solve(m[:, None] * p); _, m = laplacian(p, f); p -= (p * m[:, None]).sum(0) / m.sum()
    return p / np.linalg.norm(p, axis=1, keepdims=True)


def untangle(p, f):
    """What little has turned over is combed by the mean of the neighbours, which lets nothing lie on anything else."""
    n = len(p); I = np.concatenate([f[:, 0], f[:, 1], f[:, 2]]); J = np.concatenate([f[:, 1], f[:, 2], f[:, 0]]); A = sp.csr_matrix((np.ones(2 * len(I)), (np.concatenate([I, J]), np.concatenate([J, I]))), (n, n)); A.data[:] = 1; A = sp.diags(1 / np.asarray(A.sum(1)).ravel()) @ A
    for i in range(400):
        bad = turned(p, f) <= 1e-12
        if not bad.any(): break
        near = np.zeros(n); near[f[bad].ravel()] = 1
        for _ in range(2 + i // 40): near = (A @ near > 0).astype(float)
        for _ in range(10): q = A @ p; q /= np.linalg.norm(q, axis=1, keepdims=True); p = np.where(near[:, None] > 0, q, p)
    return p


def middle(p, area):
    """Moves the points over the ball without folds (a Moebius map) until the body's area is balanced round its middle."""
    for _ in range(200):
        c = (p * area[:, None]).sum(0) / area.sum(); l = np.linalg.norm(c)
        if l < 1e-4: break
        c = -c * .5; d = p + c; p = (1 - c @ c) * d / (d * d).sum(1)[:, None] + c; p /= np.linalg.norm(p, axis=1, keepdims=True)
    return p


class Stretch:
    """Symmetric Dirichlet energy of the map from the ball to the body; 4 where nothing is stretched."""
    def __init__(self, v, f, power):
        self.f, self.n, self.power = f, len(v), power
        u, w = v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]; self.area = np.linalg.norm(np.cross(u, w), axis=1) / 2; k = 4 * np.pi / self.area.sum(); self.area /= self.area.sum()
        self.g = np.array([(u * u).sum(1), (u * w).sum(1), (w * w).sum(1)]) * k; d = np.maximum(self.g[0] * self.g[2] - self.g[1] ** 2, 1e-30); self.i = np.array([self.g[2], -self.g[1], self.g[0]]) / d

    def each(self, p):
        f = self.f; e, h = p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]; a, b, c = (e * e).sum(1), (e * h).sum(1), (h * h).sum(1); d = a * c - b * b
        q = np.array([c, -b, a]) / d; g, i = self.g, self.i
        return e, h, q, g[0] * q[0] + 2 * g[1] * q[1] + g[2] * q[2] + a * i[0] + 2 * b * i[1] + c * i[2]

    def __call__(self, x, slope=True):
        r = np.linalg.norm(x, axis=1, keepdims=True); p = x / r
        if (turned(p, self.f) <= 0).any(): return np.inf, None
        e, h, q, s = self.each(p); value = float((self.area * (s / 4) ** self.power).sum())
        if not slope: return value, None
        k = self.area * self.power * (s / 4) ** (self.power - 1) / 4; g, i = self.g, self.i
        # d(tr(G Q)) = -Q G Q for Q the inverse of the ball's own Gram matrix
        m = [i[0] - (q[0] * q[0] * g[0] + 2 * q[0] * q[1] * g[1] + q[1] * q[1] * g[2]), i[1] - (q[0] * q[1] * g[0] + (q[0] * q[2] + q[1] * q[1]) * g[1] + q[1] * q[2] * g[2]), i[2] - (q[1] * q[1] * g[0] + 2 * q[1] * q[2] * g[1] + q[2] * q[2] * g[2])]
        de = 2 * k[:, None] * (m[0][:, None] * e + m[1][:, None] * h); dh = 2 * k[:, None] * (m[1][:, None] * e + m[2][:, None] * h); o = np.zeros((self.n, 3)); f = self.f
        for a in range(3): o[:, a] = np.bincount(f[:, 1], de[:, a], self.n) + np.bincount(f[:, 2], dh[:, a], self.n) - np.bincount(f[:, 0], de[:, a] + dh[:, a], self.n)
        return value, o - p * (o * p).sum(1, keepdims=True)


def ease(v, f, p, power, rounds, inner=20):
    s = Stretch(v, f, power); y, g = s(p)
    for r in range(rounds):
        # Stiff where a triangle is about to turn over, or that one alone would hold up all the others.
        e = s.each(p)[3] / 4; L, m = laplacian(p, f, np.minimum(e ** power, 1e6)); solve = splu(sp.csc_matrix(L + sp.diags(m) * .5)).solve; old, begun = [], y
        for _ in range(inner):
            d = g.copy(); al = []
            for ds, dg, k in reversed(old): a = k * (ds * d).sum(); al.append(a); d -= a * dg
            d = solve(d)
            if old: ds, dg, k = old[-1]; d *= 1 / (k * (dg * solve(dg)).sum())
            for (ds, dg, k), a in zip(old, reversed(al)): d += ds * (a - k * (dg * d).sum())
            t, fall = 1., (d * g).sum()
            if fall <= 0: old = []; continue
            if not old: t = min(1, .05 / np.abs(d).max())
            while t > 1e-9:
                q = p - t * d; z, _ = s(q, False)
                if z <= y - 1e-4 * t * fall: break
                t *= .5
            else:
                if not old: break
                old = []; continue
            q /= np.linalg.norm(q, axis=1, keepdims=True); z, h = s(q); ds, dg = q - p, h - g; k = (ds * dg).sum()
            if k > 0: old = old[-7:] + [(ds, dg, 1 / k)]
            p, y, g = q, z, h
        print("  power %g round %d: %.4f" % (power, r, y), flush=True)
        if begun - y < 1e-3 * y: break
    return p


def lay(v, f):
    """Places on the ball for a closed mesh without handles."""
    edges = len(np.unique(np.sort(np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), 1), axis=0)); assert len(v) - edges + len(f) == 2, "not a ball"
    _, area = laplacian(v, f); p = flow(v, f); print("  turned over after the flow:", int((turned(p, f) <= 0).sum()), end="", flush=True); p = untangle(p, f); print(", after the comb:", int((turned(p, f) <= 0).sum()), flush=True)
    p = middle(p, area); assert (turned(p, f) > 0).all()
    p = ease(v, f, p, 1, 12); p = ease(v, f, p, 3, 10)
    # As close to the plain directions as a turn of the whole ball allows.
    u, _, w = np.linalg.svd((p * area[:, None]).T @ (v / np.linalg.norm(v, axis=1, keepdims=True))); return p @ (u @ np.diag([1, 1, np.sign(np.linalg.det(u @ w))]) @ w)


def told(v, f, p):
    s = Stretch(v, f, 1); e, h, q, t = s.each(p); g = s.g; tr = g[0] * q[0] + 2 * g[1] * q[1] + g[2] * q[2]; det = (g[0] * g[2] - g[1] ** 2) * (q[0] * q[2] - q[1] ** 2)
    big = np.sqrt((tr + np.sqrt(np.maximum(tr * tr - 4 * det, 0))) / 2); small = np.sqrt(det) / big; o = np.argsort(big); c = np.cumsum(s.area[o])
    print("  turned over %d; long side: median %.2f, 99%% %.2f, most %.2f; least short side %.2f" % ((turned(p, f) <= 0).sum(), big[o][np.searchsorted(c, .5)], big[o][np.searchsorted(c, .99)], big.max(), small.min()), flush=True)


def one(v, f, voxel=.014):
    """Two bodies that lean on each other as one skin."""
    import rocks
    o = rocks.mesh("two", v, f); rocks.apply(o, "REMESH", mode="VOXEL", voxel_size=voxel); rocks.apply(o, "SMOOTH", factor=.5, iterations=2); rocks.apply(o, "TRIANGULATE")
    import bpy; a = np.array([x.co[:] for x in o.data.vertices]); t = np.array([x.vertices[:] for x in o.data.polygons]); bpy.data.objects.remove(o); return a, t


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); a.add_argument("--celestia", type=pathlib.Path, required=True); a.add_argument("--pds", type=pathlib.Path); a.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); a.add_argument("ids", nargs="*"); a = a.parse_args()
    sys.path.insert(0, str(pathlib.Path(__file__).parent)); import bpy, rocks
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for i in a.ids or BODIES:
        print(i, flush=True); (v, f), _ = rocks.model(i, a)
        if i == "arrokoth": v, f, _ = rocks.clean(v, f, 200000); v, f = one(v, f)
        v, f, sky = rocks.clean(v, f, BODIES[i], rocks.last(i), rocks.BODIES[i].get("voxel", 0)); b = rocks.pack(v, f, sky); n, t = struct.unpack("<2I", b[:8]); v = np.frombuffer(b, "<u2", n * 3, 8).reshape(-1, 3) / 32767.5 - 1; f = np.frombuffer(b, "<u2", t * 3, 8 + n * 7 + n % 2).reshape(-1, 3).astype(np.int64)
        p = lay(v, f); q = np.round((p + 1) * 32767.5).astype("<u2"); told(v, f, q / 32767.5 - 1); (a.out / i / "shape.bin").write_bytes(b + q.tobytes()); print("  points", n, "triangles", t, flush=True)


if __name__ == "__main__":
    main()
