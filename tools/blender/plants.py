"""Trees, palms and bushes for the planet viewer and the living world, with leaves from foliage.py.

    pip install bpy pillow scipy
    python3 tools/blender/plants.py WORK [--web examples/atlas/plants] [--glb OUT.glb] [--size 2048]

WORK keeps the photographed atlas (foliage.npz, bark.npz); it is made when missing. A tree grows by space
colonization (Runions et al. 2007): branches compete for points of light inside the outline of a crown, and
a branch is as thick as the shoots it feeds (pipe model). Sprays of leaves sit on the thin shoots.

--web writes palm.bin (oak, spruce and shrub of the site come from Terra: tools/plants), foliage.webp (red shade, blue wood, alpha), relief.webp (normals) and
bark.webp (red shade, green and blue normal). Layout of <kind>.bin, little endian, zlib:
  uint32 count of meshes; per mesh uint32 variant, level, vertices, indices; then per mesh the vertices
  (28 bytes) and uint16 indices
  int16 x4   place: x and z over the crown radius, y over the height (1 = 16384), number of the spray
  int16 x4   from the place to the vertex, 1/8192 m, and the kind: 0 wood, 1 leaf card, 2 card that turns
             to the camera (x, y in its plane)
  uint16 x2  picture coordinates; wood: turns around the branch and metres along it, 1/4096
  int8 x4    normal and openness to the sky
  int8 x4    direction along the card, stiffness (127 = moves with the wind most)
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import math
import struct
import subprocess
import sys
import zlib
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

HERE = Path(__file__).resolve().parent
WOOD, CARD, SPRITE = 0, 1, 2


def unit(v):
    v = np.asarray(v, float)
    return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


class Skeleton:
    def __init__(self):
        self.p, self.up = [], []

    def add(self, p, parent):
        self.p.append(np.asarray(p, float)); self.up.append(parent)
        return len(self.p) - 1

    def line(self, rng, start, parent, d, length, step, wander, pull=(0, 0, 0)):
        p, d = np.array(start, float), unit(d)
        for _ in range(max(1, round(length / step))):
            d = unit(d + rng.normal(0, wander, 3) + np.asarray(pull) * step)
            p = p + d * step
            parent = self.add(p, parent)
        return parent

    def done(self, tip, power):
        self.p, self.up = np.array(self.p), np.array(self.up)
        n = len(self.p)
        load = np.zeros(n); self.kids = [[] for _ in range(n)]
        for i in range(n - 1, -1, -1):               # children come after their parents
            load[i] = max(load[i], tip ** power)
            if self.up[i] >= 0:
                load[self.up[i]] += load[i]; self.kids[self.up[i]].append(i)
        self.r = load ** (1 / power)
        self.weight = load
        return self

    def chains(self):
        """Branches from fork to tip: the thickest child goes on, the others start their own."""
        out, start = [], [(0, -1)]
        while start:
            i, root = start.pop()
            chain = [root] if root >= 0 else []
            while True:
                chain.append(i)
                kids = sorted(self.kids[i], key=lambda k: -self.weight[k])
                if not kids:
                    break
                start += [(k, i) for k in kids[1:]]
                i = kids[0]
            out.append(chain)
        return out


def colonize(rng, sk, points, step, reach, kill, droop=0., rounds=260):
    points = np.array(points)
    for _ in range(rounds):
        if not len(points):
            break
        d, i = cKDTree(np.array(sk.p)).query(points)
        near = d < reach
        if not near.any():
            break
        pull = {}
        for k, q in zip(i[near], unit(points[near] - np.array(sk.p)[i[near]])):
            pull[k] = pull.get(k, 0) + q
        for k, q in pull.items():
            q = unit(q + rng.normal(0, .16, 3) + (0, -droop, 0))
            back = sk.p[k] - sk.p[sk.up[k]] if sk.up[k] >= 0 else q
            sk.add(sk.p[k] + unit(q + unit(back) * .55) * step, k)
        d, _ = cKDTree(np.array(sk.p)[-len(pull):]).query(points)
        points = points[d > kill]
    return sk


def lumps(rng, count, centre, size, n, hollow=.45):
    """Points of light in a crown made of rounded masses, most of them near its skin."""
    out = []
    while len(out) < n:
        k = rng.integers(count)
        g = np.random.default_rng(1000 * count + k)
        y = 1 - 2 * (k + .5) / count
        a = k * 2.399 + g.uniform(-.4, .4)
        r = math.sqrt(1 - y * y)
        o = np.array([math.cos(a) * r, y * .85 + .05, math.sin(a) * r]) * g.uniform(.50, .74)
        q = unit(rng.normal(0, 1, 3)) * rng.uniform(hollow, 1) ** .5 * g.uniform(.34, .50)
        v = o + q
        if v[1] > -.95:
            out.append(centre + v * size)
    return np.array(out)


def broadleaf(seed, H=20., R=6.6, bole=.24, masses=13):
    rng = np.random.default_rng(seed)
    sk = Skeleton(); sk.add((0, -.25, 0), -1)
    top = sk.line(rng, (0, 0, 0), 0, (rng.normal(0, .05), 1, rng.normal(0, .05)), H * bole, .4, .035)
    base = sk.p[top]
    for i in range(4):                                 # the bole opens into a few great limbs
        a = i * 1.62 + rng.uniform(-.4, .4)
        sk.line(rng, base + (0, -.35 * i * .8, 0), max(1, top - i), (math.cos(a) * .8, rng.uniform(.75, 1.3), math.sin(a) * .8), H * rng.uniform(.13, .20), .4, .07, (0, .10, 0))
    low = H * bole * .86
    points = lumps(rng, masses, np.array([0, (H + low) / 2, 0]), np.array([R, (H - low) / 2, R]), 3400)
    colonize(rng, sk, points, .36, 5.5, .62, .04)
    return sk.done(.0085, 2.12), H, R


def conifer(seed, H=24., R=3.7):
    rng = np.random.default_rng(seed)
    sk = Skeleton(); sk.add((0, -.25, 0), -1)
    at, p, ids = 0, np.zeros(3), []
    for i in range(int(H / .3)):
        p = p + (rng.normal(0, .006), .3, rng.normal(0, .006)); at = sk.add(p, at); ids.append(at)
    y, turn = H * .10, 0.
    while y < H * .985:
        k = y / H
        L = R * (1 - k) ** .82 * rng.uniform(.82, 1.12) * min(1, .55 + k * 4) + .12
        for j in range(rng.integers(5, 8)):
            turn += 2.399 + rng.uniform(-.3, .3)
            i = ids[min(len(ids) - 1, int((y + rng.uniform(-.22, .22)) / .3))]
            l = L * rng.uniform(.75, 1.1)
            d = np.array([math.cos(turn), .30 - .62 * (1 - k) + .5 * k * k, math.sin(turn)])
            end = sk.line(rng, sk.p[i], i, d, l, .26, .035, (0, .10 + .05 * (1 - k), 0))
            chain = [end]
            while sk.up[chain[-1]] != i:
                chain.append(sk.up[chain[-1]])
            for s, c in enumerate(chain[:-1][::-1]):       # flat side shoots, longest in the middle
                t = s / max(1, len(chain) - 1)
                if s % 2 == 0 or l < .8:
                    out = unit(sk.p[c] - sk.p[sk.up[c]])
                    side = unit(np.cross(out, (0, 1, 0))) * (1 if (s // 2) % 2 else -1)
                    sk.line(rng, sk.p[c], c, out * .75 + side + (0, -.08, 0), max(.26, l * .36 * (1 - t * .75)), .26, .05, (0, -.05, 0))
        y += .30 + .42 * (1 - k)
    return sk.done(.0065, 2.05), H, R


def bush(seed, H=2.2, R=1.35):
    rng = np.random.default_rng(seed)
    sk = Skeleton(); sk.add((0, -.06, 0), -1)
    for i in range(8):
        a = i * 2.399
        sk.line(rng, (math.cos(a) * .05, 0, math.sin(a) * .05), 0, (math.cos(a) * .55, 1, math.sin(a) * .55), H * .30, .09, .10)
    points = lumps(rng, 9, np.array([0, H * .56, 0]), np.array([R, H * .47, R]), 1500, .3)
    colonize(rng, sk, points, .09, 1.2, .15)
    return sk.done(.0036, 2.1), H, R


# ---- meshes ---------------------------------------------------------------------------------------------
class Mesh:
    def __init__(self, H, R):
        self.H, self.R, self.v, self.i, self.n = H, R, [], [], 0

    def add(self, place, off, kind, uv, normal, open_, along, sway, spray, index):
        n = len(place)
        full = lambda x, k: np.broadcast_to(np.asarray(x, float), (n, k) if k else (n,))
        self.v.append(np.concatenate([full(place, 3), full(off, 3), full(kind, 0)[:, None], full(uv, 2), full(normal, 3), full(open_, 0)[:, None],
                                      full(along, 3), full(sway, 0)[:, None], full(spray, 0)[:, None]], 1))
        self.i.append(np.asarray(index).reshape(-1) + self.n); self.n += n

    def done(self):
        return np.concatenate(self.v), np.concatenate(self.i)


def wood(mesh, sk, thin, sides, every, flare=1.5):
    """Every branch thicker than `thin` as a tapering tube that leaves its parent smoothly."""
    for chain in sk.chains():
        own = chain[1:] if sk.up[0] < 0 and chain[0] != 0 else chain
        c = [k for k in own if sk.r[k] >= thin]
        if len(c) < 2:
            continue
        chain = ([chain[0]] if chain[0] != c[0] else []) + c
        p, r = sk.p[chain].copy(), sk.r[chain].copy()
        if len(chain) > len(c):
            r[0] = r[1]
        for _ in range(2):
            p[1:-1] = p[1:-1] * .5 + (p[:-2] + p[2:]) * .25
            r[1:-1] = r[1:-1] * .5 + (r[:-2] + r[2:]) * .25
        keep = sorted(set(range(0, len(p), every)) | {len(p) - 1})
        p, r = p[keep], r[keep]
        r = r * (1 + (flare - 1) * np.exp(-np.maximum(p[:, 1], 0) / (.05 * mesh.H)) * (np.linalg.norm(p[:, [0, 2]], axis=1) < .1 * mesh.R))
        if thin and len(c) == len(own):
            r[-1] *= .4
        n = int(np.clip(round(sides * (r[0] / sk.r.max()) ** .5), 3, sides)) + 1
        d = unit(np.gradient(p, axis=0))
        x = [unit(np.cross(d[0], (.31, .17, .93)))]
        for k in range(1, len(p)):
            x.append(unit(x[-1] - d[k] * np.dot(x[-1], d[k])))
        x = np.array(x); y = np.cross(d, x)
        w = np.linspace(0, 2 * math.pi, n)
        around = x[:, None] * np.cos(w)[None, :, None] + y[:, None] * np.sin(w)[None, :, None]
        along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        rough = 1 + (.10 * np.sin(w * 3 + 1) + .06 * np.sin(w * 5))[None] * np.minimum(1, r / .12)[:, None]
        rough[:, -1] = rough[:, 0]
        turns = max(1, round(2 * math.pi * r[0] / .8 * 1.6))
        m = len(p)
        a = np.arange((m - 1) * n).reshape(m - 1, n)[:, :-1].ravel()
        ix = np.concatenate([np.stack([a, a + n + 1, a + 1], 1), np.stack([a, a + n, a + n + 1], 1)])
        inside = np.clip(np.linalg.norm((p - (0, mesh.H * .6, 0)) / (mesh.R, mesh.H * .4, mesh.R), axis=1), 0, 1)
        shade = np.where(p[:, 1] < mesh.H * .2, .75, .30 + .5 * inside)
        mesh.add(np.repeat(p, n, 0), (around * (r[:, None] * rough)[..., None]).reshape(-1, 3), WOOD,
                 np.stack([np.tile(w / (2 * math.pi) * turns, m), np.repeat(along / .8, n)], 1), around.reshape(-1, 3), np.repeat(shade, n),
                 np.repeat(d, n, 0), np.repeat(np.clip(p[:, 1] / mesh.H, 0, 1) ** 2 * .5, n), chain[-1] % 997 / 997, ix)


def sprays(rng, sk, thin, share):
    """Where leaves sit: thin shoots, their tips always."""
    tips = np.array([not k for k in sk.kids])
    i = np.nonzero((sk.up >= 0) & (sk.r < thin) & (tips | (rng.uniform(0, 1, len(sk.p)) < share)))[0]
    d = unit(sk.p[i] - sk.p[sk.up[i]])
    return sk.p[i], d


def openness(p, H, R, reach):
    """How much sky a spray sees: fewer neighbours above and outside, more light."""
    tree = cKDTree(p)
    out = unit((p - (0, H * .5, 0)) / (R, H * .5, R))
    n = sum(np.array([len(q) for q in tree.query_ball_point(p + d * reach * .9, reach)], float) for d in (np.array([0, 1., 0]) * 1.1 + out * .2, out * 1.1 + (0, .4, 0)))
    n /= np.percentile(n, 92)
    return np.clip(1.08 - .92 * n ** .8, .10, 1)


def cell(name):
    from foliage import CELLS
    x, y, w, h, across = CELLS[name]
    return np.array([x, y, w, h]) / 4, across


def cards(mesh, rng, p, d, light, names, scale, spread=.75, lift=.55):
    """Flat sprays that go on along their shoot and turn their face up and out."""
    centre = np.array([0, mesh.H * .52, 0])
    for k in range(len(p)):
        box, across = cell(names[rng.integers(len(names))])
        size = across * scale * rng.uniform(.8, 1.2)
        out = unit((p[k] - centre) / (mesh.R, mesh.H * .5, mesh.R))
        y = unit(d[k] + rng.normal(0, spread * .45, 3) + out * .35)
        face = unit(out * .7 + (0, lift, 0) + rng.normal(0, .55, 3))
        x = unit(np.cross(y, face)); face = np.cross(x, y)
        flip = -1 if rng.uniform() < .5 else 1
        c = np.array([[-.5, 0], [.5, 0], [.5, 1], [-.5, 1]])
        off = (c[:, :1] * x * flip + c[:, 1:] * y) * size - y * size * .06
        uv = np.stack([box[0] + (c[:, 0] + .5) * box[2], box[1] + (1 - c[:, 1]) * box[3]], 1)
        soft = unit(face * .45 + out * .75 + (0, .15, 0))
        mesh.add(np.repeat(p[k][None], 4, 0), off, CARD, uv, soft, light[k], y, .4 + .6 * c[:, 1], rng.uniform(), [0, 1, 2, 0, 2, 3])


def thin_out(rng, p, n):
    """n places spread as evenly over the crown as the sprays themselves (farthest point sampling)."""
    n = min(n, len(p))
    pick = [int(rng.integers(len(p)))]
    d = np.linalg.norm(p - p[pick[0]], axis=1)
    for _ in range(n - 1):
        pick.append(int(d.argmax())); d = np.minimum(d, np.linalg.norm(p - p[pick[-1]], axis=1))
    return np.array(pick)


def sprites(mesh, rng, p, light, names, n, scale):
    """Whole masses of leaves for the distance: they turn to the camera, the light on them does not."""
    pick = thin_out(rng, p, n)
    _, near = cKDTree(p[pick]).query(p)
    centre = np.array([0, mesh.H * .52, 0])
    for k, i in enumerate(pick):
        mine = near == k
        at = p[mine].mean(0) if mine.any() else p[i]
        at = at * .55 + p[i] * .45
        box, across = cell(names[rng.integers(len(names))])
        size = across * scale * rng.uniform(.85, 1.15)
        a = rng.uniform(0, 2 * math.pi)
        c = np.array([[-.5, -.5], [.5, -.5], [.5, .5], [-.5, .5]])
        off = np.stack([c[:, 0] * math.cos(a) - c[:, 1] * math.sin(a), c[:, 0] * math.sin(a) + c[:, 1] * math.cos(a), 0 * c[:, 0]], 1) * size
        uv = np.stack([box[0] + (c[:, 0] + .5) * box[2], box[1] + (.5 - c[:, 1]) * box[3]], 1)
        out = unit((at - centre) / (mesh.R, mesh.H * .5, mesh.R))
        mesh.add(np.repeat(at[None], 4, 0), off, SPRITE, uv, unit(out + (0, .2, 0)), light[mine].mean() if mine.any() else light[i], (math.cos(a), math.sin(a), 0), .5, rng.uniform(), [0, 1, 2, 0, 2, 3])


def palm(seed, H=11., R=3.1):
    """A ringed trunk and a head of feather leaves; each leaf is a bent strip."""
    rng = np.random.default_rng(seed)
    sk = Skeleton(); sk.add((0, -.2, 0), -1)
    lean = rng.normal(0, .12, 2)
    trunk = sk.line(rng, (0, 0, 0), 0, (lean[0], 1, lean[1]), H * .80, .3, .012, (-lean[0] * .1, 0, -lean[1] * .1))
    sk.done(.15, 60)
    top = sk.p[trunk]
    box, _ = cell("frond")
    out = {}
    for level, (n, seg) in enumerate(((34, 7), (24, 4), (15, 3))):
        m = Mesh(H, R)
        wood(m, sk, 0, (12, 7, 4)[level], (1, 3, 8)[level], 1.35)
        for i in range(n):
            a, k = i * 2.399, i / n
            tilt = 1.25 - 1.75 * k ** .8                  # young leaves stand, old ones hang
            L = R * 1.12 * rng.uniform(.9, 1.1)
            t = np.linspace(0, 1, seg)
            e = np.array([math.cos(a), 0, math.sin(a)]); side = np.array([-math.sin(a), 0, math.cos(a)])
            ang = tilt - t * (1.0 + .5 * k)
            step = np.stack([np.cos(ang), np.sin(ang)], 1) * L / (seg - 1)
            q = np.concatenate([[[0, 0]], np.cumsum(step[:-1], 0)])
            mid = q[:, :1] * e + q[:, 1:] * np.array([0, 1., 0])
            along = np.cos(ang)[:, None] * e + np.sin(ang)[:, None] * np.array([0, 1., 0])
            nor = np.cross(side, along); nor *= np.sign(nor[:, 1:2] + 1e-6)
            P, O, U, N, D, S = [], [], [], [], [], []
            for s in (-1, 0, 1):                            # a shallow roof along the rib
                P.append(np.repeat(top[None], seg, 0)); O.append(mid + side * s * L * .25 - nor * abs(s) * L * .07)
                U.append(np.stack([box[0] + (.012 + .92 * t) * box[2], np.full(seg, box[1] + (.5 + .5 * s) * box[3])], 1))
                N.append(unit(nor + side * s * .45)); D.append(along); S.append(t)
            j = np.arange(seg - 1)
            ix = np.concatenate([np.stack([j + b, j + b + 1, j + b + seg + 1, j + b, j + b + seg + 1, j + b + seg], 1) for b in (0, seg)])
            m.add(np.concatenate(P), np.concatenate(O), CARD, np.concatenate(U), np.concatenate(N), .95 - .45 * k, np.concatenate(D), np.concatenate(S), rng.uniform(), ix)
        out[level] = m
    return out


def kinds():
    """kind -> variant -> level -> Mesh; levels: beside you, across a clearing, a hillside."""
    out = {"broad": [], "needle": [], "palm": [palm(41), palm(42)], "bush": []}
    plan = (("broad", broadleaf, (11, 12, 13), .016, .30, ("broad.a", "broad.b"), 1.12, ("clump.broad.a", "clump.broad.b"), ((300, .86), (62, 1.62))),
            ("needle", conifer, (21, 22), .0125, .62, ("needle.a", "needle.b"), .92, ("clump.needle",), ((330, .60), (70, 1.12))),
            ("bush", bush, (31, 32), .0062, .22, ("small.a", "small.b"), .62, ("clump.small",), ((90, .50), (22, .82))))
    for kind, grow, seeds, thin, share, near, size, far, levels in plan:
        for seed in seeds:
            rng = np.random.default_rng(seed + 100)
            sk, H, R = grow(seed)
            p, d = sprays(rng, sk, thin, share)
            light = openness(p, H, R, R * .22)
            top = sk.r.max()
            a = Mesh(H, R); wood(a, sk, thin * .75, 11, 2); cards(a, rng, p, d, light, near, size)
            b = Mesh(H, R); wood(b, sk, top * .16, 7, 3); sprites(b, rng, p, light, far, *levels[0])
            c = Mesh(H, R); wood(c, sk, top * .45, 4, 6); sprites(c, rng, p, light, far, *levels[1])
            out[kind].append({0: a, 1: b, 2: c})
    return out


def pack(kind, variants):
    head, body = [], []
    for n, levels in enumerate(variants):
        for level, mesh in levels.items():
            v, i = mesh.done()
            assert len(v) < 65536, (kind, n, level, len(v))
            q = np.zeros(len(v), np.dtype([("p", "<i2", 4), ("o", "<i2", 4), ("t", "<u2", 2), ("n", "i1", 4), ("d", "i1", 4)]))
            q["p"] = np.round(np.concatenate([v[:, :3] / (mesh.R, mesh.H, mesh.R), v[:, 17:18]], 1).clip(-1.99, 1.99) * 16384)
            q["o"] = np.round(np.concatenate([v[:, 3:6] * 8192, v[:, 6:7]], 1).clip(-32767, 32767))
            wooden = v[:, 6] == WOOD
            q["t"] = np.round(np.where(wooden[:, None], (v[:, 7:9] % 16) * 4096, v[:, 7:9] * 65535)).clip(0, 65535)
            q["n"] = np.round(np.concatenate([v[:, 9:12], v[:, 12:13]], 1).clip(-1, 1) * 127)
            q["d"] = np.round(v[:, 13:17].clip(-1, 1) * 127)
            head.append(struct.pack("<4I", n, level, len(v), len(i)))
            raw = i.astype("<u2").tobytes()
            body.append(q.tobytes() + raw + b"\0" * (len(raw) % 4))
            print(f"{kind}.{n}.{level}: {len(v)} vertices, {len(i) // 3} triangles")
    return zlib.compress(struct.pack("<I", len(head)) + b"".join(head) + b"".join(body), 9)


def web(work, out, models):
    from PIL import Image
    out.mkdir(parents=True, exist_ok=True)
    (out / "palm.bin").write_bytes(pack("palm", models["palm"]))
    f, b = np.load(work / "foliage.npz"), np.load(work / "bark.npz")
    s = f["shade"]
    Image.fromarray(np.stack([s[..., 0], s[..., 0], s[..., 2], s[..., 1]], -1), "RGBA").save(out / "foliage.webp", quality=84, alpha_quality=80, method=6, exact=True)
    Image.fromarray(f["normal"]).save(out / "relief.webp", quality=76, method=6)
    Image.fromarray(np.stack([b["shade"], b["normal"][..., 0], b["normal"][..., 1]], -1)).save(out / "bark.webp", quality=88, method=6)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("work", type=Path)
    ap.add_argument("--web", type=Path)
    ap.add_argument("--size", type=int, default=2048)
    a = ap.parse_args()
    if not (a.work / "bark.npz").exists():
        subprocess.run([sys.executable, str(HERE / "foliage.py"), str(a.work), "--size", str(a.size)], check=True)
    models = kinds()
    if a.web:
        web(a.work, a.web, models)
