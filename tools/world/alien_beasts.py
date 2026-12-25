"""Bodies of the invented systems of the site (examples/site/alien): animals and what stands instead of plants.

    pip install numpy scipy pillow
    python3 tools/world/alien_beasts.py OUT [--only aera.drifter] [--size 1024]
    node tools/world/herd.mjs --apart examples/world/animals OUT/*.glb

Nobody computed or saw these bodies: they are drawn here to fit the numbers of their planet (docs/alien-systems.md says which number
asks for what). A body is a set of grids (tubes, turned profiles), each painted in its own rectangle of one picture, so nothing is baked.
Metres; x forward, y left, z up; the ground is z = 0. Clips: Walk keeps the feet still at the speed in SPEED, Fly and Glide are for the
air, Idle for all other moments (examples/world/Herd.h).
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import io
import sys
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "blender"))
from beasts import write_glb  # noqa: E402

TAU = 2 * np.pi
KEYS = 24
A = np.array


def unit(v):
    return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = np.asarray(t)[..., None]
    return np.asarray(a, float) * (1 - t) + np.asarray(b, float) * t


# ---- turns: quaternions x y z w

def about(axis, a):
    a = np.atleast_1d(np.asarray(a, float))
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    return np.concatenate([axis * np.sin(a / 2)[:, None], np.cos(a / 2)[:, None]], 1)


def times(a, b):
    x, y, z, w = np.moveaxis(a, -1, 0)
    X, Y, Z, W = np.moveaxis(b, -1, 0)
    return np.stack([w * X + x * W + y * Z - z * Y, w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W, w * W - x * X - y * Y - z * Z], -1)


def back(q):
    return q * A([-1, -1, -1, 1])


def between(a, b):
    """The shortest turn from direction a to directions b."""
    a, b = np.broadcast_to(unit(np.asarray(a, float)), np.shape(b)), unit(np.asarray(b, float))
    return unit(np.concatenate([np.cross(a, b), 1 + (a * b).sum(-1, keepdims=True)], -1))


# ---- patterns; all of them run on without a seam

def noise(shape, rng, cells=6, fall=1.6, wide=1.):
    """-1..1 or so. cells: lumps across the picture; wide: how many times longer they are along the height."""
    f = np.fft.rfft2(rng.standard_normal(shape))
    y, x = np.fft.fftfreq(shape[0])[:, None] * shape[0] * wide, np.fft.rfftfreq(shape[1])[None] * shape[1]
    r = np.hypot(x, y)
    n = np.fft.irfft2(f * np.where(r < .5, 0, (1 + (r / cells) ** 2) ** (-(fall + 1) / 2)), shape)
    return n / (n.std() * 2.2)


def cells(shape, rng, n, stretch=1.):
    """Distances to the nearest and the second nearest of n points and the number of the nearest."""
    p = rng.random((n, 2)) * A([1, stretch])
    q = np.concatenate([p + A([i, j * stretch]) for i in (-1, 0, 1) for j in (-1, 0, 1)])
    y, x = np.mgrid[:shape[0], :shape[1]]
    d, k = cKDTree(q).query(np.stack([(y + .5) / shape[0], (x + .5) / shape[1] * stretch], -1).reshape(-1, 2), k=2)
    return d[:, 0].reshape(shape), d[:, 1].reshape(shape), (k[:, 0] % n).reshape(shape)


class Skin:
    """The surface limbs grow out of: grids as Body.grid() takes them, looked up by the nearest of many points."""

    def __init__(self, *grids):
        self.p, self.n = (np.concatenate(a) for a in zip(*(self.points(P) for P in grids)))
        self.tree = cKDTree(self.p)

    @staticmethod
    def points(P, fine=6):
        r, c = P.shape[:2]
        at = lambda n: (lambda x: (np.minimum(x.astype(int), n - 2), x - np.minimum(x.astype(int), n - 2)))(np.linspace(0, n - 1, (n - 1) * fine + 1))
        (i, f), (j, g) = at(r), at(c)
        f, g = f[:, None, None], g[None, :, None]
        Q = (P[i][:, j] * (1 - g) + P[i][:, j + 1] * g) * (1 - f) + (P[i + 1][:, j] * (1 - g) + P[i + 1][:, j + 1] * g) * f
        n = np.cross(np.gradient(Q, axis=0), np.gradient(Q, axis=1)).reshape(-1, 3)
        some = np.linalg.norm(n, axis=1) > 1e-12
        return Q.reshape(-1, 3)[some], unit(n[some])

    def near(self, x):
        """The nearest place of the skin, its normal, and how far outside x is."""
        k = self.tree.query(x)[1]
        return self.p[k], self.n[k], ((x - self.p[k]) * self.n[k]).sum(-1)

    def sprout(self, G, wide, rows=9):
        """A limb (rows x columns x 3) whose root lies in this body, let into it: what is inside is dropped, and round the way out the limb
        spreads over the skin in a hollow curve `wide` metres long, with its edge just under it. Gives the grid, the row of the old one at
        every point, and by row how much of it hangs on the limb and not on the body."""
        r, c = G.shape[:2]
        x = np.linspace(0, r - 1, (r - 1) * 8 + 1)
        i = np.minimum(x.astype(int), r - 2)
        fine = G[i] * (1 - (x - i))[:, None, None] + G[i + 1] * (x - i)[:, None, None]
        way = np.concatenate([np.zeros((1, c)), np.cumsum(np.linalg.norm(np.diff(fine, axis=0), axis=-1), 0)])
        away = self.near(fine)[2]
        cross, clear, ring, end = np.zeros(c), np.zeros(c), np.zeros((c, 3)), np.zeros((c, 3))
        corner = np.zeros((c, 3))
        for j in range(c - 1):
            o = int(np.argmax(away[:, j] > 0))
            e = min(int(np.searchsorted(way[:, j], way[o, j] + wide)), len(x) - 1)
            cross[j], clear[j], end[j] = x[o], x[e], fine[e, j]
            corner[j], n, _ = self.near(fine[o, j])
            to = corner[j] - fine[o].mean(0)
            q, n, _ = self.near(corner[j] + unit(to - n * (to @ n)) * wide)
            ring[j] = q - n * wide * .04
        for a in (cross, clear, ring, end, corner):
            a[-1] = a[0]
        whole = min(int(np.ceil(clear.max())) + 3, r - 2)           # from here on the rows are the old ones
        t = np.linspace(0, 1, rows)[:, None]
        root = (1 - t)[..., None] ** 2 * ring + 2 * (t * (1 - t))[..., None] * corner + t[..., None] ** 2 * end
        n = whole - int(np.floor(clear.min())) + 1
        row = clear + (whole - clear) * np.linspace(0, 1, n + 1)[1:, None]
        i = np.minimum(row.astype(int), r - 2)
        f = (row - i)[..., None]
        j = np.arange(c)[None]
        rest = G[i, j] * (1 - f) + G[i + 1, j] * f
        old = np.repeat(np.arange(whole + 1, r, dtype=float)[:, None], c, 1)
        return np.concatenate([root, rest, G[whole + 1:]]), np.concatenate([clear * t, row, old]), np.concatenate([smooth(0, 1.15, t[:, 0]), np.ones(len(rest) + len(old))])


class Body:
    def __init__(self, seed):
        self.rng, self.parts, self.paints = np.random.default_rng(seed), [], {}
        self.rig, self.clips = {"root": (None, (0, 0, 0))}, {}

    def paint(self, name, w, h, f):
        """f(u along, v round, noise) gives colour (sRGB), height in pixels of the picture, roughness and, if it glows of itself at night, how much."""
        self.paints[name] = (w, h, f)

    def bone(self, name, at, parent="root"):
        self.rig[name] = (parent, tuple(float(x) for x in at))
        return name

    def chain(self, name, path, n, parent="root"):
        """n bones along a path; gives their names."""
        s, out = np.linspace(0, 1, n, endpoint=False), []
        for i, u in enumerate(s):
            parent = self.bone(f"{name}{i}", along(path, u), parent)
            out.append(parent)
        return out

    def grid(self, P, paint, bones, weights, u=(0, 1), v=(0, 1), closed=True):
        """P: rows x columns x 3, outside to the right of the way; bones: names, weights: rows x columns x bones or rows x bones."""
        P = np.asarray(P, float)
        r, c = P.shape[:2]
        dv = (np.roll(P[:, :-1], -1, 1) - np.roll(P[:, :-1], 1, 1)) if closed else np.gradient(P, axis=1)
        if closed:
            dv = np.concatenate([dv, dv[:, :1]], 1)
        du = np.gradient(P, axis=0)
        n = np.cross(du, dv)
        size = np.linalg.norm(n, axis=-1)
        for i, j in ((0, 1), (-1, -2)):                      # a pole looks along its neighbours' mean
            if size[i].max() < size[j].max() * 1e-3 + 1e-12:
                n[i] = unit(n[j]).mean(0)
        n = unit(n)
        w = np.asarray(weights, float)
        if w.ndim == 2:
            w = np.repeat(w[:, None], c, 1)
        order = np.argsort(-w, -1)[..., :4]
        k = np.take_along_axis(w, order, -1)
        if k.shape[-1] < 4:
            pad = 4 - k.shape[-1]
            k, order = np.concatenate([k, np.zeros((r, c, pad))], -1), np.concatenate([order, np.zeros((r, c, pad), int)], -1)
        names = list(self.rig)
        ids = A([names.index(b) for b in bones])
        U, V = np.meshgrid(np.linspace(*u, r), np.linspace(*v, c), indexing="ij") if isinstance(u, tuple) else (u, np.repeat(np.linspace(*v, c)[None], r, 0))
        self.last = P
        a = (np.arange(r - 1)[:, None] * c + np.arange(c - 1)[None]).ravel()
        f = np.concatenate([np.stack([a, a + c, a + 1], 1), np.stack([a + 1, a + c, a + c + 1], 1)])
        p = P.reshape(-1, 3)
        area = np.linalg.norm(np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]), axis=1)
        self.parts.append(dict(v=p, n=n.reshape(-1, 3), f=f[area > 1e-10], uv=np.stack([U, V], -1).reshape(-1, 2), paint=paint, joints=ids[order].reshape(-1, 4), weights=(k / k.sum(-1, keepdims=True)).reshape(-1, 4)))

    def tube(self, path, radius, paint, bones, weights=None, sides=10, up=(0, 0, 1), u=(0, 1), v=(0, 1), shape=None, out=None):
        """radius: one, per row, or rows x 2 (across, along `up`); shape(u, angle): multiplies it. out: (Skin, bone, width): the tube grows out of that skin."""
        P = np.asarray(path, float)
        t = unit(np.gradient(P, axis=0))
        side = np.cross(t[0], up)
        side = unit(side if np.linalg.norm(side) > .05 else np.cross(t[0], (1, .3, 0)))
        S = [side]
        for i in range(1, len(P)):
            q = S[-1] - t[i] * (S[-1] @ t[i])
            S.append(unit(q))
        S = A(S)
        N = np.cross(S, t)
        r = np.broadcast_to(np.asarray(radius, float).reshape(-1, 1) if np.ndim(radius) < 2 else radius, (len(P), 2)) if np.ndim(radius) else np.full((len(P), 2), radius)
        a = -np.linspace(0, TAU, sides + 1)
        k = np.ones((len(P), sides + 1)) if shape is None else shape(np.linspace(0, 1, len(P))[:, None], -a[None])
        G = P[:, None] + S[:, None] * (np.cos(a)[None] * r[:, :1] * k)[..., None] + N[:, None] * (np.sin(a)[None] * r[:, 1:] * k)[..., None]
        w = np.ones((len(P), 1)) if weights is None else np.asarray(weights, float)
        if out is not None:
            skin, bone, wide = out
            G, row, own = skin.sprout(G, wide)
            i = np.minimum(row.astype(int), len(P) - 2)
            f = (row - i)[..., None]
            w, bones, u = np.concatenate([(w[i] * (1 - f) + w[i + 1] * f) * own[:, None, None], np.broadcast_to(1 - own[:, None, None], (*row.shape, 1))], -1), [*bones, bone], (u[0] + (u[1] - u[0]) * row / (len(P) - 1))[:, ::-1]
        self.grid(G[:, ::-1], paint, bones, w[:, ::-1] if w.ndim == 3 else w, u, v[::-1])         # round the other way: grid() wants the outside to the right, else the wall behind shows

    def turned(self, profile, paint, bones, weights=None, sides=32, at=(0, 0, 0), shape=None, fine=1, u=(0, 1), v=(0, 1), lean=None):
        """A profile (radius, height) from the top down, turned about the vertical; shape(u, angle): multiplies the radius."""
        p = np.asarray(profile, float)
        if fine > 1:
            p = curve(p, (len(p) - 1) * fine + 1)
        a = np.linspace(0, TAU, sides + 1)
        k = np.ones((len(p), sides + 1)) if shape is None else shape(np.linspace(0, 1, len(p))[:, None], a[None])
        r = np.maximum(p[:, :1], 0) * k
        G = np.stack([r * np.cos(a), r * np.sin(a), np.repeat(p[:, 1:2], sides + 1, 1)], -1)
        if lean is not None:
            G = G @ np.asarray(lean).T
        self.grid(G + A(at), paint, bones, np.ones((len(p), 1)) if weights is None else weights, u, v)

    def pad(self, at, out, r, high, paint, bone, toes=3, sides=24, fine=2):
        """A closed foot round the joint `at`: an instep that swells out of the shank, a flat sole on the ground and toes, the middle one outwards."""
        a = np.arctan2(out[1], out[0])
        lobe = lambda u, t: 1 + (.30 * np.cos((t - a) * toes) + .10 * np.cos(t - a)) * smooth(.25, .8, u)
        self.turned([(.001, high), (r * .36, high * .93), (r * .46, high * .62), (r * .74, high * .30), (r, high * .12), (r * .97, high * .02), (r * .8, 0), (.001, 0)], paint, [bone], sides=sides, fine=fine, at=(*A(at)[:2], 0), u=(.86, 1), shape=lobe)

    def clip(self, name, seconds, turns, root=None):
        """turns: bone -> KEYS quaternions."""
        still = np.tile(A([0, 0, 0, 1.]), (KEYS, 1))
        self.clips[name] = dict(t=np.arange(KEYS) / KEYS * seconds, root=np.zeros((KEYS, 2)) if root is None else root, quat={b: turns.get(b, still) for b in self.rig})

    def legs(self, legs, speed, seconds, duty=.6, lift=.1, bob=.0, tilt=None):
        """A walk of any number of legs. legs: (upper, lower, foot, phase) by bone names; the feet stand while they are down."""
        t = np.arange(KEYS) / KEYS
        body = np.stack([np.zeros(KEYS), bob * np.cos(2 * TAU * t)], 1)
        turns, way = {}, speed * seconds * duty
        at = lambda b: A(self.rig[b][1])
        for upper, lower, foot, phase in legs:
            H, K, F = at(upper), at(lower), at(foot)
            p = (t + phase) % 1
            down = p < duty
            s = np.where(down, p / duty, (p - duty) / (1 - duty))
            x = np.where(down, .5 - s, -.5 + s * s * (3 - 2 * s)) * way
            z = np.where(down, 0, np.sin(np.pi * s)) * lift
            goal = F + np.stack([x, 0 * x, z - body[:, 1]], 1)
            a, b, d = np.linalg.norm(K - H), np.linalg.norm(F - K), goal - H
            l = np.clip(np.linalg.norm(d, axis=1), abs(a - b) * 1.02, (a + b) * .999)
            d = unit(d)
            pole = (K - H) - d * ((K - H) @ d.T)[:, None]
            c = (a * a + l * l - b * b) / (2 * a * l)
            knee = H + d * (a * c)[:, None] + unit(pole) * (a * np.sqrt(np.maximum(0, 1 - c * c)))[:, None]
            q1 = between(K - H, knee - H)
            q2 = between(F - K, H + d * l[:, None] - knee)
            turns[upper], turns[lower], turns[foot] = q1, times(back(q1), q2), back(q2)
        for b, q in (tilt or {}).items():
            turns[b] = q
        self.clip("Walk", seconds, turns, body)

    # ---- the file
    def write(self, path, size):
        place, x, y, row = {}, 0, 0, 0
        for n, (w, h, f) in sorted(self.paints.items(), key=lambda i: -i[1][1]):
            w, h = int(w * size), int(h * size)
            if x + w > size:
                x, y, row = 0, y + row, 0
            place[n] = (x, y, w, h)
            x, row = x + w, max(row, h)
        assert y + row <= size, f"{path.stem}: the pictures take {y + row} of {size}"
        colour, high, rough, glow = np.full((size, size, 3), .5), np.zeros((size, size)), np.full((size, size), .8), np.zeros((size, size))
        nx, ny = np.zeros((size, size)), np.zeros((size, size))
        for n, (x, y, w, h) in place.items():                # along the body down the rectangle, round it to the right
            m = 4
            v, u = np.meshgrid((np.arange(w - 2 * m) + .5) / (w - 2 * m), (np.arange(h - 2 * m) + .5) / (h - 2 * m))
            c, H, R, *own = self.paints[n][2](u, v, lambda cells=6, fall=1.6, wide=1.: noise(u.shape, self.rng, cells, fall, wide))
            pad = lambda a, mode="wrap": np.pad(np.pad(np.broadcast_to(a, u.shape + np.shape(a)[2:]), ((m, m), (0, 0)) + ((0, 0),) * (np.ndim(a) - 2), mode="edge"), ((0, 0), (m, m)) + ((0, 0),) * (np.ndim(a) - 2), mode=mode)
            box = np.s_[y:y + h, x:x + w]
            H = pad(np.broadcast_to(np.asarray(H, float), u.shape))
            colour[box], high[box], rough[box] = pad(c), H, pad(np.broadcast_to(np.asarray(R, float), u.shape))
            ny[box], nx[box] = np.gradient(H)
            if own:
                glow[box] = pad(np.broadcast_to(np.asarray(own[0], float), u.shape))
        normal = unit(np.stack([-nx, ny, np.ones_like(nx)], -1)) * .5 + .5
        wide = high.copy()                                   # hollows are darker: height against its neighbourhood
        for axis in (0, 1):
            wide = sum(np.roll(wide, k, axis) for k in range(-6, 7)) / 13
        ao = np.clip(1 + (high - wide) * .16, .35, 1)
        orm = np.stack([ao, rough, glow], -1)
        image = lambda a: (lambda b: (Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(b, "PNG", compress_level=1), b.getvalue())[1])(io.BytesIO())
        prim, base = dict(v=[], n=[], f=[], uv=[], joints=[], weights=[]), 0
        for p in self.parts:
            x, y, w, h = place[p["paint"]]
            m = 4
            uv = np.stack([x + m + p["uv"][:, 1] * (w - 2 * m), y + m + p["uv"][:, 0] * (h - 2 * m)], 1) / size
            for k, a in dict(p, uv=uv, f=p["f"] + base).items():
                if k in prim:
                    prim[k].append(a)
            base += len(p["v"])
        prim = {k: np.concatenate(a) for k, a in prim.items()}
        prim["material"] = 0
        assert len(self.rig) <= 64, f"{path.stem}: {len(self.rig)} bones"
        write_glb(path, self.rig, [prim], {"colour": image(colour), "normal": image(normal), "orm": image(orm)}, self.clips)
        lo, hi = prim["v"].min(0), prim["v"].max(0)
        print(f"{path.stem}: {len(prim['f'])} triangles, {len(self.rig)} bones, {hi[0] - lo[0]:.2f} x {hi[1] - lo[1]:.2f} x {hi[2] - lo[2]:.2f} m, lowest {lo[2]:.2f}")


def along(path, u):
    path = np.asarray(path, float)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
    return np.stack([np.interp(np.asarray(u) * s[-1], s, path[:, i]) for i in range(path.shape[1])], -1)


def curve(nodes, n):
    """Catmull-Rom through the nodes, n points."""
    p = np.asarray(nodes, float)
    q = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]])
    x = np.linspace(0, len(p) - 1, n)
    i = np.minimum(x.astype(int), len(p) - 2)
    t = (x - i)[:, None]
    a, b, c, d = q[i], q[i + 1], q[i + 2], q[i + 3]
    return .5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)


def chained(rows, bones):
    """Weights of a chain of bones along the rows: each point hangs between two neighbours."""
    x = np.clip(np.linspace(0, bones, rows) - .5, 0, bones - 1)
    i = np.minimum(x.astype(int), max(bones - 2, 0))
    w = np.zeros((rows, bones))
    w[np.arange(rows), i] = 1 - (x - i)
    if bones > 1:
        w[np.arange(rows), i + 1] = x - i
    return w


def sway(k, amp, wave=0., axis=(0, 1, 0), turns=1):
    t = np.arange(KEYS) / KEYS * TAU * turns
    return about(axis, amp * np.sin(t - wave * k))


def swell(profile_top, r, bottom):
    """Half a ball's worth of nodes between two heights."""
    a = np.linspace(0, np.pi, 13)
    return np.stack([r * np.sin(a), (profile_top + bottom) / 2 + (profile_top - bottom) / 2 * np.cos(a)], 1)


# ---- Aera: thick air (2.2 bar) and .58 g. Hydrogen lifts 2.4 kg a cubic metre there.

def drifter(b):
    """A grazer that never lands: a bladder of hydrogen, a skirt that steers, eight arms that comb the ground cover."""
    def skin(u, v, n):
        rib = np.abs(np.sin(v * TAU * 8))
        vein = smooth(.10, .0, np.abs(n(9, 1.8))) * .7
        c = mix((.93, .80, .66), (.80, .42, .36), smooth(.35, .95, u + .12 * n(5)))
        c = mix(c, (.98, .93, .82), smooth(.75, 1, rib) * .55)
        c = mix(c, (.55, .20, .27), vein * smooth(.1, .6, u))
        c = mix(c, (.33, .13, .22), smooth(.82, .97, u))
        spots = smooth(.35, .8, n(24, 2)) * smooth(.5, .15, u)
        return mix(c, (.62, .35, .30), spots * .6), rib * 5 + vein * 2 + n(40) * .6, .42 + .2 * smooth(.5, 1, u)

    def arm(u, v, n):
        ring = np.abs(np.sin(u * 60))
        return mix(mix((.45, .16, .24), (.93, .62, .45), u), (.98, .85, .65), ring ** 6 * .6) * (1 + .1 * n(12))[..., None], ring * 2, .5
    b.paint("skin", 1, .62, skin)
    b.paint("arm", .25, .36, arm)
    b.bone("bag", (0, 0, 3.2))
    prof = [(.001, 6.5), (.62, 6.40), (1.25, 6.0), (1.66, 5.3), (1.72, 4.6), (1.45, 3.8), (.98, 3.15), (.62, 2.75), (.50, 2.50), (.66, 2.32), (.74, 2.22), (.55, 2.24), (.30, 2.35), (.001, 2.42)]
    b.turned(prof, "skin", ["bag"], sides=64, fine=4, shape=lambda u, a: 1 - .055 * (1 - np.abs(np.sin(a * 8))) * smooth(0, .15, u) * smooth(.85, .5, u) + .10 * np.sin(a * 8) * smooth(.62, .8, u))
    bag = Skin(b.last)
    fly, glide = {"bag": sway(0, .05)}, {"bag": sway(0, .07)}
    for i in range(8):
        a = i / 8 * TAU + .2
        d = A([np.cos(a), np.sin(a), 0])
        path = curve([d * .5 + (0, 0, 2.34), d * .72 + (0, 0, 1.7), d * .62 + (0, 0, 1.0), d * .8 + (0, 0, .45), d * 1.05 + (0, 0, .06)], 22)
        c = b.chain(f"arm{i}_", path, 5, "bag")
        s = np.linspace(0, 1, 22)
        b.tube(path, .085 * (1 - s) ** .7 + .018 + .03 * np.exp(-((s - .93) / .05) ** 2), "arm", ["bag"] + c, np.concatenate([np.exp(-s[:, None] * 40), chained(22, 5)], 1), sides=8, out=(bag, "bag", .10))
        out = np.cross(d, (0, 0, 1))
        for k, q in enumerate(c):
            fly[q] = times(sway(k, .16, .9 + i * .02, out), sway(k + i, .10, .7, d))
            glide[q] = times(sway(k, .10, .8, out), sway(k + i * .7, .13, .6, d))
    b.clip("Fly", 5, fly)
    b.clip("Glide", 9, glide)


def ribbon(b):
    """Swims in the thick air as an eel in water: a flat band with a fin along each edge, eyes at both sides of a blunt end."""
    L, n = 2.8, 40
    def skin(u, v, N):
        edge = np.abs(np.abs(v * 2 - 1) - .5) * 2               # 0 at the fins' edges... 1 in the middle of the back and the belly
        band = .5 + .5 * np.sin(u * 46 + N(5) * 2)
        c = mix((.10, .16, .38), (.35, .55, .85), smooth(.2, .9, band) * smooth(.2, .7, edge))
        c = mix(c, (.95, .55, .75), smooth(.32, .02, edge) * (.55 + .45 * np.sin(u * 90) ** 2))
        c = mix(c, (.92, .93, .80), smooth(.72, .98, np.abs(v - .5) * 2) * .7)
        return c, np.sin(u * 180) * smooth(.5, .1, edge) * 1.2 + N(30) * .7, .32 + .2 * edge
    b.paint("skin", .7, 1, skin)
    b.paint("eye", .2, .2, lambda u, v, N: (mix((.9, .75, .3), (.02, .02, .03), smooth(.55, .45, u)), 0, .3))
    path = np.stack([np.linspace(L / 2, -L / 2, n), np.zeros(n), np.full(n, .6)], 1)
    c = b.chain("spine", path, 12)
    s = np.linspace(0, 1, n)
    body = .11 * smooth(0, .06, s) ** .5 * (1 - .75 * s)
    fin = (.10 + .30 * smooth(.02, .3, s) * smooth(1.02, .6, s)) * smooth(-.01, .03, s)
    a = np.linspace(0, TAU, 33)
    flat = np.sign(np.cos(a)) * np.abs(np.cos(a)) ** 1.5
    G = np.stack([np.repeat(path[:, :1], 33, 1), -flat[None] * fin[:, None], .6 + np.sin(a)[None] * np.abs(np.sin(a))[None] ** 1.6 * body[:, None] + (1 - np.abs(np.sin(a)))[None] * .05 * np.sin(s * 40)[:, None] * smooth(.05, .2, s)[:, None]], -1)
    b.grid(G[:, ::-1], "skin", c, chained(n, 12))
    for y in (-1, 1):
        for x in (1.24, 1.12, 1.0):
            r = .034 if x > 1.2 else .024
            b.turned(swell(r, r, -r), "eye", [c[0]], sides=10, at=(x, y * .115, .645))
    wave = lambda amp, k: {q: times(sway(i, amp * (.4 + i * .08), .75, (0, 1, 0)), sway(i, amp * .5, .6, (0, 0, 1))) for i, q in enumerate(c)}
    b.clip("Fly", 1.5, wave(.30, 1))
    b.clip("Glide", 3.2, wave(.17, 1))


def kite(b):
    """No trunk: a tether, and floats of gas that hold the dark fronds up in the light."""
    r = b.rng
    b.paint("rope", .2, 1, lambda u, v, N: (mix((.36, .24, .22), (.62, .46, .34), .5 + .5 * np.sin(v * TAU * 3 + u * 160)) * (1 + .15 * N(9))[..., None], np.sin(v * TAU * 3 + u * 160) * 2, .8))
    def bag(u, v, N):
        rib = np.abs(np.sin(v * TAU * 5))
        c = mix((.86, .62, .34), (.98, .86, .58), rib)
        c = mix(c, (.50, .22, .32), smooth(.55, 1, u + .1 * N(6)))
        return mix(c, (.45, .25, .2), smooth(.12, 0, np.abs(N(10, 2))) * .4), rib * 4 + N(30) * .5, .38
    b.paint("bag", .4, .4, bag)
    def frond(u, v, N):
        w = np.abs(v * 2 - 1)
        vein = np.abs(np.sin((u * 14 + np.abs(np.abs(w - .5) * 2) * 2) * np.pi))
        return mix(mix((.13, .06, .16), (.30, .12, .30), vein), (.55, .22, .36), smooth(.75, 1, u) * .7) * (1 + .2 * N(12))[..., None], vein * 2.2, .55
    b.paint("frond", .4, .6, frond)
    b.turned([(.001, .55), (.10, .5), (.22, .28), (.62, .08), (.9, -.12), (.95, -.4)], "rope", ["root"], sides=14, fine=3, shape=lambda u, a: 1 + .25 * np.sin(a * 5 + 1) * smooth(.3, 1, u))
    path = curve([(0, 0, .3), (.12, .05, 3), (-.1, .1, 6.5), (.05, -.05, 10), (0, 0, 13)], 30)
    c = b.chain("rope", path, 6)
    b.tube(path, np.linspace(.085, .05, 30), "rope", c, chained(30, 6), sides=8)
    idle = {q: times(sway(i, .035, .5), sway(i, .025, .4, (1, 0, 0), 2)) for i, q in enumerate(c)}
    for i in range(7):
        a, up = i * 2.4 + .3, [0, 1.2, .5, 1.6, -.2, .8, 2.2][i]
        d = A([np.cos(a), np.sin(a), 0]) * (.45 + .75 * (i > 0) + .1 * i)
        foot = path[-1 - (i % 4)]
        size = .62 + .34 * r.random()
        q = b.bone(f"float{i}", foot, c[-1])
        top = path[-1] + d + (0, 0, up + .6)
        s = curve([foot, foot + d * .45 + (0, 0, .2), top], 7)
        b.tube(s, .03, "rope", [q], sides=6, u=(0, .2))
        b.turned([(.001, 2.15), (.30, 2.10), (.66, 1.75), (.78, 1.3), (.64, .8), (.32, .3), (.06, .0), (.001, -.04)] * A([size, size]), "bag", [q], sides=20, fine=3, at=top, shape=lambda u, t: 1 - .06 * (1 - np.abs(np.sin(t * 5))))
        idle[q] = times(sway(i * 1.7, .10, 1), sway(i, .08, 1, (1, 0, 0)))
        for k in range(3):
            g = a + k * 2.1
            o = A([np.cos(g), np.sin(g), 0])
            h = 1.7 + 1.5 * r.random()
            line = curve([top + o * .04, top + o * .6 + (0, 0, -.2), top + o * .95 + (0, 0, -h * .55), top + o * 1.0 + (0, 0, -h)], 12)
            m = b.bone(f"frond{i}_{k}", top, q)
            w = np.sin(np.linspace(.12, np.pi, 12)) ** .7 * .30 + .01
            b.tube(line, np.stack([w, np.full(12, .012)], 1), "frond", [m], sides=8, up=o + (0, 0, .4))
            idle[m] = sway(i + k * 2, .11, 1, np.cross(o, (0, 0, 1)))
    b.clip("Idle", 7, idle)


# ---- Nox: one side always faces a red dwarf; the star never moves in the sky.

def dish(b):
    """Every dish looks the same way, for the star stands still. Black: a red star gives little light a plant could waste."""
    def leaf(u, v, N):
        ray = np.abs(np.sin(v * TAU * 12))
        net = smooth(.16, 0, np.abs(N(16, 2)))
        front = u < .55
        c = mix((.035, .030, .045), (.10, .07, .11), smooth(.8, 1, ray) + net * .5)
        c = mix(c, (.42, .16, .14), smooth(.47, .54, u) * smooth(.62, .56, u))
        return np.where(front[..., None], c, mix((.24, .14, .15), (.36, .22, .2), ray ** 3 + .2 * N(9))), ray ** 4 * 3 + net * 1.5, np.where(front, .35, .75)
    b.paint("leaf", 1, .55, leaf)
    b.paint("stem", .4, .45, lambda u, v, N: (mix((.20, .12, .13), (.42, .28, .24), .5 + .5 * N(7, 1.6, .15)), N(12, 1.5, .1) * 3, .85))
    stem = curve([(0, 0, -.3), (-.1, 0, .9), (-.32, 0, 2.0), (-.15, 0, 2.75)], 18)
    b.tube(stem, .11 + .24 * np.exp(-np.linspace(0, 6, 18)) + .05 * np.exp(-((np.linspace(0, 1, 18) - 1) / .15) ** 2), "stem", ["root"], sides=12, shape=lambda u, a: 1 + .12 * np.sin(a * 5) * (1 - u))
    t = np.radians(48)                                     # how far from the zenith the dishes look
    lean = A([[np.cos(t), 0, np.sin(t)], [0, 1, 0], [-np.sin(t), 0, np.cos(t)]])
    b.bone("dish", stem[-1])
    rim = 1.95
    s = np.linspace(0, 1, 10)
    prof = [(rim * x, .06 + .52 * x * x) for x in s[::1]]
    prof = [(.001, .06)] + prof[1:] + [(rim * 1.01, .55)] + [(rim * x, .44 * x * x - .05) for x in s[::-1][:-1]] + [(.001, -.09)]
    wave = lambda u, a: 1 + (.035 * np.sin(a * 12) + .05 * np.sin(a * 3 + 1)) * np.sin(u * np.pi) ** 2
    b.turned(prof, "leaf", ["dish"], sides=72, at=stem[-1], lean=lean, shape=wave)
    for i, a in enumerate((2.3, 3.4, 4.3)):                  # young dishes lower down
        d = A([.35, np.cos(a) * .9, 0])
        k = stem[7 + i * 2]
        e = k + d + (0, 0, .35)
        b.tube(curve([k, k + d * .5, e], 8), .035, "stem", ["root"], sides=6)
        b.turned(A(prof) * (.22 + .05 * i), "leaf", ["root"], sides=36, at=e, lean=lean, shape=wave)
    b.clip("Idle", 8, {"dish": times(sway(0, .015), sway(1, .02, 1, (1, 0, 0)))})


def tripod(b):
    """No front and no back: three legs, a ring of pits that see heat, a mouth beneath. Goes any way without turning."""
    def skin(u, v, N):
        d1, d2, i = cells(u.shape, b.rng, 420)
        plate = smooth(0, .018, d2 - d1)
        pit = smooth(.33, .26, np.hypot((np.modf(v * 9)[0] - .5), (u - .40) * 6))
        c = mix((.10, .08, .11), (.40, .33, .40), plate * (.55 + .3 * N(6)))
        c = mix(c, (.52, .36, .34), smooth(.04, .0, np.abs(u - .55 - .02 * np.sin(v * TAU * 9))))
        c = mix(c, (.50, .24, .20), pit)
        return mix(c, (.02, .01, .02), smooth(.14, .08, np.hypot((np.modf(v * 9)[0] - .5), (u - .40) * 6))), plate * 2.4 - pit * 5, .72 - .3 * pit
    b.paint("skin", 1, .5, skin)
    b.paint("leg", .4, .5, lambda u, v, N: (mix(mix((.36, .29, .36), (.10, .07, .10), smooth(.3, 1, u)), (.62, .33, .27), smooth(.85, 1, np.sin(u * 44)) * .7) * (1 + .15 * N(10))[..., None], np.sin(u * 88) * 1.5 + N(20), .7))
    b.bone("trunk", (0, 0, 1.5))
    b.turned([(.001, 2.16), (.10, 2.14), (.19, 2.02), (.22, 1.86), (.33, 1.74), (.36, 1.62), (.30, 1.48), (.34, 1.36), (.30, 1.2), (.16, 1.08), (.07, 1.02), (.05, .92), (.001, .95)], "skin", ["trunk"], sides=54, fine=4, shape=lambda u, a: 1 + .05 * np.cos(a * 3) * smooth(.3, .7, u))
    trunk = Skin(b.last)
    legs = []
    for i in range(3):
        a = i / 3 * TAU
        d = A([np.cos(a), np.sin(a), 0])
        H, K, F = d * .24 + (0, 0, 1.42), d * .92 + (0, 0, 1.55), d * .95 + (0, 0, .07)
        u, l, f = b.bone(f"femur{i}", H, "trunk"), b.bone(f"tibia{i}", K, f"femur{i}"), b.bone(f"toe{i}", F, f"tibia{i}")
        p = np.concatenate([curve([H - d * .05, (H + K) / 2 + (0, 0, .07), K], 12), curve([K + d * .03 - (0, 0, .06), (K + F) / 2 + d * .05, F], 16)])
        x = np.linspace(0, 1, 28)
        w = np.stack([smooth(.46, .40, x), smooth(.40, .46, x) * smooth(.99, .93, x), smooth(.93, .99, x)], 1) + 1e-6
        b.tube(p, .105 - .075 * x + .045 * np.exp(-((x - .43) / .05) ** 2), "leg", [u, l, f], w, sides=12, out=(trunk, "trunk", .11))
        b.turned([(.001, .16), (.045, .13), (.07, .06), (.14, .015), (.15, 0), (.001, 0)], "leg", [f], sides=12, at=(*F[:2], 0), u=(.8, 1), shape=lambda s, t: 1 + .35 * np.cos(t * 3 + a) * smooth(.3, .8, s))
        legs.append((u, l, f, i / 3))
    b.legs(legs, SPEED["nox.tripod"], 1.5, .70, .22, .02, {"trunk": times(sway(0, .05), sway(1.5, .05, 1, (1, 0, 0)))})
    b.clip("Idle", 6, {"trunk": sway(0, .03)})


def rotor(b):
    """The wind from the day side to the night side never stops: three blades turn in it, and the body hangs under them still."""
    def blade(u, v, N):
        edge = smooth(.2, 0, np.abs(np.abs(v * 2 - 1) - .5) * 2)
        vein = np.abs(np.sin(u * 40 + v * 12))
        return mix(mix((.45, .22, .20), (.16, .08, .12), smooth(.2, 1, u)), (.88, .52, .36), edge * .8 + (vein ** 8) * .3), vein ** 6 * 2, .5
    b.paint("blade", .5, .6, blade)
    b.paint("skin", .5, .4, lambda u, v, N: (mix((.55, .32, .28), (.18, .10, .14), smooth(.2, .9, u + .1 * N(6))), N(18) * 1.5, .6))
    b.bone("hub", (0, 0, .75))
    b.turned([(.001, .86), (.05, .85), (.09, .78), (.07, .70), (.001, .69)], "skin", ["hub"], sides=16, fine=3)
    b.bone("trunk", (0, 0, .7))
    b.turned([(.001, .70), (.05, .68), (.11, .56), (.12, .44), (.07, .30), (.03, .2), (.001, .18)], "skin", ["trunk"], sides=20, fine=3, shape=lambda u, a: 1 + .1 * np.cos(a * 6))
    trunk = Skin(b.last)
    turns, slow = {}, {}
    for i in range(3):
        a = i / 3 * TAU
        d, o = A([np.cos(a), np.sin(a), 0]), A([-np.sin(a), np.cos(a), 0])
        s = np.linspace(0, 1, 18)
        path = d * (.05 + 1.0 * s)[:, None] + o * (.12 * s * s)[:, None] + A([0, 0, 1]) * (.76 + .16 * s * s)[:, None]
        w = .03 + .15 * smooth(0, .35, s) * np.sqrt(np.maximum(0, 1 - (np.maximum(s - .55, 0) / .455) ** 2))
        q = b.bone(f"blade{i}", path[0], "hub")
        b.tube(path, np.stack([w, .012 + .01 * (1 - s)], 1), "blade", [q], sides=12, up=A([0, 0, 1]) + o * .28)
        turns[q] = slow[q] = sway(i * 2, .06, 1, o)
        p = curve([d * .06 + (0, 0, .3), d * .10 + (0, 0, .1), d * .05 + (0, 0, -.25), d * .12 + (0, 0, -.55)], 12)
        c = b.chain(f"thread{i}_", p, 3, "trunk")
        b.tube(p, np.linspace(.018, .005, 12), "skin", c, chained(12, 3), sides=6, out=(trunk, "trunk", .035))
        for k, e in enumerate(c):
            turns[e] = slow[e] = sway(k + i, .18, .9, o)
    spin = lambda n: about((0, 0, 1), np.arange(KEYS) / KEYS * TAU * n)
    b.clip("Fly", 1.1, {**turns, "hub": spin(2), "trunk": sway(0, .06)})
    b.clip("Glide", 1.6, {**slow, "hub": spin(2), "trunk": sway(0, .08)})


# ---- Grava: 2.7 g. Nothing falls there twice; everything keeps low.

def disc(b):
    """An armoured plate on twelve short legs: whatever trips here breaks, so nobody lifts the belly above a hand."""
    def shell(u, v, N):
        ring = np.modf(u * 7)[0]
        cut = np.abs(np.modf(v * 12 + .5 * (np.floor(u * 7) % 2))[0] - .5) * 2
        gap = np.maximum(smooth(.10, .02, ring), smooth(.93, .99, cut) * smooth(.12, .3, u))
        c = mix((.30, .25, .22), (.58, .52, .44), smooth(0, .9, ring) + .35 * N(8))
        c = mix(c, (.16, .34, .34), smooth(.45, .95, ring) * (.6 + .4 * N(5)))
        return mix(c, (.10, .06, .05), gap), ring * 9 - gap * 5 + N(36) * 1.2, .5 + .25 * gap
    b.paint("shell", 1, .6, shell)
    b.paint("leg", .4, .38, lambda u, v, N: (mix((.48, .26, .16), (.14, .08, .07), smooth(.2, 1, u)) * (1 + .15 * N(10))[..., None], np.sin(u * 60) * 2, .6))
    b.paint("eye", .2, .2, lambda u, v, N: (mix((.05, .05, .05), (.55, .8, .6), smooth(.5, .3, u)), 0, .3))
    b.bone("trunk", (0, 0, .2))
    b.turned([(.001, .37), (.14, .365), (.30, .34), (.46, .295), (.60, .23), (.70, .165), (.73, .13), (.70, .115), (.5, .12), (.25, .11), (.001, .11)], "shell", ["trunk"], sides=72, fine=4, shape=lambda u, a: 1 + (.02 * np.abs(np.sin(a * 6)) + .06 * np.cos(a)) * smooth(.3, .6, u))
    trunk = Skin(b.last)
    legs = []
    for i in range(12):
        a = (i + .5) / 12 * TAU
        d = A([np.cos(a), np.sin(a), 0])
        H, K, F = d * .56 + (0, 0, .14), d * .78 + (0, 0, .20), d * .86 + (0, 0, .03)
        n = f"femur{i}", f"tibia{i}", f"toe{i}"
        b.bone(n[0], H, "trunk"), b.bone(n[1], K, n[0]), b.bone(n[2], F, n[1])
        k, e = K + d * .012 + (0, 0, .015), F + (0, 0, .012)                                   # the knee is an arc wider than the leg is thick, else its skin folds inside out
        q, r = k + unit(H - k) * .055, k + unit(e - k) * .055
        t = np.linspace(0, 1, 7)[:, None]
        p = np.concatenate([H + (q - H) * np.linspace(0, 1, 4)[:-1, None], (1 - t) ** 2 * q + 2 * t * (1 - t) * k + t * t * r, r + (e - r) * np.linspace(0, 1, 6)[1:, None]])
        x = np.linspace(0, 1, 15)
        w = np.stack([smooth(.5, .42, x), smooth(.42, .5, x) * smooth(1, .9, x), smooth(.9, 1, x)], 1) + 1e-6
        b.tube(p, .058 - .037 * x + .014 * np.exp(-((x - .46) / .07) ** 2), "leg", n, w, sides=8, out=(trunk, "trunk", .035))
        b.pad(F, d, .052, .05, "leg", n[2], sides=12, fine=1)
        legs.append((*n, (i % 2) * .5 + (i // 2 % 3) * .1))
    for y in range(-3, 4):
        a = y * .2
        b.turned(swell(.022, .022, -.022), "eye", ["trunk"], sides=8, at=(.745 * np.cos(a), .735 * np.sin(a), .165))
    b.legs(legs, SPEED["grava.disc"], .8, .66, .035)
    b.clip("Idle", 5, {"trunk": sway(0, .006)})


def rug(b):
    """No legs at all: a mat of muscle that flows by waves of its edge and digests what it lies upon."""
    n, L, W = 44, 2.4, .72
    def skin(u, v, N):
        d1, d2, i = cells(u.shape, b.rng, 260)
        e = np.abs(np.abs(v * 2 - 1) - .5) * 2
        blot = smooth(.0, .5, N(4, 2))
        c = mix((.52, .10, .20), (.85, .36, .30), blot)
        c = mix(c, (.98, .80, .52), smooth(.030, .012, d1) * smooth(.15, .5, e))
        c = mix(c, (.25, .05, .16), smooth(.35, .05, e))
        return c, smooth(.05, 0, d1) * 7 + N(26) * 1.5, .40
    b.paint("skin", .9, 1, skin)
    s = np.linspace(0, 1, n)
    c = [b.bone(f"row{i}", (L / 2 - L * (i + .5) / 10, 0, .03)) for i in range(10)]
    a = np.linspace(0, TAU, 41)
    half = W * np.sqrt(np.maximum(0, 1 - np.abs(s * 2 - 1) ** 3)) * (1 + .07 * np.sin(s * 31))
    half[[0, -1]] = 0
    y = -np.sign(np.cos(a)) * np.abs(np.cos(a)) ** .8
    ruffle = .035 * np.sin(s * 70)[:, None] * np.abs(y)[None] ** 6
    z = np.where(np.sin(a) > 0, .012 + .13 * np.abs(np.sin(a)) ** .8, .0)[None] * smooth(-.02, .12, s)[:, None] * smooth(1.02, .88, s)[:, None] + np.maximum(ruffle, 0) + .003
    G = np.stack([np.repeat((L / 2 - L * s)[:, None], 41, 1), y[None] * half[:, None], z], -1)
    b.grid(G[:, ::-1], "skin", c, chained(n, 10))
    wave = lambda amp, turns: {q: times(sway(i, amp, TAU / 5, (0, 1, 0), turns), sway(i, amp * .3, TAU / 10, (1, 0, 0), turns)) for i, q in enumerate(c)}
    b.clip("Walk", 2, wave(.13, 1), np.stack([np.zeros(KEYS), np.full(KEYS, .012)], 1))
    b.clip("Idle", 7, wave(.045, 1))


def dome(b):
    """What would be a tree: under 2.7 g it stays a dome, wound like a shell for strength, its green sunk into cups."""
    def skin(u, v, N):
        turn = np.modf(v * 9 + u * 1.6)[0]                   # the furrows wind down like a screw
        rib = np.abs(np.sin(turn * np.pi))
        step = np.modf(u * 11 + np.floor(v * 9 + u * 1.6) * .37)[0]
        cup = smooth(.42, .30, np.hypot((turn - .5) * .95, step - .5)) * smooth(.12, .25, u)
        c = mix((.30, .20, .30), (.62, .46, .50), smooth(.3, .9, rib) + .25 * N(7))
        c = mix(c, (.90, .72, .40), smooth(0, .5, cup) * smooth(1, .5, cup))
        c = mix(c, mix((.05, .26, .08), (.30, .62, .16), .5 + .5 * N(26)), smooth(.45, .9, cup))
        return mix(c, (.80, .74, .70), smooth(.10, .02, u)), rib ** .6 * 9 - cup * 10 + N(30), .62 - .25 * cup
    b.paint("skin", 1, .6, skin)
    b.bone("top", (0, 0, .1))
    for x, y, k in ((0, 0, 1), (1.05, .45, .62), (.15, 1.12, .5), (-.85, .75, .42), (-.95, -.5, .66), (.35, -1.05, .55), (1.05, -.6, .34), (1.62, -.1, .28)):
        b.turned(A([(.001, .74), (.10, .77), (.26, .80), (.52, .74), (.74, .55), (.84, .30), (.86, .08), (.90, -.12)]) * k, "skin", ["root"], sides=70 if k > .6 else 42, fine=3 if k > .6 else 2, at=(x, y, 0), shape=lambda u, a: 1 - .13 * (1 - np.abs(np.sin((a / TAU * 9 + u * 1.6) * np.pi)) ** .7) * smooth(.02, .3, u))
    b.clip("Idle", 5, {"top": sway(0, .0)})


# ---- Lethe: a third of our weight; height costs little.

def strider(b):
    """Nine metres of legs: at a third of a g five stilts carry a body as large as a cow. A single trunk feeds it from above."""
    def skin(u, v, N):
        c = mix(mix((.88, .90, .84), (.32, .50, .56), smooth(.25, .85, u + .10 * N(4))), (.10, .20, .28), smooth(.25, .7, N(7, 2)) * smooth(.1, .5, u) * .8)
        lump = N(20) * 1.6 + smooth(.2, .6, N(7)) * 1.2
        fold = np.abs(np.sin(u * 58 + N(5) * 2.2 + np.cos(v * TAU * 2) * .8)) ** .5                # loose skin lies in folds across the body, deepest on the belly and the throat
        fold = (1 - fold) * (.45 + .55 * smooth(.35, .0, np.abs(v - .5))) * smooth(.03, .10, u)
        return mix(c, c * .62, fold * .8), lump - fold * 6, .55 + .2 * fold
    b.paint("skin", 1, .38, skin)
    b.paint("leg", .4, .5, lambda u, v, N: (mix(mix((.80, .84, .78), (.18, .32, .38), smooth(.05, .5, u)), (.92, .74, .42), smooth(.7, .95, np.sin(u * 52)) * smooth(.95, .5, u) * smooth(.08, .13, u)) * (1 + .1 * N(9))[..., None], np.sin(u * 104) * 1.2, .6))
    b.paint("trunk", .4, .5, lambda u, v, N: (mix(mix((.86, .88, .82), (.70, .78, .74), smooth(.02, .2, u)), (.80, .45, .40), smooth(.4, 1, u)) * (1 - .2 * np.sin(u * 150) ** 8 * smooth(.03, .10, u))[..., None], np.sin(u * 150) * 2.5, .6))
    b.paint("eye", .12, .12, lambda u, v, N: (mix((.02, .02, .02), (.9, .7, .2), smooth(.35, .5, u)), 0, .3))
    b.bone("body", (0, 0, 8.6))
    path = curve([(1.45, 0, 8.7), (1.2, 0, 8.78), (.5, 0, 8.95), (-.4, 0, 8.9), (-1.2, 0, 8.75), (-1.9, 0, 8.95), (-2.3, 0, 9.35)], 40)
    s = np.linspace(0, 1, 40)
    r = np.interp(s, [0, .05, .14, .3, .5, .68, .84, .97, 1], [.0, .22, .42, .62, .60, .38, .16, .05, 0])
    b.tube(path, np.stack([r, r * .85], 1), "skin", ["body"], sides=28, shape=lambda u, a: 1 + .03 * np.sin(a * 9))
    trunk = Skin(b.last)
    for y in (-1, 1):
        for i in range(3):
            b.turned(swell(.065, .065, -.065), "eye", ["body"], sides=10, at=(1.28 - .24 * i, y * (.29 + .10 * i), 8.98 + .03 * i))
    legs = []
    for i in range(5):
        a = (i + .5) / 5 * TAU
        d = A([np.cos(a), np.sin(a), 0])
        H, K, F = d * A([.75, .42, 0]) + (0, 0, 8.65), d * A([2.2, 1.9, 0]) + (0, 0, 5.6), d * A([2.3, 2.1, 0]) + (0, 0, .12)
        n = f"femur{i}", f"tibia{i}", f"toe{i}"
        b.bone(n[0], H, "body"), b.bone(n[1], K, n[0]), b.bone(n[2], F, n[1])
        p = np.concatenate([curve([H, (H + K) / 2 + d * .15 + (0, 0, .1), K], 14), curve([K + d * .02 - (0, 0, .2), (K + F) / 2 + d * .12, F], 18)])
        x = np.linspace(0, 1, 32)
        w = np.stack([smooth(.47, .41, x), smooth(.41, .47, x) * smooth(1, .96, x), smooth(.96, 1, x)], 1) + 1e-6
        b.tube(p, .19 * np.exp(-x * 5) + .035 * np.exp(-((x - .17) / .08) ** 2) + .062 - .025 * x + .055 * np.exp(-((x - .44) / .025) ** 2), "leg", n, w, sides=12, out=(trunk, "body", .34))
        b.turned([(.001, .2), (.05, .18), (.08, .1), (.30, .03), (.34, 0), (.001, 0)], "leg", [n[2]], sides=18, at=(*F[:2], 0), u=(.8, 1), shape=lambda u, t: 1 + .3 * np.cos(t * 3) * smooth(.3, .8, u))
        legs.append((*n, (i * 2 % 5) / 5))
    p = curve([(1.0, 0, 8.66), (1.42, 0, 8.45), (1.75, 0, 7.6), (1.55, 0, 5.4), (1.75, 0, 2.6), (1.9, 0, .16)], 44)
    c = b.chain("feeler", p, 9, "body")
    s = np.linspace(0, 1, 44)
    b.tube(p, .16 * (1 - s) + .045 + .05 * np.exp(-((s - .98) / .025) ** 2), "trunk", ["body"] + c, np.concatenate([np.exp(-s[:, None] * 60), chained(44, 9)], 1), sides=14, out=(trunk, "body", .30))
    hang = lambda amp: {q: times(sway(i, amp, .6), sway(i, amp, .5, (1, 0, 0))) for i, q in enumerate(c)}
    b.legs(legs, SPEED["lethe.strider"], 3.2, .68, .8, .05, {"body": sway(0, .025), **hang(.05)})
    b.clip("Idle", 8, {"body": sway(0, .008), **hang(.09)})


def helix(b):
    """A tower of three strands wound about nothing: at a third of a g so little is enough. One spiral leaf runs up it."""
    H = 26
    b.paint("strand", .3, 1, lambda u, v, N: (mix((.62, .56, .50), (.86, .82, .74), .5 + .5 * N(6, 1.6, .1)) * (1 - .25 * smooth(.9, 1, np.sin(u * 220)))[..., None], N(14, 1.5, .1) * 2.5, .8))
    def leaf(u, v, N):
        ray = np.abs(np.sin(u * 230))
        e = np.abs(np.abs(v * 2 - 1) - .5) * 2
        return mix(mix((.10, .34, .30), (.45, .70, .42), ray ** 3 * .7 + .2 * N(6)), (.95, .60, .35), smooth(.25, 0, e)), ray ** 4 * 2.5, .45
    b.paint("leaf", .5, 1, leaf)
    c = [b.bone("stem0", (0, 0, 0)), b.bone("stem1", (0, 0, 7), "stem0"), b.bone("stem2", (0, 0, 14), "stem1"), b.bone("stem3", (0, 0, 20), "stem2")]
    n = 96
    s = np.linspace(0, 1, n)
    R = 1.5 * (1 - s) ** .8 + .10 + .5 * np.exp(-s * 18)
    ang = 5.2 * TAU / 2 * s ** .9
    for i in range(3):
        a = ang + i / 3 * TAU
        P = np.stack([R * np.cos(a), R * np.sin(a), H * s - .4], 1)
        b.tube(P, .17 * (1 - s) ** .8 + .03 + .16 * np.exp(-s * 30), "strand", c, chained(n, 4), sides=8)
    for k in range(20):                                      # rungs hold the strands apart
        u = .03 + .9 * k / 20
        i = k % 3
        g = lambda j: A([np.interp(u, s, R) * np.cos(np.interp(u, s, ang) + j / 3 * TAU), np.interp(u, s, R) * np.sin(np.interp(u, s, ang) + j / 3 * TAU), H * u - .4])
        p = curve([g(i), (g(i) + g(i + 1)) / 2 + (0, 0, .25), g(i + 1)], 7)
        b.tube(p, .045 * (1 - u * .6), "strand", c, np.repeat(chained(n, 4)[[int(u * n)]], 7, 0), sides=5, u=(0, .1))
    m = 200                                                  # the leaf: a band wound the other way, wider in the middle of the tower
    t = np.linspace(0, 1, m)
    a = -9 * TAU * t
    z = H * (.16 + .84 * t)
    r0 = np.interp(z / H, s, R) + .05
    w = (2.0 * np.sin(np.pi * np.clip(t * .9 + .1, 0, 1)) ** .8 + .1) * (1 - .55 * t)
    q = np.linspace(0, TAU, 13)
    x = .5 - .5 * np.cos(q)                                  # from the stem to the edge and back beneath
    rad = r0[:, None] + w[:, None] * x[None]
    zz = z[:, None] + (.18 * w[:, None] * x[None] ** 2 + .03 * np.sin(q)[None] + .10 * x[None] * np.sin(t * 260)[:, None] * w[:, None] * .5)
    G = np.stack([rad * np.cos(a)[:, None], rad * np.sin(a)[:, None], zz], -1)
    b.grid(G, "leaf", c, np.stack([np.interp(z, [0, 7, 14, 20], np.eye(4)[k]) for k in range(4)], 1))
    b.clip("Idle", 9, {q: times(sway(i, .012, .4), sway(i, .010, .5, (1, 0, 0))) for i, q in enumerate(c)})


def comb(b):
    """Seven pairs of narrow wings that beat one after another: a wave runs along the body and carries it."""
    b.paint("skin", .5, .6, lambda u, v, N: (mix(mix((.92, .86, .70), (.42, .20, .40), smooth(.3, .8, .5 + .5 * np.sin(u * 44))), (.2, .1, .25), smooth(.8, 1, u)), np.abs(np.sin(u * 22)) * 5 + N(20), .5))
    def wing(u, v, N):
        net = smooth(.16, 0, np.abs(N(14, 2)))
        return mix(mix((.72, .86, .86), (.92, .62, .55), smooth(.45, 1, u)), (.25, .20, .35), net * .8 + smooth(.1, 0, np.abs(u - .82)) * .6), net * 1.5, .32
    b.paint("wing", .5, .6, wing)
    n = 7
    path = curve([(1.45, 0, .5), (.9, 0, .56), (0, 0, .55), (-.9, 0, .5), (-1.7, 0, .52)], 40)
    c = b.chain("spine", path, 8)
    s = np.linspace(0, 1, 40)
    r = np.interp(s, [0, .04, .12, .5, .85, 1], [0, .07, .12, .10, .05, 0])
    b.tube(path, r, "skin", c, chained(40, 8), sides=14, shape=lambda u, a: 1 + .10 * np.abs(np.sin(u * 22)))
    fly, glide = ({q: sway(i, a, .8) for i, q in enumerate(c)} for a in (.05, .02))
    for i in range(n):
        at = along(path, .10 + .11 * i)
        size = [1.0, 1.25, 1.35, 1.3, 1.1, .85, .6][i]
        for y in (-1, 1):
            t = np.linspace(0, 1, 14)
            p = at + np.stack([-.12 * t ** 2 + .06 * t, y * size * t, .10 * t - .05 * t * t], 1) + (0, 0, .03)
            w = (.03 + .085 * np.sin(np.pi * np.clip(t * .8 + .15, 0, 1)) ** .7) * np.sqrt(np.maximum(0, 1 - np.maximum(t - .8, 0) / .2 * .98))
            k0, k1 = b.bone(f"wing{i}{'lr'[y > 0]}", at, c[min(7, int((.10 + .11 * i) * 8))]), None
            k1 = b.bone(f"tip{i}{'lr'[y > 0]}", p[6], k0)
            b.tube(p, np.stack([w, np.full(14, .008)], 1), "wing", [k0, k1], np.stack([1 - smooth(.3, .6, t), smooth(.3, .6, t) + 1e-6], 1), sides=8)
            for clip, amp in ((fly, .62), (glide, .10)):
                clip[k0], clip[k1] = sway(i, amp * y, .75, (1, 0, 0)), sway(i + .9, amp * .5 * y, .75, (1, 0, 0))
    b.clip("Fly", .9, fly)
    b.clip("Glide", 2.6, glide)


# ---- Vihor: a desert where the wind does the work.

def wheel(b):
    """Rolls: an open ball of springy ribs, the living body hangs in the middle. The wind moves it for nothing."""
    R = .62
    b.paint("rib", .3, .7, lambda u, v, N: (mix((.62, .36, .16), (.90, .70, .40), .5 + .5 * np.sin(u * 60)) * (1 + .12 * N(8))[..., None], np.sin(u * 120) * 2, .65))
    b.paint("core", .7, .5, lambda u, v, N: (mix(mix((.75, .25, .14), (.96, .62, .30), smooth(-.2, .5, N(6, 2))), (.20, .07, .08), smooth(.12, 0, np.abs(N(9, 2)))), N(18) * 3, .4))
    q = b.bone("ball", (0, 0, R))
    C = A([0, 0, R])
    n = 14
    for i in range(n):                                       # ribs lean, so the ball is round from every side
        a = i / n * TAU
        t = np.linspace(.05, np.pi - .05, 26)
        f = a + .9 * np.cos(t)
        r = R * (1 - .02 * (i % 2)) - .028
        P = C + r * np.stack([np.sin(t) * np.cos(f), np.cos(t), np.sin(t) * np.sin(f)], 1)
        b.tube(P, np.stack([.030 + .012 * np.sin(t), np.full(26, .024)], 1), "rib", [q], sides=7, up=P[13] - C)
    for y in (-1, 1):                                        # hubs with an eye in each: they do not turn away while it rolls
        b.turned([(.001, .055), (.09, .04), (.125, .0), (.09, -.05), (.001, -.06)], "core", [q], sides=20, fine=3, at=C + (0, y * (R - .03), 0), lean=[[1, 0, 0], [0, 0, y], [0, -y, 0]])
    b.turned(swell(.23, .23, -.23), "core", [q], sides=26, fine=2, at=C, shape=lambda u, a: 1 + .10 * np.sin(a * 5 + u * 9))
    for i in range(7):
        a = i / 7 * TAU
        d = A([np.cos(a), (i % 3 - 1) * .5, np.sin(a)])
        d /= np.linalg.norm(d)
        b.tube(curve([C + d * .18, C + d * .38 + np.cross(d, (0, 1, 0)) * .06, C + d * (R - .04)], 9), np.linspace(.04, .018, 9), "core", [q], sides=7)
    turn = TAU * R / SPEED["vihor.wheel"]
    b.clip("Walk", turn, {q: about((0, 1, 0), np.arange(KEYS) / KEYS * TAU)})
    b.clip("Idle", 4, {q: sway(0, .07)})


def net(b):
    """Drinks fog: a mesh across the wind, drops run down it to the foot. All of them stand across the same wind."""
    b.paint("pole", .3, .8, lambda u, v, N: (mix((.40, .22, .20), (.72, .50, .36), .5 + .5 * N(7, 1.6, .1)), N(12, 1.5, .1) * 3, .75))
    b.paint("mesh", .3, .5, lambda u, v, N: (mix((.88, .74, .44), (.45, .62, .52), smooth(.4, .9, u + .1 * N(5))), N(20), .45))
    b.paint("cup", .4, .4, lambda u, v, N: (mix((.25, .42, .34), (.70, .40, .32), smooth(.4, .9, u)) * (1 + .15 * N(9))[..., None], np.abs(np.sin(v * TAU * 8)) * 4, .5))
    H, W, bow = 4.6, 2.1, .55
    f = lambda x, z: A([-bow * (1 - x * x) * np.sin(z * 2.2) + .25 * z, x * W * (.35 + .65 * np.sin(np.pi * (.12 + .80 * z)) ** .8), .35 + z * H * (1 - .16 * x * x)])
    c = [b.bone("web0", (0, 0, .4)), b.bone("web1", (0, 0, 2.0), "web0"), b.bone("web2", (0, 0, 3.4), "web1")]
    bend = lambda P: np.stack([np.interp(P[:, 2], [.4, 1.6, 3.4], np.eye(3)[k]) for k in range(3)], 1) + 1e-6
    for x in (-1, 1):
        P = A([f(x, z) for z in np.linspace(0, 1, 26)])
        P[0] = (0, x * .3, -.2)
        b.tube(P, np.linspace(.11, .028, 26), "pole", c, bend(P), sides=8)
    P = A([f(x, 1) for x in np.linspace(-1, 1, 20)])
    b.tube(P, .03, "pole", c, bend(P), sides=6, u=(0, .4))
    for i in range(1, 14):
        P = A([f(x, .06 + .90 * i / 14) - (0, 0, .10 * (1 - x * x)) for x in np.linspace(-1, 1, 16)])
        b.tube(P, .013, "mesh", c, bend(P), sides=4)
    for i in range(1, 16):
        x = -1 + 2 * i / 16
        P = A([f(x, z) for z in np.linspace(.03, 1, 18)])
        b.tube(P, .011, "mesh", c, bend(P), sides=4)
    b.paint("drop", .1, .1, lambda u, v, N: (mix((.96, .99, 1.), (.55, .78, .90), smooth(.2, .9, u)), 0, .12))
    for i in range(1, 16):                                   # drops of the fog on the threads, larger the lower they have run
        x = -1 + 2 * i / 16
        for z in np.sort(b.rng.random(7)) * .88 + .05:
            q, k = f(x, z) + (.012, 0, 0), .030 - .014 * z
            b.turned(A([(.001, k * 1.5), (k * .75, k * .5), (k, -k * .2), (.001, -k)]), "drop", c, np.repeat(bend(q[None]), 4, 0), sides=6, at=q)
    b.turned([(.10, .52), (.52, .62), (.62, .60), (.55, .42), (.42, .15), (.5, -.1), (.55, -.3)], "cup", ["root"], sides=32, fine=3, shape=lambda u, a: 1 + .07 * np.abs(np.sin(a * 8)))
    b.clip("Idle", 5, {q: times(sway(i, .03, .7), sway(i, .012, .7, (0, 1, 0), 3)) for i, q in enumerate(c)})


def salt(b):
    """Grows a house of the salt it takes from the ground: clear blades shade the living pink core and split the light for it."""
    b.paint("salt", .5, .7, lambda u, v, N: (mix(mix((.93, .58, .52), (.97, .93, .90), smooth(0, .55, u + .1 * N(4))), (.80, .90, .95), smooth(.6, 1, u) * .6), smooth(.8, 1, np.abs(np.sin(v * np.pi * 6))) * 4 + N(16, 1.6, .2) * 1.5, .30))
    b.paint("core", .5, .4, lambda u, v, N: (mix((.85, .30, .34), (.55, .12, .24), smooth(-.2, .4, N(8, 2))), N(20) * 3, .45))
    b.bone("top", (0, 0, .1))
    b.turned([(.001, .34), (.24, .30), (.46, .16), (.60, -.02), (.62, -.2)], "core", ["root"], sides=30, fine=3, shape=lambda u, a: 1 + .12 * np.sin(a * 7) * u)
    r = b.rng
    for i in range(46):
        a, lean = i * 2.39996, .15 + 1.0 * np.sqrt(i / 46)
        d = A([np.cos(a) * np.sin(lean), np.sin(a) * np.sin(lean), np.cos(lean)])
        o = A([np.cos(a), np.sin(a), 0]) * .50 * np.sqrt(i / 46)
        h = (1.05 - .55 * i / 46) * (.7 + .5 * r.random())
        w = .055 + .05 * r.random()
        P = o + (0, 0, .02) + d * (h * A([0, .02, .80, 1]))[:, None]
        b.tube(P, w * A([.8, .9, 1, .02]), "salt", ["root"], sides=6, up=(np.sin(a * 3), np.cos(a * 3), .2))
    b.clip("Idle", 5, {"top": sway(0, 0.)})


# ---- Quartz: a hot white star and a weak magnetic field: hard light burns whatever is not covered.

def mirror(b):
    """A colony under one roof: plates that throw the light back, and beneath them, in the shade, the small bodies that built it."""
    def plate(u, v, N):
        e = smooth(.80, .98, u)
        return mix(mix((.80, .86, .92), (.97, .98, 1.0), smooth(-.3, .4, N(5))), (.42, .50, .62), e), smooth(.97, .8, u) * 4 + np.sin(u * 60) * .8, .30
    b.paint("plate", .4, .4, plate)
    b.paint("under", .6, .5, lambda u, v, N: (mix(mix((.78, .22, .34), (.95, .60, .26), .5 + .5 * np.sin(v * TAU * 20 + 3 * N(4))), (.20, .06, .16), smooth(.55, 1, u)), np.sin(v * TAU * 20) * 4 + N(18) * 2, .5))
    b.paint("leg", .3, .45, lambda u, v, N: (mix((.90, .50, .30), (.50, .12, .26), u) * (1 + .15 * N(9))[..., None], np.sin(u * 80) * 2, .5))
    b.bone("body", (0, 0, .95))
    b.turned([(.001, 1.30), (.55, 1.22), (.95, 1.05), (1.02, .92), (.80, .78), (.4, .70), (.001, .68)], "under", ["body"], sides=44, fine=3, shape=lambda u, a: 1 + .16 * np.cos(a) * smooth(.1, .5, u))
    trunk = Skin(b.last)
    k = 0
    for ring, (n, r, z, tilt) in enumerate([(1, 0, 1.46, 0), (6, .52, 1.38, .18), (12, .98, 1.20, .40), (18, 1.32, .98, .62)]):
        for i in range(n):
            a = (i + .5 * (ring % 2)) / n * TAU
            ca, sa, ct, st = np.cos(a), np.sin(a), np.cos(tilt), np.sin(tilt)
            lean = A([[ca, -sa, 0], [sa, ca, 0], [0, 0, 1]]) @ A([[ct, 0, st], [0, 1, 0], [-st, 0, ct]])
            size = .34
            at = (r * ca * (1 + .16 * ca), r * sa, z + .012 * (k % 3))
            q = b.bone(f"plate{ring}_{i}", at, "body") if ring in (1, 2) else "body"
            b.turned([(.001, .035), (size * .7, .03), (size, .0), (size * .97, -.02), (size * .5, -.012), (.001, -.01)], "plate", [q], sides=6, fine=2, at=at, lean=lean)
            k += 1
    for n, r, z in (12, .90, .70), (9, .55, .60):                                       # the small bodies of the colony, seen from below the edge
        for i in range(n):
            a = (i + .25) / n * TAU
            b.turned([(.001, .13), (.06, .11), (.10, .02), (.085, -.06), (.04, -.10), (.001, -.11)], "under", ["body"], sides=9, at=(r * np.cos(a) * (1 + .16 * np.cos(a)), r * np.sin(a), z))
    legs = []
    for i in range(6):
        a = (i + .5) / 6 * TAU
        d = A([np.cos(a) * 1.15, np.sin(a), 0])
        H, K, F = d * .72 + (0, 0, .85), d * 1.12 + (0, 0, .62), d * 1.08 + (0, 0, .07)
        n = f"femur{i}", f"tibia{i}", f"toe{i}"
        b.bone(n[0], H, "body"), b.bone(n[1], K, n[0]), b.bone(n[2], F, n[1])
        P = np.concatenate([curve([H, (H + K) / 2 + (0, 0, .06), K], 9), curve([K - (0, 0, .07), (K + F) / 2 + d * .04, F + (0, 0, .03)], 11)])
        x = np.linspace(0, 1, 20)
        w = np.stack([smooth(.5, .42, x), smooth(.42, .5, x) * smooth(1, .92, x), smooth(.92, 1, x)], 1) + 1e-6
        b.tube(P, .13 - .075 * x + .022 * np.exp(-((x - .47) / .06) ** 2), "leg", n, w, sides=12, out=(trunk, "body", .12))
        b.pad(F, d, .135, .13, "leg", n[2])
        legs.append((*n, (i % 2) * .5))
    lids = {f"plate{r}_{i}": sway(i, .07, TAU / n, (np.sin(i / n * TAU), np.cos(i / n * TAU), 0)) for r, n in ((1, 6), (2, 12)) for i in range(n)}
    b.legs(legs, SPEED["quartz.mirror"], 1.6, .62, .10, .015, lids)
    b.clip("Idle", 7, lids)


def organ(b):
    """Pipes of glass: the walls let light in and stop the ultraviolet, the green lives inside, deeper where the noon is harder."""
    def glass(u, v, N):
        # Six clear panes between pale ribs: through a pane the fronds inside are seen, brightest where the light comes through them.
        rib = smooth(.72, .97, np.abs(np.cos(v * TAU * 3)))
        wall = smooth(.36, .44, u)                           # 0 inside the mouth, 1 on the outer wall
        blade = .5 + .5 * np.sin(v * TAU * 15 + 2.2 * N(4) + 5 * np.sin(u * 21))
        green = mix((.05, .24, .09), (.42, .80, .22), smooth(.25, .95, blade * (.7 + .3 * N(9, 1.6, .2)) + .15))
        green = mix(green, (.03, .13, .07), smooth(.80, 1, u) * .7)
        c = mix((.82, .94, .95), green, wall * (1 - .82 * rib) * .88)
        c = mix(c, (.80, .95, .96), .22 * smooth(.95, 1, np.sin(u * 60 + N(3))) * wall)
        inner = smooth(.24, .05, u)
        c = mix(c, (.38, .66, .30), inner * .75)
        return c, rib * 3 * wall + np.sin(u * 200) * .4, .22 + .1 * rib
    b.paint("glass", .6, 1, glass)
    b.paint("frond", .4, .5, lambda u, v, N: (mix(mix((.05, .26, .08), (.36, .74, .18), smooth(.0, .9, u + .15 * N(6))), (.75, .92, .40), smooth(.06, 0, np.abs(np.abs(v * 2 - 1) - .5)) * .7), np.abs(np.sin(u * 40)) * 1.5, .5))
    b.bone("top", (0, 0, .1))
    r = b.rng
    for i in range(17):
        a, d = i * 2.39996, .30 * np.sqrt(i) * 1.05
        h = (5.8 - 1.05 * np.sqrt(i) * 1.15) * (.82 + .3 * r.random())
        w = .23 - .025 * np.sqrt(i) + .04 * r.random()
        x, y = d * np.cos(a), d * np.sin(a)
        tilt = A([np.cos(a), np.sin(a)]) * .05 * d
        lean = lambda P: P + np.stack([x + tilt[0] * P[..., 2], y + tilt[1] * P[..., 2], 0 * P[..., 2]], -1)
        p = curve([(w * .78, h - .60), (w * .84, h - .05), (w * 1.02, h), (w * 1.12, h - .06), (w * .94, h * .82), (w * .9, h * .5), (w, h * .2), (w * 1.35, .05), (w * 1.5, -.3)], 30)
        t = np.linspace(0, TAU, 17)
        b.grid(lean(np.stack([p[:, :1] * np.cos(t), p[:, :1] * np.sin(t), np.repeat(p[:, 1:], 17, 1)], -1)), "glass", ["root"], np.ones((30, 1)))
        # The green itself: a cushion that fills the pipe, and fronds that open towards the mouth.
        q = curve([(.001, h - .20), (w * .45, h - .23), (w * .80, h - .36), (w * .82, h - .55)], 8)
        t = np.linspace(0, TAU, 13)
        b.grid(lean(np.stack([q[:, :1] * np.cos(t), q[:, :1] * np.sin(t), np.repeat(q[:, 1:], 13, 1)], -1)), "frond", ["root"], np.ones((8, 1)), u=(0, .5))
        for k in range(7):
            g = k * 2.39996 + i
            o, e = A([np.cos(g), np.sin(g), 0]), A([0, 0, 1.])
            far = w * (.35 + .42 * (k / 6) ** .5)
            foot, high = o * far * .35 + e * (h - .26), h + .10 - .16 * k / 6 + .05 * r.random()
            line = lean(curve([foot, o * far * .8 + e * (h - .10), o * far * 1.05 + e * high], 6))
            b.tube(line, np.stack([w * .24 * np.sin(np.linspace(.6, np.pi, 6)) + .003, np.full(6, .004)], 1), "frond", ["root"], sides=4, up=o + e * .3, u=(.15, 1))
    b.clip("Idle", 5, {"top": sway(0, 0.)})


def halo(b):
    """A wing without tips: a closed ring, turned silver side to the star. It has no front but the one it flies with."""
    def skin(u, v, N):
        up = smooth(.54, .46, v)                             # v runs over the back first, then over the belly
        ray = np.abs(np.sin(u * np.pi * 36))
        c = mix((.90, .94, .98), (.86, .30, .40), 1 - up)
        return mix(c, (.30, .14, .30), ray ** 14 * .8), ray ** 8 * 3 + N(20) * .8, .3 + .3 * (1 - up)
    b.paint("skin", .5, 1, skin)
    b.paint("bead", .4, .3, lambda u, v, N: (mix((.95, .70, .30), (.45, .10, .24), smooth(.2, .8, u)), N(14) * 2, .4))
    n, m = 18, 73
    q = [b.bone(f"arc{i}", (.8 * np.cos((i + .5) / n * TAU), .8 * np.sin((i + .5) / n * TAU), .3)) for i in range(n)]
    t = np.linspace(0, TAU, m)
    a = np.linspace(0, TAU, 17)
    wide = .24 + .05 * np.cos(t)
    x = np.cos(a)
    thick = .030 * np.sin(a) * (1 - .55 * x)
    rad = .80 + wide[:, None] * x[None]
    G = np.stack([rad * np.cos(t)[:, None] * 1.0, rad * np.sin(t)[:, None] * 1.15, .3 + thick[None] + .05 * (x[None] ** 2) + .02 * np.sin(t * 9)[:, None] * np.maximum(x, 0)[None] ** 2], -1)
    k = t / TAU * n - .5
    w = np.zeros((m, n))
    i = np.floor(k).astype(int)
    w[np.arange(m), i % n] = 1 - (k - i)
    w[np.arange(m), (i + 1) % n] += k - i
    b.grid(G, "skin", q, w)
    for i in range(12):                                      # its small organs sit on the inner rim, in the shade of the wing
        f = i / 12 * TAU
        b.turned(swell(.045, .035, -.05), "bead", [q[int(i / 12 * n)]], sides=9, at=(.60 * np.cos(f), .60 * 1.15 * np.sin(f), .27))
    tangent = lambda i: (-np.sin((i + .5) / n * TAU), np.cos((i + .5) / n * TAU), 0)
    b.clip("Fly", .8, {e: sway(i, .42, 2 * TAU / n, tangent(i)) for i, e in enumerate(q)})
    b.clip("Glide", 3, {e: sway(i, .13, TAU / n, tangent(i)) for i, e in enumerate(q)})


# ---- The moon Pandora of the film «Avatar»: .8 g, thick damp air, no beasts by the model, nights of 23 hours. Own plants, not those of the film:
# what glows in them glows as fungi and small life of the Earth's seas do (examples/world/Layer.h lifeTone).

def spots(u, n, size, wide):
    """Round spots strewn over a rectangle: 1 in their middle. wide: how much wider round the body it is than along; size: share of its length."""
    near, _, which = cells(u.shape, np.random.default_rng(n), n, wide)
    return smooth(size, size * .35, near) * (.45 + .55 * np.random.default_rng(n + 1).random(n)[which % n])


def lantern(b):
    """Seven leaning stalks from one root, each with a bell of thin skin: the light sits in the throat and comes through the skin, and in dots down the stalk."""
    def bell(u, v, N):
        rib = smooth(.80, 1, np.abs(np.cos(v * TAU * 6)))
        net = smooth(.14, 0, np.abs(N(14, 2)))
        inside = smooth(.50, .56, u)
        c = mix(mix((.13, .30, .24), (.34, .22, .42), smooth(.10, .48, u)), (.10, .22, .20), rib * .6 + net * .3)
        c = mix(c, (.30, .62, .70), inside)
        own = np.clip(inside * (.55 + .45 * smooth(.55, .95, u)) + (1 - inside) * (.22 * smooth(.0, .4, u) + .35 * net * smooth(.1, .5, u) + .5 * smooth(.06, .0, np.abs(u - .49))) * (1 - .5 * rib), 0, 1)
        return c, rib * 3 + net * 1.5, np.where(inside > .5, .35, .5), own
    b.paint("bell", 1, .5, bell)

    def stalk(u, v, N):
        dots = spots(u, 60, .010, .10) * smooth(.05, .5, u)
        return mix(mix((.20, .17, .12), (.16, .30, .20), smooth(.0, .35, u) + .2 * N(9, 1.6, .2)), (.25, .60, .66), dots), N(14, 1.5, .15) * 2 + dots * 2, .7, dots
    b.paint("stalk", .5, .5, stalk)

    def blade(u, v, N):
        e = np.abs(v * 2 - 1)
        vein = smooth(.12, 0, np.abs(np.sin(u * 40 - e * 5))) * smooth(1, .2, e)
        edge = smooth(.88, .97, e) * smooth(1.0, .9, u)
        return mix(mix((.07, .20, .13), (.12, .33, .20), .5 + .5 * N(7)), (.24, .55, .40), vein * .5 + edge), vein * 2, .45, np.clip(.55 * vein * smooth(.2, .9, u) + .9 * edge, 0, 1)
    b.paint("blade", .5, .5, blade)
    rng, idle = np.random.default_rng(5), {}
    for i in range(7):
        a, high, out = i * 2.4, [3.3, 2.7, 2.2, 3.0, 1.7, 2.4, 1.3][i], [.5, .9, 1.0, .8, .9, .55, .8][i]
        d = A([np.cos(a), np.sin(a), 0])
        path = curve([d * .06 + (0, 0, -.25), d * out * .25 + (0, 0, high * .45), d * out * .7 + (0, 0, high * .93), d * out * 1.05 + (0, 0, high), d * (out * 1.28) + (0, 0, high * .90)], 22)
        s = np.linspace(0, 1, 22)
        c = b.chain(f"stalk{i}_", path, 3)
        b.tube(path, high * (.020 * (1 - s) ** .7 + .006 + .02 * np.exp(-s * 14)), "stalk", c, chained(22, 3), sides=8)
        r = .13 + .05 * high
        t = unit(path[-1] - path[-3])
        q = unit(t * .55 + A([0, 0, -1.0]))                    # the bell hangs: its mouth looks down
        side = unit(np.cross(q, (0, 1, .2)))
        lean = np.stack([side, np.cross(-q, side), -q], 1)
        prof = [(.001, .02), (r * .34, -.02), (r * .62, -r * .45), (r * .72, -r * 1.1), (r * .86, -r * 1.7), (r * 1.22, -r * 2.1), (r * 1.18, -r * 2.12), (r * .80, -r * 1.68), (r * .64, -r * 1.05), (r * .50, -r * .5), (.001, -r * .32)]
        b.turned(prof, "bell", [c[-1]], sides=36, at=path[-1], lean=lean, fine=3, shape=lambda u, x: 1 + (.06 * np.cos(x * 6)) * np.sin(u * np.pi))
        idle.update({n: times(sway(k + i * 1.7, .018 * (1 + k)), sway(k + i * 2.3, .014 * (1 + k), 0, (1, 0, 0))) for k, n in enumerate(c)})
    for i in range(11):                                      # a ring of long leaves at the root
        a, l = i * TAU / 11 + rng.random() * .3, .9 + .7 * rng.random()
        d, e = A([np.cos(a), np.sin(a), 0]), A([-np.sin(a), np.cos(a), 0])
        path = curve([d * .05 + (0, 0, -.1), d * l * .4 + (0, 0, l * .42), d * l * .8 + (0, 0, l * .46), d * l * 1.1 + (0, 0, l * .20)], 14)
        s = np.linspace(0, 1, 14)
        w = l * .10 * np.sin(np.pi * np.clip(s * .9 + .08, 0, 1)) ** .8 + .004
        x = np.linspace(-1, 1, 7)
        for face in (1, -1):
            G = path[:, None] + e * (w[:, None] * x[None] * face)[..., None] + A([0, 0, 1.]) * ((x ** 2)[None] * w[:, None] * .35 + face * .003)[..., None]
            b.grid(G, "blade", ["root"], np.ones((14, 1)), closed=False)
    b.clip("Idle", 7, idle)


def parasol(b):
    """A tree of tiers: thin umbrellas one under another on a leaning stem, and the light runs in their ribs and hangs from their rims in threads."""
    def roof(u, v, N):
        ray = smooth(.90, 1, np.abs(np.cos(v * TAU * 9 + .25 * np.sin(u * 9))))
        fork = smooth(.93, 1, np.abs(np.cos(v * TAU * 18 + .5))) * smooth(.22, .34, u)
        under = smooth(.50, .53, u)
        k = np.where(u < .5, u * 2, 2 - u * 2)                 # from the stem to the rim on both sides
        c = mix(mix((.06, .17, .15), (.13, .30, .20), .5 + .5 * N(8)), (.26, .20, .34), smooth(.6, 1, k) * .7)
        c = mix(c, (.16, .36, .38), under * .6)
        line = np.maximum(ray, fork * .8)
        dots = spots(u, 420, .012, 2.4) * smooth(.35, .6, k)
        own = np.clip(line * (.35 + .55 * under) * smooth(.05, .3, k) + dots * (.55 + .4 * under) + smooth(.93, 1, k) * .8, 0, 1)
        return mix(c, (.24, .58, .62), .6 * own), line * 3 + N(20), .5, own
    b.paint("roof", 1, .6, roof)

    def bark(u, v, N):
        crack = smooth(.12, 0, np.abs(N(11, 1.8, .25)))
        return mix(mix((.13, .10, .09), (.27, .22, .19), .5 + .5 * N(7, 1.6, .15)), (.20, .50, .36), crack * .5 * smooth(.6, 0, u)), N(12, 1.5, .15) * 4 - crack * 3, .85, crack * smooth(.75, .0, u) * .85
    b.paint("bark", .6, .4, bark)
    b.paint("thread", .3, .4, lambda u, v, N: (mix((.12, .24, .22), (.30, .66, .74), smooth(.2, 1, u)), 0 * u, .4, np.clip(.15 + .5 * u + .5 * smooth(.8, 1, u), 0, 1)))
    H, n = 9.0, 26
    stem = curve([(0, 0, -.4), (.25, .05, H * .25), (-.15, .2, H * .55), (.2, -.1, H * .82), (.1, 0, H)], n)
    c = b.chain("stem", stem, 4)
    s = np.linspace(0, 1, n)
    b.tube(stem, .20 * (1 - s) ** .7 + .05 + .30 * np.exp(-s * 16), "bark", c, chained(n, 4), sides=14, shape=lambda u, a: 1 + .16 * np.sin(a * 5 + u * 6) * np.exp(-u * 5))
    idle = {q: times(sway(i, .008), sway(i + 1, .006, 0, (1, 0, 0))) for i, q in enumerate(c)}
    rng = np.random.default_rng(9)
    for i, (at, R) in enumerate(((1.0, 2.5), (.80, 3.1), (.62, 2.6), (.45, 1.8), (.31, 1.1))):
        p = along(stem, at)
        k = b.bone(f"tier{i}", p, c[min(3, int(at * 4))])
        prof = [(.03, .10)] + [(R * x, .10 * (1 - x) - R * .16 * x ** 2.2) for x in (.15, .3, .5, .7, .88, 1)] + [(R * x, .02 * (1 - x) - R * .175 * x ** 2.2) for x in (.985, .85, .65, .45, .25, .1)] + [(.03, -.02)]
        wave = lambda u, a, i=i: 1 + (.05 * np.cos(a * 9) + .07 * np.sin(a * 2 + i)) * np.sin(np.pi * u) ** 2
        lean = A([[1, 0, .10 * np.cos(i * 2.1)], [0, 1, .10 * np.sin(i * 2.1)], [-.10 * np.cos(i * 2.1), -.10 * np.sin(i * 2.1), 1]])
        b.turned(prof, "roof", [k], sides=54, at=p, lean=lean, fine=2, shape=wave)
        idle[k] = times(sway(i * 1.3, .022), sway(i * 1.3 + 1, .018, 0, (1, 0, 0)))
        for j in range(int(9 * R / 1.6)):                        # threads from the rim
            a = j * 2.4 + i
            f = .72 + .24 * rng.random()
            top = p + lean @ A([R * f * np.cos(a), R * f * np.sin(a), .0 - R * .175 * f ** 2.2])
            l = .5 + 1.1 * rng.random()
            b.tube(np.stack([top + (0, 0, .03), top + (.02, .01, -l * .4), top + (0, .02, -l * .85), top + (0, .02, -l)]), [.010, .008, .012, .026], "thread", [k], sides=5)
    b.clip("Idle", 9, idle)


# ---- Okalina: rivers of molten rock, .34 g, no water. The model allows no life there; these are drawn for a place where only heat and sulphur are plenty.

def scaler(b):
    """Grazes on sulphur at the banks: a high back under slates of set lava, open between them like a stove's doors to let the heat out, on six thick legs."""
    def slates(u, v, N):
        row = np.clip(u * 9 + (.17 * N(7) + .05 * N(30)) * smooth(0, .1, u), 0, 8.999)           # broken by hand, not cut
        n = np.floor(row)
        ring = row - n
        cut = np.abs(np.modf(v * 14 + .5 * (n % 2) + 1 + .16 * N(9) + .05 * N(34))[0] - .5) * 2      # slates lie like those of a roof, each row half a step aside
        lip = smooth(.80, .97, ring) * smooth(.98, .6, cut)
        gap = np.maximum(smooth(.93, .985, cut), smooth(.05, .0, ring)) * smooth(.04, .16, u)
        c = mix((.085, .080, .080), (.20, .185, .175), smooth(-.6, .9, N(7)))
        c = mix(c, (.46, .22, .10), smooth(.35, .9, N(5)) * .55)                      # rust, and pale salts of sulphur along the lips
        c = mix(c, (.72, .62, .30), lip * smooth(.1, .8, N(9)) * .7)
        hot = gap * smooth(-.5, .7, N(4))
        c = mix(mix(c, (.05, .035, .03), gap), (.62, .13, .03), hot)
        return c, ring * 13 - gap * 9 + N(44) * 1.6 + N(14) * 1.4, .62 + .2 * N(12) * (1 - gap), hot * .9
    def hide(u, v, N):
        k = np.abs(np.sin(u * 40 + N(6) * 2.5))
        c = mix((.15, .125, .115), (.27, .20, .165), smooth(-.5, .8, N(9)))
        return mix(c, (.075, .06, .058), (1 - k) ** 3 * .7), k * 3 + N(40) * 1.6, .78
    b.paint("slates", 1, .52, slates)
    b.paint("hide", .5, .40, hide)
    b.paint("horn", .28, .22, lambda u, v, N: (mix((.10, .09, .085), (.42, .37, .30), smooth(.3, 1, u)) * (1 + .15 * N(12))[..., None], np.sin(u * 50) * 1.6 + N(30), .45))
    b.paint("eye", .12, .12, lambda u, v, N: (mix((.02, .02, .02), (.9, .45, .1), smooth(.45, .35, u) * smooth(.12, .2, u)), 0, .2))
    b.bone("trunk", (0, 0, 1.25))
    oval = lambda u, a: 1 / np.sqrt((np.cos(a) / 1.62) ** 2 + (np.sin(a) / .92) ** 2) * (1 + .05 * np.cos(a * 2) - .04 * np.cos(a))
    b.turned([(.001, 2.18), (.24, 2.15), (.52, 2.02), (.78, 1.78), (.95, 1.46), (1.02, 1.16), (.985, 1.02), (.93, .99)], "slates", ["trunk"], sides=96, fine=9, shape=lambda u, a: oval(u, a) * (1 + .020 * (np.modf(u * 9)[0] - .5) * smooth(.05, .3, u)))
    shell = b.last
    b.turned([(.945, 1.06), (.90, .92), (.70, .78), (.40, .72), (.001, .70)], "hide", ["trunk"], sides=48, fine=4, shape=oval)
    trunk = Skin(shell, b.last)
    neck = [b.bone("neck", (1.42, 0, 1.22), "trunk")]
    neck.append(b.bone("head", (1.86, 0, 1.02), "neck"))
    x = np.linspace(0, 1, 18)
    path = curve([(1.25, 0, 1.30), (1.55, 0, 1.22), (1.86, 0, 1.02), (2.12, 0, .80), (2.30, 0, .66)], 18)
    b.tube(path, np.stack([.40 - .10 * smooth(0, .6, x) + .10 * smooth(.62, .95, x), .36 - .10 * smooth(0, .6, x) - .13 * smooth(.6, 1, x)], 1) * np.sqrt(np.clip(1 - (1 - (1 - x) / .12).clip(0) ** 2, 1e-4, 1))[:, None], "hide", ["trunk", *neck], np.stack([smooth(.35, .1, x), smooth(.1, .35, x) * smooth(.75, .5, x), smooth(.5, .75, x)], 1) + 1e-6, sides=20, out=(trunk, "trunk", .14))
    t = np.linspace(0, 1, 9)                                                                     # a blade of horn before the mouth, to scrape the rock with
    for k in (1, -1):
        a = np.linspace(-1.15, 1.15, 17)
        thick = np.minimum(1, 4 * np.minimum(t, 1 - t))[:, None] * np.minimum(1, 4 * (1 - np.abs(a) / 1.15))[None]      # the sheets meet along the whole edge
        r = .3875 + k * .0125 * thick
        G = np.stack([2.16 + r * np.cos(a)[None] * (.35 + .42 * t[:, None]), r * np.sin(a)[None] * (1 + .12 * t[:, None]), .86 - .50 * t[:, None] + k * .012 * (1 - t[:, None]) * thick + 0 * a[None]], -1)
        b.grid(G if k > 0 else G[:, ::-1], "horn", ["head"], np.ones((9, 1)), closed=False)
    b.turned([(.001, 1.30), (.18, 1.27), (.31, 1.15), (.35, 1.02), (.30, .96), (.001, .95)], "slates", ["head"], sides=36, fine=4, at=(1.98, 0, .02), shape=lambda u, a: 1 + .28 * np.cos(a) ** 2, u=(0, .45))
    for y in (-1, 1):
        for i in range(3):
            b.turned(swell(.035, .035, -.035), "eye", ["head"], sides=10, at=(2.20 - i * .10, y * (.285 + i * .035), .93 + i * .03))
    shut = lambda s: np.sqrt(np.clip(1 - (1 - s / .16).clip(0) ** 2 - (1 - (1 - s) / .05).clip(0) ** 2, 1e-4, 1))      # round ends, no open pipe to look into
    legs = []
    for i, x0 in enumerate((.92, .02, -.90)):
        for y in (-1, 1):
            H, K, F = A([x0, y * .58, 1.02]), A([x0 + (.10 if i == 0 else -.08), y * .86, .62]), A([x0, y * .90, .10])
            n = f"femur{i}{y}", f"tibia{i}{y}", f"toe{i}{y}"
            b.bone(n[0], H, "trunk"), b.bone(n[1], K, n[0]), b.bone(n[2], F, n[1])
            p, s = curve([H + (0, 0, .16), (H + K) / 2 + (0, y * .05, .05), K, (K + F) / 2, F + (0, 0, .02)], 25), np.linspace(0, 1, 25)
            b.tube(p, (.25 - .10 * smooth(0, .75, s) + .03 * np.exp(-((s - .5) / .1) ** 2)) * shut(s), "hide", n, np.stack([smooth(.58, .42, s), smooth(.42, .58, s) * smooth(1, .88, s), smooth(.88, 1, s)], 1) + 1e-6, sides=16, out=(trunk, "trunk", .13))
            b.pad(F, A([.25, y, 0]), .19, .20, "horn", n[2], toes=4, sides=28)
            legs.append((*n, (.5 if (i % 2) ^ (y > 0) else 0) + i * .04))
    nod = lambda a, w=0.: {"neck": sway(w, a, 1), "head": sway(w + .6, a * .8, 1)}
    b.legs(legs, SPEED["okalina.scaler"], 2.2, .64, .13, .025, tilt=nod(.05))
    b.clip("Idle", 7, {"trunk": sway(0, .008), "neck": times(about((0, 1, 0), .26), sway(0, .07)), "head": sway(1, .16, 1, (0, 0, 1), 2)})


def ashwing(b):
    """Never lands: hangs in the hot wind that rises from the melt on one wide sail, sifts sulphur out of the smoke with the fringe under it and trails a long tail that keeps it straight."""
    span, n, m = 7.4, 41, 25
    def sail(u, v, N):
        over = smooth(.54, .46, v)
        rib = np.abs(np.sin(u * np.pi * 14)) ** 10
        c = mix((.62, .30, .16), (.13, .105, .10), over)
        c = mix(c, (.92, .55, .22), smooth(.2, .9, N(5)) * .35 * (1 - over))
        return mix(c, (.07, .055, .052), rib * .8), rib * 4 + N(30) * .7, .55
    b.paint("sail", .62, .99, sail)
    b.paint("body", .25, .5, lambda u, v, N: (mix((.16, .13, .12), (.44, .26, .16), smooth(-.3, .8, N(7) + np.sin(u * 40) * .3)), np.sin(u * 90) * 2 + N(24), .6))
    b.paint("eye", .12, .12, lambda u, v, N: (mix((.02, .02, .02), (.95, .75, .3), smooth(.4, .3, u)), 0, .2))
    b.bone("trunk", (0, 0, .6))
    side = np.linspace(-1, 1, n)
    out = {y: [b.bone(f"wing{y}{i}", (.15 - .5 * ((i + .5) / 5) ** 2, y * span / 2 * (i + .15) / 5, .66 + .28 * ((i + .15) / 5) ** 2), "trunk" if not i else f"wing{y}{i - 1}") for i in range(5)] for y in (-1, 1)}
    names = ["trunk", *out[-1], *out[1]]
    w = np.zeros((n, 11))
    for j, q in enumerate(side):
        k = abs(q) * 5 - .15
        i = int(np.floor(k))
        f = k - i
        o = 1 if q < 0 else 6
        w[j, 0 if i < 0 else o + min(i, 4)] += 1 - f if i >= 0 else 1 - max(f - .5, 0)
        w[j, o + min(max(i + 1, 0), 4)] += f if i >= 0 else max(f - .5, 0)
    a = np.linspace(0, TAU, m)
    chord = 1.25 * np.sqrt(np.maximum(1 - np.abs(side) ** 2.4, 0)) + .03
    c, d = np.cos(a), np.sin(a)
    X = .15 - .5 * side ** 2
    G = np.stack([X[:, None] + chord[:, None] * (c[None] * .5 - .12), np.repeat(side[:, None] * span / 2, m, 1), .66 + .28 * side[:, None] ** 2 + .035 * d[None] * chord[:, None] + .16 * chord[:, None] * (1 - c[None] ** 2) * .5 - .05 * np.cos(side * 14 * np.pi)[:, None] * smooth(.2, -1, c)[None]], -1)
    b.grid(G, "sail", names, w)
    b.tube(curve([(.95, 0, .60), (.70, 0, .63), (.2, 0, .62), (-.6, 0, .60), (-1.1, 0, .62)], 26), .05 + .17 * np.sin(np.linspace(.12, np.pi * .97, 26)) ** .8, "body", ["trunk"], sides=16)
    trunk = Skin(b.last)
    tail = b.chain("tail", A([(-1.0 - .28 * i, 0, .62) for i in range(14)], float), 8, "trunk")
    s = np.linspace(0, 1, 28)
    b.tube(np.stack([-1.0 - 3.64 * s, 0 * s, .62 + 0 * s], 1), np.stack([.055 - .042 * s, .055 - .042 * s + .16 * np.exp(-((s - .93) / .05) ** 2)], 1), "body", tail, chained(28, 8), sides=9)
    comb = [b.bone(f"comb{i}", (.45 - .16 * i, 0, .50), "trunk") for i in range(8)]                  # the fringe
    for i, q in enumerate(comb):
        for y in (-1, 1):
            t = np.linspace(0, 1, 9)
            b.tube(np.stack([.45 - .16 * i - .20 * t ** 2, y * (.06 + .22 * t ** .7), .50 - (.62 - .05 * i) * t], 1), .020 * (1 - .8 * t), "body", [q], sides=6, out=(trunk, "trunk", .03))
    for y in (-1, 1):
        for i in range(2):
            b.turned(swell(.035, .035, -.035), "eye", ["trunk"], sides=9, at=(.84 - i * .11, y * (.10 + i * .035), .67))
    def beat(amp):
        turns = {q: sway(i, amp * (1, .8, .8, .9, 1.1)[i], .5, (y, 0, 0)) for y in (-1, 1) for i, q in enumerate(out[y])}
        turns |= {q: times(sway(i, amp * .45, .6), sway(i, amp * .3, .5, (0, 0, 1))) for i, q in enumerate(tail)}
        return turns | {q: sway(i, amp * .8, .5) for i, q in enumerate(comb)}
    b.clip("Fly", 2.6, beat(.20))
    b.clip("Glide", 5, beat(.07))


SPEED = {"nox.tripod": .9, "grava.disc": .35, "grava.rug": .12, "lethe.strider": 1.9, "vihor.wheel": 2.2, "quartz.mirror": .55, "okalina.scaler": .55}
KINDS = {"aera.drifter": drifter, "aera.ribbon": ribbon, "aera.kite": kite, "nox.dish": dish, "nox.tripod": tripod, "nox.rotor": rotor, "grava.disc": disc, "grava.rug": rug, "grava.dome": dome,
         "lethe.strider": strider, "lethe.helix": helix, "lethe.comb": comb, "vihor.wheel": wheel, "vihor.net": net, "vihor.salt": salt, "quartz.mirror": mirror, "quartz.organ": organ, "quartz.halo": halo,
         "pandora.lantern": lantern, "pandora.parasol": parasol, "okalina.scaler": scaler, "okalina.ashwing": ashwing}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("out", type=Path)
    p.add_argument("--only", nargs="*", default=list(KINDS))
    p.add_argument("--size", type=int, default=1024)
    a = p.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for i, (name, make) in enumerate(KINDS.items()):
        if name in a.only:
            b = Body(100 + i)
            make(b)
            b.write(a.out / f"{name}.glb", a.size)


if __name__ == "__main__":
    main()
