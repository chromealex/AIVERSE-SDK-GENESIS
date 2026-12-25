#!/usr/bin/env python3
"""Asteroids, a comet and small moons for examples/solar/rock.js: real shapes, prepared in Blender.

    pip install bpy numpy pillow rasterio
    python3 tools/solar/rocks.py --celestia CONTENT --usgs CACHE --tables DIR --pds OBJ [--out examples/solar] [id ...]

CONTENT is a checkout of github.com/CelestiaProject/CelestiaContent (shape models and maps, the licence
of each file stands beside it), CACHE keeps the Dawn models of Vesta from USGS Astrogeology, DIR is dist/data/shapes
of the npm package @johnmorrisdotca/wakusei-planets: radius tables <moon>.js cut from the NASA PDS models.
OBJ keeps the nuclei of comets measured from spacecraft: wild2_cart_full.tab.obj, hartley2_2012_cart.obj, tempel1_2012_cart.obj from
https://sbn.psi.edu/pds/shape-models/ (NASA PDS, Small Bodies Node). The nucleus of Borrelly is built here, see borrelly().
Sources and licences: examples/solar/CREDITS.md.

Blender joins the seams of a model, rounds the coarse ones, thins the fine ones and bakes how much of the
sky each vertex sees. Writes examples/solar/<id>/shape.bin and color.jpg, and rocks.bin (the loose boulders).

shape.bin, little endian: uint32 vertices, uint32 triangles; uint16 x, y, z per vertex, 0..65535 for -1..1
in units of the largest radius; uint8 sky per vertex; padding to 2 bytes; uint16 indices.
tools/solar/fold.py then appends places on a ball for bodies that hang over themselves; run it after this one.
Frame: x to longitude 0 on the equator, y to the north pole, z to longitude 90 west, as in the globes.
"""
import argparse, base64, math, pathlib, re, struct
import numpy as np
from PIL import Image

Image.MAX_IMAGE_PIXELS = None
# shape: <file> a Celestia model, table:<file>, pds:<file>, own:<function>, dem:vesta; map: a picture or None (drawn from the colour alone);
# bake: the picture lies on the model by its own coordinates, not by directions from the middle; flat: the file has the long axis upright,
# the body turns end over end; soft: rounds of smoothing against the steps of a coarse source; voxel: covered anew
# with even triangles of this size, for sources laid out by meridians; ours: height of the relief we add where the
# source is bare because nobody saw that side, in radii, and how rough a place must be to count as seen;
# albedo: geometric albedo; tint: colour of the ground (linear, relative)
BODIES = {
    "phobos": dict(shape="phobos", map="hires/phobos.jpg", albedo=.071, tint=(1.12, 1, .88)),
    "deimos": dict(shape="deimos", map="hires/deimos.jpg", albedo=.068, tint=(1.14, 1, .86)),
    "amalthea": dict(shape="table:amalthea", map="lores/amalthea.jpg", albedo=.09, tint=(1.55, 1, .66)),
    "thebe": dict(shape="thebe", map="lores/thebe.jpg", albedo=.047, tint=(1.35, 1, .74)),
    "pan": dict(shape="pan", map="lores/pan.jpg", albedo=.5, tint=(1.04, 1, .93)),
    "daphnis": dict(shape="daphnis", map="lores/daphnis.jpg", albedo=.5, tint=(1.04, 1, .93)),
    "atlas": dict(shape="atlas", map="medres/atlas.jpg", albedo=.4, tint=(1.05, 1, .92)),
    "prometheus": dict(shape="prometheus", map="medres/prometheus.jpg", albedo=.6, tint=(1.04, 1, .93)),
    "pandora": dict(shape="pandora", map="medres/pandora.jpg", albedo=.5, tint=(1.04, 1, .93)),
    "epimetheus": dict(shape="epimetheus", map="medres/epimetheus.jpg", albedo=.73, tint=(1.03, 1, .94)),
    "janus": dict(shape="janus", map="medres/janus.jpg", albedo=.71, tint=(1.03, 1, .94)),
    "helene": dict(shape="helene", map="medres/helene.jpg", albedo=1.0, tint=(1.01, 1, .97)),
    "telesto": dict(shape="telesto", map="medres/telesto.jpg", albedo=1.0, tint=(1.01, 1, .98)),
    "calypso": dict(shape="calypso", map="lores/calypso.jpg", albedo=1.3, tint=(1.0, 1, .99)),
    "hyperion": dict(shape="hyperion", map="medres/hyperion.jpg", albedo=.3, tint=(1.22, 1, .78)),
    "phoebe": dict(shape="table:phoebe", map="table:phoebe-1024.webp", dull=.6, albedo=.081, tint=(1.0, 1, .98)),
    "larissa": dict(shape="table:larissa", map=None, albedo=.09, tint=(1.02, 1, .97)),
    "proteus": dict(shape="table:proteus", map="lores/proteus.jpg", albedo=.096, tint=(1.03, 1, .95)),
    "nix": dict(shape="nix", map="medres/nix.jpg", albedo=.56, tint=(1.04, 1, .95)),
    "hydra": dict(shape="hydra", map="lores/hydra.jpg", albedo=.83, tint=(1.0, 1, 1.0)),
    "vesta": dict(shape="dem:vesta", map="usgs:Vesta_Dawn_FC_HAMO_Mosaic_Global_74ppd.tif", albedo=.423, tint=(1.09, 1, .86)),
    "pallas": dict(shape="pallas", map=None, albedo=.155, tint=(.98, 1, 1.03)),
    "hygiea": dict(shape="hygiea", map=None, albedo=.072, tint=(1.02, 1, .97)),
    "juno": dict(shape="juno", map=None, albedo=.214, tint=(1.16, 1, .82)),
    "psyche": dict(shape="psyche", map=None, albedo=.12, tint=(1.08, 1, .90)),
    "eros": dict(shape="eros", map="hires/eros.jpg", albedo=.25, tint=(1.24, 1, .74)),
    "itokawa": dict(shape="itokawa", map="hires/itokawa.jpg", albedo=.283, tint=(1.15, 1, .82)),
    "ryugu": dict(shape="ryugu", map="hires/ryugu.jpg", albedo=.04, tint=(1.0, 1, .99)),
    "bennu": dict(shape="bennu", map="hires/bennu.jpg", albedo=.044, tint=(.98, 1, 1.03)),
    "ida": dict(shape="ida", map="medres/ida.jpg", albedo=.238, tint=(1.14, 1, .84)),
    "mathilde": dict(shape="mathilde", map="medres/mathilde.jpg", albedo=.0436, tint=(1.02, 1, .97)),
    "lutetia": dict(shape="lutetia", map="medres/lutetia.jpg", albedo=.2, tint=(1.05, 1, .93)),
    "toutatis": dict(shape="toutatis", map=None, albedo=.13, tint=(1.15, 1, .83)),
    "didymos": dict(shape="didymos", map="medres/didymos.jpg", albedo=.15, tint=(1.12, 1, .85)),
    "arrokoth": dict(shape="arrokoth", map="hires/arrokoth.jpg", albedo=.21, tint=(1.62, 1, .60)),
    "churyumov-gerasimenko": dict(shape="67p", map="medres/67p.jpg", albedo=.065, tint=(1.10, 1, .90)),
    "halley": dict(shape="halley", map=None, flat=True, soft=2, voxel=.0135, ours=(.012, .03), albedo=.04, tint=(1.05, 1, .94)),
    "borrelly": dict(shape="own:borrelly", map=None, voxel=.0135, ours=(.024, 9), albedo=.03, tint=(1.06, 1, .93)),
    "tempel-1": dict(shape="pds:tempel1_2012_cart.obj", map=None, voxel=.0135, ours=(.010, .025), albedo=.056, tint=(1.08, 1, .91)),
    "wild-2": dict(shape="pds:wild2_cart_full.tab.obj", map=None, ours=(.03, 0), albedo=.059, tint=(1.07, 1, .92)),
    "hartley-2": dict(shape="pds:hartley2_2012_cart.obj", map=None, flat=True, soft=1, voxel=.0135, ours=(.012, .03), albedo=.045, tint=(1.05, 1, .94)),
    "gaspra": dict(shape="gaspra", map="medres/gaspra.jpg", soft=1, voxel=.0135, ours=(.010, .02), albedo=.246, tint=(1.13, 1, .86)),
    "steins": dict(shape="steins", map="lores/steins.jpg", soft=4, ours=(.014, .02), dull=.45, albedo=.34, tint=(1.08, 1, .84)),
    "dinkinesh": dict(shape="dinkinesh", map="medres/dinkinesh.jpg", bake=True, voxel=.0135, ours=(.022, .03), albedo=.27, tint=(1.12, 1, .84)),
    "selam": dict(shape="selam", map="lores/selam.jpg", bake=True, ours=(.018, .03), albedo=.27, tint=(1.12, 1, .84)),
    "donaldjohanson": dict(shape="donaldjohanson", map="medres/donaldjohanson.jpg", ours=(.012, .03), albedo=.045, tint=(1.05, 1, .93)),
    "torifune": dict(shape="torifune", map="medres/torifune.jpg", bake=True, ours=(.014, .04), albedo=.216, tint=(1.11, 1, .86)),
    "kamooalewa": dict(shape="kamooalewa", map="lores/kamooalewa.jpg", bake=True, flat=True, ours=(.010, .02), albedo=.5, tint=(1.05, 1, .90)),
    "dimorphos": dict(shape="dimorphos", map="medres/dimorphos.jpg", ours=(.022, .03), albedo=.17, tint=(1.06, 1, .90)),
}


def cmod(path, uv=False):
    """Vertices and triangles of a binary Celestia model, and where its picture lies, if asked."""
    b = path.read_bytes(); assert b[:16] == b"#celmodel_binary", path
    p, base, V, F, T = 16, 0, [], [], []
    peek = lambda: struct.unpack_from("<h", b, p)[0]
    value = {1: 4, 2: 12, 3: 16, 4: 2, 7: 12}                       # bytes of a typed value
    while p < len(b):
        t = peek(); p += 2
        if t == 1001:                                               # a material: skipped
            while peek() != 1002:
                p += 4 if peek() == 1007 else 2; kind = peek(); p += 2
                p += 2 + struct.unpack_from("<H", b, p)[0] if kind == 5 else value[kind]
            p += 2; continue
        assert t == 1009 and peek() == 1011; p += 2; at, size = {}, 0
        while peek() != 1012: s, f = struct.unpack_from("<2h", b, p); p += 4; at[s] = size; size += (4, 8, 12, 16, 4)[f]
        p += 4; n = struct.unpack_from("<I", b, p)[0]; p += 4
        V.append(np.frombuffer(b, np.uint8, n * size, p).reshape(n, size)[:, at[0]:at[0] + 12].copy().view("<f4"))
        if uv: T.append(np.frombuffer(b, np.uint8, n * size, p).reshape(n, size)[:, at[5]:at[5] + 8].copy().view("<f4"))
        p += n * size
        while peek() != 1010:
            assert peek() == 0, "triangles only"; c = struct.unpack_from("<I", b, p + 6)[0]; p += 10
            F.append(np.frombuffer(b, "<u4", c, p).reshape(-1, 3).astype(np.int64) + base); p += 4 * c
        p += 2; base += n
    v = np.concatenate(V).astype(float)
    v = v * (-1, 1, -1)                                              # Celestia's x looks to 180 degrees
    return (v, np.concatenate(F), np.concatenate(T).astype(float)) if uv else (v, np.concatenate(F))


def obj(path):
    """A model of the PDS: x to longitude 0, z to the north."""
    rows = [x.split() for x in path.read_text().splitlines()]; v = np.array([x[1:4] for x in rows if x and x[0] == "v"], float)
    return np.stack([v[:, 0], v[:, 2], -v[:, 1]], 1), np.array([[int(k.split("/")[0]) - 1 for k in x[1:4]] for x in rows if x and x[0] == "f"], np.int64)


def smooth(a, b, x): x = np.clip((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x)


def borrelly(lon=360, lat=180):
    """Comet Borrelly. Deep Space 1 saw one side of it: a pin 8 km long and 3.2 km wide, its small end bent aside, flat-topped hills in
    the middle. The published heights of that side are not used here, so the whole body is ours: a bent row of balls, blended, with hills."""
    t = np.linspace(-1, 1, 41); x = 2.55 * t; y = .42 * smooth(-.1, 1.1, t) * (1 + t); r = 1.18 + .37 * smooth(.1, -.9, t) - .10 * np.exp(-((t - .15) / .3) ** 2)
    c = np.stack([x, 0 * x, y], 1); c -= [0, 0, y.mean()]; o = np.radians(np.arange(lon) / lon * 360 - 180); a = np.radians(90 - np.arange(1, lat) / lat * 180)
    d = np.concatenate([np.stack([np.outer(np.cos(a), np.cos(o)), np.outer(np.sin(a), np.ones(lon)), -np.outer(np.cos(a), np.sin(o))], -1).reshape(-1, 3), [[0, 1, 0], [0, -1, 0]]])
    low, high = np.zeros(len(d)), np.full(len(d), 6.)
    field = lambda p: -np.log(np.exp(-9 * (np.linalg.norm(p[:, None] - c[None], axis=2) - r)).sum(1)) / 9
    for _ in range(26): m = (low + high) / 2; inside = field(d * m[:, None]) < 0; low, high = np.where(inside, m, low), np.where(inside, high, m)
    p = d * low[:, None]; g = np.random.default_rng(19); h = np.zeros(len(d))
    for _ in range(5):                                              # hills with flat tops and steep sides, of no round outline
        q = p[g.integers(len(p))]; w = g.uniform(.45, .75); k = g.normal(size=(4, 3)); k *= 3 / np.linalg.norm(k, axis=1, keepdims=True); far = np.linalg.norm((p - q) * (1, 1, g.uniform(1, 1.6)), axis=1) + .16 * w * np.sin(p @ k.T + g.uniform(0, 6.28, 4)).sum(1)
        h = np.maximum(h, g.uniform(.04, .07) * smooth(w, w * .7, far))
    return globe(low + h, lon, lat)


def struck(v):
    """Dimorphos after DART: the model is of the day of the impact, 26 September 2022. Hera, November 2026: a crater across four fifths of the body
    has flattened the side that was hit, with a long lump in the middle. The place is that of the impact (Daly et al., 2023), the depth is our guess."""
    a, o = math.radians(-8.84), math.radians(264.30); n = np.array([math.cos(a) * math.cos(o), math.sin(a), -math.cos(a) * math.sin(o)]); v = v - (v.max(0) + v.min(0)) / 2; e = np.cross([0, 1, 0], n); e /= np.linalg.norm(e); u = np.cross(n, e)
    h, x, y = v @ n, v @ e, v @ u; r = np.hypot(x, y * 1.5) / .060; floor = .0610 - .0085 * (1 - smooth(0, 1, r)) + .0075 * np.exp(-((x * .8 + y * .6) / .017) ** 2 - ((y * .8 - x * .6) / .0065) ** 2)
    soft = .0012; cut = -soft * np.logaddexp(-h / soft, -floor / soft); return v + n * np.where(h > 0, cut - h, 0)[:, None]


def lie(v): return np.stack([v[:, 1], v[:, 2], v[:, 0]], 1)


def finish(p, t, b, seed):
    """The sides nobody saw are bare in the sources: an ellipsoid, a smooth lump. They get a relief of ours, as the caption says."""
    import scipy.sparse as sp
    from mathutils import Vector, noise
    n = len(p); I = np.concatenate([t[:, 0], t[:, 1], t[:, 2]]); J = np.concatenate([t[:, 1], t[:, 2], t[:, 0]]); A = sp.csr_matrix((np.ones(2 * len(I)), (np.concatenate([I, J]), np.concatenate([J, I]))), (n, n)); A.data[:] = 1; A = sp.diags(1 / np.asarray(A.sum(1)).ravel()) @ A
    def blur(x, k):
        for _ in range(k): x = A @ x
        return x
    def upright(p):
        q = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]]); o = np.stack([sum(np.bincount(t[:, k], q[:, a], n) for k in range(3)) for a in range(3)], 1); return o / np.maximum(np.linalg.norm(o, axis=1, keepdims=True), 1e-30)
    for _ in range(b.get("soft", 0)): p = p + .6 * (blur(p, 1) - p); p = p - .62 * (blur(p, 1) - p)      # Taubin: rounds without shrinking
    tall, seen = b["ours"]
    if seen == 0:                                                   # Wild 2: the unseen side is an ellipsoid to the metre, its edge a fringe of errors
        quad = lambda p: np.stack([p[:, 0] ** 2, p[:, 1] ** 2, p[:, 2] ** 2, p[:, 0] * p[:, 1], p[:, 1] * p[:, 2], p[:, 0] * p[:, 2], p[:, 0], p[:, 1], p[:, 2]], 1); low = p[:, 1] < -.1; on = low
        for _ in range(60): k = np.linalg.lstsq(quad(p[on]), np.ones(on.sum()), rcond=None)[0]; miss = np.abs(quad(p) @ k - 1); on = low & (miss <= np.quantile(miss[low], .35))
        r = np.linalg.norm(p, axis=1); d = p / r[:, None]; q = quad(d); B, C = q[:, 6:] @ k[6:], q[:, :6] @ k[:6]; egg = (np.sqrt(B * B + 4 * C) - B) / (2 * C); off = r / egg - 1
        bare = blur((np.abs(off) < .002).astype(float), 3) > .8; bare = blur(bare.astype(float), 8) > .02; print("  unseen: %.0f%% of the points" % (bare.mean() * 100)); lift = np.where(bare, 0, off)
        for _ in range(3000): lift = np.where(bare, A @ lift, lift)
        p = d * (egg * (1 + lift))[:, None]; w = smooth(0, .9, blur(bare.astype(float), 6)) * bare
    else:
        u = upright(p); w = 1 - smooth(seen * .45, seen, blur(np.linalg.norm(u - blur(u, 3), axis=1), 30)); w = blur(w, 25); print("  bare: %.0f%% of the points" % (w.mean() * 100))
    h = np.array([noise.fractal(Vector(x) * 2.4 + Vector((seed, 0, 0)), .95, 2.07, 6) + .5 * abs(noise.fractal(Vector(x) * 5 + Vector((0, seed, 0)), 1., 2.03, 5)) for x in p.tolist()]); h = (h - h.mean()) / h.std()
    return p + upright(p) * (w * tall * .5 * h)[:, None]


def baked(im, v, f, uv, width):
    """A picture that lies on the model by its own coordinates, laid out by directions from the middle; the outermost ground is taken."""
    from mathutils.bvhtree import BVHTree
    W, H = width, width // 2; g = np.asarray(im, np.float32); tree = BVHTree.FromPolygons(v.tolist(), f.tolist()); far = float(np.linalg.norm(v, axis=1).max()) * 1.5
    o = np.radians((np.arange(W) + .5) / W * 360 - 180); a = np.radians(90 - (np.arange(H) + .5) / H * 180); d = np.stack([np.outer(np.cos(a), np.cos(o)), np.outer(np.sin(a), np.ones(W)), -np.outer(np.cos(a), np.sin(o))], -1).reshape(-1, 3)
    t = np.zeros(len(d), np.int64); q = np.zeros((len(d), 3))
    for i, x in enumerate(d.tolist()):
        hit = tree.ray_cast([k * far for k in x], [-k for k in x])
        if hit[2] is not None: t[i] = hit[2]; q[i] = hit[0]
    A, B, C = (v[f[t, k]] for k in range(3)); n = np.cross(B - A, C - A); k = np.maximum((n * n).sum(1), 1e-30); wb = (np.cross(q - A, C - A) * n).sum(1) / k; wc = (np.cross(B - A, q - A) * n).sum(1) / k
    p = uv[f[t]]; p[:, :, 0] -= np.round(p[:, :, 0] - p[:, :1, 0]); p = p[:, 0] * (1 - wb - wc)[:, None] + p[:, 1] * wb[:, None] + p[:, 2] * wc[:, None]
    x = p[:, 0] % 1 * g.shape[1] - .5; y = np.clip(p[:, 1] % 1 * g.shape[0] - .5, 0, g.shape[0] - 1.001); x0 = np.floor(x).astype(int); y0 = y.astype(int); fx, fy = x - x0, y - y0; at = lambda j, i: g[np.minimum(j, g.shape[0] - 1), i % g.shape[1]]
    return Image.fromarray(np.uint8(np.clip((at(y0, x0) * (1 - fx) + at(y0, x0 + 1) * fx) * (1 - fy) + (at(y0 + 1, x0) * (1 - fx) + at(y0 + 1, x0 + 1) * fx) * fy, 0, 255).reshape(H, W) + .5))


def model(i, a):
    """The mesh of a body as its source gives it, its map of normals if it has one."""
    b = BODIES[i]; kind, _, name = b["shape"].rpartition(":")
    if kind == "dem": return vesta(a.usgs)
    if kind == "table": return table(a.tables / (name + ".js")), None
    if kind == "pds": v, f = obj(a.pds / name)
    elif kind == "own": v, f = globals()[name]()
    else: v, f = cmod(a.celestia / "models" / (name + ".cmod"))
    if b.get("flat"): v = lie(v)
    if i == "dimorphos": v = struck(v)
    return (v, f), None


def globe(radius, lon, lat):
    """A mesh from a function of radius over a grid of directions; longitude from 180 W, latitude from the north."""
    o = np.radians(np.arange(lon) / lon * 360 - 180); a = np.radians(90 - np.arange(1, lat) / lat * 180)
    d = np.stack([np.outer(np.cos(a), np.cos(o)), np.outer(np.sin(a), np.ones(lon)), -np.outer(np.cos(a), np.sin(o))], -1).reshape(-1, 3)
    i = np.arange((lat - 2) * lon).reshape(lat - 2, lon); r = i // lon * lon + (i + 1) % lon
    f = np.concatenate([np.stack([i, i + lon, r], -1).reshape(-1, 3), np.stack([r, i + lon, r + lon], -1).reshape(-1, 3)])
    n = len(d); k = np.arange(lon); f = np.concatenate([f, np.stack([np.full(lon, n), k, (k + 1) % lon], -1), np.stack([np.full(lon, n + 1), n - lon + (k + 1) % lon, n - lon + k], -1)])
    d = np.concatenate([d, [[0, 1, 0], [0, -1, 0]]]); return d * radius[:, None], f


def table(path):
    """The radii of a table of the package: steps from the neighbours above and to the left, 180 W first."""
    t = path.read_text(); lon, lat = (int(re.search(k + r": (\d+)", t)[1]) for k in ("lon", "lat"))
    s = np.frombuffer(base64.b64decode(re.search(r'steps: "([^"]+)"', t)[1]), "<i2")[:lon * (lat + 1)].reshape(lat + 1, lon).astype(float)
    r = s.cumsum(1).cumsum(0)
    return globe(np.concatenate([r[1:-1].ravel(), [r[0].mean(), r[-1].mean()]]), lon, lat)


def vesta(cache):
    """The Dawn height model: a mesh of 1.2 degrees and a map of normals ten times finer."""
    import globes
    h = globes.filled(globes.Tif(cache, "Vesta_Dawn_HAMO_DTM_DLR_Global_48ppd.tif").reduced(4096))[0][..., 0] / 1000 + 255.
    H, W = h.shape; a = np.pi / 2 - (np.arange(H) + .5) / H * np.pi; o = (np.arange(W) + .5) / W * 2 * np.pi - np.pi
    dr_o = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (4 * np.pi / W) / np.maximum(np.cos(a), .02)[:, None]; dr_a = -np.gradient(h, axis=0) / (np.pi / H)
    ca, sa, co, so = np.cos(a)[:, None], np.sin(a)[:, None], np.cos(o)[None], np.sin(o)[None]; one = np.ones_like(h)
    n = np.stack([ca * co, sa * one, -ca * so], -1) * h[..., None] - np.stack([-so * one, 0 * one, -co * one], -1) * dr_o[..., None] - np.stack([-sa * co, ca * one, sa * so], -1) * dr_a[..., None]
    n /= np.linalg.norm(n, axis=-1, keepdims=True); lon, lat = 300, 150; yy = np.arange(1, lat) / lat * H - .5; xx = np.arange(lon) / lon * W - .5
    y0 = yy.astype(int); x0 = np.floor(xx).astype(int); fy, fx = (yy - y0)[:, None], (xx - x0)[None]; g = lambda i, j: h[np.minimum(i, H - 1)][:, j % W]
    r = (g(y0, x0) * (1 - fx) + g(y0, x0 + 1) * fx) * (1 - fy) + (g(y0 + 1, x0) * (1 - fx) + g(y0 + 1, x0 + 1) * fx) * fy
    return globe(np.concatenate([r.ravel(), [h[0].mean(), h[-1].mean()]]), lon, lat), Image.fromarray(np.uint8(n * 127 + 128))


def mesh(name, v, f, smooth=False):
    import bpy
    m = bpy.data.meshes.new(name); m.from_pydata(v.tolist(), [], f.tolist()); o = bpy.data.objects.new(name, m); bpy.context.scene.collection.objects.link(o)
    bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; m.shade_smooth() if smooth else None; return o


def apply(o, kind, **k):
    import bpy
    m = o.modifiers.new(kind, kind); [setattr(m, a, b) for a, b in k.items()]; bpy.ops.object.modifier_apply(modifier=m.name)


def clean(v, f, fine=52000, last=None, voxel=0):
    """Joins the seams, rounds a coarse model, thins a fine one, bakes the sky; returns vertices, triangles, sky."""
    import bpy, bmesh
    v = v / np.linalg.norm(v, axis=1).max(); o = mesh("body", v, f, True); b = bmesh.new(); b.from_mesh(o.data)
    bmesh.ops.remove_doubles(b, verts=b.verts, dist=2e-5); bmesh.ops.dissolve_degenerate(b, edges=b.edges, dist=1e-6)
    loose = [x for x in b.verts if not x.link_faces]; bmesh.ops.delete(b, geom=loose, context="VERTS"); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(o.data); b.free()
    if voxel and len(o.data.polygons) < 9000: apply(o, "SUBSURF", levels=2)
    if voxel: apply(o, "REMESH", mode="VOXEL", voxel_size=voxel); apply(o, "SMOOTH", factor=.5, iterations=3)      # even triangles, no poles, one skin
    n = len(o.data.polygons)
    if n < 20000 and not voxel:                                                   # round between the few measured points, without shrinking
        was = np.array([x.co[:] for x in o.data.vertices]); apply(o, "SUBSURF", levels=2 if n < 9000 else 1); now = np.array([x.co[:] for x in o.data.vertices])
        k = np.ptp(was, 0).prod() ** (1 / 3) / np.ptp(now, 0).prod() ** (1 / 3); o.data.vertices.foreach_set("co", (now * k).ravel())
    apply(o, "TRIANGULATE"); n = len(o.data.polygons)
    if n > fine: apply(o, "DECIMATE", ratio=fine / n)
    apply(o, "TRIANGULATE")
    if last: o.data.vertices.foreach_set("co", last(np.array([x.co[:] for x in o.data.vertices]), np.array([x.vertices[:] for x in o.data.polygons])).ravel()); o.data.update()
    s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.samples = 96; s.world = s.world or bpy.data.worlds.new("w"); s.world.light_settings.distance = .8
    if not o.data.materials: o.data.materials.append(bpy.data.materials.new("m"))
    o.data.color_attributes.new("sky", "FLOAT_COLOR", "POINT"); o.data.color_attributes.active_color_index = 0; bpy.ops.object.bake(type="AO", target="VERTEX_COLORS")
    N = len(o.data.vertices); c = np.zeros(N * 4, np.float32); o.data.color_attributes["sky"].data.foreach_get("color", c); p = np.zeros(N * 3, np.float32); o.data.vertices.foreach_get("co", p)
    t = np.zeros(len(o.data.polygons) * 3, np.int32); o.data.polygons.foreach_get("vertices", t); bpy.data.objects.remove(o)
    p = p.reshape(-1, 3); return p / max(1, np.linalg.norm(p, axis=1).max()), t.reshape(-1, 3), c.reshape(-1, 4)[:, 0]


def last(i): b = BODIES[i]; return (lambda p, t: finish(p, t, b, sum(map(ord, i)) % 97)) if "ours" in b else None


def pack(v, f, sky):
    """Triangles in the order of a walk through space: the file packs better and draws faster."""
    q = np.clip(((v[f].mean(1) + 1) * 512).astype(np.int64), 0, 1023); key = np.zeros(len(f), np.int64)
    for i in range(10):
        for a in range(3): key |= ((q[:, a] >> i) & 1) << (3 * i + a)
    f = f[np.argsort(key, kind="stable")]; _, first = np.unique(f, return_index=True); order = f.ravel()[np.sort(first)]; new = np.zeros(len(v), np.int64); new[order] = np.arange(len(order)); v, sky, f = v[order], sky[order], new[f]
    assert len(v) < 65536; out = struct.pack("<2I", len(v), len(f)) + np.round((v + 1) * 32767.5).astype("<u2").tobytes() + np.uint8(np.clip(sky, 0, 1) * 255).tobytes()
    return out + b"\0" * (len(out) % 2) + f.astype("<u2").tobytes()


def stones(count=6):
    """Loose boulders: a hull of random points, its edges worn, its faces rough."""
    import bpy, bmesh
    out = []
    for i in range(count):
        g = np.random.default_rng(40 + i); p = g.normal(size=(16, 3)); p /= np.linalg.norm(p, axis=1, keepdims=True); p *= g.uniform(.72, 1, (16, 1)) * (1, g.uniform(.6, .85), g.uniform(.7, 1))
        b = bmesh.new(); [b.verts.new(x) for x in p]; bmesh.ops.convex_hull(b, input=b.verts); [b.verts.remove(x) for x in list(b.verts) if not x.link_faces]; m = bpy.data.meshes.new("s"); b.to_mesh(m); b.free()
        o = bpy.data.objects.new("s", m); bpy.context.scene.collection.objects.link(o); bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o
        apply(o, "BEVEL", width=.10, segments=1); apply(o, "TRIANGULATE"); apply(o, "SUBSURF", levels=1, subdivision_type="SIMPLE"); t = bpy.data.textures.new("n", "CLOUDS"); t.noise_scale = .45; apply(o, "DISPLACE", texture=t, strength=.16, mid_level=.5)
        apply(o, "TRIANGULATE"); apply(o, "DECIMATE", ratio=180 / len(o.data.polygons)); apply(o, "TRIANGULATE"); v = np.array([x.co[:] for x in o.data.vertices]); f = np.array([x.vertices[:] for x in o.data.polygons]); v /= np.linalg.norm(v, axis=1).max(); bpy.data.objects.remove(o)
        out.append(pack(v, f, np.ones(len(v))))
    return struct.pack("<I", count) + b"".join(struct.pack("<I", len(x) + (-len(x)) % 4) + x + b"\0" * (-len(x) % 4) for x in out)


def picture(b, a):
    """The map in the colours of the body, as bright on average as the body is (dark ones lifted to be seen)."""
    level = .10 + .42 * min(b["albedo"], 1) ** .75; tint = np.array(b["tint"]) / np.dot(b["tint"], (.2126, .7152, .0722))
    if not b["map"]: return None, level * tint
    if b["map"].startswith("usgs:"):
        import globes
        g = globes.filled(globes.Tif(a.usgs, b["map"][5:]).reduced(4096))[0][..., 0]; g = g / g.max()
    else:
        im = Image.open(a.tables.parent.parent / "textures" / b["map"][6:] if b["map"].startswith("table:") else a.celestia / "textures" / b["map"]).convert("L")
        if b.get("bake"): v, f, uv = cmod(a.celestia / "models" / (b["shape"] + ".cmod"), True); im = baked(im, lie(v) if b.get("flat") else v, f, uv, min(im.width, 2048))
        w = min(im.width, 4096); g = np.asarray(im.resize((w, w // 2), Image.LANCZOS)).astype(np.float32) / 255
        g = g ** 2.2
    lat = np.cos((np.arange(g.shape[0]) + .5) / g.shape[0] * np.pi - np.pi / 2)[:, None]; mean = float((g * lat).sum() / (lat.sum() * g.shape[1])); g = np.clip(g / mean, .12, 3.2) ** b.get("dull", .85)
    c = np.clip(g[..., None] * level * tint, 0, 1); return Image.fromarray(np.uint8(c ** (1 / 2.2) * 255 + .5)), None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("--celestia", type=pathlib.Path); p.add_argument("--usgs", type=pathlib.Path); p.add_argument("--tables", type=pathlib.Path); p.add_argument("--pds", type=pathlib.Path)
    p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); p.add_argument("ids", nargs="*"); a = p.parse_args()
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if not a.ids or "rocks" in a.ids: (a.out / "rocks.bin").write_bytes(stones())
    for i in [x for x in a.ids if x != "rocks"] or ([] if a.ids else BODIES):
        b = BODIES[i]; (v, f), normals = model(i, a)
        d = a.out / i; d.mkdir(parents=True, exist_ok=True); v, f, sky = clean(v, f, 90000 if normals else 52000, last(i), BODIES[i].get("voxel", 0)); (d / "shape.bin").write_bytes(pack(v, f, sky)); im, flat = picture(b, a)
        if im: im.save(d / "color.jpg", quality=86)
        if normals: normals.save(d / "normal.webp", quality=88)
        n = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]); vol = float((v[f[:, 0]] * n).sum() / 6)
        print(i, len(v), len(f), "sky %.2f..%.2f" % (sky.min(), sky.max()), "mean/max radius %.4f" % np.cbrt(vol * .75 / np.pi), "" if flat is None else "color " + ",".join("%.3f" % x for x in flat), flush=True)


if __name__ == "__main__":
    main()
