"""Wrecks on the sea floor for examples/places, modelled with Blender's bmesh (docs/places.md).

    pip install bpy numpy pillow
    python3 tools/places/wrecks.py [model ...]              # examples/places/models/<model>.glb
    python3 tools/places/wrecks.py --pictures [model ...]   # models/<model>.webp for the cards

Metres, +Y up, +Z towards the bow, y = 0 is the sea floor: what lies lower is buried. Length, beam, depth, the side a ship
lies on and the pieces it broke into follow the sources named in earth.json. The shape of the lines, the dents, the
rust and the place of every fitting are drawn: nobody has published a survey one could copy from.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math
import struct
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/reproduce/lunar/hardware")]
import kit  # noqa: E402

OUT = ROOT / "examples/places/models"
GROWN = ["clump"] * 8 + ["apron"] * 8 + ["cord"] * 5 + ["crust"] * 5 + ["lump"] * 4      # the order of the shapes in rusticles.bin of tools/places/rusticles.py
# name: (finish in examples/places/places.js, linear tint)
RUST, PAINT, PLANKS, TIMBER, METAL, BRONZE, HOLE, IRON, ROPE, DRIP, MUD, FRESH = range(10, 22)
kit.MATERIALS.update({
    "rust": (RUST, (.115, .052, .026)), "rustpale": (RUST, (.20, .105, .055)), "hullblack": (PAINT, (.030, .030, .032)), "hullred": (PAINT, (.17, .035, .025)),
    "hullwhite": (PAINT, (.46, .45, .41)), "hullblue": (PAINT, (.05, .09, .17)), "hullgrey": (PAINT, (.17, .185, .20)), "planks": (PLANKS, (.13, .095, .06)), "timber": (TIMBER, (.105, .062, .034)),
    "aluminium": (METAL, (.52, .54, .56)), "bronze": (BRONZE, (.20, .22, .13)), "hole": (HOLE, (.006, .007, .008)), "iron": (IRON, (.075, .040, .024)),
    "rope": (ROPE, (.10, .085, .06)), "drip": (DRIP, (.16, .075, .035)), "mud": (MUD, (.37, .32, .245)), "fresh": (FRESH, (.34, .115, .025))})
clip, sm = np.clip, lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))


def wob(p, wave, seed=0.):
    """Smooth noise between -1 and 1 made of a few crossed waves; p is (..., 3)."""
    k, out = 2 * math.pi / wave, 0
    for i in range(5):
        a = np.sin(np.array([1.7, 2.9, 4.1]) * (i + 1) + seed * (1.3 + i))
        out = out + np.sin((p @ (a / np.linalg.norm(a))) * k * (.7 + .28 * i) + seed * 5.1 + i * 2.3) * (1 - .12 * i)
    return out / 3


class Wreck(kit.Craft):
    def __init__(self, name):
        super().__init__(name)
        self.rng = np.random.default_rng(sum(map(ord, name)))
        self.grown = []     # [material, number of the shape, place, axes with their lengths]: drawn by the viewer from one set of shapes
        self.worn = {}      # material: 0 sound, 1 eaten away; the shader cuts ragged holes by it
        self.extra = {}     # material: metres above the keel along the side of a hull, 0 where there are no plates; the shader lays strakes and rivets by it

    # --- fast meshes: a bent sheet, a box, a bar ------------------------------
    def tris(self, material, pos, nrm, rise=None, worn=None):
        for table, new in ((self.extra, rise), (self.worn, worn)):
            if new is not None:
                have, old = sum(np.size(x) // 3 for x in self.parts.get(material, ([], []))[0]), table.get(material, np.zeros(0))
                table[material] = np.concatenate([old, np.zeros(have - len(old)), new])
        m = np.array(self.frame)
        p, n = self.parts.setdefault(material, ([], []))
        n3 = np.linalg.inv(m[:3, :3]).T
        q = nrm @ n3.T
        p.append(pos @ m[:3, :3].T + m[:3, 3])
        n.append(q / np.maximum(np.linalg.norm(q, axis=1, keepdims=True), 1e-9))

    def sheet_(self, material, g, both=False, keep=None, plated=False, worn=None, clean=0.):
        """A grid of points (a, b, 3) as a smooth surface; `both` gives it a back, `keep` (a-1, b-1) leaves cells out;
        `plated` remembers the height of every point above the keel."""
        du, dv = np.gradient(g, axis=0), np.gradient(g, axis=1)
        n = np.cross(du, dv)
        n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-9)
        q = lambda a: np.stack([a[:-1, :-1], a[1:, :-1], a[1:, 1:], a[:-1, :-1], a[1:, 1:], a[:-1, 1:]], 2)
        P, N = q(g), q(n)
        if keep is not None and worn is None and min(keep.shape) > 5 and material != "hole":     # torn by cells: the edge is made ragged by the shader instead
            gone = np.pad((~keep).astype(float), 1, mode="edge")
            v = np.maximum(np.maximum(gone[:-1, :-1], gone[1:, :-1]), np.maximum(gone[:-1, 1:], gone[1:, 1:]))
            soft = q(v[..., None])[..., 0]
            keep = soft.min(-1) < 1
            W = soft[keep].reshape(-1) * .98
        else:
            W = None
        if keep is not None:
            P, N = P[keep], N[keep]
        P, N = P.reshape(-1, 3), N.reshape(-1, 3)
        W = W if worn is None else worn(P)
        rise = P[:, 1] if plated else np.full(len(P), -clean * 1.) if clean else None      # below zero: so much less mud settles here
        self.tris(material, P, N, rise, W)
        if both:
            i = np.arange(len(P)).reshape(-1, 3)[:, ::-1].reshape(-1)
            self.tris(material, P[i] - N[i] * .03, -N[i], None if rise is None else rise[i], None if W is None else W[i])

    def box_(self, material, c, h, rot=None):
        c, h = np.array(c, float), np.array(h, float)
        P, N = [], []
        for a in range(3):
            for s in (-1, 1):
                n, u, v = np.eye(3)[a] * s, np.eye(3)[(a + 1) % 3], np.eye(3)[(a + 2) % 3] * s
                f = [(n + u * x + v * y) * h for x, y in ((-1, -1), (1, -1), (1, 1), (-1, -1), (1, 1), (-1, 1))]
                P += f
                N += [n] * 6
        P, N = np.array(P), np.array(N)
        if rot is not None:
            r = np.array(rot)[:3, :3]
            P, N = P @ r.T, N @ r.T
        self.tris(material, P + c, N)

    def bar(self, material, a, b, r, n=6):
        a, b = np.array(a, float), np.array(b, float)
        d = b - a
        d /= np.linalg.norm(d) or 1
        x = np.cross(d, [0, 1, 0] if abs(d[1]) < .9 else [1, 0, 0])
        x /= np.linalg.norm(x)
        y = np.cross(d, x)
        t = np.arange(n + 1) / n * 2 * math.pi
        o = np.cos(t)[:, None] * x + np.sin(t)[:, None] * y
        rb = r if np.isscalar(r) else r[1]
        ra = r if np.isscalar(r) else r[0]
        A, B = a + o * ra, b + o * rb
        P = np.stack([A[:-1], B[:-1], B[1:], A[:-1], B[1:], A[1:]], 1).reshape(-1, 3)
        N = np.stack([o[:-1], o[:-1], o[1:], o[:-1], o[1:], o[1:]], 1).reshape(-1, 3)
        self.tris(material, P[::-1], N[::-1])

    def line(self, material, pts, r, n=5):
        for a, b in zip(pts, pts[1:]):
            self.bar(material, a, b, r, n)

    def rail(self, material, pts, h=1.05, step=1.6, rows=3, gone=.12):
        """Railing along a line of points, some bays missing."""
        if material in ("rust", "rustpale"):
            return self.old_rail(pts, h, step, rows, gone, 2.5)
        pts = np.array(pts, float)
        for a, b in zip(pts, pts[1:]):
            n = max(1, round(np.linalg.norm(b - a) / step))
            for i in range(n):
                p, q = a + (b - a) * i / n, a + (b - a) * (i + 1) / n
                if self.rng.random() < gone:
                    continue
                up = np.array([0, h, 0])
                self.bar(material, p, p + up, .035, 4)
                for k in range(rows):
                    self.bar(material, p + up * (k + 1) / rows, q + up * (k + 1) / rows, .024, 4)

    def old_rail(self, pts, h=1.1, step=1.5, rows=4, gone=.05, lumps=5.):
        """A rail as it looks after a century: bars thick and lumpy with rust, bent between the posts, clumps of fresh rust hanging from it."""
        pts, r = np.asarray(pts, float), self.rng
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
        n = max(1, round(d[-1] / step))
        at = lambda u: np.stack([np.interp(u, d, pts[:, i]) for i in range(3)], -1)
        def pipe(c, thick):
            t = np.gradient(c, axis=0); t /= np.linalg.norm(t, axis=1, keepdims=True)
            a = np.cross(t, [0, 1., 0] if abs(t[0, 1]) < .8 else [1., 0, 0]); a /= np.linalg.norm(a, axis=1, keepdims=True)
            b, q = np.cross(t, a), np.arange(7) / 6 * math.tau
            o = a[:, None] * np.cos(q)[None, :, None] + b[:, None] * np.sin(q)[None, :, None]
            R = r.normal(0, 1, len(c) + 2)
            R = thick * (1 + .45 * np.maximum(0, R[:-2] * .3 + R[1:-1] * .5 + R[2:] * .3))[:, None, None]
            self.sheet_("rustpale", (c[:, None] + R * o)[::-1])
        for i in range(n):
            if r.random() < gone:
                continue
            u = np.linspace(d[-1] * i / n, d[-1] * (i + 1) / n, 15)
            lean = np.array([r.normal(0, .02), 0, r.normal(0, .02)])
            pipe(at(u[:1]) + np.linspace(0, h + .03, 6)[:, None] * ([0, 1, 0] + lean), .042)
            for k in range(rows):
                y = h * (k + 1) / rows
                if k < rows - 1 and r.random() < .07:
                    continue
                c = at(u) + [0, y, 0] - np.sin(np.linspace(0, math.pi, 15))[:, None] * [0, abs(r.normal(0, .025)), 0]
                pipe(c, .036 if k == rows - 1 else .021)
                m = r.poisson(lumps * (1. if k == rows - 1 else .45))
                if m:
                    x = np.clip(np.repeat(r.uniform(0, 1, max(1, m // 3)), 3) + r.normal(0, .035, max(1, m // 3) * 3), 0, 1)
                    p = np.stack([np.interp(x, np.linspace(0, 1, 15), c[:, j]) for j in range(3)], 1)
                    L = r.uniform(.08, .42, len(p)) ** 1.15
                    self.grow("clump", p, np.stack([L * r.uniform(.45, .9, len(p)), L, L * r.uniform(.4, .7, len(p))], 1), None, "fresh" if r.random() < .6 else "drip")
            p = at(np.repeat(u[:1], 7)) + r.uniform(0, 1, (7, 1)) * [0, h, 0] + r.normal(0, .03, (7, 3))
            L = r.uniform(.07, .24, 7)
            self.grow("crust", p[:4], np.stack([L, L * 1.3, L], 1)[:4] * .55, None, "drip")
            self.grow("clump", p[4:], np.stack([L * .8, L * 1.9, L * .7], 1)[4:], None, "fresh" if r.random() < .5 else "drip")

    # --- the whole model is bent, laid on its side and sunk at the end -----------
    def bend(self, f):
        e = .02
        for g in self.grown:
            g[2], g[3] = f(g[2]), np.stack([(f(g[2] + g[3][:, k] * .25) - f(g[2])) * 4 for k in range(3)], 1)
        for m, (p, n) in list(self.parts.items()):
            P, N = self.flat(p), self.flat(n)
            Q = f(P)
            J = np.stack([(f(P + np.eye(3)[k] * e) - Q) / e for k in range(3)], 2)
            C = np.stack([np.cross(J[:, :, 1], J[:, :, 2]), np.cross(J[:, :, 2], J[:, :, 0]), np.cross(J[:, :, 0], J[:, :, 1])], 2)
            W = np.einsum("nij,nj->ni", C, N)
            self.parts[m] = ([Q], [W / np.maximum(np.linalg.norm(W, axis=1, keepdims=True), 1e-9)])

    @staticmethod
    def flat(a):
        return np.concatenate([np.asarray(x, float).reshape(-1, 3) for x in a]) if len(a) else np.zeros((0, 3))

    def pose(self, m):
        m = np.array(m)
        self.bend(lambda p: p @ m[:3, :3].T + m[:3, 3])

    def done(self, low=-1.5):
        """Drops what lies deep in the mud."""
        for g in self.grown:
            k = g[2][:, 1] > low
            g[1], g[2], g[3] = g[1][k], g[2][k], g[3][k]
        for m, (p, n) in list(self.parts.items()):
            P, N = self.flat(p).reshape(-1, 3, 3), self.flat(n).reshape(-1, 3, 3)
            k = P[:, :, 1].max(1) > low
            for table in (self.extra, self.worn):
                if m in table:
                    e = table[m]
                    table[m] = np.concatenate([e, np.zeros(P.size // 3 - len(e))]).reshape(-1, 3)[k].reshape(-1)
            self.parts[m] = (P[k].reshape(-1, 3), N[k].reshape(-1, 3))
            if not k.any():
                del self.parts[m]
        return self

    def spill(self, count, box, seed_materials=("rust", "rustpale", "iron"), big=2.2):
        """Torn plates, frames and pipes lying on the mud: box is (x0, x1, z0, z1)."""
        r = self.rng
        P = np.concatenate([self.flat(p) for m, (p, _) in self.parts.items() if m != "mud"]) if self.parts else np.zeros((0, 3))
        stands = P[(P[:, 1] > -1) & (P[:, 1] < 4)][::7][:, [0, 2]]
        for _ in range(count):
            kind, m, s = r.random(), seed_materials[r.integers(len(seed_materials))], big * r.uniform(.25, 1) ** 1.5
            for _ in range(8):              # beside the hull, never through its side
                x, z = r.uniform(box[0], box[1]), r.uniform(box[2], box[3])
                if not len(stands) or ((stands - [x, z]) ** 2).sum(1).min() > (s + .7) ** 2:
                    break
            else:
                continue
            t = r.uniform(0, math.tau)
            c, d = np.array([x, 0, z]), np.array([math.cos(t), r.uniform(-.05, .25), math.sin(t)])
            if kind < .5:
                e = np.cross(d, [0, 1, 0])
                u, v = np.meshgrid(np.linspace(-1, 1, 6), np.linspace(-1, 1, 5), indexing="ij")
                g = c + u[..., None] * d * s + v[..., None] * e * s * r.uniform(.35, .9)
                g[..., 1] += .12 * s + .22 * s * wob(g, 2.4 * s, x) + .25 * s * (u * r.uniform(-1, 1)) ** 2
                self.sheet_(m, g, True, worn=lambda P, c=c, s=s: np.clip(.18 + .62 * np.linalg.norm(P - c, axis=1) / s / 1.15, 0, .95))
            elif kind < .8:
                self.bar(m, c - d * s + [0, .12, 0], c + d * s + [0, .12, 0], .05 + .05 * r.random())
            else:
                e = np.cross(d, [0, 1, 0])                                                 # a length of bent frame: web and flange
                u = np.linspace(-1, 1, 9)
                w = c + u[:, None] * d * s + np.array([0, .10, 0]) + e * (.25 * s * u[:, None] ** 2 * r.uniform(-1, 1))
                h = np.array([e[0] * .2, .22 + .10 * s, e[2] * .2])
                self.sheet_(m, np.stack([w, w + h], 1), True)
                self.sheet_(m, np.stack([w + h, w + h + e * (.14 + .05 * s)], 1), True)


# ---------------------------------------------------------------- ships --------
class Ship(Wreck):
    """Lines of a hull: station s from -1 (stern) to 1 (stem), share of the depth v from keel to deck."""

    def lines(self, L, B, D, sheer=(1.6, 3.0), stem=.0, counter=.05, fore=(.85, .42), aft=(.80, .24), bilge=.28):
        self.L, self.B, self.D, self.sheer, self.stem, self.counter, self.fore, self.aft, self.bilge = L, B, D, sheer, stem, counter, fore, aft, bilge
        return self

    def top(self, s):
        return self.D + np.where(s > 0, self.sheer[1], self.sheer[0]) * np.abs(s) ** 2.4

    def z(self, s, v):
        a = -self.L / 2 + self.counter * self.L * (1 - np.clip(v / .62, 0, 1)) ** 1.6
        b = self.L / 2 - self.stem * self.L * (1 - v)
        return a + (b - a) * (s + 1) / 2

    def half(self, s, v):
        ef, ea = self.fore[0] + (self.fore[1] - self.fore[0]) * v ** .7, self.aft[0] + (self.aft[1] - self.aft[0]) * sm(.35, .75, v)
        f, a = clip((1 - s) / ef, 0, 1), clip((1 + s) / ea, 0, 1)
        full = sm(.32, .62, v)                                                             # a fine run to the screws under a round counter
        plan = (1 - (1 - f) ** 2.1) * (full * np.sqrt(np.clip(1 - (1 - a) ** 2.3, 0, 1)) + (1 - full) * (1 - (1 - a) ** 1.7) ** 1.25)
        q = clip(v / self.bilge, 0, 1)
        return self.B / 2 * plan * (1 - (1 - q) ** 2.6) ** (1 / 2.2) * (1 - .035 * sm(.75, 1, v))

    def at_(self, s, v, side):
        s, v = np.asarray(s, float), np.asarray(v, float)
        return np.stack(np.broadcast_arrays(side * self.half(s, v), self.top(s) * v, self.z(s, v)), -1)

    def s_of(self, z):
        return 2 * (np.asarray(z, float) + self.L / 2) / self.L - 1

    def hull(self, s0=-1, s1=1, below="hullred", above="hullblack", water=.42, step=2., holes=None, deck="planks", v1=1., ends=True, dark=True, worn=None):
        """Two sides, the deck, and the open ends of a broken piece."""
        n = max(8, int((s1 - s0) * self.L / 2 / step))
        s = np.linspace(s0, s1, n + 1)
        for a, b, m in ((0, water, below), (water, v1, above)):
            v = np.linspace(a, b, max(4, int(self.D * (b - a) / 1.3)))
            for side in (-1, 1):
                g = self.at_(s[:, None], v[None, :], side)
                keep = None if holes is None else ~holes((g[:-1, :-1] + g[1:, 1:]) / 2)
                self.sheet_(m, g if side < 0 else g[::-1], holes is not None or worn is not None, None if keep is None else (keep if side < 0 else keep[::-1]), True, worn)
                if worn is not None and dark:            # the dark inside, seen through what the rust has eaten
                    t = s[::4] if (len(s) - 1) % 4 == 0 else np.linspace(s0, s1, max(3, len(s) // 4))
                    q = self.at_(t[:, None], v[None, :], side) * [1, 1, .995]
                    q[..., 0] = side * np.maximum(np.abs(q[..., 0]) - .7, 0)
                    self.sheet_("hole", q if side < 0 else q[::-1], True)
                if keep is not None and dark and not keep.all():        # behind a hole it is dark, one does not look through the ship
                    q = g - np.array([side * .5, 0, 0])
                    self.sheet_("hole", q if side < 0 else q[::-1], True, ~keep if side < 0 else ~keep[::-1])
        if deck:
            self.deck(deck, s0, s1, v1)
        for s_, on in ((s0, s0 > -1), (s1, s1 < 1)):   # the wall of darkness behind the break, with the edges of the decks
            if on and ends:
                sign = -1 if s_ == s0 else 1
                v = np.linspace(.02, v1, 9)
                x = np.linspace(-1, 1, 9)
                e = np.stack([x[:, None] * self.half(s_, v)[None] * .97, np.repeat((self.top(s_) * v)[None], 9, 0), np.repeat((self.z(s_, v) - sign * 1.2)[None], 9, 0)], -1)
                self.sheet_("hole", e, True)
                for y in np.arange(.18, v1, 2.7 / self.D):
                    w = float(self.half(s_, y))
                    k = np.linspace(-w, w, 15)
                    j = np.linspace(-1.6, 2.4, 4)
                    g = np.stack([np.repeat(k[:, None], 4, 1), np.full((15, 4), float(self.top(s_)) * y), float(self.z(s_, y)) + sign * np.repeat(j[None], 15, 0)], -1)
                    out = clip((j + .4) / 2.8, 0, 1)
                    g[..., 1] += -out * (1.0 + 1.1 * wob(g, 7, y * 9)) * 1.1
                    g[..., 2] += sign * out * 1.6 * wob(g, 4, y * 5)
                    self.sheet_("rust", g, True)

    def deck(self, m, s0, s1, v=1., up=0., width=.995, step=3., worn=None, cols=7):
        s = np.linspace(s0, s1, max(4, int((s1 - s0) * self.L / 2 / step)))
        x = np.linspace(-1, 1, cols)
        g = np.stack([x[None] * self.half(s, v)[:, None] * width, np.repeat((self.top(s) * v + up)[:, None], cols, 1) + np.minimum(.25, .03 * self.half(s, v))[:, None] * (1 - x[None] ** 2), np.repeat(self.z(s, v)[:, None], cols, 1)], -1)
        self.sheet_(m, g[:, ::-1], True, worn=worn)

    def drips(self, at, long, thick=.04, sides=4, rings=4, m="drip", fat=False):
        """Rusticles: ropes of rust that bacteria build under every edge. `at` (n, 3) are the points they hang from."""
        r, at = self.rng, np.asarray(at, float).reshape(-1, 3)
        n, k = len(at), np.linspace(0, 1, rings) ** 1.15
        L = long * r.uniform(.12, 1, n) ** 1.7
        R = np.maximum(thick * r.uniform(.45, 1.5, n) * np.minimum(1, .45 + L), .008)[:, None] * (1.15 - .85 * k) * r.uniform(.68, 1.35, (n, rings))
        if fat:                                                # clumps, blunt and beaded, not ropes
            R = thick * r.uniform(.5, 1.5, n)[:, None] * np.sin(np.clip(k * .93 + .07, 0, 1) * math.pi) ** .45 * r.uniform(.75, 1.4, (n, rings))
        R[:, -1] *= .25
        way = np.cumsum(r.normal(0, .5, (n, rings, 2)) * (k > 0)[None, :, None], 1)
        c = at[:, None] + np.stack([R * way[..., 0], -k * L[:, None], R * way[..., 1]], -1)
        t = np.arange(sides + 1) / sides * math.tau + r.uniform(0, 6, (n, 1))
        o = np.stack([np.cos(t), 0 * t, np.sin(t)], -1)
        g = c[:, :, None] + R[:, :, None, None] * o[:, None]
        slope = np.gradient(R, axis=1) / np.maximum(L, .05)[:, None] * (rings - 1)
        N = o[:, None] + np.stack([0 * slope, np.clip(slope, -.8, .8), 0 * slope], -1)[:, :, None]
        q = lambda a: np.stack([a[:, :-1, :-1], a[:, 1:, 1:], a[:, 1:, :-1], a[:, :-1, :-1], a[:, :-1, 1:], a[:, 1:, 1:]], 3).reshape(-1, 3)
        self.tris(m, q(g), q(N))

    def grow(self, kind, at, size, out=None, m="drip"):
        """Shapes of tools/places/rusticles.py at the points `at` (n, 3). `size` (n, 3): width, length, depth in metres; `out` (n, 3): away from the plate."""
        at, r = np.asarray(at, float).reshape(-1, 3), self.rng
        n = len(at)
        if not n:
            return
        size = np.broadcast_to(np.asarray(size, float), (n, 3))
        if out is None:
            a = r.uniform(0, math.tau, n)
            out = np.stack([np.sin(a), 0 * a, np.cos(a)], 1)
        z = np.broadcast_to(np.asarray(out, float), (n, 3)) * [1, 0, 1]
        z = z / np.maximum(np.linalg.norm(z, axis=1, keepdims=True), 1e-9)
        x = np.stack([z[:, 2], 0 * z[:, 0], -z[:, 0]], 1) * r.choice([-1., 1.], n)[:, None]
        kinds = [i for i, k in enumerate(GROWN) if k == kind]
        axes = np.stack([x, np.tile([0., 1, 0], (n, 1)), z], 1) * size[:, :, None]
        m4 = np.array(self.frame)
        self.grown.append([m, r.choice(kinds, n), at @ m4[:3, :3].T + m4[:3, 3], axes @ m4[:3, :3].T])

    def tufts(self, line, count, long, thick=.04, ropes=(5, 16), wide=.35, holes=None):
        """Bunches of rusticles hanging from a line of points."""
        line, r = np.asarray(line, float), self.rng
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        y = r.uniform(0, d[-1], count)
        y = np.concatenate([y, np.clip(y + r.normal(0, .2, count), 0, d[-1])])      # they come in company
        p = np.stack([np.interp(y, d, line[:, i]) for i in range(3)], 1)
        if holes is not None:
            keep = ~np.asarray(holes(p), bool)
            p = p[keep]
        L = np.maximum(long * r.uniform(.12, 1, len(p)) ** 1.6, .12)
        w = np.clip(L * r.uniform(.5, .9, len(L)), .10, thick * 16)
        k = r.random(len(p)) < .6
        self.grow("clump", p[k], np.stack([w, L, w], 1)[k])
        self.grow("cord", p[~k], np.stack([w * .8, L, w * .8], 1)[~k])

    def aprons(self, line, side, count, size=(.5, 1.4), holes=None):
        """Curtains that have run down the plates below a line of points on a side of the hull."""
        line, r = np.asarray(line, float), self.rng
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        y = r.uniform(0, d[-1], count)
        p = np.stack([np.interp(y, d, line[:, i]) for i in range(3)], 1)
        if holes is not None:
            keep = ~(np.asarray(holes(p), bool) | np.asarray(holes(p - [0, size[0], 0]), bool))
            p = p[keep]
        n = len(p)
        L = r.uniform(*size, n)
        self.grow("apron", p, np.stack([L * r.uniform(.7, 1.6, n), L, r.uniform(.8, 1.7, n)], 1), [side, 0, 0])

    def drip_edge(self, line, long, every=.3, thick=.07, gone=.25, holes=None):
        """Rusticles in tufts along a line of points."""
        line = np.asarray(line, float)
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        x = np.linspace(0, d[-1], max(8, int(d[-1] / 2)))
        p = np.stack([np.interp(x, d, line[:, i]) for i in range(3)], 1)
        bare = lambda q: (wob(q, 7, 5) + .6 * wob(q, 2.3, 8) < gone * 2 - 1) | (holes(q) if holes is not None else False)
        self.tufts(p, int(d[-1] / every / 5) + 1, long * .85, thick * .6, (3, 9), .35, bare)

    def link(self, m, p, d, size=.34, r=.055, flat=False):
        """One link of an anchor chain at p along d."""
        d = np.asarray(d, float) / np.linalg.norm(d)
        up = np.array([0, 1., 0]) if not flat else np.cross(d, [0, 1., 0])
        t = np.linspace(0, math.tau, 13)
        c = np.asarray(p) + size * np.cos(t)[:, None] * d + size * .58 * np.sin(t)[:, None] * up
        o = np.cos(t)[:, None] * d + np.sin(t)[:, None] * up
        w, a = np.cross(d, up), np.linspace(0, math.tau, 6)
        self.sheet_(m, c[:, None] + r * (np.cos(a)[None, :, None] * o[:, None] + np.sin(a)[None, :, None] * w))

    def mound(self, z0, z1, high, wide, out=1.02):
        """Mud ploughed up along both sides of a hull that stands in it, in the posed model: y = 0 is the bed."""
        P = np.concatenate([self.flat(p) for m, (p, _) in self.parts.items() if m in ("rust", "hullred", "hullblack")])
        P = P[np.abs(P[:, 1]) < 1.6]
        z = np.linspace(z0, z1, 330)
        end = P[:, 2].max()
        half = np.array([np.abs(P[np.abs(P[:, 2] - q) < 1.6][:, 0]).max() if (np.abs(P[:, 2] - q) < 1.6).any() else 0 for q in np.minimum(z, end)])
        half = np.where(z > end - 1, 0, half)
        k = np.linspace(0, 1, 26)
        for side in (-1, 1):
            x = side * (np.maximum(half[:, None] * .985 - .3, 0) + wide * k[None] ** 1.3)
            g = np.stack([x, 0 * x, np.repeat(z[:, None], 26, 1) + 0 * x], -1)
            rise = np.interp(z, [z0, z0 + (end - z0) * .45, end - 6, end + 2, z1], [.0, .45, 1., .8, 0])[:, None]
            shape = (1 - sm(.15, 1, k)) * (1.12 - .5 * (half > 0)[:, None] * (1 - sm(0, .22, k)))
            g[..., 1] = high * rise * shape * (1 + .35 * wob(g, 17, 4) + .30 * wob(g, 6, 6)) + (.24 * wob(g, 2.6, 2) + .13 * wob(g, 1.3, 3)) * (1 - k) - .30 * k ** 3 - .12 * (1 - rise)
            edge = lambda p, a=np.array(z), b=side * np.maximum(half * .985 - .3, 0): sm(.35, 1, (np.abs(p[:, 0]) - np.abs(np.interp(p[:, 2], a, b))) / wide) * 1.0
            self.sheet_("mud", g if side > 0 else g[::-1], worn=edge)
            self.ridge = getattr(self, "ridge", []) + [(g[..., 0], z, g[..., 1], side)]
            self.foot = getattr(self, "foot", []) + [np.stack([side * np.maximum(half, .05), z], 1)[half > 0]]

    def crumbs(self, count, line, spread=2., size=(.02, .11), m="drip"):
        """Heaps of fallen rust: flattened lumps and broken ropes on the bed along `line` (x, z), thick at the hull and thinner away from it."""
        r, line = self.rng, np.asarray(line, float)
        i = r.integers(0, len(line), count)
        heap = .25 + np.clip(wob(np.stack([line[i, 0], 0 * i, line[i, 1]], 1), 5, 71) + .5, 0, 1.5)
        k = r.random(count) < heap
        i, n = i[k], int(k.sum())
        far = r.exponential(spread, n)
        a = r.uniform(size[0], size[1], n) * (1.2 - .5 * np.minimum(far / spread / 2, 1))
        c = np.stack([line[i, 0] + np.sign(line[i, 0]) * far + r.normal(0, .15, n), 0 * a, line[i, 1] + r.normal(0, .5, n)], 1)
        self.lumps(c + self.bed(c), a, m)

    def lumps(self, c, a, m, flat=.6):
        """Rounded lumps of size `a` at the points `c`."""
        r, n = self.rng, len(c)
        a = np.broadcast_to(a, (n,))
        self.grow("lump", c, np.stack([a * r.uniform(.8, 2.2, n), a * r.uniform(.5, 1.3, n) * flat, a * r.uniform(.6, 1.1, n)], 1), None, m)

    def hatch(self, at, half, high=1.05, seed=1):
        """A cargo hatch without its cover: a coaming of plates, rust hanging inside, the dark below."""
        x, y, z = at
        w, l = half
        c = np.array([(-w, -l), (w, -l), (w, l), (-w, l), (-w, -l)], float)
        t = np.linspace(0, 4, 57)
        q = np.stack([np.interp(t, range(5), c[:, i]) for i in (0, 1)], 1)
        o = q / np.maximum(np.abs(q / [w, l]).max(1), 1e-6)[:, None] / np.linalg.norm(q, axis=1)[:, None]
        ring = lambda out, up: np.stack([x + q[:, 0] + o[:, 0] * out, np.full(57, y + up), z + q[:, 1] + o[:, 1] * out], 1)
        g = np.stack([ring(.05, 0), ring(.05, high * .5), ring(.05, high - .06), ring(.16, high - .03), ring(.15, high + .04), ring(0, high + .05), ring(0, high * .4), ring(0, -.9)], 1)
        g += .035 * wob(g, 1.7, seed)[..., None] * [1, .8, 1] + .02 * wob(g, .6, seed + 4)[..., None]
        self.sheet_("rust", g[::-1], True, worn=self.eaten(seed + 60, .36, 3), clean=.35)
        a, b = np.meshgrid(np.linspace(-w, w, 9), np.linspace(-l, l, 9), indexing="ij")
        self.sheet_("hole", np.stack([x + a, 0 * a + y - .8, z + b], -1)[:, ::-1], True)
        self.tufts(ring(-.03, high - .02), 26, 1.0, .03)
        self.tufts(ring(.17, high - .04), 22, .5, .03)

    def drift(self, line, count, wide=(.25, .9), high=(.04, .16), off=.1):
        """Silt heaped along whatever stands in its way: low swells that melt into one another along a line of points."""
        line, r = np.asarray(line, float), self.rng
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        y = r.uniform(0, d[-1], count)
        p = np.stack([np.interp(y, d, line[:, i]) for i in range(3)], 1) + r.normal(0, off, (count, 3)) * [1, 0, 1]
        w = r.uniform(*wide, count)
        self.grow("lump", p, np.stack([w * r.uniform(.8, 1.6, count), r.uniform(*high, count), w * r.uniform(.6, 1., count)], 1), None, "mud")

    def bed(self, c):
        """How high the thrown up mud stands at the points `c`."""
        out = np.zeros((len(c), 3))
        for x0, z, y, side in getattr(self, "ridge", ()):
            k = np.nonzero((np.sign(c[:, 0]) == side))[0]
            if len(k):
                i = np.clip(np.searchsorted(z, c[k, 2]), 1, len(z) - 1)
                for j, q in zip(k, i):
                    out[j, 1] = np.interp(abs(c[j, 0]), np.abs(x0[q]), y[q])
        return out

    def ports(self, v, s0, s1, step=2.6, r=.2, gone=.05, m="hole", rim=False):
        """A row of portholes, as dark discs a hair above the plates; `rim` adds the brass ring and the rust that runs from it."""
        t = np.arange(13 if rim else 7) / (12 if rim else 6) * math.tau
        for side in (-1, 1):
            for s in np.arange(s0, s1, 2 * step / self.L):
                if self.rng.random() < gone:
                    continue
                c, a, b = self.at_(s, v, side), self.at_(s + .002, v, side), self.at_(s, v + .01, side)
                u, w = a - c, b - c
                u, w = u / np.linalg.norm(u), w / np.linalg.norm(w)
                n = np.cross(u, w) * -side
                n = n if n[0] * side > 0 else -n
                ring = c + n * .035 + r * (np.cos(t)[:, None] * u + np.sin(t)[:, None] * w)
                P = np.stack([np.repeat((c + n * .035)[None], len(t) - 1, 0), ring[:-1], ring[1:]], 1)
                if np.dot(np.cross(P[0, 1] - P[0, 0], P[0, 2] - P[0, 0]), n) < 0:
                    P = P[:, ::-1]
                self.tris(m, P.reshape(-1, 3), np.repeat(n[None], 3 * len(t) - 3, 0))
                if rim:
                    q = np.array([[.97, .02], [1.02, .085], [1.24, .085], [1.36, .0]])
                    o = np.cos(t)[:, None] * u + np.sin(t)[:, None] * w
                    g = c + r * q[None, :, :1] * o[:, None] + q[None, :, 1:] * n
                    a = np.cross(g[1, 1] - g[0, 1], g[0, 2] - g[0, 1])
                    self.sheet_("iron", g if a @ n > 0 else g[::-1])
                    if self.rng.random() < .7:
                        e = c + n * .07 + r * 1.2 * (u * self.rng.uniform(-.8, .8, (3, 1)) - w * .75)
                        self.drips(e, 1.3, .035)

    def wall(self, m, line, y0, y1, win=None, worn=None, gone=.06, deep=.16, tuft=True):
        """A bulkhead along `line` (n, 3; its y is added to y0 and y1), front to the left of its run. Windows are true openings with thickness,
        the dark lies a metre behind, rust hangs from their upper edges."""
        line = np.asarray(line, float)
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        at = lambda u: np.stack([np.interp(u, d, line[:, i]) for i in range(3)], -1)
        cuts, open_ = list(np.linspace(0, d[-1], max(2, int(d[-1] / .8)) + 1)), []
        ys = list(np.linspace(y0, y1, max(3, int((y1 - y0) / .5)) + 1))
        if win:
            step, wide, tall = win
            n = max(1, int((d[-1] - .8) / step))
            c = (y0 + y1) / 2 + .1
            for x in d[-1] / 2 + (np.arange(n) - (n - 1) / 2) * step:
                if self.rng.random() > gone:
                    open_.append((x - wide / 2, x + wide / 2))
            cuts = [u for u in cuts if all(abs(u - a) > .12 and abs(u - b) > .12 for a, b in open_)] + [e for o in open_ for e in o]
            lo, hi = c - tall / 2, c + tall / 2
            ys = [y for y in ys if abs(y - lo) > .1 and abs(y - hi) > .1] + [lo, hi]
        u, y = np.array(sorted(cuts)), np.array(sorted(ys))
        g = at(u)[:, None] + np.array([0, 1, 0]) * y[None, :, None]
        keep, mid = np.ones((len(u) - 1, len(y) - 1), bool), (u[1:] + u[:-1]) / 2
        run = np.gradient(line, axis=0); run /= np.linalg.norm(run, axis=1, keepdims=True)
        out = lambda x: np.stack([np.interp(x, d, run[:, 2]), 0 * np.asarray(x, float), -np.interp(x, d, run[:, 0])], -1)
        if win:
            row = ((y[1:] + y[:-1]) / 2 > lo) & ((y[1:] + y[:-1]) / 2 < hi)
            for a, b in open_:
                keep[np.ix_((mid > a) & (mid < b), row)] = False
                A, B, N = at(a), at(b), out((a + b) / 2) * deep
                q = [A + [0, lo, 0], B + [0, lo, 0], B + [0, hi, 0], A + [0, hi, 0]]
                for i in range(4):
                    self.sheet_(m, np.array([[q[i], q[i] - N], [q[(i + 1) % 4], q[(i + 1) % 4] - N]]))
                if tuft:
                    self.tufts(np.array([q[3], q[2]]) + N * .3, self.rng.integers(1, 4), tall * self.rng.uniform(.25, .9), .026, (3, 9), .22)
                    self.tufts(np.array([q[0], q[1]]) + N * .4, self.rng.integers(1, 4), .9, .026, (3, 9), .22)
        self.sheet_(m, g[::-1], True, keep=keep[::-1], worn=worn, plated=True)
        trim = 1. if d[-1] < 32 else 7.
        k = np.linspace(trim, d[-1] - trim, max(3, int(d[-1] / 3)))
        b = at(k)[:, None] - out(k)[:, None] * 1.1 + np.array([0, 1, 0]) * np.array([y0 + .05, y1 - .05])[None, :, None]
        self.sheet_("hole", b[::-1], True)

    def eaten(self, seed, much=.5, size=4.):
        """How far rust has gone: isolated ragged holes, `much` of them (0 to 1)."""
        return lambda p: np.clip(1.05 * much + 1.1 * (wob(p, size, seed) + .6 * wob(p, size * .37, seed + 1) - .75), 0, 1)

    def house(self, z0, z1, w, y0, y1, m="hullwhite", win=(1.9, .9, 1.1), roof="planks", curve=0., ends=True, back=True):
        """A deckhouse with rows of windows. `w` half width, narrowing with the hull where the hull is narrow."""
        n = max(3, int((z1 - z0) / 2.5))
        z = np.linspace(z0, z1, n + 1)
        half = np.minimum(w, self.half(self.s_of(z), .98) * .985)
        lift = self.top(self.s_of(z)) - self.D
        y = np.linspace(y0, y1, max(2, int((y1 - y0) / 1.3)) + 1)
        for side in (-1, 1):
            line = np.stack([side * half, lift, z], -1)
            self.wall(m, line if side > 0 else line[::-1], y0, y1, win or None, self.eaten(int(y0 * 7) + side, .58))
        x = np.linspace(-1, 1, 15)
        zz = np.linspace(z0, z1, max(4, int((z1 - z0) / 1.2)))
        g = np.stack([x[None] * np.interp(zz, z, half)[:, None], np.repeat((y1 + np.interp(zz, z, lift))[:, None], 15, 1), np.repeat(zz[:, None], 15, 1) + 0 * x], -1)
        if curve:
            g[..., 2] += curve * (1 - x[None] ** 2) * ((zz - z0) / (z1 - z0))[:, None]
        self.sheet_(roof, g[:, ::-1], True, worn=self.eaten(int(y1 * 5), .56, 6))
        self.sheet_("hole", (g - [0, .75, 0])[7 if len(zz) > 14 else 1:-1, 1:-1][:, ::-1], True)
        for b in zz[1:-1]:                                    # the beams, seen where the deck is gone
            w = float(np.interp(b, z, half))
            self.line("rust", np.stack([np.linspace(-w, w, 13) * .97, np.full(13, y1 + float(np.interp(b, z, lift)) - .24), np.full(13, b)], 1), .09, 4)
        if ends:
            for q, i, sign in ((z0, 0, -1), (z1, -1, 1))[0 if back else 1:]:
                bow = curve * (1 - x ** 2) if sign > 0 else 0 * x
                line = np.stack([x * half[i], 0 * x + lift[i], q + bow], -1)
                self.wall(m, line[::-1] if sign > 0 else line, y0, y1, win or None, self.eaten(int(y0 * 11) + sign, .52))

    def funnel(self, z, y, r, h, rake=.12, m="hullwhite", oval=1.25):
        a = np.linspace(0, math.tau, 25)
        k = np.linspace(0, 1, 8)
        g = np.stack([np.repeat((r * np.cos(a))[:, None], 8, 1), y + h * np.repeat(k[None], 25, 0), z + r * oval * np.sin(a)[:, None] - rake * h * k[None]], -1)
        self.sheet_(m, g, True)

    def davits(self, z0, z1, y, x, step=9., boats=0.):
        for z in np.arange(z0, z1, step):
            for s in (-1, 1):
                w = min(x, float(self.half(self.s_of(z), .98)))
                for d in (-2.6, 2.6):
                    self.line("iron", [(s * w, y, z + d), (s * w, y + 2.2, z + d), (s * (w + .7), y + 3.1, z + d), (s * (w + 1.9), y + 3.2, z + d)], .09)
                if self.rng.random() < boats:
                    self.boat((s * (w + .2), y + .5, z), 8.5)

    def boat(self, at, L, m="hullwhite"):
        s, v = np.linspace(-1, 1, 11), np.linspace(-1, 1, 9)
        w = np.sqrt(np.clip(1 - s ** 2, 0, 1)) ** .8
        g = np.stack([v[None] * w[:, None] * L * .15, L * .12 * np.abs(v[None]) ** 2.2 * w[:, None] + L * .03 * s[:, None] ** 2, np.repeat((s * L / 2)[:, None], 9, 1)], -1) + np.array(at)
        self.sheet_(m, g, True)

    def mast(self, z, y, h, r=.4, rake=0., m="iron", fall=None):
        """Upright, or fallen: `fall` is the point where the top lies."""
        end = np.array(fall) if fall is not None else np.array([0, y + h, z - rake * h])
        self.bar(m, (0, y, z), end, (r, r * .45), 10)

    def screws(self, z, y, x, r, blades=3, m="bronze"):
        for s in ((0,) if x == 0 else (-1, 1)):
            c = np.array([s * x, y, z])
            self.bar("rust", c + [0, 0, 7], c, .5, 10)
            self.bar(m, c + [0, 0, .6], c - [0, 0, 1.0], (.75, .3), 12)
            for k in range(blades):
                t = math.tau * k / blades + .4 * s
                u, w = np.array([math.cos(t), math.sin(t), 0]), np.array([-math.sin(t), math.cos(t), 0])
                a, b = np.linspace(.18, 1, 8), np.linspace(-1, 1, 6)
                g = c + (a[:, None, None] * r) * u + (b[None, :, None] * (.30 * r * np.sin(np.clip(a, .1, 1) * math.pi * .93 + .1) ** .7)[:, None, None]) * (w * .8 + np.array([0, 0, .6]))
                self.sheet_(m, g, True)

    def spikes(self, count, s0, s1, v=(.55, 1.), long=1.4):
        """Rusticles: icicles of rust under the edges of the plates."""
        r = self.rng
        for h in np.linspace(v[0], v[1], 5):
            for side in (-1, 1):
                s = r.uniform(s0, s1) + (s1 - s0) * .03 * r.normal(size=(max(1, count // 40), 1)) + .012 * r.normal(size=(max(1, count // 40), 6))
                s = np.concatenate([np.clip(s, s0, s1).reshape(-1), r.uniform(s0, s1, count // 8)])
                self.drips(self.at_(s, h, side) + [side * .05, 0, 0], long * 1.3, .055)


def smash(p, z0, z1, floor=5., share=.55, seed=1.):
    """The decks lie on each other towards a break: heights above `floor` shrink from z0 to z1."""
    q = p.copy()
    k = sm(z0, z1, p[:, 2])
    q[:, 1] = np.where(p[:, 1] > floor, floor + (p[:, 1] - floor) * (1 - share * k), p[:, 1]) + k * .7 * wob(p, 8, seed)
    q[:, 0] = p[:, 0] * (1 + .10 * k) + k * .6 * wob(p, 6, seed + 3)
    return q


def liner(name, L, B, D, tiers=3, span=(-.62, .52), funnels=(), masts=(), white=True, water=.42, stem=.0, counter=.05, raised=2.6, rows=(.60, .74, .87), screw=(2, 2.9), hullcolour="hullblack", house="hullwhite", boats=.0, sheer=(1.6, 3.), step=2.4, tall=2.6):
    """A passenger ship, whole and upright; what the sea did to it is done afterwards."""
    m = Ship(name).lines(L, B, D, sheer=sheer, stem=stem, counter=counter)
    m.hull(above=hullcolour, water=water, step=step)
    for v in rows:
        m.ports(v, -.86, .88, 3.0, rim=True)
    half = L / 2
    for k in range(tiers):
        a, b = span[0] + .035 * k, span[1] - .02 * k
        m.house(a * half, b * half, B / 2 * (1 - .07 * k), D + tall * k, D + tall * (k + 1), house, curve=1.2)
    y = D + tall * tiers
    for z, r, h, up in funnels:
        if up:
            m.funnel(z * half, y, r, h)
        else:
            m.sheet_("hole", np.stack([*np.meshgrid(np.linspace(-r, r, 4), np.linspace(-r, r, 4), indexing="ij"), np.zeros((4, 4))], -1)[..., [1, 2, 0]] * [1, 1, 1.2] + [0, y + .12, z * half], True)
    m.davits(span[0] * half * .8, span[1] * half * .85, y, B / 2 * .93, 12., boats)
    for z in (span[1] + .1, span[1] + .24, span[0] - .1, span[0] - .22):   # hatches and winches
        t = float(m.top(m.s_of(z * half)))
        m.box_("iron", (0, t + .5, z * half), (2.6, .5, 2.8))
        m.box_("hole", (0, t + 1.02, z * half), (2.3, .02, 2.5))
        for s in (-1, 1):
            m.bar("iron", (s * 2.6 - .8, t + .7, z * half + 5), (s * 2.6 + .8, t + .7, z * half + 5), .55, 10)
    for z, h in masts:
        m.mast(z * half, float(m.top(m.s_of(z * half))), h)
    if screw[0]:
        m.screws(-half * .885, screw[1] + .8, B * .21 if screw[0] > 1 else 0, screw[1])
        g = np.stack(np.meshgrid(np.linspace(-half * .905, -half * .965, 5), np.linspace(1, D * .55, 6), indexing="ij"), -1)
        m.sheet_("hullred", np.stack([0 * g[..., 0], g[..., 1], g[..., 0]], -1), True)
    s = np.linspace(.62, .995, 12)
    for side in (-1, 1):
        m.rail("iron", m.at_(s, 1., side), gone=.3)
        m.rail("iron", m.at_(np.linspace(-.98, -.72, 10), 1., side), gone=.3)
        m.drip_edge(m.at_(np.linspace(-.95, .99, 60), 1., side) + [side * .06, 0, 0], 1.7, .45, .055, .45)
        for k in range(tiers):                                                             # under the eaves of every deck
            z = np.linspace((span[0] + .035 * k) * half, (span[1] - .02 * k) * half, 40)
            w = np.minimum(B / 2 * (1 - .07 * k), m.half(m.s_of(z), .98) * .985) + .05
            m.drip_edge(np.stack([side * w, D + tall * (k + 1) + m.top(m.s_of(z)) - D, z], 1), 1.1, .5, .045, .4)
    m.spikes(260, -.9, .95)
    return m


def lay(m, roll, sink, pitch=0., crush=0., seed=2.):
    """Over on her side: roll in degrees, positive to starboard (-x is starboard when +z is forward and +y up)."""
    if crush:
        m.bend(lambda p: np.stack([p[:, 0], p[:, 1], p[:, 2]], 1) + np.stack([0 * p[:, 0], 0 * p[:, 0], 0 * p[:, 0]], 1) + .5 * crush * np.stack([wob(p, 23, seed), wob(p, 19, seed + 1), 0 * p[:, 0]], 1))
    m.pose(kit.turn(math.radians(pitch), "X") @ kit.turn(math.radians(roll), "Z"))
    if crush:   # the upper side sinks into itself
        P = np.concatenate([m.flat(p) for p, _ in m.parts.values()])
        lo, hi = P[:, 1].min(), P[:, 1].max()
        m.bend(lambda p: np.stack([p[:, 0], lo + (p[:, 1] - lo) * (1 - crush * .5 * sm(lo, hi, p[:, 1]) * (.75 + .25 * wob(p, 40, seed + 4))), p[:, 2]], 1))
    P = np.concatenate([m.flat(p) for p, _ in m.parts.values()])
    lo = P[:, 1].min()
    m.pose(kit.move(-(P[:, 0].min() + P[:, 0].max()) / 2, -lo - sink, 0))
    return m


# ------------------------------------------------------------- the Titanic -----
def titanic():
    return Ship("titanic").lines(269.1, 28.2, 19.7, sheer=(2.2, 3.4), counter=.05, fore=(.80, .40), aft=(.80, .26))


def titanic_bow():
    """About 140 m from the stem to the break near the third funnel, 18 m deep in the mud at the stem, up to the anchors."""
    m = titanic()
    H, brk = 134.55, -5.4
    s0 = float(m.s_of(brk))
    # The opening in the starboard bow, where the plates sprang on the bottom, and torn plates at the break.
    def torn(p):
        """0 sound, 1 gone: the break, the sprung plates of the starboard bow, and small places the rust has eaten through."""
        z, y = p[..., 2], p[..., 1]
        a = sm(brk + 15, brk + 1, z) * (.75 + .6 * wob(p, 9, 4) + .4 * wob(p, 3.2, 5))
        d = 1.25 - np.hypot((z - 84) / 8, (y - 10.5) / 3.) - .35 * wob(p, 5, 2)
        e = .95 - 1.3 * np.abs(wob(p, 7, 31) - .75) * 3 + .5 * (wob(p, 2.6, 32) - .4)
        return np.clip(np.maximum(np.maximum(a, np.where(p[..., 0] < 0, d, 0)), np.where(y > 13, e, 0)), 0, 1)
    m.hull(s0, 1, step=.8, worn=torn, above="rust", below="hullred", water=.50, deck=None)
    lost = lambda p: torn(p) > .45
    for v in (.60, .735, .87):
        m.ports(v, s0 + .08, .93, 2.3, .15, rim=True)
    f0, w0 = float(m.s_of(H - 39)), float(m.s_of(H - 55))
    # Forecastle: a deck higher than the well, plated sides, breakwater, anchor gear.
    s = np.linspace(f0, 1, 34)
    for side in (-1, 1):
        g = np.stack([m.at_(s, 1., side), m.at_(s, 1., side) + [0, 2.55, 0]], 1)
        g = np.stack([g[:, 0] * (1 - t) + g[:, 1] * t for t in np.linspace(0, 1, 4)], 1)
        m.sheet_("rust", g if side < 0 else g[::-1], True, plated=True)
        rail = m.at_(np.linspace(f0, .978, 30), 1., side) + [0, 2.55, 0]
        m.old_rail(rail)
        fore = np.linspace(.985, .60, 60)
        m.aprons(rail + [side * .05, -.04, 0], side, 90, (.7, 2.0))
        m.aprons(m.at_(fore, .998, side) + [side * .04, 0, 0], side, 70, (.6, 1.8), lost)
        m.tufts(rail + [side * .10, .02, 0], 110, 1.3, .034)                               # rusticles on the edge of the forecastle, on its rail, under the deck
        m.tufts(m.at_(fore, .998, side) + [side * .07, 0, 0], 100, 1.5, .036, holes=lost)
        m.tufts(m.at_(np.linspace(s0 + .10, f0, 60), 1., side) + [side * .08, .03, 0], 130, 1.5, .036, holes=lost)
    a, b = m.at_(.978, 1., -1) + [0, 2.55, 0], m.at_(.978, 1., 1) + [0, 2.55, 0]             # the very prow: the rail goes round it, the plates end in a blunt casting
    q = np.linspace(0, math.pi, 15)
    nose = np.stack([a[0] * np.cos(q), np.full(15, a[1] + .02), a[2] + (H + .25 - a[2]) * np.sin(q) ** .8], 1)
    m.old_rail(nose, rows=3, step=1.1, gone=0, lumps=9)
    lid = np.stack([np.stack([nose[:, 0] * k_, nose[:, 1] - .02 - .05 * (1 - k_) * 0, a[2] + (nose[:, 2] - a[2]) * k_], 1) for k_ in np.linspace(0, 1.04, 5)] + [nose * [1.04, 1, 1] - [0, .22, 0], nose * [.96, 1, 1] - [0, .55, .1], nose * [.75, 1, 1] - [0, 1.5, .35]], 1)
    lid[:, :5, 1] += .045 * wob(lid[:, :5], .8, 3) + .03 * wob(lid[:, :5], .31, 5)
    fine_ = lambda g, n: np.stack([np.stack([np.interp(np.linspace(0, g.shape[0] - 1, n), np.arange(g.shape[0]), g[:, j, c]) for c in range(3)], -1) for j in range(g.shape[1])], 1)
    lid = fine_(lid, 60)
    lid[:, :7] += (.03 * wob(lid[:, :7], .37, 9))[..., None] * [1, 1, 1]
    m.sheet_("rust", lid, True, clean=.8)
    m.grow("crust", lid[m.rng.integers(0, 60, 90), m.rng.integers(3, 6, 90)], m.rng.uniform(.05, .16, (90, 1)) * [1.3, .6, 1.3])
    m.grow("lump", lid[m.rng.integers(0, 60, 60), m.rng.integers(0, 5, 60)], m.rng.uniform(.04, .15, (60, 1)) * [1.5, .5, 1.2], None, "drip")
    m.tufts(nose * [1.03, 1, 1] - [0, .2, 0], 16, 1.5, .05)
    k_ = m.rng.integers(1, 14, 30)
    m.grow("apron", nose[k_] * [1.02, 1, 1] - [0, .15, 0], m.rng.uniform(.5, 1.2, (30, 1)) * [.9, 1.2, .8], np.stack([np.cos(q[k_]) * -np.sign(nose[0, 0]) * -1, 0 * q[k_], np.sin(q[k_])], 1))
    tip = np.array([0, a[1], H + .1])
    def rough(rings, at, seed):                                                            # castings under a coat of rust: nothing round is left of them
        k, y_, a_ = np.linspace(0, 1, 14), np.linspace(0, 1, len(rings)), np.linspace(0, math.tau, 25)
        R, Y = np.interp(k, y_, [c[0] for c in rings]), np.interp(k, y_, [c[1] for c in rings])
        g = np.stack([R[None] * np.cos(a_)[:, None], np.repeat(Y[None], 25, 0), R[None] * np.sin(a_)[:, None]], -1) + at
        o = np.stack([np.cos(a_), 0 * a_, np.sin(a_)], 1)
        o[-1] = o[0]
        g += o[:, None] * (.05 * wob(g, .33, seed) + .03 * wob(g, .13, seed + 2))[..., None] * np.minimum(1, R / .1)[None, :, None]
        m.sheet_("rust", g[::-1], True, clean=.55)
    rough([(.24, -.8), (.27, -.2), (.25, .15), (.20, .36), (.12, .48), (0, .52)], tip, 3)
    rough([(.36, -.5), (.33, .02), (.24, .12), (0, .16)], tip - [.42, 0, .55], 8)
    w_ = m.rng.uniform(0, math.tau, 46)
    m.grow("crust", tip + np.stack([.22 * np.cos(w_), m.rng.uniform(-.6, .42, 46), .22 * np.sin(w_)], 1), m.rng.uniform(.07, .20, (46, 1)) * [1, 1.3, .8])
    w_ = m.rng.uniform(0, math.tau, 40)
    L = m.rng.uniform(.25, .9, 40)
    m.grow("clump", tip + np.stack([.25 * np.cos(w_), m.rng.uniform(-.5, .35, 40), .25 * np.sin(w_)], 1), np.stack([L * .5, L, L * .4], 1), None, "fresh")
    for side in (-1, 1):                                                                   # silt along the edges of the decks, round the gear and the coamings
        m.drift(m.at_(np.linspace(f0, .96, 60), 1., side) - [side * .85, -2.60, 0], 210, off=.12)
        m.drift(m.at_(np.linspace(s0 + .1, f0, 60), 1., side) - [side * .9, -.08, 0], 150, off=.14)
        for z, r in ((H - 15, .6), (H - 20, .7)):
            a_ = np.linspace(0, math.tau, 20)
            m.drift(np.stack([side * 2.2 + r * np.cos(a_), np.full(20, float(m.top(m.s_of(z))) + 2.62), z + r * np.sin(a_)], 1), 14, (.15, .45), (.05, .14), .05)
    m.drift([(-7, float(m.top(m.s_of(H - 23))) + 2.62, H - 24.0), (0, float(m.top(m.s_of(H - 23))) + 2.62, H - 21.2), (7, float(m.top(m.s_of(H - 23))) + 2.62, H - 24.0)], 60)
    for q_ in (-2.2, 2.2):
        m.drift([(q_, float(m.top(m.s_of(H - 27))) + 2.62, H - 30), (q_, float(m.top(m.s_of(H - 27))) + 2.62, H - 24)], 24)
        m.drift([(0, float(m.top(m.s_of(H - 5))) + 2.62, H - 3), (q_ * .2, float(m.top(m.s_of(H - 5))) + 2.62, H - 9)], 26)
    rust_, holds = m.eaten(77, .34, 5), ((H - 27, 1.9, 2.5), (H - 43.5, 2.6, 2.4), (H - 51, 2.6, 2.4))
    eat = lambda p: np.maximum(rust_(p), np.max([(np.abs(p[:, 0]) < w - .1) & (np.abs(p[:, 2] - z) < l - .1) for z, w, l in holds], 0))      # no deck in a hatch
    m.deck("planks", f0, .998, 1., 2.55, step=.6, worn=eat, cols=33)
    m.deck("hole", f0, .97, 1., 1.75, width=.93)
    v = np.linspace(0, 1, 12)
    stem = np.stack([0 * v, float(m.top(1.)) * v, m.z(1., v)], -1)                       # the stem bar closes the plates
    m.line("rust", np.concatenate([stem, stem[-1:] + [0, 2.62, 0]]), .075, 8)
    m.drips(np.stack([m.rng.normal(0, .07, 150), m.rng.uniform(16, 26.2, 150), H + m.rng.normal(.06, .05, 150)], 1), 1.6, .045)
    m.deck("planks", s0 + .02, f0, 1., step=.6, worn=eat, cols=33)
    m.deck("hole", s0 + .10, f0, 1., -.8, width=.93)
    for side in (-1, 1):                                                                   # the iron waterway along the edge of the decks
        for a_, b_, up in ((f0, .995, 2.58), (s0 + .1, f0, .05)):
            e = m.at_(np.linspace(a_, b_, 70), 1., side) * [.995, 1, 1] + [0, up, 0]
            g = np.stack([e, e + [0, .16, 0], e + [-side * .07, .16, 0], e + [-side * .09, .03, 0], np.stack([side * np.maximum(np.abs(e[:, 0]) - .55, 0), e[:, 1] + .03, e[:, 2]], 1)], 1)
            m.sheet_("rust", g if side < 0 else g[::-1], True)
    fy = lambda z: float(m.top(m.s_of(z))) + 2.6
    x = np.linspace(-1, 1, 9)
    w = float(m.half(f0, 1.))
    e = np.stack([np.repeat((x * w)[:, None], 3, 1), float(m.top(f0)) + np.repeat(np.array([[0, 1.3, 2.55]]), 9, 0), np.full((9, 3), float(m.z(f0, 1.)))], -1)
    m.sheet_("rust", e, True)
    for k in (-.6, -.25, .25, .6):
        m.box_("hole", (k * w, float(m.top(f0)) + 1.1, float(m.z(f0, 1.)) - .05), (.45, .95, .05))
    y = fy(H - 7)
    m.bar("iron", (0, y, H - 6.2), (0, y + 1.0, H - 6.2), .22, 10)                     # the anchor crane, its jib lies forward
    m.line("iron", [(0, y + 1.0, H - 6.5), (.04, y + 1.18, H - 4), (.02, y + 1.2, H - 1.9)], .10, 10)
    m.line("iron", [(.02, y + 1.2, H - 1.9), (.1, y + .5, H - 1.6), (.3, y + .06, H - 1.8), (.7, y + .05, H - 2.6)], .02, 5)
    m.lathe("iron", [(.30, 0), (.30, .5), (.36, .55), (.2, .56)], 14, (0, y - .1, H - 6.2))
    for d in (-1, 1):                                                                     # the spare anchor in its shallow well: shank, arms, flukes
        m.bar("iron", (0, y + .18, H - 2.6), (d * .95, y + .22, H - 3.0), (.16, .10), 8)
        m.bar("iron", (d * .95, y + .22, H - 3.0), (d * 1.05, y + .20, H - 4.2), (.20, .05), 8)
        m.box_("rust", (d * 1.35, y + .03, H - 4.4), (.05, .14, 2.0))
    m.bar("iron", (0, y + .18, H - 2.6), (0, y + .20, H - 5.6), (.13, .10), 8)
    for s_ in (-1, 1):
        for z, r in ((H - 15, .46), (H - 20, .56)):                                      # capstans and windlass drums
            m.lathe("bronze", [(0, 0), (r * 1.15, 0), (r, .22), (r * .62, .55), (r * .66, .8), (r, 1.0), (r * .9, 1.12), (0, 1.18)], 20, (s_ * 2.2, fy(z), z))
            m.drips(np.stack([s_ * 2.2 + r * .95 * np.cos(np.arange(26)), np.full(26, fy(z) + 1.0), z + r * .95 * np.sin(np.arange(26))], 1), .5, .02)
        c = np.array([[s_ * 1.5, 0, H - 9], [s_ * 1.7, 0, H - 13], [s_ * 1.8, 0, H - 18.4]])
        for a, b in zip(c, c[1:]):                                                         # the great chains, link by link
            n = int(np.linalg.norm(b - a) / .36)
            for i in range(n):
                p = a + (b - a) * (i + .5) / n
                p[1] = fy(p[2]) + (.27 if i % 2 else .33)
                m.link("iron", p, b - a, .235, .045, bool(i % 2))
        for z in (H - 11, H - 24, H - 31):
            t = float(m.half(m.s_of(z), 1.)) - .9
            for d in (-.5, .5):
                m.lathe("iron", [(0, 0), (.33, 0), (.23, .07), (.22, .55), (.31, .62), (0, .66)], 14, (s_ * t, fy(z + d), z + d * 1.4))
        p = m.at_(.945, .86, s_)                                                          # the bower anchors, still housed: shank up the hawse pipe, flukes against the side
        t = m.at_(.955, .86, s_) - m.at_(.935, .86, s_)
        t /= np.linalg.norm(t)
        o = np.array([s_ * abs(t[2]), .0, abs(t[0])])                                     # outwards from the plates
        put = lambda a, b, c: p + t * a + np.array([0, 1., 0]) * b + o * c
        turn = np.linspace(0, math.tau, 21)
        m.sheet_("hole", np.stack([np.stack([put(k * .62 * math.cos(q), 1.05 + k * .75 * math.sin(q), .16 + .16 * math.sin(q) * k) for q in turn]) for k in (0, .5, 1.)], 1), True)
        m.line("rust", np.array([put(.66 * math.cos(q), 1.05 + .8 * math.sin(q), .17 + .17 * math.sin(q)) for q in turn]), .13, 8)
        m.line("iron", np.array([put(0, 1.35, .05), put(0, .3, .42), put(0, -.95, .62)]), .19, 9)
        m.line("iron", np.array([put(a, -1.0 + .05 * abs(a), .62) for a in np.linspace(-1.5, 1.5, 9)]), .29, 9)
        for d in (-1, 1):
            m.line("iron", np.array([put(d * 1.2, -1.0, .66), put(d * 1.22, -.35, .80), put(d * 1.12, .35, .74), put(d * .98, .95, .60)]), .24, 8)
            m.box_("iron", put(d * 1.2, -.1, .74), (.20, .62, .28))
        bar = np.array([put(a, -1.2, .66) for a in np.linspace(-1.6, 1.6, 12)])
        m.tufts(bar, 34, 2.1, .04)
        m.tufts(np.array([put(-1.3, -.7, .95), put(1.3, -.7, .95)]), 14, 1.0, .03)
        m.sheet_("rust", np.array([[put(a, -1.32, c) for c in (-.1, .5, .95)] for a in np.linspace(-1.9, 1.9, 9)]), True)      # the ledge under it
        for z in (H - 26, H - 34):
            m.lathe("rust", [(.27, 0), (.27, 1.0), (.46, 1.45), (.40, 1.46), (.2, 1.05)], 16, (s_ * 4.2, fy(z), z))
    m.hatch((0, fy(H - 27), H - 27), (1.9, 2.5), .95, 3)                                  # hatch no. 1: its cover lies away on the mud
    for s_ in (-1, 1):                                                                    # the breakwater
        m.sheet_("rust", np.array([[(0, fy(H - 23), H - 21.5), (0, fy(H - 23) + 1.3, H - 21.6)], [(s_ * 7, fy(H - 24), H - 24.5), (s_ * 7, fy(H - 24) + 1.0, H - 24.6)]], float), True)
    for _ in range(90):                                                                   # what fell on the decks: plates, pipes, tangles of wire
        z = m.rng.uniform(H - 52, H - 8)
        x = m.rng.uniform(-.85, .85) * float(m.half(m.s_of(z), 1.))
        c = np.array([x, float(m.top(m.s_of(z))) + (2.8 if z > H - 39 else .22), z])
        d = np.array([m.rng.normal(), .08 * m.rng.normal(), m.rng.normal()])
        d *= m.rng.uniform(.3, 1.3) / np.linalg.norm(d)
        if m.rng.random() < .6:
            t = np.linspace(-1, 1, 5)[:, None]
            m.line("iron", c + t * d + .09 * m.rng.normal(size=(5, 3)) * [1, .4, 1] + [0, .06, 0], m.rng.uniform(.02, .06), 5)
        else:
            u, v = np.meshgrid(np.linspace(-1, 1, 5), np.linspace(-1, 1, 4), indexing="ij")
            g = c + u[..., None] * d * .8 + v[..., None] * np.cross(d, [0, 1, 0]) * m.rng.uniform(.3, .9)
            g[..., 1] += .10 + .16 * wob(g, 1.3, x)
            m.sheet_("rust", g, True, worn=lambda P, c=c: np.clip(.25 + .5 * np.linalg.norm(P - c, axis=1) / 1.1, 0, .9))
    # Well deck: two hatches, cranes with fallen jibs.
    wy = float(m.top(m.s_of(H - 47)))
    for z in (H - 43.5, H - 51):
        m.hatch((0, wy, z), (2.6, 2.4), 1.0, int(z))
    for s_ in (-1, 1):
        m.line("iron", np.array([(s_ * 7, wy, H - 48), (s_ * 7, wy + 1.2, H - 48), (s_ * 7.03, wy + 3.0, H - 47.96)]), .27, 10)
        a_, b_ = np.array([s_ * 7, wy + 2.7, H - 47.9]), np.array([s_ * 5.2, wy + 4.0, H - 40.])       # the jib: two chords and the lacing between them
        for d_ in (-.17, .17):
            m.line("iron", a_ + (b_ - a_) * np.linspace(0, 1, 9)[:, None] + [d_, 0, 0] * np.linspace(1, .3, 9)[:, None], .06, 6)
        for k_ in np.linspace(.04, .94, 15):
            m.bar("iron", a_ + (b_ - a_) * k_ + [-.17 * (1 - .7 * k_), 0, 0], a_ + (b_ - a_) * (k_ + .05) + [.17 * (1 - .7 * k_), 0, 0], .03, 5)
        m.tufts(a_ + (b_ - a_) * np.linspace(0, 1, 9)[:, None], 22, .7, .03)
        m.box_("rust", (s_ * 7.1, wy + 1.0, H - 48.9), (.45, .5, .4))
        m.rail("rustpale", m.at_(np.linspace(w0, f0, 10), 1., s_), 1.1, 1.5, 3, .1)
    # Superstructure: B, A and the boat deck; the front with its windows still stands.
    front = H - 56
    m.house(brk + 9, front, 14.0, 19.7, 22.4, "rust", (2.1, 1.0, 1.0), "planks", .6, back=False)
    m.house(brk + 10.5, front - 2.5, 13.8, 22.4, 25.1, "rust", (2.3, 1.4, 1.5), "planks", 1.4, back=False)
    m.house(brk + 12, front - 7, 9.6, 25.1, 27.7, "rust", (2.4, .9, 1.1), "planks", .4, back=False)
    m.rail("rustpale", [(s_ * 13.6 if s_ else 0, 25.2 + .25, front - 4 + (1.4 if not s_ else 0)) for s_ in (-1, 0, 1)], gone=.45)
    for s_ in (-1, 1):
        m.rail("rustpale", [(s_ * 13.5, 25.25, z) for z in (front - 8, front - 28, front - 46)], gone=.35)
        m.house(front - 18, front - 9.5, 9.6, 25.1, 27.7, "rust") if s_ < 0 else None
    m.davits(front - 46, front - 6, 25.1, 13.3, 9.5)
    m.lathe("bronze", [(0, 0), (.42, 0), (.3, .15), (.2, .9), (.34, 1.05), (.34, 1.2), (0, 1.25)], 18, (0, 25.45, front - 6.4))   # the telemotor, all that is left of the wheel
    for z, r in ((front - 21, 3.0), (front - 24 - 8, 3.4), (front - 24 - 33, 3.0)):        # where the funnels stood, and the hole of the grand staircase
        a = np.linspace(0, math.tau, 25)
        for q, mat in ((np.linspace(0, r, 3), "hole"),):
            g = np.stack([q[None] * np.cos(a)[:, None], np.full((25, 3), 27.95), z + 1.25 * q[None] * np.sin(a)[:, None]], -1)
            m.sheet_(mat, g[::-1], True)
        g = np.stack([r * np.cos(a)[:, None] * np.ones((1, 3)), 27.7 + np.array([[0, .5, .9]]) + .35 * np.sin(3 * a + z)[:, None] * [0, .5, 1], z + 1.25 * r * np.sin(a)[:, None] * np.ones((1, 3))], -1)
        m.sheet_("rust", g, True)
    for s_ in (-1, 1):
        for z in np.arange(front - 48, front - 14, 5.5):                                   # ventilators and lockers on the boat deck
            m.box_("rust", (s_ * m.rng.uniform(3.5, 7), 28.2, z), (.7, .6, .9))
            m.lathe("rustpale", [(.2, 0), (.2, .9), (.36, 1.25), (.31, 1.26), (.15, .9)], 12, (s_ * 7.8, 27.7, z + 2))
    m.mast(H - 47, wy, 0, .42, fall=(1.6, 27.4, front - 12), m="iron")                    # the foremast lies back on the bridge
    for k, y_ in enumerate(np.arange(4, 13) * 1.83):                                       # under the laps of the strakes, thick here and none there
        for side in (-1, 1):
            z_ = np.linspace(brk + 6, H - 1.5, 80)
            line = m.at_(m.s_of(z_), np.clip(y_ / m.top(m.s_of(z_)), 0, .99), side) + [side * .035, 0, 0]
            m.tufts(line, 8 + 2 * k, 1.1, .034, holes=lost)
            m.aprons(line, side, 16 + 5 * k, (.45, 1.5), lost)
    for s_ in (-1, 1):                                                                    # eaves of the decks above
        for x_, y_ in ((14.05, 22.3), (13.85, 25.0), (9.65, 27.6)):
            z_ = np.linspace(brk + 12, front - (7.5 if y_ > 27 else 3), 30)
            w_ = np.minimum(x_, m.half(m.s_of(z_), .98) * .985 + .05)
            m.tufts(np.stack([s_ * w_, y_ + m.top(m.s_of(z_)) - m.D, z_], 1), 120, 1.1, .03)
    for y_, z_ in ((22.3, front + .65), (25.0, front - 1.0)):
        x_ = np.linspace(-13.5, 13.5, 20)
        m.tufts(np.stack([x_, 0 * x_ + y_ + float(m.top(m.s_of(front))) - m.D, z_ - (x_ / 13.5) ** 2 * (.6 if y_ < 23 else 1.4)], 1), 90, 1.2, .032)
    for k, y_ in enumerate((8.5, 11.2, 14., 16.8, 19.6, 22.4, 25.1)):                      # the decks broke like a stack of cards and slope to the mud
        u, x = np.linspace(0, 1, 42), np.linspace(-1, 1, 33)
        z = brk + 11 - (15 + .7 * k) * u ** .8
        w = np.minimum(13.4, m.half(m.s_of(z), min(.98, y_ / 21))) * (1 + .05 * u)
        g = np.stack([x[None] * w[:, None], np.repeat((y_ - (y_ - 1.2 - 1.05 * k) * sm(0, 1, u) ** 1.25)[:, None], 33, 1), np.repeat(z[:, None], 33, 1)], -1)
        a_ = u[:, None] ** .8
        g[..., 1] += a_ * (1.5 * wob(g, 9, k) + .95 * wob(g, 3.6, k + 9) + .42 * wob(g, 1.7, k + 4))
        g[..., 2] += a_ * 1.6 * wob(g, 6, k + 20)
        m.sheet_("planks" if k > 4 else "rust", g[:, ::-1], True, worn=lambda P, k=k, z1=z[-1], z0=z[0]: np.clip(.22 + .55 * np.clip((z0 - P[:, 2]) / (z0 - z1), 0, 1) ** 2.2 + .6 * (wob(P, 5, k + 40) - .25), 0, 1))
        m.tufts(g[-3], 40, 1.0, .03, holes=None)
        for _ in range(26):                                                                # beams and pipes that stick out of the pack
            i, c = m.rng.integers(12, 41), m.rng.integers(1, 32)
            d = np.array([m.rng.normal(0, .5), m.rng.uniform(-.6, .3), -1.]) * m.rng.uniform(.8, 2.8)
            m.line("iron", g[i, c] + np.array([0 * d, d * .5 + m.rng.normal(0, .12, 3), d]), m.rng.uniform(.03, .10), 6)
    # The hull bends where it hit; the decks lie on each other at the break.
    m.bend(lambda p: smash(p, 38, brk, 6.5, .62, 2))
    def fallen(p):
        """The houses: every deck higher up is further gone, roofs hang between the walls that still stand, walls lean out and buckle."""
        up, x, z = sm(19.5, 28, p[:, 1]) * sm(79, 72, p[:, 2]), p[:, 0], p[:, 2]
        room = .5 + .5 * np.cos(np.clip(x / 10.5, -1, 1) * math.pi)
        pit = np.clip(.5 + 1.1 * wob(np.stack([x * .5, 0 * x, z], 1), 17, 42), 0, 1.5)
        q = p.copy()
        q[:, 0] += .20 * wob(p, 14, 3) + .07 * wob(p, 4.2, 8) + up * (.75 * wob(p, 13, 41) + .30 * wob(p, 4.6, 44)) + np.sign(x) * up ** 2 * .5
        q[:, 1] += .12 * wob(p, 11, 5) - up * (2.1 * room * pit + .35 * np.maximum(0, wob(p, 6, 45))) + up * .16 * wob(p, 3.1, 46)
        q[:, 2] += up * (.55 * wob(p, 9, 43) + .22 * wob(p, 3.7, 47))
        return q
    m.bend(fallen)
    m.bend(lambda p: p - np.stack([0 * p[:, 0], 4.6 * sm(30, -10, p[:, 2]), 0 * p[:, 0]], 1) * 0.35)
    tilt = math.atan2(11.5, 140)
    m.pose(kit.turn(tilt, "X"))
    P = np.concatenate([m.flat(p) for p, _ in m.parts.values()])
    stemy = P[np.abs(P[:, 2] - P[:, 2].max()) < 3][:, 1].min()
    m.pose(kit.move(0, -stemy - 14.6, -64))
    # The wall of mud the bow threw up, plates beside the break.
    m.mound(-75, 88, 1.5, 13)
    for foot in m.foot:
        m.crumbs(6500, foot, 1.1)
        m.crumbs(600, foot, 3.5, (.05, .24), "mud")
    m.spill(46, (-24, 24, -84, -66), big=3.2)
    m.spill(30, (-26, -15, -60, 40), big=1.8)
    m.spill(30, (15, 26, -60, 40), big=1.8)
    return m.done()


def titanic_stern():
    """About 105 m, wrecked by the water and the fall: decks peeled aft, sides thrown out, screws lifted clear of the mud."""
    m = titanic()
    H = 134.55
    brk = -H + 105
    s1 = float(m.s_of(brk))
    torn = lambda p: wob(p, 12, 7) + .7 * wob(p, 5, 1) > 1.25 - .95 * sm(-85, brk, p[..., 2]) * sm(3, 14, p[..., 1])
    rim = lambda p: p[..., 1] - m.top(m.s_of(p[..., 2])) > .2 - 1.5 * wob(p, 9, 21) - 1.2 * wob(p, 3.3, 22) - 5 * sm(-70, brk, p[..., 2])
    m.hull(-1, s1, step=.9, holes=lambda p: torn(p) | rim(p), above="rust", below="hullred", water=.50, deck=None, ends=False, dark=False)
    x, y = np.meshgrid(np.linspace(-1, 1, 9), np.linspace(0, 17, 6), indexing="ij")          # the bulkhead behind the engines
    g = np.stack([x * m.half(s1 - .17, np.clip(y / 21, .02, 1)) * .97, y, brk - 21.5 + 1.2 * wob(np.stack([x * 13, y, 0 * y], -1), 9, 2)], -1)
    m.sheet_("rust", g, True)
    for v in (.60, .735):
        m.ports(v, -.9, s1 - .1, 2.6, .19, .35, rim=True)
    for v in (.32, .41, .50, .60, .69, .78, .87, .995):
        for side in (-1, 1):
            m.drip_edge(m.at_(np.linspace(-.97, s1 - .03, 50), v, side) + [side * .06, 0, 0], 2.4, .5, .07, .45, lambda p: torn(p) | rim(p + [0, .5, 0]))
    gone = lambda g, k: (lambda c: wob(c, 11, k + 3) + .7 * wob(c, 3.4, k + 1) < .75 - .75 * sm(-75, brk - 15, c[..., 2]))((g[:-1, :-1] + g[1:, 1:])[:, ::-1] / 2)
    for k, y in enumerate((8, 11, 14, 17, 19.7, 22.3, 25)):                               # decks, torn and folded over each other
        z = np.linspace(-H + 8 + (k > 3) * 14, brk - (1, 5, 13, 17, 21, 27, 33)[k], 96)
        x = np.linspace(-1, 1, 27)
        w = np.minimum(13.6, m.half(m.s_of(z), min(.98, y / 21)))
        g = np.stack([x[None] * w[:, None], np.full((96, 27), float(y)), np.repeat(z[:, None], 27, 1)], -1)
        fore = sm(-70, brk - 10, g[..., 2])                                                # worse and worse towards the break
        g[..., 1] += (1.2 + 1.3 * fore) * wob(g, 16, k) + (.6 + .9 * fore) * wob(g, 6, k + 9) + (.15 + .3 * fore) * wob(g, 2.3, k + 4)
        g[..., 2] += (1 + 3 * fore) * wob(g, 7, k + 20)
        g[..., 1] -= (2.5 + 3 * m.rng.random()) * np.clip((g[..., 2] - z[-1] + 9) / 9, 0, 1.4) ** 2          # the ends hang down
        m.sheet_("rust" if k % 2 else "rustpale", g[:, ::-1], True, gone(g, k))
        for e in (g[:, 0], g[:, -1], g[-1]):                                              # rust hangs from every torn edge
            m.drip_edge(e, 1.9, .32, .065, .3)
    for s_ in (-1, 1):                                                                    # the two reciprocating engines, four cylinders each, stand in the break
        for k in range(4):
            z = brk + 1 - k * 4.1
            r = (1.4, 1.9, 2.4, 2.4)[k]
            m.lathe("iron", [(0, 0), (r * 1.08, 0), (r * 1.08, .3), (r, .4), (r, 3.0), (r * 1.08, 3.1), (r * 1.08, 3.4), (r * .8, 3.7), (0, 3.8)], 28, (s_ * 4.3, 8.4, z))
            for a in (-1, 1):
                m.sheet_("iron", np.array([[(s_ * 4.3 + a * 2.6, 0, z - 1.0), (s_ * 4.3 + a * 1.4, 8.4, z - .7)], [(s_ * 4.3 + a * 2.6, 0, z + 1.0), (s_ * 4.3 + a * 1.4, 8.4, z + .7)]], float), True)
            m.bar("iron", (s_ * 4.3, 1.2, z), (s_ * 4.3, 8.5, z), .28, 10)
            m.bar("iron", (s_ * 4.3 - 1.9, 11, z + 1.7), (s_ * 4.3 + 1.9, 11, z + 1.7), .5, 10)
        m.bar("iron", (s_ * 4.3, 1.4, brk + 3), (s_ * 4.3, 1.4, brk - 18), .4, 12)
    m.screws(-H * .885, 5.6, 7.0, 3.58)
    g = np.stack(np.meshgrid(np.linspace(-H * .90, -H * .965, 6), np.linspace(-2, 12, 9), indexing="ij"), -1)
    m.sheet_("rust", np.stack([.12 + 0 * g[..., 0], g[..., 1], g[..., 0]], -1), True)     # the rudder, deep in the mud
    # The poop deck lies folded back over itself.
    u, x = np.linspace(0, 1, 26), np.linspace(-1, 1, 11)
    w = m.half(m.s_of(-H + 34 - 24 * np.abs(2 * u - 1)), 1.)
    g = np.stack([x[None] * w[:, None] * .97, np.repeat((20.6 + 3.6 * np.sin(u * math.pi) + 1.6 * u)[:, None], 11, 1), np.repeat((-H + 32 - 26 * u + 3 * np.sin(u * 7))[:, None], 11, 1)], -1)
    g[..., 1] += .8 * wob(g, 7, 3)
    m.sheet_("rustpale", g[:, ::-1], True)
    for e in (g[:, 0], g[:, -1], g[-1]):
        m.drip_edge(e, 2.2, .2, .07, .2)
    for z in np.arange(-H + 12, brk - 10, 4.5):                                            # frames that stand out of the torn sides
        for s_ in (-1, 1):
            p = m.at_(float(m.s_of(z)), np.linspace(.35, 1.05, 6), s_)
            p[:, 0] += s_ * np.linspace(0, 1, 6) ** 2 * m.rng.uniform(.5, 5)
            p[1:, 2] += m.rng.normal(0, .35, 5)
            m.line("rust", p, .14)
            m.drip_edge(p[2:], 1.1, .4, .045, .3)
    for k in range(4):
        m.bar("iron", (m.rng.uniform(-8, 8), 24, brk - 20 - 14 * k), (m.rng.uniform(-14, 14), 21 + 4 * m.rng.random(), brk - 30 - 14 * k), .3, 8)

    def crash(p):
        q, k = p.copy(), sm(-H + 18, brk, p[:, 2])
        up = sm(4, 20, p[:, 1])
        q[:, 0] = p[:, 0] * (1 + (.12 + .38 * k) * up) + (1.2 + 1.6 * k) * up * wob(p, 17, 2)
        q[:, 1] = p[:, 1] * (1 - .30 * k * up) + (.5 + 1.3 * k) * up * wob(p, 13, 6)
        q[:, 2] = p[:, 2] + 1.2 * up * wob(p, 15, 9)
        return q
    m.bend(crash)
    m.pose(kit.move(0, -3.2, H - 52) @ kit.turn(math.radians(-1.5), "X"))
    m.mound(-26, 56, 1.8, 11)
    for foot in m.foot:
        m.crumbs(3500, foot, 1.6)
        m.crumbs(350, foot, 3.5, (.05, .24), "mud")
    m.spill(120, (-34, 34, 44, 66), big=3.8)
    for _ in range(26):                                                                    # beams and pipes that lean out of the break
        a = np.array([m.rng.uniform(-13, 13), m.rng.uniform(2, 13), m.rng.uniform(28, 46)])
        t = np.linspace(0, 1, 6)[:, None]
        d = np.array([m.rng.normal(0, 3), m.rng.uniform(-7, 3), m.rng.uniform(3, 11)])
        p = a + t * d + [0, -1.5, 0] * t ** 2 + .15 * m.rng.normal(size=(6, 3))
        m.line("rust", p, m.rng.uniform(.07, .2), 6)
        m.drip_edge(p, 1.4, .3, .05, .2)
    m.spill(90, (-32, -17, -45, 50), big=3.0)
    m.spill(90, (17, 32, -45, 50), big=3.0)
    return m.done()


def boiler(m, c, yaw, roll=0., sink=.6, r=2.4, L=3.6):
    """A single-ended Scotch boiler: three furnaces below, the tubes above."""
    with m.at(kit.move(c[0], r - sink, c[1]) @ kit.turn(yaw, "Y") @ kit.turn(math.pi / 2, "X") @ kit.turn(roll, "Y")):
        m.lathe("rust", [(0, -L / 2), (r * .96, -L / 2), (r, -L / 2 + .12), (r, L / 2 - .12), (r * .96, L / 2), (0, L / 2)], 40)
        for y in (-L * .25, L * .25):
            m.ring("iron", (0, y, 0), r + .01, .06, n=40, m=6)
        for a in (-.75, 0, .75):
            q = (math.sin(a) * r * .60, L / 2, -math.cos(a) * r * .60)
            m.ring("iron", q, .56, .07, n=20, m=6)
            m.lathe("hole", [(0, .03), (.54, .03)], 20, q)
        t = np.linspace(0, math.tau, 6)
        for i in range(-7, 8):
            for j in range(0, 6):
                x, z = i * .24, .25 + j * .24
                if math.hypot(x, z) < r * .82:
                    c0 = np.array([x, L / 2 + .015, z])
                    ring = c0 + .07 * np.stack([np.cos(t), 0 * t, np.sin(t)], 1)
                    P = np.stack([np.repeat(c0[None], 5, 0), ring[1:], ring[:-1]], 1).reshape(-1, 3)
                    m.tris("hole", P, np.repeat([[0, 1., 0]], 15, 0))
        for k in range(40):
            a = math.tau * k / 40
            m.box_("iron", (math.cos(a) * r * .9, L / 2 + .02, math.sin(a) * r * .9), (.05, .03, .05))


def titanic_boilers():
    """The five single-ended boilers of boiler room 1: what Argo's camera saw first, on 1 September 1985."""
    m = Wreck("titanic-boilers")
    for (x, z), yaw, roll, sink in zip(((0, 0), (13, 9), (-15, 6), (8, -17), (-9, -22)), (.3, 1.9, 4.0, 2.7, 5.4), (.2, 1.4, 2.8, .7, 4.1), (.7, .5, 1.0, .6, .8)):
        boiler(m, (x, z), yaw, roll, sink)
    m.spill(150, (-34, 34, -40, 32), big=1.5)
    coal(m, 500, 34)
    return m.done()


def coal(m, count, r):
    a, d = m.rng.uniform(0, math.tau, count), r * np.sqrt(m.rng.random(count))
    m.lumps(np.stack([np.cos(a) * d, 0 * a, np.sin(a) * d], 1), .04 + .11 * m.rng.random(count) ** 3, "iron", 1.3)
    a, d = m.rng.uniform(0, math.tau, count * 5), r * np.sqrt(m.rng.random(count * 5))
    m.lumps(np.stack([np.cos(a) * d, 0 * a, np.sin(a) * d], 1), .015 + .04 * m.rng.random(count * 5) ** 2, "drip")


def titanic_debris():
    """A patch of the debris field between the halves: a piece of the double bottom, plates, a crushed funnel, crates of dishes, coal."""
    m = Wreck("titanic-debris")
    u, v = np.meshgrid(np.linspace(-9, 9, 26), np.linspace(-13, 13, 32), indexing="ij")    # the double bottom, keel up
    for y, mat in ((1.8, "hullred"), (.35, "rust")):
        g = np.stack([u, y + .3 * wob(np.stack([u, 0 * u, v], -1), 9, 2) - .012 * u ** 2, v], -1)
        m.sheet_(mat, g[:, ::-1], True, np.hypot(g[:-1, :-1, 0] / 9, g[:-1, :-1, 2] / 13)[:, ::-1] + .22 * wob(g[:-1, ::-1][:, :-1], 7, 5) < .98)
    for z in np.arange(-11, 12, 1.8):
        w = 8.2 * math.sqrt(max(.05, 1 - (z / 13) ** 2))
        m.sheet_("rust", np.array([[(-w, .3, z), (-w, 1.2, z)], [w * np.array([1, 0, 0]) + [0, .3, z], w * np.array([1, 0, 0]) + [0, 1.2, z]]], float), True)
    a, k = np.linspace(0, math.tau, 33), np.linspace(-9, 9, 20)                           # a funnel, flat as a trodden can
    g = np.stack([31 + 3.6 * np.cos(a)[:, None] + .0 * k[None], .55 + .5 * np.sin(a)[:, None] + .25 * np.sin(k * .9)[None] * np.ones((33, 1)), 6 + np.repeat(k[None], 33, 0)], -1)
    g += .35 * wob(g, 4, 1)[..., None] * np.array([.6, .6, .4])
    m.sheet_("rustpale", g[::-1], True)
    r = m.rng
    for i in range(3):                                                                    # dishes still in the rows in which they were packed
        with m.at(kit.move(-22 + 5 * i, .03, -16 + 9 * i) @ kit.turn(i * 1.1, "Y")):
            for j in range(26):
                m.lathe("hullwhite", [(0, 0), (.09, .004), (.13, .025), (.125, .03), (.085, .012), (0, .01)], 14, (j * .055, .12, r.uniform(-.02, .02)), (1, .28, 0))
    for _ in range(70):
        m.lathe("hullwhite", [(0, 0), (.09, .004), (.13, .025), (.125, .03), (.085, .012), (0, .01)], 12, (r.uniform(-38, 38), .02, r.uniform(-38, 38)), (r.uniform(-.4, .4), 1, r.uniform(-.4, .4)))
    for _ in range(3):                                                                    # a bench end, a bollard, a davit
        x, z = r.uniform(-30, 30), r.uniform(-34, 34)
        m.line("iron", [(x, .1, z), (x + 1.8, .12, z + .4), (x + 2.6, .5, z + .6), (x + 3.0, 1.3, z + .7)], .1, 8)
    m.spill(330, (-42, 42, -42, 42), big=1.9)
    coal(m, 700, 42)
    return m.done()


# ------------------------------------------------------------- other ships -----
def britannic():
    """The Titanic's sister, almost whole, on her starboard side; the bow is bent where it met the bottom first."""
    m = liner("britannic", 269.1, 28.7, 19.7, 3, (-.60, .55), [(z, 3.4, 0, False) for z in (.33, .12, -.09, -.30)], [(.62, 34), (-.66, 34)], screw=(2, 3.58), sheer=(2.2, 3.4), hullcolour="hullwhite")
    m.bend(lambda p: p + np.stack([-7 * sm(88, 134, p[:, 2]) ** 1.5, 2.5 * sm(92, 134, p[:, 2]) * wob(p, 13, 1), -5 * sm(96, 134, p[:, 2])], 1))
    lay(m, 84, 3.5, crush=.12)
    for k, z in enumerate((70, 22, -30, -64)):                                            # funnels lie apart
        with m.at(kit.move(-31 - 5 * (k % 2), 2.2, z) @ kit.turn(1.3 + k, "Y") @ kit.turn(math.pi / 2, "X")):
            m.funnel(0, -9, 3.4, 19, 0, "rustpale")
    m.spill(60, (-34, -22, -110, 110))
    return m.done()


def lusitania():
    """Fallen in on herself: the hull lies on the starboard side and has lost more than half its height."""
    m = liner("lusitania", 239.9, 26.8, 18.4, 3, (-.60, .50), [(z, 3.6, 0, False) for z in (.30, .11, -.08, -.27)], [(.58, 20)], screw=(2, 2.6))
    lay(m, 64, 2.5, crush=.95)
    m.bend(lambda p: p + np.stack([1.4 * wob(p, 21, 3), .9 * sm(2, 8, p[:, 1]) * wob(p, 9, 4), 1.2 * wob(p, 25, 5)], 1))
    m.spill(260, (-26, 26, -105, 105), big=3.2)
    return m.done()


def empress():
    m = liner("empress-of-ireland", 173.7, 20.0, 14.0, 2, (-.45, .42), [(.12, 2.5, 0, False), (-.12, 2.5, 0, False)], [(.62, 18), (-.60, 18)], screw=(2, 2.4), stem=.01, step=2.)
    lay(m, 66, 3.5, crush=.25)
    m.spill(80, (-20, 20, -80, 80))
    return m.done()


def doria():
    m = liner("andrea-doria", 213.8, 27.5, 16.5, 4, (-.52, .40), [(-.02, 5., 10, False)], [(.10, 14)], screw=(2, 2.6), stem=.055, counter=.03, rows=(.55, .68, .80, .91))
    lay(m, 78, 3., crush=.75)
    m.bend(lambda p: p + np.stack([-6 * sm(70, 106, p[:, 2]), -2.2 * sm(66, 74, p[:, 2]), 4 * sm(66, 72, p[:, 2])], 1))   # the bow has broken away
    m.spill(160, (-34, -8, -95, 95), big=3.)
    return m.done()


def nakhimov():
    m = liner("admiral-nakhimov", 174.3, 21.0, 13.5, 3, (-.50, .45), [(.10, 2.7, 9, True), (-.14, 2.7, 9, True)], [(.60, 22), (-.62, 22)], screw=(2, 2.4), stem=.01, hullcolour="hullwhite", boats=.6, step=2.)
    lay(m, 58, 2.5, crush=.12)
    return m.done()


def dona_paz():
    m = liner("dona-paz", 93.1, 13.6, 7.6, 3, (-.72, .56), [(-.42, 1.7, 5, True)], [(.10, 9)], screw=(2, 1.5), stem=.05, counter=.03, hullcolour="hullwhite", rows=(.62, .84), sheer=(.8, 2.2), step=1.6)
    lay(m, 0, 1.2, crush=.06)
    return m.done()


def gustloff():
    """Three pieces: bow and stern keep their shape, the middle has been flattened."""
    m = Ship("wilhelm-gustloff").lines(208.5, 23.6, 15.5, stem=.03, counter=.03)
    for a, b in ((-1, -.36), (-.33, .34), (.40, 1)):
        m.hull(a, b, above="rust", step=2.)
        for v in (.62, .76, .89):
            m.ports(v, max(a, -.9) + .03, min(b, .92) - .03, 3.)
        m.spikes(120, max(a, -.9), min(b, .95))
    m.house(-86, -40, 10.8, 15.5, 18.1, "rust")
    m.house(-32, 34, 10.8, 15.5, 18.1, "rust")
    m.house(-28, 30, 9.8, 18.1, 20.7, "rustpale")
    m.house(43, 58, 9, 15.5, 18.1, "rust")
    m.screws(-92, 3.6, 5, 2.5)

    def fall(p):
        q, mid = p.copy(), sm(-37, -31, p[:, 2]) * (1 - sm(33, 39, p[:, 2]))
        q[:, 1] = p[:, 1] * (1 - .68 * mid) + (.4 + 1.1 * mid) * wob(p, 11, 2)
        q[:, 0] = p[:, 0] * (1 + .28 * mid) + .5 * wob(p, 13, 3) + 5 * sm(36, 42, p[:, 2])
        q[:, 2] = p[:, 2] + 5 * sm(36, 42, p[:, 2]) - 4 * (1 - sm(-37, -34, p[:, 2]))
        return q
    m.bend(fall)
    lay(m, 9, 2.5)
    m.spill(260, (-20, 20, -42, 48), big=3.)
    return m.done()


def estonia():
    """A ferry with car decks: over on the starboard side, almost keel up, without the bow visor."""
    m = Ship("estonia").lines(155.4, 24.2, 13.6, sheer=(.3, 1.0), stem=.05, counter=.02, fore=(.60, .34), aft=(.42, .06), bilge=.22)
    m.hull(-1, .955, above="hullwhite", below="hullblue", water=.5, step=2.)
    g = np.stack(np.meshgrid(np.linspace(-3.2, 3.2, 5), np.linspace(6.5, 13, 5), indexing="ij"), -1)
    m.sheet_("hole", np.stack([g[..., 0], g[..., 1], np.full((5, 5), 73.6)], -1)[::-1], True)
    for k in range(4):
        m.house(-74 + k * 2.2, 60 - 5 * k, 12.0 - .3 * k, 13.6 + 2.7 * k, 16.3 + 2.7 * k, "hullwhite", (2.0, 1.2, .9), "rustpale", 2.)
    m.house(-52, -34, 5.5, 24.4, 33, "hullwhite", None)
    m.screws(-68, 2.6, 5.2, 2.)
    lay(m, 122, 4.)
    return m.done()


def endurance():
    """A three-masted barquentine of oak and greenheart; no worms live in that sea, the timber is whole. Masts down, rigging over the deck."""
    m = Ship("endurance").lines(43.9, 7.6, 5.6, sheer=(1.5, 1.7), stem=.07, counter=.07, fore=(.62, .34), aft=(.7, .30), bilge=.42)
    m.hull(-1, 1, above="timber", below="timber", water=.6, step=.7)
    for v in np.arange(.34, 1.0, .055):                                                    # the strakes
        for side in (-1, 1):
            p = m.at_(np.linspace(-.985, .985, 46), v, side)
            m.line("timber", p + [side * .012, 0, 0], .028, 4)
    s = np.linspace(-.985, .985, 40)
    for side in (-1, 1):
        a = m.at_(s, 1., side)
        g = np.stack([a, a + [0, .45, 0], a + [0, .95, 0]], 1)
        m.sheet_("timber", g if side < 0 else g[::-1], True)
        m.line("timber", a + [0, .98, 0], .09, 6)
    y = lambda z: float(m.top(m.s_of(z)))
    m.box_("timber", (0, y(-13) + .95, -13), (1.7, .95, 3.6))
    m.box_("timber", (0, y(-4) + .55, -4), (1.3, .55, 1.8))
    m.box_("timber", (0, y(6) + .4, 6), (1.2, .4, 1.4))
    m.box_("timber", (0, y(12) + .85, 12), (1.6, .85, 1.7))
    for z in (-11, -14.5):
        for x in (-1.72, 1.72):
            m.box_("hole", (x, y(-13) + 1.1, z), (.03, .3, .4))
    k = np.arange(0, 25) / 24 * math.tau                                                   # the wheel at the stern stands
    wy, wz = y(-18.6) + 1.15, -18.6
    m.line("timber", np.stack([.72 * np.cos(k), wy + .72 * np.sin(k), np.full(25, wz)], 1), .05)
    for q in range(8):
        a = math.tau * q / 8
        m.bar("timber", (0, wy, wz), (1.0 * math.cos(a), wy + 1.0 * math.sin(a), wz), .035, 5)
    m.box_("timber", (0, y(-18) + .5, -18.1), (.3, .5, .35))
    m.bar("timber", (0, y(20) + .6, 20), (0, y(20) + 3.0, 29.5), (.26, .12), 10)           # bowsprit
    for z, end in ((12.5, (3.2, 3.6, -2.5)), (.5, (-3.6, 3.2, -14)), (-9.5, (2.8, 4.6, -22))):
        m.bar("timber", (0, y(z), z), (0, y(z) + 2.2, z), (.28, .27), 10)                    # stumps, the masts beside them
        m.bar("timber", (.2, y(z) + 1.4, z - .3), (end[0], end[1] + 2.6, end[2]), (.27, .12), 10)
        m.bar("timber", (end[0] - 5, end[1] + 1.8, end[2] + 6), (end[0] + 4, end[1] + 2.3, end[2] + 7.5), .11, 8)
    r = m.rng
    for _ in range(60):                                                                   # ropes hanging over the sides
        z0 = r.uniform(-18, 16)
        side = r.choice([-1, 1])
        p = m.at_(float(m.s_of(z0)), 1., side) + [side * .1, 1.0, 0]
        t = np.linspace(0, 1, 7)[:, None]
        q = np.array([r.uniform(-2, 2), y(z0) + 1.2, z0 + r.uniform(-5, 5)])
        g = q * (1 - t) + p * t - [0, .5, 0] * np.sin(t * math.pi)
        m.line("rope", np.vstack([g, p + [side * .2, -r.uniform(.5, 3.2), r.uniform(-.4, .4)]]), .025, 4)
    f = np.linspace(0, math.tau, 21)                                                       # the funnel leans on the deck
    g = np.stack([.62 * np.cos(f)[:, None] * np.ones((1, 4)), np.repeat(np.linspace(0, 3.2, 4)[None], 21, 0), .62 * np.sin(f)[:, None] * np.ones((1, 4))], -1)
    with m.at(kit.move(.6, y(-7) + .5, -7.4) @ kit.turn(1.1, "X")):
        m.sheet_("iron", g[::-1], True)
    m.box_("timber", (0, 2.6, -21.0), (.13, 2.4, .8))
    lay(m, 4, .9)
    m.spill(46, (-9, 9, -22, 24), ("timber",), 1.3)
    return m.done()


# ------------------------------------------------------------ warships -----
def prism(m, material, outline, y0, y1, top=1., roof=None):
    """An upright box over a convex outline of (x, z), narrowing to `top` of it."""
    o = np.array(outline, float)
    c = o.mean(0)
    a, b = np.column_stack([o[:, 0], np.full(len(o), y0), o[:, 1]]), np.column_stack([c[0] + (o[:, 0] - c[0]) * top, np.full(len(o), y1), c[1] + (o[:, 1] - c[1]) * top])
    P, N, mid = [], [], np.array([c[0], (y0 + y1) / 2, c[1]])

    def face(q, stuff):
        n = np.cross(q[1] - q[0], q[2] - q[0])
        n /= np.linalg.norm(n)
        if n @ (q.mean(0) - mid) < 0:
            q, n = q[::-1], -n
        k = [i for j in range(1, len(q) - 1) for i in (0, j, j + 1)]
        m.tris(stuff, q[k], np.repeat(n[None], len(k), 0))
    for i in range(len(o)):
        j = (i + 1) % len(o)
        face(np.stack([a[i], a[j], b[j], b[i]]), material)
    face(b, roof or material)


def oval(w, l, n=20, p=2.6):
    """Outline of a tower: half width, half length, squarer with a larger power."""
    t = np.arange(n) / n * math.tau
    e = lambda q: np.sign(q) * np.abs(q) ** (2 / p)
    return np.stack([w * e(np.cos(t)), l * e(np.sin(t))], 1)


def turret(m, at, w, l, h, guns, long, r, yaw=0., up=.03, material="hullgrey"):
    with m.at(kit.move(at) @ kit.turn(yaw, "Y")):
        prism(m, material, [(-w * .62, l), (w * .62, l), (w, l * .25), (w, -l * .7), (w * .6, -l), (-w * .6, -l), (-w, -l * .7), (-w, l * .25)], 0, h, .90)
        for k in range(guns):
            x = (k - (guns - 1) / 2) * w * (1.05 if guns == 2 else .68)
            m.bar("iron", (x, h * .52, l * .7), (x, h * .52 + long * up, l + long), (r * 1.5, r), 12)


def barbette(m, z, y, r, h=1.2):
    """The round pit a turret has fallen out of."""
    t = np.linspace(0, math.tau, 33)
    for q, mat in ((r, "hullgrey"), (r * .9, "rust")):
        g = np.stack([np.repeat((q * np.cos(t))[:, None], 3, 1), np.repeat(np.linspace(y, y + h, 3)[None], 33, 0), np.repeat((z + q * np.sin(t))[:, None], 3, 1)], -1)
        m.sheet_(mat, g, True)
    k = np.linspace(0, r * .9, 3)
    m.sheet_("hole", np.stack([k[None] * np.cos(t)[:, None], np.full((33, 3), y + .35), z + k[None] * np.sin(t)[:, None]], -1), True)


def bismarck():
    """Upright and in the mud up to her waterline. The stern, the heavy turrets, the funnel and the masts are gone."""
    m = Ship("bismarck").lines(251, 36, 15.2, sheer=(.6, 2.6), stem=.035, counter=.03, fore=(.95, .62), aft=(.85, .42), bilge=.22)
    dents = lambda p: (np.abs(p[..., 1] - 11.4) < 1.5) & (wob(p, 7, 6) > .93)
    m.hull(-.915, 1, below="hullred", above="hullgrey", water=.57, step=2., holes=dents)
    top = lambda z: float(m.top(m.s_of(z)))
    for z, up in ((74, .2), (57, 2.9), (-52, 2.9), (-70, .2)):
        if up > 1:
            prism(m, "hullgrey", oval(6.4, 6.4, 28, 2) + [0, z], top(z), top(z) + up, 1.)
        barbette(m, z, top(z) + up, 5.6)
    y = 15.2
    m.house(-42, 46, 11.5, y, y + 2.8, "hullgrey", (3.4, .5, .5), "iron", 3.)
    m.house(-34, 40, 9.2, y + 2.8, y + 5.6, "hullgrey", (3.0, .6, .5), "iron", 2.5)
    m.house(20, 37, 6.4, y + 5.6, y + 8.4, "hullgrey", (2.2, .8, .6), "iron", 2.)
    prism(m, "hullgrey", oval(3.3, 4.2) + [0, 27], y + 8.4, y + 15.5, .86, "iron")                   # what is left of the tower
    prism(m, "rust", oval(2.6, 2.2) + [0, 34], y + 8.4, y + 11.2, .95, "iron")                       # the armoured conning tower
    prism(m, "hullgrey", oval(3.6, 5.) + [0, -26], y + 5.6, y + 9.4, .9, "iron")
    m.sheet_("hole", np.stack([*np.meshgrid(np.linspace(-2.8, 2.8, 4), np.linspace(-1, 1, 4), indexing="ij"), np.zeros((4, 4))], -1)[..., [0, 2, 1]] * [1, 1, 4.2] + [0, y + 5.72, 3], True)
    for z in (33, 14, -9):                                                                        # the secondary guns still stand
        for s in (-1, 1):
            turret(m, (s * 13.4, top(z), z), 2.9, 3.6, 2.6, 2, 6.6, .16, s * (.5 if z > 0 else 2.4))
    for z in (24, 6, -4, -20):
        for s in (-1, 1):
            turret(m, (s * 10.2, y + 2.8, z), 1.5, 1.8, 1.9, 2, 4.6, .1, s * 1.2, .35)
    for s in (-1, 1):
        m.bar("iron", (s * 3, y + 5.8, -12), (s * 15, y + 3.4, -8), (.35, .2), 8)                    # cranes over the side
        for a, b in ((.55, .99), (-.9, -.6)):
            m.rail("iron", m.at_(np.linspace(a, b, 14), 1., s), gone=.55)
        p = m.at_(.93, .84, s)
        m.line("iron", [p, p - [0, 4, .5], p - [0, 9, 0]], .16, 6)
    m.spikes(260, -.88, .95)
    m.bend(lambda p: p + np.stack([.25 * wob(p, 26, 3), .35 * sm(16, 24, p[:, 1]) * wob(p, 9, 2), 0 * p[:, 0]], 1))
    lay(m, 2.5, 8.2)
    m.spill(170, (-34, 34, -124, 118), ("hullgrey", "rust", "iron"), 2.6)
    return m.done()


def yorktown():
    """An aircraft carrier, upright with a list of twenty degrees to starboard, part of her flight deck broken off."""
    m = Ship("yorktown").lines(246, 25.4, 16.6, sheer=(.3, 1.6), stem=.05, counter=.05, fore=(.95, .55), aft=(.75, .34), bilge=.24)
    m.hull(-1, 1, below="hullred", above="hullgrey", water=.44, step=2., holes=lambda p: np.hypot((p[..., 2] - 6) / 8, (p[..., 1] - 6) / 2.6) + .2 * wob(p, 5, 2) < np.where(p[..., 0] > 0, 1, -9))
    m.ports(.80, -.8, .85, 4.)
    y0, y1 = 16.6, 23.6
    z = np.linspace(-108, 92, 81)
    w = np.minimum(12.2, m.half(m.s_of(z), .98) * 1.0)
    for s in (-1, 1):                                                                             # the hangar with its open bays
        g = np.stack([np.repeat((s * w)[:, None], 6, 1), np.repeat(np.linspace(y0, y1, 6)[None], 81, 0), np.repeat(z[:, None], 6, 1)], -1)
        c = (z[:-1] + z[1:]) / 2
        keep = np.ones((80, 5), bool)
        keep[(np.abs((c + 100) % 26 - 13) < 7.5), 1:4] = False
        m.sheet_("hullgrey", g if s < 0 else g[::-1], True, keep if s < 0 else keep[::-1])
        d = g * [.55, 1, 1]
        m.sheet_("hole", d if s < 0 else d[::-1], True)
    for q, sign in ((-108, -1), (92, 1)):
        k = float(np.interp(q, z, w))
        g = np.stack([*np.meshgrid(np.linspace(-k, k, 5), np.linspace(y0, y1, 4), indexing="ij"), np.full((5, 4), float(q))], -1)
        m.sheet_("hullgrey", g[::-1] if sign > 0 else g, True)
    x, z = np.linspace(-1, 1, 15), np.linspace(-119, 118, 120)                                       # the flight deck
    half = 13.4 - 2.6 * sm(96, 118, z) - 2. * sm(-104, -119, z)
    g = np.stack([x[None] * half[:, None], np.full((120, 15), y1 + .5), np.repeat(z[:, None], 15, 1)], -1)
    g[..., 1] -= 3.4 * sm(88, 118, g[..., 2]) * sm(0, 1, np.abs(x[None])) * .8 + 1.0 * sm(98, 118, g[..., 2])
    c = (g[:-1, :-1] + g[1:, 1:]) / 2
    keep = ~((np.hypot((c[..., 2] + 14) / 5, (c[..., 0] - 2) / 4) + .3 * wob(c, 5, 2) < 1) | (c[..., 2] < -92) & (c[..., 0] > 2 + 3 * wob(c, 9, 4)))
    m.sheet_("planks", g[:, ::-1], True, keep[:, ::-1])
    for e in np.arange(-88, 100, 7.5):                                                               # beams under its edge
        for s in (-1, 1):
            k = float(np.interp(e, z, half))
            m.bar("hullgrey", (s * k, y1 + .2, e), (s * min(12, k - 1), y1 - 2.6, e), .16, 5)
    for s in (-1, 1):                                                                             # galleries with the guns
        for q in (82, 72, -78, -88):
            m.box_("hullgrey", (s * 14.6, y1 - 1.6, q), (2.2, .15, 3.4))
            m.bar("iron", (s * 14.4, y1 - 1.4, q), (s * 14.4, y1 - .2, q), .7, 10)
            m.bar("iron", (s * 14.6, y1, q), (s * 18.4, y1 + 1.8, q + 1.5), (.2, .13), 8)
        for q in np.arange(-60, 62, 9.):
            m.box_("hullgrey", (s * 14.2, y1 - 1.1, q), (1.2, .1, 3.2))
            m.bar("iron", (s * 14.4, y1 - 1, q), (s * 15.8, y1 + .9, q), .06, 6)
    X = -11.2                                                                                     # the island, to starboard
    prism(m, "hullgrey", oval(2.5, 17, 24, 5) + [X, 14], y1 + .5, y1 + 6, .97, "iron")
    prism(m, "hullgrey", oval(2.7, 6, 20, 3) + [X, 22], y1 + 6, y1 + 11.5, .92, "iron")
    prism(m, "hullgrey", oval(2.5, 9.5, 24, 3) + [X, 6], y1 + 6, y1 + 15.5, .90, "hole")
    for h in (7.6, 10.2):
        for q in np.arange(17.4, 27, 1.5):
            for s in (-1, 1):
                m.box_("hole", (X + s * 2.52, y1 + h, q), (.12, .35, .42))
    m.bar("iron", (X, y1 + 11, 16.5), (X, y1 + 17, 16.5), (1.0, .7), 10)
    m.bar("iron", (X, y1 + 17, 16.5), (X + 2, y1 + 22, 13), (.35, .15), 8)
    m.screws(-112, 3.4, 5.4, 2.2)
    m.spikes(200, -.9, .9)
    m.bend(lambda p: p + np.stack([.2 * wob(p, 30, 3), .3 * sm(21, 26, p[:, 1]) * wob(p, 21, 2), 0 * p[:, 0]], 1))
    lay(m, 20, 6.5)
    m.spill(130, (-34, 34, -120, 118), ("hullgrey", "rust", "iron"), 2.4)
    return m.done()


def hood():
    """The largest piece, the middle of the ship: keel up in the pit she made."""
    m = Ship("hood").lines(262.3, 31.8, 15.5, sheer=(1., 2.), stem=.03, counter=.03, fore=(.95, .6), aft=(.85, .4), bilge=.24)
    a, b = -.38, .44
    torn = lambda p: (np.minimum(p[..., 2] - a * 131, b * 131 - p[..., 2]) < 5 + 6 * wob(p, 9, 3)) & (wob(p, 6, 5) > -.4)
    m.hull(a, b, below="hullred", above="hullgrey", water=.6, step=1.6, holes=torn)
    for s in (-1, 1):                                                                             # bilge keels and the torpedo bulge
        p = m.at_(np.linspace(a + .1, b - .1, 40), .10, s)
        g = np.stack([p, p + [s * .7, -.6, 0]], 1)
        m.sheet_("hullred", g if s < 0 else g[::-1], True)
    for x in (-5.5, 5.5):
        m.bar("rust", (x, 1.2, -50), (x * .9, .9, -20), .4, 10)
    m.spikes(160, a + .05, b - .05, v=(.45, .8))
    m.bend(lambda p: p + np.stack([.5 * wob(p, 18, 3), .6 * wob(p, 21, 2), 0 * p[:, 0]], 1))
    m.bend(lambda p: np.stack([p[:, 0], p[:, 1] - 3.2 * (1 - sm(-50, -34, p[:, 2])) * (p[:, 1] < 8), p[:, 2]], 1))
    lay(m, 171, 5.)
    m.spill(330, (-42, 42, -78, 84), ("hullgrey", "rust", "iron"), 3.)
    turret(m, (27, -.6, 34), 5., 6.4, 3.6, 2, 13, .42, 2.2, .02, "rust")
    return m.done()


def yamato():
    """Two pieces: the bow with the forward third of the ship on her starboard side, the stern keel up."""
    m = Ship("yamato")
    bow = Ship("yamato").lines(263, 38.9, 19, sheer=(.8, 3.6), stem=.045, counter=.05, fore=(1.05, .66), aft=(.85, .42), bilge=.2)
    torn = lambda z: lambda p: (np.abs(p[..., 2] - z) < 8 + 6 * wob(p, 9, 3)) & (wob(p, 6, 5) > -.35)
    bow.hull(.30, 1, below="hullred", above="hullgrey", water=.55, step=2., holes=torn(.30 * 131.5))
    for z, up in ((66, .4), (46, 3.2)):
        t = float(bow.top(bow.s_of(z)))
        prism(bow, "hullgrey", oval(7.4, 7.4, 28, 2) + [0, z], t, t + up, 1.)
        barbette(bow, z, t + up, 7., 1.)
    t = np.linspace(0, math.tau, 25)                                                                # the crest: sixteen petals on the stem
    c = bow.at_(.997, .93, 1)
    bow.sheet_("bronze", np.stack([k * .75 * (1 + .12 * np.cos(8 * t)) * np.array([np.cos(t), np.sin(t), 0 * t]) for k in (0, .5, 1)], 0).transpose(2, 0, 1) + [0, c[1], c[2] + .5], True)
    bow.pose(kit.move(0, 0, -40))
    lay(bow, 62, 5.)
    stern = Ship("yamato2").lines(263, 38.9, 19, sheer=(.8, 3.6), stem=.045, counter=.05, fore=(1.05, .66), aft=(.85, .42), bilge=.2)
    stern.hull(-1, -.06, below="hullred", above="hullgrey", water=.55, step=2., holes=torn(-.06 * 131.5))
    for x, z in ((-9, -92), (9, -92), (-4.6, -104)):                                                 # four shafts, one propeller is missing
        stern.bar("rust", (x, 3.0, z + 22), (x, 2.4, z), .5, 10)
        c = np.array([x, 2.4, z])
        stern.bar("bronze", c + [0, 0, .6], c - [0, 0, 1.4], (.9, .3), 12)
        for k in range(3):
            a = math.tau * k / 3
            u, w = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
            q, e = np.linspace(.18, 1, 7), np.linspace(-1, 1, 5)
            stern.sheet_("bronze", c + (q[:, None, None] * 2.5) * u + (e[None, :, None] * (.8 * np.sin(np.clip(q, .1, 1) * 2.9 + .1) ** .7)[:, None, None]) * (w * .8 + [0, 0, .6]), True)
    stern.bar("rust", (4.6, 3.0, -82), (4.6, 2.4, -103), .5, 10)
    g = np.stack(np.meshgrid(np.linspace(-108, -116, 5), np.linspace(.4, 7.5, 5), indexing="ij"), -1)
    stern.sheet_("hullred", np.stack([0 * g[..., 0], g[..., 1], g[..., 0]], -1), True)
    stern.bend(lambda p: p + np.stack([.6 * wob(p, 20, 3), 2.4 * sm(-60, -20, p[:, 2]) * (p[:, 1] < 9) + .5 * wob(p, 17, 2), 0 * p[:, 0]], 1))
    stern.pose(kit.move(0, 0, 70))
    lay(stern, 176, 5.5)
    for tmp, at, yaw in ((bow, (12, 0, 62), .35), (stern, (-10, 0, -62), -.12)):
        with m.at(kit.move(at) @ kit.turn(yaw, "Y")):
            for k, (p, n) in tmp.parts.items():
                m.tris(k, m.flat(p), m.flat(n))
    turret(m, (36, -.9, 2), 7.2, 9.5, 5., 3, 15, .62, 1.0, .03, "rust")
    m.spill(340, (-46, 46, -110, 100), ("hullgrey", "rust", "iron"), 3.2)
    return m.done()


def armenia():
    """A motor ship upright in the silt, whole, with her upper works crushed amidships."""
    m = liner("armenia", 107.7, 15.5, 8.4, 2, (-.50, .44), [(.13, 1.6, 0, False), (-.12, 1.6, 0, False)], [], screw=(2, 1.7), stem=.01, counter=.04, rows=(.62, .84), sheer=(1., 2.2), step=1.6)
    mid = lambda p: sm(-26, -14, p[:, 2]) * (1 - sm(12, 22, p[:, 2]))
    m.bend(lambda p: np.stack([p[:, 0] * (1 + .22 * mid(p) * sm(8, 11, p[:, 1])), np.where(p[:, 1] > 6.5, 6.5 + (p[:, 1] - 6.5) * (1 - .78 * mid(p)), p[:, 1]) + mid(p) * sm(6, 9, p[:, 1]) * .8 * wob(p, 6, 3), p[:, 2]], 1))
    m.mast(33, 8.6, 13, .3, fall=(7, 9.5, 21))
    lay(m, 3, 2.6)
    m.spill(120, (-14, 14, -46, 46), ("rust", "iron", "hullwhite"), 1.8)
    return m.done()


def terror():
    """A bomb vessel fitted out for the ice: bluff bows, thick planks, iron on the stem. Decks whole, masts broken short."""
    m = Ship("terror").lines(31.6, 8.2, 6.2, sheer=(1.1, 1.), stem=.05, counter=.06, fore=(.42, .22), aft=(.62, .24), bilge=.40)
    m.hull(-1, 1, above="timber", below="timber", water=.6, step=.6)
    for v in np.arange(.34, 1.0, .06):
        for side in (-1, 1):
            m.line("timber", m.at_(np.linspace(-.985, .985, 40), v, side) + [side * .014, 0, 0], .035, 4)
    s = np.linspace(-.985, .985, 36)
    for side in (-1, 1):
        a = m.at_(s, 1., side)
        g = np.stack([a, a + [0, .5, 0], a + [0, 1.05, 0]], 1)
        m.sheet_("timber", g if side < 0 else g[::-1], True)
        m.line("timber", a + [0, 1.08, 0], .11, 6)
        q = m.at_(np.linspace(.70, .99, 9)[:, None], np.linspace(.2, .8, 5)[None], side) + [side * .03, 0, .02]
        m.sheet_("iron", q if side < 0 else q[::-1], True)
    y = lambda z: float(m.top(m.s_of(z)))
    for z, w, h, l in ((8.5, .9, .35, 1.), (3.4, .8, .3, .8), (-2, .9, .4, 1.1), (-7.5, .8, .5, 1.2), (-11.6, 1.0, .55, .8)):          # hatches, skylights
        m.box_("timber", (0, y(z) + h, z), (w, h, l))
        m.box_("hole", (0, y(z) + 2 * h + .01, z), (w * .75, .02, l * .75))
    for z, h in ((9.8, 1.6), (.8, 2.2), (-9.4, 1.4)):
        m.bar("timber", (0, y(z), z), (.1, y(z) + h, z - .1), (.30, .27), 12)
    m.bar("timber", (0, y(13.5) + .8, 13.4), (0, y(13.5) + 2.6, 21.5), (.28, .15), 12)                 # the bowsprit still stands
    m.bar("timber", (3.9, 1.6, 6), (7.5, .5, -6), (.26, .13), 10)
    m.bar("timber", (-3.4, 3.0, -1), (-8, .5, 7), (.24, .12), 10)
    k = np.arange(0, 25) / 24 * math.tau                                                               # the wheel
    m.line("timber", np.stack([.62 * np.cos(k), y(-12.9) + 1.1 + .62 * np.sin(k), np.full(25, -12.9)], 1), .05)
    for q in range(8):
        a = math.tau * q / 8
        m.bar("timber", (0, y(-12.9) + 1.1, -12.9), (.85 * math.cos(a), y(-12.9) + 1.1 + .85 * math.sin(a), -12.9), .03, 5)
    for side in (-1, 1):                                                                               # the capstan, an anchor
        m.bar("iron", (side * 3.2, y(11) + .2, 10.5), (side * 3.7, y(11) + .4, 13), .10, 8)
    m.bar("timber", (0, y(5.8), 5.8), (0, y(5.8) + 1., 5.8), (.45, .38), 12)
    m.box_("timber", (0, 2.6, -15.6), (.15, 2.5, .6))
    r = m.rng
    for _ in range(26):
        z0, side = r.uniform(-12, 11), r.choice([-1, 1])
        p = m.at_(float(m.s_of(z0)), 1., side) + [side * .12, 1.05, 0]
        m.line("rope", [p + [-side * r.uniform(.4, 1.4), -.9, r.uniform(-1, 1)], p, p + [side * .15, -r.uniform(.5, 3.), r.uniform(-.3, .3)]], .025, 4)
    lay(m, 4, .8)
    m.spill(26, (-8, 8, -15, 16), ("timber",), 1.)
    return m.done()


# ------------------------------------------------- submarines and the airliner -----
def tube_hull(m, material, z0, z1, R, nose=.16, tail=.36, ry=1., n=40, a=48, holes=None, full=None):
    """A body of revolution along z; `full` is the whole length it was cut from."""
    f0, f1 = full or (z0, z1)
    z, t = np.linspace(z0, z1, a), np.linspace(0, math.tau, n + 1)
    u = (z - f0) / (f1 - f0)
    r = R * np.sqrt(np.clip(1 - np.clip((u - 1 + nose) / nose, 0, 1) ** 2, 0, 1)) * (1 - np.clip((tail - u) / tail, 0, 1) ** 1.9 * .96)
    g = np.stack([r[:, None] * np.cos(t)[None], R * ry + r[:, None] * ry * np.sin(t)[None], np.repeat(z[:, None], n + 1, 1)], -1)
    keep = None if holes is None else ~holes((g[:-1, :-1] + g[1:, 1:]) / 2)
    m.sheet_(material, g[:, ::-1], holes is not None, None if keep is None else keep[:, ::-1])


def komsomolets():
    m = Ship("komsomolets")
    L, R = 117.5, 5.35
    tube_hull(m, "hullblack", -L / 2, L / 2, R, .13, .34, a=90, holes=lambda p: (p[..., 2] > 40) & (p[..., 1] > 7) & (wob(p, 8, 2) > .25))
    x, z = np.linspace(-1, 1, 15), np.linspace(0, 1, 6)
    for s in (-1, 1):                                                                     # the long low sail
        g = np.stack([s * 1.9 * np.sqrt(np.clip(1 - np.abs(x) ** 3, 0, 1))[:, None] * (1 - .25 * z[None]), 9.6 + 4.6 * np.repeat(z[None], 15, 0), 14 + 11 * x[:, None] * (1 - .12 * z[None])], -1)
        m.sheet_("hullblack", g if s < 0 else g[::-1], True)
    m.box_("hullblack", (0, 14.1, 14), (1.4, .1, 8.8))
    for z_, x_ in ((12, .4), (15, -.3), (17.5, .2)):
        m.bar("iron", (x_, 14, z_), (x_, 16.5, z_), .22, 8)
    m.box_("hullblack", (0, 5.35, -50), (6.2, .22, 1.8))
    m.box_("hullblack", (0, 5.35, -50), (.25, 6.0, 2.2))
    m.screws(-58.5, 5.35, 0, 2.6, 7)
    for s in (-1, 1):
        for z_ in np.arange(-24, 46, 3.2):
            m.box_("hole", (s * 4.3, 2.6, z_), (.45, .18, .7), kit.turn(s * .75, "Z"))
    lay(m, 5, 2.4)
    m.spill(40, (-12, 12, 20, 62), ("hullblack", "rust"))
    return m.done()


def thresher():
    """Five large pieces and thousands of small ones: the hull was crushed before it reached the bottom."""
    m = Ship("thresher")
    R, full = 4.85, (-42.5, 42.5)
    for z0, z1, at, yaw, roll in ((26, 42.5, (0, 0, 34), .3, .2), (3, 14, (19, 0, 6), 1.3, .9), (-14, -3, (-16, 0, -6), 2.4, 2.0), (-42.5, -27, (7, 0, -42), .8, .5)):
        tmp = Ship("part")
        tube_hull(tmp, "hullblack", z0, z1, R, .16, .40, a=26, holes=lambda p: (wob(p, 7, z0) > .62) | (np.minimum(p[..., 2] - z0, z1 - p[..., 2]) < 1.6 + 1.6 * wob(p, 4, 3)) & (abs(z0) < 42) & (abs(z1) < 42), full=full)
        tmp.bend(lambda p: p * [1, 1, 1] + np.stack([.55 * wob(p, 6, 1), .5 * wob(p, 7, 2), 0 * p[:, 0]], 1))
        tmp.pose(kit.move(0, 0, -(z0 + z1) / 2))
        if z0 < -40:
            tmp.box_("hullblack", (0, R, -5), (5.4, .2, 1.4))
            tmp.box_("hullblack", (0, R, -5), (.2, 5.2, 1.4))
        with m.at(kit.move(at) @ kit.turn(yaw, "Y") @ kit.turn(roll * .3, "Z") @ kit.move(0, -1.3, 0)):
            for k, (p, n) in tmp.parts.items():
                m.tris(k, m.flat(p), m.flat(n))
    with m.at(kit.move(-21, .9, 27) @ kit.turn(.9, "Y") @ kit.turn(1.45, "Z")):              # the sail on its side
        m.box_("hullblack", (0, 0, 0), (.95, 3.0, 2.9))
        m.box_("hullblack", (0, .6, 0), (4.6, .12, .8))
    m.spill(420, (-46, 46, -60, 56), ("hullblack", "rust", "iron", "aluminium"), 1.8)
    return m.done()


def fin(m, z, y, w, l, h, slope=.12, material="hullblack", rake=0.):
    """A sail: half width, half length, height."""
    x, k = np.linspace(-1, 1, 17), np.linspace(0, 1, 6)
    for s in (-1, 1):
        g = np.stack([s * w * np.sqrt(np.clip(1 - np.abs(x) ** 3, 0, 1))[:, None] * (1 - .2 * k[None]), y + h * np.repeat(k[None], 17, 0), z + rake * h * k[None] + l * x[:, None] * (1 - slope * k[None])], -1)
        m.sheet_(material, g if s < 0 else g[::-1], True)
    e = w * np.sqrt(np.clip(1 - np.abs(x) ** 3, 0, 1)) * .8
    q = np.linspace(-1, 1, 5)
    m.sheet_(material, np.stack([e[:, None] * q[None], np.full((17, 5), y + h), np.repeat((z + rake * h + l * x * (1 - slope))[:, None], 5, 1)], -1)[:, ::-1], True)


def put(m, tmp, at, yaw=0., roll=0., sink=1.2, pitch=0.):
    """A piece of a hull, rolled and pressed into the mud."""
    lay(tmp, roll, sink, pitch)
    with m.at(kit.move(at) @ kit.turn(yaw, "Y")):
        for k, (p, n) in tmp.parts.items():
            m.tris(k, m.flat(p), m.flat(n))


def cut(name, z0, z1, R, full, nose, tail, bite=2., dent=.35, wave=5., material="hullblack", ry=1.):
    """Part of a submarine's hull with torn ends, centred on its own middle; the wall of darkness closes the ends."""
    tmp = Ship(name)
    a, b = z0 > full[0], z1 < full[1]
    far = lambda p: np.minimum(p[..., 2] - z0 if a else 9e9, z1 - p[..., 2] if b else 9e9)
    tube_hull(tmp, material, z0, z1, R, nose, tail, ry, a=max(24, int((z1 - z0) * 1.1)), holes=lambda p: far(p) < bite * (.7 + .8 * wob(p, 4, 3)), full=full)
    for on, z in ((a, z0 + 1.6 * bite), (b, z1 - 1.6 * bite)):
        if on:
            u = (z - full[0]) / (full[1] - full[0])
            r = R * math.sqrt(max(0, 1 - min(1, max(0, (u - 1 + nose) / nose)) ** 2)) * (1 - min(1, max(0, (tail - u) / tail)) ** 1.9 * .96) * .97
            t, k = np.linspace(0, math.tau, 25), np.linspace(0, r, 4)
            tmp.sheet_("hole", np.stack([k[None] * np.cos(t)[:, None], R * ry + k[None] * ry * np.sin(t)[:, None], np.full((25, 4), z)], -1), True)
    tmp.bend(lambda p: p + dent * np.stack([wob(p, wave, 1), wob(p, wave * 1.2, 2), 0 * p[:, 0]], 1))
    return tmp


def scorpion():
    """Two pieces of the hull on the port side, the sail torn off beside them."""
    m = Ship("scorpion")
    R, full = 4.82, (-38.4, 38.4)
    fore = cut("fore", 2, 38.4, R, full, .20, .52, 1.6)
    fore.pose(kit.move(0, 0, -20))
    put(m, fore, (0, 0, 24), .10, -72, 2.2)
    aft = cut("aft", -38.4, -6, R, full, .20, .52, 1.6)
    aft.box_("hullblack", (0, R, -32), (4.8, .2, 1.3))
    aft.box_("hullblack", (0, R, -32), (.2, 4.6, 1.5))
    aft.screws(-38.2, R, 0, 2.3, 5)
    aft.pose(kit.move(0, 0, 22))
    put(m, aft, (5, 0, -22), -.35, -58, 2.0)
    sail = Ship("sail")
    fin(sail, 0, 0, .95, 3.6, 5.4)
    sail.box_("hullblack", (0, 2.7, 1.2), (4.6, .12, .9))
    put(m, sail, (17, 0, 9), 1.1, 82, .4)
    m.spill(230, (-26, 26, -44, 48), ("hullblack", "rust", "iron"), 1.7)
    return m.done()


def k129():
    """The after part, which the lift of 1974 left on the bottom, with the missile sail broken beside it."""
    m = Ship("k129")
    R, full = 4.25, (-49.2, 49.2)
    aft = cut("aft", -49.2, 4, R, full, .10, .42, 2.4)
    aft.box_("hullblack", (0, R, -43), (4.6, .2, 1.6))
    aft.box_("hullblack", (0, R, -43), (.2, 4.2, 1.8))
    aft.screws(-46, R * .8, 1.9, 1.5)
    aft.box_("planks", (0, 2 * R - .1, -14), (1.6, .12, 15))
    for z in np.arange(-26, 0, 2.6):
        for s in (-1, 1):
            aft.box_("hole", (s * 2.5, 7.6, z), (.35, .14, .6), kit.turn(-s * .8, "Z"))
    aft.pose(kit.move(0, 0, 22))
    put(m, aft, (0, 0, -8), 0, 14, 2.2)
    sail = Ship("sail")
    fin(sail, 0, 0, 1.7, 8.2, 5.2, .06)
    for z in (-5.2, -2.4, .4):                                                                      # three silos behind the bridge
        sail.bar("hole", (0, 5.21, z), (0, 5.27, z), .85, 20)
        sail.bar("rust", (0, 5.0, z), (0, 5.24, z), 1.0, 20)
    put(m, sail, (13, 0, 27), .7, 74, .8)
    m.spill(300, (-26, 26, -30, 52), ("hullblack", "rust", "iron"), 2.)
    return m.done()


def san_juan():
    """The pressure hull crushed in one piece, with the bow, the sail and the propeller scattered around it."""
    m = Ship("san-juan")
    R, full = 3.65, (-32.8, 32.8)
    hull = cut("hull", -27, 17, R, full, .14, .34, 1.8, .55, 3.6)
    hull.bend(lambda p: p * [1, 1, 1] + np.stack([0 * p[:, 0], -np.maximum(0, p[:, 1] - 3.2) * .42 * (.7 + .3 * wob(p, 9, 2)), 0 * p[:, 0]], 1))
    put(m, hull, (0, 0, 0), 0, 8, 1.4)
    nose = cut("nose", 19, 32.8, R, full, .14, .34, 1.4)
    for x in (-1.1, 0, 1.1):
        for y in (3.2, 4.5):
            nose.bar("hole", (x, y, 31.6), (x, y, 32.0), .3, 14)
    nose.pose(kit.move(0, 0, -26))
    put(m, nose, (-17, 0, 25), .9, 24, 1.)
    sail = Ship("sail")
    fin(sail, 0, 0, 1.0, 5.2, 5., .1)
    put(m, sail, (15, 0, 12), 2.0, 80, .3)
    tail = Ship("tail")
    tail.bar("hullblack", (0, 2.4, 3), (0, 2.4, 0), (1.3, .7), 20)
    c = np.array([0, 2.4, -.5])
    for k in range(5):
        a = math.tau * k / 5
        u, w = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0])
        q, e = np.linspace(.15, 1, 8), np.linspace(-1, 1, 5)
        tail.sheet_("bronze", c + (q[:, None, None] * 2.1) * u + (e[None, :, None] * (.42 * np.sin(np.clip(q, .1, 1) * 2.8 + .1) ** .6)[:, None, None]) * (w * .75 + [0, 0, .65]), True)
    put(m, tail, (12, 0, -27), .6, 10, .8)
    m.spill(330, (-30, 30, -38, 38), ("hullblack", "rust", "iron", "aluminium"), 1.5)
    return m.done()


def nanggala():
    """Three pieces: the bow, the hull with the sail lying apart, the stern."""
    m = Ship("nanggala")
    R, full = 3.1, (-29.8, 29.8)
    for z0, z1, at, yaw, roll in ((13, 29.8, (6, 0, 28), .5, 30), (-15, 11, (0, 0, 0), 0, 12), (-29.8, -17, (-9, 0, -29), -.6, -26)):
        part = cut("part", z0, z1, R, full, .13, .36, 1.4, .4, 4.)
        if z0 < -20:
            part.box_("hullblack", (0, R, -25), (3.4, .15, 1.1))
            part.box_("hullblack", (0, R, -25), (.15, 3.4, 1.2))
            part.screws(-29.4, R, 0, 1.7, 5)
        if z1 > 20:
            for x in (-.9, .9):
                for y in (2.4, 3.5):
                    part.bar("hole", (x, y, 28.2), (x, y, 28.9), .3, 14)
        part.pose(kit.move(0, 0, -(z0 + z1) / 2))
        put(m, part, at, yaw, roll, 1.1)
    sail = Ship("sail")
    fin(sail, 0, 0, .85, 3.9, 4.2, .12)
    put(m, sail, (-13, 0, 9), 1.9, 78, .3)
    m.spill(210, (-24, 24, -38, 40), ("hullblack", "rust", "iron"), 1.4)
    return m.done()


def k159():
    """Upright, her light outer hull rusted through, hatches missing, a break near the stern."""
    m = Ship("k159")
    R, full = 3.95, (-53.7, 53.7)
    rot = lambda p: (p[..., 1] > 3.6) & (wob(p, 6, 2) + .55 * wob(p, 2.6, 5) > .82)
    tube_hull(m, "rust", -40, 53.7, R, .12, .30, a=110, holes=rot, full=full)
    tube_hull(m, "hole", -39, 50, R * .86, .12, .30, a=60, full=(-51, 51))
    tail = cut("tail", -53.7, -41, R, full, .12, .30, 1.1, .3, 5., "rust")
    tail.box_("rust", (0, R, -48), (4.4, .18, 1.5))
    tail.box_("rust", (0, R, -48), (.18, 4., 1.7))
    tail.screws(-51, R * .85, 1.7, 1.6)
    tail.pose(kit.move(0, 0, 47))
    fin(m, 12, 7.5, 1.45, 7.4, 4.2, .10, "rust")
    for q in np.arange(6.5, 18, 2.2):
        for s in (-1, 1):
            m.box_("hole", (s * 1.42, 9.9, q), (.06, .28, .35))
    m.box_("rust", (0, 2 * R - .02, -8), (1.5, .1, 30))
    for z in (-30, -20, -9, 1, 24, 35):                                                              # hatches without covers
        m.bar("hole", (0, 2 * R + .05, z), (0, 2 * R + .14, z), .55, 16)
        m.bar("iron", (0, 2 * R, z), (0, 2 * R + .11, z), .68, 16)
    for s in (-1, 1):
        for z in np.arange(-30, 44, 2.4):
            m.box_("hole", (s * 3.35, 1.95, z), (.4, .16, .7), kit.turn(s * .55, "Z"))
    lay(m, 3, 1.4)
    put(m, tail, (1.6, 0, -48.5), .12, -9, 1.2)
    m.spill(90, (-13, 13, -56, 50), ("rust", "iron", "rustpale"), 1.5)
    return m.done()


def airbus():
    """The largest pieces the search found on the plain: engines, a landing gear, skin of the fuselage and of a wing. Nothing else is shown."""
    m = Wreck("af447")
    for (x, z), yaw in (((-14, 10), .5), ((17, -13), 2.2)):
        with m.at(kit.move(x, 1.0, z) @ kit.turn(yaw, "Y") @ kit.turn(math.pi / 2 - .1, "X")):
            m.lathe("iron", [(.35, -2.2), (.62, -2.0), (.70, -.6), (.95, 0), (1.05, .8), (1.22, 1.1), (1.22, 1.7), (1.05, 1.75), (.3, 1.6), (0, 2.0)], 36)
            for k in range(20):
                a = math.tau * k / 20
                m.sheet_("aluminium", np.array([[(math.cos(a) * .3, 1.55, math.sin(a) * .3), (math.cos(a + .2) * .3, 1.8, math.sin(a + .2) * .3)], [(math.cos(a) * 1.2, 1.5, math.sin(a) * 1.2), (math.cos(a + .12) * 1.2, 1.85, math.sin(a + .12) * 1.2)]]), True)
    with m.at(kit.move(3, .55, 17) @ kit.turn(1.2, "Y")):                                   # main gear: strut and four wheels
        m.bar("aluminium", (0, .1, 0), (0, 1.4, 3.6), .2, 12)
        for x in (-.7, .7):
            for z in (-.95, .95):
                m.lathe("hole", [(.25, -.2), (.55, -.22), (.68, -.12), (.68, .12), (.55, .22), (.25, .2)], 28, (x, .1, z), (1, 0, 0))
        m.bar("aluminium", (0, .1, -1), (0, .1, 1), .14, 10)
    r = 2.82
    for (x, z), yaw, wide, long in (((-3, -8), .4, 1.5, 7.), ((22, 9), 2.0, 1.1, 5.), ((-24, -14), 1.1, .9, 4.)):
        a, k = np.linspace(-wide / 2, wide / 2, 15), np.linspace(-long / 2, long / 2, 22)
        g = np.stack([r * np.sin(a)[:, None] * np.ones((1, 22)), .25 + r * (1 - np.cos(a))[:, None] * np.ones((1, 22)), np.repeat(k[None], 15, 0)], -1)
        g[..., 1] += .10 * wob(g, 2.6, x)
        with m.at(kit.move(x, 0, z) @ kit.turn(yaw, "Y")):
            q = (g[:-1, :-1] + g[1:, 1:]) / 2
            m.sheet_("aluminium", g[::-1], True, (np.maximum(np.abs(q[..., 0]) / (r * math.sin(wide / 2)), np.abs(q[..., 2]) / long * 2) + .2 * wob(q, 1.7, z) < .97)[::-1])
            for i in range(2, 13, 2):                                                       # a row of windows
                m.box_("hole", (r * math.sin(wide * .18), .30 + r * (1 - math.cos(wide * .18)), -long / 2 + i * .53), (.02, .17, .11)) if i * .53 < long - .6 else None
    u, v = np.meshgrid(np.linspace(0, 1, 24), np.linspace(-1, 1, 9), indexing="ij")
    g = np.stack([-20 + 13 * u, .5 + .35 * (1 - v ** 2) + .2 * wob(np.stack([u * 13, v, v], -1), 5, 3), 27 + (2.6 - 1.2 * u) * v + 3 * u], -1)
    m.sheet_("aluminium", g[::-1], True)
    m.spill(260, (-42, 42, -30, 34), ("aluminium", "aluminium", "iron"), .9)
    return m.done()


MODELS = {"titanic-bow": titanic_bow, "titanic-stern": titanic_stern, "titanic-boilers": titanic_boilers, "titanic-debris": titanic_debris, "britannic": britannic, "lusitania": lusitania,
          "empress-of-ireland": empress, "andrea-doria": doria, "admiral-nakhimov": nakhimov, "dona-paz": dona_paz, "wilhelm-gustloff": gustloff, "estonia": estonia, "endurance": endurance,
          "komsomolets": komsomolets, "thresher": thresher, "af447": airbus,
          "bismarck": bismarck, "yorktown": yorktown, "hood": hood, "yamato": yamato, "armenia": armenia, "terror": terror, "scorpion": scorpion, "k129": k129, "san-juan": san_juan,
          "nanggala": nanggala, "k159": k159}


ON_STARBOARD = ("britannic", "lusitania", "empress-of-ireland", "andrea-doria", "admiral-nakhimov")


def pictures(names, folder=OUT, side=640, wide=False):
    """Cycles on a clear ground, light from above as a survey lamp gives it."""
    import tempfile
    import bpy
    from mathutils import Vector
    from PIL import Image
    for name in names:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = "CYCLES"
        scene.cycles.samples, scene.cycles.use_denoising = 32, False
        scene.render.resolution_x, scene.render.resolution_y = side, side // 2 if wide else side * 3 // 4
        scene.render.film_transparent = True
        scene.view_settings.view_transform, scene.view_settings.exposure = "AgX", .1
        world = bpy.data.worlds.new("world")
        scene.world = world
        world.use_nodes = True
        world.node_tree.nodes["Background"].inputs[0].default_value = (.16, .22, .28, 1)
        bpy.ops.import_scene.gltf(filepath=str(OUT / (name + ".glb")))
        for mat in bpy.data.materials:                                                    # mottled like the shader of the page does it
            if not mat.node_tree or mat.name.startswith("hole"):
                continue
            t, b = mat.node_tree, next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
            noise, mixer, geo = t.nodes.new("ShaderNodeTexNoise"), t.nodes.new("ShaderNodeMix"), t.nodes.new("ShaderNodeNewGeometry")
            noise.inputs["Scale"].default_value, noise.inputs["Detail"].default_value = .35, 9
            mixer.data_type = "RGBA"
            c = b.inputs["Base Color"].default_value[:3]
            mixer.inputs[6].default_value, mixer.inputs[7].default_value = (*[v * .45 for v in c], 1), (*[min(1, v * 1.7 + .02) for v in c], 1)
            t.links.new(geo.outputs["Position"], noise.inputs["Vector"])
            t.links.new(noise.outputs["Fac"], mixer.inputs[0])
            t.links.new(mixer.outputs[2], b.inputs["Base Color"])
        box = [o.matrix_world @ Vector(c) for o in scene.objects if o.type == "MESH" for c in o.bound_box]
        low, high = (Vector([f(p[i] for p in box) for i in range(3)]) for f in (min, max))
        way = Vector((-.9 if name in ON_STARBOARD else .9, -.75, .55)).normalized()          # from the side of the decks
        eye = bpy.data.objects.new("eye", bpy.data.cameras.new("eye"))
        scene.collection.objects.link(eye)
        scene.camera = eye
        eye.data.angle, eye.data.clip_end = .5, 5000
        eye.location = (low + high) / 2 + way * (high - low).length / 2 / math.sin(.25) * .82
        eye.rotation_euler = (-way).to_track_quat("-Z", "Y").to_euler()
        sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
        sun.data.energy, sun.data.angle, sun.rotation_euler = 5., .05, (.7, .3, -.6 if name in ON_STARBOARD else 1.2)
        scene.collection.objects.link(sun)
        with tempfile.TemporaryDirectory() as d:
            scene.render.filepath = d + "/p.png"
            bpy.ops.render.render(write_still=True)
            image = Image.open(scene.render.filepath).convert("RGBA")
        image.save(Path(folder) / (name + ".webp"), quality=84, method=6)
        print("picture:", name)


def append_grown(model, path):
    """What grows on a hull goes into the same file as one more chunk, GROW: 36 bytes each. A reader of plain glTF passes it by."""
    n = sum(len(g[1]) for g in model.grown)
    if not n:
        return
    t = np.zeros(n, np.dtype([("at", "<f4", 3), ("axes", "<i2", (3, 3)), ("shape", "u1"), ("finish", "u1"), ("tint", "u1", 3), ("none", "u1")]))
    t["at"] = np.concatenate([g[2] for g in model.grown])
    t["axes"] = np.clip(np.round(np.concatenate([g[3] for g in model.grown]) * 8192), -32767, 32767)      # up to four metres
    t["shape"] = np.concatenate([g[1] for g in model.grown])
    t["finish"] = np.concatenate([np.full(len(g[1]), kit.MATERIALS[g[0]][0]) for g in model.grown])
    t["tint"] = np.concatenate([np.tile(np.round(np.sqrt(kit.MATERIALS[g[0]][1]) * 255), (len(g[1]), 1)) for g in model.grown])
    blob, more = bytearray(path.read_bytes()), t.tobytes()
    blob += struct.pack("<I4s", len(more), b"GROW") + more
    blob[8:12] = struct.pack("<I", len(blob))
    path.write_bytes(blob)
    print(f"{'':20s}{n:8d} rusticles and lumps")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    if sys.argv[1:2] == ["--pictures"]:
        pictures(sys.argv[2:] or MODELS)
    else:
        for name in [a for a in sys.argv[1:] if a != "-v"] or MODELS:
            model = MODELS[name]()
            triangles = kit.write_glb(model, OUT / (name + ".glb"))
            append_grown(model, OUT / (name + ".glb"))
            if "-v" in sys.argv:
                print({k: np.size(v[0]) // 9 // 1000 for k, v in model.parts.items()})
            print(f"{name:20s}{triangles:8d} triangles{(OUT / (name + '.glb')).stat().st_size // 1000:7d} KB", flush=True)
