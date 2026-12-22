#!/usr/bin/env python3
"""The Lost City hydrothermal field: towers of lime on the Atlantis Massif, models for examples/places and the layer Wrecks of the common scene.

    pip install numpy scipy numba scikit-image fast-simplification
    python3 tools/places/lost_city.py [poseidon summit wall imax nature marker7 terrace]          # examples/places/models/lost-city-*.glb
    pip install bpy pillow; python3 tools/places/lost_city.py --pictures [names]                  # and their pictures for the cards

Measured (docs/places.md has the links): Poseidon is 60 m tall, about 100 m long and 50 m wide with four pinnacles at the summit, pinnacles on
its walls reach 12 m; the flange of IMAX stands on its north side with a chimney of 8 m, flanges reach out 1 to 1.5 m; the Beehive is a little
over a metre tall; the Nature Tower rises 20 to 30 m from bare serpentinite on the east side, two spires in a V at its top; Marker 7 is 20 m
tall, five trunks, the two tallest joined into white antlers. Fresh aragonite is snow white, old calcite grey and brown.
Drawn by eye after pictures of the 2005 expedition (NOAA, IFE, URI-IAO, UW): every single spire, lobe and slab, and where the towers stand to
each other. Nothing of the pictures is in the models.

A tower is a field of distances: a bundle of leaning cones melted together, ribs that run up the young ones, lobes that hang over each other
like shingles on the old ones, shelves with fingers on them. x: west, y: up, z: north, metres; the origin lies on the bed under Poseidon.
"""
import json
import math
import struct
import sys
import time
from pathlib import Path

import numba
import numpy as np
from scipy.ndimage import zoom
from scipy.spatial import cKDTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rusticles import KINDS, normals, thin  # noqa: E402

OUT = Path(__file__).resolve().parents[2] / "examples/places/models"
LIME, ROCK, GROWTH = 30, 31, 32                                           # finishes of Wrecks.h
SHAPES = [kind for kind, count, *_ in KINDS for _ in range(count)]
sm = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
mix = lambda a, b, t: a + (b - a) * t


@numba.njit(parallel=True, cache=True)
def _noise(q, seed):
    out = np.empty(len(q), np.float32)
    for n in numba.prange(len(q)):
        i, j, k = math.floor(q[n, 0]), math.floor(q[n, 1]), math.floor(q[n, 2])
        x, y, z = q[n, 0] - i, q[n, 1] - j, q[n, 2] - k
        x, y, z = x * x * (3 - 2 * x), y * y * (3 - 2 * y), z * z * (3 - 2 * z)
        s = 0.
        for c in range(8):
            a, b, d = c & 1, c >> 1 & 1, c >> 2
            h = (int(i) + a) * 73856093 + (int(j) + b) * 19349663 + (int(k) + d) * 83492791 + seed * 2654435
            h = ((h ^ (h >> 13)) * 1274126177) & 0x7fffffff
            s += (((h ^ (h >> 16)) & 0xffff) / 32767.5 - 1) * (x if a else 1 - x) * (y if b else 1 - y) * (z if d else 1 - z)
        out[n] = s
    return out


def noise(p, wave, seed):
    """Smooth value noise between -1 and 1."""
    return _noise(np.asarray(p, np.float64) / wave, int(seed))


@numba.njit(parallel=True, cache=True)
def _cones(p, first, order, mid, half, a, b, ra, rb, old, melt):
    """Distances to all cones, melted. Points come in blocks: a block asks only the cones that can matter in it."""
    d, age, wide = np.empty(len(p), np.float32), np.empty(len(p), np.float32), np.empty(len(p), np.float32)
    ab = b - a
    l2 = (ab * ab).sum(1)
    slope = np.sqrt(np.maximum(1 - (ra - rb) ** 2 / l2, .15))
    for g in numba.prange(len(first) - 1):
        e = np.empty(len(a))
        def_ = 1e30
        for s in range(len(a)):
            q = mid[g] - a[s]
            t = min(max((q * ab[s]).sum() / l2[s], 0), 1)
            r = ra[s] + (rb[s] - ra[s]) * t
            e[s] = math.sqrt(((q - t * ab[s]) ** 2).sum()) - r
            def_ = min(def_, max(e[s], e[s] * slope[s]))
        near = np.nonzero(e * slope < def_ + 2.2 * half + 5 * melt)[0]
        w0, r0 = np.empty(len(near)), np.empty(len(near))
        for i in range(first[g], first[g + 1]):
            n = order[i]
            low = 1e30
            for k in range(len(near)):
                s = near[k]
                x, y, z = p[n, 0] - a[s, 0], p[n, 1] - a[s, 1], p[n, 2] - a[s, 2]
                t = min(max((x * ab[s, 0] + y * ab[s, 1] + z * ab[s, 2]) / l2[s], 0), 1)
                r0[k] = ra[s] + (rb[s] - ra[s]) * t
                x, y, z = x - t * ab[s, 0], y - t * ab[s, 1], z - t * ab[s, 2]
                w0[k] = (math.sqrt(x * x + y * y + z * z) - r0[k]) * slope[s]
                low = min(low, w0[k])
            sw = sm_ = so = sr = 0.
            for k in range(len(near)):
                m = min(melt, .02 + r0[k] * .28)                     # thin needles keep their edges
                x = (w0[k] - low) / m
                if x < 30:
                    w = math.exp(-x)
                    sw, sm_, so, sr = sw + w, sm_ + w * m, so + w * old[near[k]], sr + w * r0[k]
            d[n], age[n], wide[n] = low - math.log(sw) * sm_ / sw, so / sw, sr / sw
    return d, age, wide


class Field:
    """Cones, shelves and rock melted into one surface."""

    def __init__(self, seed):
        self.r = np.random.default_rng(seed)
        self.seed = seed
        self.a, self.b, self.ra, self.rb, self.old = [], [], [], [], []
        self.shelves = []
        self.rough = 1.                                                # how much of the ribs and drops is laid over the plain shape

    def limb(self, points, radii, old):
        p, r = np.asarray(points, float), np.asarray(radii, float)
        old = np.broadcast_to(old, len(p))
        self.a.extend(p[:-1]), self.b.extend(p[1:]), self.ra.extend(r[:-1]), self.rb.extend(r[1:])
        self.old.extend((old[1:] + old[:-1]) / 2)

    def spire(self, foot, tall, wide, lean=(0, 0), old=(1., .0), needles=9, depth=2, blunt=.10):
        """A tower that ends in a flame of needles. old: age at the foot and at the tip."""
        r, n = self.r, max(5, int(tall / max(wide, .1) * 1.2) + 4)
        k = np.linspace(0, 1, n)
        way = np.cumsum(r.normal(0, .035, (n, 2)), 0) * tall / n * 2
        way -= way[0]
        line = np.stack([foot[0] + lean[0] * k ** 1.2 + way[:, 0], foot[1] + tall * k, foot[2] + lean[1] * k ** 1.2 + way[:, 1]], 1)
        rad = wide * ((1 - k) ** .80 * (1 - blunt) + blunt * .5) * r.uniform(.88, 1.14, n)
        rad[-1] = wide * .035
        self.limb(line, rad, mix(old[0], old[1], k ** .8))
        if depth <= 0:
            return line
        for _ in range(needles):
            t = r.uniform(.12, .93) ** .8
            c = np.array([np.interp(t, k, line[:, i]) for i in range(3)])
            R, a = np.interp(t, k, rad), r.uniform(0, math.tau)
            size = tall * r.uniform(.10, .30) * (1.15 - .55 * t)
            w = min(size * r.uniform(.10, .19), R * .75)
            at = c + np.array([math.cos(a), 0, math.sin(a)]) * R * r.uniform(.55, .95) - [0, size * .25, 0]
            self.spire(at, size, w, (lean[0] / tall * size + math.cos(a) * size * .10, lean[1] / tall * size + math.sin(a) * size * .10),
                       (mix(old[0], old[1], t), max(old[1] - .1, 0) if t > .4 else mix(old[0], old[1], t) * .8), max(1, needles // 3), depth - 1)
        return line

    def shelf(self, at, wide, out=(1, 0), thick=.12, old=.25):
        """A flange: a ledge of lime that grew outwards where warm water ran along its underside."""
        o = np.array([out[0], 0, out[1]], float)
        self.shelves.append((np.asarray(at, float), float(wide), o / np.linalg.norm(o), thick, old, self.r.uniform(0, 6.28)))

    # ------------------------------------------------------------- distances ---
    def base(self, p, melt):
        """Distance to the smooth shape, age of what is nearest, width of it."""
        a, b, ra, rb, old = (np.array(v) for v in (self.a, self.b, self.ra, self.rb, self.old))
        cell = np.floor(p / 1.5).astype(np.int64)
        key = (cell - cell.min(0)) @ np.array([1, 100000, 10000000000])
        order = np.argsort(key, kind="stable")
        first = np.concatenate([[0], np.nonzero(np.diff(key[order]))[0] + 1, [len(p)]])
        d, age, wide = _cones(np.asarray(p, float), first, order, (cell[order[first[:-1]]] + .5) * 1.5, 1.3, a, b, ra, rb, old, float(melt))
        for at, w, o, thick, old_, turn in self.shelves:
            q = p - at
            far = q @ o
            side = q @ np.array([o[2], 0, -o[0]])
            near = (np.abs(q[:, 1]) < w) & (np.hypot(far, side) < w * 2.2)
            if not near.any():
                continue
            q, far, side, x = q[near], far[near], side[near], p[near]
            ang = np.arctan2(side, far)
            reach = np.hypot(far, side * .72)
            rim = w * (1 + .16 * np.sin(3 * ang + turn) + .10 * np.sin(7 * ang + turn * 2)) + .16 * w * noise(x, .33 * w, self.seed + 5) + .07 * w * noise(x, .11 * w, self.seed + 6)
            y = q[:, 1] - .05 * w * noise(x * [1, .2, 1], .5 * w, self.seed + 7) + .05 * w * (reach / w) ** 2                      # it droops a little to its edge
            under = thick * w * (1.9 - 1.5 * np.clip(reach / rim, 0, 1)) * (1 + .5 * noise(x, .16 * w, self.seed + 8))
            e = np.maximum(np.maximum(y - thick * w * .30, -y - under), (reach - rim) * .7)
            m, D = .05 * w, d[near]
            t = np.clip(.5 + .5 * (D - e) / m, 0, 1)
            d[near] = D + (e - D) * t - m * t * (1 - t)
            age[near], wide[near] = age[near] + (old_ - age[near]) * t, wide[near] + (w * .5 - wide[near]) * t
        return d, age, wide

    def lobes(self, p, size, seed):
        """Drops that hang over each other: fullest low down, cut away sharply under it. 0..1."""
        q = p / size * [1, .72, 1]
        low, high = np.floor(q.min(0)) - 2, np.ceil(q.max(0)) + 2
        # A point in every cell that anybody asks about, thrown by the number of the cell.
        cell = np.unique(np.floor(q).astype(np.int64), axis=0)
        cell = np.unique((cell[:, None] + np.stack(np.meshgrid(*[[-1, 0, 1]] * 3, indexing="ij"), -1).reshape(1, -1, 3)).reshape(-1, 3), axis=0)
        h = (cell @ np.array([73856093, 19349663, 83492791]) + seed * 7919) & 0x7fffffff
        jit = np.stack([((h * m) >> 7 & 0xffff) / 65535 for m in (15485863, 32452843, 49979687)], 1)
        tree = cKDTree(cell + jit)
        dist, i = tree.query(q, 2, workers=-1)
        rel = (q[:, 1] - tree.data[i[:, 0], 1])
        body = np.clip(1.05 - dist[:, 0] * 1.0, 0, 1)
        edge = sm(0, .22, dist[:, 1] - dist[:, 0])
        return (body * (1 - .55 * np.clip(rel + .15, -.6, .8)) * (.35 + .65 * edge)).astype(np.float32)

    def full(self, p, melt):
        d, age, wide = self.base(p, melt)
        plain = d
        s, seed = np.clip(wide, .06, 6.), self.seed
        young = 1 - age
        # The large ones are pushed in and out in waves of their own width.
        d = d - s * (.20 * noise(p * [1, .45, 1], 2.4, seed + 11) * sm(.8, 3, s) + .10 * noise(p * [1, .6, 1], 6., seed + 12) * sm(2, 5, s))
        warp = noise(p, 1.7, seed + 14)[:, None] * [.5, .9, .5]
        rib = 0
        for w, k in ((1.5, .30), (.55, .17), (.21, .075), (.10, .035)):
            rib = rib + k * (1 - 2.4 * np.abs(noise((p + warp * w * .6) * [1, .15, 1], w, seed + 13 + int(w * 100)))) * np.minimum(1, s / w * .9)
        d = d - rib * (.35 + .75 * young)
        # Shingles: every layer swells downwards and is cut away under its lower edge; no layer goes all the way round.
        much = .35 + .65 * sm(.05, .5, age + .45 * noise(p, 2.3, seed + 21))
        for w, k in ((1.7, .42), (.62, .22), (.27, .10)):
            y = p[:, 1] / w + 1.1 * noise(p * [1, .3, 1], w * 1.5, seed + 23) + .5 * noise(p * [1, .5, 1], w * .6, seed + 24)
            t = y - np.floor(y)
            d = d - k * np.minimum(1, (s / w) ** 1.2) * much * ((1 - t) * sm(0, .16, t) - .40) * (.55 + .75 * noise(p, w * 1.3, seed + 25))
        for w, k in ((1.6, .75), (.68, .42), (.30, .17), (.14, .07)):
            d = d - k * np.minimum(1, (s / w) ** 1.2) * np.maximum(much, .85 if w < .5 else 0) * (self.lobes(p + warp * w * .5, w, seed + int(w * 100)) - .42)
        d = d + .10 * np.minimum(1, s / .3) * np.clip(noise(p, .22, seed + 31) - .30, 0, 1) * 2
        return plain + (d - plain) * self.rough, age


def surface(field, low, high, step, melt, band=None, extra=None):
    """The mesh of a field inside a box: worked out coarsely, then finely only near the surface."""
    from skimage.measure import marching_cubes
    low, high = np.asarray(low, float), np.asarray(high, float)
    C, F = 4, step
    n = np.ceil((high - low) / (C * F)).astype(int) + 1
    axis = [low[i] + np.arange(n[i]) * C * F for i in range(3)]
    g = np.stack(np.meshgrid(*axis, indexing="ij"), -1).reshape(-1, 3)
    coarse, _, wide = field.base(g, melt)
    if extra is not None:
        coarse = np.minimum(coarse, extra(g)[0])
    coarse = coarse.reshape(n).astype(np.float32)
    fine = (n - 1) * C + 1
    full = zoom(coarse, fine / n, order=1, grid_mode=False, mode="nearest").astype(np.float32)
    band = band or max(1.6 * float(np.percentile(np.abs(coarse), 0)) + 6 * F, 1.3)
    i = np.nonzero(np.abs(full.reshape(-1)) < band)[0]
    ix = np.stack(np.unravel_index(i, fine), 1)
    p = low + ix * F
    d, _ = field.full(p, melt)
    if extra is not None:
        d = np.minimum(d, extra(p)[0])
    full.reshape(-1)[i] = d
    v, t, _, _ = marching_cubes(full, 0.)
    return low + v * F, t[:, ::-1].copy()


def whole(v, t, least):
    """Without loose crumbs."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    e = np.concatenate([t[:, :2], t[:, 1:]])
    _, mark = connected_components(coo_matrix((np.ones(len(e), np.int8), (e[:, 0], e[:, 1])), (len(v), len(v))), directed=False)
    keep = np.bincount(mark[t[:, 0]], minlength=mark.max() + 1)[mark[t[:, 0]]] >= least
    used, back = np.unique(t[keep], return_inverse=True)
    return v[used], back.reshape(-1, 3)


class Model:
    def __init__(self, seed):
        self.parts, self.grown, self.r = [], [], np.random.default_rng(seed)

    def add(self, v, t, finish, old):
        n = normals(v, t)
        if ((v[t[:, 0]] - v.mean(0)) * np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]])).sum() < 0 and finish == LIME:
            t, n = t[:, ::-1], -n
        self.parts.append((v, n, np.clip(old, 0, 1), t, finish))
        return n

    def tower(self, field, low, high, step, melt, count, seed, dirt=.5, growth=1., tidy=4000, without=None):
        t0 = time.time()
        v, t = whole(*surface(field, low, high, step, melt), tidy)
        if without:                                                    # a finer piece stands there, with a little overlap
            c = v[t].mean(1)
            t = t[((c < without[0]) | (c > without[1])).any(1)]
            used, t = np.unique(t, return_inverse=True)
            v, t = v[used], t.reshape(-1, 3)
        v, t = thin(v, t, count)
        v = np.float64(v)
        n = normals(v, t)
        _, age, wide = field.base(v, melt)
        # What looks down keeps its stains, what stands out was made last; whole faces are older than their neighbours.
        old = age + .30 * noise(v, 3.7, seed + 1) + .22 * noise(v * [1, .5, 1], 1.1, seed + 2) + .12 * noise(v, .4, seed + 3) - .22 * np.clip(n[:, 1], 0, 1) + .20 * np.clip(-n[:, 1], 0, 1)
        self.add(v, t, LIME, old)
        self.cover(v, n, t, np.clip(old, 0, 1), growth)
        print(f"   {len(t)} triangles, {time.time() - t0:.0f} s", flush=True)

    def cover(self, v, n, t, old, much):
        """Small things on the surface: lobes on walls, needles on whatever looks up."""
        r = self.r
        a, b, c = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]
        area = np.linalg.norm(np.cross(b - a, c - a), axis=1) / 2
        def throw(count, weight):
            w = area * weight
            if w.sum() <= 0 or count < 1:
                return np.zeros((0, 3)), np.zeros((0, 3)), np.zeros(0)
            i = r.choice(len(t), int(count), p=w / w.sum())
            u, k = np.sqrt(r.random((2, int(count))))[0], r.random(int(count))
            q = np.stack([1 - u, u * (1 - k), u * k], 1)
            pick = lambda x: (x[t[i]] * (q[..., None] if x.ndim > 1 else q)).sum(1)
            m = pick(n)
            return pick(v), m / np.maximum(np.linalg.norm(m, axis=1, keepdims=True), 1e-9), pick(old)
        up, age = n[t].mean(1)[:, 1], old[t].mean(1)
        side = sm(.75, .35, np.abs(up))
        total = area.sum()
        p, m, o = throw(min(total * 3.2, 9000) * much, side * (.25 + age))
        self.grow("knob", p, r.uniform(.08, .30, (len(p), 1)) * [1, 1.1, 1.], m, o)
        p, m, o = throw(min(total * 1.6, 4200) * much, sm(.15, .7, up) * (1.15 - age))
        s = .10 + .55 * r.random((len(p), 1)) ** 3
        self.grow("spike", p - [0, .04, 0], s * r.uniform(.7, 1.3, (len(p), 1)) * [1, 1, 1] * np.stack([r.uniform(.6, 1.1, len(p)), np.ones(len(p)), r.uniform(.6, 1.1, len(p))], 1), None, o * .6)
        p, m, o = throw(min(total * 6., 5200) * much, side * sm(.55, .15, age))         # young walls bristle with fingers that point up
        self.grow("spike", p - m * .02 - [0, .05, 0], (.07 + .34 * r.random((len(p), 1)) ** 2.2) * [1.1, 1, 1.1], m, o * .8)
        p, m, o = throw(min(total * .5, 1500) * much, sm(-.1, .4, up) * sm(.95, .6, up) * (1.1 - age))
        self.grow("crest", p - [0, .05, 0], r.uniform(.18, .55, (len(p), 1)) * [1, 1, 1], m, o * .7)

    def grow(self, kind, at, size, out=None, old=0., finish=GROWTH, axes=None):
        r, at = self.r, np.asarray(at, float).reshape(-1, 3)
        n = len(at)
        if not n:
            return
        size = np.broadcast_to(np.asarray(size, float), (n, 3))
        if axes is None:
            if out is None:
                a = r.uniform(0, math.tau, n)
                out = np.stack([np.sin(a), 0 * a, np.cos(a)], 1)
            z = np.asarray(out, float) * [1, 0, 1]
            z = z / np.maximum(np.linalg.norm(z, axis=1, keepdims=True), 1e-9)
            y = np.array([0, 1., 0]) + r.normal(0, .09, (n, 3)) * [1, 0, 1]
            y /= np.linalg.norm(y, axis=1, keepdims=True)
            x = np.cross(y, z)
            x /= np.maximum(np.linalg.norm(x, axis=1, keepdims=True), 1e-9)
            axes = np.stack([x * r.choice([-1., 1.], n)[:, None], y, np.cross(x, y)], 1)
        kinds = [i for i, k in enumerate(SHAPES) if k == kind]
        self.grown.append((r.choice(kinds, n), at, axes * size[:, :, None], np.broadcast_to(old, n), finish))

    def rubble(self, places, size, old):
        """Broken pieces lying every way, half sunk."""
        r, p = self.r, np.asarray(places, float)
        n = len(p)
        a, tip = r.uniform(0, math.tau, n), r.normal(0, .22, n)
        x = np.stack([np.cos(a) * np.cos(tip), np.sin(tip), np.sin(a) * np.cos(tip)], 1)
        y = np.array([0, 1., 0]) + r.normal(0, .45, (n, 3))
        z = np.cross(x, y)
        z /= np.linalg.norm(z, axis=1, keepdims=True)
        s = r.uniform(size[0] ** .5, size[1] ** .5, n) ** 2
        self.grow("slab", p, np.stack([s, s * r.uniform(.7, 1.3, n), s * r.uniform(.7, 1.3, n)], 1), old=np.clip(old + r.normal(0, .2, n), 0, 1), axes=np.stack([x, np.cross(z, x), z], 1))

    def write(self, name):
        """glTF: places in 16 bits, normals in 8, the fourth byte of a normal is the age of the lime; GROW: things of rusticles.bin, 36 bytes each."""
        blob, views, access, meshes, nodes, mats = bytearray(), [], [], [], [], []
        def view(data, step=0):
            while len(blob) % 4:
                blob.append(0)
            views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data), **({"byteStride": step} if step else {})))
            blob.extend(data)
            return len(views) - 1
        total = 0
        for v, n, old, t, finish in self.parts:
            mats.append(dict(name={LIME: "lime", ROCK: "rock"}[finish], pbrMetallicRoughness=dict(baseColorFactor=[.6, .57, .5, 1] if finish == LIME else [.07, .07, .06, 1], metallicFactor=0), extras=dict(finish=finish, tint=[.5, .5, .5])))
            # Near ones together and at most 65535 corners, so that an index takes two bytes.
            order = np.argsort((np.floor(v[t].mean(1) / 6) @ np.array([1, 1000, 1000000])), kind="stable")
            t, at, prims = t[order], 0, []
            low, high = v.min(0), v.max(0)
            mid, s = (low + high) / 2, float((high - low).max() / 2 / 32767)
            while at < len(t):
                many = min(len(t) - at, 110000)
                while True:
                    used, ix = np.unique(t[at:at + many], return_inverse=True)
                    if len(used) <= 65535:
                        break
                    many = int(many * .9)
                P = np.zeros((len(used), 4), "<i2")
                P[:, :3] = np.round((v[used] - mid) / s)
                N = np.zeros((len(used), 4), "i1")
                N[:, :3] = np.round(n[used] * 127)
                N[:, 3] = np.round(old[used] * 127)
                k = len(access)
                access.append(dict(bufferView=view(P.tobytes(), 8), componentType=5122, count=len(used), type="VEC3", min=P[:, :3].min(0).tolist(), max=P[:, :3].max(0).tolist()))
                access.append(dict(bufferView=view(N.tobytes(), 4), componentType=5120, normalized=True, count=len(used), type="VEC3"))
                access.append(dict(bufferView=view(ix.astype("<u2").tobytes()), componentType=5123, count=ix.size, type="SCALAR"))
                prims.append(dict(attributes=dict(POSITION=k, NORMAL=k + 1), indices=k + 2, material=len(mats) - 1))
                at += many
            total += len(t)
            meshes.append(dict(primitives=prims))
            nodes.append(dict(mesh=len(meshes) - 1, scale=[s] * 3, translation=mid.tolist()))
        while len(blob) % 4:
            blob.append(0)
        text = json.dumps(dict(asset=dict(version="2.0", generator="tools/places/lost_city.py"), extensionsUsed=["KHR_mesh_quantization"], extensionsRequired=["KHR_mesh_quantization"], scene=0, scenes=[dict(nodes=list(range(len(nodes))))],
                               nodes=nodes, meshes=meshes, materials=mats, accessors=access, bufferViews=views, buffers=[dict(byteLength=len(blob))]), separators=(",", ":")).encode()
        text += b" " * (-len(text) % 4)
        out = struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(blob), b"BIN\0") + bytes(blob)
        many = sum(len(g[1]) for g in self.grown)
        if many:
            g = np.zeros(many, np.dtype([("at", "<f4", 3), ("axes", "<i2", (3, 3)), ("shape", "u1"), ("finish", "u1"), ("tint", "u1", 3), ("none", "u1")]))
            g["at"], g["shape"] = np.concatenate([x[1] for x in self.grown]), np.concatenate([x[0] for x in self.grown])
            g["axes"] = np.clip(np.round(np.concatenate([x[2] for x in self.grown]) * 8192), -32767, 32767)
            g["finish"] = np.concatenate([np.full(len(x[1]), x[4]) for x in self.grown])
            g["tint"] = np.concatenate([np.round(np.clip(x[3], 0, 1) * 255) for x in self.grown])[:, None]
            more = g.tobytes()
            out += struct.pack("<I4s", len(more), b"GROW") + more
        path = OUT / f"lost-city-{name}.glb"
        path.write_bytes(struct.pack("<4sII", b"glTF", 2, len(out) + 12) + out)
        print(f"{name:10s}{total:8d} triangles{many:7d} grown{path.stat().st_size // 1000:6d} KB", flush=True)


# ----------------------------------------------------------------- the field ---
def ground(p):
    """Height of the terrace over the bed of the scene and of the cliff on its east side, by x and z."""
    x, z = p[:, 0], p[:, 1]
    q = np.stack([x, 0 * x, z], 1)
    far = np.hypot(x / 82, z / 58) + .13 * noise(q, 24, 3) + .06 * noise(q, 9, 4)
    h = 4.2 * sm(1.02, .45, far) + .9 * noise(q, 13, 5) * sm(1., .7, far) + .35 * noise(q, 4.5, 6) * sm(1., .8, far)
    return h - 2.2 * sm(.88, 1.10, far)


CLIFF = -66.                                                           # x of the face of the eastern cliff


def cliff(p):
    """Distance to the wall of serpentinite: it stepped down along faults, faces and ledges, split by cracks."""
    x, y, z = p.T
    q = np.stack([0 * x, y * .8, z], 1)
    face = CLIFF - 6 * np.cos(z / 26) + 3.2 * noise(q, 14, 41) + 1.5 * noise(q, 5.2, 42)
    step = y / 5.5 + .5 * noise(np.stack([0 * x, 0 * y, z], 1), 11, 43)
    face = face - 1.7 * (np.floor(step) + sm(.0, .30, step % 1)) + .4
    crack = 1 - np.abs(noise(np.stack([x * .3, y * .35 + z * .3, z], 1), 2.6, 44)) * 2
    block = noise(p, 1.5, 45) * .30 + noise(p, .6, 46) * .13
    d = x - face - block + .55 * np.clip(crack - .55, 0, 1)
    top = 27 + 3 * noise(np.stack([x, 0 * x, z], 1), 12, 47)
    return np.maximum(np.maximum(d * .8, y - top + .8 * block), np.abs(z - 4) - 46 - 3 * noise(p, 9, 48))


def massif():
    f = Field(7)
    r = f.r
    # The massif: trunks along a ridge that runs east and west, four pinnacles on the summit.
    for x, z, tall, wide in ((-30, -2, 27, 9), (-21, 5, 36, 9), (-12, -4, 44, 10), (-3, 3, 47, 11), (6, -3, 45, 10.5), (15, 4, 39, 10), (25, -3, 31, 9.5), (35, 2, 21, 8), (-39, 3, 17, 7), (43, -2, 12, 6)):
        f.spire((x, -2, z), tall + 2, wide, (r.normal(0, 1.5), r.normal(0, 1.5)), (1., .55), 14, 2, .34)
    for x, z, y, tall, wide in ((-11.5, -3, 36, 19, 2.6), (-3.5, 2.4, 36, 24, 3.1), (4.2, -2.2, 35, 21.5, 2.8), (10.5, 2.2, 32, 18, 2.4)):
        f.spire((x, y, z), tall, wide, (r.normal(0, 1.1), r.normal(0, .9)), (.75, .02), 20, 2, .08)
    for _ in range(34):                                                # pinnacles that grow straight out of the walls, up to twelve metres
        x, side = r.uniform(-40, 42), r.choice([-1, 1])
        y = r.uniform(3, 30) * (1 - abs(x) / 62)
        tall = r.uniform(4, 12)
        f.spire((x, y, side * r.uniform(8.5, 11.5) * (1 - y / 75)), tall, tall * r.uniform(.10, .16), (r.normal(0, .6), side * tall * .05), (.9, r.uniform(.05, .6)), 9, 1)
    for _ in range(26):                                                # flanges
        x, side = r.uniform(-32, 34), r.choice([-1, 1])
        y = r.uniform(8, 40) * (1 - abs(x) / 90)
        f.shelf((x, y, side * r.uniform(7.5, 9.5) * (1 - y / 80)), r.uniform(1.6, 3.4), (r.normal(0, .4), side), .13, r.uniform(.15, .6))
    return f


WALL = np.array([(-25.5, 17., 1.), (-10., 33.5, 13.)])                  # the piece of the north wall one swims up to


def poseidon():
    m = Model(71)
    m.tower(massif(), (-56, -3, -21), (56, 37, 21), .20, 1.7, 220000, 700, growth=1., without=(WALL[0] + .35, WALL[1] - .35))
    m.write("poseidon")


def summit():
    """The four pinnacles, finer than the rest: this is where one swims up to."""
    m = Model(73)
    m.tower(massif(), (-27, 35.6, -14), (23, 62, 14), .105, 1.7, 240000, 700, growth=1.6, tidy=3000)
    m.write("summit")


def wall():
    m = Model(79)
    m.tower(massif(), *WALL, .080, 1.7, 230000, 700, growth=1.2, tidy=3000)
    m.write("wall")


def imax():
    """The flanges of IMAX on the north wall of Poseidon, the chimney on them, and the Beehive beside it."""
    f = Field(19)
    r, base = f.r, np.array([2., 17., 13.6])
    f.spire(base + [0, -5.5, -1.2], 6.6, 2.3, (0, .5), (.95, .55), 7, 1, .6)                                  # the wall behind and under them
    for y, w, o, a in ((0, 2.5, (0.1, 1), .10), (-.75, 2.0, (.5, 1), .30), (-1.55, 2.2, (-.45, 1), .35), (-2.6, 1.6, (.2, 1), .5), (.9, 1.2, (-.9, .6), .2)):
        f.shelf(base + [0, y, 0], w, o, .10, a)
    f.spire(base + [.1, -.3, .25], 8.2, .80, (.35, .25), (.45, .0), 26, 2, .10)
    for _ in range(11):
        a, d = r.uniform(-.2, 3.3), r.uniform(.8, 2.1)
        f.spire(base + [math.cos(a) * d, -.1, math.sin(a) * d], r.uniform(.5, 2.4), r.uniform(.07, .19), (r.normal(0, .1), r.normal(0, .1)), (.25, 0.), 6, 1)
    hive = base + [5.2, -2.2, .5]
    f.spire(hive + [0, -3.4, -.9], 3.6, 1.25, (0, .5), (.95, .7), 6, 1, .7)
    # The Beehive on it: a swelling cone of thin ledges, a little over a metre. It needs a finer net than the rest.
    h = Field(23)
    h.rough = .30
    rows, at = 13, lambda t: hive + [.05 * math.sin(t * 5), -.12 + 1.22 * t, .12 + .03 * math.cos(t * 7)]
    girth = lambda t: .47 * (1 - t) ** .62 * (1 - .22 * (1 - t) ** 6) + .035
    h.limb([at(k / 9) for k in range(10)], [.66 * girth(k / 9) for k in range(10)], np.linspace(.45, .10, 10))
    for k in range(rows):
        t, a = (k + .3) / rows, h.r.uniform(0, math.tau)
        h.shelf(at(t) + [math.cos(a) * .02, 0, math.sin(a) * .02], girth(t) * h.r.uniform(.90, 1.10), (math.cos(a), math.sin(a)), .10, h.r.uniform(.0, .35) + .2 * (1 - t))
    for dx, dz, tall in ((0, 0, .42), (.05, .03, .24), (-.05, .02, .19)):
        h.spire(at(.96) + [dx, -.06, dz], tall, .040, (dx, dz), (0, 0), 2, 1)
    m = Model(191)
    m.tower(f, base + [-4.2, -6.4, -4.2], base + [8.2, 9., 4.4], .062, .12, 195000, 1900, growth=.45, tidy=1500)
    m.tower(h, hive + [-.75, -.55, -.65], hive + [.75, 1.75, .85], .019, .02, 60000, 1950, growth=0., tidy=400)
    m.write("imax")


def nature():
    f = Field(29)
    r, c = f.r, np.array([-52., 3., 16.])
    for dx, dz, tall, wide, lx, lz, tip in ((0, 0, 25, 2.7, -2.4, .6, .03), (1.4, -1.0, 27, 2.6, 2.6, -.5, .0), (-1.9, 1.3, 15, 2.0, -1.2, .8, .25), (2.6, 1.6, 18, 1.8, .6, .9, .10), (.4, -2.6, 13, 1.9, .2, -1.2, .35), (3.8, -1.5, 9, 1.4, 1., -.6, .5)):
        f.spire(c + [dx, -2.5, dz], tall, wide, (lx, lz), (1., tip), 24, 2, .12)
    for _ in range(12):
        a, y = r.uniform(0, math.tau), r.uniform(3, 11)                # below the fork, or a ledge would tie the two spires together
        f.shelf(c + [math.cos(a) * 2.1 * (1 - y / 30), y, math.sin(a) * 2.1 * (1 - y / 30)], r.uniform(.6, 1.4), (math.cos(a), math.sin(a)), .12, r.uniform(.05, .4))
    m = Model(291)
    m.tower(f, c + [-8, -4, -7], c + [10, 26, 7], .092, .25, 240000, 2900, growth=.8)
    m.write("nature")


def marker7():
    f = Field(37)
    c = np.array([-54., 2.5, -14.])
    for dx, dz, tall, wide, lx, lz, tip in ((-.75, 0, 20.5, 1.55, -2.0, .2, 0), (.75, .2, 19.0, 1.45, 1.5, .1, 0), (3.6, .9, 9.5, 1.25, 1.0, .4, .35), (-3.4, -.6, 11, 1.35, -.8, -.3, .3), (-5.2, 1.3, 7, 1.1, -.5, .4, .55)):
        f.spire(c + [dx, -2, dz], tall, wide, (lx, lz), (1., tip), 13, 2, .30)
    m = Model(371)
    m.tower(f, c + [-8.5, -3.4, -5], c + [7.5, 20.5, 5], .085, .20, 210000, 3700, growth=.8)
    m.write("marker7")


def terrace():
    """What the towers stand on: serpentinite under rubble of lime, and the cliff behind the eastern ones."""
    from skimage.measure import marching_cubes
    m, r = Model(5), np.random.default_rng(5)
    step = .42
    x, y, z = np.arange(-86, -52, step), np.arange(-2, 34, step), np.arange(-50, 58, step)
    g = np.stack(np.meshgrid(x, y, z, indexing="ij"), -1).reshape(-1, 3)
    d = np.concatenate([cliff(g[i:i + 1000000]) for i in range(0, len(g), 1000000)]).reshape(len(x), len(y), len(z))
    d[0], d[:, 0] = 1, 1                                                # closed at the back and below, where nobody looks
    d[:, :, 0] = d[:, :, -1] = 1
    v, t, _, _ = marching_cubes(np.float32(d), 0.)
    v, t = whole(v * step + [x[0], y[0], z[0]], t[:, ::-1].copy(), 3000)
    c = v[t].mean(1)
    t = t[(c[:, 0] > -84.8) & (c[:, 1] > -1.2)]
    v, t = thin(v, t, 120000)
    v = np.float64(v)
    n = normals(v, t)
    if n[:, 0].mean() < 0:
        t, n = t[:, ::-1], -n
    lime = np.clip(.15 + .6 * noise(v, 7, 51) + .3 * noise(v, 2, 52), 0, 1)       # here `old` says how much lime has run over the rock
    m.add(v, t, ROCK, lime)
    wall = (n[t].mean(1)[:, 0] > .3) & (v[t].mean(1)[:, 1] > 3)
    # Pods and bowls of lime that weep from the cracks of the cliff.
    i = r.choice(np.nonzero(wall)[0], 900)
    k = np.nonzero(noise(v[t[i]].mean(1), 6, 53) > .1)[0]
    m.grow("knob", v[t[i[k]]].mean(1), r.uniform(.2, 1.3, (len(k), 1)) ** 1.3 * [1, 1.3, .6], n[t[i[k]]].mean(1), r.uniform(0, .5, len(k)))

    s = .75
    u, w = np.meshgrid(np.arange(-92, 92, s), np.arange(-66, 66, s), indexing="ij")
    p = np.stack([u, w], -1).reshape(-1, 2)
    h = ground(p)
    q = np.stack([p[:, 0], 0 * h, p[:, 1]], 1)
    h = h + .26 * noise(q, 1.9, 54) * sm(-.5, 1, h)
    v = np.stack([p[:, 0], h, p[:, 1]], 1)
    a, b = u.shape
    i = np.arange(a * b).reshape(a, b)
    A, B, C, D = (k.reshape(-1) for k in (i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:]))
    t = np.concatenate([np.stack([A, C, B], 1), np.stack([A, D, C], 1)])
    t = t[v[t][:, :, 1].max(1) > -1.]
    used, t = np.unique(t, return_inverse=True)
    v, t = v[used], t.reshape(-1, 3)
    n = normals(v, t)
    if n[:, 1].mean() < 0:
        t, n = t[:, ::-1], -n
    feet = np.array([[-52, 16, 9], [-54, -14, 9], [0, 0, 44]], float)
    near = np.max([sm(1.35, .75, np.hypot((v[:, 0] - x0) / R, (v[:, 2] - z0) / (R * (.52 if R > 20 else 1)))) for x0, z0, R in feet], 0)
    m.add(v, t, ROCK, np.clip(near * .9 + .25 * noise(v, 5, 55), 0, 1))

    # Broken lime round the feet: thick against the towers, thinner away from them.
    def lay(count, size, cx, cz, rx, rz, old):
        a, d = r.uniform(0, math.tau, count), 1 + np.abs(r.normal(0, .30, count))
        x, z = cx + np.cos(a) * rx * d, cz + np.sin(a) * rz * d
        P = np.stack([x, z], 1)
        m.rubble(np.stack([x, ground(P) + .02 + .10 * r.random(count), z], 1), size, old)
    lay(8200, (.15, 1.8), 0, 0, 45, 15.2, .75)
    lay(330, (1.5, 3.6), 0, 0, 45, 16, .8)
    lay(1500, (.12, 1.4), -52, 16, 4.0, 4.0, .55)
    lay(1500, (.12, 1.3), -54, -14, 5.5, 3., .55)
    # Blocks of the cliff at its foot, and small sea fans on bare rock away from the warm water.
    z = r.uniform(-40, 46, 420)
    x = CLIFF - 6 * np.cos(z / 26) + np.abs(r.normal(0, 5, 420)) + 1
    m.grow("lump", np.stack([x, ground(np.stack([x, z], 1)) + .05, z], 1), r.uniform(.2, 1.5, (420, 1)) ** 1.5 * [1, 1.6, 1], None, .1, ROCK)

    a, d = r.uniform(0, math.tau, 70), r.uniform(1.25, 1.6, 70)
    x, z = np.cos(a) * 45 * d, np.sin(a) * 26 * d
    m.grow("fan", np.stack([x, ground(np.stack([x, z], 1)) - .03, z], 1), r.uniform(.18, .55, (70, 1)) * [1, 1, 1], None, .55, 22)
    m.write("terrace")


# ------------------------------------------------------------ the pictures ---
VIEWS = dict(poseidon=((30, 40, 108), (0, 31, 0)), summit=((9, 55, 34), (0, 49, 0)), wall=((-12, 27, 27), (-18, 25, 5)), imax=((6.5, 21.5, 34), (3.4, 18, 13.5)),
             nature=((-24, 24, 44), (-51, 16, 16)), marker7=((-28, 18, -40), (-54.5, 12, -14)), terrace=((-20, 30, 70), (-66, 9, 0)))


def picture(name, side=640):
    """The card's picture: the model on a clear ground in Cycles, coloured by the age of its lime."""
    import tempfile
    import bpy
    from mathutils import Vector
    from PIL import Image
    points, ages, faces, count = [], [], [], 0
    for piece in ("poseidon", "summit", "wall") if name == "poseidon" else (name,):
        data = (OUT / f"lost-city-{piece}.glb").read_bytes()
        size = struct.unpack_from("<I", data, 12)[0]
        doc, start = json.loads(data[20:20 + size]), 28 + size

        def read(k, wide):
            a = doc["accessors"][k]
            kind = np.dtype({5122: "<i2", 5120: "i1", 5123: "<u2"}[a["componentType"]])
            return np.frombuffer(data, kind, a["count"] * wide, start + doc["bufferViews"][a["bufferView"]]["byteOffset"]).reshape(-1, wide)
        for node in doc["nodes"]:
            for p in doc["meshes"][node["mesh"]]["primitives"]:
                v = read(p["attributes"]["POSITION"], 4)[:, :3] * node["scale"][0] + node["translation"]
                rock = doc["materials"][p["material"]]["extras"]["finish"] == ROCK
                points.append(v), ages.append(np.full(len(v), 1.3) if rock else read(p["attributes"]["NORMAL"], 4)[:, 3] / 127)
                faces.append(read(p["indices"], 1).reshape(-1, 3).astype(np.int64) + count)
                count += len(v)
        more = start + struct.unpack_from("<I", data, 12 + 8 + size)[0]
        if more + 8 < len(data):
            g = np.frombuffer(data, np.dtype([("at", "<f4", 3), ("axes", "<i2", (3, 3)), ("shape", "u1"), ("finish", "u1"), ("tint", "u1", 3), ("none", "u1")]), struct.unpack_from("<I", data, more)[0] // 36, more + 8)
            kit = (OUT.parents[1] / "world/wreck/rusticles.bin").read_bytes()
            _, kinds, nv, ni = struct.unpack_from("<4I", kit)
            table = np.frombuffer(kit, "<u4", kinds * 6, 16).reshape(-1, 3, 2)
            shape = np.frombuffer(kit, np.dtype([("at", "<f4", 3), ("n", "u1", 4)]), nv, 16 + 24 * kinds)
            index = np.frombuffer(kit, "<u4", ni, 16 + 24 * kinds + 16 * nv)
            for k in np.unique(g["shape"]):
                q, (first, many) = g[g["shape"] == k], table[k, 1]
                used, ix = np.unique(index[first:first + many], return_inverse=True)
                v = q["at"][:, None] + np.einsum("vk,nkj->nvj", shape["at"][used], q["axes"] / 8192)
                points.append(v.reshape(-1, 3)), ages.append(np.repeat(np.where(q["finish"] == ROCK, 1.3, q["tint"][:, 0] / 255), len(used)))
                faces.append((ix.reshape(1, -1, 3) + (np.arange(len(q)) * len(used))[:, None, None]).reshape(-1, 3) + count)
                count += len(q) * len(used)
    v, old, t = np.concatenate(points), np.concatenate(ages), np.concatenate(faces)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene, mesh = bpy.context.scene, bpy.data.meshes.new(name)
    mesh.vertices.add(len(v))
    mesh.vertices.foreach_set("co", (v[:, [0, 2, 1]] * [1, -1, 1]).astype("f").ravel())
    mesh.loops.add(t.size)
    mesh.loops.foreach_set("vertex_index", t.ravel().astype("i"))
    mesh.polygons.add(len(t))
    mesh.polygons.foreach_set("loop_start", np.arange(0, t.size, 3, dtype="i"))
    mesh.polygons.foreach_set("use_smooth", np.ones(len(t), bool))
    mesh.attributes.new("old", "FLOAT", "POINT").data.foreach_set("value", (old / 1.3).astype("f"))
    mesh.update()
    scene.collection.objects.link(bpy.data.objects.new(name, mesh))
    mat = bpy.data.materials.new("lime")
    mat.use_nodes = True
    tree = mat.node_tree
    age, ramp = tree.nodes.new("ShaderNodeAttribute"), tree.nodes.new("ShaderNodeValToRGB")
    age.attribute_name = "old"
    ramp.color_ramp.elements[0].color, ramp.color_ramp.elements[1].color = (.80, .79, .74, 1), (.05, .05, .045, 1)
    for at, colour in ((.40, (.50, .47, .40, 1)), (.76, (.22, .17, .10, 1))):
        ramp.color_ramp.elements.new(at).color = colour
    tree.links.new(age.outputs["Fac"], ramp.inputs[0])
    tree.links.new(ramp.outputs[0], tree.nodes["Principled BSDF"].inputs["Base Color"])
    tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = .9
    mesh.materials.append(mat)
    eye, look = (Vector((p[0], -p[2], p[1])) for p in VIEWS[name])
    camera = bpy.data.objects.new("eye", bpy.data.cameras.new("eye"))
    scene.collection.objects.link(camera)
    scene.camera = camera
    camera.location, camera.rotation_euler = eye, (look - eye).to_track_quat("-Z", "Y").to_euler()
    camera.data.angle, camera.data.clip_end = .9, 900
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    sun.data.energy, sun.data.angle = 4, .05
    sun.rotation_euler = (look - eye + Vector((0, 0, -.6 * (look - eye).length))).to_track_quat("-Z", "Y").to_euler()
    sun.rotation_euler.z += .6
    scene.collection.objects.link(sun)
    scene.world = bpy.data.worlds.new("world")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.16, .22, .28, 1)
    scene.render.engine, scene.cycles.samples, scene.cycles.use_denoising = "CYCLES", 32, False
    scene.render.resolution_x, scene.render.resolution_y, scene.render.film_transparent = side, side * 3 // 4, True
    scene.view_settings.view_transform = "AgX"
    with tempfile.TemporaryDirectory() as folder:
        scene.render.filepath = folder + "/p.png"
        bpy.ops.render.render(write_still=True)
        Image.open(scene.render.filepath).save(OUT / f"lost-city-{name}.webp", quality=82)


ALL = dict(poseidon=poseidon, summit=summit, wall=wall, imax=imax, nature=nature, marker7=marker7, terrace=terrace)

if __name__ == "__main__":
    names = [a for a in sys.argv[1:] if a != "--pictures"] or ALL
    for name in names:
        picture(name) if "--pictures" in sys.argv else ALL[name]()
