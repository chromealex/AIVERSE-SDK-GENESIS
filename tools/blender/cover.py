"""What lies on the ground and what it is made of, close up: leaves, needles, twigs, moss, snow, clay, lava, bark ...

    pip install bpy numpy pillow
    python3 tools/blender/cover.py OUT_DIR [--only NAME,NAME] [--size 1024]

The same kind of pictures as tools/blender/ground.py and in the same format (its head describes the files): a bed
of heights with modelled things on it, photographed from straight above. Everything is made here, no photograph and
no foreign model goes in. One difference: the green channel of <patch>_tone.webp is a place in the palette of three
colours the material has in examples/atlas/macro/library.json (0 the first, .5 the second, 1 the third), so that a
planet with red plants gets red litter from the same picture.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import json
import math
import sys
from pathlib import Path

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ground                                              # noqa: E402
from surfaces import cracks, fbm, lattice, smooth          # noqa: E402

TAU = 2 * math.pi


# ---- things: arrays of vertices, triangles and the look of a vertex (brightness, place in the palette)
def strip(points, across, wide, normals_up=0.):
    """A ribbon with a raised middle along points; across: unit side vectors, wide: half width at each point."""
    up = np.array([0, 0, 1.]) * normals_up
    v = np.concatenate([points - across * wide[:, None], points + up * wide[:, None], points + across * wide[:, None]])
    n = len(points); i = np.arange(n - 1); f = []
    for a in (0, n):
        f += [np.stack([a + i, a + i + 1, a + n + i + 1], 1), np.stack([a + i, a + n + i + 1, a + n + i], 1)]
    return v, np.concatenate(f)


def tube(points, radius, sides=7):
    n = len(points); d = np.gradient(points, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True) + 1e-12
    a = np.cross(d, [0, 0, 1.]); a /= np.linalg.norm(a, axis=1, keepdims=True) + 1e-9; b = np.cross(d, a)
    t = np.arange(sides) * TAU / sides; v = points[:, None] + radius[:, None, None] * (np.cos(t)[None, :, None] * a[:, None] + np.sin(t)[None, :, None] * b[:, None])
    i, j = np.meshgrid(np.arange(n - 1), np.arange(sides), indexing="ij"); p, q = i * sides + j, i * sides + (j + 1) % sides
    f = np.concatenate([np.stack([p, q, q + sides], -1).reshape(-1, 3), np.stack([p, q + sides, p + sides], -1).reshape(-1, 3)])
    return v.reshape(-1, 3), f


def join(parts):
    v, f, k, at = [], [], [], 0
    for a, b, c in parts:
        v.append(a); f.append(b + at); k.append(np.broadcast_to(c, (len(a), 2))); at += len(a)
    return np.concatenate(v), np.concatenate(f), np.concatenate(k).astype(float)


def leaf(rng, kind):
    """A dead leaf one unit long: outline, folded along its rib, curled, with veins, worn spots and holes in its rim."""
    n, m = 72, 15; s, t = np.meshgrid(np.linspace(0, 1, n), np.linspace(-1, 1, m), indexing="ij")
    w = {"oak": .30 * np.sin(np.pi * np.clip(s, 0, 1) ** .85) ** .7 * (.42 + .72 * np.abs(np.sin(s * np.pi * 4.4 + .35 * np.sign(t))) ** .6) * (.62 + .62 * s),
         "beech": .29 * np.sin(np.pi * s ** .8) ** .85 * (1 + .02 * np.sin(s * TAU * 14)),
         "willow": .10 * np.sin(np.pi * s ** .75) ** .8}[kind]
    w = np.maximum(w, .008); x, y = s - .5, t * w
    fold, roll, bow = rng.uniform(-.1, .5), rng.uniform(-2.2, 2.6), rng.uniform(-.7, .9)
    vein = np.abs(((s * (9 if kind != "oak" else 7) - np.abs(t) * 1.3) % 1) - .5) * 2; rib = np.exp(-(t * w / .012) ** 2)
    z = fold * np.abs(y) + roll * y * y * (1 + .8 * s) + bow * (s - .5) ** 2 + .03 * np.sin(s * 9 + rng.uniform(0, 6)) * t + .006 * vein * np.abs(t) + .010 * rib
    z += .035 * (fbm(s * .99, (t + 1) * .495, 3, 3, int(rng.integers(1e6)), 3) - .5)
    spot = smooth(.56, .70, fbm(s * .99, (t + 1) * .495, 5, 5, int(rng.integers(1e6)), 4)); tone = .92 + .12 * vein - .35 * spot * rng.random() + .28 * rib; tone *= .80 + .2 * smooth(0, .22, 1 - np.abs(t))
    v = np.stack([x, y, z], -1).reshape(-1, 3); i, j = np.meshgrid(np.arange(n - 1), np.arange(m - 1), indexing="ij"); p = i * m + j
    f = np.concatenate([np.stack([p, p + m, p + m + 1], -1).reshape(-1, 3), np.stack([p, p + m + 1, p + 1], -1).reshape(-1, 3)])
    q = np.linspace(-.5, -.5 - rng.uniform(.15, .4), 7); stalk = np.stack([q, .10 * (q + .5) ** 2 * rng.uniform(-6, 6), z[0, m // 2] + (q + .5) * rng.uniform(-.2, .3)], 1)
    a, b = tube(stalk, np.full(7, .008), 5)
    return join([(v, f, np.stack([tone.ravel(), np.clip(.74 - .4 * spot.ravel() + rng.uniform(-.25, .25), 0, 1)], 1)), (a, b, (.8, .45))])


def needles(rng, pair=True):
    parts = []; base = rng.uniform(-.06, .06)
    for side in ((-1, 1) if pair else (0,)):
        q = np.linspace(0, 1, 12); a = side * rng.uniform(.02, .10) + base; bend = rng.uniform(-.22, .22)
        p = np.stack([q - .5, a * q + bend * q * q, .02 + .05 * q * (1 - q) * rng.uniform(-1, 1)], 1); across = np.stack([-np.gradient(p[:, 1]), np.gradient(p[:, 0]), 0 * q], 1); across /= np.linalg.norm(across, axis=1, keepdims=True)
        v, f = strip(p, across, .0125 * np.minimum(1, (1.02 - q) * 9) * (1 if pair else 1.5), .9); parts.append((v, f, np.stack([np.r_[.8 + 0 * q, 1.15 + 0 * q, .8 + 0 * q], np.full(36, rng.uniform(.6, .9))], 1)))
    if pair:
        v, f = tube(np.stack([np.linspace(-.53, -.47, 4), 0 * np.arange(4.), .02 + 0 * np.arange(4.)], 1), np.array([.010, .017, .017, .012]), 5); parts.append((v, f, (.6, .35)))
    return join(parts)


def twig(rng, depth=0):
    """A dry branch one unit long with side shoots and scars of buds."""
    n = 40; q = np.linspace(0, 1, n); turn = np.interp(q, np.linspace(0, 1, 9), rng.normal(0, .34, 9)) + rng.normal(0, .05, n); lift = np.interp(q, np.linspace(0, 1, 6), rng.normal(0, .3, 6))
    walk = np.cumsum(np.stack([turn, lift], 1), 0) / n * 2; walk -= walk[0] + q[:, None] * (walk[-1] - walk[0]) * .8
    p = np.stack([q - .5, walk[:, 0] * .5, walk[:, 1] * .22], 1); thick = rng.uniform(.011, .022) * (1 if depth == 0 else .75)
    knots = np.exp(-(((q * rng.integers(6, 11) + .3) % 1 - .5) / .09) ** 2); r = thick * (1.05 - .72 * q) * (1 + .28 * knots)
    v, f = tube(p, r, 9); around = np.tile(np.arange(9), n); along = np.repeat(q, 9)
    tone = .92 + .25 * (lattice((n, 9), int(rng.integers(1e6))).ravel() - .5) + .16 * np.sin(around * TAU / 9 * 3 + along * 5) - .25 * np.repeat(knots, 9)
    parts = [(v, f, np.stack([tone, np.full(len(v), rng.uniform(.25, .6))], 1))]
    if depth < 2:
        for _ in range(rng.integers(2, 6) if depth == 0 else rng.integers(0, 3)):
            at = int(rng.integers(6, n - 4)); a = rng.choice((-1, 1)) * rng.uniform(.45, 1.05); size = rng.uniform(.16, .42) * (1.1 - q[at] * .6)
            u, g, k = twig(rng, depth + 1); u = (u + [.5, 0, 0]) * size; c, d = math.cos(a), math.sin(a); u[:, :2] = u[:, :2] @ np.array([[c, d], [-d, c]]); u[:, 2] *= 1.2
            parts.append((u + p[at], g, k))
    return join(parts)


def moss(rng, tall):
    """A shoot of moss seen from above: a star of pointed leaves in rising whorls, height tall in radii."""
    parts = []; count = 26
    for i in range(count):
        a = i * 2.39996 + rng.uniform(-.2, .2); h = i / count; reach = (1.05 - .72 * h) * rng.uniform(.8, 1.15); q = np.linspace(0, 1, 5); d = np.array([math.cos(a), math.sin(a)])
        lift = h * tall + (.35 + .5 * h) * q * reach - .35 * q * q * (1 - h); p = np.stack([d[0] * q * reach, d[1] * q * reach, lift], 1); across = np.tile([-d[1], d[0], 0], (5, 1))
        v, f = strip(p, across, .135 * np.array([.7, 1, .8, .45, .02]), .5); tone = .55 + .55 * h + .28 * q; parts.append((v, f, np.stack([np.tile(tone, 3), np.full(15, .55 + .45 * h)], 1)))
    return join(parts)


def blade(rng):
    q = np.linspace(0, 1, 18); bend = rng.uniform(-.8, .8); a = bend * (q - .5); x = np.cumsum(np.cos(a)) / 18; y = np.cumsum(np.sin(a)) / 18
    p = np.stack([x - x.mean(), y - y.mean(), .04 * np.sin(q * rng.uniform(3, 8))], 1); across = np.stack([-np.sin(a), np.cos(a), .25 * np.sin(q * 5)], 1)
    # Seven veins along a folded blade: seen from three centimetres they are what a blade is made of.
    rows = 29; u = np.linspace(-1, 1, rows); wide = .0135 * np.minimum(1, (1.02 - q) * 4); vein = np.cos(u * np.pi * 7) * .5 + .5; up = -.35 * (1 - np.abs(u)) + .055 * vein; n = np.array([0, 0, 1.])
    v = (p[None] + across[None] * (u[:, None] * wide)[..., None] + n * (up[:, None] * wide)[..., None]).reshape(-1, 3); k = np.arange(rows - 1)[:, None] * 18 + np.arange(17); f = np.stack([k, k + 1, k + 19, k + 18], -1).reshape(-1, 4); f = np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]])
    tone = (.72 + .34 * vein + .06 * np.abs(u))[:, None] * (.85 + .3 * lattice((18,), int(rng.integers(1e6)))); place = np.clip(rng.uniform(.5, .85) + .22 * vein[:, None] + 0 * tone, 0, 1)
    return join([(v, f, np.stack([tone.ravel(), place.ravel()], 1))])


def shell(rng):
    """Half of a cockle, ribbed, with growth lines; one unit wide."""
    n, m = 26, 41; r, a = np.meshgrid(np.linspace(.02, 1, n), np.linspace(-1.25, 1.25, m), indexing="ij")
    rib = np.abs(np.sin(a * 11)); x, y = .55 * r * np.sin(a) * (1 + .15 * np.cos(a)), .55 * r * np.cos(a) - .28; z = .30 * np.sqrt(np.clip(1 - (2 * r - .75) ** 2 / 1.6, 0, 1)) * (.35 + .65 * np.cos(a) ** .5) + .012 * rib * r
    tone = .85 + .22 * rib + .16 * np.sin(r * 34) * r; p = np.arange(n - 1)[:, None] * m + np.arange(m - 1)[None]; f = np.concatenate([np.stack([p, p + m, p + m + 1], -1).reshape(-1, 3), np.stack([p, p + m + 1, p + 1], -1).reshape(-1, 3)])
    return join([(np.stack([x, y, z], -1).reshape(-1, 3), f, np.stack([tone.ravel(), np.clip(.5 + .5 * np.sin(r * 9 + rng.uniform(0, 6)), 0, 1).ravel()], 1))])


STONES = {}


def stones(kind):
    """The stones of ground.py, lighter, with a grain of their own; radius one."""
    if kind not in STONES:
        out = []
        for i in range(ground.EACH):
            ob = ground.stone(ground.KINDS.index(kind) * ground.EACH + i); levels = []
            for n in (90, 420, 5000):
                c = ob.copy(); c.data = ob.data.copy(); bpy.context.scene.collection.objects.link(c); ground.modify(c, "DECIMATE", ratio=min(1, n / len(c.data.polygons)), use_collapse_triangulate=True)
                v = np.array([w.co[:] for w in c.data.vertices]); f = np.array([t.vertices[:] for t in c.data.polygons if len(t.vertices) == 3]); grain = np.sin(v @ np.array([9.1, 4.7, 13.3]) + 2 * np.sin(v @ np.array([3.1, 8.3, 2.2])))
                levels.append((v, f, np.stack([1 + .07 * grain, 0 * grain], 1))); bpy.data.objects.remove(c)
            bpy.data.objects.remove(ob); out.append(levels)
        STONES[kind] = out
    return STONES[kind]


class Heap:
    """Things laid on a bed, repeated across the edges of the patch."""
    def __init__(self, side, bed, rng):
        self.L, self.bed, self.rng, self.v, self.f, self.k, self.n, self.taken = side, bed, rng, [], [], [], 0, []

    def height(self, x, y): return float(self.bed(np.array([[x / self.L % 1]]), np.array([[y / self.L % 1]]))[0, 0])

    def put(self, thing, size, x, y, z, turn, tilt=(0, 0), tone=1., place=None, flat=1.):
        v, f, k = thing; v = v * size * [1, 1, flat]; a, b = tilt; c, s = math.cos(a), math.sin(a); v = v @ np.array([[1, 0, 0], [0, c, s], [0, -s, c]]); c, s = math.cos(b), math.sin(b); v = v @ np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
        c, s = math.cos(turn), math.sin(turn); v = v @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]]) + [x, y, z]; k = k * [tone, 1]
        if place is not None: k = np.stack([k[:, 0], np.full(len(k), place)], 1)
        lo, hi = v[:, :2].min(0), v[:, :2].max(0); L = self.L
        for dx in (-L, 0, L):
            for dy in (-L, 0, L):
                if hi[0] + dx > -.03 * L and lo[0] + dx < 1.03 * L and hi[1] + dy > -.03 * L and lo[1] + dy < 1.03 * L:
                    self.v.append(v + [dx, dy, 0]); self.f.append(f + self.n); self.k.append(k); self.n += len(v)

    def scatter(self, things, count, size, lift=(0, 0), tilt=.2, tone=(.8, 1.2), place=None, flat=1., power=0., where=None, apart=0., turn=(0, TAU)):
        """size: smallest and largest, power: how much rarer the large ones are; place: range in the palette; apart: distance to others in sizes."""
        r = self.rng; done = 0
        for _ in range(count):
            u = r.random(); s = size[0] + (size[1] - size[0]) * u if power <= 0 else min(size[0] * (1 - u * (1 - (size[0] / size[1]) ** power)) ** (-1 / power), size[1])
            for _ in range(14):
                x, y = r.random(2) * self.L
                if where is not None and r.random() > float(where(np.array([[x / self.L]]), np.array([[y / self.L]]))[0, 0]): continue
                if apart and self.taken:
                    t = np.array(self.taken); d = np.abs(t[:, :2] - (x, y)); d = np.minimum(d, self.L - d)
                    if (np.hypot(d[:, 0], d[:, 1]) < (t[:, 2] + s) * apart).any(): continue
                break
            else:
                continue
            if apart: self.taken.append((x, y, s))
            thing = things[r.integers(len(things))]
            if isinstance(thing, list): thing = thing[2 if s > self.L * .05 else 1 if s > self.L * .010 else 0]
            self.put(thing, s, x, y, self.height(x, y) + r.uniform(*lift), r.uniform(*turn), r.normal(0, tilt, 2) if tilt else (0, 0), r.uniform(*tone), None if place is None else r.uniform(*place), flat); done += 1
        return done


# ---- the materials: each returns side, bed(x, y), look(x, y, height) -> brightness, place in the palette, and a heap
def ridged(x, y, n, seed, o=5): return 1 - np.abs(fbm(x, y, n, n, seed, o) * 2 - 1)


def steps(v, sharp=.8): f = np.floor(v); return f + smooth(sharp, 1, v - f)


def cells(x, y, n, seed, jitter=1., wob=.0):
    """Distance to the nearest point of n by n, to the border and the number of the cell."""
    wx, wy = x * n + wob * (fbm(x, y, n, n, seed + 7, 4) - .5) * 2, y * n + wob * (fbm(x, y, n, n, seed + 8, 4) - .5) * 2
    px, py, pr = (lattice((n, n), seed + k) for k in range(3)); i, j = np.floor(wx).astype(int), np.floor(wy).astype(int); a, b, who = np.full_like(wx, 9.), np.full_like(wx, 9.), np.zeros_like(wx)
    for dj in range(-2, 3):
        for di in range(-2, 3):
            q, p = np.mod(j + dj, n), np.mod(i + di, n); d = np.hypot(i + di + .5 + (px[q, p] - .5) * jitter - wx, j + dj + .5 + (py[q, p] - .5) * jitter - wy); b = np.minimum(b, np.maximum(d, a)); near = d < a; who = np.where(near, pr[q, p], who); a = np.minimum(a, d)
    return a, b - a, who


def bubbles(x, y, n, seed, share, deep=1.):
    d, _, who = cells(x, y, n, seed); r = .46 * (who / share) ** .5; return np.where(who < share, -deep * np.sqrt(np.clip(1 - (d / np.maximum(r, .02)) ** 2, 0, 1)) * r, 0) / n


GRIT = lambda x, y, s=9: .93 + .14 * fbm(x, y, 9, 9, s, 4) + .20 * (fbm(x, y, 200, 200, s + 1, 2) - .5)
SOIL = lambda side: lambda x, y: side * (.016 * fbm(x, y, 4, 4, 31, 5) + .006 * fbm(x, y, 24, 24, 32, 4, .65) + .002 * fbm(x, y, 110, 110, 33, 3))
THINGS = {}


def things(name, make, count=10):
    if name not in THINGS: rng = np.random.default_rng(sum(map(ord, name)) * 77 + 5); THINGS[name] = [make(rng) for _ in range(count)]
    return THINGS[name]


def litter(h):
    oak, beech = things("oak", lambda r: leaf(r, "oak")), things("beech", lambda r: leaf(r, "beech"))
    h.scatter(things("twig", twig), 10, (.10, .30), (.002, .008), .05, (.7, 1.0))
    h.scatter(oak + beech, 420, (.05, .10), (.000, .008), .16, (.45, .8), (.25, .6)); h.scatter(oak + beech, 330, (.055, .115), (.006, .015), .20, (.65, 1.1), (.45, .85)); h.scatter(oak + beech + oak, 130, (.06, .12), (.014, .022), .24, (.85, 1.3), (.6, 1))
    h.scatter(things("twig", twig), 9, (.08, .22), (.018, .026), .06, (.8, 1.2))


def conifer(h):
    pairs, single = things("pair", needles, 14), things("single", lambda r: needles(r, False), 14)
    h.scatter(pairs, 1500, (.030, .060), (.000, .005), .10, (.45, .8), (.2, .6)); h.scatter(pairs + single, 1500, (.022, .062), (.004, .010), .12, (.7, 1.1), (.4, .85)); h.scatter(pairs, 520, (.035, .065), (.009, .014), .14, (.9, 1.35), (.55, 1))
    h.scatter(things("twig", twig), 9, (.05, .16), (.006, .012), .05, (.75, 1.1))


def branches(h):
    t = things("twig", twig, 14); h.scatter(things("oak", lambda r: leaf(r, "oak")), 60, (.05, .09), (0, .006), .15, (.5, .9), (.3, .7)); h.scatter(stones("plate"), 260, (.006, .022), (-.001, .002), .25, (.6, 1.1), (.2, .6), .5, 1.6)
    h.scatter(t, 60, (.12, .30), (.002, .010), .04, (.6, 1.)); h.scatter(t, 34, (.25, .62), (.008, .020), .04, (.75, 1.2)); h.scatter(t, 8, (.6, .95), (.020, .030), .03, (.9, 1.25))


MOUND = lambda x, y: .012 * ridged(x, y, 4, 141, 3) + .008 * fbm(x, y, 9, 9, 142, 4)


def mossy(h):
    s = things("moss", lambda r: moss(r, r.uniform(1.0, 1.9)), 12); h.scatter(s, 6500, (.0030, .0062), (-.004, .001), .22, (.6, 1.15), None)


def turf(h):
    b = things("blade", blade, 24); h.scatter(b, 260, (.06, .16), (0, .006), .08, (.5, .85), (.3, .7)); h.scatter(b, 260, (.07, .20), (.005, .014), .12, (.7, 1.15), (.5, 1)); h.scatter(b, 75, (.10, .24), (.012, .022), .15, (.95, 1.4), (.7, 1))


def gravel(h):
    k = stones("block"); h.scatter(k, 60, (.022, .040), (-.004, .001), .3, (.65, 1.3), (0, 1), 1., 1.4, None, .80); h.scatter(k, 700, (.009, .020), (-.002, .002), .4, (.6, 1.35), (0, 1), 1., 1.6, None, .72); h.scatter(k, 5200, (.003, .008), (-.001, .001), .5, (.55, 1.35), (0, 1), 1., 1.8)


def cobbles(h):
    k = stones("pebble"); h.scatter(k, 60, (.055, .115), (-.014, 0), .12, (.6, 1.35), (0, 1), .95, 1.1, None, .86); h.scatter(k, 420, (.020, .050), (-.006, .002), .2, (.55, 1.4), (0, 1), .95, 1.5, None, .80); h.scatter(k, 2600, (.006, .018), (-.002, .002), .25, (.55, 1.4), (0, 1), .95, 1.8)


def beach(h):
    k = stones("pebble"); s = things("shell", shell, 8); h.scatter(k, 3800, (.0015, .006), (-.001, 0), .2, (.7, 1.3), (0, .45), 1, 2.2); h.scatter(stones("plate"), 900, (.002, .010), (0, .001), .3, (.95, 1.5), (.6, 1), .7, 2.)
    h.scatter(s, 70, (.012, .042), (-.002, .001), .22, (.9, 1.35), None, 1., 1.3, None, .55); h.scatter(k, 40, (.008, .022), (-.003, 0), .1, (.6, 1.2), (0, .5), .8, 1.5, None, .7)


def lapilli(h):
    k = stones("block"); h.scatter(k, 300, (.006, .016), (-.002, .001), .5, (.6, 1.4), (0, 1), 1, 1.8, None, .75); h.scatter(k, 6000, (.0016, .005), (-.0006, .001), .6, (.55, 1.4), (0, .8), 1, 1.8)


def clods(share, small, large, count, place=(0, .3)): return lambda h: h.scatter(stones("block"), count, (small, large), (-.001, .001), .4, (.8, 1.15), place, .9, 2.2)


def clay(x, y):
    d, gap, who = cells(x, y, 9, 151, 1., .28); e = smooth(.015, .11, gap); return .016 * e + .010 * e * (1 - smooth(.05, .42, gap)) * (.3 + who) + .008 * fbm(x, y, 5, 5, 153, 4) + .0012 * fbm(x, y, 120, 120, 154, 3)


def salt(x, y):
    d, gap, who = cells(x, y, 5, 161, .9, .35); rim = np.exp(-(gap / .055) ** 2); return .055 * rim * (.55 + .9 * fbm(x, y, 22, 22, 163, 4)) + .006 * fbm(x, y, 60, 60, 164, 4, .7) + .008 * fbm(x, y, 8, 8, 165, 3) * (1 - rim)


def ropes(x, y):
    """Ropy lava: skin of a flow pushed into nested arcs, smooth toes between them, everything pricked by gas."""
    lane = x + .09 * (fbm(x, y, 2, 2, 176, 3) - .5); arc = .16 * np.cos(lane * TAU * 2) + .07 * np.cos(lane * TAU * 5 + 1.3) * fbm(x, y, 3, 2, 179, 2)
    p = (y + arc + .22 * (fbm(x, y, 2, 2, 171, 4) - .5)) * 17 + .9 * (fbm(x, y, 9, 6, 169, 3) - .5); k = np.floor(p) % 17; q = p % 1; rope = np.sqrt(np.clip(1 - (2 * q - 1) ** 2, 0, 1))
    size = .35 + .9 * lattice((17,), 173)[k.astype(int)]; pushed = smooth(.40, .56, fbm(x, y, 3, 3, 172, 4)); skin = .006 * ridged(x, y, 26, 170, 4)
    return .024 * rope * size * pushed + .10 * fbm(x, y, 3, 3, 168, 4) + skin * (1 - .6 * pushed) + .003 * fbm(x, y, 60, 60, 174, 4) + bubbles(x, y, 90, 175, .35, .5)


def clinker(h):
    """Blocky lava: the crust of a slow thick flow, broken into rough lumps that lie on each other with sharp corners up."""
    k = stones("block"); h.scatter(k, 26, (.12, .20), (-.05, .01), .9, (.7, 1.1), (0, .5), 1., 1.3, None, .62); h.scatter(k, 220, (.045, .11), (-.02, .035), 1.2, (.65, 1.2), (0, .7), 1., 1.5, None, .55)
    h.scatter(k, 1500, (.016, .045), (-.006, .03), 1.4, (.6, 1.3), (0, 1), 1., 1.6); h.scatter(k, 6000, (.005, .016), (-.003, .012), 1.5, (.6, 1.35), (0, 1), 1., 1.8)


def burst(x, y):
    """Where the film over a blister broke away: 1 inside, and how far from the rim."""
    d, gap, who = cells(x, y, 5, 365, 1., .60); r = .36 * smooth(.62, 1., who) + .10 * (fbm(x, y, 16, 16, 370, 4) - .5) * (who > .62); return smooth(0, .035, r - d) * (who > .62), np.where(who > .62, r - d, -1.)


def glassy(x, y):
    """The skin of a fluid flow, chilled to glass: a thin film in drapes over the swells, blown up in blisters, some broken open to the froth below."""
    swell = .050 * fbm(x, y, 3, 3, 361, 4) + .012 * fbm(x, y, 8, 8, 380, 3); arc = .10 * np.cos(TAU * (x + .3 * fbm(x, y, 2, 2, 381, 3))) + .05 * np.cos(TAU * 3 * x + 2)
    p = (y + arc + .20 * (fbm(x, y, 3, 3, 362, 4) - .5)) * 26; drape = np.sqrt(np.abs(np.sin(np.pi * p))) * (.4 + fbm(x, y, 9, 9, 382, 3)) * smooth(.44, .62, fbm(x, y, 3, 3, 364, 4))
    hole, rim = burst(x, y); froth = bubbles(x, y, 60, 366, .8, .8) + bubbles(x, y, 130, 383, .7, .8); split = 1 - cracks(x, y, 6, 384, .010, .6)
    return swell + (.0060 * drape + .0012 * fbm(x, y, 40, 40, 385, 3) - .0022 * split + .0040 * np.exp(-(rim / .05) ** 2) * (rim > -.5)) * (1 - hole) + (-.010 + froth) * hole + .00015 * fbm(x, y, 150, 150, 367, 2)


def lobe(rng):
    """One pillow: a bent sack longer than wide, its rind wrinkled round it and split where it swelled on."""
    n, m = 90, 72; s, t = np.meshgrid(np.linspace(.001, np.pi - .001, n), np.arange(m) * TAU / m, indexing="ij"); long = rng.uniform(1.0, 1.75); u = np.cos(s); c = np.sin(s) ** .72; q = (t / TAU) % 1; w = s / np.pi * .98
    seed = int(rng.integers(1e6)); lump = 1 + .22 * (fbm(w, q, 2, 3, seed, 3) - .5); wrinkle = .020 * np.sin(u * rng.uniform(22, 34) + 5 * fbm(w, q, 3, 4, seed + 1, 3)) * smooth(.3, .6, fbm(w, q, 3, 3, seed + 2, 3))
    gash = 1 - smooth(.01, .05, np.abs(fbm(w, q, 3, 4, seed + 3, 3) - .5)); r = lump * (1 + wrinkle + .030 * (fbm(w, q, 14, 18, seed + 4, 4) - .5) - .045 * gash); bend = rng.uniform(-.35, .35)
    v = np.stack([u * long * lump, c * np.cos(t) * r * .82 + bend * u * u, c * np.sin(t) * r * .62], -1).reshape(-1, 3); i, j = np.meshgrid(np.arange(n - 1), np.arange(m), indexing="ij"); a, b = i * m + j, i * m + (j + 1) % m
    f = np.concatenate([np.stack([a, a + m, b + m], -1).reshape(-1, 3), np.stack([a, b + m, b], -1).reshape(-1, 3)]); dust = smooth(.55, 1., np.sin(t)) * smooth(.45, .65, fbm(w, q, 6, 8, seed + 5, 4))
    return join([(v, f, np.stack([(.95 - .35 * gash + .2 * (fbm(w, q, 9, 12, seed + 6, 3) - .5)).ravel(), (.10 + .55 * dust).ravel()], 1))])


def pillows(h):
    """Lava that came out under water: rounded lobes piled up, pale mud in the hollows between them."""
    k = things("lobe", lobe, 14); h.scatter(k, 90, (.30, .52), (-.16, -.02), .22, (.8, 1.15), None, .9, 1.2, None, .46); h.scatter(k, 150, (.14, .28), (-.10, .10), .4, (.8, 1.2), None, .9, 1.2, None, .30); h.scatter(stones("block"), 700, (.010, .045), (-.004, .004), .6, (.6, 1.1), (.1, .7), .9, 1.8)


def vesicles(x, y): return .010 * fbm(x, y, 4, 4, 181, 5) + .7 * bubbles(x, y, 22, 182, .55) + .7 * bubbles(x, y, 47, 185, .5) + .6 * bubbles(x, y, 100, 188, .4) + .0008 * fbm(x, y, 120, 120, 189, 3)


def beds(x, y):
    level = (y * 1 + .10 * (fbm(x, y, 2, 2, 191, 4) - .5)) * 11; k = np.floor(level) % 11; hard = lattice((11,), 193)[k.astype(int)]; q = level % 1; return .045 * hard * smooth(0, .10, q) * smooth(0, .10, 1 - q) + .010 * fbm(x, y, 4, 24, 194, 5) + .05 * bubbles(x, y, 14, 195, .22) * 6 * hard + .0010 * fbm(x, y, 220, 220, 196, 2)


def sastrugi(x, y):
    lay = x * 3 + 1.3 * (fbm(x, y, 2, 5, 201, 4) - .5); q = lay % 1; tongue = np.where(q < .78, smooth(0, .78, q), 1 - smooth(.78, 1, q)); return .042 * tongue * smooth(.25, .75, fbm(x, y, 2, 7, 202, 4)) + .010 * steps(fbm(x, y, 3, 9, 203, 4) * 7) / 2 + .0025 * fbm(x, y, 12, 60, 204, 4)


def drift(x, y):
    clump = ridged(x, y, 34, 212, 3) ** 2; return .050 * fbm(x, y, 3, 3, 211, 3) + .0040 * clump * smooth(.40, .65, fbm(x, y, 7, 7, 213, 3)) + .0035 * fbm(x, y, 60, 60, 214, 4, .68) + .0016 * fbm(x, y, 190, 190, 215, 2)


def slate(x, y):
    a = steps(fbm(x, y, 3, 3, 221, 5) * 9, .93); b = steps(fbm(x, y, 6, 4, 222, 5) * 6, .95); return .0085 * a + .0035 * b + .003 * fbm(x, y, 5, 40, 223, 4) - .004 * (1 - cracks(x, y, 5, 224, .006, .55))


def mosaic(x, y, n, seed): return cells(x, y, n, seed, 1., .35)


def granite(x, y): d, gap, who = mosaic(x, y, 64, 231); return .006 * fbm(x, y, 4, 4, 234, 5) + .0011 * (who - .5) + .0005 * smooth(0, .15, gap) + .0008 * fbm(x, y, 90, 90, 235, 3)


def granite_look(x, y, h):
    d, gap, who = mosaic(x, y, 64, 231); fine = mosaic(x, y, 170, 236)[2]; mica = (who > .80) | (fine > .93); quartz = who < .34
    return np.where(mica, .55, np.where(quartz, .92, 1.22)) * (.92 + .16 * fine), np.where(mica, 0., np.where(quartz, .5, 1.))


def karst(x, y): return .030 * ridged(x, y, 4, 241, 6) + .7 * bubbles(x, y, 12, 242, .4) + .35 * bubbles(x, y, 40, 245, .45) - .012 * (1 - cracks(x, y, 4, 246, .010, .5)) + .001 * fbm(x, y, 160, 160, 247, 2)


def patches(x, y, n, seed, share):
    """Round growing patches of lichen: 0 bare, up to 1 in the middle; the rim and a number for the colour."""
    d, _, who = cells(x, y, n, seed, 1., .0); wob = .16 * (fbm(x, y, n * 7, n * 7, seed + 11, 3) - .5); r = .50 * np.sqrt(np.clip(who / share, 0, 1)); inside = np.where(who < share, smooth(0, .035, r + wob - d), 0); return inside, np.clip(d / np.maximum(r, .05), 0, 1), who / share


def lichen_h(x, y): a, e, w = patches(x, y, 5, 251, .7); b = patches(x, y, 11, 261, .45)[0]; crack = cells(x, y, 80, 271)[1]; return .006 * fbm(x, y, 5, 5, 255, 5) + .0022 * np.maximum(a, b) * smooth(0, .22, crack) * (.5 + e) + .0006 * fbm(x, y, 120, 120, 256, 3)


def lichen_look(x, y, h): a, e, w = patches(x, y, 5, 251, .7); b, _, u = patches(x, y, 11, 261, .45); crack = smooth(0, .22, cells(x, y, 80, 271)[1]); on = np.maximum(a, b); place = np.where(b > .5, 1., .5); return np.where(on > .5, .75 + .4 * crack + .18 * e, .85 + .25 * fbm(x, y, 30, 30, 257, 4)), on * place


def crust(x, y): d, gap, who = cells(x, y, 6, 281, 1., .4); e = smooth(.02, .10, gap); return .014 * e * (.5 + who) + .012 * fbm(x, y, 5, 5, 283, 5) + .0045 * ridged(x, y, 40, 284, 4) * e + .0012 * fbm(x, y, 150, 150, 285, 3)


def puddles(x, y): b = .045 * fbm(x, y, 4, 4, 291, 4) + .012 * ridged(x, y, 14, 292, 4) + .002 * fbm(x, y, 80, 80, 293, 3); return np.maximum(b, .0245 + .0002 * fbm(x, y, 9, 9, 294, 2))


# Bark: y runs up the trunk.
def birch(x, y): peel = steps(fbm(x, y, 2, 7, 301, 4) * 5, .94); lens = birch_marks(x, y); return .0006 * peel + .0016 * lens * smooth(.3, .7, fbm(x, y, 60, 30, 303, 2)) + .0004 * fbm(x, y, 5, 90, 302, 3) + .009 * birch_scars(x, y) * fbm(x, y, 16, 16, 306, 5)


def birch_marks(x, y):
    row = np.floor(y * 46).astype(int) % 46; at, w, on = lattice((46, 3), 304), lattice((46, 3), 305), lattice((46, 3), 307); out = np.zeros_like(x); v = np.abs((y * 46) % 1 - .5) * 2
    for k in range(3): d = np.abs((x - at[row, k] + .5) % 1 - .5) / (.012 + .085 * w[row, k] ** 2); out = np.maximum(out, np.where(on[row, k] < .5, smooth(1, .85, d) * smooth(.62, .30, v + .25 * d), 0))
    return out


def birch_scars(x, y): return smooth(.60, .70, fbm(x, y, 3, 2, 308, 5) + .10 * (fbm(x, y, 14, 14, 309, 3) - .5))


def pine(x, y):
    wx = x * 5 + .25 * (fbm(x, y, 5, 3, 311, 4) - .5); d, gap, who = cells(x, y, 5, 312, .95, .30); e = smooth(.03, .22, gap); flake = steps(fbm(x, y, 7, 9, 314, 5) * 9 + who * 2, .90); return .020 * e + .0024 * flake * e + .0015 * fbm(x, y, 60, 24, 315, 4) + 0 * wx


def palm(x, y): r = y * 7 + .10 * np.sin(x * TAU * 2 + 1) + .12 * (fbm(x, y, 5, 5, 321, 3) - .5); q = r % 1; return .010 * smooth(0, .75, q) * smooth(1, .93, q) + .0022 * ridged(x, y, 40, 322, 2) * smooth(.2, .6, fbm(x, y, 30, 3, 323, 3)) + .002 * fbm(x, y, 90, 6, 324, 3)


def beech_bark(x, y): return .0035 * fbm(x, y, 3, 5, 331, 4) + .0006 * ridged(x, y, 24, 332, 3) + .0005 * steps(fbm(x, y, 3, 16, 333, 3) * 8) + .0014 * smooth(.70, .76, fbm(x, y, 22, 40, 334, 2))


def driftwood(x, y): g = fbm(x + .02 * np.sin(y * TAU), y, 34, 2, 341, 4) ; return .010 * ridged(x, y, 3, 345, 2) + .0060 * (1 - np.abs(g * 2 - 1)) - .008 * (1 - smooth(0, .10, np.abs(fbm(x, y, 9, 1, 342, 4) - .5))) + .0006 * fbm(x, y, 200, 10, 343, 2)


plain = lambda place, amount=1.: lambda x, y, h: (GRIT(x, y), np.full_like(x, place))
rough = lambda a, b, n=6, dark=.25: lambda x, y, h: (.88 + dark * fbm(x, y, n, n, 351, 5) + .14 * (fbm(x, y, 150, 150, 352, 2) - .5), a + (b - a) * smooth(.35, .65, fbm(x, y, n, n, 353, 5)))
def veins(x, y):
    """The net of veins in a leaf: three sizes, each inside the meshes of the one before."""
    out = np.zeros_like(x)
    for n, wide, tall in ((5, .10, 1.), (17, .13, .5), (53, .17, .26)): out = np.maximum(out, tall * (1 - smooth(0, wide, cells(x, y, n, 400 + n, .9, .5)[1])))
    return out


def ribs(x, y):
    """Parallel ribs of a blade of grass, a strong one every eighth, and the short threads across."""
    q = y * 40 + .10 * np.sin(x * TAU); k = np.floor(q) % 40; rib = np.abs(np.sin(np.pi * q)) ** 2.2 * (.42 + .58 * (k % 8 == 0)); return rib


norm = lambda h: (h - h.min()) / (np.ptp(h) + 1e-12)
MATERIALS = {
    # name: side in metres, bed, look, heap, cells of the bed
    "snow": (1.6, drift, lambda x, y, h: (.985 + .03 * fbm(x, y, 40, 40, 1, 3), .5 + 0 * x), None),
    "snow_crust": (2.4, sastrugi, lambda x, y, h: (.97 + .06 * norm(h), norm(h)), None),
    "litter": (.9, SOIL(.9), plain(0.), litter),
    "needles": (.55, SOIL(.55), plain(.05), conifer),
    "twigs": (1.1, SOIL(1.1), plain(.05), branches),
    "moss": (.32, MOUND, lambda x, y, h: (.35 + 0 * x, .1 + 0 * x), mossy),
    "straw": (.32, SOIL(.32), plain(0.), turf),
    "gravel": (.9, SOIL(.6), plain(.2), gravel),
    "cobbles": (1.5, SOIL(.9), plain(.1), cobbles),
    "shells": (.7, lambda x, y: .010 * fbm(x, y, 3, 3, 131, 4) + .0008 * fbm(x, y, 130, 130, 132, 3), plain(.25), beach),
    "ash": (.5, SOIL(.4), plain(0.), lapilli),
    "clay": (1.5, clay, lambda x, y, h: (.80 + .28 * smooth(.35, .8, norm(h)) + .1 * (fbm(x, y, 90, 90, 155, 3) - .5), smooth(.3, .8, norm(h))), clods(1, .002, .008, 160, (.4, .8))),
    "mud": (1.5, puddles, lambda x, y, h: (.92 + .16 * fbm(x, y, 40, 40, 295, 4), smooth(.0246, .034, h)), None),
    "salt": (2.4, salt, lambda x, y, h: (.92 + .12 * norm(h) + .06 * fbm(x, y, 70, 70, 166, 3), smooth(.05, .45, norm(h))), None),
    "lava": (2.4, ropes, lambda x, y, h: (.85 + .3 * fbm(x, y, 30, 30, 177, 4), smooth(.4, .7, fbm(x, y, 4, 4, 178, 4))), None),
    "lava_aa": (1.8, lambda x, y: .16 * fbm(x, y, 3, 3, 356, 4) + .03 * ridged(x, y, 11, 357, 4) + .008 * fbm(x, y, 70, 70, 358, 3), lambda x, y, h: (.75 + .3 * fbm(x, y, 40, 40, 359, 4), .15 + .5 * fbm(x, y, 6, 6, 360, 4)), clinker),
    "lava_glass": (1.2, glassy, lambda x, y, h: (.85 + .3 * fbm(x, y, 12, 12, 368, 4), np.maximum(.9 * burst(x, y)[0], .5 * smooth(.35, .7, fbm(x, y, 5, 5, 369, 4)))), None),
    "lava_pillow": (3.4, SOIL(2.), plain(1.), pillows),
    "basalt": (.5, vesicles, rough(0, 1), None),
    "sandstone": (1.6, beds, lambda x, y, h: (.86 + .3 * lattice((23,), 197)[np.floor(((y + .10 * (fbm(x, y, 2, 2, 191, 4) - .5)) % 1) * 23).astype(int) % 23] + .12 * (fbm(x, y, 200, 200, 198, 2) - .5), lattice((23,), 199)[np.floor(((y + .10 * (fbm(x, y, 2, 2, 191, 4) - .5)) % 1) * 23).astype(int) % 23]), None),
    "granite": (.45, granite, granite_look, None),
    "limestone": (1.2, karst, lambda x, y, h: (.80 + .3 * norm(h) + .1 * fbm(x, y, 50, 50, 248, 3), smooth(.25, .6, norm(h))), None),
    "slate": (1.4, slate, rough(0, 1, 3, .22), None),
    "lichen": (.35, lichen_h, lichen_look, None),
    "duricrust": (1.5, crust, lambda x, y, h: (.86 + .26 * norm(h), smooth(.3, .75, norm(h))), clods(1, .002, .012, 700, (0, 1))),
    "leaf_skin": (.055, lambda x, y: .00042 * veins(x, y) + .0009 * fbm(x, y, 5, 5, 411, 4) + .00010 * fbm(x, y, 120, 120, 412, 3), lambda x, y, h: (.86 + .22 * fbm(x, y, 9, 9, 413, 4) + .16 * veins(x, y), .30 + .30 * smooth(.35, .7, fbm(x, y, 4, 4, 414, 4)) + .45 * veins(x, y)), None),
    "blade_skin": (.012, lambda x, y: .00016 * ribs(x, y) + .00020 * fbm(x, y, 2, 3, 421, 3) + .00002 * fbm(x, y, 20, 160, 422, 3), lambda x, y, h: (.86 + .26 * ribs(x, y) + .12 * (fbm(x, y, 5, 60, 423, 3) - .5), .28 + .5 * ribs(x, y) + .2 * fbm(x, y, 3, 6, 424, 3)), None),
    "bark_birch": (.36, birch, lambda x, y, h: ((1.05 - .62 * birch_marks(x, y) - .70 * birch_scars(x, y) + .10 * (fbm(x, y, 3, 40, 310, 3) - .5)), 1 - .85 * np.maximum(birch_marks(x, y), birch_scars(x, y)) - .3 * smooth(.45, .7, fbm(x, y, 3, 9, 300, 4))), None),
    "bark_pine": (.55, pine, lambda x, y, h: (.55 + .65 * smooth(.1, .75, norm(h)) + .2 * (fbm(x, y, 40, 40, 316, 3) - .5), smooth(.25, .9, norm(h) + .5 * (fbm(x, y, 8, 8, 317, 4) - .5))), None),
    "bark_palm": (.5, palm, lambda x, y, h: (.70 + .45 * norm(h) + .15 * (fbm(x, y, 90, 6, 325, 3) - .5), norm(h)), None),
    "bark_beech": (.45, beech_bark, lambda x, y, h: (.90 + .2 * fbm(x, y, 4, 8, 335, 4), smooth(.45, .65, fbm(x, y, 4, 5, 336, 5))), None),
    "driftwood": (.45, driftwood, lambda x, y, h: (.72 + .5 * norm(h), norm(h)), None),
}


def mesh_of(name, v, f, k):
    m = bpy.data.meshes.new(name); m.vertices.add(len(v)); m.vertices.foreach_set("co", v.astype(np.float32).ravel()); n = f.shape[1]
    m.loops.add(f.size); m.loops.foreach_set("vertex_index", f.astype(np.int32).ravel()); m.polygons.add(len(f)); m.polygons.foreach_set("loop_start", np.arange(0, f.size, n, dtype=np.int32)); m.update(calc_edges=True); m.shade_smooth()
    at = m.attributes.new("look", "FLOAT_VECTOR", "POINT"); at.data.foreach_set("vector", np.concatenate([k, 0 * k[:, :1]], 1).astype(np.float32).ravel()); m.materials.append(ground.shader(name, True, True))
    ob = bpy.data.objects.new(name, m); bpy.context.scene.collection.objects.link(ob); return ob


def make(name, out, size):
    L, bed, look, fill = MATERIALS[name]; border = .05; n = 700 if fill else 1500; span = np.linspace(-border, 1 + border, n + 1); x, y = np.meshgrid(span, span); h = bed(x, y); tone, place = look(x, y, h)
    i = np.arange(n * (n + 1)).reshape(n, n + 1)[:, :-1].ravel(); quads = np.stack([i, i + 1, i + n + 2, i + n + 1], 1); made = [mesh_of("bed", np.stack([x * L, y * L, h], -1).reshape(-1, 3), quads, np.stack([tone.ravel(), place.ravel()], 1))]
    if fill:
        heap = Heap(L, bed, np.random.default_rng(sum(map(ord, name)))); fill(heap); made.append(mesh_of("heap", np.concatenate(heap.v), np.concatenate(heap.f), np.concatenate(heap.k)))
    row = ground.finish(name, L, out, size); [bpy.data.objects.remove(o) for o in made]; bpy.ops.outliner.orphans_purge(do_recursive=True); return row


def main():
    a = argparse.ArgumentParser(); a.add_argument("out", type=Path); a.add_argument("--only", default=""); a.add_argument("--size", type=int, default=1024); a = a.parse_args()
    a.out.mkdir(parents=True, exist_ok=True); ground.clear(); sheet = a.out / "ground.json"
    for name in (a.only.split(",") if a.only else MATERIALS):
        row = make(name, a.out, a.size); table = json.loads(sheet.read_text()) if sheet.exists() else {}; table[name] = row
        sheet.write_text(json.dumps({k: table[k] for k in [*ground.PATCHES, *MATERIALS] if k in table}, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
