"""Real animals of one real place for the walk of the home page: sculpted, painted, rigged and walking.

    pip install bpy numpy scipy scikit-image pillow
    python3 tools/blender/beasts.py OUT [--only zebra] [--size 2048] [--kin atlas-site]

The place is Amboseli National Park, Kenya. A body is a set of tubes with elliptic sections laid along the
real skeleton (nodes: metres from the ground, side view) and joined smoothly as a distance field. The field is
contoured finely, given folds, veins and hair direction by displacement, painted per vertex from the anatomy
(stripes, patches, dust), and baked in Cycles onto a light mesh. The walk is a four-beat lateral walk solved
with inverse kinematics from the footfalls, so feet do not slide at the speed written into <name>.json.
Sizes and gaits: docs/site.md.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))


def unit(v):
    v = np.asarray(v, float)
    return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


def spline(nodes, step):
    """Catmull-Rom through the rows of `nodes`; also the position of every sample along the nodes."""
    p = np.asarray(nodes, float)
    q = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]])
    out, at = [], []
    for i in range(len(p) - 1):
        n = max(2, int(np.ceil(np.linalg.norm(p[i + 1, :3] - p[i, :3]) / step)))
        t = np.arange(n)[:, None] / n
        a, b, c, d = q[i], q[i + 1], q[i + 2], q[i + 3]
        out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
        at.append(i + t[:, 0])
    return np.vstack([*out, p[-1:]]), np.concatenate([*at, [len(p) - 1.]])


class Tube:
    """Nodes (x, y, z, half depth in the side plane, half width). `bones`: one per node. `egg`: wider below (+)."""
    def __init__(self, name, nodes, bones, k=.05, egg=0., step=.03, side=False, cut=False):
        n = np.asarray(nodes, float)
        self.name, self.k, self.egg, self.side, self.cut = name, k, egg, side, cut
        self.bones = [bones] * len(n) if isinstance(bones, str) else list(bones)
        self.s, self.t = spline(n, step)
        self.s[:, 3:] = np.maximum(self.s[:, 3:], 1e-3)

    def field(self, p, reach=None):
        """Distance (about right near the skin), node position and the section coordinates of the nearest slice."""
        best = np.full(len(p), 1e9)
        where, up = np.zeros(len(p)), np.zeros(len(p))
        for i in range(len(self.s) - 1):
            a, b = self.s[i], self.s[i + 1]
            if reach is not None:
                r = max(a[3:].max(), b[3:].max()) + reach
                near = np.flatnonzero(np.all((p > np.minimum(a[:3], b[:3]) - r) & (p < np.maximum(a[:3], b[:3]) + r), axis=1))
                if not len(near):
                    continue
                q = p[near]
            else:
                near, q = slice(None), p
            ab = b[:3] - a[:3]
            length = np.linalg.norm(ab) + 1e-9
            d = ab / length
            t = np.clip((q - a[:3]) @ d / length, 0, 1)
            w = q - a[:3] - t[:, None] * ab
            wide = unit(np.array([0, 1., 0]) - d * d[1]) if abs(d[1]) < .98 else np.array([1., 0, 0])
            deep = np.cross(d, wide)
            if deep[2] < 0 or (abs(deep[2]) < 1e-6 and deep[0] < 0):
                deep = -deep
            u, v, along = w @ wide, w @ deep, w @ d
            rv, ru = a[3] + (b[3] - a[3]) * t, a[4] + (b[4] - a[4]) * t
            ru = ru * np.clip(1 - self.egg * np.clip(v / rv, -1, 1), .3, 2)
            rl = np.minimum(ru, rv)
            k0 = np.sqrt((u / ru) ** 2 + (v / rv) ** 2 + (along / rl) ** 2)
            k1 = np.sqrt((u / ru ** 2) ** 2 + (v / rv ** 2) ** 2 + (along / rl ** 2) ** 2)
            f = np.where(k0 < 1e-3, -rl, k0 * (k0 - 1) / (k1 + 1e-9))
            old = best[near]
            hit = f < old
            best[near] = np.where(hit, f, old)
            where[near] = np.where(hit, self.t[i] + (self.t[i + 1] - self.t[i]) * t, where[near])
            up[near] = np.where(hit, v / rv, up[near])
        return best, where, up


def ball(name, c, r, bone, k=.05, tilt=0., side=False, cut=False):
    """An ellipsoid as a short tube: r = (along, depth, width), tilt in degrees in the side plane."""
    a = np.radians(tilt)
    d = np.array([np.cos(a), 0, np.sin(a)]) * max(r[0] - min(r[1], r[2]), .002)
    c = np.asarray(c, float)
    mid = [*c, r[1], r[2]]
    end = .8 if r[0] > min(r[1], r[2]) * 1.2 else 1.
    return Tube(name, [[*(c - d), r[1] * end, r[2] * end], mid, [*(c + d), r[1] * end, r[2] * end]], bone, k, side=side, cut=cut)


def smin(a, b, k):
    h = np.maximum(k - np.abs(a - b), 0) / k
    return np.minimum(a, b) - h * h * k * .25


def field(parts, p):
    """The body: every part of the left side counts for the right one too (|y|)."""
    q = p.copy()
    q[:, 1] = np.abs(q[:, 1])
    d = np.full(len(p), 1e3)
    for part in parts:
        f = part.field(q, reach=.12 + part.k)[0]
        d = -smin(-d, f, part.k) if part.cut else smin(d, f, part.k)
    return d


def contour(parts, cell):
    from skimage.measure import marching_cubes
    lo = np.min([(t.s[:, :3] - t.s[:, 3:].max(1)[:, None]).min(0) for t in parts], 0) - 4 * cell
    hi = np.max([(t.s[:, :3] + t.s[:, 3:].max(1)[:, None]).max(0) for t in parts], 0) + 4 * cell
    hi[1] = max(hi[1], -lo[1])
    axes = [np.arange(lo[0], hi[0], cell), (np.arange(int(2 * hi[1] / cell) + 1) - int(hi[1] / cell)) * cell, np.arange(lo[2], hi[2], cell)]
    half = axes[1][axes[1] > -cell / 2]
    grid = np.stack(np.meshgrid(axes[0], half, axes[2], indexing="ij"), -1).reshape(-1, 3)
    d = field(parts, grid).reshape(len(axes[0]), len(half), len(axes[2])).astype(np.float32)
    d = np.concatenate([d[:, :0:-1], d], 1)
    v, f, _, _ = marching_cubes(d, 0., spacing=(cell,) * 3)
    v += [axes[0][0], -half[-1], axes[2][0]]
    return v, f


# ---- parts that are sheets, not bodies: ears, tusks, hair ---------------------------------------------

def sheet(P, thick):
    """A closed thin body around a grid of points (nu, nv, 3); `thick` (nu, nv) goes to nothing at the rim."""
    nu, nv, _ = P.shape
    du, dv = np.gradient(P, axis=0), np.gradient(P, axis=1)
    n = unit(np.cross(du, dv))
    v = np.concatenate([(P + n * thick[..., None] / 2).reshape(-1, 3), (P - n * thick[..., None] / 2).reshape(-1, 3)])
    i = np.arange(nu * nv).reshape(nu, nv)
    a, b, c, d = i[:-1, :-1].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel(), i[:-1, 1:].ravel()
    top = np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)])
    rim = np.concatenate([i[:, 0], i[-1, 1:], i[-2::-1, -1], i[0, -2:0:-1]])
    r2 = np.roll(rim, -1)
    m = nu * nv
    edge = np.concatenate([np.stack([rim, rim + m, r2 + m], 1), np.stack([rim, r2 + m, r2], 1)])
    f = np.concatenate([top, top[:, ::-1] + m, edge])
    uv = np.stack(np.meshgrid(np.linspace(0, 1, nu), np.linspace(-1, 1, nv), indexing="ij"), -1).reshape(-1, 2)
    return v, f, np.concatenate([np.c_[uv, np.ones(m)], np.c_[uv, -np.ones(m)]])      # u, v, side


def ear(base, along, front, length, width, cup=1.9, nu=60, nv=34, tip=.75):
    """A pointed cupped ear: rolled into a funnel at its base, open towards `front`."""
    along, front = unit(along), np.asarray(front, float)
    front = unit(front - along * (front @ along))
    side = np.cross(along, front)
    u, v = np.meshgrid(np.linspace(0, 1, nu), np.linspace(-1, 1, nv), indexing="ij")
    w = width * (np.sin(np.pi * np.clip(u * .93 + .07, 0, 1) ** tip) ** .75) * (1 - .15 * u) + .002
    curl = cup * (1 - u) ** 1.5 + .75                                   # half angle of the roll
    r = w / np.sin(np.minimum(curl, 1.5)) * np.where(curl > 1.5, 1 / curl * 1.5, 1)
    a = v * curl
    P = np.asarray(base) + u[..., None] * length * along + (r * np.sin(a))[..., None] * side + (r * (1 - np.cos(a)))[..., None] * front
    return sheet(P, .009 * (1 - v ** 4) * (1 - u ** 6) + .0015)


def mirrored(v, f):
    return v * [1, -1, 1], f[:, ::-1]


def tube_mesh(nodes, sides=24, step=.012):
    s, t = spline(np.asarray(nodes, float), step)
    d = unit(np.gradient(s[:, :3], axis=0))
    side = unit(np.cross(d, [0, 1., 0]))
    up = np.cross(side, d)
    a = np.arange(sides) / sides * 2 * np.pi
    v = s[:, None, :3] + s[:, None, 3:4] * (np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * up[:, None])
    i = np.arange(len(s) * sides).reshape(len(s), sides)
    j = np.roll(i, -1, 1)
    f = np.concatenate([np.stack([i[:-1], i[1:], j[1:]], -1).reshape(-1, 3), np.stack([i[:-1], j[1:], j[:-1]], -1).reshape(-1, 3)])
    return v.reshape(-1, 3), f, np.repeat(t / t[-1], sides)


def hair(roots, dirs, length, width, colour, rng, droop=0., spread=.25, seg=3):
    """Narrow tapering blades. Returns vertices, normals, colours, faces; every blade gets one colour."""
    n = len(roots)
    d = unit(np.asarray(dirs, float) + rng.normal(0, spread, (n, 3)))
    side = unit(np.cross(d, rng.normal(0, 1, (n, 3))))
    L = np.asarray(length) * rng.uniform(.75, 1.15, n)
    t = np.linspace(0, 1, seg + 1)
    mid = roots[:, None] + d[:, None] * (L[:, None] * t)[..., None] + np.array([0, 0, -1.]) * (droop * L[:, None] * t ** 2)[..., None]
    w = width * (1 - t ** 2 * .92)[None, :, None] / 2
    v = np.stack([mid - side[:, None] * w, mid + side[:, None] * w], 2).reshape(-1, 3)
    norm = np.repeat(unit(np.cross(side, d)), 2 * (seg + 1), 0)
    k = np.arange(seg)[:, None] * 2 + np.array([[0, 1, 3], [0, 3, 2]]).reshape(1, -1)
    f = (np.arange(n)[:, None, None] * 2 * (seg + 1) + k[None]).reshape(-1, 3)
    return v, norm, np.repeat(np.asarray(colour), 2 * (seg + 1), 0), f


# ---- noise and patterns -------------------------------------------------------------------------------

def noise(p, seed=0):
    """Smooth value noise in [-1, 1] at the points p (one unit = one cell)."""
    p = np.asarray(p, float) + 100
    i = np.floor(p).astype(np.int64)
    f = p - i
    f = f * f * f * (f * (f * 6 - 15) + 10)
    out = 0
    for c in range(8):
        o = np.array([c & 1, c >> 1 & 1, c >> 2])
        h = i + o
        n = (h[:, 0] * 73856093) ^ (h[:, 1] * 19349663) ^ (h[:, 2] * 83492791) ^ (seed * 2654435761)
        n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
        out = out + (n / 2147483648. - 1) * np.prod(np.where(o, f, 1 - f), 1)
    return out


def fbm(p, seed=0, octaves=4):
    return sum(noise(p * 2.03 ** k, seed + k) * .5 ** k for k in range(octaves)) / 1.6


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def stripes(p, normal, across, wave, rng, rounds=26, near=150):
    """Stripes that fork and join by themselves: activation at half a wave is suppressed, at a whole wave kept.
    `across`: direction from stripe to stripe, `wave`: its length in metres."""
    from scipy.spatial import cKDTree
    from scipy.sparse import csr_matrix
    across = unit(across - normal * np.sum(across * normal, 1, keepdims=True))
    tree = cKDTree(p)
    n = len(p)
    step_ = np.sqrt(np.median(tree.query(p[:2000], 2)[0][:, 1]) ** 2)
    rows, cols, vals = [], [], []
    for lo in range(0, n, 4000):
        q = slice(lo, min(n, lo + 4000))
        # random points of a disc in the tangent plane, matched to the nearest vertices
        m = q.stop - lo
        r = 1.15 * np.sqrt(rng.uniform(0, 1, (m, near))) * wave[q, None]
        a = rng.uniform(0, 2 * np.pi, (m, near))
        other = np.cross(normal[q], across[q])
        s, o = r * np.cos(a), r * np.sin(a)
        at = p[q, None] + s[..., None] * across[q, None] + o[..., None] * other[:, None]
        far, j = tree.query(at.reshape(-1, 3), distance_upper_bound=.05)
        good = np.isfinite(far)
        j = np.where(good, j, 0).reshape(m, near)
        d = p[j] - p[q, None]
        s = np.sum(d * across[q, None], -1) / wave[q, None]
        rr = np.sum(d * d, -1) / wave[q, None] ** 2
        same = np.sum(normal[j] * normal[q, None], -1) > .2
        w = np.cos(2 * np.pi * s) * np.exp(-rr * 1.6) * same * good.reshape(m, near)
        rows.append(np.repeat(np.arange(lo, q.stop), near)); cols.append(j.ravel()); vals.append(w.ravel())
    W = csr_matrix((np.concatenate(vals), (np.concatenate(rows), np.concatenate(cols))), (n, n))
    f = rng.normal(0, 1, n)
    for _ in range(rounds):
        f = W @ f
        f = np.tanh(2.2 * f / (np.std(f) + 1e-9))
    j = tree.query(p, 14)[1]                                               # soft edges without the grain of the mesh
    for _ in range(3):
        f = f[j].mean(1)
    return f


def patches(p, normal, size, rng):
    """Cells around seeds spaced by `size` (metres, per point): the seed's number and how far the border is, 0..1."""
    from scipy.spatial import cKDTree
    order = rng.permutation(len(p))
    tree = cKDTree(p)
    free = np.ones(len(p), bool)
    seeds = []
    for i in order:
        if free[i]:
            seeds.append(i)
            free[tree.query_ball_point(p[i], size[i] * .82)] = False
    seeds = np.array(seeds)
    t = cKDTree(p[seeds])
    d, j = t.query(p, 6)
    d = d / size[seeds][j]
    flip = np.sum(normal[seeds][j] * normal[:, None], -1) < -.1
    d = np.where(flip, 9, d)
    o = np.argsort(d, 1)
    d = np.take_along_axis(d, o, 1)
    return np.take_along_axis(j, o, 1)[:, 0], (d[:, 1] - d[:, 0])


# ---- meshes -------------------------------------------------------------------------------------------

def normals(v, f):
    n = np.zeros_like(v)
    c = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
    for k in range(3):
        for a in range(3):
            n[:, a] += np.bincount(f[:, k], c[:, a], len(v))
    return unit(n)


def finer(v, f, values):
    """Every triangle in four; values are interpolated."""
    e = np.sort(np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), 1)
    key, inv = np.unique(e[:, 0].astype(np.int64) * len(v) + e[:, 1], return_inverse=True)
    a, b = key // len(v), key % len(v)
    m = inv.reshape(3, -1).T + len(v)
    f2 = np.concatenate([np.stack([f[:, 0], m[:, 0], m[:, 2]], 1), np.stack([f[:, 1], m[:, 1], m[:, 0]], 1), np.stack([f[:, 2], m[:, 2], m[:, 1]], 1), m])
    return f2, [np.concatenate([x, (x[a] + x[b]) / 2]) for x in values]


def settle(parts, v, rounds=2):
    """Moves contour points exactly onto the skin and evens them out."""
    h = 2e-3
    for _ in range(rounds):
        d = field(parts, v)
        g = np.stack([field(parts, v + np.eye(3)[a] * h) - d for a in range(3)], 1) / h
        v = v - np.clip(d, -.01, .01)[:, None] * g / (np.sum(g * g, 1, keepdims=True) + .05)
    return v


def skin(parts, bones_at, v, soft=.03):
    """Bone weights of points: how near each part is, and where along it the point lies."""
    names = {b: i for i, b in enumerate(bones_at)}
    q = v.copy()
    q[:, 1] = np.abs(q[:, 1])
    left = v[:, 1] >= 0
    d, w = [], []
    for part in parts:
        if part.cut:
            continue
        f, t, _ = part.field(q)
        m = np.zeros((len(v), len(names)), np.float32)
        i = np.clip(t.astype(int), 0, len(part.bones) - 2)
        u = step(0., 1., t - i)
        for k, share in ((0, 1 - u), (1, u)):
            for b in set(part.bones):
                here = np.array([part.bones[j] == b for j in range(len(part.bones))])[i + k]
                paired = b not in names
                for s, half in (("L", left), ("R", ~left)) if paired else (("", True),):
                    m[:, names[b + s]] += share * here * half
        d.append(f / part.k * .05); w.append(m)
    d = np.array(d)
    s = np.exp(-(d - d.min(0)) / soft)
    out = sum(a[:, None] * b for a, b in zip(s, w))
    return out / out.sum(1, keepdims=True)


# ---- the walk -----------------------------------------------------------------------------------------

def turned(v, a):
    """Turns (x, z) in the side plane; a > 0 swings a hanging leg backwards."""
    c, s = np.cos(a), np.sin(a)
    return np.stack([v[..., 0] * c + v[..., 1] * s, -v[..., 0] * s + v[..., 1] * c], -1)


def angle(v):
    return np.arctan2(v[..., 0], v[..., 1])


def foot(phase, g, duty):
    """Where the toe is over one stride (forward, up), and the pitch of the foot; `phase` 0 = touchdown."""
    reach = g["stride"] * duty
    s = np.clip((phase - duty) / (1 - duty), 0, 1)
    x = reach * (.5 - phase / duty)
    m = -g["stride"] * (1 - duty)                                         # ground speed over the swing
    h = (2 * s ** 3 - 3 * s ** 2 + 1) * -reach / 2 + (s ** 3 - 2 * s ** 2 + s) * m + (3 * s ** 2 - 2 * s ** 3) * reach / 2 + (s ** 3 - s ** 2) * m
    lift = g["lift"] * np.sin(np.pi * s ** .85) ** 1.4
    off = np.radians(g["roll"]) * step(.80 * duty, duty, phase) * step(.62, .12, s) + np.radians(g["roll"] * .55) * np.sin(np.pi * s) ** 2 * step(.75, .3, s)
    return np.where(phase < duty, x, h), np.where(phase < duty, 0, lift), off, np.where(phase < duty, 0, np.sin(np.pi * s ** .8) ** 1.3)


def walk(rig, g, keys=36):
    """Angles of every bone in the side plane and sideways over one stride, and the height of the body."""
    t = np.arange(keys) / keys
    J, up = {k: np.array(v[1], float) for k, v in rig.items()}, {k: v[0] for k, v in rig.items()}
    turn = {k: np.zeros(keys) for k in rig}                                # in the world
    yaw = {k: np.zeros(keys) for k in rig}                                 # about the vertical, own
    w = 2 * np.pi * t
    bob = g["bob"] * np.cos(2 * w + g.get("bobAt", 0))
    root = np.stack([0 * t, -g["sink"] + bob], 1)
    nod = np.radians(g["nod"])
    turn["chest"] = np.radians(.7) * np.sin(2 * w + .6)
    for i, b in enumerate(("neck1", "neck2", "neck3")):
        turn[b] = nod * (.5 + .3 * i) * np.sin(2 * w + 1.2 - .25 * i)
    turn["head"] = nod * .45 * np.sin(2 * w + .2)
    for b, k in g.get("sway", {}).items():
        turn[b] = turn[up[b]] + np.radians(k[0]) * np.sin(k[2] * w + k[3])
        yaw[b] = np.radians(k[1]) * np.sin(w + k[3])

    def place(b):
        """World position of a joint, side plane."""
        chain = [b]
        while up[chain[-1]]:
            chain.append(up[chain[-1]])
        chain = chain[::-1]
        p = np.tile(J[chain[0]][[0, 2]], (keys, 1)) + root
        for a, c in zip(chain, chain[1:]):
            p = p + turned((J[c] - J[a])[[0, 2]], turn[a])
        return p

    worst = 0
    for limb, bones, bend in (("fore", FORE, -1), ("hind", HIND, 1), ("mid", MID, 1)):
        if limb not in g["phase"]:
            continue
        for side in "LR":
            at = (g["phase"][limb] + (0 if side == "L" else .5)) % 1
            names = [b + side for b in bones]
            x, z, roll, fold = foot((t - at) % 1, g, g["duty"][limb])
            tip = np.array(rig[names[-1]][2], float)
            toe = np.stack([tip[0] + g.get("ahead", {}).get(limb, 0) + x, tip[2] + z], 1)
            turn[names[-1]] = roll
            ankle = toe - turned((tip - J[names[-1]])[[0, 2]], roll)
            if limb == "fore":
                turn[names[0]] = turn["chest"] - np.radians(g["blade"]) * x / (g["stride"] * g["duty"][limb] / 2)
                names = names[1:]
            hip, knee, low, end = names
            H = place(hip)
            flex = np.radians(g["flex"][limb]) * fold * -bend * 1.
            a, b, c = ((J[knee] - J[hip])[[0, 2]], (J[low] - J[knee])[[0, 2]], (J[end] - J[low])[[0, 2]])
            l1, d = np.linalg.norm(a), ankle - H
            far = np.linalg.norm(d, axis=1)
            open_ = np.zeros(keys)                                         # the hock (barely the carpus) opens when the foot is far
            for _ in range(60):
                lower = b + turned(c, flex + open_)                        # knee to ankle with the joint between folded
                l2 = np.linalg.norm(lower, axis=1)
                open_ += np.where(far > (l1 + l2) * .994, np.radians(.1 if limb == "fore" else .6), 0) * bend
            flex = flex + open_
            worst = max(worst, float(np.max(far - (l1 + l2) * .9995)))
            r = np.minimum(far, (l1 + l2) * .9995)
            cosine = np.clip((l1 ** 2 + r ** 2 - l2 ** 2) / (2 * l1 * r), -1, 1)
            for sign in (1, -1):                                           # the knee must lie on its own side
                cand = angle(d) + sign * np.arccos(cosine)
                k = np.stack([np.sin(cand), np.cos(cand)], 1) * l1
                if np.mean((k[:, 0] * d[:, 1] - k[:, 1] * d[:, 0]) * bend) < 0:
                    up_angle = cand
            k = np.stack([np.sin(up_angle), np.cos(up_angle)], 1) * l1
            turn[hip] = up_angle - angle(a)
            turn[knee] = angle(d / far[:, None] * r[:, None] - k) - angle(lower)
            turn[low] = turn[knee] + flex
    wrap = lambda a: (a + np.pi) % (2 * np.pi) - np.pi
    local = {b: wrap(turn[b] - (turn[up[b]] if up[b] else 0)) for b in rig}
    return {"t": t * g["period"], "root": root, "pitch": local, "yaw": yaw, "worst": worst}


def about(axis, a):
    """Rotation matrices (n, 3, 3) about a coordinate axis."""
    c, s, m = np.cos(a), np.sin(a), np.zeros((len(a), 3, 3))
    i, j = (axis + 1) % 3, (axis + 2) % 3
    m[:, axis, axis] = 1
    m[:, i, i], m[:, j, j], m[:, i, j], m[:, j, i] = c, c, -s, s
    return m


def crawl(rig, g, limbs, keys=36):
    """The walk of a body with its legs out to the sides: the trunk swings from side to side, every leg is solved in space."""
    from scipy.spatial.transform import Rotation
    t = np.arange(keys) / keys
    w = 2 * np.pi * t
    J, up = {k: np.array(v[1], float) for k, v in rig.items()}, {k: v[0] for k, v in rig.items()}
    root = np.stack([0 * t, g["bob"] * np.cos(2 * w) - g["sink"]], 1)
    R, own = {}, {}
    for b in rig:                                                          # parents come first
        if b[:-1] in {x for _, bones in limbs for x in bones}:
            continue
        yaw, late, pitch = g["swing"].get(b, (0, 0, 0))
        own[b] = about(2, np.radians(yaw) * np.sin(w + late)) @ about(1, np.radians(pitch) * np.sin(2 * w + late))
        R[b] = R[up[b]] @ own[b] if up[b] else own[b]

    def place(b):
        if not up[b]:
            return J[b] + np.stack([root[:, 0], 0 * t, root[:, 1]], 1)
        return place(up[b]) + np.einsum("nij,j->ni", R[up[b]], J[b] - J[up[b]])

    def frame(d, side):
        """Axes along d with the second one towards `side`."""
        d = unit(d)
        s = unit(side - d * np.sum(side * d, -1, keepdims=True))
        return np.stack([d, s, np.cross(d, s)], -1)
    worst = 0
    for base, bones in limbs:
        limb = {"hoof": "fore", "toe": "hind", "mtoe": "mid"}[bones[-1]]
        for side in "LR":
            a, b, c = (x + side for x in bones)
            at = (g["phase"][limb] + (0 if side == "L" else .5)) % 1
            x, z, roll, _ = foot((t - at) % 1, g, g["duty"][limb])
            tip = np.array(rig[c][2], float)
            turn = about(1, roll)
            ankle = tip + np.stack([x, 0 * x, z], 1) - np.einsum("nij,j->ni", turn, tip - J[c])
            H = place(a)
            l1, l2 = np.linalg.norm(J[b] - J[a]), np.linalg.norm(J[c] - J[b])
            d = ankle - H
            far = np.linalg.norm(d, axis=1)
            worst = max(worst, float(np.max(far - (l1 + l2) * .999)))
            r = np.minimum(far, (l1 + l2) * .999)
            pole = unit((J[b] - J[a]) - (J[c] - J[a]) * ((J[b] - J[a]) @ (J[c] - J[a])) / ((J[c] - J[a]) @ (J[c] - J[a])))
            pole = np.tile(pole, (keys, 1))
            F = frame(d, pole)
            u = (l1 ** 2 + r ** 2 - l2 ** 2) / (2 * r)
            knee = F[..., 0] * u[:, None] + F[..., 1] * np.sqrt(np.maximum(l1 ** 2 - u ** 2, 0))[:, None]
            low = F[..., 0] * r[:, None] - knee
            for bone, new, old in ((a, knee, J[b] - J[a]), (b, low, J[c] - J[b])):
                R[bone] = frame(new, pole) @ np.swapaxes(frame(old[None], pole[:1]), 1, 2)
            R[c] = turn
            for bone in (a, b, c):
                own[bone] = np.swapaxes(R[up[bone]], 1, 2) @ R[bone]
    quat = {}
    for b, m in own.items():
        q = Rotation.from_matrix(m).as_quat()
        for i in range(1, keys):
            q[i] *= 1 if q[i] @ q[i - 1] >= 0 else -1
        quat[b] = q
    return {"t": t * g["period"], "root": root, "quat": quat, "worst": worst}


# ---- file ---------------------------------------------------------------------------------------------

def write_glb(path, rig, prims, images, clips, eye=(.012, .007, .005), tone=1.):
    """prims: dicts with v, n, f, uv or colour, joints, weights, material. Blender axes in, glTF axes out."""
    import json
    import struct
    doc = {"asset": {"version": "2.0", "generator": "GENESIS tools/blender/beasts.py"}, "scene": 0, "accessors": [], "bufferViews": [], "buffers": [{}],
           "extensionsUsed": ["KHR_materials_specular"]}
    body = bytearray()
    turn = lambda a: np.asarray(a)[..., [1, 2, 0]]

    def put(a, kind, target=None, bounds=False):
        a = np.ascontiguousarray(a)
        body.extend(b"\0" * (-len(body) % 4))
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(body), "byteLength": a.nbytes, **({"target": target} if target else {})})
        body.extend(a.tobytes())
        code = {"float32": 5126, "uint32": 5125, "uint8": 5121, "uint16": 5123}[a.dtype.name]
        doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": code, "count": len(a), "type": kind,
                                 **({"min": np.atleast_1d(a.min(0)).tolist(), "max": np.atleast_1d(a.max(0)).tolist()} if bounds else {})})
        return len(doc["accessors"]) - 1
    names = list(rig)
    at = {b: turn(np.array(rig[b][1], float)) for b in names}
    doc["nodes"] = [{"name": b, "translation": (at[b] - (at[rig[b][0]] if rig[b][0] else 0)).tolist(),
                     **({"children": c} if (c := [i for i, k in enumerate(names) if rig[k][0] == b]) else {})} for b in names]
    inverse = np.tile(np.eye(4, dtype=np.float32), (len(names), 1, 1))
    inverse[:, 3, :3] = [-at[b] for b in names]
    doc["images"], doc["textures"], doc["samplers"] = [], [], [{"wrapS": 10497, "wrapT": 10497, "magFilter": 9729, "minFilter": 9987}]
    where = {}
    for key, data in images.items():
        body.extend(b"\0" * (-len(body) % 4))
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(body), "byteLength": len(data)})
        body.extend(data)
        doc["images"].append({"name": key, "mimeType": "image/png", "bufferView": len(doc["bufferViews"]) - 1})
        doc["textures"].append({"source": len(doc["images"]) - 1, "sampler": 0})
        where[key] = {"index": len(doc["textures"]) - 1}
    doc["materials"] = [
        {"name": "skin", "pbrMetallicRoughness": {"baseColorTexture": where["colour"], "baseColorFactor": [tone, tone, tone, 1], "metallicRoughnessTexture": where["orm"], "metallicFactor": 0},
         "normalTexture": where["normal"], "occlusionTexture": where["orm"], "extensions": {"KHR_materials_specular": {"specularFactor": .45}}},
        {"name": "hair", "doubleSided": True, "pbrMetallicRoughness": {"roughnessFactor": .75, "metallicFactor": 0}, "extensions": {"KHR_materials_specular": {"specularFactor": .4}}},
        {"name": "eye", "pbrMetallicRoughness": {"baseColorFactor": [*eye, 1], "roughnessFactor": .08, "metallicFactor": 0}},
        {"name": "glow", "emissiveFactor": [1, 1, 1], "pbrMetallicRoughness": {"baseColorFactor": [1, 1, 1, 1], "roughnessFactor": 1, "metallicFactor": 0}}]
    out = []
    for p in prims:
        a = {"POSITION": put(turn(p["v"]).astype(np.float32), "VEC3", 34962, True), "NORMAL": put(turn(p["n"]).astype(np.float32), "VEC3", 34962),
             "JOINTS_0": put(p["joints"].astype(np.uint8), "VEC4", 34962), "WEIGHTS_0": put(p["weights"].astype(np.float32), "VEC4", 34962)}
        if "uv" in p:
            a["TEXCOORD_0"] = put(p["uv"].astype(np.float32), "VEC2", 34962)
        if "colour" in p:
            a["COLOR_0"] = put(p["colour"].astype(np.float32), "VEC3", 34962)
        out.append({"attributes": a, "indices": put(p["f"].astype(np.uint32).ravel(), "SCALAR", 34963), "material": p["material"]})
    doc["meshes"] = [{"name": path.stem, "primitives": out}]
    doc["skins"] = [{"joints": list(range(len(names))), "inverseBindMatrices": put(inverse, "MAT4"), "skeleton": 0}]
    doc["nodes"].append({"name": "body", "mesh": 0, "skin": 0})
    doc["scenes"] = [{"nodes": [0, len(names)]}]
    doc["animations"] = []
    for name, c in clips.items():
        close = lambda a: np.concatenate([a, a[:1]])
        time = put(np.append(c["t"], c["t"][1] * len(c["t"])).astype(np.float32), "SCALAR", bounds=True)
        channels, samplers = [], []

        def add(node, what, values, kind):
            samplers.append({"input": time, "output": put(close(values).astype(np.float32), kind), "interpolation": "LINEAR"})
            channels.append({"sampler": len(samplers) - 1, "target": {"node": node, "path": what}})
        move = np.zeros((len(c["t"]), 3))
        move[:, 2], move[:, 1] = c["root"][:, 0], c["root"][:, 1]
        add(0, "translation", at[names[0]] + move, "VEC3")
        for i, b in enumerate(names):
            if "quat" in c:
                add(i, "rotation", c["quat"][b][:, [1, 2, 0, 3]], "VEC4")
                continue
            a, y = c["pitch"][b] / 2, c["yaw"][b] / 2
            if np.ptp(a) + np.ptp(y) + abs(a[0]) < 1e-6:
                continue
            # pitch about glTF x, then yaw about y: q = yaw * pitch
            q = np.stack([np.cos(y) * np.sin(a), np.sin(y) * np.cos(a), -np.sin(y) * np.sin(a), np.cos(y) * np.cos(a)], 1)
            add(i, "rotation", q, "VEC4")
        doc["animations"].append({"name": name, "channels": channels, "samplers": samplers})
    doc["buffers"][0]["byteLength"] = len(body) + (-len(body) % 4)
    body.extend(b"\0" * (-len(body) % 4))
    text = json.dumps(doc, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    path.write_bytes(struct.pack("<4sIIII", b"glTF", 2, 28 + len(text) + len(body), len(text), 0x4E4F534A) + text + struct.pack("<II", len(body), 0x004E4942) + body)


FORE, HIND = ["scapula", "humerus", "radius", "cannon", "hoof"], ["femur", "tibia", "metatarsus", "toe"]
MID = ["mfemur", "mtibia", "mmetatarsus", "mtoe"]                        # the second of three pairs


TIPS = {"hoof": "foreTip", "toe": "hindTip", "mtoe": "midTip"}


def skeleton(joints, limbs=None):
    """joints: name -> (x, y, z), limbs once, with `foreTip` and `hindTip`. Returns name -> (parent, place, tip).
    limbs: (bone the limb hangs on, its bones from the body down), the limbs of a mammal by default."""
    limbs = limbs or (("chest", FORE), ("pelvis", HIND))
    parent = {"pelvis": None, "spine": "pelvis", "chest": "spine", "neck1": "chest", "neck2": "neck1", "neck3": "neck2", "head": "neck3", "tail1": "pelvis", "tail2": "tail1", "tail3": "tail2", "tail4": "tail3",
              "nose1": "head", "nose2": "nose1", "nose3": "nose2", "nose4": "nose3", "ear": "head"}
    limb = {b: ([base] + bones)[i] for base, bones in limbs for i, b in enumerate(bones)}
    for b in parent:
        while parent[b] and parent[b] not in joints:                       # a short neck has fewer bones
            parent[b] = parent[parent[b]]
    rig = {b: (p, joints[b], None) for b, p in parent.items() if b in joints and b != "ear"}
    for side, k in (("L", 1), ("R", -1)):
        for b in ([*limb] + (["ear"] if "ear" in joints else [])):
            up = limb.get(b, "head")
            tip = joints.get(TIPS.get(b))
            rig[b + side] = (up + side if up in limb else up, tuple(np.array(joints[b]) * [1, k, 1]), tuple(np.array(tip) * [1, k, 1]) if tip else None)
    return rig


class Body:
    def __init__(self, kind, rng):
        self.kind, self.rng, self.parts = kind, rng, kind["parts"]()
        self.rig = skeleton(kind["joints"], kind.get("limbs"))

    def near(self, v, soft=.02):
        """Share of every part at the points, and the place along it."""
        q = v.copy()
        q[:, 1] = np.abs(q[:, 1])
        found = [p.field(q)[:2] for p in self.parts]
        d = np.array([a for a, _ in found])
        w = np.exp(-(d - d.min(0)) / soft)
        w /= w.sum(0)
        return {p.name: (w[i], found[i][1]) for i, p in enumerate(self.parts)}

    def four(self, w):
        """The four strongest bones."""
        j = np.argsort(-w, 1)[:, :4]
        s = np.take_along_axis(w, j, 1)
        s[s < .02] = 0
        return np.where(s > 0, j, 0), s / s.sum(1, keepdims=True)

    def tied(self, n, share):
        """Weights of a part that hangs on named bones: {bone: share per vertex}."""
        w = np.zeros((n, len(self.rig)))
        for b, s in share.items():
            w[:, list(self.rig).index(b)] = s
        return w


def join(meshes):
    """[(v, f, ...)] -> one mesh; further per-vertex arrays are joined too."""
    at = np.cumsum([0] + [len(m[0]) for m in meshes])
    return [np.concatenate([m[0] for m in meshes]), np.concatenate([m[1] + a for m, a in zip(meshes, at)]), *(np.concatenate([m[i] for m in meshes]) for i in range(2, len(meshes[0])))]


def make(name, kind, out, size, faces):
    import json
    import bpy
    import bmesh                                                           # comes with bpy, so after it
    from scipy.ndimage import distance_transform_edt
    rng = np.random.default_rng(kind.get("seed", 3))
    B = Body(kind, rng)
    base, f = contour(B.parts, kind["cell"])
    base = settle(B.parts, base)
    n = normals(base, f)
    paint = kind["paint"](B, base, n, rng)
    keys = list(paint)
    fine_f, fine = finer(base, f, [base, *paint.values()])
    v = fine[0]
    n = normals(v, fine_f)
    look = dict(zip(keys, fine[1:]))
    colour, rough = kind["coat"](look, v, n)
    if "relief" in kind:
        v = v + n * kind["relief"](look, v, n)[:, None]
    high = [(v, fine_f, colour, rough)]
    macro = kind.get("macro")                                              # parts of the skin a lens comes close to: {"where": share 0..1 of points, "scale", "rounds", "relief"}
    if macro:
        near = macro["where"](fine[0])[fine_f].max(1) > 0
        high[0] = (v, fine_f[~near], colour, rough)
        used, ids = np.unique(fine_f[near], return_inverse=True)
        mf, mv = ids.reshape(-1, 3), [x[used] for x in fine]
        for _ in range(macro["rounds"]):
            mf, mv = finer(mv[0], mf, mv)
        at = settle(B.parts, mv[0], 1)
        n = normals(at, mf)
        look = dict(zip(keys, mv[1:]))
        c, r = kind["coat"](look, at, n)
        lift, c, r = macro["relief"](at, n, c, r, macro["where"](at))
        high.insert(0, (at + n * (kind["relief"](look, at, n) + lift)[:, None], mf, c, r))
    low = []
    for part in kind["sheets"](False):
        high.append(part[:4])
    for part in kind["sheets"](True):
        low.append((part[0], part[1], B.tied(len(part[0]), part[4])))

    bpy.ops.wm.read_factory_settings(use_empty=True)
    S = bpy.context.scene

    def blender(label, v, f):
        m = bpy.data.meshes.new(label)
        m.vertices.add(len(v)); m.vertices.foreach_set("co", np.asarray(v, np.float32).ravel())
        m.loops.add(f.size); m.loops.foreach_set("vertex_index", f.astype(np.int32).ravel())
        m.polygons.add(len(f)); m.polygons.foreach_set("loop_start", np.arange(len(f), dtype=np.int32) * 3)
        m.update(); m.validate()
        m.shade_smooth()
        o = bpy.data.objects.new(label, m)
        S.collection.objects.link(o)
        return o

    def alone(o):
        for x in bpy.data.objects:
            x.select_set(False)
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
    o = blender("cut", base, f)
    alone(o)
    mod = o.modifiers.new("d", "DECIMATE")
    mod.ratio = faces / len(f)
    if macro:                                                              # what the lens sees keeps its corners
        keep = macro["where"](base)
        g = o.vertex_groups.new(name="far")
        for i, w in enumerate(keep):
            g.add([i], float(1 - .9 * w), "REPLACE")
        mod.vertex_group, mod.vertex_group_factor = "far", macro.get("keep", 40)
    bpy.ops.object.modifier_apply(modifier="d")
    lv = np.empty(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get("co", lv)
    lf = np.empty(len(o.data.loops), np.int32); o.data.loops.foreach_get("vertex_index", lf)
    lv, lf = lv.reshape(-1, 3).astype(float), lf.reshape(-1, 3)
    bpy.data.objects.remove(o)
    lv, lf, lw = join([(lv, lf, skin(B.parts, list(B.rig), lv, kind.get("soft", .03))), *low])
    hv = np.concatenate([h[0] for h in high])
    body_faces = len(lf) - sum(len(p[1]) for p in low)
    L = blender("low", lv, lf)
    alone(L)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=np.radians(60), island_margin=.003, area_weight=.2)
    bpy.ops.object.mode_set(mode="OBJECT")
    if "cuts" in kind:                                                     # a long body is cut across, or its flank alone sets the scale of the picture
        uv = np.empty(len(L.data.loops) * 2, np.float32); L.data.uv_layers.active.data.foreach_get("uv", uv)
        uv = uv.reshape(-1, 3, 2) + np.floor(lv[lf].mean(1)[:, 0] / kind["cuts"])[:, None, None] * [3, 0]
        close = np.zeros(len(lf), bool)
        if macro:
            close = macro["where"](lv[lf].mean(1)) > .5
            uv = uv + close[:, None, None] * [0, 9]
        L.data.uv_layers.active.data.foreach_set("uv", uv.astype(np.float32).ravel())
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.select_all(action="SELECT")
        bpy.ops.uv.average_islands_scale()
        if macro:
            bpy.ops.object.mode_set(mode="OBJECT")
            uv = np.empty(len(L.data.loops) * 2, np.float32); L.data.uv_layers.active.data.foreach_get("uv", uv)
            uv = uv.reshape(-1, 3, 2) * np.where(close, macro["scale"], 1.)[:, None, None]
            L.data.uv_layers.active.data.foreach_set("uv", uv.astype(np.float32).ravel())
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.select_all(action="SELECT")
        bpy.ops.uv.pack_islands(rotate=True, rotate_method="ANY", margin_method="FRACTION", margin=.0012, shape_method="CONCAVE")
        bpy.ops.object.mode_set(mode="OBJECT")

    mat = bpy.data.materials.new("high")
    fine = []
    for label, group in (("body", high[:1 + bool(macro)]), ("sheets", high[1 + bool(macro):])):      # apart, or rays from the ear hit the neck
        if not group:
            continue
        pv, pf, pc, pr = join(group)
        o = blender(label, pv, pf)
        o.data.materials.append(mat)
        o.data.color_attributes.new("Col", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.c_[pc, pr].astype(np.float32).ravel())
        fine.append(o)
    mat.use_nodes = True
    T = mat.node_tree
    bsdf = T.nodes["Principled BSDF"]
    att = T.nodes.new("ShaderNodeVertexColor"); att.layer_name = "Col"
    T.links.new(att.outputs[0], bsdf.inputs["Emission Color"]); bsdf.inputs["Emission Strength"].default_value = 1
    T.links.new(att.outputs[1], bsdf.inputs["Roughness"])
    kind["bump"](T, bsdf)
    lowmat = bpy.data.materials.new("low"); L.data.materials.append(lowmat)
    coarse = []
    for sheets in (False, True)[:len(fine)]:
        c = L.copy(); c.data = L.data.copy(); S.collection.objects.link(c)
        b = bmesh.new(); b.from_mesh(c.data); b.faces.ensure_lookup_table()
        bmesh.ops.delete(b, geom=[q for q in b.faces if (q.index >= body_faces) != sheets], context="FACES")
        b.to_mesh(c.data); b.free()
        coarse.append(c)
    lowmat.use_nodes = True
    target = lowmat.node_tree.nodes.new("ShaderNodeTexImage")
    lowmat.node_tree.nodes.active = target
    S.render.engine = "CYCLES"
    S.render.bake.use_selected_to_active = True
    S.render.bake.cage_extrusion = kind["cage"]
    S.render.bake.max_ray_distance = kind["cage"] * 2.2
    S.render.bake.margin = 0
    maps, hits = {}, []
    for what, samples in (("EMIT", 4), ("ROUGHNESS", 2), ("NORMAL", 4), ("AO", 24)):
        S.cycles.samples = samples
        S.world = S.world or bpy.data.worlds.new("w")
        S.world.light_settings.distance = kind["cage"] * 25
        whole = np.zeros((size, size, 3), np.float32)
        for o, c in zip(fine, coarse):
            for x in bpy.data.objects:
                x.hide_render = x not in (o, c)
            img = bpy.data.images.new(what, size, size, float_buffer=True, is_data=True, alpha=True)
            img.generated_color = (0, 0, 0, 0)
            target.image = img
            alone(c); o.select_set(True); bpy.context.view_layer.objects.active = c
            bpy.ops.object.bake(type=what)
            a = np.empty(size * size * 4, np.float32); img.pixels.foreach_get(a)
            a = a.reshape(size, size, 4)[::-1]
            if what == "EMIT":                                             # a bake of normals also fills the empty part of its picture
                hits.append((a[..., 3] > .5) & (a[..., :3].sum(-1) > 0))   # some meshes come back with a full alpha; no paint is quite black
            hit = hits[coarse.index(c)]
            whole[hit] = a[..., :3][hit]
        if what == "EMIT":                                                 # texels no ray reached take the nearest colour
            hole = distance_transform_edt(whole.sum(-1) <= 0, return_distances=False, return_indices=True)
        maps[what] = whole[hole[0], hole[1]]
    from PIL import Image
    import io

    def png(a):
        s = io.BytesIO()
        Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(s, "PNG", compress_level=3)
        return s.getvalue()
    e = maps["EMIT"]
    srgb = np.where(e < .0031308, e * 12.92, 1.055 * np.clip(e, 1e-6, None) ** (1 / 2.4) - .055)
    images = {"colour": png(srgb), "normal": png(maps["NORMAL"]), "orm": png(np.stack([maps["AO"][..., 0], maps["ROUGHNESS"][..., 0], 0 * e[..., 0]], -1))}

    uv = np.empty(len(L.data.loops) * 2, np.float32); L.data.uv_layers.active.data.foreach_get("uv", uv)
    uv = uv.reshape(-1, 2) * [1, -1] + [0, 1]
    corner = np.empty(len(L.data.loops), np.int32); L.data.loops.foreach_get("vertex_index", corner)
    key, first, inv = np.unique(np.c_[corner, np.round(uv * 65535)], axis=0, return_index=True, return_inverse=True)
    j, w = B.four(lw)
    ln = normals(lv, lf)
    i = corner[first]
    prims = [{"v": lv[i], "n": ln[i], "uv": uv[first], "f": inv.reshape(-1, 3), "joints": j[i], "weights": w[i], "material": 0}]
    tufts = []
    for hv_, hn_, hc_, hf_, tie in kind["hairs"](rng):
        tufts.append((hv_, hf_, hn_, hc_, B.tied(len(hv_), tie) if isinstance(tie, dict) else skin(B.parts, list(B.rig), tie)))
    if tufts:
        v_, f_, n_, c_, w_ = join(tufts)
        j, w = B.four(w_)
        prims.append({"v": v_, "n": n_, "colour": c_, "f": f_, "joints": j, "weights": w, "material": 1})
    balls = []
    for c, r in kind["eyes"]:
        for k in (1, -1):
            ev, ef, _ = tube_mesh([[c[0] + r * u, k * c[1], c[2], max(r * np.sqrt(1 - u * u), 1e-4)] for u in np.linspace(-.999, .999, 9)], 14, r / 3)
            balls.append((ev, ef, B.tied(len(ev), {"head": 1.})))
    v_, f_, w_ = join(balls)
    j, w = B.four(w_)
    prims.append({"v": v_, "n": normals(v_, f_), "f": f_, "joints": j, "weights": w, "material": 2})
    g = kind["gait"]
    clip = crawl(B.rig, g, kind["limbs"]) if "swing" in g else walk(B.rig, g)
    write_glb(out / f"{name}.glb", B.rig, prims, images, {"Walk": clip}, kind.get("eye", (.012, .007, .005)), kind.get("tone", 1.))
    facts = {"speed": round(float(g["stride"] / g["period"]), 3), "ground": 0, "top": round(float(max(hv[:, 2].max(), v_[:, 2].max())), 3), "long": round(float(np.ptp(hv[:, 0])), 3), **kind["facts"]}
    (out / f"{name}.json").write_text(json.dumps(facts, ensure_ascii=False, indent=1), encoding="utf-8")
    print(name, facts, "faces", sum(len(p["f"]) for p in prims), "leg short of the ground by", round(clip["worst"], 4))


def pack(path, tool):
    """The site's form of a model: quantised, meshopt, WebP pictures."""
    import subprocess
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "examples"))
    from coats import webp
    run = ["node", tool] if tool.endswith(".js") else [tool]
    small = path.with_suffix(".small.glb")
    subprocess.run([*run, "-i", path, "-o", small, "-cc", "-kn", "-km"], check=True)
    path.write_bytes(webp(small.read_bytes(), 84))
    small.unlink()


def main():
    from beast_kinds import KINDS
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--kin", type=Path, help="a finished atlas folder: make the computed animals of its planets instead (beast_kin.py)")
    ap.add_argument("--only")
    ap.add_argument("--gltfpack", help="also pack the models for the site: the gltfpack program or its cli.js")
    ap.add_argument("--size", type=int, default=2048)
    ap.add_argument("--faces", type=int, default=20000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    if a.kin:
        from beast_kin import kin
        KINDS = kin(a.kin)
    for name, kind in KINDS.items():
        if a.only in (None, name):
            make(name, kind, a.out, a.size, a.faces)
            if a.gltfpack:
                pack(a.out / f"{name}.glb", a.gltfpack)


if __name__ == "__main__":
    main()
