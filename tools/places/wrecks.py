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
GROWN = ["clump"] * 8 + ["apron"] * 8 + ["cord"] * 5 + ["crust"] * 5 + ["lump"] * 4 + ["stream"] * 7 + ["lily"] * 2 + ["fan"] * 2      # the order of the shapes in rusticles.bin of tools/places/rusticles.py
# name: (finish in examples/places/places.js, linear tint)
RUST, PAINT, PLANKS, TIMBER, METAL, BRONZE, HOLE, IRON, ROPE, DRIP, MUD, FRESH, LIFE, PALE = range(10, 24)
kit.MATERIALS.update({
    "rust": (RUST, (.115, .052, .026)), "rustpale": (RUST, (.20, .105, .055)), "hullblack": (PAINT, (.030, .030, .032)), "hullred": (PAINT, (.17, .035, .025)),
    "hullwhite": (PAINT, (.46, .45, .41)), "hullblue": (PAINT, (.05, .09, .17)), "hullgrey": (PAINT, (.17, .185, .20)), "planks": (PLANKS, (.13, .095, .06)), "timber": (TIMBER, (.105, .062, .034)),
    "aluminium": (METAL, (.52, .54, .56)), "bronze": (BRONZE, (.20, .22, .13)), "hole": (HOLE, (.006, .007, .008)), "iron": (IRON, (.075, .040, .024)),
    "rope": (ROPE, (.10, .085, .06)), "drip": (DRIP, (.16, .075, .035)), "mud": (MUD, (.37, .32, .245)), "fresh": (FRESH, (.34, .115, .025)), "pale": (PALE, (.20, .20, .15)),
    "lily": (LIFE, (.78, .74, .38)), "fan": (LIFE, (.30, .24, .36))})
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

    def old_rail(self, pts, h=1.1, step=1.35, rows=5, gone=.05, lumps=5., posts=None):
        """A rail as it looks after a century: thin pipes under a skin of rust, knobs and small beads of it along their undersides, a few big bunches."""
        pts, r = np.asarray(pts, float), self.rng
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
        at = lambda u: np.stack([np.interp(u, d, pts[:, i]) for i in range(3)], -1)
        def pipe(c, thick):
            t = np.gradient(c, axis=0); t /= np.linalg.norm(t, axis=1, keepdims=True)
            a = np.cross(t, [0, 1., 0] if abs(t[0, 1]) < .8 else [1., 0, 0]); a /= np.linalg.norm(a, axis=1, keepdims=True)
            b, q = np.cross(t, a), np.arange(7) / 6 * math.tau
            o = a[:, None] * np.cos(q)[None, :, None] + b[:, None] * np.sin(q)[None, :, None]
            R = r.normal(0, 1, len(c) + 2)
            R = thick * (1 + .28 * np.maximum(0, R[:-2] * .2 + R[1:-1] * .7 + R[2:] * .2))[:, None, None]
            self.sheet_("drip", (c[:, None] + R * o)[::-1])
        u_ = np.asarray(posts, float) if posts is not None else np.linspace(0, d[-1], max(1, round(d[-1] / step)) + 1)
        for a, b in zip(u_, u_[1:]):
            if r.random() < gone:
                continue
            n = max(9, int((b - a) / .055))
            u = np.linspace(a, b, n)
            lean = np.array([r.normal(0, .02), 0, r.normal(0, .02)])
            pipe(at(u[:1]) + np.linspace(0, h + .03, 14)[:, None] * ([0, 1, 0] + lean), .027)
            for k in range(rows):
                top = k == rows - 1
                if not top and r.random() < .05:
                    continue
                c = at(u) + [0, h * (k + 1) / rows, 0] - np.sin(np.linspace(0, math.pi, n))[:, None] * [0, abs(r.normal(0, .02)), 0]
                pipe(c, .024 if top else .014)
                q = lambda x: np.stack([np.interp(x, np.linspace(0, 1, n), c[:, j]) for j in range(3)], 1)
                thick = lambda x: np.clip(.45 + .9 * wob(q(x), 1.1, 7 + k), 0, 1)                    # the rust comes in stretches
                x = r.uniform(0, 1, int((44 if top else 18) * (b - a)))
                x = x[r.random(len(x)) < thick(x)]
                L = r.uniform(.018, .050, len(x)) * (1.25 if top else .8)
                self.grow("crust", q(x), np.stack([L * 1.5, L, L], 1), None, "pale" if r.random() < .35 else "drip")
                x = r.uniform(0, 1, int((lumps * 5. if top else lumps * 1.3) * (b - a)))
                x = x[r.random(len(x)) < thick(x) ** 1.5]
                L = .05 + .27 * r.random(len(x)) ** 1.7
                for kind, m, pick in (("clump", "fresh", 0), ("clump", "drip", 1), ("cord", "drip", 2), ("clump", "pale", 3)):
                    e = np.arange(len(x)) % 4 == pick
                    w = L[e] * r.uniform(.5, 1.15, e.sum()) if kind == "clump" else np.full(e.sum(), .16)
                    self.grow(kind, q(x[e]) - [0, .012, 0], np.stack([w, L[e], w], 1), None, m)
            p = at(np.repeat(u[:1], 16)) + r.uniform(.02, 1, (16, 1)) * [0, h, 0] + r.normal(0, .010, (16, 3))
            L = r.uniform(.025, .06, 16)
            self.grow("crust", p, np.stack([L, L * 1.5, L], 1), None, "pale" if r.random() < .4 else "drip")
            if r.random() < .7:
                L = r.uniform(.2, .48)
                self.grow("clump", at(u[:1]) + [0, h * r.uniform(.45, 1), 0], [[L * .5, L, L * .45]], None, "fresh")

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

    bow = None

    def fair(self, table):
        """The edge of the forecastle deck as it is: rows of metres behind its foremost point and half breadth. The plates below flare out to it from the old lines."""
        from scipy.interpolate import PchipInterpolator
        t = np.asarray(table, float)
        self.bow, self.behind = PchipInterpolator(t[:, 0] ** .5, t[:, 1]), PchipInterpolator(t[:, 1], t[:, 0])      # a round front is smooth over the root
        self.bow_ends = t[-1]
        return self

    def edge(self, s, side, high=2.55):
        """The edge of a deck `high` metres over the main one."""
        return self.at_(s, 1 + high / self.top(s), side)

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
        if self.bow is not None:
            u = (1 - s) * self.L / 2 + .22
            deck = np.where(u < self.bow_ends[0], self.bow(np.sqrt(clip(u, 0, self.bow_ends[0]))) / self.bow_ends[1], 1)
            w = clip((v - .5) / .6, 0, 1) ** 1.3
            plan = np.where(u < self.bow_ends[0], plan + (deck - plan) * w, plan)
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

    def deck(self, m, s0, s1, v=1., up=0., width=.995, step=3., worn=None, cols=7, half=None):
        s = np.linspace(s0, s1, max(4, int((s1 - s0) * self.L / 2 / step)))
        x = np.linspace(-1, 1, cols)
        w = self.half(s, v) if half is None else half(s)
        up = up(s) if callable(up) else up
        g = np.stack([x[None] * w[:, None] * width, np.repeat((self.top(s) * v + up)[:, None], cols, 1) + np.minimum(.25, .03 * w)[:, None] * (1 - x[None] ** 2), np.repeat(self.z(s, v)[:, None], cols, 1)], -1)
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

    def grow(self, kind, at, size, out=None, m="drip", down=None):
        """Shapes of tools/places/rusticles.py at the points `at` (n, 3). `size` (n, 3): width, length, depth in metres; `out` (n, 3): away from the plate; `down` (n, 3): along it, where the plate leans."""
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
        y = np.tile([0., 1, 0], (n, 1))
        if down is not None:
            y = -np.broadcast_to(np.asarray(down, float), (n, 3))
            y = y / np.linalg.norm(y, axis=1, keepdims=True)
            x = np.cross(y, z) / np.maximum(np.linalg.norm(np.cross(y, z), axis=1, keepdims=True), 1e-9)
            z, x = np.cross(x, y), x * r.choice([-1., 1.], n)[:, None]
        axes = np.stack([x, y, z], 1) * size[:, :, None]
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

    def runs(self, g, out, more=0., bare=None, high=.15, m="pale"):
        """Crust that has run down over a grid of points (a, b, 3), b goes down: one skin of ridges that wander, fork and end in tips, with the plate
        between them. The pattern hangs on the place, so grids that meet go on in each other. `more` covers more, `bare` (a, b): 1 where nothing holds."""
        flow = g.copy()
        flow[..., 0] += .10 * wob(g, 1.3, 61) + .035 * wob(g, .45, 62)
        flow[..., 2] += .10 * wob(g, 1.4, 59) + .035 * wob(g, .47, 60)
        ridge = lambda wide, tall, k: 1 - np.abs(wob(flow * [1, wide / tall, 1], wide, k))
        tall = .55 * ridge(.34, 2.6, 63) ** 2 + .30 * ridge(.12, 1.0, 64) ** 2 + .15 * ridge(.045, .30, 65)
        lump = wob(flow * [1, .8, 1], .10, 66) + .6 * wob(flow, .045, 67)
        thick = tall - .33 + more + .17 * wob(flow * [1, .25, 1], .8, 68)
        if bare is not None:
            thick = thick - 1.2 * bare
        g = g + out * (.012 + high * np.clip(thick, 0, 1) + .016 * lump * sm(0, .15, thick) - .03 * sm(.05, -.1, thick))[..., None]
        lost = np.clip(.5 - 4.5 * thick, 0, 1)
        cells = (lost[:-1, :-1] < .98) | (lost[1:, 1:] < .98)
        n = np.cross(g[1:, :-1] - g[:-1, :-1], g[:-1, 1:] - g[:-1, :-1])
        if (n * (out if out.ndim == 3 else out[:, None])[..., :3][: n.shape[0], : n.shape[1]]).sum(-1).mean() < 0:      # its face looks away from the plate
            g, lost, cells = g[::-1], lost[::-1], cells[::-1]
        self.sheet_(m, g, keep=cells, worn=lambda P: corners(lost, cells))

    def loft(self, material, way, wide, thick, axis, n=18, rough=.02, power=2.6):
        """A solid along the points `way`, `wide` half across `axis` and `thick` half the other way: a cast or forged thing with a skin of rust."""
        way, axis = np.asarray(way, float), np.array(axis, float) / np.linalg.norm(axis)
        T = np.gradient(way, axis=0)
        T /= np.linalg.norm(T, axis=1, keepdims=True)
        A = axis - (T @ axis)[:, None] * T
        A /= np.linalg.norm(A, axis=1, keepdims=True)
        B, w = np.cross(T, A), np.linspace(0, math.tau, n + 1)
        e = lambda q: np.sign(q) * np.abs(q) ** (2 / power)
        o = A[:, None] * e(np.cos(w))[None, :, None] * np.asarray(wide)[:, None, None] + B[:, None] * e(np.sin(w))[None, :, None] * np.asarray(thick)[:, None, None]
        g = way[:, None] + o
        g += o / np.maximum(np.linalg.norm(o, axis=2, keepdims=True), 1e-6) * (rough * (wob(g, .33, 7) + .6 * wob(g, .13, 8)))[..., None]
        g[:, -1] = g[:, 0]
        self.sheet_(material, g, True)

    def well(self, decks, floor):
        """The opening of the grand staircase: the stairs and the glass dome are gone, the edges of the decks stand one under another round the dark,
        with stumps of oak posts, hanging cables and rusticles; what fell lies on the bottom under silt."""
        r, (zc, hw, hl) = self.rng, self.shaft
        lift = float(self.top(self.s_of(zc))) - self.D
        t = np.linspace(0, 4, 241)
        side = np.minimum(t.astype(int), 3)
        f = (t - side) * 2 - 1
        rim = np.stack([np.choose(side, [f, 1 + 0 * f, -f, -1 + 0 * f]), np.choose(side, [-1 + 0 * f, f, 1 + 0 * f, -f])], 1)
        rim *= np.minimum(1, 1.12 / np.maximum((np.abs(rim) ** 6).sum(1) ** (1 / 6), 1e-6))[:, None]              # corners are a little round
        at = lambda k, y: np.stack([rim[:, 0] * hw * k, y + lift + 0 * t, zc + rim[:, 1] * hl * k], 1)
        for i, y in enumerate(decks):
            k = np.linspace(1.24, .80, 14)
            g = np.stack([at(q, y - .02 - .5 * max(0, 1.02 - q) ** 1.0) for q in k], 1)
            g[..., 1] += .05 * wob(g, 1.1, i) + (.10 * wob(g, .7, i + 3) * (k < 1.02))
            g[-1] = g[0]
            edge = lambda P, i=i: np.clip(.5 + 1.5 * (.97 + .13 * wob(P, 1.5, i + 11) + .06 * wob(P, .5, i + 13) - np.maximum(np.abs(P[..., 0]) / hw, np.abs(P[..., 2] - zc) / hl)) * 2.2, 0, 1)
            self.sheet_("planks", g, True, worn=edge)
            girder = np.stack([at(1.04, y - q) for q in (.02, .16, .30, .42)], 1)
            girder += .03 * wob(girder, .5, i)[..., None]
            self.sheet_("rust", girder, True)
            line = at(1.02, y - .40)
            self.tufts(line, 60, 1.0, .03)
            j = r.integers(0, 240, 260)
            L = r.uniform(.02, .10, (260, 1))
            self.grow("crust", at(1.03, y - .1)[j] + r.normal(0, .05, (260, 3)), L * [1.2, 1.3, 1.2], None, "drip")
            if i + 1 < len(decks):
                h = y - decks[i + 1]
                wall = np.stack([at(1.30, y - q) for q in np.linspace(.3, h, 9)], 1)
                wall += .06 * wob(wall, 1.7, i + 5)[..., None]
                self.sheet_("timber", wall, True, worn=lambda P, i=i: np.clip(.30 + .55 * wob(P, 2.3, i + 21) + .2 * wob(P, .7, i + 23), 0, 1))      # what is left of the panels
                for q in np.arange(0, 240, 20):
                    if r.random() < .75:                                                   # posts, some broken off
                        a, tall = at(1.10, y)[q], h * (1 if r.random() < .6 else r.uniform(.2, .6))
                        self.loft("timber", [a - [0, h, 0], a - [0, h - tall * .5, 0], a - [0, h - tall, 0]], [.10, .085, .10], [.10, .085, .10], (1, 0, 0), 12, .012, 4)
        for _ in range(9):                                                                 # cables of the lamps
            a = at(r.uniform(.9, 1.02), decks[0] - .3)[r.integers(0, 240)]
            n = np.linspace(0, 1, 9)
            way = a + np.stack([.25 * np.sin(n * 3 + a[0]) * n, -n * r.uniform(1.5, 6), .25 * np.cos(n * 2.3 + a[2]) * n], 1)
            self.line("rope", way, .014, 5)
            self.grow("crust", way[r.integers(0, 9, 14)], r.uniform(.015, .05, (14, 1)) * [1, 1.6, 1], None, "drip")
        u, v = np.meshgrid(np.linspace(-1.35, 1.35, 40), np.linspace(-1.35, 1.35, 40), indexing="ij")
        g = np.stack([u * hw, floor + lift + 0 * u, zc + v * hl], -1)
        g[..., 1] += .35 * wob(g, 2.6, 3) + .16 * wob(g, .9, 5) + .5 * np.maximum(np.abs(u), np.abs(v)) ** 3
        self.sheet_("mud", g[::-1], True)
        for _ in range(46):                                                                # beams, posts and panels that came down
            a = g[r.integers(4, 36), r.integers(4, 36)] + [0, r.uniform(0, .5), 0]
            d = np.array([r.normal(), r.normal(0, .35), r.normal()])
            d *= r.uniform(.4, 1.6) / np.linalg.norm(d)
            self.loft(r.choice(["timber", "rust"]), [a - d, a, a + d], [.09, .09, .08], [.05, .06, .05], (0, 1, 0), 10, .015, 4)

    def telemotor(self, at):
        """All that is left of the wheel: the hydraulic steering gear of the bridge, after the picture of NOAA of 2004."""
        r, M = self.rng, "bronze"
        with self.at(kit.move(at)):
            self.lathe("iron", [(0, 0), (.31, 0), (.31, .05), (.25, .06), (0, .07)], 28)
            for a in np.arange(8) / 8 * math.tau:
                self.lathe(M, [(0, .03), (.03, .03), (.03, .095), (0, .10)], 6, (.27 * math.cos(a), 0, .27 * math.sin(a)))
            y = np.linspace(.05, .62, 12)
            self.loft(M, np.stack([0 * y, y, 0 * y], 1), np.interp(y, [.05, .62], [.125, .078]), np.interp(y, [.05, .62], [.12, .075]), (1, 0, 0), 28, .004, 9)
            for d in (-1, 1):                                                              # ribs of the pedestal
                self.loft(M, [(d * .125, .05, 0), (d * .104, .3, 0), (d * .080, .62, 0)], [.018] * 3, [.17, .13, .10], (1, 0, 0), 12, .002, 6)
            self.lathe(M, [(0, .60), (.13, .60), (.15, .64), (.15, .74), (.12, .78), (0, .78)], 24)
            self.loft(M, [(0, .76, 0), (0, .9, 0), (0, 1.12, 0)], [.066] * 3, [.066] * 3, (1, 0, 0), 28, .003, 7)
            self.loft(M, [(0, 1.115, 0), (0, 1.12, 0), (0, 1.165, 0), (0, 1.17, 0)], [.0, .112, .112, 0], [.0, .10, .10, 0], (1, 0, 0), 28, .002, 9)
            for x in (-.08, 0, .08):
                for z in (-.07, .07):
                    self.lathe(M, [(0, 1.16), (.022, 1.16), (.022, 1.205), (.012, 1.21), (.012, 1.225), (0, 1.225)], 6, (x, 0, z))
            self.lathe(M, [(0, .72), (.045, .72), (.045, .93), (.06, .935), (.06, .965), (.03, .97), (.03, .99), (0, .99)], 16, (-.17, 0, 0))
            c = np.array([.10, .52, .15])                                                 # the toothed wheel with its five spokes stands before the column
            a = np.linspace(0, math.tau, 97)
            ring = lambda R_, z_: np.stack([c[0] + R_ * np.cos(a), c[1] + R_ * np.sin(a), c[2] + z_ + 0 * a], 1)
            tooth = .006 * np.sign(np.sin(a * 48 + .3))
            self.sheet_(M, np.stack([ring(.255, -.03), ring(.285, -.03), ring(.285, .03), ring(.255 + tooth, .03), ring(.255, -.03)], 1), True)
            for q in np.arange(5) / 5 * math.tau + .5:
                e = np.array([math.cos(q), math.sin(q), 0])
                self.loft(M, [c + e * k for k in (.03, .1, .18, .26)], [.022, .015, .013, .020], [.010] * 4, np.cross(e, (0, 0, 1)), 10, .002, 5)
            with self.at(kit.move(c) @ kit.turn(math.pi / 2, "X")):
                self.lathe(M, [(0, -.09), (.05, -.09), (.055, -.02), (.055, .05), (.03, .07), (.03, .10), (0, .10)], 18)
            self.loft(M, [(.13, .78, .06), (.20, .86, .08), (.26, .86, .08)], [.05, .075, .06], [.05, .06, .05], (0, 1, 0), 16, .004)
            self.loft(M, [(.24, .80, .10), (.28, .90, .10), (.27, .98, .09)], [.055, .06, .02], [.07, .075, .02], (1, 0, 0), 16, .004)
            for d in (-.045, .045):                                                        # the frame that stands out to the side
                self.loft(M, [(.24, .80 + d * 1.2, .10), (.45, .755 + d, .10), (.66, .70 + d, .10)], [.014] * 3, [.022] * 3, (0, 1, 0), 10, .002, 5)
            for x, h in ((.36, .775), (.64, .705)):
                self.loft(M, [(x, h - .055, .10), (x, h, .10), (x, h + .055, .10)], [.016] * 3, [.024] * 3, (1, 0, 0), 10, .002, 5)
            self.lathe(M, [(0, .60), (.035, .60), (.04, .66), (.04, .80), (.02, .81), (0, .81)], 14, (.64, 0, .10))
            for x, z, R_ in ((-.13, .17, .06), (-.04, .22, .055)):                           # hand wheels of the valves
                with self.at(kit.move(x, .40, z) @ kit.turn(math.pi / 2, "X")):
                    self.lathe(M, [(R_ * .75, -.01), (R_, -.012), (R_, .012), (R_ * .75, .01)], 20)
                    self.lathe(M, [(0, -.08), (.015, -.08), (.015, .02), (0, .02)], 8)
                    self.box_(M, (0, 0, 0), (R_ * .8, .006, .008))
            bend = lambda pts, R_: self.line(M, curve(pts), R_, 9)
            bend([(.10, 1.08, .02), (.13, 1.02, .05), (.12, .93, .10), (.02, .80, .16), (-.10, .66, .18), (-.13, .52, .17), (-.13, .42, .17)], .013)      # copper tubes, bent as they were left
            bend([(-.15, .40, .15), (-.17, .22, .16), (-.18, .10, .20), (-.12, .04, .33), (.05, .035, .40), (.22, .05, .36), (.33, .09, .30)], .019)
            bend([(-.10, .38, .15), (-.13, .20, .19), (-.10, .08, .28), (.08, .05, .33), (.24, .08, .28), (.38, .06, .22)], .017)
            bend([(-.17, .72, 0), (-.18, .5, .05), (-.19, .25, .08), (-.24, .05, .14), (-.2, .03, .30), (0, .03, .47), (.25, .03, .45)], .015)
            n = 260
            q, h = r.uniform(0, math.tau, n), r.uniform(.04, 1.1, n)
            w = np.interp(h, [.05, .62, .7, .78, 1.1], [.13, .08, .14, .07, .07])
            L = .006 + .022 * r.random(n) ** 2.5
            self.grow("crust", np.stack([w * np.cos(q), h, w * np.sin(q)], 1), np.stack([L, L * 1.3, L], 1), None, "fresh")
            for x, z, L_ in ((-.27, .22, .11), (.02, .36, .06), (-.1, -.3, .09)):
                self.grow("clump", [(x, .10, z)], [(L_, L_, L_)], None, "drip")

    def window(self, at, side, w=.62, h=.86, leaf=1.75, pane=True):
        """A bronze window of the officers' quarters: frame, transom, the leaf that hangs open."""
        x, y, z = at
        X = lambda d, u, v: (x + side * d, y + v, z + u)
        self.sheet_("hole", np.array([[X(.02, u, v) for v in (-h / 2, h / 2)] for u in (-w / 2, w / 2)])[::side], True)
        for u in (-w / 2, w / 2):
            self.loft("bronze", [X(.03, u, v) for v in np.linspace(-h / 2 - .03, h * .98, 8)], [.028] * 8, [.032] * 8, (0, 0, 1), 10, .003, 6)
        for v in (-h / 2, h / 2, h * .95):
            self.loft("bronze", [X(.035, u, v) for u in np.linspace(-w / 2 - .03, w / 2 + .03, 6)], [.028] * 6, [.035] * 6, (0, 1, 0), 10, .003, 6)
        self.sheet_("bronze", np.array([[X(.03, u, v) for v in (h / 2, h * .95)] for u in (-w / 2, w / 2)])[::side], True)
        if leaf:
            c, d = -math.cos(leaf), math.sin(leaf)
            P = lambda t, v: (x + side * (.05 + t * d), y + v, z + w / 2 + .03 + t * c * -1)
            for t in (.02, w):
                self.loft("bronze", [P(t, v) for v in np.linspace(-h / 2, h / 2, 6)], [.026] * 6, [.018] * 6, (0, 0, 1), 10, .002, 6)
            for v in (-h / 2, h / 2):
                self.loft("bronze", [P(t, v) for t in np.linspace(0, w, 5)], [.026] * 5, [.018] * 5, (0, 1, 0), 10, .002, 6)
            if pane:
                self.sheet_("rustpale", np.array([[P(t, v) for v in (-h / 2, h / 2)] for t in (.02, w)]), True, clean=.6)
        self.grow("crust", [X(.05, u, h * .97) for u in self.rng.uniform(-w / 2, w / 2, 30)], self.rng.uniform(.012, .04, (30, 1)) * [1, 1, 1], None, "pale")
        self.grow("cord", [X(.05, u, -h / 2) for u in self.rng.uniform(-w / 2, w / 2, 12)], self.rng.uniform(.10, .45, (12, 1)) * [.3, 1, .3], None, "drip")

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
            self.sheet_("mud", g if side > 0 else g[::-1])                            # its foot goes under the bed, so there is no edge to see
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
        gone, shaft = self.eaten(int(y1 * 5), .56, 6), getattr(self, "shaft", None)       # shaft (z, half width, half length): an opening through all decks
        inside = lambda P, k=1.: 0 * P[..., 0] if shaft is None else sm(1.16, 1.02, np.maximum(np.abs(P[..., 0]) / shaft[1], np.abs(P[..., 2] - shaft[0]) / shaft[2]) * k)
        if shaft and z0 < shaft[0] < z1:                                                   # rows and columns close enough to draw its edge
            zz = np.unique(np.concatenate([zz, shaft[0] + np.linspace(-1.3, 1.3, 17) * shaft[2]]))
            x = np.unique(np.concatenate([x, np.linspace(-1.3, 1.3, 17) * shaft[1] / w]))
            g = np.stack([x[None] * np.interp(zz, z, half)[:, None], np.repeat((y1 + np.interp(zz, z, lift))[:, None], len(x), 1), np.repeat(zz[:, None], len(x), 1) + 0 * x], -1)
            if curve:
                g[..., 2] += curve * (1 - x[None] ** 2) * ((zz - z0) / (z1 - z0))[:, None]
        self.sheet_(roof, g[:, ::-1], True, worn=lambda P: np.maximum(gone(P), inside(P)))
        under = (g - [0, .75, 0])[7 if len(zz) > 14 else 1:-1, 1:-1][:, ::-1]
        self.sheet_("hole", under, True, keep=inside(under[:-1, :-1], .9) < .5)
        for b in zz[1:-1]:                                    # the beams, seen where the deck is gone
            w = float(np.interp(b, z, half))
            if shaft and abs(b - shaft[0]) < shaft[2] * 1.1:
                for s_ in (-1, 1):
                    self.bar("rust", (s_ * shaft[1] * 1.1, y1 + float(np.interp(b, z, lift)) - .24, b), (s_ * w * .97, y1 + float(np.interp(b, z, lift)) - .24, b), .09, 5)
                continue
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
# Half breadth of the forecastle by metres from its foremost point. Up to 2 m it is measured in NOAA's picture of 2004 (the rail over the deck, posts 1.07 m
# high), farther on the photographic mosaic of the wreck from above of 2010 (National Geographic, 2012), within 0.3 m and 3 %; the full breadth is reached
# 53-55 m from the stem (S. Halpern, titanicology.com). It is the wreck that is measured, not a plan of the yard.
FORECASTLE = [(0, 0), (.06, .28), (.25, .58), (.5, .78), (1, 1.18), (1.5, 1.6), (2, 1.97), (3, 2.65), (5, 3.9), (7, 5.05), (10, 6.6), (15, 8.9), (20, 10.4), (30, 12.3), (40, 13.3), (54, 14.1)]


SAG = .95            # metres the deck behind the stem has sunk between the side plates
sagged = lambda z: SAG * sm(116, 127, z)


def titanic():
    return Ship("titanic").lines(269.1, 28.2, 19.7, sheer=(2.2, 3.4), counter=.05, fore=(.80, .40), aft=(.80, .26)).fair(FORECASTLE)


def curve(pts, n=7):
    """A smooth way through points (Catmull-Rom)."""
    P = np.asarray(pts, float)
    P = np.concatenate([2 * P[:1] - P[1:2], P, 2 * P[-1:] - P[-2:-1]])
    t = np.arange(n)[:, None] / n
    out = [.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t ** 2 + (3 * b - a - 3 * c + d) * t ** 3) for a, b, c, d in zip(P, P[1:], P[2:], P[3:])]
    return np.concatenate(out + [P[-2:-1]])


def corners(a, keep):
    """A value for every corner of the triangles that sheet_ makes of a grid (a, b) with the cells `keep`."""
    return np.stack([a[:-1, :-1], a[1:, :-1], a[1:, 1:], a[:-1, :-1], a[1:, 1:], a[:-1, 1:]], 2)[keep].reshape(-1)


def prow(m, a, b, H):
    """The very prow between the ends `a` and `b` of the side rails, after the picture of NOAA of 2004: the plates flare from the stem to a round
    edge; the head of the stem and the roller of the fairlead beside it stand under fresh rust, the deck behind them has sagged and is torn."""
    r = m.rng
    q = np.linspace(0, math.pi, 61)
    x = np.linspace(-1, 1, 61)
    back = m.behind(np.abs(x * a[0]))
    back /= back[0]                                                                         # the edge of the deck, see FORECASTLE
    edge = np.stack([a[0] * -x, np.full(61, a[1] + .02), H + .22 - (H + .22 - a[2]) * back], 1)
    q = np.arctan2(1.2 * back + .35, -x * .9 + 1e-9) * 0 + np.linspace(0, math.pi, 61)
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(edge, axis=0), axis=1))])
    sag = lambda p: .50 * np.exp(-(((p[..., 0] + .20) / .38) ** 2 + ((p[..., 2] - H + .05) / .60) ** 2))      # the edge hangs down beside the stem
    mid = d[-1] / 2
    at_x = lambda x_: float(np.interp(x_, edge[:, 0], d))                                     # the posts stand where the picture has them: 0.94 m to starboard, by the stem, 0.64 m to port
    posts = [at_x(-.94), at_x(-.15), at_x(.64)]
    line = lambda a_, b_: np.array([[np.interp(q_, d, edge[:, i]) for i in range(3)] for q_ in np.linspace(a_, b_, max(3, int((b_ - a_) / .05)))])
    n_ = max(1, round(posts[0] / .98))
    m.old_rail(line(0, posts[0]), gone=0, posts=np.linspace(0, posts[0], n_ + 1), lumps=11)
    m.old_rail(line(posts[2], d[-1]), gone=0, step=.98, lumps=9)
    m.old_rail(line(posts[0], posts[2]), rows=3, gone=0, lumps=8, posts=[0, posts[1] - posts[0], posts[2] - posts[0]])
    for q_, y_, L_ in ((posts[1], .98, (.20, .52, .17)), (posts[1], .62, (.24, .30, .20)), (posts[0], 1.06, (.24, .34, .22)), (posts[0], .80, (.17, .42, .16)), (posts[2], 1.04, (.18, .36, .17))):
        o_ = np.array([np.interp(q_, d, edge[:, i]) for i in range(3)])                   # sheaths of fresh rust on the posts by the stem
        m.grow("clump", [o_ + [.02, y_, .02]], [L_], None, "fresh")
    drop = edge - np.stack([0 * d, sag(edge), 0 * d], 1)
    # The flared plates under the edge.
    s = np.array([float(m.s_of(min(z, H))) for z in edge[:, 2] - .22 * (1 - back)])
    side = np.where(x < 0, -1., 1.)
    foot = np.stack([m.at_(s_, 1., 1) for s_ in s]) * np.stack([side, side * side, side * side], 1)
    foot[30] = [0, foot[30][1], H]
    foot[:, 2] += .34 * (1 - np.abs(x)) ** 3                                                # the plates close on the stem
    t = np.linspace(0, 1, 26)
    g = foot[:, None] + (drop - foot)[:, None] * np.stack([t ** 1.7, t, t ** 1.7], 1)[None]
    out = np.stack([x, 0 * q, .25 + .9 * (1 - np.abs(x)) ** 2], 1)
    out /= np.linalg.norm(out, axis=1, keepdims=True)
    g += out[:, None] * (.030 * wob(g, .9, 3) + .014 * wob(g, .31, 5))[..., None]
    m.sheet_("rust", g[::-1], True, plated=True)
    rim = drop + out * .012
    for k_, up, wide in ((0, .0, .036), (1, -.10, .016)):                                    # the half round along the edge and the flange under it
        c = rim + [0, up, 0]
        w = np.arange(8) / 7 * math.tau
        T = np.gradient(c, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True)
        B = np.cross(T, [0, 1., 0]); B /= np.linalg.norm(B, axis=1, keepdims=True)
        U = np.cross(B, T)
        R = wide * (1 + .35 * wob(c, .23, k_ + 2) + .2 * wob(c, .09, 4))[:, None, None]
        broken = lambda P: np.clip(1.15 * sm(-1.45, -1.1, P[..., 0]) * sm(-.02, -.2, P[..., 0]) - .5 * (.5 + .5 * wob(P, .27, 51 + k_)), 0, 1)      # beside the stem it is rusted through
        m.sheet_("rustpale", (c[:, None] + R * (B[:, None] * np.cos(w)[None, :, None] + U[:, None] * np.sin(w)[None, :, None]))[::-1], clean=.4, worn=broken)
    # Between the post to starboard and the roller the plate itself is torn: ragged pieces stand and hang along the edge.
    x_ = np.linspace(-1.02, -.16, 34)
    e_ = np.stack([np.interp(x_, edge[:, 0], drop[:, i]) for i in range(3)], 1)
    o_ = np.stack([np.interp(x_, edge[:, 0], out[:, i]) for i in range(3)], 1)
    v_ = np.linspace(-.42, .30, 24)
    g_ = e_[:, None] + v_[None, :, None] * [0, 1, 0]
    g_ += o_[:, None] * (.05 + .10 * wob(g_, .30, 41) + .05 * wob(g_, .12, 42) - .16 * np.clip(v_, 0, 1)[None])[..., None]
    m.sheet_("drip", g_, True, worn=lambda P: np.clip(.10 + 2.0 * np.clip(P[..., 1] - np.interp(P[..., 0], x_, e_[:, 1]) - .16 * wob(P * [1, 0, 0], .33, 43), 0, 1) * 2 + .45 * (wob(P, .22, 44) - .2), 0, 1))
    p_ = g_[r.integers(0, 34, 320), r.integers(0, 17, 320)]
    L = .010 + .035 * r.random(320) ** 2
    m.grow("crust", p_, np.stack([L * 1.3, L, L], 1), None, "pale")
    # What is left of the deck: a skin of crust, folded, with a hole behind the head of the stem.
    k = np.linspace(0, 1, 40)
    lid = np.stack([edge[:, 0:1] * k, np.repeat(edge[:, 1:2], 40, 1), a[2] + (edge[:, 2:3] - a[2]) * k], -1)
    lid[..., 1] += -sag(lid) - .02 + (-SAG * sm(.5, 2.7, H - lid[..., 2]) + .085 * wob(lid, .85, 3) + .045 * wob(lid, .34, 5) + .025 * wob(lid, .15, 9)) * np.minimum(1, (1 - k) * 6 + .25)
    hole = lambda p: np.clip(1.5 - np.hypot((p[:, 0] + .30) / .42, (p[:, 2] - H + .85) / .36) - .5 * wob(p, .5, 3), 0, 1)
    m.sheet_("drip", lid, True, worn=hole)
    under = lid * [.9, 1, 1] - [0, .42, .05] + (.16 * wob(lid, .5, 21) + .07 * wob(lid, .2, 22))[..., None] * [0, 1, 0]      # what has fallen in lies in the hole
    m.sheet_("drip", under, True)
    n = 1500
    i, j = r.integers(0, 61, n), (39.9 * (1 - r.random(n) ** 1.6 * .7)).astype(int)
    L = .02 + .09 * r.random(n) ** 2
    keep = hole(lid[i, j]) < .3
    for name, part in (("pale", slice(0, 1050)), ("drip", slice(1050, None))):
        at = lid[i, j][part][keep[part]]
        m.grow("crust", at, (np.stack([L * 1.3, L * .8, L], 1)[part])[keep[part]], None, name)
    # The head of the stem: a round casting on a column with ribs, and the roller on the starboard side of it.
    tip = np.array([.05, a[1] - .02, H + .34])
    Y = np.concatenate([np.linspace(-6., -3., 16), np.linspace(-2.95, -1.3, 60), np.linspace(-1.28, -.02, 90), np.linspace(-.01, .312, 40)])
    fore = lambda y: np.interp(y, [-6, -2.7, 0, 1], [-.32, .27, 0, 0])
    top = np.sqrt(np.clip(1 - (np.maximum(Y - .14, 0) / .172) ** 2.6, 0, 1))
    R = (.128 + .015 * np.sin(Y * 7) + .022 * sm(-.62, -.12, Y)) * top
    w = np.linspace(0, math.tau, 161)
    c = np.stack([R[None] * np.cos(w)[:, None], np.repeat(Y[None], 161, 0), R[None] * np.sin(w)[:, None] + fore(Y)], -1) + tip
    o = np.stack([np.cos(w), 0 * w, np.sin(w)], 1)
    ring = np.stack([np.repeat(np.cos(w)[:, None], len(Y), 1) * .2, np.repeat(Y[None], 161, 0) * .22, np.repeat(np.sin(w)[:, None], len(Y), 1) * .2], -1)      # drawn out downwards: folds, not lumps
    ring[..., 0] += .03 * wob(c, .5, 71)
    folds = .030 * (1 - 2 * np.abs(wob(ring, .17, 72))) + .014 * (1 - 2 * np.abs(wob(ring, .07, 73)))
    grain_ = .007 * wob(c, .06, 74) + .0045 * wob(c, .028, 75) + .012 * wob(c, .21, 76)
    c += o[:, None] * ((folds * sm(.29, .02, Y)[None] + grain_) * np.minimum(1, R / .08)[None])[..., None]
    m.sheet_("drip", c[::-1], True)
    # Over the brown body lie the bright rust in patches and drips, and the pale crust on top of the head.
    patch = 1.5 * wob(ring * [1, 1.6, 1], .19, 77) + .8 * wob(c, .11, 78) + .4 * wob(c, .045, 79)
    for name, lie, raise_ in (("fresh", patch + .75 * sm(-.9, -.15, Y)[None] - .55 * sm(-1.1, -2.4, Y)[None] - .5 * sm(.14, .28, Y)[None], .010),
                              ("pale", 1.1 * wob(c, .15, 80) + .6 * wob(c, .05, 81) + 1.35 * sm(.06, .26, Y)[None] - 1.0 + .55 * sm(-.7, -1.5, Y)[None], .016)):
        lost = np.clip(.5 - 1.3 * lie, 0, 1)
        lost[-1] = lost[0]
        over = c + o[:, None] * (raise_ * sm(.75, .1, lost) - .004)[..., None] + [0, 1, 0] * (raise_ * (1 - top[None]) * sm(.75, .1, lost))[..., None]
        cells = np.minimum(lost[:-1, :-1], lost[1:, 1:]) < .98
        cells[:, :15] = False
        m.sheet_(name, over[::-1], keep=cells[::-1], worn=lambda P, W=corners(lost[::-1], cells[::-1]): W)
    x = np.linspace(-.52, -.02, 26)                                                         # the roller
    c = np.stack([np.repeat(x[None], 33, 0), np.cos(np.linspace(0, math.tau, 33))[:, None] * np.repeat(.10 * np.clip((x + .54) / .05, 0, 1)[None] ** .5, 33, 0), np.sin(np.linspace(0, math.tau, 33))[:, None] * np.repeat(.115 * np.clip((x + .54) / .05, 0, 1)[None] ** .5, 33, 0)], -1) + tip + [0, .0, -.10]
    b_ = .018 * wob(c, .25, 6) + .012 * wob(c, .09, 7)
    b_[-1] = b_[0]
    c[..., 1:] += (c - (tip + [0, .0, -.10]))[..., 1:] / .11 * b_[..., None]
    m.sheet_("drip", c, True)
    web = np.stack([np.stack([np.full(12, x_), np.linspace(-1.5, -.06, 12), -.04 - .10 * np.linspace(1, 0, 12)], 1) for x_ in np.linspace(-.42, -.06, 8)], 0) + tip     # the plate under it
    web[..., 2] += .015 * wob(web, .4, 3) + np.linspace(-.12, .04, 8)[:, None]
    m.sheet_("drip", web, True)
    def coat(n, y0, y1, rad, size, kind, name, long=1., arc=(0, math.tau)):
        w, y, L = r.uniform(*arc, n), r.uniform(y0, y1, n), r.uniform(*size, n)
        o = np.stack([np.cos(w), 0 * w, np.sin(w)], 1)
        m.grow(kind, tip + o * rad + np.stack([0 * y, y, fore(y)], 1), np.stack([L, L * long, L], 1), o, name)
    coat(300, -.9, .20, .135, (.010, .035), "crust", "fresh", 1.8)
    coat(160, -3.0, -.6, .14, (.012, .045), "crust", "fresh", 1.8)
    coat(50, -.3, .1, .16, (.02, .05), "crust", "drip")
    coat(320, .10, .27, .115, (.008, .026), "crust", "pale", .8)
    coat(420, -2.7, -.1, .14, (.012, .045), "crust", "pale", 1.7)
    coat(12, -1.2, .05, .12, (.35, .6), "stream", "fresh", 1.1, (-.4, 3.5))
    coat(12, -2.0, -.3, .12, (.35, .7), "stream", "pale", 1.1, (-.4, 3.5))
    coat(26, -2.4, -.2, .13, (.05, .13), "clump", "fresh", 2.2)
    x = r.uniform(-.52, -.05, 70)
    m.grow("crust", tip + np.stack([x, r.uniform(-.09, .10, 70), r.uniform(-.2, .02, 70)], 1), r.uniform(.02, .05, (70, 1)) * [1.4, .8, 1], None, "fresh")
    x = r.uniform(-.55, -.35, 9)
    m.grow("clump", tip + np.stack([x, 0 * x, r.uniform(-.12, .06, 9)], 1), r.uniform(.12, .30, (9, 1)) * [.45, 1, .4], None, "fresh")
    # Crust that has run down from the edge over the flare: one skin of ridges that wander, fork and end in tips, with the plate between them.
    ua = np.sort(np.concatenate([np.linspace(0, d[-1], 150), mid + np.linspace(-1.5, 1.5, 230)]))
    va = np.linspace(0, 1, 170) ** 1.15
    near = lambda a_: np.stack([np.interp(ua, d, a_[:, i]) for i in range(3)], 1)
    F, D, O = near(foot), near(drop), near(out)
    v_ = 1 - va
    m.runs(F[:, None] + (D - F)[:, None] * np.stack([v_ ** 1.7, v_, v_ ** 1.7], 1)[None], O[:, None], -.02)
    i, f = r.integers(1, 60, 1500), r.random(1500) ** .8                                    # knobs of crust between the runs, thick in places
    at = foot[i] + (drop[i] - foot[i]) * np.stack([f ** 1.7, f, f ** 1.7], 1) + (foot[np.minimum(i + 1, 60)] - foot[i]) * r.random((1500, 1))
    take = wob(at * [1, .35, 1], .55, 31) + .5 * wob(at, .2, 32) > .1
    L = .012 + .045 * r.random(1500) ** 2.2
    m.grow("crust", at[take], np.stack([L * 1.1, L * 1.5, L * .8], 1)[take], out[i][take], "pale")
    i = r.integers(2, 59, 46)
    L = r.uniform(.06, .30, 46)
    m.grow("clump", rim[i] - [0, .05, 0], np.stack([L * .6, L, L * .5], 1), None, "drip")
    i = r.integers(2, 59, 14)
    f = r.uniform(.45, .95, 14)
    L = r.uniform(.12, .36, 14)
    m.grow("clump", foot[i] + (drop[i] - foot[i]) * np.stack([f ** 1.7, f, f ** 1.7], 1) + out[i] * .05, np.stack([L * .55, L, L * .45], 1), out[i], "fresh")
    # Who lives on the rail: a feather star on a post, a gorgonian on the top bar.
    star = np.array([np.interp(posts[0], d, edge[:, i]) for i in range(3)])
    m.grow("lily", [star + [-.02, .52, .04]], [[.36, .36, .36]], [[-.8, 0, .5]], "lily")
    bush = np.array([np.interp(posts[1], d, edge[:, i]) for i in range(3)])
    m.grow("fan", [bush + [0, 1.13, 0]], [[.17, .24, .17]], [[-.4, 0, 1]], "fan")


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
        s_ = np.linspace(f0, .978, 34)
        g = np.stack([m.at_(s_, 1., side), m.edge(s_, side)], 1)
        g = np.stack([g[:, 0] * (1 - t) + g[:, 1] * t for t in np.linspace(0, 1, 4)], 1)
        m.sheet_("rust", g if side < 0 else g[::-1], True, plated=True)
        rail = m.edge(np.linspace(f0, .978, 60), side)
        m.old_rail(rail)
        fore = np.linspace(.985, .60, 60)
        m.tufts(rail + [side * .10, .02, 0], 110, 1.3, .034)                               # rusticles on the edge of the forecastle, on its rail, under the deck
        m.tufts(m.at_(fore, .998, side) + [side * .07, 0, 0], 100, 1.5, .036, holes=lost)
        m.tufts(m.at_(np.linspace(s0 + .10, f0, 60), 1., side) + [side * .08, .03, 0], 130, 1.5, .036, holes=lost)
    a, b = m.edge(np.array(.978), -1), m.edge(np.array(.978), 1)
    prow(m, a, b, H)
    z_ = H + .06 - np.concatenate([np.linspace(0, 1, 150) ** 1.25 * 11, np.linspace(11, 39, 260)[1:]])      # crust that has run down the plates from the edge of the deck, finer near the stem
    for side in (-1, 1):
        s_ = np.minimum(m.s_of(z_), .99995)
        v_ = np.concatenate([np.linspace(0, 6.2, 90), 6.2 + np.linspace(0, 1, 40)[1:] ** 1.2 * 5.5])
        top_, cut = m.top(s_)[:, None], v_[None] < 2.55
        up_ = m.edge(s_, side)[:, None] + (m.at_(s_, 1., side) - m.edge(s_, side))[:, None] * np.minimum(v_ / 2.55, 1)[None, :, None]
        low = m.at_(np.repeat(s_[:, None], len(v_), 1), 1 - np.maximum(v_ - 2.55, 0)[None] / top_, side)
        g = np.where(cut[..., None], up_, low)
        o = np.cross(np.gradient(g, axis=0), np.gradient(g, axis=1))
        o *= np.sign(o[..., :1] * side + 1e-9)
        o /= np.maximum(np.linalg.norm(o, axis=2, keepdims=True), 1e-9)
        bare = np.maximum(np.where(lost(g), 1., 0), ((s_[:, None] > .978) & (v_[None] < 2.5)) * 1.) + sm(9, 11.7, v_)[None] * .5
        m.runs(g, o, -.08, bare, .32, "drip")
        m.runs(g, o, -.27, bare, .48)
    for side in (-1, 1):                                                                   # silt along the edges of the decks, round the gear and the coamings
        e_ = m.edge(np.linspace(f0, .96, 60), side)
        m.drift(e_ - np.stack([0 * e_[:, 0] + side * .85, sagged(e_[:, 2]) - .05, 0 * e_[:, 0]], 1), 130, (.2, .7), (.01, .05), off=.2)
        m.drift(m.at_(np.linspace(s0 + .1, f0, 60), 1., side) - [side * .9, -.08, 0], 150, off=.14)
        for z, r, x_ in ((H - 8, .7, 2.7), (H - 17, .9, 4.7)):
            a_ = np.linspace(0, math.tau, 20)
            m.drift(np.stack([side * x_ + r * np.cos(a_), np.full(20, float(m.top(m.s_of(z))) + 2.62 - float(sagged(z))), z + r * np.sin(a_)], 1), 14, (.25, .6), (.02, .06), .05)
    m.drift([(-7, float(m.top(m.s_of(H - 23))) + 2.62, H - 24.0), (0, float(m.top(m.s_of(H - 23))) + 2.62, H - 21.2), (7, float(m.top(m.s_of(H - 23))) + 2.62, H - 24.0)], 60)
    for q_ in (-2.2, 2.2):
        m.drift([(q_ * 1.35, float(m.top(m.s_of(H - 25))) + 2.62, H - 27), (q_ * 1.35, float(m.top(m.s_of(H - 25))) + 2.62, H - 22)], 24)
        m.drift([(0, float(m.top(m.s_of(H - 5))) + 2.62 - SAG, H - 3), (q_ * .2, float(m.top(m.s_of(H - 5))) + 2.62 - float(sagged(H - 9)), H - 9)], 26)
    rust_, holds = m.eaten(77, .34, 5), ((H - 24.5, 2.75, 2.0), (H - 43.5, 2.6, 2.4), (H - 51, 2.6, 2.4), (H - 88, 3.0, 3.8))
    eat = lambda p: np.maximum(rust_(p), np.max([(np.abs(p[:, 0]) < w - .1) & (np.abs(p[:, 2] - z) < l - .1) for z, w, l in holds], 0))      # no deck in a hatch
    m.deck("planks", f0, .972, 1., lambda s: 2.55 - sagged(m.z(s, 1.)), step=.6, worn=eat, cols=41, half=lambda q: np.abs(m.edge(q, 1)[..., 0]))
    m.deck("hole", f0, .97, 1., lambda s: 1.75 - sagged(m.z(s, 1.)), width=.93, half=lambda q: np.abs(m.edge(q, 1)[..., 0]))
    v = np.linspace(0, 1, 12)
    stem = np.stack([0 * v, float(m.top(1.)) * v, m.z(1., v)], -1)                       # the stem bar closes the plates
    m.line("rust", np.concatenate([stem, stem[-1:] + [0, .3, .02]]), .075, 8)
    z_, v_ = H - np.linspace(0, 1, 26) ** 1.5 * 2.2, np.linspace(0, 1, 60)                # the last plates before the stem bar
    for side in (-1, 1):
        g = m.at_(np.repeat(np.minimum(m.s_of(z_), .99999)[:, None], 60, 1), np.repeat(v_[None], 26, 0), side)
        g[0, :, 0] = side * .03
        g[..., 0] += side * .03 * wob(g, 1.1, 91)
        m.sheet_("rust", g if side < 0 else g[::-1], True, plated=True)
    m.deck("planks", s0 + .02, f0, 1., step=.6, worn=eat, cols=33)
    m.deck("hole", s0 + .10, f0, 1., -.8, width=.93, step=.6, cols=33, worn=lambda p: ((np.abs(p[:, 0]) < 3.6) & (np.abs(p[:, 2] - H + 88) < 4.6)) * 1.)
    for side in (-1, 1):                                                                   # the iron waterway along the edge of the decks
        for a_, b_, up in ((f0, .968, 2.58), (s0 + .1, f0, .05)):
            e = (m.edge(np.linspace(a_, b_, 70), side) + [0, .03, 0] if up > 1 else m.at_(np.linspace(a_, b_, 70), 1., side) + [0, up, 0]) * [.995, 1, 1]
            g = np.stack([e, e + [0, .16, 0], e + [-side * .07, .16, 0], e + [-side * .09, .03, 0], np.stack([side * np.maximum(np.abs(e[:, 0]) - .55, 0), e[:, 1] + .03, e[:, 2]], 1)], 1)
            m.sheet_("rust", g if side < 0 else g[::-1], True)
    fy = lambda z: float(m.top(m.s_of(z))) + 2.6 - float(sagged(z))
    x = np.linspace(-1, 1, 9)
    w = float(m.half(f0, 1.))
    e = np.stack([x[:, None] * [w, (w + float(m.edge(f0, 1)[0])) / 2, float(m.edge(f0, 1)[0])], float(m.top(f0)) + np.repeat(np.array([[0, 1.3, 2.55]]), 9, 0), np.full((9, 3), float(m.z(f0, 1.)))], -1)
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
        for z, r, x_ in ((H - 8, .56, 2.7), (H - 17, .74, 4.7)):                                   # capstans and windlass drums
            m.lathe("iron", [(0, 0), (r * 1.25, 0), (r * 1.2, .10), (r * .86, .22), (r * .80, .55), (r * .84, .88), (r * 1.08, .98), (r * 1.14, 1.10), (r * 1.08, 1.22), (r * .8, 1.32), (r * .4, 1.37), (0, 1.38)], 40, (s_ * x_, fy(z), z))
            a_ = m.rng.uniform(0, math.tau, 90)                                            # a skirt of rust under the head, silt and crust on it
            L = m.rng.uniform(.10, .34, 90)
            o_ = np.stack([np.cos(a_), 0 * a_, np.sin(a_)], 1)
            at = np.array([s_ * x_, fy(z), z])
            m.grow("clump", at + o_ * r * 1.05 + [0, 1.04, 0], np.stack([L * .5, L, L * .4], 1), o_, "drip")
            q_, h_ = m.rng.uniform(0, math.tau, 420), m.rng.uniform(.1, .95, 420)
            o_ = np.stack([np.cos(q_), 0 * q_, np.sin(q_)], 1)
            L = .015 + .06 * m.rng.random(420) ** 2
            m.grow("crust", at + o_ * r * .82 + np.stack([0 * h_, h_, 0 * h_], 1), np.stack([L, L * 1.6, L], 1), o_, "drip")
            k_ = np.sqrt(m.rng.random(360)) * r * 1.05
            L = .04 + .11 * m.rng.random(360) ** 2
            m.grow("crust", at + o_[:360] * k_[:, None] + np.stack([0 * k_, 1.41 - .20 * (k_ / r) ** 2.5, 0 * k_], 1), np.stack([L * 1.3, L * .7, L], 1), None, "pale")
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
        m.loft("rust", [put(0, 1.4, .0), put(0, .7, .25), put(0, .0, .42), put(0, -.75, .5)], [.15, .17, .19, .22], [.13, .14, .15, .18], t, 18, .02, 5)      # the shank
        a_ = np.linspace(-1, 1, 21)
        m.loft("rust", [put(1.22 * q, -.98 + .10 * q * q, .50) for q in a_], .27 - .07 * np.abs(a_) ** 2, .30 - .08 * np.abs(a_) ** 2, (0, 1, 0), 20, .025, 4)     # the crown
        for d in (-1, 1):                                                                  # the flukes: broad at the root, a blunt point beside the pipe
            f_ = np.linspace(0, 1, 16)
            m.loft("rust", [put(d * (1.02 + .10 * math.sin(q * 3)), -.95 + 1.95 * q, .56 - .16 * q) for q in f_], np.interp(f_, [0, .15, .45, .8, 1], [.24, .30, .33, .20, .03]), np.interp(f_, [0, .3, 1], [.24, .15, .04]), t, 20, .02, 3.2)
            m.loft("rust", [put(d * (.98 + .03 * q), -.8 + 1.5 * q, .70 - .16 * q) for q in f_], np.interp(f_, [0, 1], [.07, .03]), np.interp(f_, [0, .4, 1], [.10, .10, .02]), t, 10, .012, 4)
        n_ = 420
        q_, L = m.rng.uniform(-1.3, 1.3, n_), .02 + .08 * m.rng.random(n_) ** 2.2
        m.grow("crust", np.array([put(q, -.98 + .1 * q * q + m.rng.uniform(-.2, .24), .72) for q in q_]), np.stack([L * 1.2, L, L], 1), o, "pale")
        bar = np.array([put(a, -1.2, .62) for a in np.linspace(-1.3, 1.3, 14)])
        m.tufts(bar, 40, .9, .034)
        for z in (H - 26, H - 34):
            m.lathe("rust", [(.27, 0), (.27, 1.0), (.46, 1.45), (.40, 1.46), (.2, 1.05)], 16, (s_ * 4.2, fy(z), z))
    m.hatch((0, fy(H - 24.5), H - 24.5), (2.75, 2.0), .95, 3)                                  # hatch no. 1: its cover lies away on the mud
    for s_ in (-1, 1):                                                                    # the breakwater
        m.sheet_("rust", np.array([[(0, fy(H - 23), H - 21.5), (0, fy(H - 23) + 1.3, H - 21.6)], [(s_ * 7, fy(H - 24), H - 24.5), (s_ * 7, fy(H - 24) + 1.0, H - 24.6)]], float), True)
    for _ in range(90):                                                                   # what fell on the decks: plates, pipes, tangles of wire
        z = m.rng.uniform(H - 52, H - 8)
        x = m.rng.uniform(-.85, .85) * float(m.half(m.s_of(z), 1.))
        c = np.array([x, float(m.top(m.s_of(z))) + (2.8 - float(sagged(z)) if z > H - 39 else .22), z])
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
    m.shaft = (front - 32, 2.9, 3.7)
    m.house(brk + 9, front, 14.0, 19.7, 22.4, "rust", (2.1, 1.0, 1.0), "planks", .6, back=False)
    m.house(brk + 10.5, front - 2.5, 13.8, 22.4, 25.1, "rust", (2.3, 1.4, 1.5), "planks", 1.4, back=False)
    m.house(brk + 12, front - 7, 9.6, 25.1, 27.7, "rust", (2.4, .9, 1.1), "planks", .4, back=False)
    m.rail("rustpale", [(s_ * 13.6 if s_ else 0, 25.2 + .25, front - 4 + (1.4 if not s_ else 0)) for s_ in (-1, 0, 1)], gone=.45)
    for s_ in (-1, 1):
        m.rail("rustpale", [(s_ * 13.5, 25.25, z) for z in (front - 8, front - 28, front - 46)], gone=.35)
        m.house(front - 18, front - 9.5, 9.6, 25.1, 27.7, "rust") if s_ < 0 else None
    m.davits(front - 46, front - 6, 25.1, 13.3, 9.5)
    boat_ = 25.12 + float(m.top(m.s_of(front - 5))) - m.D
    m.telemotor((0, boat_, front - 5.2))
    u, v = np.meshgrid(np.linspace(-4.6, 4.6, 24), np.linspace(front - 7.0, front - 3.2, 12), indexing="ij")
    m.sheet_("planks", np.stack([u, boat_ + .012 + 0 * u, v], -1)[::-1], True)              # here the deck still bears, under silt
    u, v = np.meshgrid(np.linspace(-4.5, 4.5, 90), np.linspace(front - 6.9, front - 3.3, 40), indexing="ij")
    silt = np.stack([u, 0 * u, v], -1)
    silt[..., 1] = boat_ + .022 + .012 * wob(silt, 1.1, 5) + .006 * wob(silt, .3, 6)
    m.sheet_("mud", silt[::-1], worn=lambda P: np.clip(.28 + .45 * wob(P * [1, 0, 1], 1.3, 9) + .25 * wob(P * [1, 0, 1], .4, 10), 0, 1))
    m.loft("timber", [(x_, boat_ + .07, front - 5.95 + .03 * math.sin(x_)) for x_ in np.linspace(-4.2, 3.6, 30)], [.09] * 30, [.10] * 30, (0, 1, 0), 14, .01, 6)      # the sill of the wheelhouse, and two old cables
    for z_, x0 in ((-4.3, -5), (-4.6, .3)):
        c_ = np.array([(x_, boat_ + .035, front + z_ + .25 * math.sin(x_ * .7) + .12 * x_) for x_ in np.linspace(x0, x0 + 6, 60)])
        m.line("rope", c_, .025, 6)
        m.grow("crust", c_[m.rng.integers(0, 60, 260)] + m.rng.normal(0, .02, (260, 3)), m.rng.uniform(.012, .05, (260, 1)) * [1.2, .8, 1], None, "drip")
    for s_ in (-1, 1):                                                                    # the officers' quarters: bronze windows, runs of crust down the walls
        for z_, leaf in ((front - 9.2, 0), (front - 11.4, 1.75), (front - 14.8, 0), (front - 17.6, 1.2), (front - 22.5, 0), (front - 25.8, 1.9)):
            m.window((s_ * 9.63, boat_ + 1.32, z_), s_, leaf=leaf)
        z_ = np.linspace(front - 30, front - 7.1, 300)
        y_ = np.linspace(2.58, .05, 46)
        g = np.stack([np.full((300, 46), s_ * 9.62), boat_ + np.repeat(y_[None], 300, 0), np.repeat(z_[:, None], 46, 1)], -1)
        by = np.min([np.maximum(np.abs(z_[:, None] - q) / .42, np.abs(y_[None] - 1.45) / .72) for q in (front - 9.2, front - 11.4, front - 14.8, front - 17.6, front - 22.5, front - 25.8)], 0)
        m.runs(g, np.full((300, 1, 3), [s_, 0., 0.]), .02, sm(1.25, .95, by), .06)
    m.well((27.7, 25.1, 22.4, 19.7, 17.1), 14.6)
    for z, r in ((front - 21, 3.0), (front - 24 - 33, 3.0)):                               # where the funnels stood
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
    m.mast(H - 47, wy, 0, .42, fall=(5.2, 27.4, front - 12), m="iron")                    # the foremast lies back on the bridge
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
        q[:, 0] += .20 * wob(p, 14, 3) + .07 * wob(p, 4.2, 8) + up * (.75 * wob(p, 13, 41) + .30 * wob(p, 4.6, 44)) + np.tanh(x / 4) * up ** 2 * .5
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




def oval(w, l, n=20, p=2.6):
    """Outline of a tower: half width, half length, squarer with a larger power."""
    t = np.arange(n) / n * math.tau
    e = lambda q: np.sign(q) * np.abs(q) ** (2 / p)
    return np.stack([w * e(np.cos(t)), l * e(np.sin(t))], 1)


def put(m, tmp, at, yaw=0., roll=0., sink=1.2, pitch=0.):
    """A piece of a hull, rolled and pressed into the mud."""
    lay(tmp, roll, sink, pitch)
    with m.at(kit.move(at) @ kit.turn(yaw, "Y")):
        for k, (p, n) in tmp.parts.items():
            m.tris(k, m.flat(p), m.flat(n))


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


MODELS = {"titanic-bow": titanic_bow, "af447": airbus}       # the rest: tools/places/titanic_stern.py and tools/places/ships/build.py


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
