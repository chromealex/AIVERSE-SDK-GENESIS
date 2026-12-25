"""Life of the seas for the way under water (examples/atlas/sea-life.js), modelled in Blender: Earth's kinds and, for
computed planets, the body plans of the model (names plan_*).

    python3 tools/blender/sea.py examples/atlas/sea [name ...]

Needs Python 3.11 and the packages bpy, numpy, pillow, scipy, scikit-image. One kind takes from seconds to two minutes,
all of them about a quarter of an hour in four processes: give each process its own names.

Every kind becomes NAME.bin (zlib), NAME.webp and NAME.r.webp. Metres, nose at +x, y up, sizes of a grown animal.
NAME.bin: uint32 levels; for each level uint32 vertices, indices; float32 half size of the box; then per level the
vertices, 16 bytes each (int16 x 3 place / half size, int16 flex; int8 x 3 normal, uint8 part; uint16 x 2 uv), and uint16
indices, padded to 4; at the very end float32: how deep the relief is, metres. Parts: 0 body, 1 side fin, 2 arm or
tentacle, 3 eye, 4 light organ, 5 clear jelly, 6 thin fin.
NAME.webp: colour, square root of the reflectance; alpha is the gloss. NAME.r.webp: height of the skin, 0 to 1 of that
depth; alpha is 1 - 0.7 x the share of light that comes through from behind. Both have one layout, 1024 x 768, for large animals up
to 1536 x 1152: above, the side of the body from nose to tail, back to belly; below left the fins, below right a strip of
teeth, the eye and the light organ.
Animals without a simple tube of a body (sea pig, whales, octopuses) are sculpted as one skin by sea_form.py.
Shapes and colours were drawn after descriptions of the species; nothing is copied from other models.
"""
import math, struct, sys, zlib
from pathlib import Path
import numpy as np
import bpy
from PIL import Image
from scipy.ndimage import gaussian_filter
sys.path.insert(0, str(Path(__file__).resolve().parent))
from sea_form import Sweep, fuse, join_normals

W, H, BODY = 1024, 768, 512            # the picture; canvas() makes it finer for the large animals
Q = W / 512
THIN = .7                              # alpha of the relief picture is 1 - THIN * share of light that comes through
FINE = 1.0  # share of the rows and columns of every grid: the levels of detail are the same drawing with fewer lines
some = lambda n: range(max(3, int(round(n * min(1, FINE * 1.3)))))  # fewer of the many threads
thick = lambda: min(1, FINE * 1.3)**-.7
rng = np.random.default_rng(7)


# ---------- meshes ----------
class Mesh:
    def __init__(self):
        self.v, self.f, self.uv, self.flex, self.kind = [], [], [], [], []

    def add(self, v, f, uv, flex=0.0, kind=0):
        n = sum(len(a) for a in self.v); v = np.asarray(v, float); k = len(v)
        self.v.append(v); self.f += [tuple(i + n for i in q) for q in f]; self.uv.append(np.asarray(uv, float))
        self.flex.append(np.broadcast_to(np.asarray(flex, float), (k,)).copy()); self.kind.append(np.full(k, kind)); return self

    def grid(self, p, uv, flex=0.0, kind=0, close=False):  # p: a x b x 3
        uv = np.broadcast_to(uv, p.shape[:2] + (2,)); flex = np.broadcast_to(flex, p.shape[:2]) if np.ndim(flex) else flex
        if FINE < 1:  # a simpler model for afar: fewer rows and columns, the ends stay
            i, j = (np.unique(np.round(np.linspace(0, n - 1, min(n, max(3, int(round((n - 1) * FINE)) + 1)))).astype(int)) for n in p.shape[:2])
            if close: j = np.unique(np.linspace(0, p.shape[1], min(p.shape[1], max(3, int(round(p.shape[1] * FINE)))), endpoint=False).astype(int))
            p, uv = p[i][:, j], uv[i][:, j]; flex = flex[i][:, j] if np.ndim(flex) else flex
        a, b = p.shape[:2]; f = []
        for i in range(a - 1):
            for j in range(b if close else b - 1):
                k = (j + 1) % b; f.append((i * b + j, i * b + k, (i + 1) * b + k, (i + 1) * b + j))
        fl = np.broadcast_to(flex, (a, b)).reshape(-1) if np.ndim(flex) else flex
        return self.add(p.reshape(-1, 3), f, uv.reshape(-1, 2), fl, kind)


def curve(points, s):  # smooth through the points (x, y), flat past the ends
    x, y = np.array(points, float).T; m = np.gradient(y, x); s = np.clip(s, x[0], x[-1]); i = np.clip(np.searchsorted(x, s, side="right") - 1, 0, len(x) - 2)
    h = x[i + 1] - x[i]; t = (s - x[i]) / h
    d = np.diff(y) / np.diff(x); m[0], m[-1] = d[0], d[-1]
    for k in range(1, len(x) - 1): m[k] = 0 if d[k - 1] * d[k] <= 0 else 2 * d[k - 1] * d[k] / (d[k - 1] + d[k])
    return (2 * t**3 - 3 * t**2 + 1) * y[i] + (t**3 - 2 * t**2 + t) * h * m[i] + (-2 * t**3 + 3 * t**2) * y[i + 1] + (t**3 - t**2) * h * m[i + 1]


def fin_uv(a, b): return np.stack([.01 + .72 * a, (BODY + 4 * Q + (H - BODY - 8 * Q) * b) / H], -1)
def eye_uv(a, b): return np.stack([.76 + .22 * a, (BODY + (4 + 58 * b) * Q) / H], -1)
def tooth_uv(a, b): return np.stack([.7415 + .004 * a, (BODY + (6 + 110 * b) * Q) / H], -1)
def glow_uv(a, b): return np.stack([.76 + .22 * a, (BODY + (70 + 50 * b) * Q) / H], -1)


def body(m, L, top, bot, wid, square=1.0, ns=64, na=28, y0=None, flex=0.0):
    """A body between a back line and a belly line (shares of the length against s, nose 0, tail root 1)."""
    s = (1 - np.cos(np.linspace(0, 1, ns) * math.pi)) / 2 * .35 + np.linspace(0, 1, ns) * .65; a = np.linspace(0, 2 * math.pi, na, endpoint=False)
    blur = lambda c: sum(curve(c, np.clip(s + d * np.minimum(1, s * 12), 0, 1)) for d in (-.045, -.03, -.015, 0, .015, .03, .045)) / 7; t, b, w = blur(top), blur(bot), blur(wid); q = np.clip(s / .028, 0, 1); q = np.maximum(np.sqrt(1 - (1 - q)**2), .12); m0 = (t + b) / 2; t, b, w = m0 + (t - m0) * q, m0 + (b - m0) * q, w * q; mid = (t + b) / 2; c, z = np.cos(a), np.sin(a)
    ce = np.sign(c) * np.abs(c)**square; ze = np.sign(z) * np.abs(z)**square
    p = np.zeros((ns, na, 3)); p[..., 0] = (.5 - s)[:, None] * L; p[..., 1] = (mid[:, None] + (t - b)[:, None] / 2 * ce) * L; p[..., 2] = w[:, None] * ze * L
    v = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); uv = np.stack(np.broadcast_arrays((.004 + .992 * s)[:, None], (2 + (BODY - 5) * v)[None] / H), -1)
    m.grid(p, uv, flex, 0, True)
    for i, tip in ((0, 1), (ns - 1, 0)):  # caps
        q = p[i]; m.add(np.vstack([q, q.mean(0)[None] + [[tip * .002 * L, 0, 0]]]), [((j + 1) % na, j, na) if tip else (j, (j + 1) % na, na) for j in range(na)], np.vstack([uv[i], uv[i].mean(0)[None]]))
    return lambda s_, a_: np.array([(.5 - s_) * L, float((curve(top, s_) + curve(bot, s_)) / 2 + (curve(top, s_) - curve(bot, s_)) / 2 * math.cos(a_)) * L, float(curve(wid, s_) * math.sin(a_)) * L])


def sheet(m, base, tip, n=18, k=6, bow=0.0, kind=6, flex=(0.15, 1), edge=None, thick=.0):
    """A fin: from the line `base` (k x 3) to the line `tip`; rays run from one to the other."""
    base, tip = np.asarray(base, float), np.asarray(tip, float); u = np.linspace(0, 1, n); w = np.linspace(0, 1, k)
    lay = lambda q: np.stack([np.interp(u, np.linspace(0, 1, len(q)), q[:, i]) for i in range(3)], -1)
    for _ in range(3 if 2 < len(tip) < 9 else 0): q = np.empty((2 * len(tip), 3)); q[0], q[-1] = tip[0], tip[-1]; q[1:-1:2], q[2:-1:2] = tip[:-1] * .75 + tip[1:] * .25, tip[:-1] * .25 + tip[1:] * .75; tip = q  # round the corners
    B, T = lay(base), lay(tip)
    if edge is not None: T = B + (T - B) * np.asarray([edge(x) for x in u])[:, None]
    p = B[:, None] * (1 - w)[None, :, None] + T[:, None] * w[None, :, None]; nrm = np.cross(T.mean(0) - B.mean(0), B[-1] - B[0]); nrm = nrm / (np.linalg.norm(nrm) + 1e-9)
    p = p + nrm * (np.sin(w * math.pi) * bow)[None, :, None]
    uv = np.stack(np.broadcast_arrays(u[:, None], w[None]), -1); uv = fin_uv(uv[..., 0], uv[..., 1]); f = np.broadcast_to(flex[0] + (flex[1] - flex[0]) * w[None], (n, k))
    if thick:  # a flipper has a body: two sides that meet at the edge
        t = np.sin(np.linspace(0, 1, n) * math.pi)[:, None]**.6 * (1 - w[None]**2 * .85) * thick
        for sgn in (1, -1): m.grid(p + nrm * (t * sgn)[..., None], uv, f, kind)
        return
    m.grid(p, uv, f, kind)


def ball(m, c, r, uvf, kind=3, n=12, look=(0, 0, 1), flat=1.0, flex=0.0):
    look = np.asarray(look, float) / np.linalg.norm(look); x = np.cross([0, 1, 0], look); x = x / (np.linalg.norm(x) + 1e-9); y = np.cross(look, x)
    t = np.linspace(0, math.pi * .62, n // 2 + 1); a = np.linspace(0, 2 * math.pi, n + 1)
    p = np.asarray(c) + r * (np.sin(t)[:, None, None] * (np.cos(a)[None, :, None] * x + np.sin(a)[None, :, None] * y) + np.cos(t)[:, None, None] * look * flat)
    q = (t / (math.pi * .62))[:, None] * .5; uv = uvf(.5 + q * np.cos(a)[None], .5 + q * np.sin(a)[None]); m.grid(p, uv, flex, kind)


def tube(m, path, rad, na=8, uvf=None, kind=2, flex=None, cap=True):
    path = np.asarray(path, float); n = len(path); rad = np.broadcast_to(rad, (n,)); t = np.gradient(path, axis=0); t /= np.linalg.norm(t, axis=1)[:, None] + 1e-12
    ref = np.array([0, 0, 1.0]) if abs(t[0][2]) < .9 else np.array([1.0, 0, 0]); p = np.zeros((n, na, 3)); a = np.linspace(0, 2 * math.pi, na, endpoint=False); x = np.cross(t[0], ref)
    for i in range(n):
        x = x - t[i] * np.dot(x, t[i]); x /= np.linalg.norm(x) + 1e-12; y = np.cross(t[i], x); p[i] = path[i] + rad[i] * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y)
    u = np.linspace(0, 1, n); v = np.abs(np.linspace(-1, 1, na, endpoint=False)); uv = (uvf or fin_uv)(*np.broadcast_arrays(v[None], u[:, None])); fl = u if flex is None else np.interp(u, np.linspace(0, 1, len(flex)), flex)
    m.grid(p, uv, np.broadcast_to(fl[:, None], (n, na)), kind, True)
    if cap and FINE == 1: m.add(np.vstack([p[-1], path[-1][None]]), [(j, (j + 1) % na, na) for j in range(na)], np.vstack([uv[-1], uv[-1][:1]]), fl[-1], kind)


def revolve(m, prof, na=40, uvf=None, kind=5, flex=0.0, wave=None):  # prof: r, y
    prof = np.asarray(prof, float); n = len(prof); a = np.linspace(0, 2 * math.pi, na + 1); k = np.ones((n, na + 1)) if wave is None else wave(np.linspace(0, 1, n)[:, None], a[None])
    p = np.stack([prof[:, :1] * np.cos(a) * k, np.broadcast_to(prof[:, 1:], (n, na + 1)), prof[:, :1] * np.sin(a) * k], -1); u, v = np.broadcast_arrays(a[None] / (2 * math.pi), np.linspace(0, 1, n)[:, None])
    uv = np.stack([.004 + .992 * u, (2 + (BODY - 5) * v) / H], -1) if uvf is None else uvf(u, v); m.grid(p, uv, np.broadcast_to(np.interp(np.linspace(0, 1, n), np.linspace(0, 1, np.size(flex)), np.atleast_1d(flex))[:, None], (n, na + 1)), kind)


# ---------- paint ----------
def noise(w, h, fx, fy, seed=0, oct=4, wrap=True):
    r = np.random.default_rng(seed); out = np.zeros((h, w)); amp = 1; tot = 0
    for _ in range(oct):
        gx, gy = max(2, int(fx)), max(2, int(fy)); g = r.random((gy + 1, gx + 1)); g[:, -1] = g[:, 0]
        x, y = np.meshgrid(np.linspace(0, gx, w, endpoint=False), np.linspace(0, gy, h, endpoint=False)); i, j = x.astype(int), y.astype(int); f, k = x - i, y - j; f = f * f * (3 - 2 * f); k = k * k * (3 - 2 * k)
        out += amp * ((g[j, i] * (1 - f) + g[j, i + 1] * f) * (1 - k) + (g[j + 1, i] * (1 - f) + g[j + 1, i + 1] * f) * k); tot += amp; amp *= .55; fx *= 2.1; fy *= 2.1
    return out / tot


def cells(w, h, fx, fy, seed=0, jitter=.8):  # distance to the nearest point and to the border between two
    r = np.random.default_rng(seed); gx, gy = int(fx), int(fy); px = r.random((gy, gx, 2)) * jitter + (1 - jitter) / 2; x, y = np.meshgrid(np.arange(w) / w * gx, np.arange(h) / h * gy); i, j = x.astype(int), y.astype(int); d1 = np.full((h, w), 9.0); d2 = d1.copy()
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            q = px[(j + b) % gy, (i + a) % gx]; d = np.hypot(i + a + q[..., 0] - x, j + b + q[..., 1] - y); d2 = np.where(d < d1, d1, np.minimum(d2, d)); d1 = np.minimum(d1, d)
    return d1, d2 - d1


def canvas(q):
    """The size of the pictures: 1 = 512 x 384. The painting below is in shares of the body, it does not change with the size."""
    global W, H, BODY, Q, S, V, X, Y
    Q = q; W, H, BODY = int(512 * q), int(384 * q), int(256 * q); S, V = np.meshgrid((np.arange(W) + .5) / W, (np.arange(BODY) + .5) / BODY)  # along the body, from back to belly
    X, Y = np.meshgrid((np.arange(W) + .5) / W / .74, (np.arange(H - BODY) + .5) / (H - BODY))                                              # the fins: along the edge, from root to tip


canvas(2)
ease = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
rgb = lambda *c: np.array(c, float)


def mixc(a, b, k): return a * (1 - k[..., None]) + b * k[..., None]
def soft(x, r): return gaussian_filter(x, r * Q, mode="nearest")


class Skin:
    """Colour c, gloss g, height r (0..1, `deep` metres from lowest to highest) and thin (how much light comes through) of the body;
    fin, fg, fr, ft are the same for the fins. Every painter adds to them; image() darkens hollows and writes both pictures."""
    def __init__(self, back, side, belly, turn=(.28, .62), gloss=.45, seed=1, rough=.10, deep=.002, thin=0.0):
        self.seed = seed; k = V + (noise(W, BODY, 8, 5, seed) - .5) * .16 + (noise(W, BODY, 40, 20, seed + 3) - .5) * .06; c = mixc(mixc(np.broadcast_to(rgb(*back), (BODY, W, 3)), rgb(*side), ease(turn[0] - .16, turn[0] + .1, k)), rgb(*belly), ease(turn[1] - .12, turn[1] + .14, k))
        self.c = c * (1 + rough * (noise(W, BODY, 60, 30, seed + 1)[..., None] - .5) * 2); self.g = np.full((BODY, W), float(gloss)); self.r = np.full((BODY, W), .5); self.thin = np.full((BODY, W), float(thin)); self.deep = deep
        n = H - BODY; self.fin = np.broadcast_to(rgb(*side) * .8, (n, W, 3)).copy(); self.fg = np.full((n, W), gloss * .5); self.fr = np.full((n, W), .5); self.ft = np.full((n, W), .35); self.iris = rgb(.55, .50, .35); self.pupil = .52; self.slit = (1, 1); self.glow = rgb(.2, .6, 1.); self.hollow = 1.0

    # ----- the grain of a skin -----
    def scales(self, fx=70, fy=34, k=.22, start=.2, high=.30, flash=.25, stop=1.1, v1=2):
        """Overlapping round scales: each lies on the next one towards the tail."""
        x, y = S * fx, V * fy; best = np.full(x.shape, 1e9); edge = np.zeros_like(x); cell = np.zeros_like(x); rng_ = np.random.default_rng(self.seed + 40); luck = rng_.random((int(fy) + 6, int(fx) + 6))
        for j in (-1, 0, 1):
            row = np.floor(y) + j; off = np.mod(row, 2) * .5
            for i in (-2, -1, 0, 1):
                cx = np.floor(x - off) + i + off; dx, dy = x - cx, (y - row - .5) / 1.02; d = np.hypot(np.maximum(dx - .15, 0) * .95 + np.minimum(dx, 0) * .4, dy * .95); hit = (d < 1) & (dx > -.6) & (cx < best); best = np.where(hit, cx, best); edge = np.where(hit, d, edge); cell = np.where(hit, luck[(row.astype(int) + 3) % luck.shape[0], (np.floor(cx).astype(int) + 3) % luck.shape[1]], cell)
        m = ease(start, start + .05, S) * ease(stop + .02, stop - .02, S) * ease(v1 + .03, v1 - .03, V); rim = ease(.80, .97, edge); h = edge**1.5 * .8 - .5 * rim; ring = .04 * np.cos(edge * 26) * ease(.25, .5, edge)
        self.r += high * m * (h + ring - .25); lum = 1 + m * (k * (.75 * edge - .25) - k * 1.7 * rim + (cell - .5) * k * .7); self.c *= lum[..., None]; self.g = np.clip(self.g * (1 + m * ((cell - .5) * flash * 2 - .5 * rim)), 0, 1); return self

    def grain(self, fx, fy, high=.2, k=.08, seed=0, oct=3, mask=1.0):  # fine leather, slime, denticles
        n = noise(W, BODY, fx, fy, self.seed + 60 + seed, oct) - .5; self.r += high * n * mask; self.c *= (1 + k * 2 * n * mask)[..., None]; return self

    def warts(self, fx, fy, high=.4, size=.35, k=.15, col=None, mask=1.0, seed=0, share=1.0):
        d, _ = cells(W, BODY, fx, fy, self.seed + 80 + seed); q = ease(size, size * .25, d) * mask
        if share < 1: q = q * ease(1 - share, 1 - share + .12, noise(W, BODY, fx * .4, fy * .4, self.seed + 81 + seed, 2))
        self.r += high * q; self.c = mixc(self.c, rgb(*col), q * k) if col else self.c * (1 + k * q)[..., None]; return self

    def wrinkles(self, fx, fy, high=.3, k=.25, mask=1.0, seed=0, warp=.8):  # creases that wind along lines of equal noise
        n = noise(W, BODY, fx, fy, self.seed + 100 + seed, 3); q = np.abs(np.mod(n * 9 * warp + V * 2, 1) - .5) * 2; q = ease(.30, .0, q) * mask; self.r -= high * q; self.c *= (1 - k * q)[..., None]; return self

    def rings(self, n, high=.3, k=.15, wob=.3, mask=1.0):  # folds across the body
        q = .5 + .5 * np.cos((S * n + wob * (noise(W, BODY, 12, 8, self.seed + 120) - .5) * 4) * 2 * math.pi); q = q**3 * mask; self.r -= high * q; self.c *= (1 - k * q)[..., None]; return self

    def blotch(self, fx, fy, col, a=.52, b=.62, k=.6, mask=1.0, seed=0, oct=5): return self.put(ease(a, b, noise(W, BODY, fx, fy, self.seed + 140 + seed, oct)) * mask, col, k)
    def specks(self, fx, fy, col, size=.25, k=.7, mask=1.0, share=.6, seed=0):
        d, _ = cells(W, BODY, fx, fy, self.seed + 160 + seed, .9); return self.put(ease(size, size * .4, d) * ease(1 - share - .1, 1 - share + .1, noise(W, BODY, fx * .6, fy * .6, self.seed + 161 + seed, 1)) * mask, col, k)

    def scars(self, n, col, long=.05, w=.0014, k=.6, s0=0, s1=1, v0=0, v1=1, seed=0, bend=.6):
        r = np.random.default_rng(self.seed + 180 + seed)
        for _ in range(n):
            x, y, a, l = r.uniform(s0, s1), r.uniform(v0, v1), r.normal(0, bend), long * r.uniform(.3, 1.2); i0, i1 = int(max(0, (x - l) * W)), int(min(W, (x + l) * W) + 1); dx, dy = S[:, i0:i1] - x, (V[:, i0:i1] - y) * .45; u = dx * math.cos(a) + dy * math.sin(a); q = -dx * math.sin(a) + dy * math.cos(a) + .3 * u * u / l * r.normal(); m = ease(w, w * .3, np.abs(q)) * ease(l, l * .6, np.abs(u)); self.c[:, i0:i1] = mixc(self.c[:, i0:i1], rgb(*col), m * k * r.uniform(.4, 1)); self.r[:, i0:i1] += .12 * m
        return self

    def veins(self, fx, fy, col, k=.4, high=.0, seed=0, mask=1.0):
        n = noise(W, BODY, fx, fy, self.seed + 200 + seed, 4); q = ease(.035, .008, np.abs(n - .5)) * mask; self.r += high * q; return self.put(q, col, k)

    # ----- marks and features -----
    def put(self, mask, col, k=1.0): self.c = mixc(self.c, rgb(*col), np.clip(mask, 0, 1) * k); return self
    def press(self, mask, high): self.r += np.broadcast_to(mask, self.r.shape) * high; return self

    def gill(self, s=.23, depth=.55, slits=1, v0=.35, v1=.78, gap=.022, bend=.05, plate=True):
        for i in range(slits):
            a = ease(v0 - .02, v0 + .03, V) * ease(v1 + .02, v1 - .03, V); x = s + i * gap + bend * np.sin(np.clip((V - v0) / (v1 - v0), 0, 1) * math.pi); d = S - x; m = ease(.006, .001, np.abs(d)) * a; self.c *= (1 - depth * m)[..., None]; self.r -= .5 * m
            if plate and slits == 1:  # the cover of the gills stands above the flank; a second bone lies before it
                self.r += .35 * ease(-.05, -.002, d) * ease(.003, 0, d) * a; e = S - (x - .055); q = a * ease(.004, .001, np.abs(e)); self.r -= .22 * q; self.c *= (1 - .3 * depth * q)[..., None]; self.g = np.clip(self.g + .12 * a * ease(-.11, -.06, d) * ease(0, -.01, d), 0, 1)
            elif slits > 1: self.r += .3 * ease(-.010, -.002, d) * ease(0, -.002, d) * a
        return self

    def mouth(self, s1=.07, v=.60, slope=.6, depth=.75, w=.012, lip=.35):
        d = V - (v + (S - s1 * .5) * slope); a = ease(s1, s1 * .8, S); q = ease(w, w * .2, np.abs(d)) * a; self.c *= (1 - depth * q)[..., None]; self.r -= .6 * q; self.r += lip * a * (ease(w * 4, w * 1.2, np.abs(d)) - ease(w * 1.2, w * .5, np.abs(d))); return self

    def nostril(self, s=.055, v=.36, r=.006):
        for i in (0, 1): d = np.hypot(S - s - i * r * 3.2, (V - v - i * .01) * .42); self.c *= (1 - .8 * ease(r, r * .5, d))[..., None]; self.r += .3 * (ease(r * 2, r * 1.2, d) - 2 * ease(r, r * .6, d))
        return self

    def socket(self, s, v, r, k=.35, asp=.45):  # the ring around an eye
        d = np.hypot(S - s, (V - v) * asp) / r; self.r += .3 * ease(1.55, 1.2, d) - .3 * ease(1.15, .95, d); self.c *= (1 - k * ease(1.35, 1.05, d))[..., None]; return self

    def line(self, v=.36, drop=.12, k=.3, n=70):
        y = v + drop * ease(.25, .6, S); m = ease(.22, .27, S); d = np.abs(V - y); q = ease(.012, .003, d) * m; self.c *= (1 - k * q * (.6 + .4 * np.cos(S * n * 6.283)))[..., None]; self.r += .16 * (ease(.022, .010, d) - 1.6 * ease(.008, .003, d) * (np.cos(S * n * 6.283) > 0)) * m; return self

    def fins(self, a, b=None, edge=None, rays=34, k=.35, gloss=.2, thin=.75, high=.5, split=True, spots=None):
        """Skin between rays that fork towards the edge: the skin lets light through, the rays less."""
        n = H - BODY; c = mixc(np.broadcast_to(rgb(*a), (n, W, 3)), rgb(*(b or a)), ease(.0, 1, Y)); t = X * rays + (noise(W, n, 6, 3, self.seed + 5, 2) - .5) * .15; one = np.abs(np.mod(t, 1) - .5) * 2; two = np.abs(np.mod(t * 2, 1) - .5) * 2; f = ease(.45, .75, Y) if split else 0 * Y
        ray = ease(.62, .80, one) * (1 - f) + ease(.55, .80, two) * f; bars = .5 + .5 * np.cos(Y * 60 * 6.283); c = c * (1 - k * (1 - ray) * ease(0, .2, Y) * .6 + .25 * k * ray)[..., None]; c = c * (1 + .22 * (noise(W, n, 40, 14, 5)[..., None] - .5) + .10 * (noise(W, n, 160, 50, 6, 2)[..., None] - .5))
        if spots: d, _ = cells(W, n, spots[1], spots[2], self.seed + 7); c = mixc(c, rgb(*spots[0]), ease(.36, .2, d) * .8)
        if edge: c = mixc(c, rgb(*edge), ease(.80, .94, Y + .05 * (noise(W, n, 50, 4, 8) - .5)))
        self.fin = c; self.fg = gloss * (1 + .5 * ray); self.fr = .5 + high * (ray - .5) * (1 - .3 * Y) * (1 - .12 * bars * ray); self.ft = thin * (1 - .65 * ray) * (.45 + .55 * Y); return self

    def limb(self, c, d=None, rings=0, high=.3, k=.15, thin=.3, gloss=.4, warts=0, seed=0):
        """Thick limbs: the panel of the fins as a skin, x around the limb, y from root to tip."""
        n = H - BODY; q = mixc(np.broadcast_to(rgb(*c), (n, W, 3)), rgb(*(d or c)), ease(.2, 1, Y)); m = noise(W, n, 26, 12, self.seed + 220 + seed, 5) - .5; self.fin = q * (1 + k * 2 * m)[..., None]; self.fr = .5 + high * .7 * m; self.fg = np.full((n, W), float(gloss)) * (1 + .5 * m); self.ft = np.full((n, W), float(thin)); root = ease(0, .10, Y)
        if rings: w = (.5 + .5 * np.cos((Y * rings + .35 * m) * 6.283))**3 * root; self.fr -= high * w; self.fin *= (1 - k * w)[..., None]
        if warts: d_, _ = cells(W, n, warts, warts * .4, self.seed + 9); w = ease(.36, .1, d_) * root; self.fr += high * w; self.fin *= (1 + k * w)[..., None]
        return self

    def leaf(self, a, b, old, ribs=0, wavy=1):
        """Blades: x from the middle rib (0) to the edge (1), or across the whole blade when it has several ribs; y from root to tip."""
        n = H - BODY; m = noise(W, n, 14, 20, self.seed + 230, 5); c = mixc(np.broadcast_to(rgb(*a), (n, W, 3)), rgb(*b), np.clip(Y * .8 + (m - .5) * 1.4, 0, 1)); fold = np.sin(X * 9 + Y * 34 + 6 * noise(W, n, 6, 10, self.seed + 231, 3)) * wavy; vein = (.5 + .5 * np.cos(X * 6.283 * ribs))**6 if ribs else ease(.10, .02, X) + .5 * (.5 + .5 * np.cos((Y * 46 - X * 9) * 6.283))**8 * ease(1, .4, X)
        c = c * (1 - .35 * vein + .10 * fold)[..., None]; q = ease(.58, .70, noise(W, n, 20, 30, self.seed + 232, 4) + .25 * ease(.7, 1, Y)); c = mixc(c, rgb(*old), q * .75); d, _ = cells(W, n, 60, 60, self.seed + 233); w = ease(.22, .12, d) * ease(.55, .65, noise(W, n, 9, 14, self.seed + 234, 2)); self.fin = mixc(c, rgb(*(np.array(b) * .5 + .5 * np.mean(b))), w * .5) * (1 + .25 * (noise(W, n, 90, 90, 3, 2) - .5))[..., None]; self.fr = .5 + .25 * fold + .3 * vein + .15 * w + .12 * (noise(W, n, 60, 60, 4, 2) - .5); self.fg = .55 - .3 * q; self.ft = np.clip(.9 - .5 * vein - .4 * q, 0, 1); return self

    def suckers(self, n=26, col=(.7, .5, .45), two=True, high=.6, at=.93, k=.8):  # on the inner side of an arm: x = 1 is turned away from `up`
        for i in ((0, .5) if two else (0,)): x = X - (at - (.10 if i else 0)); y = np.mod(Y * n + i, 1) - .5; r = np.hypot(x * 5.5, y * .8 / (1.05 - .5 * Y)); m = ease(.36, .30, r) * (X < 1.0); self.fin = mixc(self.fin, rgb(*col), m * k); self.fr += high * (ease(.40, .28, r) - 1.4 * ease(.22, .12, r)) * (X < 1); self.fin *= (1 - .45 * ease(.2, .1, r) * (X < 1))[..., None]
        return self

    def image(self):
        n = H - BODY; c, r = np.concatenate([self.c, self.fin]), np.clip(np.concatenate([self.r, self.fr]), 0, 1); g, t = np.concatenate([self.g, self.fg]), np.concatenate([self.thin, self.ft])
        for a, b in ((0, BODY), (BODY, H)): low = soft(r[a:b], 5) - r[a:b]; c[a:b] *= (1 - np.clip(self.hollow * 1.3 * low, -.25, .6))[..., None]; g[a:b] *= 1 - np.clip(1.2 * low, 0, .5)
        yy, xx = np.mgrid[0:n, 0:W]; m = (yy < 66 * Q) & (xx > W * .752); ex, ey = (xx / W - .87) / .11, (yy - 33 * Q) / (29. * Q); e = np.hypot(ex, ey); a = np.arctan2(ey, ex); p = np.hypot(ex / self.slit[0], ey / self.slit[1]); fibre = .55 + .9 * noise(W, n, 40, 40, 9, 3) * (1 + .25 * np.cos(a * 46 + 5 * e)); q = np.broadcast_to(self.iris, (n, W, 3)) * (fibre * (1.25 - .55 * ease(.6, .95, e)))[..., None]; q = mixc(q, self.iris * 1.7 + .02, ease(.10, .03, np.abs(p - self.pupil - .06)) * .7); q = mixc(q, rgb(.010, .010, .013), ease(self.pupil + .04, self.pupil, p)); q = mixc(q, rgb(.03, .03, .03), ease(.86, .97, e))
        c[BODY:][m] = q[m]; g[BODY:][m] = 1.; r[BODY:][m] = .5; t[BODY:][m] = 0; m = (yy >= 66 * Q) & (xx > W * .752); c[BODY:][m] = self.glow * (1 + .5 * (noise(W, n, 60, 40, 4)[m][:, None] - .5)); g[BODY:][m] = .9; r[BODY:][m] = .5; t[BODY:][m] = .8
        m = (xx > W * .735) & (xx < W * .750); c[BODY:][m] = (rgb(.52, .47, .36) * (1 + .25 * noise(W, n, 80, 30, 6)[..., None]))[m]; g[BODY:][m] = .8; r[BODY:][m] = .5; t[BODY:][m] = .3
        b = lambda x: (np.clip(x, 0, 1) * 255 + .5).astype(np.uint8); return Image.fromarray(np.dstack([b(np.sqrt(np.clip(c, 0, 1))), b(g)]), "RGBA"), Image.fromarray(np.dstack([b(r)] * 3 + [b(1 - THIN * np.clip(t, 0, 1))]), "RGBA")  # never clear: some browsers lose the colour there


# ---------- out ----------
def thing(name, m):
    me = bpy.data.meshes.new(name); me.from_pydata(np.vstack(m.v).tolist(), [], m.f); uv = np.vstack(m.uv); layer = me.uv_layers.new(name="UV"); idx = np.zeros(len(me.loops), np.int32); me.loops.foreach_get("vertex_index", idx); layer.data.foreach_set("uv", uv[idx].astype(np.float32).ravel())
    for key, val in (("flex", np.concatenate(m.flex)), ("kind", np.concatenate(m.kind).astype(float))): me.attributes.new(key, "FLOAT", "POINT").data.foreach_set("value", val.astype(np.float32))
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob; me.shade_smooth(); return ob


def save(out, name, m, skin, levels):  # levels: other meshes of the same kind, or shares of the triangles of m to keep
    bpy.ops.wm.read_factory_settings(use_empty=True); half = max(float(np.abs(np.vstack(q.v)).max()) for q in [m] + [x for x in levels if isinstance(x, Mesh)]) * 1.0001; blob = [struct.pack("<I", len(levels))]; data = []; report = []
    for lv in levels:
        ob = thing(name, lv if isinstance(lv, Mesh) else m)
        if not isinstance(lv, Mesh) and lv < 1: ob.modifiers.new("less", "DECIMATE").ratio = lv
        ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); q = ev.to_mesh(); q.calc_loop_triangles(); n = len(q.vertices); co = np.zeros(n * 3, np.float32); q.vertices.foreach_get("co", co); no = np.zeros(n * 3, np.float32); q.vertices.foreach_get("normal", no); fl = np.zeros(n, np.float32); q.attributes["flex"].data.foreach_get("value", fl); kd = np.zeros(n, np.float32); q.attributes["kind"].data.foreach_get("value", kd)
        nl = len(q.loops); luv = np.zeros(nl * 2, np.float32); q.uv_layers[0].data.foreach_get("uv", luv); lv_ = np.zeros(nl, np.int32); q.loops.foreach_get("vertex_index", lv_); tri = np.zeros(len(q.loop_triangles) * 3, np.int32); q.loop_triangles.foreach_get("loops", tri); luv = luv.reshape(-1, 2)
        key = np.stack([lv_, np.round(luv[:, 0] * 4096), np.round(luv[:, 1] * 4096)], 1).astype(np.int64); uq, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1); vi = lv_[first]; ix = inv[tri]; co, no = co.reshape(-1, 3), no.reshape(-1, 3); no = join_normals(co, no, half); co, no = co[vi], no[vi]
        if len(vi) > 65535: raise SystemExit(name + ": too many vertices")
        # the order the vertex cache likes: as the faces use them
        rec = np.zeros(len(vi), dtype=[("p", "<i2", 3), ("f", "<i2"), ("n", "i1", 3), ("k", "u1"), ("t", "<u2", 2)]); rec["p"] = np.round(co / half * 32767); rec["f"] = np.round(np.clip(fl[vi], -1, 1) * 32767); rec["n"] = np.round(no * 127); rec["k"] = np.round(kd[vi]); rec["t"] = np.round(np.clip(luv[first], 0, 1) * 65535)
        blob.append(struct.pack("<IIf", len(vi), len(ix), half)); raw = ix.astype("<u2").tobytes(); data.append(rec.tobytes() + raw + b"\0" * (-len(raw) % 4)); report.append(len(ix) // 3); ev.to_mesh_clear()
    z = zlib.compress(b"".join(blob + data + [struct.pack("<f", skin.deep)]), 9); (out / (name + ".bin")).write_bytes(z); size = [len(z)]
    for im, end, q in zip(skin.image(), (".webp", ".r.webp"), (88, 80)): im.save(out / (name + end), quality=q, alpha_quality=80, method=6, exact=True); size.append((out / (name + end)).stat().st_size)
    print(f"{name:14s} {report} triangles, {' + '.join(str(x // 1024) for x in size)} KB", flush=True)


# ---------- kinds ----------
KINDS = {}
def kind(f): KINDS[f.__name__] = f; return f


def fish(L, top, bot, wid, skin, eye=(.11, .36, .022), dorsal=(), anal=(), tail=None, pec=(.27, .62, .16, .07), pelvic=None, square=.92, ns=72, na=32, levels=(1, .2, .05), nose=True):
    """eye: s, v, radius; dorsal and anal: (s0, s1, [heights], sweep, spines); tail: (length, spread, fork, stalk); pec: s, v, length, width."""
    m = Mesh(); at = body(m, L, top, bot, wid, square, ns, na); up = lambda s: at(s, 0) - [0, .006 * L, 0]; low = lambda s: at(s, math.pi) + [0, .006 * L, 0]; one = lambda c, s: float(curve(c, np.array([s]))[0])
    asp = math.pi * math.sqrt((((one(top, eye[0]) - one(bot, eye[0])) / 2)**2 + one(wid, eye[0])**2) / 2); skin.socket(eye[0], eye[1], eye[2] * 1.02, asp=asp)
    if nose: skin.nostril(eye[0] * .48, eye[1] + .03, eye[2] * .16)
    for z in (1, -1):
        a = eye[1] * math.pi; c = at(eye[0], a); c[2] = abs(c[2]) * z * .95; ball(m, c, eye[2] * L, eye_uv, 3, 16, (.10, .10, z), .5)
    for line, q, sg in ((up, dorsal, 1), (low, anal, -1)):
        for s0, s1, hs, sweep, *spines in q:
            n = 40; t = np.linspace(0, 1, n); s = s0 + (s1 - s0) * t; h = curve([(i / (len(hs) - 1), x) for i, x in enumerate(hs)], t) * np.minimum(1, t / .10 + .06)**.7
            if spines: h = h * (1 - .22 * np.abs(((t * spines[0]) % 1) - .5) * 2 * (t < spines[1]) * (FINE == 1))
            b = np.array([line(x) for x in s]); e = b + np.stack([-h * sweep * L - .012 * L * t, sg * h * L, 0 * h], -1); sheet(m, b, e, n, 6)
    if tail:
        l, sp, fork, stalk = tail; e = at(1, 0); f = at(1, math.pi); hh = (e[1] - f[1]) / 2 or .01; mid = (e + f) / 2; n = 41; q = np.linspace(-1, 1, n); b = np.stack([np.full(n, mid[0] + .025 * L) - .012 * L * (1 - q * q), mid[1] + q * hh * stalk * .96, 0 * q], -1); reach = l * (1 - fork + fork * np.abs(q)**1.25); reach = reach * (1 - .16 * np.abs(q)**14); t = np.stack([mid[0] - reach * L, mid[1] + q * sp * L * (.35 + .65 * np.abs(q)**.8), 0 * q], -1); p = np.linspace(0, 1, 11)[None, :, None]; g = b[:, None] * (1 - p) + t[:, None] * p; g[..., 1] += (np.sign(q) * np.abs(q)**2 * sp * L * .12)[:, None] * np.sin(p[..., 0] * math.pi); g[..., 2] += (.004 * L * np.sin(q * 9))[:, None] * p[..., 0]; m.grid(g, fin_uv(*np.broadcast_arrays(np.linspace(0, 1, n)[:, None], p[0].T)), np.broadcast_to(.3 + .7 * p[..., 0], (n, 11)), 6)
    for z in (1, -1):
        if pec: s, v, l, w = pec[:4]; dn = pec[4] if len(pec) > 4 else .35; c = at(s, v * math.pi); c[2] = abs(c[2]) * z * .96; o = min(1.5, w / l); fan(m, c, z, l * L, w * L, (12 - 80 * dn, -28 * (1 + o) - 62 * dn), .42, .34)
        if pelvic: s, l, w = pelvic; c = low(s) + [0, .012 * L, z * .022 * L]; fan(m, c, z, l * L, w * L, (-25, -62), .30, .3, 12, 6)
    return m, skin, levels


def band(s, w, bend=0.0, soft=.012, v0=-1, v1=2): x = s + bend * (V - .5)**2 * 4; return ease(w / 2 + soft, w / 2 - soft, np.abs(S - x)) * ease(v0 - .03, v0 + .03, V) * ease(v1 + .03, v1 - .03, V)


@kind
def clownfish():
    k = Skin((.62, .15, .015), (.82, .22, .02), (.86, .34, .06), gloss=.40, deep=.0009)
    for s, w, b in ((.27, .075, -.02), (.58, .085, .05), (.93, .055, 0)): k.put(band(s + .006 * np.sin(V * 21), w + .028, b, .006), (.02, .012, .010)).put(band(s + .006 * np.sin(V * 21), w, b, .006), (.80, .83, .88))
    k.scales(62, 40, .16, .20, .22).grain(140, 80, .06, .05).gill(.225, .45, bend=.045).mouth(.055, .60, .5, .7, .010).specks(120, 60, (.50, .10, .01), .3, .25, share=.4); k.fins((.86, .28, .03), (.80, .22, .02), edge=(.015, .012, .01), rays=30, thin=.7); k.iris = rgb(.62, .26, .04); k.pupil = .50
    return fish(.09, [(0, .02), (.06, .10), (.2, .20), (.42, .235), (.7, .16), (.92, .075), (1, .07)], [(0, -.02), (.06, -.09), (.2, -.17), (.42, -.215), (.7, -.15), (.92, -.075), (1, -.07)], [(0, .012), (.08, .05), (.25, .085), (.5, .08), (.8, .04), (1, .015)], k, (.10, .36, .027), [(.26, .92, [.05, .075, .065, .06, .11, .08, .03], .45, 11, .55)], [(.58, .92, [.05, .10, .09, .03], .5)], (.20, .13, -.16, .95), (.27, .58, .17, .15, .1), (.34, .15, .06), levels=(1, .25, .06))


@kind
def bluetang():
    k = Skin((.015, .055, .50), (.02, .09, .66), (.03, .10, .55), gloss=.45, deep=.0010); x = ease(.05, .0, np.abs(V - (.30 - .12 * np.sin((S - .1) * 3.6))) - .055) * ease(.13, .18, S) * ease(1.02, .98, S); hole = ((S - .50) / .13)**2 + ((V - .36) / .10)**2; y = np.maximum(x, ease(1.7, 1.3, hole) * ease(.35, .42, S)) * ease(.75, 1.0, hole); k.put(y, (.010, .010, .028)); k.put(ease(.93, 1.0, S) * ease(.36, .12, np.abs(V - .5)), (.92, .60, .02))
    k.scales(150, 80, .16, .16, .16, .15).grain(200, 120, .10, .10).line(.34, .05, .15).gill(.205, .5, bend=.03).mouth(.040, .56, .3, .8, .012, .5); k.press(ease(.030, .012, np.abs(S - .945)) * ease(.05, .02, np.abs(V - .5)), .5).put(ease(.024, .010, np.abs(S - .945)) * ease(.035, .012, np.abs(V - .5)), (.80, .74, .40)); k.fins((.03, .10, .66), (.02, .07, .5), edge=(.01, .012, .03), rays=30, thin=.6); k.iris = rgb(.05, .05, .10)
    m, k, l = fish(.24, [(0, .01), (.05, .08), (.18, .19), (.4, .25), (.7, .185), (.93, .055), (1, .05)], [(0, -.02), (.05, -.07), (.18, -.17), (.4, -.235), (.7, -.18), (.93, -.055), (1, -.05)], [(0, .012), (.1, .045), (.3, .07), (.6, .055), (.9, .022), (1, .012)], k, (.12, .27, .020), [(.20, .93, [.03, .055, .065, .065, .06, .03], .3, 9, .4)], [(.42, .93, [.03, .055, .06, .055, .03], .3)], None, (.26, .52, .17, .13, .0), (.32, .10, .04))
    n = m; e = np.linspace(-1, 1, 31); b = np.stack([np.full(31, -.5 * .24 + .004), e * .05 * .24, 0 * e], -1); t = np.stack([-.24 * (.5 + .16 + .045 * np.abs(e)**3), e * .17 * .24, 0 * e], -1); sheet(n, b, t, 31, 9, flex=(.3, 1)); return n, k, l


@kind
def idol():  # Zanclus cornutus
    k = Skin((.78, .66, .22), (.84, .80, .54), (.80, .78, .66), gloss=.40, deep=.0007); k.put(band(.25 + .004 * np.sin(V * 30), .20, .06, .010), (.012, .012, .014)).put(band(.77, .15, -.03, .010), (.012, .012, .014)).put(band(.875, .02, -.03, .006), (.72, .78, .90)).put(ease(.90, .92, S), (.012, .012, .014)); k.put(band(.345, .006, .06, .004), (.72, .78, .90), .8); k.put(ease(.045, .02, np.hypot((S - .07), (V - .34) * .35)), (.80, .28, .03)).put(ease(.05, .035, np.hypot((S - .07), (V - .34) * .35)) * ease(.035, .045, np.hypot((S - .07), (V - .34) * .35)), (.02, .02, .02), .8)
    k.scales(130, 90, .12, .12, .14, .15).grain(180, 100, .08, .06).mouth(.026, .56, .2, .8, .014, .5).gill(.225, .4, bend=.03); k.fins((.86, .82, .52), (.84, .80, .56), rays=24, thin=.7); k.iris = rgb(.10, .05, .03)
    m, k, l = fish(.17, [(0, .015), (.08, .045), (.18, .20), (.36, .33), (.7, .24), (.94, .07), (1, .06)], [(0, -.03), (.08, -.05), (.2, -.19), (.4, -.31), (.7, -.23), (.94, -.07), (1, -.06)], [(0, .012), (.1, .04), (.3, .065), (.6, .05), (.9, .022), (1, .012)], k, (.17, .30, .021), [(.42, .93, [.16, .12, .07, .02], .6)], [(.46, .93, [.12, .13, .07, .02], .6)], (.17, .16, .10, 1), (.30, .55, .15, .10, .1), (.36, .12, .03)); L = .17
    p = np.linspace(0, 1, 30); t = np.stack([.13 - .98 * p**1.25, .285 + .62 * np.sin(p * 1.9)**.9, .02 * np.sin(p * 5)], -1) * L; q = t + np.stack([-.10 * (1 - p)**2 - .010, -.05 * (1 - p) - .008, 0 * p], -1) * L; sheet(m, t, q, 30, 4, flex=(.3, .9)); return m, k, l


@kind
def sergeant():  # Abudefduf saxatilis
    k = Skin((.46, .46, .07), (.42, .52, .50), (.64, .69, .70), (.18, .42), gloss=.60, deep=.0013)
    for s in (.27, .43, .59, .75, .91): k.put(band(s + .008 * np.sin(V * 12 + s * 9), .058, .02, .02, -1, .80), (.018, .02, .025), .95)
    k.scales(48, 26, .22, .17, .32, .35).grain(140, 80, .06, .05).gill(.215, .45, bend=.04).mouth(.045, .54, .3, .8, .012, .5).line(.30, .02, .2); k.fins((.24, .27, .25), (.16, .18, .17), rays=28, thin=.8); k.iris = rgb(.34, .32, .22); k.pupil = .54
    return fish(.17, [(0, .02), (.06, .10), (.2, .22), (.42, .265), (.7, .18), (.93, .07), (1, .065)], [(0, -.02), (.06, -.09), (.2, -.19), (.42, -.235), (.7, -.17), (.93, -.07), (1, -.065)], [(0, .012), (.1, .05), (.3, .08), (.6, .06), (.9, .022), (1, .012)], k, (.12, .33, .027), [(.26, .90, [.05, .07, .075, .13, .03], .5, 13, .66)], [(.55, .90, [.05, .13, .11, .02], .6)], (.24, .18, .42, 1), (.27, .55, .18, .11, .1), (.34, .16, .04))


@kind
def tuna():  # Thunnus albacares
    k = Skin((.010, .020, .075), (.30, .34, .40), (.72, .74, .74), (.26, .50), gloss=.95, rough=.05, deep=.0035); k.put(ease(.05, .015, np.abs(V - .33)) * ease(.28, .4, S) * ease(.98, .85, S), (.62, .46, .05), .55).put(ease(.05, .01, np.abs(V - .26)) * ease(.3, .5, S), (.02, .10, .30), .45)
    for i in range(24): k.put(ease(.007, .002, np.abs(S - (.34 + i * .025) - .03 * V)) * ease(.52, .6, V) * ease(.95, .9, V) * ((.5 + .5 * np.cos(V * 190)) if i % 2 else 1), (.94, .95, .95), .45)
    k.scales(230, 110, .10, .29, .10, .22, .9).scales(90, 46, .12, .24, .16, .1, .42).grain(260, 120, .05, .05).gill(.27, .6, 1, .22, .84, bend=.035).mouth(.09, .60, .5, .75, .010).line(.34, .05, .25); k.press(ease(.035, .01, np.abs(V - .5)) * ease(.90, .95, S), .5); k.fins((.70, .52, .04), (.80, .60, .05), rays=18, thin=.35, gloss=.4); k.iris = rgb(.46, .45, .36); k.pupil = .46
    m, k, l = fish(1.45, [(0, .0), (.1, .062), (.3, .115), (.5, .118), (.75, .065), (.94, .016), (1, .014)], [(0, -.012), (.1, -.062), (.3, -.125), (.5, -.122), (.75, -.065), (.94, -.016), (1, -.014)], [(0, .008), (.1, .045), (.3, .082), (.5, .08), (.75, .042), (.93, .022), (1, .012)], k, (.095, .40, .0135), [(.30, .52, [.105, .05, .03, .015], .7, 13, 1), (.55, .63, [.20, .10, .02], 1.1)], [(.60, .67, [.19, .10, .02], 1.15)], (.085, .165, .80, 1), (.30, .50, .27, .035, .12), (.32, .09, .03), 1.0)
    for i in range(9):
        for y, sg in ((0, 1), (math.pi, -1)):
            s = .66 + i * .034; r = curve([(0, 0), (.3, .115), (.5, .118), (.75, .065), (.94, .016), (1, .014)], np.array([s]))[0]; b = np.array([.5 - s, sg * r * .97, 0]) * 1.45; sheet(m, [b, b - [.028, 0, 0]], [b + [-.028, sg * .032, 0], b + [-.034, sg * .026, 0]], 4, 3)
    return m, k, l


def shark(L, back, side, belly, tips=None, slim=1.0, pec=.20, nose=.0):
    k = Skin(back, side, belly, (.34, .56), gloss=.34, rough=.06, deep=.0016 * L); w = slim; k.blotch(16, 9, back, .45, .7, .25, ease(.62, .5, V)).blotch(60, 26, belly, .60, .8, .05).grain(420, 200, .16, .10, oct=2).grain(120, 60, .10, .06, 1).scars(9, belly, .03, .0011, .25, .2, .95, .1, .6)
    k.gill(.215, .7, 5, .38, .62, .014, .004); d = V - .80 - (S - .06) * .4; a = ease(.10, .085, S) * ease(.045, .055, S); k.put(ease(.016, .006, np.abs(d)) * a, (.03, .018, .018), .9).press(ease(.018, .006, np.abs(d)) * a, -.7).put(ease(.010, .004, np.abs(d + .018)) * a * (np.abs(np.mod(S * 420, 1) - .5) < .33), (.80, .80, .76), .8); k.nostril(.040, .72, .004); k.line(.40, .03, .10, 160)
    for i in range(60): r = np.random.default_rng(i); x, y = .012 + .07 * r.random(), .30 + .5 * r.random(); q = ease(.0016, .0006, np.hypot(S - x, (V - y) * .2)); k.put(q, (.02, .02, .02), .7)  # pores that feel electricity
    k.fins(side, back, tips, rays=5, k=.04, gloss=.3, thin=.10, high=.10, split=False); k.fr += .18 * (noise(W, H - BODY, 260, 90, 3, 2) - .5); k.iris = rgb(.10, .11, .09); k.pupil = .6; k.slit = (.6, 1.1)
    top = [(0, -.008), (.05, .025 * w), (.18, .066 * w), (.36, .088 * w), (.6, .055 * w), (.85, .022 * w), (1, .017)]; bot = [(0, -.016), (.05, -.028 * w), (.18, -.062 * w), (.36, -.078 * w), (.6, -.05 * w), (.85, -.02 * w), (1, -.017)]; wid = [(0, .012), (.05, .042 * w), (.18, .068 * w), (.36, .075 * w), (.6, .045 * w), (.85, .019), (1, .011)]
    k.socket(.082, 1.30 / math.pi, .0078, .25, .13); m = Mesh(); at = body(m, L, top, bot, wid, 1.0, 90, 36); X_ = lambda s: at(s, 0) - [0, .010 * L, 0]; Y_ = lambda s: at(s, math.pi) + [0, .010 * L, 0]
    for z in (1, -1):
        c = at(.082, 1.30); c[2] = abs(c[2]) * z * .97; ball(m, c, .0076 * L, eye_uv, 3, 14, (.1, 0, z), .5); c = at(.27, 2.05); c[2] = abs(c[2]) * z * .82; w1 = .10 * L; sheet(m, [c + [w1 * .55, 0, 0], c - [w1 * .45, 0, 0]], [c + [-pec * L * .55, -pec * L * .32, z * pec * L * .92], c + [-pec * L * .75, -pec * L * .33, z * pec * L * .95], c + [-pec * L * .52, -pec * L * .10, z * pec * L * .30]], 26, 12, 0, 1, thick=.013 * L); c = at(.62, 2.5); c[2] = abs(c[2]) * z * .85; sheet(m, [c + [.022 * L, 0, 0], c - [.032 * L, 0, 0]], [c + [-.035 * L, -.03 * L, z * .045 * L], c + [-.055 * L, -.02 * L, z * .03 * L]], 12, 6, 0, 1, thick=.006 * L)
    for a, b, h, sw, f in ((.36, .475, .105, .75, X_), (.76, .80, .026, 1.0, X_), (.755, .80, .030, 1.0, Y_)):
        g = 1 if f is X_ else -1; p, q = f(a), f(b); sheet(m, [p, q], [p + [-h * sw * L, g * h * .97 * L, 0], p + [-h * (sw + .12) * L, g * h * L, 0], q + [-h * .10 * L, g * h * .30 * L, 0], q + [-h * .30 * L, g * h * .05 * L, 0]], 22, 9, thick=.010 * L)
    e = at(1, 0); f = at(1, math.pi); x0 = e[0]; sheet(m, [[x0 + .06 * L, .016 * L, 0], [x0 - .005 * L, 0, 0], [x0 + .045 * L, -.015 * L, 0]], [[x0 - .185 * L, .185 * L, 0], [x0 - .205 * L, .175 * L, 0], [x0 - .175 * L, .150 * L, 0], [x0 - .055 * L, .018 * L, 0], [x0 - .045 * L, -.012 * L, 0], [x0 - .075 * L, -.085 * L, 0], [x0 - .055 * L, -.085 * L, 0]], 40, 11, flex=(.3, 1), thick=.010 * L); return m, k, (1, .22, .05)


@kind
def reefshark(): return shark(1.6, (.12, .115, .10), (.20, .19, .165), (.68, .67, .63), (.05, .05, .05))
@kind
def blueshark(): return shark(2.6, (.012, .035, .13), (.05, .12, .30), (.74, .76, .77), None, .80, .235)


@kind
def sardine():
    k = Skin((.015, .055, .085), (.50, .57, .62), (.78, .81, .82), (.24, .40), gloss=.98, deep=.0010); k.put(ease(.05, .015, np.abs(V - .33)), (.10, .35, .30), .35)
    for i in range(8): k.put(ease(.015, .006, np.hypot(S - .28 - i * .072, (V - .37 - .01 * (i % 2)) * .28)), (.02, .03, .04), .7)
    k.scales(58, 18, .24, .23, .32, .45).gill(.22, .5, bend=.04).mouth(.05, .5, .6, .8).veins(20, 9, (.30, .36, .40), .3, mask=ease(.21, .19, S)); k.fins((.42, .46, .44), rays=18, thin=.9); k.iris = rgb(.62, .62, .55); k.pupil = .42
    return fish(.20, [(0, .01), (.08, .05), (.3, .09), (.55, .085), (.85, .04), (1, .03)], [(0, -.012), (.08, -.055), (.3, -.10), (.55, -.095), (.85, -.04), (1, -.03)], [(0, .008), (.1, .035), (.35, .052), (.65, .042), (.9, .016), (1, .008)], k, (.10, .42, .019), [(.44, .56, [.075, .05, .015], .7)], [(.78, .92, [.022, .015, .01], .5)], (.17, .13, .62, 1), (.25, .78, .11, .05, .2), (.52, .06, .03), 1.0, 44, 22, (1, .25, .08))


@kind
def cod():
    n = noise(W, BODY, 46, 22, 31, 5); k = Skin((.15, .115, .05), (.31, .27, .15), (.72, .70, .63), (.30, .66), gloss=.45, deep=.0035); k.put(ease(.52, .60, n) * ease(.80, .60, V), (.085, .055, .022), .7).specks(110, 50, (.07, .045, .018), .34, .7, ease(.75, .5, V)).specks(60, 28, (.46, .40, .25), .3, .4, ease(.7, .5, V), seed=5); k.scales(170, 80, .10, .25, .14, .1).grain(150, 70, .10, .10); y = .30 + .16 * ease(.38, .62, S); q = ease(.014, .006, np.abs(V - y)) * ease(.22, .26, S); k.put(q, (.76, .74, .64), .8).press(q, .15)
    k.mouth(.085, .62, .5, .8, .010, .6).gill(.27, .5, bend=.04); k.fins((.22, .18, .09), (.15, .12, .06), rays=40, thin=.55, spots=((.09, .06, .025), 60, 18)); k.iris = rgb(.42, .36, .20); k.pupil = .52
    m, k, l = fish(.85, [(0, .0), (.06, .045), (.2, .098), (.4, .105), (.7, .055), (.94, .024), (1, .024)], [(0, -.02), (.06, -.055), (.2, -.105), (.4, -.115), (.7, -.055), (.94, -.024), (1, -.024)], [(0, .015), (.08, .05), (.25, .078), (.45, .068), (.75, .032), (1, .011)], k, (.125, .30, .018), [(.31, .45, [.07, .095, .05, .01], .35), (.47, .67, [.055, .065, .035, .01], .35), (.69, .87, [.05, .05, .025, .01], .35)], [(.52, .69, [.045, .055, .03, .01], .35), (.71, .87, [.045, .045, .02, .01], .35)], (.095, .092, .06, 1), (.29, .55, .12, .085, .15), (.24, .07, .025)); tube(m, np.array([[.462, -.036, 0], [.455, -.06, .002], [.445, -.085, .004], [.43, -.10, .006]]) * .85, [.0032, .0026, .0018, .0006], 7, lambda a, b: np.stack([.1 + 0 * a, .3 + .02 * b], -1), 0, [0, .3]); return m, k, l


@kind
def wreckfish():  # Polyprion americanus: a heavy grouper-like fish of caves, wrecks and the towers of Lost City, a ridge of bone over the gill
    n = noise(W, BODY, 24, 13, 47, 5); k = Skin((.060, .056, .060), (.130, .122, .120), (.27, .26, .25), (.34, .74), gloss=.50, deep=.0045); k.put(ease(.50, .64, n) * ease(.95, .6, V), (.045, .040, .043), .55).specks(60, 28, (.20, .19, .18), .22, .4, ease(.9, .6, V), seed=6)
    k.scales(120, 60, .16, .22, .20, .15).grain(150, 70, .14, .12).scars(12, (.34, .32, .30), .03, .0012, .4, .2, .9, .1, .7).line(.30, .05, .20)
    k.press(ease(.014, .004, np.abs(V - .40 - .10 * (S - .22))) * ease(.16, .18, S) * ease(.32, .29, S), .7); k.mouth(.120, .60, .62, .9, .014, .5).gill(.305, .62, bend=.05); k.fins((.085, .078, .080), (.050, .045, .048), edge=(.30, .29, .28), rays=30, thin=.35); k.iris = rgb(.34, .30, .20); k.pupil = .56
    return fish(1.0, [(0, -.01), (.05, .045), (.14, .098), (.24, .158), (.42, .185), (.66, .125), (.92, .052), (1, .050)], [(0, -.055), (.05, -.085), (.16, -.135), (.40, -.172), (.62, -.135), (.92, -.050), (1, -.048)], [(0, .020), (.06, .058), (.2, .088), (.42, .086), (.7, .046), (1, .014)], k, (.125, .34, .023),
                [(.27, .84, [.030, .062, .070, .058, .046, .085, .080, .020], .45, 12, .62)], [(.62, .84, [.045, .082, .070, .018], .5)], (.125, .125, .10, 1), (.33, .58, .15, .10, .2), (.34, .13, .045))


@kind
def hatchetfish():
    k = Skin((.025, .03, .04), (.56, .61, .66), (.66, .70, .74), (.14, .26), gloss=1.0, deep=.0006); k.put(ease(.05, .02, np.abs(V - .24)) * ease(.2, .3, S), (.05, .08, .12), .5).veins(16, 10, (.20, .24, .28), .35).grain(110, 60, .10, .08)
    for i in range(12): x = .20 + .28 * i / 11; q = ease(.016, .012, np.abs(S - x)) * ease(.66, .72, V) * ease(.93, .90, V); k.put(q, (.05, .06, .08), .55).press(q, -.35)
    for i in range(22): k.press(ease(.003, .001, np.abs(S - .40 - i * .024 - .06 * np.abs(V - .45))) * ease(.25, .3, V) * ease(.75, .7, V), -.22)
    k.gill(.33, .5, v0=.25, v1=.7, bend=.03).mouth(.07, .42, 1.6, .85, .014, .5); k.fins((.42, .44, .45), rays=14, thin=.95); k.iris = rgb(.50, .56, .52); k.pupil = .60; k.glow = rgb(.16, .42, .80)
    m, k, l = fish(.07, [(0, .05), (.06, .13), (.25, .21), (.45, .19), (.66, .10), (.85, .055), (1, .045)], [(0, .00), (.06, -.10), (.25, -.29), (.42, -.30), (.62, -.12), (.85, -.03), (1, -.03)], [(0, .012), (.1, .05), (.3, .062), (.5, .05), (.7, .028), (1, .012)], k, (.15, .20, .050), [(.42, .60, [.14, .09, .02], .5)], [(.66, .92, [.05, .05, .02], .5)], (.20, .17, .55, 1), (.36, .62, .20, .10, -.1), None, .85, 48, 26, (1, .25, .08), nose=False)
    for i in range(12):
        s = .20 + .28 * i / 11; y = curve([(0, .0), (.06, -.10), (.25, -.29), (.42, -.30), (.62, -.12)], np.array([s]))[0]
        for z in (1, -1): ball(m, np.array([.5 - s, y * .955, z * .012]) * .07, .0009, glow_uv, 4, 6, (0, -.8, z * .6), .6)
    return m, k, l


@kind
def lanternfish():
    k = Skin((.025, .028, .035), (.24, .28, .32), (.34, .37, .41), (.25, .5), gloss=.92, deep=.0008).scales(36, 13, .45, .25, .42, .55).grain(120, 60, .06, .08).gill(.255, .6, bend=.05).mouth(.15, .60, .30, .85, .010, .4); k.fins((.30, .29, .27), rays=16, thin=.95); k.iris = rgb(.30, .34, .32); k.pupil = .58; k.glow = rgb(.16, .42, .80)
    for i in range(14): s = .24 + .68 * i / 13; v = .86 if i % 3 else .60; d = np.hypot(S - s, (V - v) * .32); k.put(ease(.017, .012, d), (.01, .012, .018), .8).press(ease(.018, .010, d), .2)
    m, k, l = fish(.085, [(0, .02), (.07, .085), (.2, .115), (.5, .095), (.85, .045), (1, .04)], [(0, -.03), (.07, -.09), (.2, -.115), (.5, -.095), (.85, -.045), (1, -.04)], [(0, .02), (.1, .055), (.3, .06), (.6, .04), (1, .01)], k, (.11, .36, .036), [(.44, .62, [.10, .07, .02], .5)], [(.60, .80, [.08, .05, .015], .5)], (.18, .15, .6, 1), (.28, .66, .17, .07, .2), (.42, .08, .03), 1.0, 44, 24, (1, .25, .08)); at = body(Mesh(), .085, [(0, .02), (.07, .085), (.2, .115), (.5, .095), (.85, .045), (1, .04)], [(0, -.03), (.07, -.09), (.2, -.115), (.5, -.095), (.85, -.045), (1, -.04)], [(0, .02), (.1, .055), (.3, .06), (.6, .04), (1, .01)], 1.0, 8, 8)
    for i in range(14):
        s = .24 + .68 * i / 13
        for z in (1, -1): c = at(s, (.86 if i % 3 else .60) * math.pi); c[2] *= z; ball(m, c * [1, .985, .97], .00075, glow_uv, 4, 6, (0, -.7 if i % 3 else 0, z), .6)
    return m, k, l


@kind
def anglerfish():  # Melanocetus johnsonii, the female
    k = Skin((.020, .015, .013), (.032, .024, .020), (.026, .019, .017), gloss=.5, rough=.5, deep=.0030).blotch(14, 9, (.055, .040, .033), .5, .7, .6).grain(26, 18, .45, .25).grain(90, 60, .28, .25).warts(50, 32, .35, .3, .4, share=.4).specks(70, 40, (.12, .10, .085), .16, .7, share=.3).scars(26, (.10, .08, .07), .05, .002, .5, .1, .95, 0, 1); k.line(.42, .05, .3, 30)
    k.fins((.060, .046, .040), (.11, .09, .078), rays=13, k=.6, thin=.7, high=.7); k.iris = rgb(.10, .11, .11); k.pupil = .5; k.glow = rgb(.35, .85, 1.); L = .15; m = Mesh(); skin_ = lambda a, b: along(.3 + .3 * a, .1 + .2 * b)
    s = np.linspace(0, 1, 30); top = [(0, .30), (.06, .36), (.2, .40), (.45, .37), (.75, .19), (1, .09)]; bot = [(0, .08), (.05, .02), (.2, -.24), (.45, -.31), (.75, -.16), (1, -.07)]; wid = [(0, .17), (.08, .25), (.3, .31), (.55, .26), (.8, .11), (1, .03)]; parts = [trunk(L, top, bot, wid, k=.05, n=30, blunt=.10)]
    rim = lambda q: np.stack([.435 + .155 * (1 - q**2), .035 + .055 * (1 - np.abs(q)**2.5), .245 * q], -1); e = np.linspace(-1, 1, 9); parts.append(Sweep(rim(e) * L, .030 * L, up=(0, 1, 0), uv=skin_, k=.05 * L, n=22))
    for i in np.linspace(-.9, .9, 7): c = rim(np.array([i]))[0]; parts.append(Sweep(np.array([c - [.015, .02, 0], c * [.80, 1, .85] - [0, .16, 0], [.20, -.21, .12 * i]]) * L, np.array([.030, .045, .06]) * L, uv=skin_, k=.06 * L, n=7))                      # the lower jaw and its throat
    parts.append(Sweep(np.array([[.68, .215, 0], [.46, .150, 0], [.22, .055, 0]]) * L, np.array([.225, .205, .15]) * L, np.array([.135, .115, .06]) * L, uv=along, k=.025 * L, n=8, cut=True))
    p = np.linspace(0, 1, 14); rod = np.stack([.30 + .30 * p, .37 + .21 * np.sin(p * 2.4), 0 * p], -1) * L; parts.append(Sweep(rod[:13], np.linspace(.020, .009, 13) * L, uv=skin_, flex=(0, .45), k=.035 * L, n=13)); fuse(m, "anglerfish", parts, .0095 * L, 9000, FINE)
    def teeth(count, root, up):  # a few long fangs among many small needles, none like its neighbour, tips bent into the mouth
        for q in np.sort(r2.uniform(-.95, .95, count)):
            c = root(q) + np.array([r2.uniform(-.012, .006), 0, 0]) * L; big = r2.random() < .28; h = (r2.uniform(.10, .17) if big else r2.uniform(.02, .07)) * L * (1 - .35 * abs(q)); lean, out, r = r2.uniform(-.25, .30), r2.uniform(-.28, .28) - .12 * q, (.0075 if big else .0045) * L; s_ = np.linspace(0, 1, 6)
            tube(m, np.stack([c[0] + h * (lean * s_ - .45 * s_**2.2), c[1] + up * h * s_, c[2] + h * out * s_], -1), r * (1 - s_)**.7 + .0003 * L, 6, tooth_uv, 0, [0, 0], False)
    r2 = np.random.default_rng(11); teeth(30, lambda q: rim(np.array([q]))[0] * L + [.006 * L, .014 * L, 0], 1); teeth(26, lambda q: np.array([.465 + .045 * (1 - q * q), .285 - .050 * abs(q), .200 * q]) * L, -1)
    at = body(Mesh(), L, top, bot, wid, 1.0, 8, 8)
    for z in (1, -1): c = at(.15, 1.0); c[2] = abs(c[2]) * z * .99; ball(m, c, .024 * L, eye_uv, 3, 12, (.3, .3, z), .6); c = at(.55, 1.55); c[2] = abs(c[2]) * z * .95; fan(m, c, z, .20 * L, .15 * L, (28, -36), .55, .6, 14, 7)
    glow = lambda a, b: glow_uv(a, b); ball(m, rod[-1], .036 * L, glow, 4, 14, (1, .3, 0), 1.0, .5); ball(m, rod[-1], .036 * L, glow, 4, 14, (-1, -.3, 0), 1.0, .5); tube(m, np.array([rod[-1], rod[-1] + [.03 * L, .03 * L, 0], rod[-1] + [.045 * L, .075 * L, .01 * L]]), np.array([.012, .006, .001]) * L, 5, glow, 4, [.5, .6], False)
    e = np.linspace(-1, 1, 25); sheet(m, np.stack([np.full(25, -.46), .01 + e * .075, 0 * e], -1) * L, np.stack([-.47 - .30 * (1 - .15 * e * e), .01 + e * .22, .01 * np.sin(e * 8)], -1) * L, 25, 8, flex=(.3, 1)); sheet(m, [at(.62, 0) - [0, .006, 0], at(.92, 0) - [0, .002, 0]], [at(.62, 0) + [-.07 * L, .11 * L, 0], at(.92, 0) + [-.09 * L, .06 * L, 0]], 18, 6); sheet(m, [at(.78, math.pi) + [0, .004, 0], at(.92, math.pi) + [0, .002, 0]], [at(.78, math.pi) + [-.08 * L, -.08 * L, 0], at(.92, math.pi) + [-.09 * L, -.05 * L, 0]], 12, 5); return m, k, (1, .25, .06)


@kind
def oarfish():
    k = Skin((.42, .46, .52), (.62, .67, .72), (.62, .66, .70), gloss=1.0, deep=.006); n = noise(W, BODY, 130, 9, 12, 4); k.put(ease(.56, .66, n), (.04, .06, .09), .75).specks(300, 16, (.05, .06, .09), .33, .8, share=.5); k.warts(420, 18, .30, .5, .10); q = .5 + .5 * np.cos(V * 6.283 * 9); k.press(q**3, .22).grain(300, 12, .1, .08); k.gill(.045, .5, bend=.006, v0=.3, v1=.8).mouth(.012, .55, 3, .8, .03, .4); k.fins((.70, .06, .035), (.80, .14, .08), rays=130, k=.45, thin=.8, split=False); k.iris = rgb(.55, .56, .52)
    m, k, l = fish(5.0, [(0, .004), (.012, .022), (.05, .032), (.2, .034), (.6, .026), (1, .004)], [(0, -.006), (.012, -.018), (.05, -.030), (.2, -.034), (.6, -.026), (1, -.004)], [(0, .003), (.03, .010), (.2, .011), (.6, .008), (1, .002)], k, (.018, .36, .0052), [(.022, .985, [.016, .020, .021, .020, .015, .004], .3, 60, 1)], (), None, (.05, .55, .02, .016, .2), None, 1.0, 130, 18, (1, .3, .08), nose=False); red = lambda a, b: fin_uv(.3 + .02 * a, .2 + .7 * b)
    for i in range(11): x = .478 - i * .0035; t = np.linspace(0, 1, 12); q = np.stack([x - .10 * t**1.6 - i * .004 * t, .018 + (.10 - .004 * i) * np.sin(t * 1.9), .004 * np.sin(t * 5 + i)], -1) * 5; tube(m, q, np.linspace(.0010, .0004, 12) * 5, 5, red); sheet(m, q[-4:], q[-4:] + np.array([[0, 0, 0], [-.010, .004, 0], [-.012, .006, 0], [-.003, .002, 0]]) * 5, 6, 3, flex=(1, 1))
    for z in (1, -1): t = np.linspace(0, 1, 18); q = np.stack([.455 - .20 * t, -.03 - .07 * t**.7, z * (.008 + .02 * t)], -1) * 5; tube(m, q, np.linspace(.0009, .0005, 18) * 5, 5, red); ball(m, q[-1], .0035 * 5, lambda a, b: fin_uv(.3 + .02 * a, .7 + .1 * b), 2, 8, (-1, -.3, 0), 1.6, 1.0)
    return m, k, l


@kind
def rattail():  # Coryphaenoides armatus
    k = Skin((.070, .060, .055), (.15, .13, .12), (.10, .09, .088), (.3, .7), gloss=.42, deep=.0028).blotch(20, 9, (.07, .06, .06), .5, .65, .5).scales(120, 30, .34, .19, .42, .25).grain(120, 60, .14, .12).scars(18, (.30, .27, .25), .03, .0012, .5, .1, .9, .2, .8).mouth(.078, .74, .2, .85, .012, .5).gill(.195, .6, bend=.035); k.press(ease(.02, .005, np.abs(V - .47 + .5 * S)) * ease(.15, .10, S), .4).specks(90, 40, (.02, .02, .02), .22, .8, ease(.17, .12, S), .7); k.fins((.07, .058, .055), (.04, .034, .034), rays=80, thin=.5); k.iris = rgb(.22, .27, .36); k.pupil = .56
    return fish(.70, [(0, .005), (.04, .04), (.14, .085), (.28, .088), (.5, .045), (.8, .014), (1, .002)], [(0, -.02), (.04, -.045), (.14, -.082), (.28, -.085), (.5, -.045), (.8, -.014), (1, -.002)], [(0, .015), (.05, .05), (.16, .062), (.3, .05), (.6, .016), (1, .002)], k, (.075, .32, .021), [(.21, .30, [.10, .05, .015], .4), (.36, .98, [.006, .012, .012, .004], .3)], [(.27, .98, [.025, .035, .028, .008], .3)], None, (.21, .50, .13, .05, .2), (.23, .09, .015), 1.0, 76, 28)


@kind
def tripodfish():
    k = Skin((.045, .040, .042), (.11, .098, .095), (.07, .065, .06), gloss=.4, deep=.0013).scales(64, 16, .42, .20, .42, .3).grain(110, 50, .10, .12).gill(.20, .55, bend=.03).mouth(.10, .55, .3, .85, .010, .4); k.put(ease(.03, .015, np.abs(S - .66)) + ease(.03, .015, np.abs(S - .93)), (.30, .28, .26), .4); k.fins((.36, .33, .31), (.44, .41, .38), rays=10, k=.3, thin=.9); k.iris = rgb(.05, .05, .05)
    m, k, l = fish(.33, [(0, .005), (.05, .035), (.2, .055), (.6, .042), (1, .022)], [(0, -.012), (.05, -.035), (.2, -.055), (.6, -.042), (1, -.022)], [(0, .015), (.08, .04), (.25, .048), (.6, .032), (1, .012)], k, (.05, .3, .006), [(.40, .50, [.13, .08, .02], .3)], [(.60, .70, [.08, .05, .02], .3)], (.17, .12, .5, 1), None, None, 1.0, 50, 24, (1, .3, .1)); L = .33; t = np.linspace(0, 1, 20); ray = lambda a, b: fin_uv(.05 + .04 * a, .05 + .9 * b)
    for z in (1, -1):
        q = np.stack([.14 - .22 * t, -.045 - .955 * t, z * (.026 + .30 * t)], -1) * L; tube(m, q, np.linspace(.0085, .0024, 20) * L, 7, ray, 0, [0, 0]); fan(m, np.array([.14, -.045, z * .026]) * L, z, .17 * L, .06 * L, (-35, -80), .3, .5, 10, 5)
        for i in range(9): a = -.5 + i * .15; tube(m, np.stack([.20 + .28 * t * math.cos(a), .02 + (.62 * t * math.cos(a * .6)) * .9 + .1 * t, z * (.042 + .30 * t * (.6 + .4 * math.sin(a + 1)))], -1) * L, np.linspace(.0034, .0008, 20) * L, 5, ray, flex=[0, .5])
    tube(m, np.stack([-.49 - .06 * t, -.02 - .98 * t, 0 * t], -1) * L, np.linspace(.009, .0024, 20) * L, 7, ray, 0, [0, 0]); return m, k, l


@kind
def snailfish():  # Pseudoliparis swirei
    k = Skin((.62, .47, .45), (.74, .58, .55), (.70, .52, .50), gloss=.75, rough=.05, deep=.0016, thin=.55); k.put(ease(.30, .06, np.hypot((S - .28) * 1.6, V - .70)), (.42, .13, .12), .7).put(ease(.12, .02, np.hypot((S - .20) * 1.4, (V - .62) * .8)), (.36, .05, .05), .6).veins(14, 8, (.55, .16, .16), .35, .05).blotch(30, 14, (.86, .74, .72), .5, .62, .4)
    for i in range(44): k.put(ease(.0035, .001, np.abs(S - .34 - i * .0145 - .05 * np.abs(V - .42))) * ease(.12, .2, V) * ease(.72, .62, V), (.52, .36, .35), .35).press(ease(.004, .001, np.abs(S - .34 - i * .0145 - .05 * np.abs(V - .42))), -.10)
    k.grain(24, 14, .25, .05).mouth(.045, .62, .3, .6, .012, .4).gill(.20, .35, v0=.4, v1=.62, bend=.02); k.fins((.76, .62, .60), rays=70, k=.16, thin=.95); k.iris = rgb(.02, .02, .02); k.specks(40, 24, (.45, .30, .30), .16, .6, ease(.17, .12, S), .5)
    return fish(.21, [(0, .03), (.05, .085), (.18, .115), (.35, .095), (.7, .045), (1, .008)], [(0, -.04), (.05, -.085), (.18, -.125), (.35, -.11), (.7, -.045), (1, -.008)], [(0, .06), (.08, .105), (.2, .115), (.4, .075), (.75, .022), (1, .003)], k, (.075, .33, .009), [(.27, .99, [.02, .045, .04, .012], .3)], [(.40, .99, [.02, .045, .035, .012], .3)], None, (.21, .66, .17, .20, .1), None, 1.0, 60, 32, (1, .25, .08))


def fan(m, c, z, long, open_, turn=(-8, -62), out=.38, root=.30, n=18, k=8, cup=.10, kind=1):
    """A paired fin: rays spread from a short root on the body, lie back along it and stand off by `out`."""
    q = np.linspace(0, 1, n); a = np.radians(turn[0] + (turn[1] - turn[0]) * q); l = long * (.62 + .38 * np.sin(np.pi * np.clip(q * .86 + .10, 0, 1))**.8); w = np.linspace(0, 1, k); t = math.radians((turn[0] + turn[1]) / 2); side = np.array([math.sin(t), -math.cos(t), 0]); base = c + side * ((q - .5) * root * open_)[:, None]; d = np.stack([-np.cos(a), np.sin(a), np.full(n, out * z)], -1); d /= np.linalg.norm(d, axis=1)[:, None]
    p = base[:, None] + d[:, None] * (l[:, None] * w[None])[..., None]; p[..., 2] += z * cup * long * np.sin(w * math.pi * .5)[None] * (np.sin(q * math.pi)[:, None] - .3) - z * .10 * long * (w**2)[None]; m.grid(p, fin_uv(*np.broadcast_arrays(q[:, None], w[None])), np.broadcast_to(w[None], (n, k)), kind)


def along(a, b): return np.stack([.004 + .992 * b, (2 * Q + (BODY - 5 * Q) * a) / H], -1)      # a sweep that is the body: b from nose to tail, a from back to belly


def upright(a, b): return np.stack([.004 + .992 * a, (2 * Q + (BODY - 5 * Q) * b) / H], -1)    # a body that stands: b from the top down, a around it


def eye_on(m, c, socket, r, look):  # an eye that stands out of its socket, the lids around it
    look = np.asarray(look, float) / np.linalg.norm(look); ball(m, c + look * (socket * 1.02 - r * .30), r, eye_uv, 3, 18, look, .62)


def leg(m, joints, r, L, side, flex=.6, na=7, uv=None):  # a jointed leg: every piece thickest past its joint
    j = np.asarray(joints, float) * [1, 1, side] * L; n = len(j) - 1; p, w, f = [], [], []
    for i in range(n):
        for t, q in ((.0, .72), (.12, 1.0), (.55, .86), (.93, .66)): p.append(j[i] + (j[i + 1] - j[i]) * t); w.append(q * r * L * (1 - .72 * i / n)); f.append(flex * ((i + t) / n)**1.2)
    p.append(j[-1]); w.append(.02 * r * L); f.append(flex); tube(m, np.array(p), np.array(w), na, uv, 2, f, False)


def shell(m, k, L, line, seg, step=.05, top=None, ns=None, na=30, square=.9, flat=.55):
    """The back of a jointed animal: closed at both ends, every plate lies over the next one. line: s, y, half height, half width;
    seg: borders of the plates along s; flat: how much flatter the under side is."""
    seg = np.asarray(seg, float); s = np.unique(np.concatenate([np.linspace(0, 1, ns or 40), seg - 1e-4, seg + .004, seg + .012, (seg[1:] + seg[:-1]) / 2]).clip(0, 1)); q = np.array(line, float); y, h, w = (curve(q[:, [0, i]], s) for i in (1, 2, 3)); i = np.searchsorted(seg, s, side="right") - 1; a = np.where(i >= 0, seg[i.clip(0, len(seg) - 1)], 0); b = np.where(i + 1 < len(seg), seg[(i + 1).clip(0, len(seg) - 1)], 1); t = (s - a) / (b - a + 1e-9); g = 1 + step * (np.where((i < 0) | (s >= seg[-1]), 0, t - .5)); e = np.sqrt(np.clip(1 - (1 - np.clip(np.minimum(s, 1 - s) / .035, 0, 1))**2, 0, 1)).clip(.03, 1); h, w = h * g * e, w * g * e
    c = np.linspace(0, 2 * math.pi, na, endpoint=False); cc, ss = np.cos(c), np.sin(c); cc = np.sign(cc) * np.abs(cc)**square; ss = np.sign(ss) * np.abs(ss)**square; p = np.stack([np.broadcast_to((.5 - s)[:, None], (len(s), na)), y[:, None] + h[:, None] * np.where(cc > 0, cc, cc * flat)[None], w[:, None] * ss[None]], -1) * L
    v = np.where(c <= math.pi, c / math.pi, 2 - c / math.pi); m.grid(p, np.stack(np.broadcast_arrays((.004 + .992 * s)[:, None], ((2 * Q + (BODY - 5 * Q) * v)[None]) / H), -1), 0.0, 0, True)
    for j in (0, len(s) - 1): m.add(np.vstack([p[j], p[j].mean(0)[None]]), [((o + 1) % na, o, na) if j else (o, (o + 1) % na, na) for o in range(na)][::-1], np.tile([[.004 + .992 * s[j], (2 * Q + BODY * .5) / H]], (na + 1, 1)))
    for b in seg: d = S - b; k.press(ease(-.02, -.002, d) * ease(.002, 0, d), .35).press(ease(.012, .003, d) * ease(-.001, .001, d), -.5); k.c *= (1 - .55 * ease(.010, .002, d) * ease(-.002, .001, d))[..., None]; k.c *= (1 + .12 * ease(-.012, -.003, d) * ease(.001, -.001, d))[..., None]
    return lambda z: tuple(float(curve(q[:, [0, o]], np.array([z]))[0]) for o in (1, 2, 3))


def trunk(L, top, bot, wid, uv=along, n=44, k=.03, blunt=.028):
    """The body between a back line and a belly line as a sweep, nose at +x, for bodies whose limbs grow out of one skin."""
    s = np.linspace(0, 1, n); t, b, w = (sum(curve(c, np.clip(s + d * np.minimum(1, s * 12), 0, 1)) for d in (-.03, -.015, 0, .015, .03)) / 5 for c in (top, bot, wid)); q = np.clip(s / blunt, 0, 1); q = np.maximum(np.sqrt(1 - (1 - q)**2), .25); return Sweep(np.stack([.5 - s, (t + b) / 2, 0 * s], -1) * L, w * q * L, (t - b) / 2 * q * L, uv=uv, k=k * L, n=n, axis=(-1, 0, 0))


# ----- whales, rays, turtles -----
def whale(L, top, bot, wid, k, eye, pec, dorsal, fluke, extra=(), cell=.0062, triangles=13000):
    """pec: s, v, length, width, downwards, ragged; dorsal: s0, s1, height, sweep; fluke: length, half spread. Flippers and flukes grow out of the body."""
    m = Mesh(); body_ = trunk(L, top, bot, wid, k=.02); at = body(Mesh(), L, top, bot, wid, 1.0, 60, 12); s, v, l, w, dn, ragged = pec; parts = [body_, *extra]; least = 1.15 * cell * L
    for z in (1, -1):
        c = at(eye[0], eye[1] * math.pi); c[2] = abs(c[2]) * z * .99; ball(m, c, eye[2] * L, eye_uv, 3, 14, (.1, -.05, z), .55); c = at(s, v * math.pi); c[2] = abs(c[2]) * z * .85; out = np.array([-.52, -dn, z * .82]); out /= np.linalg.norm(out); t = np.linspace(0, 1, 9); q = c + out * (t * l * L)[:, None] + np.array([-1, 0, 0]) * (.10 * l * L * t**2)[:, None]; chord = w * L * .5 * np.interp(t, [0, .12, .35, .7, .92, 1], [1.0, 1.0, .98, .74, .42, .16]) * (1 + ragged * .10 * np.sin(np.arange(9) * 2.4)); parts.append(Sweep(q, chord, np.maximum(chord * .24, least), up=np.cross(out, [1, 0, 0]) * z, uv=lambda a, b: fin_uv(.05 + .85 * a, b), flex=(0, 1), kind=1, k=.012 * L, n=30))
        l2, sp = fluke; t = np.linspace(0, 1, 9); q = np.stack([-.478 - l2 * (.16 * t + .84 * t**1.7), 0 * t, z * sp * t**.92], -1) * L; chord = l2 * L * np.interp(t, [0, .15, .4, .75, .94, 1], [.36, .50, .50, .33, .17, .08]); parts.append(Sweep(q, chord, np.maximum(chord * .13, least * .8), up=(0, 1, 0), uv=lambda a, b: fin_uv(.05 + .85 * a, b), flex=(.3, 1), kind=6, k=.010 * L, n=24))
    if dorsal: a0, a1, h, sw = dorsal; p = at((a0 + a1) / 2, 0); c0 = (a1 - a0) * L / 2; t = np.linspace(0, 1, 7); q = np.stack([p[0] - (a1 - a0) * .15 * L * t - h * sw * L * t**1.5, p[1] - .012 * L + (h + .010) * L * t, 0 * t], -1); chord = c0 * np.interp(t, [0, .4, .8, 1], [1.05, .72, .36, .14]); parts.append(Sweep(q, np.maximum(chord * .16, least), chord, up=(1, 0, 0), uv=lambda a, b: along(.10 + .10 * a, .52 + .12 * b), flex=(0, 0), kind=0, k=.014 * L, n=16))
    fuse(m, "whale%g" % L, parts, cell * L, triangles, FINE, relax=2); return m, k, (1, .25, .06)


@kind
def humpback():
    canvas(3); k = Skin((.020, .022, .027), (.034, .036, .042), (.50, .50, .49), (.52, .84), gloss=.45, rough=.25, deep=.075); g = np.mod(V * 40, 1); m = ease(.55, .62, V) * ease(.60, .48, S) * ease(.015, .05, S); q = ease(.30, .12, np.abs(g - .5)) * m; k.press(ease(.5, .1, np.abs(g - .5)) * m, .45).put(q * 0 + ease(.38, .48, np.abs(g - .5)) * m, (.010, .010, .012), .8); k.blotch(14, 9, (.62, .62, .60), .52, .60, .75, ease(.62, .78, V) * ease(.70, .5, S)).blotch(50, 30, (.075, .075, .08), .5, .7, .4)
    k.scars(110, (.42, .42, .42), .05, .0010, .55, .02, .98, 0, .9, bend=.5).specks(200, 100, (.50, .50, .48), .28, .7, share=.35).grain(60, 40, .12, .10).grain(240, 160, .08, .08); j = V - .50 - .10 * np.sin(S * 9); a = ease(.21, .19, S); k.press(ease(.012, .004, np.abs(j)) * a, -.55).put(ease(.010, .003, np.abs(j)) * a, (.005, .005, .006), .8)
    d, _ = cells(W, BODY, 120, 70, 4); b = ease(.62, .72, noise(W, BODY, 12, 9, 8, 3)) * ease(.24, .10, S) * ease(.30, .5, V); k.put(ease(.30, .16, d) * b, (.62, .60, .54), .9).press((ease(.34, .2, d) - ease(.12, .05, d)) * b, .45); k.put(ease(.010, .004, np.abs(S - .135)) * ease(.05, .02, V), (.004, .004, .005), .9)
    k.limb((.10, .10, .11), (.60, .60, .59), rings=0, high=.25, k=.3, thin=0, gloss=.4); n_ = H - BODY; k.fin = mixc(k.fin, rgb(.045, .047, .052), ease(.45, .62, noise(W, n_, 20, 12, 6, 5) + .25 * (X < .5))); d, _ = cells(W, n_, 60, 26, 14); q = ease(.3, .16, d) * ease(.55, .65, noise(W, n_, 9, 6, 5)); k.fin = mixc(k.fin, rgb(.62, .60, .54), q * .9); k.fr += .4 * q; k.iris = rgb(.05, .04, .03)
    top, bot, wid = [(0, .000), (.06, .020), (.18, .038), (.32, .075), (.5, .082), (.72, .048), (.93, .020), (1, .010)], [(0, -.020), (.06, -.055), (.18, -.092), (.32, -.105), (.5, -.082), (.72, -.044), (.93, -.018), (1, -.010)], [(0, .012), (.06, .045), (.18, .072), (.32, .092), (.5, .086), (.72, .042), (.93, .013), (1, .006)]; at = body(Mesh(), 13.5, top, bot, wid, 1.0, 60, 12); r = np.random.default_rng(5); lumps = []
    for i in range(52): z = 1 if i % 2 else -1; row = i % 3; s = .025 + .165 * ((i // 6) + r.random() * .6) / 9; c = at(s, (.08 + .20 * row + .05 * r.random()) * math.pi); c[2] = abs(c[2]) * z; lumps.append(Sweep(np.array([c, c * [1, 1.0, 1.0] + [.01, 0, 0]]), .105, k=.10, n=2))
    return whale(13.5, top, bot, wid, k, (.215, .56, .0036), (.30, .66, .30, .080, .30, 1), (.60, .70, .022, 1.2), (.085, .15), lumps)


@kind
def spermwhale():
    canvas(3); k = Skin((.050, .047, .046), (.072, .066, .063), (.10, .094, .088), (.4, .8), gloss=.4, rough=.2, deep=.10); n = noise(W, BODY, 26, 9, 3, 4); w = np.abs(np.mod(V * 26 + n * 5 + 1.5 * noise(W, BODY, 90, 16, 7, 2), 1) - .5) * 2; m = ease(.26, .55, S + .12 * (noise(W, BODY, 8, 6, 5) - .5)) * ease(1, .93, S); k.press(ease(.05, .9, w) * m, .45).put(ease(.40, .1, w) * m, (.03, .028, .027), .35).grain(70, 26, .16, .14).grain(260, 120, .08, .08)
    k.scars(150, (.34, .33, .31), .06, .0010, .6, .0, .36, .05, .95, bend=.9).scars(50, (.26, .25, .24), .05, .0009, .5, .36, .95, 0, 1, seed=3); r = np.random.default_rng(4)
    for _ in range(46): x, y, q = r.uniform(.01, .33), r.uniform(.15, .9), r.uniform(.003, .007); d = np.hypot(S - x, (V - y) * .28) / q; k.put(ease(.35, .15, np.abs(d - 1)), (.36, .34, .32), .6 * r.uniform(.4, 1))                                    # rings left by the suckers of squids
    k.blotch(12, 7, (.36, .34, .32), .60, .72, .55, ease(.30, .1, S) * ease(.55, .8, V)); q = np.abs(V - .80 + .02 * np.sin(S * 20)); a = ease(.235, .22, S) * ease(.02, .04, S); k.put(ease(.022, .010, q) * a, (.52, .49, .46), .8).put(ease(.006, .002, q) * a, (.01, .01, .01), .9).press(ease(.007, .002, q) * a, -.6); k.put(ease(.006, .002, np.abs(S - .035 - .3 * V**2)) * ease(.10, .07, V), (.005, .005, .005), .9); k.limb((.060, .055, .052), (.075, .07, .066), rings=0, high=.3, k=.25, thin=0, gloss=.35); k.iris = rgb(.04, .035, .03)
    j = np.array([[.445, -.079, 0], [.36, -.083, 0], [.24, -.082, 0]]) * 15; jaw = Sweep(j, np.array([.006, .0075, .010, .022]) * 15, uv=lambda a, b: along(.72 + .2 * a, .04 + .2 * b), k=.05, n=14)
    return whale(15.0, [(0, .072), (.012, .092), (.1, .098), (.28, .090), (.45, .082), (.66, .060), (.72, .050), (.93, .020), (1, .012)], [(0, -.035), (.012, -.060), (.1, -.071), (.28, -.090), (.45, -.095), (.66, -.055), (.72, -.044), (.93, -.018), (1, -.010)], [(0, .040), (.012, .058), (.1, .066), (.28, .082), (.45, .084), (.66, .048), (.72, .038), (.93, .012), (1, .006)], k, (.27, .62, .0034), (.335, .68, .085, .060, .55, 0), (.645, .72, .018, .9), (.085, .13), [jaw])


@kind
def dolphin():  # Tursiops truncatus
    canvas(2.5); k = Skin((.075, .080, .092), (.20, .215, .235), (.66, .64, .63), (.34, .66), gloss=.8, rough=.04, deep=.006); k.put(ease(.10, .03, np.abs(V - .20 - .5 * np.maximum(S - .35, 0))) * ease(.25, .35, S), (.27, .285, .30), .4).blotch(12, 7, (.10, .105, .115), .5, .7, .35, ease(.6, .4, V)); k.scars(70, (.42, .43, .45), .035, .0009, .5, .08, .97, .02, .75, bend=.35)
    r = np.random.default_rng(6)
    for _ in range(9):
        x, y, b = r.uniform(.2, .9), r.uniform(.1, .6), r.normal(0, .2)                                                       # rakes of teeth
        for i in range(5): u = (S - x) - b * (V - y); k.put(ease(.0012, .0004, np.abs(V - y - i * .014 - b * (S - x))) * ease(.022, .015, np.abs(u)), (.45, .46, .48), .5)
    k.grain(70, 40, .05, .05).grain(300, 200, .05, .04); q = np.abs(V - .56 + .16 * ease(.02, .16, S) - .05 * ease(.10, .13, S)); a = ease(.140, .130, S); k.put(ease(.010, .003, q) * a, (.02, .02, .022), .85).press(ease(.011, .003, q) * a, -.6); d = np.abs(S - .063 + .012 * V) ; k.press(ease(.006, .001, d) * ease(.55, .4, V), -.35).put(ease(.05, .0, np.abs(V - .46)) * ease(.075, .09, S) * ease(.125, .115, S), (.05, .055, .065), .5); q = np.hypot(S - .122, V * .22); k.put(ease(.006, .003, np.abs(q - .009)) * (S > .122), (.01, .01, .012), .9)
    k.limb((.19, .205, .225), (.085, .09, .10), rings=0, high=.12, k=.08, thin=0, gloss=.75); k.iris = rgb(.10, .06, .04); k.pupil = .55; k.slit = (1.2, .8)
    return whale(2.6, [(0, .004), (.045, .014), (.065, .028), (.10, .062), (.2, .092), (.42, .108), (.7, .058), (.93, .022), (1, .012)], [(0, -.012), (.05, -.022), (.10, -.045), (.2, -.082), (.42, -.100), (.7, -.050), (.93, -.018), (1, -.010)], [(0, .010), (.045, .020), (.07, .030), (.10, .052), (.2, .080), (.42, .090), (.7, .040), (.93, .012), (1, .007)], k, (.128, .50, .0060), (.25, .72, .16, .075, .55, 0), (.44, .56, .095, .85), (.075, .125), cell=.0056)


@kind
def manta():
    canvas(3); m = Mesh(); L = 4.6; nx, nz = 46, 61; z = np.linspace(-1, 1, nz); a = np.abs(z); lead = .30 - .36 * a**1.5; trail = -.21 + .10 * a**.7 - .11 * a**2.4 + .02 * np.cos(a * 6); trail = trail + (lead - .02 - trail) * a**7; trail = np.minimum(trail, lead - .004); u = np.linspace(0, 1, nx); x = lead[None] * (1 - u)[:, None] + trail[None] * u[:, None]
    th = (.085 * np.exp(-(a / .16)**2) + .030 * (1 - a**.8)) * np.ones((nx, 1)); th = th * (np.sin(np.clip(u, 0, 1)**.62 * math.pi)**.8)[:, None]; k = Skin((.02, .02, .022), (.02, .02, .022), (.02, .02, .022), gloss=.3)
    for sg in (1, -1):
        p = np.stack([x, sg * th * (1 if sg > 0 else .75) + .02 * a[None]**2 * 0, np.broadcast_to(z * .5, x.shape)], -1) * L; v = np.broadcast_to((z + 1) / 2, x.shape); uv = np.stack([.004 + .992 * v, ((.004 + .488 * u[:, None] * np.ones(nz)) + (.5 if sg < 0 else 0)) * (BODY - 4) / H], -1); m.grid(p, uv, np.broadcast_to(a[None]**1.5, x.shape), 1)
    X = np.abs(S * 2 - 1); up = V < .5; q = np.where(up, V, V - .5) * 2; n = noise(W, BODY, 14, 8, 3); c = np.zeros((BODY, W, 3)) + rgb(.018, .018, .021); sh = up * ease(.10, .02, np.abs(q - .22 - (X - .3)**2 * .5) - .05 * (1 - X)) * ease(.06, .16, X) * ease(.62, .40, X); c = mixc(c, rgb(.62, .63, .64), np.clip(sh * (n + .55), 0, 1) * .85); lo = (~up) * ease(.98, .72, q + X * .15); c = mixc(c, rgb(.70, .70, .69), lo * (.75 + .35 * n))
    for i in range(5): c = mixc(c, rgb(.04, .04, .045), (~up) * ease(.010, .004, np.abs(q - .26 - i * .055)) * ease(.05, .07, X) * ease(.19, .17, X) * .9)
    r = np.random.default_rng(9)
    for i in range(26): c = mixc(c, rgb(.05, .05, .055), (~up) * ease(1.2, .8, np.hypot((S - (.5 + .30 * (r.random() - .5))) / (.006 + .014 * r.random()), (q - .42 - .4 * r.random()) / (.012 + .03 * r.random()))) * .85)
    k.c = c * (1 + .22 * (noise(W, BODY, 120, 70, 12, 4) - .5))[..., None]; k.g[:] = .45; k.deep = .012; k.grain(260, 160, .30, .10).grain(50, 30, .16, .06).scars(26, (.30, .30, .30), .03, .0010, .4, .1, .9, .02, .48)
    for i in range(5): k.press((~up) * ease(.012, .004, np.abs(q - .26 - i * .055)) * ease(.05, .07, X) * ease(.19, .17, X), -.7)
    k.limb((.02, .02, .023), (.03, .03, .034), high=.2, k=.2, thin=0, gloss=.45); k.iris = rgb(.06, .05, .04)
    for s in (1, -1):
        t = np.linspace(0, 1, 10); w = .032 * np.sin(np.clip(t * .9 + .1, 0, 1) * math.pi)**.6; b = np.stack([.235 + .13 * t, -.005 - .035 * t, s * (.085 - .012 * t)], -1); p = np.stack([b + [0, 1, 0] * w[:, None], b + [0, 0, s * .012], b - [0, 1, 0] * w[:, None], b - [0, 0, s * .004]], 1) * L; m.grid(p, fin_uv(*np.broadcast_arrays(t[:, None], np.linspace(0, 1, 4)[None])), .05, 0, True); ball(m, np.array([.205, .012, s * .108]) * L, .0085 * L, eye_uv, 3, 10, (.2, .1, s))
    t = np.linspace(0, 1, 20); tube(m, np.stack([-.20 - .45 * t, .012 + 0 * t, 0 * t], -1) * L, np.linspace(.010, .0015, 20) * L, 6, kind=6, flex=[0, 1]); sheet(m, np.array([[-.16, .02, 0], [-.21, .016, 0]]) * L, np.array([[-.205, .055, 0], [-.225, .045, 0]]) * L, 6, 4, flex=(0, 0)); return m, k, (1, .3, .07)


@kind
def turtle():  # Chelonia mydas
    canvas(2.5); m = Mesh(); L = 1.05; n = 44; t = np.linspace(0, math.pi, n); a = np.linspace(0, 2 * math.pi, 73); XX = np.cos(t); R = np.sin(t)**.72 * (1 + .16 * XX); lip = ease(.90, 1.0, np.abs(np.sin(a))); saw = 1 + .012 * np.abs(np.sin(t * 13))[:, None] * lip[None]; p = np.stack([np.broadcast_to((XX * .42)[:, None], (n, 73)), np.where(np.cos(a) > 0, .165, .085)[None] * np.cos(a)[None] * (np.sin(t)**.6)[:, None], .335 * R[:, None] * np.sin(a)[None] * (1 + .06 * lip) * saw], -1) * L; v = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(p, np.stack(np.broadcast_arrays((.004 + .992 * t / math.pi)[:, None], ((2 * Q + (BODY - 5 * Q) * v[None])) / H), -1))
    k = Skin((.17, .105, .035), (.21, .14, .05), (.72, .64, .40), (.47, .54), gloss=.65, deep=.010); Sx = S + .010 * (noise(W, BODY, 14, 9, 31, 3) - .5); Vx = V + .016 * (noise(W, BODY, 16, 9, 37, 3) - .5); zig = np.abs(np.mod(Sx * 5, 1) - .5) * 2; ridge = .150 + .045 * (1 - zig); edge = .405 + .012 * np.cos(Sx * 60); mid = Vx < ridge; side = (Vx >= ridge) & (Vx < edge); rim = (Vx >= edge) & (V < .5); d1 = np.abs(np.mod(Sx * 5 + .5, 1) - .5) / 5; d2 = np.abs(np.mod(Sx * 5, 1) - .5) / 5; d3 = np.abs(np.mod(Sx * 12.5 + .5, 1) - .5) / 12.5; db = np.minimum(np.abs(Vx - ridge), np.abs(Vx - edge)) * .55
    seam = np.where(mid, np.minimum(d1, np.abs(Vx - ridge) * .55), np.where(side, np.minimum(d2, db), np.where(rim, np.minimum(d3, np.minimum(np.abs(Vx - edge), np.abs(V - .5)) * .55), 1))); cx = np.where(mid, np.mod(Sx * 5, 1) - .5, np.where(side, np.mod(Sx * 5 + .5, 1) - .5, np.mod(Sx * 12.5, 1) - .5)); cy = np.where(mid, V * 5 - .55, np.where(side, (V - .40) * 5, (V - .5) * 6)); idn = np.where(mid, np.floor(Sx * 5), np.where(side, 10 + np.floor(Sx * 5 + .5), 30 + np.floor(Sx * 12.5))); up = V < .5; own = lambda f: np.mod(np.sin(idn * f + 1.7) * 437.5, 1) - .5; cx, cy = cx - .20 - .22 * own(3.1), cy + .25 * own(5.3); ang = np.arctan2(cy, cx); far = np.hypot(cx, cy)
    pol = noise(W, BODY, 34, 5, 19, 3); streak = pol[np.mod((far * .30 + .5 + own(7.7)) * BODY, BODY).astype(int), np.mod((ang / 2 / math.pi + .5 + own(2.3)) * W, W).astype(int)]; patch = noise(W, BODY, 26, 16, 23, 4)
    k.put(ease(.50, .66, streak + .35 * (patch - .5)) * ease(.0, .35, far) * up, (.050, .030, .012), .75).put(ease(.56, .72, 1 - streak + .45 * (patch - .5)) * ease(.05, .4, far) * up, (.33, .22, .075), .5); k.press(ease(0, .022, seam) * up, .45).put(ease(.0045, .0012, seam) * up, (.50, .42, .24), .8).press(ease(.004, .001, seam) * up, -.45); k.press(np.cos(seam * 900) * ease(.05, .01, seam) * ease(.003, .006, seam) * up, .05); k.grain(110, 80, .10, .08).blotch(20, 14, (.10, .13, .05), .58, .70, .4, up).scars(24, (.40, .34, .22), .03, .0011, .5, .05, .95, 0, .5)
    low = V > .52; ds = np.minimum(np.abs(np.mod(S * 6 + .5, 1) - .5) / 6, np.minimum(np.abs(V - .76), 1 - V) * .4); k.put(ease(.004, .001, ds) * low, (.42, .34, .18), .7).press(ease(.004, .001, ds) * low, -.3); n_ = H - BODY; d2_, e2 = cells(W, n_, 30, 17, 13, .75); lum = np.random.default_rng(3); k.fin = mixc(np.broadcast_to(rgb(.66, .58, .36), (n_, W, 3)), rgb(.085, .052, .022), ease(.05, .16, e2)) * (1 + .35 * (noise(W, n_, 60, 30, 5, 3)[..., None] - .5)); k.fr = .3 + .5 * ease(.02, .25, e2); k.fg[:] = .5; k.ft[:] = .05; k.iris = rgb(.05, .035, .025); k.pupil = .6
    parts = [Sweep(np.array([[.545, .030, 0], [.505, .045, 0], [.44, .045, 0], [.36, .020, 0], [.22, .0, 0], [0, -.005, 0], [-.28, -.005, 0]]) * L, np.array([.026, .052, .062, .058, .062, .10, .17, .16, .09]) * L, np.array([.030, .056, .064, .054, .055, .055, .055, .05, .03]) * L, uv=lambda a, b: fin_uv(.05 + .9 * a, np.clip(b * 1.7, 0, 1)), flex=(0, 0), kind=0, k=.03 * L, n=26), Sweep(np.array([[.565, .032, 0], [.576, .006, 0]]) * L, np.array([.017, .010]) * L, k=.018 * L, n=3)]
    for z in (1, -1):
        eye_on(m, np.array([.508, .062, z * .026]) * L, .030 * L, .0165 * L, (.30, .20, z)); parts.append(Sweep(np.array([[.505, .066, z * .024], [.50, .066, z * .028]]) * L, .023 * L, k=.014 * L, n=2)); parts.append(Sweep(np.array([[.22, -.005, z * .16], [.27, -.025, z * .32], [.22, -.06, z * .50], [.10, -.09, z * .67], [-.02, -.105, z * .79]]) * L, np.array([.055, .075, .085, .078, .058, .020]) * L, np.array([.030, .022, .016, .012, .010, .008]) * L, up=(0, 1, 0), uv=fin_uv, flex=(0, 0, .3, .65, 1), kind=1, k=.03 * L, n=20)); parts.append(Sweep(np.array([[-.26, -.012, z * .12], [-.35, -.02, z * .22], [-.46, -.035, z * .29], [-.55, -.045, z * .30]]) * L, np.array([.05, .056, .060, .030]) * L, np.array([.026, .018, .012, .009]) * L, up=(0, 1, 0), uv=fin_uv, flex=(0, 0, .3, .5), kind=6, k=.03 * L, n=12))
    parts.append(Sweep(np.array([[-.30, -.02, 0], [-.45, -.03, 0]]) * L, np.array([.035, .008]) * L, uv=fin_uv, k=.02 * L, n=4)); fuse(m, "turtle", parts, .0085 * L, 7000, FINE, relax=2); return m, k, (1, .25, .06)


# ----- jellies and cephalopods: they stand upright, y up -----
def jelly(R, prof, k, na=64, rim=16, arms=(), tent=None, lobes=0, folds=.0):
    m = Mesh(); q = np.array(prof, float); i, j = np.arange(len(q)), np.linspace(0, len(q) - 1, 41); pr = np.stack([curve(np.stack([i, q[:, c]], -1), j) for c in (0, 1)], -1) * R; pr[:, 0] = np.maximum(pr[:, 0], .001 * R); revolve(m, pr, na, None, 5, (0, .1, .35, .7, 1, .6, .2), lambda t, a: 1 + (lobes and .045 * ease(.35, .6, t) * ease(.95, .7, t) * np.cos(a * lobes)) + folds * np.cos(a * rim) * ease(.4, .65, t)); r = np.random.default_rng(2)
    for i in some(tent[0]) if tent else ():
        a = 2 * math.pi * (i + .3 * r.random()) / len(some(tent[0])); l = tent[1] * R * (.7 + .6 * r.random()); s = np.linspace(0, 1, 9 if tent[0] > 60 else 14); y0 = tent[3] * R; q = np.stack([math.cos(a) * R * (tent[4] + .06 * s), y0 - l * s, math.sin(a) * R * (tent[4] + .06 * s)], -1) + np.stack([np.sin(s * 5 + a * 7), 0 * s, np.cos(s * 4 + a * 5)], -1) * .06 * R * s[:, None]; tube(m, q, np.interp(s, [0, .08, 1], [tent[2] * 1.5, tent[2], tent[2] * .3]) * R * thick(), 3 if tent[0] > 60 else 6, kind=2, cap=False)
    for i in range(arms[0] if arms else 0):  # the frilled arms of the mouth
        a = 2 * math.pi * (i + .5) / arms[0]; s = np.linspace(0, 1, 34); w = arms[2] * R * np.sin(np.clip(s * .92 + .08, 0, 1) * math.pi)**.5; c = np.stack([math.cos(a) * R * (.10 + .20 * s), -arms[3] * R - arms[1] * R * s, math.sin(a) * R * (.10 + .20 * s)], -1); e = np.linspace(-1, 1, 11); side = np.array([-math.sin(a), 0, math.cos(a)]); out = np.array([math.cos(a), 0, math.sin(a)]); p = c[:, None] + side * (w[:, None] * e[None])[..., None] + out * (.42 * w[:, None] * np.sin(s[:, None] * 44 + 1.5 * np.sign(e)[None]) * np.abs(e)[None]**2 + .5 * w[:, None] * np.abs(e)[None])[..., None]; m.grid(p, fin_uv(*np.broadcast_arrays(np.abs(e)[None], s[:, None])), np.broadcast_to(s[:, None], (34, 11)), 2)
    return m, k, (1, .3, .08)


def bell(c0, c1, c2, deep=.002): return Skin(c0, c1, c2, (.3, .6), gloss=.75, rough=.06, deep=deep, thin=.9).grain(30, 20, .16, .05).specks(150, 80, np.array(c1) * 1.35, .22, .35, share=.5)


@kind
def moonjelly():
    k = bell((.40, .45, .53), (.43, .48, .57), (.56, .60, .67), .0025); ang = np.abs((S * 4) % 1 - .5) * 2; r = V / .52; ring = np.hypot((ang) * 1.5, (r - .27) * 5.5); up = V < .52; k.put(ease(.34, .06, np.abs(ring - .72)) * up, (.60, .26, .46), .75).put(ease(.10, .02, np.abs(ring - .72 + .08 * np.sin(np.arctan2(r - .27, ang) * 24))) * up, (.80, .50, .66), .6).press(ease(.3, .1, np.abs(ring - .72)) * up, .25)
    f = np.abs(np.mod(S * 32 + .10 * np.sin(V * 40), 1) - .5) * 2; k.put(ease(.12, .02, 1 - f) * ease(.14, .26, V) * up, (.72, .74, .82), .5); f2 = np.abs(np.mod(S * 96 + .3 * np.sin(V * 60), 1) - .5) * 2; k.put(ease(.25, .05, 1 - f2) * ease(.32, .42, V) * up, (.70, .72, .80), .45).put(ease(.02, .008, np.abs(V - .505)), (.74, .70, .80), .7); k.fins((.62, .58, .66), (.74, .68, .74), rays=6, k=.15, thin=.95, gloss=.6)
    return jelly(.15, [(0.001, .40), (.25, .385), (.5, .335), (.75, .235), (.93, .09), (1, -.04), (.96, -.07), (.85, .03), (.62, .15), (.35, .22), (.05, .24)], k, 80, 16, (4, .85, .12, -.16), (150, .20, .005, -.05, .985), 8)


@kind
def crownjelly():  # Periphylla periphylla
    k = bell((.30, .03, .02), (.40, .04, .025), (.44, .06, .04), .003); f = .5 + .5 * np.cos(S * 2 * math.pi * 16); k.put(ease(.30, 0, f) * ease(.30, .42, V), (.68, .22, .15), .55).press(ease(.25, 0, f) * ease(.32, .42, V), -.55).put(ease(.18, .02, V), (.52, .36, .40), .6).put(ease(.025, .008, np.abs(V - .33)), (.14, .012, .010), .7).press(ease(.03, .008, np.abs(V - .33)), -.6).blotch(22, 14, (.20, .012, .010), .5, .7, .5).put(ease(.8, 1, f) * ease(.40, .52, V) * ease(.62, .54, V), (.74, .42, .34), .5); k.limb((.40, .05, .035), (.62, .16, .11), rings=26, high=.25, k=.18, thin=.7, gloss=.6)
    return jelly(.11, [(.001, 1.55), (.18, 1.35), (.42, 1.0), (.66, .62), (.80, .42), (.78, .36), (.95, .18), (1.0, -.10), (.92, -.28), (.80, -.10), (.60, .25), (.30, .7), (.05, .95)], k, 80, 16, (), (12, 2.6, .034, -.05, .92), 16, .05)


@kind
def atolla():
    k = bell((.42, .03, .02), (.36, .02, .018), (.44, .05, .04), .0022); f = .5 + .5 * np.cos(S * 2 * math.pi * 22); k.put(ease(.35, 0, f) * ease(.30, .40, V), (.09, .008, .008), .7).press(ease(.3, 0, f) * ease(.32, .4, V), -.5).put(ease(.05, .02, np.abs(V - .23)), (.08, .006, .006), .75).put(ease(.12, .02, np.abs(V - .10)), (.62, .10, .06), .5); q = .5 + .5 * np.cos(S * 6.283 * 88); k.press(q * ease(.05, .02, np.abs(V - .23)), -.3).blotch(20, 12, (.60, .12, .08), .54, .72, .5); k.limb((.42, .04, .03), (.58, .12, .09), rings=30, high=.2, k=.15, thin=.7, gloss=.6)
    m, k, l = jelly(.07, [(.001, .32), (.35, .31), (.60, .25), (.68, .14), (.66, .11), (.80, .11), (.92, .03), (1.0, -.10), (.92, -.10), (.75, .02), (.4, .10), (.05, .12)], k, 110, 22, (), (22, 1.9, .026, .06, .80), 22, .03); s = np.linspace(0, 1, 26); tube(m, np.stack([.05 + .10 * s, -.42 * s, .05 * np.sin(s * 5)], -1), np.linspace(.0028, .0010, 26), 7); return m, k, l


def arms(m, n, L, r, base, y0, spread, web=0.0, curl=.25, kindof=2, seed=1, hang=1.0, grown=None, tip=.10):
    g = np.random.default_rng(seed); s = np.linspace(0, 1, 16); paths = []
    for i in range(n):
        a = 2 * math.pi * (i + .5) / n; l = L * (.9 + .2 * g.random()); out = base + spread * l * np.sin(s * 1.5) * (1 + .1 * np.sin(s * 6 + i)); q = np.stack([math.cos(a) * out, y0 - hang * l * s * (1 - .15 * s), math.sin(a) * out], -1) + np.stack([np.sin(s * 5 + i * 2), 0 * s, np.cos(s * 4.4 + i * 3)], -1) * curl * .12 * L * (s**2)[:, None]; paths.append(q); rad = np.interp(s, [0, .25, 1], [r, r * .8, r * tip])
        if grown is None: tube(m, q, rad, 8, kind=kindof)
        else: grown.append(Sweep(q, rad, up=(math.cos(a), .25, math.sin(a)), uv=fin_uv, flex=(0, 1), kind=kindof, k=r * .9, n=16))
    if web:
        k = int(16 * web)
        for i in range(n):
            p, q = paths[i][:k], paths[(i + 1) % n][:k]; e = np.linspace(0, 1, 7); e = np.linspace(0, 1, 11); w = p[:, None] * (1 - e)[None, :, None] + q[:, None] * e[None, :, None]; mid = w.copy(); mid[..., [0, 2]] *= (1 - .10 * np.sin(e * math.pi))[None, :, None]; mid[-1, :, 1] += .10 * L * np.sin(e * math.pi); m.grid(mid, fin_uv(*np.broadcast_arrays(.5 - np.abs(e[None] - .5) * .6, s[:k][:, None])), np.broadcast_to(s[:k][:, None], (k, 11)), 2)
    return paths


@kind
def dumbo():  # Grimpoteuthis
    k = Skin((.70, .40, .28), (.76, .47, .34), (.70, .42, .33), gloss=.65, rough=.08, deep=.0022, thin=.5).blotch(16, 10, (.86, .62, .48), .48, .68, .5).blotch(30, 18, (.56, .25, .17), .55, .72, .4, seed=2).grain(26, 18, .30, .06).grain(90, 60, .14, .08).specks(130, 90, (.50, .20, .13), .24, .5, share=.5).veins(14, 9, (.58, .24, .18), .3, .05); k.limb((.74, .45, .33), (.82, .55, .43), rings=0, high=.22, k=.12, thin=.75, gloss=.6).suckers(24, (.90, .72, .62), False, .5, .955); k.iris = rgb(.10, .07, .07); k.pupil = .5; m = Mesh(); R = .11; parts = []
    parts.append(Sweep(np.array([[-.05, 1.12, 0], [-.02, .75, 0], [0, .30, 0], [.02, -.12, 0]]) * R, np.array([.42, .82, .93, .84, .62]) * R, np.array([.40, .86, .95, .86, .62]) * R, up=(1, 0, 0), uv=upright, k=.25 * R, n=16, axis=(0, -1, 0)))
    for z in (1, -1):
        parts.append(Sweep(np.array([[-.12, .62, z * .66], [-.16, .92, z * 1.12], [-.22, 1.10, z * 1.55], [-.30, 1.10, z * 1.86]]) * R, np.array([.34, .40, .42, .33, .12]) * R, np.array([.12, .070, .055, .045, .035]) * R, up=(0, 1, -z * .6), uv=lambda a, b: fin_uv(.05 + .4 * a, b), flex=(0, .3, 1), kind=1, k=.22 * R, n=14)); parts.append(Sweep(np.array([[.40, .06, z * .56], [.52, .06, z * .68]]) * R, .20 * R, k=.18 * R, n=3)); eye_on(m, np.array([.52, .06, z * .68]) * R, .20 * R, .165 * R, (.55, .05, z))
    arms(m, 8, 2.0 * R, .155 * R, .55 * R, -.10 * R, .62, .85, .3, seed=4, hang=.72, grown=parts, tip=.22); fuse(m, "dumbo", parts, .034 * R, 9000, FINE); return m, k, (1, .28, .07)


@kind
def vampire():  # Vampyroteuthis infernalis
    k = Skin((.075, .012, .011), (.13, .022, .018), (.10, .018, .016), gloss=.6, rough=.2, deep=.0012, thin=.2).blotch(18, 12, (.20, .035, .025), .48, .7, .6).blotch(50, 30, (.03, .006, .008), .52, .7, .5, seed=2).grain(30, 20, .28, .12).grain(110, 70, .16, .12).specks(120, 80, (.30, .07, .05), .2, .6, share=.5); k.limb((.12, .02, .017), (.05, .008, .009), rings=0, high=.22, k=.18, thin=.35, gloss=.55)
    c = ease(.05, .02, np.abs(X - .90) + .4 * np.abs(np.mod(Y * 22, 1) - .5) * .12) * ease(.1, .2, Y); k.fin = mixc(k.fin, rgb(.42, .16, .13), c * .7); k.fr += .4 * c; k.iris = rgb(.10, .34, .78); k.pupil = .42; k.glow = rgb(.25, .7, 1.); m = Mesh(); R = .055; parts = [Sweep(np.array([[-.05, 1.72, 0], [0, 1.2, 0], [0, .5, 0], [.02, -.18, 0]]) * R, np.array([.42, .80, .96, .98, .78]) * R, up=(1, 0, 0), uv=upright, k=.25 * R, n=16, axis=(0, -1, 0))]
    for z in (1, -1):
        parts.append(Sweep(np.array([[-.02, 1.22, z * .62], [-.06, 1.42, z * 1.02], [-.14, 1.55, z * 1.42], [-.24, 1.52, z * 1.62]]) * R, np.array([.24, .30, .32, .24, .10]) * R, np.array([.10, .060, .05, .045, .04]) * R, up=(0, 1, -z * .5), uv=lambda a, b: fin_uv(.05 + .4 * a, b), flex=(0, .3, 1), kind=1, k=.2 * R, n=12)); parts.append(Sweep(np.array([[.42, .02, z * .60], [.50, .02, z * .70]]) * R, .29 * R, k=.2 * R, n=3)); eye_on(m, np.array([.50, .02, z * .70]) * R, .29 * R, .25 * R, (.55, 0, z)); ball(m, np.array([-.02, 1.66, z * .44]) * R, .085 * R, glow_uv, 4, 8, (0, .7, z), .6)
    p = arms(m, 8, 2.9 * R, .16 * R, .70 * R, -.25 * R, .50, .88, .3, seed=6, hang=.80, grown=parts, tip=.24)
    for q in p: ball(m, q[-1], .055 * R, glow_uv, 4, 6, (0, -1, .01), 1, 1.0)
    fuse(m, "vampire", parts, .036 * R, 9000, FINE); return m, k, (1, .28, .07)


@kind
def squid():  # Architeuthis dux; nose (fin end) at +x: it swims backwards
    k = Skin((.46, .10, .06), (.56, .16, .095), (.60, .24, .16), (.3, .7), gloss=.7, rough=.2, deep=.018, thin=.25).blotch(30, 14, (.74, .42, .33), .50, .66, .6).blotch(80, 36, (.34, .05, .035), .54, .70, .5, seed=2).specks(240, 100, (.30, .035, .025), .3, .6, share=.6).specks(170, 80, (.80, .52, .42), .22, .5, share=.35, seed=4).grain(60, 26, .22, .06).scars(24, (.82, .62, .54), .03, .0014, .5, 0, 1, 0, 1); k.press(ease(.012, .003, np.abs(S - .62)), -.6); k.limb((.58, .18, .11), (.66, .30, .22), rings=0, high=.25, k=.14, thin=.3, gloss=.65, warts=40).suckers(30, (.86, .70, .60), True, .7, .93); k.iris = rgb(.46, .47, .42); k.pupil = .5; L = 8.5; m = Mesh()
    parts = [Sweep(np.array([[.500, 0, 0], [.44, .0, 0], [.35, 0, 0], [.205, 0, 0]]) * L, np.array([.003, .014, .022, .028, .031, .032, .0305, .029]) * L, uv=lambda a, b: along(a, .62 * b), k=.004 * L, n=20, axis=(-1, 0, 0)), Sweep(np.array([[.215, 0, 0], [.17, 0, 0], [.138, 0, 0]]) * L, np.array([.020, .0225, .0225, .018]) * L, uv=lambda a, b: along(a, .64 + .34 * b), k=.005 * L, n=8, axis=(-1, 0, 0)), Sweep(np.array([[.205, -.024, 0], [.178, -.030, 0], [.158, -.030, 0]]) * L, np.array([.010, .009, .006]) * L, uv=lambda a, b: along(a, .66 + .1 * b), k=.006 * L, n=6)]
    for z in (1, -1):
        ball(m, np.array([.176, .002, z * .0175]) * L, .0135 * L, eye_uv, 3, 18, (0, 0, z), .55); parts.append(Sweep(np.array([[.440, .010, z * .010], [.430, .012, z * .034], [.412, .012, z * .056]]) * L, np.array([.050, .038, .012]) * L, np.array([.0045, .003, .002]) * L, up=(0, 1, 0), uv=lambda a, b: along(.1 + .3 * a, .1 + .15 * b), flex=(0, .4, 1), kind=1, k=.008 * L, n=10))
    r = np.random.default_rng(8); t = np.linspace(0, 1, 26)
    for i in range(10):
        a = 2 * math.pi * (i + .5) / 10; long = i in (3, 6); l = .62 if long else .20 + .03 * r.random(); w = .05 * l; q = np.stack([.145 - l * t, math.cos(a) * (.011 + w * np.sin(t * 2.4)) + .012 * np.sin(t * 7 + i) * t, math.sin(a) * (.011 + w * np.sin(t * 2.4)) + .012 * np.cos(t * 6 + i * 2) * t], -1) * L; parts.append(Sweep(q, (np.interp(t, [0, .84, .90, .97, 1], [.0042, .0026, .0062, .0050, .0018]) if long else np.linspace(.0082, .0019, 26)) * L, up=(0, math.cos(a), math.sin(a)), uv=fin_uv, flex=(0, 1), kind=2, k=.004 * L, n=26))
    fuse(m, "squid", parts, .0016 * L, 15000, FINE, relax=2); return m, k, (1, .28, .07)


# ----- on the bed -----
@kind
def seapig():  # Scotoplanes globosa: six pairs of feet, two pairs of long papillae, ten tentacles around a mouth that looks down
    k = Skin((.74, .52, .47), (.80, .60, .55), (.72, .50, .46), gloss=.75, rough=.06, deep=.0022, thin=.6); L = .11; n = noise(W, BODY, 10, 6, 5)
    gut = np.abs(V - .56 - .17 * np.sin(S * 19 + 2 * n)); k.put(ease(.12, .02, gut) * ease(.12, .24, S) * ease(.95, .84, S), (.40, .20, .10), .62).put(ease(.05, .01, gut) * ease(.14, .24, S) * ease(.93, .84, S), (.26, .11, .05), .5); k.put(ease(.22, .05, S), (.66, .36, .33), .5); k.blotch(26, 14, (.90, .76, .72), .5, .66, .5).blotch(16, 9, (.62, .34, .32), .52, .7, .4, seed=3)
    calm = ease(.04, .16, S) * ease(1, .9, S); k.rings(26, .10, .04, .6, calm).grain(16, 11, .22, .06, mask=calm).grain(70, 40, .10, .05, 1, mask=calm).warts(64, 34, .10, .34, .06, share=.4).specks(150, 80, (.95, .88, .84), .28, .55, share=.4).veins(18, 10, (.52, .22, .20), .3)
    k.limb((.80, .58, .53), (.90, .74, .69), rings=13, high=.12, k=.03, thin=.75, gloss=.8); k.fr = np.where(X > .66, .5 + (k.fr - .5) * .4, k.fr); k.fin = mixc(k.fin, rgb(.62, .33, .28), ease(.86, .97, Y) * .45); u3 = lambda i: lambda a, b: fin_uv((i + .04 + .92 * a) / 3, b); feet, horns, mouth = u3(0), u3(1), u3(2)
    body_ = Sweep(np.array([[.435, -.030, 0], [.36, .012, 0], [.18, .040, 0], [0, .048, 0], [-.20, .036, 0], [-.36, .008, 0], [-.45, -.022, 0]]) * L, np.array([.085, .150, .205, .222, .205, .140, .055]) * L, np.array([.080, .138, .178, .188, .172, .118, .050]) * L, uv=along, k=.05 * L, n=22, axis=(-1, 0, 0)); parts = [body_]
    for z in (1, -1):
        for x, l, r in ((.315, .20, .036), (.185, .245, .046), (.045, .265, .052), (-.095, .255, .050), (-.225, .215, .043), (-.335, .16, .034)):
            y0, zz = -.055, .125 + .04 * (1 - (x / .4)**2); lean = x * .25; q = np.array([[x, y0, z * zz], [x + lean * .2, y0 - l * .30, z * (zz + .085)], [x + lean * .5, y0 - l * .66, z * (zz + .115)], [x + lean * .7 + .012, y0 - l * .97, z * (zz + .105)]]) * L; parts.append(Sweep(q, np.array([1.35, 1.0, .92, .98, 1.02, .62]) * r * L, up=(1, 0, 0), uv=feet, flex=(0, .12, .5), kind=2, k=.050 * L, n=12))
        for x, l, dx in ((.20, .62, .30), (-.17, .50, -.26)): y0 = .19; q = np.array([[x, y0, z * .085], [x + dx * .20, y0 + l * .34, z * .135], [x + dx * .62, y0 + l * .70, z * .165], [x + dx * 1.15, y0 + l * .96, z * .15]]) * L; parts.append(Sweep(q, np.array([.050, .031, .025, .020, .015, .009]) * L, up=(1, 0, 0), uv=horns, flex=(0, .2, .8), kind=2, k=.055 * L, n=14))
    for i in range(10):
        a = 2 * math.pi * (i + .5) / 10; o = np.array([.35 * math.cos(a), math.cos(a) * .9, math.sin(a)]); c = np.array([.468, -.075, 0]); l = .075 if math.cos(a) < .3 else .055; q = np.array([c + o * .045, c + o * (.050 + l * .6) + [.030, -.020, 0], c + o * (.055 + l * 1.15) + [.026, -.058, 0]]) * L; parts.append(Sweep(q, np.array([.016, .011, .011, .022, .017]) * L, up=(1, 0, 0), uv=mouth, flex=(0, .3), kind=2, k=.010 * L, n=8))
    parts.append(Sweep(np.array([[.40, -.05, 0], [.50, -.088, 0]]) * L, np.array([.024, .030]) * L, uv=along, k=.016 * L, n=4, cut=True)); m = Mesh(); f = 40 / L; bump = lambda p: .0045 * L * (np.sin(p[:, 0] * f * 1.7 + 2 * np.sin(p[:, 2] * f)) * np.sin(p[:, 1] * f * 1.4 + 1) + .6 * np.sin(p[:, 2] * f * 2.3 + p[:, 0] * f)); fuse(m, "seapig", parts, .0085 * L, 11000, FINE, bump); return m, k, (1, .3, .08)


@kind
def isopod():  # Bathynomus giganteus
    k = Skin((.40, .33, .34), (.50, .42, .40), (.58, .50, .44), gloss=.55, deep=.0045); L = .32; m = Mesh(); k.blotch(24, 12, (.30, .24, .27), .48, .66, .5).blotch(50, 24, (.62, .52, .46), .55, .7, .4).grain(130, 70, .16, .12).warts(120, 60, -.16, .3, -.10, share=.6).scars(16, (.66, .58, .52), .02, .0012, .5, .1, .95, 0, .5).specks(44, 24, (.24, .18, .18), .16, .5, share=.3)
    seg = [.15, .235, .32, .405, .49, .575, .655, .715, .752, .789, .826, .863]; at = shell(m, k, L, [(0, -.015, .055, .085), (.06, -.005, .085, .135), (.15, .0, .110, .175), (.35, .008, .135, .215), (.58, .008, .135, .212), (.72, .0, .115, .185), (.86, -.012, .085, .150), (.95, -.028, .045, .125), (1, -.035, .020, .085)], seg, .07, ns=46, na=34, flat=.40)
    k.limb((.56, .46, .42), (.66, .54, .46), rings=0, high=.3, k=.15, thin=.15, gloss=.55, warts=60); k.iris = rgb(.20, .20, .17); k.pupil = -1
    ex, ey = np.meshgrid(np.arange(W), np.arange(H - BODY)); wide = lambda s: at(s)[2]
    for z in (1, -1):
        for i, s in enumerate((.19, .275, .36, .445, .53, .615, .685)):  # side plates and seven pairs of legs
            y, h, w = at(s); a, b = s - .038, s + .040; e = [np.array([.5 - q, y - h * .10, z * w * .90]) * L for q in (a, b)]; o = [np.array([.5 - a - .004, y - h * .62, z * w * 1.07]) * L, np.array([.5 - b - .020, y - h * .70, z * w * 1.05]) * L]; sheet(m, e, o, 7, 5, .010 * L, 0, (0, 0), thick=.007 * L)
            c = np.array([.5 - s, y - h * .34, w * .62]); f = (i - 3) / 3; leg(m, [c, c + [-.012 * f, -.012, .085], c + [-.05 * f, -.085, .150], c + [-.085 * f, -.150, .150], c + [-.115 * f, -.185, .175]], .0165, L, z)
        for s in (.733, .770, .807, .845): y, h, w = at(s); sheet(m, [np.array([.5 - s + .016, y - h * .05, z * w * .92]) * L, np.array([.5 - s - .020, y - h * .05, z * w * .92]) * L], [np.array([.5 - s - .008, y - h * .42, z * w * 1.12]) * L, np.array([.5 - s - .046, y - h * .42, z * w * 1.10]) * L], 5, 4, 0, 0, (0, 0), thick=.005 * L)
        y, h, w = at(.90); b = np.array([-.395, y - h * .3, z * w * .72]) * L; sheet(m, [b + [.02 * L, 0, 0], b - [.01 * L, 0, 0]], [b + [-.075 * L, -.012 * L, z * .055 * L], b + [-.125 * L, -.014 * L, z * .030 * L], b + [-.110 * L, -.012 * L, -z * .012 * L]], 10, 6, 0, 0, (0, 0), thick=.006 * L)
        for l, r, up_, o in ((.42, .0078, .02, .85), (.13, .0085, .05, .35)): t = np.linspace(0, 1, 18); q = np.stack([.475 + .10 * np.sin(t * 1.5) - l * .75 * t**2, -.03 + up_ * np.sin(t * 2), z * (.045 + l * o * np.sin(t * 1.45) * .62)], -1) * L; tube(m, q, np.interp(t, [0, .14, .16, 1], [r * 1.5, r * 1.2, r * .75, r * .16]) * L, 7, flex=[0, .7])
        n = 9; t = np.linspace(0, 1, n); a = np.linspace(-1, 1, n); p = np.zeros((n, n, 3))  # the wide eyes look forward and glow back
        for i in range(n):
            for j in range(n): u, v = t[i], a[j] * (1 - .55 * t[i]); y, h, w = at(.045 + .075 * u); e = math.sqrt(1 - (1 - min(1, (.045 + .075 * u) / .035))**2); q = math.radians(72 + 11 * v); o = 1.008 + .014 * (1 - a[j]**2) * math.sin(math.pi * (.12 + .76 * u)); p[i, j] = [.455 - .075 * u, y + h * e * o * math.cos(q)**.9, w * e * o * math.sin(q)**.9]
        m.grid(p * [1, 1, z] * L, eye_uv(*np.broadcast_arrays(.5 + .3 * (t[:, None] - .5), .5 + .3 * a[None])), 0, 3)
    for i in range(11): z = (i - 5) / 5; b = np.array([-.468 + .030 * z * z, -.038, z * .088]) * L; tube(m, [b + [.02 * L, 0, 0], b, b + [-.030 * L, .002 * L, z * .006 * L]], np.array([.010, .008, .001]) * L, 6, None, 0, [0, 0], False)  # spines of the tail plate
    return m, k, (1, .3, .08)
@kind
def amphipod():  # Hirondellea gigas
    k = Skin((.78, .60, .40), (.84, .68, .48), (.80, .64, .48), gloss=.85, deep=.0005, thin=.55); L = .045; m = Mesh(); k.put(ease(.30, .05, np.abs(V - .52)) * ease(.18, .3, S) * ease(.75, .6, S), (.62, .30, .12), .45).blotch(22, 12, (.92, .82, .68), .5, .66, .5).grain(90, 50, .12, .08).specks(90, 46, (.60, .34, .18), .2, .5, share=.45).veins(16, 9, (.62, .32, .16), .25)
    seg = [.145, .215, .285, .355, .43, .505, .58, .66, .74, .815, .875, .925]; at = shell(m, k, L, [(0, -.045, .050, .045), (.07, -.010, .085, .070), (.15, .020, .110, .085), (.35, .070, .150, .098), (.55, .080, .150, .095), (.75, .040, .110, .075), (.88, -.030, .065, .050), (1, -.085, .022, .028)], seg, .09, ns=46, na=26, flat=.8)
    k.limb((.84, .64, .44), (.90, .74, .54), rings=0, high=.25, k=.12, thin=.7, gloss=.7); k.iris = rgb(.30, .09, .05); k.pupil = -1
    for z in (1, -1):
        for i, s in enumerate((.18, .25, .32, .392, .467, .542, .62)):
            y, h, w = at(s); big = 1.25 if i < 4 else .7; p = lambda q, d, o: np.array([.5 - q, y - h * .15 - d, z * w * o]) * L; sheet(m, [p(s - .034, 0, .93), p(s + .037, 0, .93)], [p(s - .040, .080 * big, .98), p(s - .020, .118 * big, .92), p(s + .026, .115 * big, .92), p(s + .042, .078 * big, .98)], 10, 5, 0, 0, (0, 0), thick=.005 * L); c = np.array([.5 - s, y - h * .5, w * .55])
            if i < 2: leg(m, [c, c + [.025, -.085, .02], c + [.075, -.095, .02], c + [.105, -.060, .015], c + [.120, -.085, .012]], .020, L, z)
            elif i < 4: leg(m, [c, c + [.02, -.09, .02], c + [.055, -.15, .025], c + [.045, -.21, .025], c + [.065, -.235, .025]], .014, L, z)
            else: g = i - 4; leg(m, [c, c + [-.045, -.045, .05], c + [-.085 - .02 * g, -.115, .085], c + [-.085 - .03 * g, -.185, .10], c + [-.120 - .035 * g, -.235, .115]], .020, L, z)
        for s in (.70, .775, .845): y, h, w = at(s); c = np.array([.5 - s, y - h * .7, w * .4]); [leg(m, [c, c + [-.01 - o, -.05, .012], c + [-.045 - o, -.105, .02 + o * .4]], .011, L, z, .9, 5) for o in (0, .03)]
        for s, l in ((.90, .11), (.94, .10), (.975, .08)): y, h, w = at(s); c = np.array([.5 - s, y - h * .3, w * .5]); [leg(m, [c, c + [-l * .5, -.018, .012], c + [-l, .004 + o, .020 + o]], .010, L, z, .15, 5) for o in (0, .02)]
        t = np.linspace(0, 1, 14)
        for l, r, up_, o in ((.17, .012, .05, .3), (.27, .010, -.06, .35)): q = np.stack([.475 + l * np.sin(t * 1.4), -.025 + up_ * t + .03 * np.sin(t * 3), z * (.022 + l * o * t)], -1) * L; tube(m, q, np.interp(t, [0, .3, .33, 1], [r * 1.3, r, r * .5, r * .1]) * L, 6, flex=[0, .6])
        ball(m, np.array([.452, -.002, z * .060]) * L, .020 * L, eye_uv, 3, 12, (.35, .1, z), .45)
    return m, k, (1, .3, .08)
@kind
def ventshrimp():  # Rimicaris exoculata: no eyes, a wide shield over the gills and a light sense along its back
    k = Skin((.74, .66, .60), (.80, .73, .68), (.78, .70, .64), gloss=.80, deep=.0006, thin=.5); L = .055; m = Mesh(); y = ease(.36, .30, S); k.put(ease(.075, .045, V + .08 * (S - .05)) * ease(.05, .09, S) * ease(.30, .26, S), (.90, .48, .44), .85); k.put(y * ease(.35, .5, V) * ease(.98, .8, V), (.34, .26, .20), .45 * 1.0).blotch(36, 22, (.42, .24, .10), .50, .64, .65, y * ease(.30, .45, V)).blotch(24, 12, (.90, .84, .80), .5, .7, .4).grain(90, 50, .14, .08).specks(100, 50, (.80, .34, .24), .2, .5, share=.4); k.press(ease(.02, .004, np.abs(V - .33 - .1 * S)) * y, -.18)
    seg = [.36, .455, .55, .645, .735, .815]; at = shell(m, k, L, [(0, -.015, .035, .045), (.05, .0, .075, .090), (.18, .018, .105, .130), (.32, .030, .108, .125), (.42, .035, .095, .092), (.58, .045, .090, .080), (.72, .025, .076, .068), (.84, -.018, .056, .052), (1, -.072, .024, .032)], seg, .10, ns=50, na=28, flat=.85); k.limb((.82, .68, .60), (.86, .60, .50), rings=0, high=.22, k=.1, thin=.6, gloss=.7); k.iris = rgb(.8, .4, .36); k.pupil = 0
    for z in (1, -1):
        for i in range(5): s = .13 + .05 * i; y_, h, w = at(s); c = np.array([.5 - s, y_ - h * .62, w * .50]); f = (i - 1.5) / 2; leg(m, [c, c + [.02 - .02 * f, -.045, .045], c + [.045 - .055 * f, -.075, .080], c + [.055 - .085 * f, -.135, .085], c + [.075 - .10 * f, -.165, .095]], .0125, L, z)
        for i in range(5): s = .41 + .092 * i; y_, h, w = at(s); c = np.array([.5 - s, y_ - h * .75, w * .55]); sheet(m, np.array([c * [1, 1, z] + [.012, 0, 0], c * [1, 1, z] - [.012, 0, 0]]) * L, np.array([c * [1, 1, z] + [.012, -.075, z * .012], c * [1, 1, z] + [-.018, -.095, z * .015], c * [1, 1, z] + [-.036, -.070, z * .012]]) * L, 8, 5, 0, 2, (.1, .9), thick=.004 * L)
        e = np.array([-.455, -.062, z * .018]) * L
        for a0, a1 in ((2, 24), (26, 52)): q = np.radians([a0, a1]); sheet(m, [e, e + [.004 * L, 0, z * .010 * L]], [e + np.array([-.135 * math.cos(b), -.010, z * .135 * math.sin(b)]) * L for b in np.linspace(*q, 4)], 9, 6, 0, 0, (0, 0), thick=.004 * L)
        t = np.linspace(0, 1, 14)
        for l, r, up_, o in ((.12, .013, .02, .45), (.16, .012, -.03, .75)): q = np.stack([.465 + l * np.sin(t * 1.4), -.015 + up_ * t, z * (.025 + l * o * t)], -1) * L; tube(m, q, np.interp(t, [0, .35, .4, 1], [r * 1.3, r, r * .6, r * .2]) * L, 6, flex=[0, .6])
    sheet(m, np.array([[-.46, -.060, -.018], [-.46, -.060, .018]]) * L, np.array([[-.58, -.078, -.022], [-.60, -.080, 0], [-.58, -.078, .022]]) * L, 9, 5, 0, 0, (0, 0), thick=.004 * L); return m, k, (1, .3, .08)


@kind
def shrimpswarm():  # a palm of wall under Rimicaris: seventy of them side by side and over each other, heads every way
    _, k, w = ventshrimp(); m = Mesh(); r = np.random.default_rng(14); n = 74; ns, na = 13, 8; s = np.linspace(0, 1, ns); a = np.linspace(2 * math.pi, 0, na, endpoint=False)
    y = np.interp(s, [0, .05, .18, .32, .42, .58, .72, .84, 1], [0, .0, .018, .030, .035, .045, .025, -.018, -.072]); h = np.interp(s, [0, .05, .18, .32, .42, .58, .72, .84, 1], [.02, .075, .105, .108, .095, .090, .076, .056, .02]); z = np.interp(s, [0, .05, .18, .32, .42, .58, .72, .84, 1], [.03, .09, .13, .125, .092, .08, .068, .052, .035])
    for i in range(n if FINE > .4 else 48):
        L = .055 * (.7 + .5 * r.random()); d = .125 * math.sqrt((i + .3) / n); b = 2.4 * i; t = r.random() * 6.28; roll = (r.random() - .5) * .9; tip = (r.random() - .5) * .5; x = np.array([math.cos(t) * math.cos(tip), math.sin(tip), math.sin(t) * math.cos(tip)]); side = np.cross(x, [0, 1, 0]); side /= np.linalg.norm(side); up_ = np.cross(side, x); up_, side = up_ * math.cos(roll) + side * math.sin(roll), side * math.cos(roll) - up_ * math.sin(roll)
        o = np.array([d * math.cos(b), L * .16 + .022 * r.random() * (1 - d / .15), d * math.sin(b)]); at = lambda p: o + (p[..., :1] * x + p[..., 1:2] * up_ + p[..., 2:] * side) * L
        p = np.stack(np.broadcast_arrays((.5 - s)[:, None], y[:, None] + h[:, None] * np.cos(a), z[:, None] * np.sin(a)), -1); v = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(at(p), np.stack(np.broadcast_arrays((.004 + .992 * s)[:, None], (2 + (BODY - 5) * v)[None] / H), -1), 0, 0, True)
        if FINE < .4: continue
        for q in (1, -1):
            tube(m, at(np.array([[.47, -.01, q * .03], [.56, .02, q * .08], [.62, .0, q * .15]])), np.array([.012, .007, .002]) * L, 3, None, 2, [0, .5], False)
            for j in range(4 if FINE == 1 else 2): e = .36 - .07 * j; tube(m, at(np.array([[e, -.05, q * .07], [e + .03 - .03 * j, -.09, q * .15], [e + .05 - .04 * j, -.17, q * .19]])), np.array([.013, .010, .004]) * L, 3, None, 2, [0, .4], False)
    return m, k, w


@kind
def riftia():  # Riftia pachyptila: white tubes, red plumes of fine threads around a pale core
    k = Skin((.66, .64, .57), (.74, .72, .65), (.58, .56, .48), gloss=.3, rough=.2, deep=.0035).rings(30, .30, .14, .4).grain(70, 30, .3, .12).blotch(20, 10, (.42, .32, .18), .54, .70, .6).blotch(50, 22, (.30, .27, .22), .62, .72, .5, seed=2).scars(30, (.40, .36, .28), .04, .002, .4, 0, 1, 0, 1); n_ = H - BODY; q = .5 + .5 * np.cos(X * 6.283 * 60 + 5 * np.sin(Y * 7)); lam = .5 + .5 * np.cos(Y * 6.283 * 34 + X * 12); k.fin = mixc(np.broadcast_to(rgb(.62, .015, .012), (n_, W, 3)), rgb(.80, .07, .045), ease(.1, .9, Y)) * (.55 + .45 * q)[..., None] * (1 - .25 * lam * (1 - q))[..., None]; k.fin = mixc(k.fin, rgb(.86, .52, .46), ease(.93, .99, Y) * .6); k.fr = .5 + .45 * (q - .5) + .15 * (lam - .5); k.fg[:] = .7; k.ft[:] = .55; m = Mesh(); r = np.random.default_rng(4); t = np.linspace(0, 1, 18)
    for i in range(24):
        a = 2.4 * i; d = .055 * math.sqrt(i + .4); h = 1.0 * (1.15 - .5 * r.random()) * (1 - .3 * d); b = np.array([d * math.cos(a), 0, d * math.sin(a)]); lean = np.array([math.cos(a), 0, math.sin(a)]) * (.25 * d / .27 + .1 * r.random()); q = b + np.stack([lean[0] * h * t**1.6 + .02 * np.sin(t * 5 + i), h * t, lean[2] * h * t**1.6 + .02 * np.cos(t * 4 + i * 2)], -1); o = (i % 4) * .25; tube(m, q, np.interp(t, [0, .96, 1], [.013, .0185, .0215]), 11, lambda a, b, o=o: np.stack([.01 + .98 * b, (4 + 60 * a + 62 * (o * 4)) * Q / H], -1), 0, [0, .02]); e = q[-1]; dr = q[-1] - q[-2]; dr /= np.linalg.norm(dr); x = np.cross(dr, [0, 0, 1]); x /= np.linalg.norm(x); y = np.cross(dr, x); c = np.linspace(0, 2 * math.pi, 25); u = np.linspace(0, 1, 11); s = .85 + .3 * r.random(); rad = np.interp(u, [0, .10, .35, .75, .93, 1], [.011, .021, .032, .030, .017, .004]) * s; flat = .55 + .45 * np.abs(np.cos(c)); p = e + dr * (u[:, None, None] * .22 * s) + rad[:, None, None] * ((1 + .10 * np.cos(c * 11) * np.sin(u * 3.1)[:, None])[..., None] * (np.cos(c)[:, None] * x + (np.sin(c) * .62)[:, None] * y)[None]); m.grid(p, fin_uv(*np.broadcast_arrays(np.abs(np.mod(c[None] / 6.284 * 2 + .13 * i, 2) - 1), u[:, None])), .03 + .12 * u[:, None] * np.ones(25), 2)
    return m, k, (1, .3, .08)


def tubes(m, seed, n, spread, high, rad, plume, lean=.25, sides=9):  # a thicket of worms in tubes; plume: length and width of the gills, 0: none to be seen
    r = np.random.default_rng(seed); t = np.linspace(0, 1, 14 if FINE == 1 else 7)
    for i in range(n if FINE > .4 else n // 2):
        a = 2.4 * i; d = spread * math.sqrt((i + .4) / n); h = high * (1.2 - .7 * r.random()) * (1 - .35 * d / spread); out = np.array([math.cos(a), 0, math.sin(a)]); k = lean * d / spread + .12 * r.random(); w = r.random(4) * 6
        q = out * d + np.stack([out[0] * h * k * t**1.6 + .05 * h * np.sin(t * 6 + w[0]), h * t, out[2] * h * k * t**1.6 + .05 * h * np.sin(t * 5 + w[1])], -1); o = (i % 4) * 62
        tube(m, q, np.interp(t, [0, .96, 1], [.75, 1, 1.12]) * rad, sides if FINE == 1 else 5, lambda a, b, o=o: np.stack([.01 + .98 * b, (4 + 60 * a + o) * Q / H], -1), 0, [0, .02])
        if plume[0]: e = q[-1]; dr = q[-1] - q[-2]; dr /= np.linalg.norm(dr); u = np.linspace(0, 1, 6); tube(m, e + dr * u[:, None] * plume[0], np.interp(u, [0, .3, .7, 1], [.5, 1, .8, .1]) * plume[1], sides if FINE == 1 else 5, None, 2, [.03, .15], False)


@kind
def ridgeia():  # Ridgeia piscesae of the northeast Pacific: thin tubes grown into a bush, small red gills
    k = Skin((.52, .47, .36), (.62, .57, .45), (.40, .35, .26), gloss=.3, rough=.2, deep=.0015).rings(40, .30, .14, .4).grain(70, 30, .3, .12).blotch(20, 10, (.30, .20, .10), .5, .68, .7).blotch(40, 18, (.20, .24, .34), .60, .72, .5, seed=2); k.limb((.50, .012, .012), (.66, .05, .035), high=.3, k=.3, thin=.5, gloss=.6)
    m = Mesh(); tubes(m, 6, 70, .22, .62, .0055, (.045, .0085), .6); return m, k, (1, .3, .08)
@kind
def sclerolinum():  # Sclerolinum contortum of the Arctic: a lawn of threads a hand high, crooked and brown
    k = Skin((.30, .22, .13), (.38, .29, .18), (.25, .18, .10), gloss=.25, rough=.2, deep=.0008).rings(36, .3, .2, .5).grain(60, 30, .3, .15).blotch(16, 9, (.62, .58, .50), .56, .72, .6); m = Mesh(); tubes(m, 8, 230, .24, .15, .0014, (0, 0), 1.1, 5); return m, k, (1, .3, .08)


@kind
def ventcrab():  # Bythograeidae, the blind white crabs of the hot springs
    k = Skin((.80, .77, .70), (.86, .83, .76), (.74, .68, .60), gloss=.55, rough=.10, deep=.0012, thin=.15).blotch(20, 12, (.58, .44, .28), .54, .72, .55).blotch(46, 26, (.40, .30, .20), .62, .74, .5, seed=3).grain(110, 60, .25, .10).warts(90, 50, .16, .3, .08, share=.5).specks(70, 40, (.55, .36, .20), .2, .5, share=.4); k.press(ease(.02, .0, np.abs(S - .56 - .10 * np.cos(V * 6.283))), -.25); k.press(ease(.012, .0, np.abs(V - .13)) * ease(.25, .35, S) * ease(.8, .7, S), -.2)
    L = .070; m = Mesh(); at = body(m, L, [(0, .10), (.08, .19), (.35, .27), (.7, .25), (1, .10)], [(0, .02), (.1, -.05), (.5, -.12), (1, -.04)], [(0, .30), (.06, .50), (.25, .74), (.45, .78), (.75, .60), (1, .26)], 1.0, 48, 44)
    k.limb((.80, .74, .64), (.88, .82, .74), rings=0, high=.35, k=.2, thin=.2, gloss=.5, warts=60)
    for z in (1, -1):
        for i in range(4):  # four pairs of walking legs, spread like a fan
            a = math.radians(38 - 34 * i); c = np.array([.16 - .13 * i, .0, .60 - .05 * abs(i - 1)]); d = np.array([math.sin(a), 0, math.cos(a)]); leg(m, [c, c + d * .28 + [0, .16, 0], c + d * .72 + [0, .22, 0], c + d * 1.05 + [0, .0, 0], c + d * 1.30 + [0, -.26, 0]], .085, L, z, .5, 9)
        c = np.array([.36, .0, .46]); leg(m, [c, c + [.20, .04, .22], c + [.46, .06, .16]], .115, L, z, .25, 9); e = (c + [.46, .06, .16]) * [1, 1, z] * L  # the claw: a thick palm and two fingers
        d = np.array([.80, -.05, -.60 * z]); d /= np.linalg.norm(d); x = np.array([.60 * z, 0, .80]); u = np.linspace(0, 1, 14); tube(m, e + d * (u[:, None] - .06) * .46 * L, np.interp(u, [0, .12, .45, .75, 1], [.07, .14, .185, .14, .07]) * L, 14, None, 2, [.2, .3])
        for o, b in ((.075, .035), (-.075, -.050)): tube(m, e + (d * (.38 + u[:, None] * .36) + x * (o - b * 2.0 * u[:, None]**2)) * L, np.interp(u, [0, .2, 1], [.085, .070, .008]) * L, 10, None, 2, [.3, .4])
        for l, o in ((.12, .10), (.20, .16)): tube(m, np.array([[.47, .12, z * o], [.47 + l * .7, .16, z * (o + .03)], [.47 + l, .13, z * (o + .06)]]) * L, np.array([.018, .012, .003]) * L, 6, None, 2, [0, .5])
    return m, k, (1, .3, .08)


@kind
def ventmussel():  # a bed of Bathymodiolus: brown shells wedged on end between each other, old ones worn pale at the beak
    k = Skin((.30, .185, .070), (.36, .235, .095), (.20, .115, .045), gloss=.55, rough=.2, deep=.0022); q = .5 + .5 * np.cos((np.hypot(S * 1.0, (V - .5) * .55) * 34 + .5 * noise(W, BODY, 10, 6, 3)) * 6.283); k.press(q**3, -.35); k.c *= (1 - .30 * q**3)[..., None]; k.put(ease(.26, .06, S + .12 * (noise(W, BODY, 14, 8, 5) - .5)), (.62, .52, .40), .85).blotch(16, 9, (.13, .07, .03), .52, .68, .6).blotch(30, 14, (.62, .60, .54), .66, .78, .6, seed=4).grain(90, 40, .2, .1)
    m = Mesh(); r = np.random.default_rng(9); n = 46; ns, na = (20, 22) if FINE == 1 else (10, 10) if FINE == .5 else (6, 7); s = np.linspace(0, 1, ns); a = np.linspace(0, 2 * math.pi, na, endpoint=False)
    for i in range(n if FINE > .4 else 30):
        L = .115 * (.55 + .6 * r.random()); d = .19 * math.sqrt((i + .3) / n); b = 2.4 * i + .4 * r.random(); wide = L * .235 * np.sqrt(np.clip(s / .10, 0, 1)) * (1 + .75 * s) * np.sqrt(np.clip((1 - s) / .30, 0, 1)); fat = wide * .66 * (1 - .28 * s); p = np.zeros((ns, na, 3)); p[..., 0] = (s * L)[:, None]; p[..., 1] = wide[:, None] * np.cos(a) + (.10 * L * np.sin(s * 2.6))[:, None]; p[..., 2] = fat[:, None] * np.sign(np.sin(a)) * np.abs(np.sin(a))**.8
        x = np.array([(r.random() - .5) * 1.1, 1.0 * (r.random() > .22) + .05, (r.random() - .5) * 1.1]); x /= np.linalg.norm(x); y = np.cross(x, [math.sin(b * 3), .2, math.cos(b * 3)]); y /= np.linalg.norm(y); z = np.cross(x, y); o = np.array([d * math.cos(b), -.022 + .035 * (1 - d / .19) * r.random(), d * math.sin(b)])
        v = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(o + p[..., :1] * x + p[..., 1:2] * y + p[..., 2:] * z, np.stack(np.broadcast_arrays((.004 + .992 * s)[:, None], (2 + (BODY - 5) * v)[None] / H), -1), 0, 0, True)
    return m, k, (1, .3, .08)


@kind
def ventbarnacle():  # Vulcanolepas, stalked barnacles: scaly stalks, a head of pale plates, long feet that strain the water, dark with bacteria
    k = Skin((.56, .47, .36), (.64, .55, .43), (.48, .39, .29), gloss=.4, rough=.2, deep=.0016).rings(26, .45, .3, .15).warts(60, 40, .3, .3, .12).blotch(20, 10, (.30, .20, .12), .52, .68, .55).grain(80, 40, .2, .1); k.limb((.80, .76, .68), (.30, .24, .19), rings=5, high=.4, k=.3, thin=.3, gloss=.45)
    m = Mesh(); r = np.random.default_rng(12); n = 54; u = np.linspace(0, 1, 10)
    for i in range(n if FINE > .4 else 34):
        d = .17 * math.sqrt((i + .3) / n); b = 2.4 * i; h = .10 * (.5 + .7 * r.random()); o = np.array([math.cos(b), 0, math.sin(b)]); q = o * d + np.stack([o[0] * h * .6 * u**1.5, h * u, o[2] * h * .6 * u**1.5], -1); tube(m, q, np.interp(u, [0, .8, 1], [.007, .0085, .010]), 9 if FINE == 1 else 5, lambda a, b_: np.stack([.01 + .70 * b_, (4 + 440 * a) * Q / H], -1), 0, [0, .04]); e = q[-1]; dr = q[-1] - q[-2]; dr /= np.linalg.norm(dr)
        tube(m, e + dr * u[:, None] * .034, np.interp(u, [0, .15, .55, 1], [.010, .0145, .0125, .002]), 9 if FINE == 1 else 5, lambda a, b_: fin_uv(a, b_ * .45), 2, [.04, .06]); x = np.cross(dr, [.3, .1, .9]); x /= np.linalg.norm(x)
        for j in range(5 if FINE == 1 else 2): g = (j - 2) * .28; tube(m, e + dr * .026 + (dr * u[:, None] + x * (g * u + .5 * u**2)[:, None]) * .038, np.interp(u, [0, 1], [.0013, .0004]), 4, lambda a, b_: fin_uv(a, .6 + .4 * b_), 2, [.06, .5], False)
    return m, k, (1, .3, .08)


def rough(m, amount, scale, voxel, ratio=1.0, seed=0):
    """One skin over parts that cut each other (Blender's voxel remesh), then bumps along the normals."""
    bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new("r"); me.from_pydata(np.vstack(m.v).tolist(), [], m.f); ob = bpy.data.objects.new("r", me); bpy.context.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob
    w = ob.modifiers.new("w", "WELD"); w.merge_threshold = voxel * .02; r = ob.modifiers.new("v", "REMESH"); r.mode = "VOXEL"; r.voxel_size = voxel; s = ob.modifiers.new("s", "SMOOTH"); s.iterations = 2; s.factor = .5
    for i, (a, sc) in enumerate(zip(np.atleast_1d(amount), np.atleast_1d(scale))): t = bpy.data.textures.new("t%d" % i, "CLOUDS"); t.noise_scale = sc; t.noise_depth = 3; d = ob.modifiers.new("d%d" % i, "DISPLACE"); d.texture = t; d.strength = a; d.mid_level = .5
    if ratio < 1: q = ob.modifiers.new("q", "DECIMATE"); q.ratio = ratio
    ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); e = ev.to_mesh(); v = np.zeros(len(e.vertices) * 3); e.vertices.foreach_get("co", v); v = v.reshape(-1, 3); f = [tuple(p.vertices) for p in e.polygons]; root = np.arange(len(v)); a = np.array([(q[i], q[(i + 1) % len(q)]) for q in f for i in range(len(q))])
    while True:  # drop crumbs that hang loose
        old = root.copy(); low = np.minimum(root[a[:, 0]], root[a[:, 1]]); np.minimum.at(root, a[:, 0], low); np.minimum.at(root, a[:, 1], low); root = root[root]
        if (old == root).all(): break
    keep = np.isin(root, np.flatnonzero(np.bincount(root) > .04 * len(v))); new = np.cumsum(keep) - 1; return v[keep], [tuple(new[i] for i in q) for q in f if keep[q[0]]]


def stony(v, f, k, tiles, flex=0.0):  # pictures laid around the y axis and up it
    m = Mesh(); a = np.arctan2(v[:, 2], v[:, 0]) / (2 * math.pi) + .5; h = v[:, 1] - v[:, 1].min(); u = 1 - np.abs((a * tiles[0]) % 2 - 1); w = 1 - np.abs((h * tiles[1] + np.hypot(v[:, 0], v[:, 2]) * tiles[1] * .7) % 2 - 1); return m.add(v, f, np.stack([.004 + .99 * u, (3 + 248 * w) * Q / H], -1), flex, 0)


def coral(c, tip, fx, fy, deep):  # cups of the polyps on a rough stone, pale rims
    k = Skin(c, c, c, gloss=.2, rough=.15, deep=deep).blotch(10, 7, np.array(c) * .6, .45, .7, .5).grain(50, 30, .15, .12).grain(240, 130, .14, .14); d, _ = cells(W, BODY, fx, fy, 3, .7); return k.press(ease(.46, .28, d) - 1.5 * ease(.20, .08, d), .45).put(ease(.44, .30, d), tip, .55).put(ease(.17, .08, d), np.array(c) * .25, .8)


@kind
def staghorn():  # Acropora
    r = np.random.default_rng(12); m = Mesh(); t = np.linspace(0, 1, 6)
    def grow(p, d, l, rad, deep):
        q = p + d * (l * t)[:, None] + np.array([0, .10 * l, 0]) * (t**2)[:, None]; tube(m, q, np.linspace(rad, rad * .72, 6), 7); e = q[-1]; dd = q[-1] - q[-2]; dd /= np.linalg.norm(dd)
        if deep: 
            for _ in range(2 + (r.random() < .55)): n = dd + r.normal(0, .55, 3) + [0, .25, 0]; grow(e - dd * rad * .3, n / np.linalg.norm(n), l * (.72 + .2 * r.random()), rad * .80, deep - 1)
    for i in range(9): a = 2 * math.pi * i / 9 + r.random() * .4; d = np.array([math.cos(a) * .8, .55 + .5 * r.random(), math.sin(a) * .8]); grow(np.array([math.cos(a) * .03, -.03, math.sin(a) * .03]), d / np.linalg.norm(d), .13, .021, 4)
    v, f = rough(m, (.003,), (.012,), .0058, .28); k = coral((.34, .22, .10), (.62, .50, .32), 110, 60, .004); return stony(v, f, k, (6, 5)), k, (1, .25, .08)


@kind
def tablecoral():  # Acropora hyacinthus: a flat table on a short foot, set with small upright branches
    r = np.random.default_rng(3); m = Mesh(); s = np.linspace(0, 1, 12); a = np.linspace(0, 2 * math.pi, 72, endpoint=False); rim = .62 * (1 + .05 * np.sin(a * 2 + 1) + .035 * np.sin(a * 5) + .02 * np.sin(a * 11 + 2)); y = lambda q: .24 + .05 * q * q
    tube(m, np.stack([0 * s, -.08 + .34 * s, 0 * s], -1), np.interp(s, [0, .02, .3, .6, 1], [.002, .15, .085, .09, .26]), 16)
    q = np.concatenate([np.linspace(.001, 1, 16), np.linspace(1, .001, 16)]); h = np.concatenate([y(q[:16]) + .012, y(q[16:]) - .012 - .035 * (1 - q[16:])]); m.grid(np.stack([q[:, None] * rim[None] * np.cos(a), np.repeat(h[:, None], 72, 1), q[:, None] * rim[None] * np.sin(a)], -1), fin_uv(*np.broadcast_arrays(q[:, None], a[None] / 6.3)), 0, 2, True)
    n = 620
    for i in range(n):
        b = 2.39996 * i + .3 * r.random(); q = math.sqrt((i + .5) / n); R = np.interp(b % (2 * math.pi), a, rim, period=2 * math.pi) * q * .985; c = np.array([R * math.cos(b), y(q), R * math.sin(b)]); l = .030 + .030 * r.random(); o = np.array([math.cos(b), 0, math.sin(b)]) * q**3 * .035 + r.normal(0, .006, 3)
        tube(m, [c - [0, .006, 0], c, c + o * .5 + [0, l * .6, 0], c + o + [0, l, 0]], [.001, .014, .012, .006], 6)
    v, f = rough(m, (.004,), (.02,), .0085, .12); k = coral((.27, .21, .13), (.50, .43, .30), 130, 66, .005); return stony(v, f, k, (8, 4)), k, (1, .25, .08)


@kind
def braincoral():
    n = 48; t = np.linspace(0, math.pi * .60, n); a = np.linspace(0, 2 * math.pi, 97); p = np.stack([np.sin(t)[:, None] * np.cos(a)[None], (np.cos(t)[:, None] * .82 + .10) * np.ones(97), np.sin(t)[:, None] * np.sin(a)[None]], -1) * .42; p *= (1 + .05 * np.sin(a * 3 + 1) * np.sin(t)[:, None] + .04 * np.cos(a * 5) * np.sin(t)[:, None])[..., None]; m = Mesh(); u = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(p, np.stack(np.broadcast_arrays((.004 + .992 * u)[None], ((2 + 250 * (t / t[-1]))[:, None] * Q / H)), -1))
    # valleys that wind: noise of one wavelength
    f = np.hypot(np.fft.fftfreq(BODY)[:, None] * BODY / 1.0, np.fft.fftfreq(W)[None] * W * .55); B = np.fft.ifft2(np.fft.fft2(np.random.default_rng(2).normal(size=(BODY, W))) * np.exp(-((f - 26) / 2.2)**2)).real; B = np.clip(.5 + .45 * B / B.std(), 0, 1); k = Skin((.30, .25, .09), (.30, .25, .09), (.26, .20, .08), gloss=.35, rough=.12, deep=.011); k.r = .15 + .7 * ease(.15, .85, B); k.put(ease(.55, .20, B), (.055, .09, .028), .9).put(ease(.70, .95, B), (.50, .41, .17), .7); d, _ = cells(W, BODY, 230, 120, 9); k.press(ease(.4, .15, d) * ease(.25, .6, B), .12).put(ease(.3, .1, d) * ease(.4, .7, B), (.62, .54, .28), .4); gx, gy = np.gradient(B); t = np.arctan2(gx, gy); k.press(np.cos(t * 1 + (S * np.sin(t) + V * np.cos(t)) * 420) * ease(.25, .5, B) * ease(.95, .6, B), .07).blotch(12, 8, (.20, .22, .07), .5, .7, .5).grain(200, 110, .06, .10); return m, k, (1, .3, .08)


@kind
def seafan():  # Gorgonia ventalina
    r = np.random.default_rng(6); m = Mesh(); pts = [np.array([0., 0.])]; par = [-1]; goal = np.stack([r.uniform(-.55, .55, 2600), r.uniform(.05, 1.0, 2600)], -1); goal = goal[((goal[:, 0] / .52)**2 + ((goal[:, 1] - .52) / .48)**2) < 1]; step = .022
    for _ in range(170):
        P = np.array(pts); d = np.linalg.norm(goal[:, None] - P[None], axis=2); j = d.argmin(1); near = d.min(1); goal = goal[near > .024]; j = j[near > .024]
        if not len(goal): break
        new = []
        for i in np.unique(j): v = (goal[j == i] - P[i]); v = v / np.linalg.norm(v, axis=1)[:, None]; w = v.mean(0); w /= np.linalg.norm(w) + 1e-9; q = P[i] + w * step; 
        for i in np.unique(j):
            v = (goal[j == i] - P[i]); v = v / np.linalg.norm(v, axis=1)[:, None]; w = v.mean(0) + r.normal(0, .08, 2); w /= np.linalg.norm(w) + 1e-9; pts.append(P[i] + w * step); par.append(int(i))
    P = np.array(pts); load = np.ones(len(P))
    for i in range(len(P) - 1, 0, -1): load[par[i]] += load[i]
    rad = .0028 * load**.30; rad = np.minimum(rad, .02)
    for i in range(1, len(P)): a, b = P[par[i]], P[i]; z = lambda q: .05 * math.sin(q[0] * 5 + 1) * q[1]; tube(m, [[a[0], a[1], z(a)], [b[0], b[1], z(b)]], [rad[i], rad[i]], 4, lambda u, v, y=b[1]: np.stack([.01 + .5 * u, (BODY + (6 + 100 * min(y, 1)) * Q + 0 * v) / H], -1), 2, [min(a[1], 1) * .5, min(b[1], 1) * .5], False)
    k = Skin((.30, .08, .30), (.30, .08, .30), (.30, .08, .30), gloss=.1, deep=.003); k.limb((.26, .07, .27), (.46, .18, .48), high=.3, k=.25, thin=.3, gloss=.2); d, _ = cells(W, H - BODY, 260, 170, 3); q = ease(.34, .15, d); k.fr += .4 * q; k.fin = mixc(k.fin, rgb(.78, .62, .52), q * .55); return m, k, (1, .4, .15)


@kind
def anemone():  # Heteractis magnifica
    m = Mesh(); R = .22; revolve(m, np.array([(.55, -.35), (.60, .10), (.85, .42), (.98, .50), (.80, .52), (.40, .46), (.05, .44)]) * R, 36, None, 0, 0.0); r = np.random.default_rng(1); t = np.linspace(0, 1, 8)
    for i in some(300): q = math.sqrt((i + 1) / len(some(300))); a = 2.39996 * i; b = np.array([q * .95 * math.cos(a), .47 + .05 * (1 - q), q * .95 * math.sin(a)]) * R; o = np.array([math.cos(a), 0, math.sin(a)]) * (.15 + .55 * q * q); l = R * (.42 + .16 * r.random()); w = r.normal(0, .12, 3); tube(m, b + (o + w)[None] * (l * t**1.3)[:, None] + np.stack([0 * t, l * t * (1.05 - .35 * q), 0 * t], -1), np.interp(t, [0, .8, .95, 1], [.032, .026, .030, .010]) * R * thick(), 5, cap=False)
    k = Skin((.42, .10, .34), (.50, .13, .38), (.40, .10, .30), gloss=.5, deep=.004, thin=.3).blotch(20, 12, (.62, .24, .46), .5, .7, .5).grain(40, 30, .22, .08); q = .5 + .5 * np.cos(S * 6.283 * 60); k.press(q**4 * ease(.1, .2, V) * ease(.62, .5, V), -.35).specks(110, 60, (.80, .52, .66), .26, .6, share=.4); k.limb((.30, .20, .09), (.52, .42, .22), rings=9, high=.15, k=.06, thin=.9, gloss=.6); k.fin = mixc(k.fin, rgb(.80, .82, .58), ease(.80, .90, Y)); return m, k, (1, .3, .08)


@kind
def giantclam():  # Tridacna gigas: folds of the shell that meet like teeth, the fleshy mantle between them
    m = Mesh(); L = .75; n, nu = 121, 26; a = np.linspace(0.02, math.pi - .02, n); u = np.linspace(0, 1, nu); fold = np.cos(a * 9)                                                                                 # four folds and a half to each shell
    for z in (1, -1):
        rim = np.stack([.5 * np.cos(a), .16 + .17 * np.sin(a)**.7 + .050 * fold * np.sin(a)**.5 * z, z * (.020 + .055 * np.sin(a)) + .045 * fold * np.sin(a)], -1); root = np.stack([.10 * np.cos(a), -.14 - .02 * np.sin(a), z * .03 * np.sin(a)], -1); p = root[:, None] * (1 - u)[None, :, None] + rim[:, None] * u[None, :, None]; bulge = np.sin(u * math.pi * .80 + .1)[None]; p[..., 2] += z * (.15 * bulge * np.sin(a)[:, None]**.7 * (1 + .30 * fold[:, None] * z * u[None])); p[..., 0] += (np.cos(a) * .16)[:, None] * np.sin(u * math.pi)[None]; p[..., 2] += z * .006 * np.abs(np.sin(u * 26))[None] * u[None]; m.grid(p * L, np.stack(np.broadcast_arrays((.004 + .992 * a / math.pi)[:, None], (4 + 246 * u)[None] * Q / H), -1))
        q = np.linspace(0, 1, 9); inner = rim * [.80, 1, 0] + [0, -.045, z * .012]; w = rim * [.985, 1, .96]; p = w[:, None] * (1 - q)[None, :, None] + inner[:, None] * q[None, :, None]; p[..., 1] += .030 * np.sin(q * math.pi)[None] * np.sin(a)[:, None] + .010 * np.sin(a * 40)[:, None] * np.sin(q * math.pi)[None]; m.grid(p * L, fin_uv(*np.broadcast_arrays((a / math.pi)[:, None], q[None])), np.broadcast_to(.12 * q[None], (n, 9)), 2)
    k = Skin((.40, .36, .28), (.56, .53, .45), (.72, .69, .60), gloss=.15, rough=.25, deep=.016); grow_ = np.mod(V * 24 + .8 * noise(W, BODY, 14, 5, 4), 1); k.press(ease(0, .9, grow_) - ease(.92, 1, grow_), .40).put(ease(.25, 0, grow_), (.26, .23, .17), .5).blotch(14, 9, (.24, .27, .13), .5, .68, .6).blotch(40, 24, (.42, .20, .24), .60, .72, .5).blotch(60, 30, (.80, .78, .70), .6, .7, .5, seed=4).grain(120, 70, .30, .2).grain(30, 18, .3, .1)
    n_ = H - BODY; g = noise(W, n_, 16, 6, 3, 4); c = mixc(np.broadcast_to(rgb(.05, .16, .24), (n_, W, 3)), rgb(.34, .24, .07), ease(.38, .62, g)); d, e = cells(W, n_, 90, 16, 8, .9); c = mixc(c, rgb(.04, .60, .72), ease(.30, .14, d) * ease(.4, .55, noise(W, n_, 20, 8, 5))); d2, _ = cells(W, n_, 170, 30, 9, .9); c = mixc(c, rgb(.02, .03, .05), ease(.22, .1, d2) * .7); c = mixc(c, rgb(.10, .75, .70), ease(.14, .04, Y) * (.5 + .5 * np.cos(X * 260)) * .8); k.fin = c; k.fr = .5 + .3 * ease(.45, .1, d) + .3 * (g - .5) + .1 * (noise(W, n_, 90, 30, 6, 2) - .5); k.fg[:] = .85; k.ft[:] = .5; return m, k, (1, .3, .08)


@kind
def seastar():  # Linckia laevigata: round arms like fingers
    k = Skin((.03, .11, .46), (.035, .13, .54), (.10, .22, .52), gloss=.35, rough=.15, deep=.0022).blotch(12, 8, (.02, .06, .34), .5, .68, .5); k.limb((.032, .12, .50), (.03, .12, .52), rings=0, high=.16, k=.10, thin=.05, gloss=.35); n = H - BODY; d, _ = cells(W, n, 60, 60, 3, .55); k.fr += .5 * ease(.55, .15, d); k.fin *= (1 + .35 * ease(.5, .15, d) - .35 * ease(.45, .8, d))[..., None]; d, _ = cells(W, n, 120, 130, 5); k.fin = mixc(k.fin, rgb(.10, .32, .78), ease(.24, .1, d) * .7); q = ease(.94, .99, X); k.fin = mixc(k.fin, rgb(.50, .46, .30), q * .8); k.fin = mixc(k.fin, rgb(.42, .22, .46), ease(.94, 1, Y) * .5); parts = []; r = np.random.default_rng(3)
    for i in range(5): a = 2 * math.pi * i / 5 + .10 * r.normal(); b = a + .28 * r.normal(); d = np.array([math.cos(a), 0, math.sin(a)]); e = np.array([math.cos(b), 0, math.sin(b)]); parts.append(Sweep(np.array([d * .004 + [0, .013, 0], d * .05 + [0, .014, 0], d * .085 + e * .015 + [0, .012, 0], d * .09 + e * .058 + [0, .011, 0]]), np.array([.0200, .0165, .0145, .0135, .0110]), np.array([.0165, .0140, .0125, .0115, .0095]), uv=fin_uv, k=.014, n=16))
    m = Mesh(); fuse(m, "seastar", parts, .0024, 5000, FINE, relax=2); return m, k, (1, .3, .1)


@kind
def urchin():  # Diadema setosum
    m = Mesh(); revolve(m, np.array([(.001, .055), (.03, .05), (.045, .025), (.03, 0), (.001, -.004)]), 20, None, 0, 0.0); r = np.random.default_rng(1)
    for i in some(150): z = 1 - 1.55 * (i + .5) / len(some(150)); a = 2.39996 * i; d = np.array([math.sqrt(1 - z * z) * math.cos(a), z, math.sqrt(1 - z * z) * math.sin(a)]); l = .09 + .11 * r.random(); tube(m, [d * .04 + [0, .025, 0], d * (.04 + l) + [0, .025, 0]], np.array([.0016, .0003]) * thick(), 4, flex=[0, .4], cap=False)
    k = Skin((.016, .012, .018), (.022, .016, .026), (.012, .010, .014), gloss=.6, deep=.004).warts(48, 26, .6, .42, .5).put(ease(.05, .02, np.abs(np.mod(S * 5, 1) - .5)) * (V < .6) * ease(.05, .02, np.abs(np.mod(V * 14, 1) - .5) - .2), (.10, .25, .75), .8); k.limb((.030, .022, .036), (.016, .012, .020), rings=60, high=.4, k=.5, thin=.05, gloss=.8); k.fin = mixc(k.fin, rgb(.16, .13, .15), (.5 + .5 * np.cos(Y * 44))**6 * .5); return m, k, (1, .5, .25)


@kind
def barrelsponge():  # Xestospongia muta
    m = Mesh(); a = np.linspace(0, 2 * math.pi, 121); prof = np.array([(.30, 0), (.42, .25), (.50, .55), (.47, .85), (.40, 1.0), (.33, .98), (.30, .8), (.24, .4), (.001, .3)]); s = np.linspace(0, 1, 34); r, y = (np.interp(s, np.linspace(0, 1, len(prof)), prof[:, i]) for i in (0, 1)); rib = 1 + (.10 * np.abs(np.sin(a * 11 + .8 * np.sin(a * 3)))[None] + .03 * np.sin(a * 37)[None]) * ease(.62, .4, s)[:, None]; u = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(np.stack([r[:, None] * np.cos(a)[None] * rib, y[:, None] + .02 * np.sin(a * 4)[None] * y[:, None], r[:, None] * np.sin(a)[None] * rib], -1), np.stack(np.broadcast_arrays((.004 + .992 * u)[None], (4 + 246 * s)[:, None] * Q / H), -1)); k = Skin((.33, .14, .105), (.38, .17, .12), (.07, .04, .035), (.4, .62), gloss=.12, rough=.3, deep=.045).blotch(16, 9, (.22, .085, .075), .48, .68, .6).blotch(40, 24, (.52, .30, .22), .56, .72, .5).grain(26, 14, .5, .2).grain(90, 50, .35, .25).specks(120, 60, (.08, .03, .028), .3, .8, share=.6).warts(60, 24, .3, .4, .2, share=.6); return m, k, (1, .3, .08)


@kind
def seapen():  # Umbellula, the deep sea pen
    k = Skin((.70, .42, .30), (.72, .45, .32), (.70, .42, .30), gloss=.4, deep=.002); k.limb((.62, .30, .20), (.86, .60, .46), rings=16, high=.25, k=.10, thin=.8, gloss=.6, warts=70); m = Mesh(); s = np.linspace(0, 1, 24); st = np.stack([.10 * np.sin(s * 2.2), .95 * s, .03 * np.sin(s * 4)], -1); tube(m, st, np.interp(s, [0, .06, .2, 1], [.012, .012, .0045, .0035]), 6, flex=[0, .5]); e = st[-1]; t = np.linspace(0, 1, 8)
    for i in range(16): a = 2.4 * i; d = np.array([math.cos(a), .25 + .5 * ((i * 7) % 5) / 5, math.sin(a)]) * (.05 + .003 * i); q = e + d[None] * t[:, None] - np.stack([0 * t, .03 * t**2, 0 * t], -1); tube(m, q, np.interp(t, [0, .8, 1], [.004, .008, .006]), 6, flex=[.5, .7]); 
    for i in range(16):
        a = 2.4 * i; d = np.array([math.cos(a), .25 + .5 * ((i * 7) % 5) / 5, math.sin(a)]) * (.05 + .003 * i); c = e + d - [0, .03, 0]
        for j in range(8): b = 2 * math.pi * j / 8; w = d / np.linalg.norm(d); x = np.cross(w, [0, 1, 0]); x /= np.linalg.norm(x); y = np.cross(w, x); tube(m, c + w[None] * (.035 * t)[:, None] + (math.cos(b) * x + math.sin(b) * y)[None] * (.028 * np.sin(t * 1.6))[:, None], np.linspace(.0024, .0007, 8), 4, flex=[.7, 1], cap=False)
    return m, k, (1, .3, .08)


@kind
def smoker():  # a chimney of sulphides at a hot vent
    m = Mesh(); r = np.random.default_rng(2); t = np.linspace(0, 1, 12)
    for x, z, h, w, l in ((0, 0, 4.6, .55, .1), (.75, .2, 3.1, .42, -.1), (-.6, .45, 2.3, .40, .15), (.15, -.7, 1.7, .36, 0), (-.35, -.45, 3.4, .30, -.12), (1.2, -.35, 1.0, .33, .1)): tube(m, np.stack([x + l * t * h * .3 + .06 * np.sin(t * 9), -.5 + (h + .5) * t, z + .07 * np.cos(t * 7)], -1), np.interp(t, [0, .12, .5, .92, 1], [w * 2.0, w * 1.25, w * .9, w * .7, w * .5]) * (1 + .13 * np.sin(t * 25)), 14)
    for i in range(26): a = 2.4 * i; d = .4 + 1.1 * r.random(); c = np.array([math.cos(a) * d, .1 * r.random() - .15, math.sin(a) * d]); q = .20 + .25 * r.random(); tube(m, [c - [0, q, 0], c, c + [.05, q * .9, .04]], [q, q * .9, q * .2], 8)
    v, f = rough(m, (.16, .05), (.55, .10), .050, .45); k = Skin((.075, .066, .060), (.10, .088, .078), (.075, .066, .060), gloss=.2, rough=.5, deep=.05); k.blotch(9, 12, (.17, .10, .055), .56, .74, .6).blotch(20, 26, (.34, .32, .28), .62, .76, .45).blotch(30, 40, (.22, .18, .10), .66, .78, .5, seed=3).grain(16, 22, .6, .35).grain(60, 80, .45, .35).warts(60, 80, .3, .4, .3, share=.6); return stony(v, f, k, (4, 1.1)), k, (1, .3, .08)


def frond(k, young=(.16, .095, .008), ripe=(.36, .225, .020), old_=(.055, .036, .008), moss=(.36, .33, .24)):
    """The panel of the fins as a blade of Macrocystis: x from its float to the tip, y across. No middle rib: ridges and hollows run lengthwise, meet and part again."""
    n = H - BODY; run = lambda fx, fy, q: 1 - np.abs(2 * noise(W, n, fx, fy, k.seed + q, 4) - 1)
    ridge = ease(.72, .98, run(9, 11, 300)); small = ease(.70, .98, run(22, 26, 301)); broad = noise(W, n, 5, 5, k.seed + 302, 3); r = np.clip(.42 + .34 * ridge + .16 * small + .22 * (broad - .5), 0, 1)
    old = ease(.60, .74, noise(W, n, 16, 9, k.seed + 303, 4) + .20 * ease(.75, 1, X)); crust = ease(.24, .15, cells(W, n, 70, 16, k.seed + 304)[0]) * ease(.60, .68, noise(W, n, 8, 5, k.seed + 305, 2))      # moss animals in small pale discs
    c = mixc(np.broadcast_to(rgb(*young), (n, W, 3)), rgb(*ripe), np.clip(.25 + .9 * (r - .35) + .5 * (broad - .5) + .25 * X, 0, 1)); c = mixc(c, rgb(*old_), old * .6); c = mixc(c, rgb(*moss), crust * .55)
    k.fin = c * (1 + .22 * (noise(W, n, 120, 40, 7, 2) - .5))[..., None]; k.fr = r + .05 * crust; k.fg = .62 - .25 * old - .3 * crust; k.ft = np.clip(.95 - .35 * (r - .3) - .5 * old - .5 * crust, 0, 1); return k


def kelp_form(near):  # the same plant twice: `near` for a camera among its blades, the other for all distances past that
    m = Mesh(); H1 = 14.0; r = np.random.default_rng(3); s = np.linspace(0, 1, 90 if near else 40); nt, ne, na = (25, 7, 8) if near else (9, 5, 5); stalk = lambda a, b: along(a * .5, b)
    for g in range(3):
        a = 2.1 * g; st = np.stack([.10 * math.cos(a) + .5 * s * math.cos(a) + .15 * np.sin(s * 9 + g), H1 * (1 - .12 * g) * s, .10 * math.sin(a) + .5 * s * math.sin(a) + .15 * np.cos(s * 8 + g)], -1); tube(m, st, .0065 * (1.25 - .5 * s), 10 if near else 5, stalk, flex=[0, 1])
        for i in range(46):
            u = .05 + .94 * i / 46; c = np.array([np.interp(u, s, st[:, j]) for j in range(3)]); b = 2.4 * i + g; l = .45 + .35 * r.random(); wide = (.055 + .035 * r.random()) * (.8 + .4 * l); f = r.random(6) * 6.283; d = np.array([math.cos(b), .45 + .35 * math.sin(f[5]), math.sin(b)]); d /= np.linalg.norm(d)
            # A short stalk, the float as a smooth pear, and the blade that grows out of its end.
            q = np.linspace(0, 1, 9 if near else 6); body_ = np.interp(q, [0, .16, .28, .42, .58, .74, .88, 1], [.0024, .0024, .0062, .0125, .0145, .0115, .0055, .003]); long = .085; tube(m, c + d * (q * long)[:, None], body_, na, lambda a, b: along(.55 + a * .4, b), flex=[u, u], cap=False)
            t = np.linspace(0, 1, nt); e = np.linspace(-1, 1, ne); w = wide * np.interp(t, [0, .05, .14, .30, .50, .70, .86, .95, 1], [.05, .30, .66, .94, 1, .84, .52, .24, .02]); drop = .34 + .20 * math.sin(f[0]); path = c + d * (long * .97 + l * t)[:, None]; path[:, 1] -= drop * l * t**2; side = np.array([-math.sin(b), 0, math.cos(b)]); path += side * (.05 * l * np.sin(t * 3.4 + f[1]) * t)[:, None]
            ahead = np.gradient(path, axis=0); ahead /= np.linalg.norm(ahead, axis=1)[:, None]; turn = .35 * math.sin(f[2]) + .55 * np.sin(t * 2.6 + f[3]) * t; x0 = side - ahead * (ahead @ side)[:, None]; x0 /= np.linalg.norm(x0, axis=1)[:, None]; z0 = np.cross(ahead, x0); x = x0 * np.cos(turn)[:, None] + z0 * np.sin(turn)[:, None]; z = np.cross(ahead, x)
            # Folds: the blade is a shallow trough, and its rims are longer than its middle, so they go up and down, each in its own time.
            T, E = np.meshgrid(t, e, indexing="ij"); rim = np.abs(E)**2.2; own = np.where(E > 0, f[4], f[5]); lift = w[:, None] * (.20 * E**2 - .06) + ease(.02, .25, T) * ease(1.02, .8, T) * wide * rim * (.22 * np.sin(T * l * 24 + own) + .08 * np.sin(T * l * 43 + 2 * own)) + .06 * w[:, None] * np.sin(E * 5 + T * 7 + f[1])
            m.grid(path[:, None] + x[:, None] * (w[:, None] * E)[..., None] + z[:, None] * lift[..., None], fin_uv(T, (E + 1) / 2), np.broadcast_to(u + .10 * T, T.shape), 7)
    return m


@kind
def kelp():  # stands in until Terra grows it: Macrocystis pyrifera, stalks with blades and floats. Kind 7: a blade, its toothed edge is cut in the shader
    canvas(3); k = Skin((.17, .105, .010), (.23, .145, .015), (.32, .21, .022), turn=(.4, .8), gloss=.62, deep=.0045, rough=.05, thin=.45); frond(k); return kelp_form(False), k, (kelp_form(True), 1, .3, .08)


@kind
def seagrass():  # stands in until Terra grows it: Posidonia oceanica
    k = Skin((.05, .09, .02), (.05, .09, .02), (.05, .09, .02), deep=.0006); k.leaf((.045, .095, .018), (.11, .13, .035), (.20, .13, .06), ribs=7, wavy=0); m = Mesh(); r = np.random.default_rng(1); t = np.concatenate([np.linspace(-.2, .93, 16), [.965, .988, 1]]); g = np.maximum(t, 0); wide = .0048 * np.sqrt(np.clip(1 - np.clip((g - .93) / .072, 0, 1)**2, .02, 1)); n = len(t)  # a leaf ends round; below 0: roots in the sand, y = 0 is the bed
    for s in range(9):  # shoots, five or six leaves from one sheath each: a leaf alone in the sand looks cut off
        a = 2.4 * s; o = .32 * math.sqrt((s + .3) / 9); at = np.array([o * math.cos(a), o * math.sin(a)]) + r.normal(0, .02, 2); w = r.random() * 6.28
        for q in range(5 + s % 2):
            l = .45 + .35 * r.random(); b = w + r.normal(0, .35); lean = r.normal(0, .22, 2); side = (q - 2.3) * .0035; f = np.array([-math.sin(w), math.cos(w)]) * side; out = 1 + 5 * np.minimum(g, .3)
            c = np.stack([at[0] + f[0] * out + lean[0] * l * g**2, l * t * (1 - .12 * g), at[1] + f[1] * out + lean[1] * l * g**2], -1); own = 6.283 * (.618 * (6 * s + q) % 1); turn = b + .9 * g * np.sin(own + 2.2 * g); x = np.stack([np.cos(turn), 0 * g, np.sin(turn)], -1); z = np.stack([-np.sin(turn), 0 * g, np.cos(turn)], -1)
            c += z * (.018 * g * np.sin(own + 5 * g))[:, None]; e = np.array([-1., 0, 1]); p = c[:, None] + x[:, None] * (wide[:, None] * e)[..., None] + z[:, None] * (.0011 * (1 - e**2) + 0 * wide[:, None])[..., None]      # a shallow trough that turns on its way up
            m.grid(p, fin_uv(*np.broadcast_arrays((e[None] + 1) / 2, g[:, None])), np.broadcast_to(g[:, None], (n, 3)), 2)
        h = np.array([-.18, -.02, .025, .055, .075]); e = np.array([.010, .013, .011, .008, .005]); u = np.linspace(0, 2 * math.pi, 7)  # the brown sheath of old leaf bases, half in the sand
        p = np.stack([at[0] + e[:, None] * np.cos(u), np.repeat(h[:, None], 7, 1), at[1] + e[:, None] * np.sin(u)], -1); m.grid(p, fin_uv(*np.broadcast_arrays((u / 6.2832)[None], np.linspace(1, .93, 5)[:, None])), np.zeros((5, 7)), 2)
    return m, k, (1, .4, .12)


# ----- bodies the model of a planet asks for -----
# GENESIS gives a computed swimmer its plan, length, height, width and colours. These are the plans at a length of one metre: the
# viewer stretches them to the numbers and mixes the skin: red is the share of the body's colour, green of its second colour, blue
# what stays grey (eyes, the inside of a mouth).
def plan_skin(gloss=.5, seed=1): k = Skin((.80, .0, .0), (.62, .26, .0), (.16, .74, .03), (.30, .60), gloss=gloss, seed=seed, rough=.14); k.iris = rgb(.10, .55, .02); k.pupil = .50; return k


@kind
def plan_finned():  # two pairs of side fins, one on the back, one tail
    k = plan_skin(.65); k.deep = .006; k.put(ease(.62, .30, cells(W, BODY, 30, 13, 21)[0]) * ease(.52, .25, V) * ease(.18, .30, S), (.30, .02, .0), .55).specks(80, 34, (.10, .60, .30), .3, .5, ease(.8, .5, V), .4); k.scales(72, 34, .26, .22, .34, .30).grain(150, 80, .06, .06).mouth(.06, .60, .4, .8, .011, .5).gill(.225, .6, 1, .25, .82, bend=.04).line(.40, .06, .35); k.fins((.52, .20, .0), (.20, .70, .02), rays=26, k=.45, thin=.75)
    m, k, l = fish(1.0, [(0, .0), (.05, .050), (.16, .108), (.32, .135), (.55, .115), (.80, .055), (.95, .030), (1, .030)], [(0, -.02), (.05, -.052), (.16, -.095), (.32, -.115), (.55, -.10), (.80, -.05), (.95, -.030), (1, -.030)], [(0, .012), (.06, .045), (.18, .080), (.34, .090), (.6, .066), (.85, .024), (1, .010)], k, (.115, .36, .0215), [(.30, .66, [.04, .105, .085, .05, .015], .7, 11, .5)], [(.62, .82, [.04, .075, .05, .01], .7)], (.21, .155, .62, 1), (.26, .60, .20, .10, .18), None)
    for z in (1, -1): fan(m, np.array([-.03, -.092, z * .035]), z, .14, .07, (-18, -58), .38, .4, 14, 7)
    return m, k, l


@kind
def plan_tentacled():  # a soft body with eight arms below the head: it stands upright and lives by its arms
    k = plan_skin(.6, 4); k.deep = .006; k.thin[:] = .35; k.put(ease(.46, .72, noise(W, BODY, 34, 20, 3, 5)), (.22, .72, .0), .75).put(ease(.16, .04, cells(W, BODY, 60, 30, 5)[0]), (.95, .0, .0), .45).specks(140, 80, (.98, .06, .0), .28, .7, share=.6).warts(40, 26, .35, .34, .10, share=.45).grain(60, 40, .16, .10); k.limb((.60, .22, .0), (.16, .74, .02), rings=0, high=.25, k=.16, thin=.4, gloss=.55, warts=36).suckers(26, (.12, .40, .22), True, .6, .93); k.iris = rgb(.10, .55, .02); k.pupil = .5; k.slit = (1.2, .42); m = Mesh(); R = .165
    parts = [Sweep(np.array([[-.30, 3.30, 0], [-.22, 2.6, 0], [-.10, 1.7, 0], [0, .85, 0], [.02, .35, 0], [0, -.12, 0]]) * R, np.array([.42, .82, 1.0, .98, .80, .64, .66, .72, .60]) * R, up=(1, 0, 0), uv=upright, k=.3 * R, n=24, axis=(0, -1, 0)), Sweep(np.array([[.42, .55, .30], [.70, .30, .34], [.86, .02, .34]]) * R, np.array([.22, .17, .13]) * R, k=.18 * R, n=6)]
    for z in (1, -1): parts.append(Sweep(np.array([[.20, .50, z * .46], [.28, .56, z * .58]]) * R, .27 * R, k=.2 * R, n=3)); eye_on(m, np.array([.28, .56, z * .58]) * R, .27 * R, .215 * R, (.35, .10, z))
    arms(m, 8, 3.1 * R, .20 * R, .50 * R, -.05 * R, .42, .30, .55, seed=4, hang=.86, grown=parts, tip=.14); fuse(m, "plan_tentacled", parts, .034 * R, 11000, FINE); return m, k, (1, .3, .08)


@kind
def plan_radial():  # a bell with a ring of tentacles; the height is that of the bell, the size is its width
    k = bell((.50, .26, .06), (.62, .20, .05), (.30, .56, .08), .006); k.iris = rgb(.10, .55, .02); f = .5 + .5 * np.cos(S * 2 * math.pi * 16); k.put(ease(.35, 0, f) * ease(.22, .42, V), (.95, .02, .0), .6).press(ease(.3, 0, f) * ease(.24, .42, V), -.4).put(ease(.16, .02, V), (.10, .80, .06), .6).put(ease(.10, .02, np.abs(np.mod(S * 48 + .2 * np.sin(V * 50), 1) - .5)) * ease(.2, .35, V), (.20, .70, .10), .4).specks(110, 60, (.95, .06, .0), .3, .7, share=.5); k.fins((.45, .42, .06), (.70, .22, .04), rays=5, k=.2, thin=.9)
    return jelly(.5, [(.001, .62), (.22, .60), (.48, .52), (.74, .35), (.92, .12), (1, -.05), (.95, -.10), (.84, .02), (.62, .20), (.34, .32), (.05, .36)], k, 80, 16, (4, 1.0, .13, -.24), (24, 2.2, .022, -.06, .965), 16, .02)


@kind
def plan_flippered():  # breathes air: a long body, four flippers, a head on a short neck
    canvas(2.5); k = plan_skin(.7, 6); k.deep = .005; k.put(ease(.62, .30, noise(W, BODY, 26, 16, 12, 5)) * ease(.60, .35, V), (.95, .0, .0), .5).specks(90, 50, (.98, .04, .0), .32, .6, ease(.8, .5, V), .5).grain(60, 34, .18, .10).grain(240, 130, .12, .10).scars(40, (.30, .30, .22), .03, .0010, .5, .1, .95, 0, .8).mouth(.055, .60, .5, .7, .010).nostril(.012, .30, .004); k.press(.5 + .5 * np.cos(S * 150) * ease(.12, .16, S) * ease(.27, .22, S) - .5, .15); k.limb((.62, .16, .0), (.80, .04, .0), rings=0, high=.25, k=.18, thin=.05, gloss=.6); k.fr += .15 * np.cos(X * 40) * ease(.3, .8, Y); k.iris = rgb(.02, .10, .03); k.pupil = .5; m = Mesh()
    top, bot, wid = [(0, .004), (.03, .036), (.10, .066), (.17, .064), (.23, .066), (.36, .118), (.52, .128), (.74, .080), (.92, .026), (1, .008)], [(0, -.012), (.03, -.040), (.10, -.054), (.17, -.056), (.23, -.070), (.36, -.112), (.52, -.118), (.74, -.072), (.92, -.024), (1, -.008)], [(0, .008), (.03, .030), (.10, .058), (.17, .056), (.23, .064), (.36, .108), (.52, .116), (.74, .072), (.92, .026), (1, .008)]; parts = [trunk(1, top, bot, wid, k=.03)]; at = body(Mesh(), 1.0, top, bot, wid, 1.0, 60, 12); k.socket(.085, .30, .0165, .3, .18)
    for z in (1, -1):
        c = at(.085, .30 * math.pi); c[2] = abs(c[2]) * z * .97; ball(m, c, .0170, eye_uv, 3, 16, (.25, .15, z), .6)
        for x, l, w, sw in ((.17, .34, .085, .16), (-.20, .24, .070, .16)): u = np.linspace(0, 1, 7); q = np.stack([x - sw * u**1.5, -.045 - .035 * u, z * (.060 + (l + .02) * u)], -1); parts.append(Sweep(q, w * np.array([.55, .62, .66, .60, .46, .30, .10]), np.array([.024, .019, .015, .012, .010, .009, .008]), up=(0, 1, 0), uv=lambda a, b: fin_uv(.05 + .85 * a, b), flex=(0, 1), kind=1, k=.03, n=16))
    fuse(m, "plan_flippered", parts, .0072, 9000, FINE, relax=2); return m, k, (1, .25, .06)


@kind
def plan_frond():  # a water plant of fronds, one metre tall
    k = plan_skin(); k.deep = .002; k.leaf((.80, .10, .0), (.95, .16, .0), (.30, .30, .0)); m = Mesh(); r = np.random.default_rng(3); s = np.linspace(0, 1, 30)
    for g in range(5):
        a = 1.257 * g; h = 1 - .09 * g; st = np.stack([(.012 + .10 * s**1.5) * math.cos(a) + .012 * np.sin(s * 8 + g), h * s, (.012 + .10 * s**1.5) * math.sin(a) + .012 * np.cos(s * 7 + g)], -1); tube(m, st, np.interp(s, [0, 1], [.0045, .0012]), 5, uvf=None, flex=[0, 1])
        for i in range(34): u = .06 + .93 * i / 34; c = np.array([np.interp(u, s, st[:, j]) for j in range(3)]); b = 2.4 * i + g; d = np.array([math.cos(b), .55, math.sin(b)]); l = (.10 + .05 * r.random()) * (1.15 - .6 * u); t = np.linspace(0, 1, 7); w = .16 * l * np.sin(np.clip(t * .93 + .07, 0, 1) * math.pi)**.7; x = np.array([-math.sin(b), .2, math.cos(b)]); q = c + d[None] * (l * t)[:, None] - np.stack([0 * t, .35 * l * t**2, 0 * t], -1); e = np.linspace(-1, 1, 4); p = q[:, None] + x * (w[:, None] * e[None])[..., None] + np.array([0, 1, 0]) * (.05 * l * np.sin(t * 14)[:, None] * e[None])[..., None]; m.grid(p, fin_uv(*np.broadcast_arrays(np.abs(e)[None], t[:, None])), np.broadcast_to(u + 0 * t[:, None], (7, 4)), 2)
    return m, k, (1, .3, .08)


@kind
def plan_tall():  # fronds of a plant taller than three metres: its leaves do not grow with it. 14 metres, like the kelp
    canvas(3); k = plan_skin(); k.deep = .0045; frond(k, (.72, .08, .0), (.97, .16, .0), (.30, .22, .0), (.60, .30, .12)); return kelp_form(False), k, (kelp_form(True), 1, .3, .08)


@kind
def plan_tuft():  # a tuft of narrow blades, one metre tall
    k = plan_skin(); k.deep = .0012; k.leaf((.80, .08, .0), (.92, .20, .0), (.35, .40, .02), ribs=7, wavy=0); m = Mesh(); r = np.random.default_rng(1); t = np.linspace(0, 1, 9)
    for i in range(40): a = 2.4 * i; d = .10 * math.sqrt(i / 40); l = .72 + .30 * r.random(); b = r.random() * 6.28; out = .10 + .22 * r.random(); c = np.stack([(d + out * l * t**1.8) * math.cos(a), l * t * (1 - .16 * t), (d + out * l * t**1.8) * math.sin(a)], -1); x = np.array([math.cos(b), 0, math.sin(b)]) * .0085; p = np.stack([c - x * (1 - .8 * t**4)[:, None], c + x * (1 - .8 * t**4)[:, None]], 1); m.grid(p, fin_uv(*np.broadcast_arrays(np.array([0, 1.])[None], t[:, None])), np.broadcast_to(t[:, None], (9, 2)), 2)
    return m, k, (1, .4, .12)


REMESHED = ("staghorn", "tablecoral", "smoker")  # one skin without rows: Blender thins it out
if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[2:] or KINDS:
        FINE = 1.0; canvas(2); m, skin, levels = KINDS[name]()
        if name not in REMESHED:
            levels = [x for x in levels if isinstance(x, Mesh)] + [m]      # a model for the nearest metres comes before the rest
            for FINE in (.5, .25): levels.append(KINDS[name]()[0])
            FINE = 1.0
        save(out, name, m, skin, levels)
