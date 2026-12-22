"""Life of the seas for the way under water (examples/atlas/sea-life.js), modelled in Blender: Earth's kinds and, for
computed planets, the body plans of the model (names plan_*).

    python3 tools/blender/sea.py examples/atlas/sea [name ...]      # needs the packages bpy, numpy, pillow; about 2 minutes

Every kind becomes NAME.bin (zlib) and NAME.webp. Metres, nose at +x, y up, sizes of a grown animal.
NAME.bin: uint32 levels; for each level uint32 vertices, indices; float32 half size of the box; then per level the
vertices, 16 bytes each (int16 x 3 place / half size, int16 flex; int8 x 3 normal, uint8 part; uint16 x 2 uv), and uint16
indices, padded to 4. Parts: 0 body, 1 side fin, 2 arm or tentacle, 3 eye, 4 light organ, 5 clear jelly, 6 thin fin.
NAME.webp: 512 x 384. Above, the side of the body from nose to tail, back to belly; below left the fins, below right the
eye and the light organ. Alpha is the gloss. Colours are square roots of the reflectance.
Shapes and colours were drawn after descriptions of the species; nothing is copied from other models.
"""
import math, struct, sys, zlib
from pathlib import Path
import numpy as np
import bpy
from PIL import Image

W, H, BODY = 512, 384, 256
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


def fin_uv(a, b): return np.stack([.01 + .72 * a, (BODY + 4 + (H - BODY - 8) * b) / H], -1)
def eye_uv(a, b): return np.stack([.76 + .22 * a, (BODY + 4 + 58 * b) / H], -1)
def glow_uv(a, b): return np.stack([.76 + .22 * a, (BODY + 70 + 50 * b) / H], -1)


def body(m, L, top, bot, wid, square=1.0, ns=64, na=28, y0=None, flex=0.0):
    """A body between a back line and a belly line (shares of the length against s, nose 0, tail root 1)."""
    s = (1 - np.cos(np.linspace(0, 1, ns) * math.pi)) / 2 * .35 + np.linspace(0, 1, ns) * .65; a = np.linspace(0, 2 * math.pi, na, endpoint=False)
    soft = lambda c: sum(curve(c, np.clip(s + d * np.minimum(1, s * 12), 0, 1)) for d in (-.045, -.03, -.015, 0, .015, .03, .045)) / 7; t, b, w = soft(top), soft(bot), soft(wid); q = np.clip(s / .028, 0, 1); q = np.maximum(np.sqrt(1 - (1 - q)**2), .12); m0 = (t + b) / 2; t, b, w = m0 + (t - m0) * q, m0 + (b - m0) * q, w * q; mid = (t + b) / 2; c, z = np.cos(a), np.sin(a)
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


S, V = np.meshgrid((np.arange(W) + .5) / W, (np.arange(BODY) + .5) / BODY)  # along the body, from back to belly
ease = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
rgb = lambda *c: np.array(c, float)


def mixc(a, b, k): return a * (1 - k[..., None]) + b * k[..., None]


class Skin:
    def __init__(self, back, side, belly, turn=(.28, .62), gloss=.45, seed=1, rough=.10):
        k = V + (noise(W, BODY, 8, 5, seed) - .5) * .16; c = mixc(mixc(np.broadcast_to(rgb(*back), (BODY, W, 3)), rgb(*side), ease(turn[0] - .16, turn[0] + .1, k)), rgb(*belly), ease(turn[1] - .12, turn[1] + .14, k))
        self.c = c * (1 + rough * (noise(W, BODY, 60, 30, seed + 1)[..., None] - .5) * 2); self.g = np.full((BODY, W), gloss); self.fin = np.broadcast_to(rgb(*side) * .8, (H - BODY, W, 3)).copy(); self.fg = np.full((H - BODY, W), gloss * .5); self.iris = rgb(.55, .50, .35); self.pupil = .52; self.glow = rgb(.2, .6, 1.); self.rays = 34

    def scales(self, fx=70, fy=34, k=.22, start=.2):
        x = S * fx; row = np.floor(V * fy); u = x + (row % 2) * .5; f = u - np.floor(u) - .5; g = V * fy - row; d = np.hypot(f * 1.1, (g - .5)); e = ease(.62, .30, d) * .6 + .4 * ease(-.5, .5, f); m = ease(start, start + .06, S); self.c *= (1 - k * m * (1 - e))[..., None]; self.g *= 1 - .5 * m * (1 - e); return self

    def put(self, mask, col, k=1.0): self.c = mixc(self.c, rgb(*col), np.clip(mask, 0, 1) * k); return self

    def gill(self, s=.23, depth=.55, slits=1, v0=.35, v1=.78, gap=.022, bend=.05):
        for i in range(slits):
            x = s + i * gap + bend * np.sin(np.clip((V - v0) / (v1 - v0), 0, 1) * math.pi); d = np.abs(S - x); m = ease(.006, .001, d) * ease(v0 - .02, v0 + .03, V) * ease(v1 + .02, v1 - .03, V); self.c *= (1 - depth * m)[..., None]
        return self

    def mouth(self, s1=.07, v=.60, slope=.6, depth=.75, w=.012):
        d = np.abs(V - (v + (S - s1 * .5) * slope)); self.c *= (1 - depth * ease(w, w * .2, d) * ease(s1, s1 * .8, S))[..., None]; return self

    def line(self, v=.36, drop=.12, k=.3):
        y = v + drop * ease(.25, .6, S); self.c *= (1 - k * ease(.012, .003, np.abs(V - y)) * ease(.22, .27, S))[..., None]; return self

    def fins(self, a, b=None, edge=None, rays=34, k=.35, gloss=.2):
        x, y = np.meshgrid((np.arange(W) + .5) / W / .74, (np.arange(H - BODY) + .5) / (H - BODY)); c = mixc(np.broadcast_to(rgb(*a), (H - BODY, W, 3)), rgb(*(b or a)), ease(.0, 1, y)); r = .5 + .5 * np.cos(x * rays * 2 * math.pi); c = c * (1 - k * ease(.5, .0, r) * ease(0, .2, y))[..., None]
        if edge: c = mixc(c, rgb(*edge), ease(.80, .94, y))
        self.fin = c * (1 + .1 * (noise(W, H - BODY, 40, 12, 5)[..., None] - .5)); self.fg = np.full((H - BODY, W), gloss); return self

    def image(self):
        out = np.zeros((H, W, 4)); out[:BODY, :, :3] = self.c; out[:BODY, :, 3] = self.g; out[BODY:, :, :3] = self.fin; out[BODY:, :, 3] = self.fg
        yy, xx = np.mgrid[0:H - BODY, 0:W]; e = np.hypot((xx / W - .87) / .11, (yy - 33) / 29.) * 1.0; m = (yy < 66) & (xx > W * .752); c = mixc(np.broadcast_to(self.iris, (H - BODY, W, 3)) * (.75 + .5 * noise(W, H - BODY, 90, 30, 9))[..., None], rgb(.012, .012, .015), ease(self.pupil + .06, self.pupil, e)); c = mixc(c, rgb(.05, .05, .05), ease(.86, .97, e)); out[BODY:, :, :3][m] = c[m]; out[BODY:, :, 3][m] = .95
        m = (yy >= 66) & (xx > W * .752); out[BODY:, :, :3][m] = self.glow; out[BODY:, :, 3][m] = .9
        return Image.fromarray((np.clip(np.concatenate([np.sqrt(np.clip(out[..., :3], 0, 1)), out[..., 3:]], -1), 0, 1) * 255 + .5).astype(np.uint8), "RGBA")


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
        key = np.stack([lv_, np.round(luv[:, 0] * 4096), np.round(luv[:, 1] * 4096)], 1).astype(np.int64); uq, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1); vi = lv_[first]; ix = inv[tri]; co, no = co.reshape(-1, 3)[vi], no.reshape(-1, 3)[vi]
        if len(vi) > 65535: raise SystemExit(name + ": too many vertices")
        # the order the vertex cache likes: as the faces use them
        rec = np.zeros(len(vi), dtype=[("p", "<i2", 3), ("f", "<i2"), ("n", "i1", 3), ("k", "u1"), ("t", "<u2", 2)]); rec["p"] = np.round(co / half * 32767); rec["f"] = np.round(np.clip(fl[vi], -1, 1) * 32767); rec["n"] = np.round(no * 127); rec["k"] = np.round(kd[vi]); rec["t"] = np.round(np.clip(luv[first], 0, 1) * 65535)
        blob.append(struct.pack("<IIf", len(vi), len(ix), half)); raw = ix.astype("<u2").tobytes(); data.append(rec.tobytes() + raw + b"\0" * (-len(raw) % 4)); report.append(len(ix) // 3); ev.to_mesh_clear()
    z = zlib.compress(b"".join(blob + data), 9); (out / (name + ".bin")).write_bytes(z); skin.image().save(out / (name + ".webp"), quality=86, method=6, exact=True); print(f"{name:14s} {report} triangles, {len(z) // 1024} + {(out / (name + '.webp')).stat().st_size // 1024} KB", flush=True)


# ---------- kinds ----------
KINDS = {}
def kind(f): KINDS[f.__name__] = f; return f


def fish(L, top, bot, wid, skin, eye=(.11, .36, .022), dorsal=(), anal=(), tail=None, pec=(.27, .62, .16, .07), pelvic=None, square=.92, ns=64, na=28, levels=(1, .2, .05)):
    """eye: s, v, radius; dorsal and anal: (s0, s1, [heights], sweep); tail: (length, spread, fork, stalk); pec: s, v, length, width."""
    m = Mesh(); at = body(m, L, top, bot, wid, square, ns, na); up = lambda s: at(s, 0) - [0, .004 * L, 0]; low = lambda s: at(s, math.pi) + [0, .004 * L, 0]
    for z in (1, -1):
        a = eye[1] * math.pi; c = at(eye[0], a); c[2] = abs(c[2]) * z * .93; ball(m, c, eye[2] * L, eye_uv, 3, 14, (.12, .10, z), .55)
    for line, q, sg in ((up, dorsal, 1), (low, anal, -1)):
        for s0, s1, hs, sweep in q:
            s = np.linspace(s0, s1, 24); h = curve([(i / (len(hs) - 1), x) for i, x in enumerate(hs)], np.linspace(0, 1, 24)); b = np.array([line(x) for x in s]); t = b + np.stack([-h * sweep * L, sg * h * L, 0 * h], -1); sheet(m, b, t, 26, 5)
    if tail:
        l, sp, fork, stalk = tail; e = at(1, 0); f = at(1, math.pi); hh = (e[1] - f[1]) / 2 or .01; mid = (e + f) / 2; n = 27; q = np.linspace(-1, 1, n); b = np.stack([np.full(n, mid[0] + .02 * L), mid[1] + q * hh * stalk, 0 * q], -1); reach = l * (1 - fork + fork * np.abs(q)**1.25); t = np.stack([mid[0] - reach * L, mid[1] + q * sp * L * (.35 + .65 * np.abs(q)**.8), 0 * q], -1); sheet(m, b, t, n, 8, flex=(.3, 1))
    for z in (1, -1):
        if pec:
            s, v, l, w = pec[:4]; dn = pec[4] if len(pec) > 4 else .35; c = at(s, v * math.pi); c[2] = abs(c[2]) * z * .97; b = [c + [0, w * L * .35, 0], c - [0, w * L * .35, 0]]; t = [c + [-l * L * .93, w * L * .7 - l * L * dn * .3, z * l * L * .42], c + [-l * L, -l * L * dn * .6, z * l * L * .46], c + [-l * L * .55, -l * L * dn - w * L * .5, z * l * L * .32]]; sheet(m, b, t, 14, 6, .008 * L, 1, edge=lambda x: .62 + .38 * math.sin(math.pi * x)**.7)
        if pelvic:
            s, l, w = pelvic; c = low(s); c = c + [0, .01 * L, z * .02 * L]; sheet(m, [c + [w * L / 2, 0, 0], c - [w * L / 2, 0, 0]], [c + [-l * L * .5, -l * L * .8, z * l * L * .35], c + [-l * L, -l * L * .45, z * l * L * .3]], 10, 5, 0, 1, edge=lambda x: .60 + .40 * math.sin(math.pi * x)**.7)
    return m, skin, levels


def band(s, w, bend=0.0, soft=.012, v0=-1, v1=2): x = s + bend * (V - .5)**2 * 4; return ease(w / 2 + soft, w / 2 - soft, np.abs(S - x)) * ease(v0 - .03, v0 + .03, V) * ease(v1 + .03, v1 - .03, V)


@kind
def clownfish():
    k = Skin((.62, .17, .02), (.80, .22, .02), (.85, .32, .05), gloss=.35).scales(44, 24, .16).mouth(.06, .62, .4)
    for s, w, b in ((.27, .075, -.02), (.58, .085, .05), (.93, .055, 0)): k.put(band(s, w + .03, b, .008), (.02, .015, .012)).put(band(s, w, b, .008), (.80, .82, .86))
    k.fins((.80, .24, .02), edge=(.015, .012, .01)); k.iris = rgb(.5, .2, .03)
    return fish(.09, [(0, .02), (.06, .10), (.2, .20), (.42, .235), (.7, .16), (.92, .075), (1, .07)], [(0, -.02), (.06, -.09), (.2, -.17), (.42, -.215), (.7, -.15), (.92, -.075), (1, -.07)], [(0, .012), (.08, .05), (.25, .085), (.5, .08), (.8, .04), (1, .015)], k, (.10, .36, .027), [(.26, .92, [.03, .075, .065, .06, .11, .08, .02], .45)], [(.58, .92, [.03, .10, .09, .02], .5)], (.20, .15, -.12, .95), (.27, .58, .17, .13, .1), (.34, .15, .06), levels=(1, .25, .06))


@kind
def bluetang():
    k = Skin((.02, .06, .52), (.025, .09, .62), (.03, .10, .55), gloss=.4).scales(90, 48, .08).mouth(.045, .56, .3)
    x = ease(.05, .0, np.abs(V - (.30 - .12 * np.sin((S - .1) * 3.6))) - .055) * ease(.13, .18, S) * ease(1.02, .98, S); hole = ((S - .50) / .13)**2 + ((V - .36) / .10)**2; y = np.maximum(x, ease(1.7, 1.3, hole) * ease(.35, .42, S)) * ease(.75, 1.0, hole); k.put(y, (.012, .012, .03)); k.put(ease(.93, 1.0, S) * ease(.36, .12, np.abs(V - .5)), (.90, .62, .02)); k.fins((.03, .09, .6), edge=(.01, .012, .03)); k.iris = rgb(.03, .03, .05)
    m, k, l = fish(.24, [(0, .01), (.05, .08), (.18, .19), (.4, .25), (.7, .185), (.93, .055), (1, .05)], [(0, -.02), (.05, -.07), (.18, -.17), (.4, -.235), (.7, -.18), (.93, -.055), (1, -.05)], [(0, .012), (.1, .045), (.3, .07), (.6, .055), (.9, .022), (1, .012)], k, (.12, .27, .020), [(.20, .93, [.02, .055, .065, .065, .06, .02], .3)], [(.42, .93, [.02, .055, .06, .055, .02], .3)], None, (.26, .52, .17, .10, .0), (.32, .09, .03))
    n = m; e = np.linspace(-1, 1, 21); b = np.stack([np.full(21, -.5 * .24 + .003), e * .05 * .24, 0 * e], -1); t = np.stack([-.24 * (.5 + .17 + .035 * np.abs(e)**2), e * .17 * .24, 0 * e], -1); sheet(n, b, t, 21, 6, flex=(.3, 1)); return n, k, l


@kind
def idol():  # Zanclus cornutus
    k = Skin((.75, .68, .30), (.80, .76, .50), (.78, .75, .62), gloss=.35).scales(80, 50, .08).mouth(.03, .56, .2); k.put(band(.25, .20, .06, .012), (.012, .012, .014)).put(band(.77, .15, -.03, .012), (.012, .012, .014)).put(band(.875, .02, -.03, .006), (.75, .78, .85)).put(ease(.90, .92, S), (.012, .012, .014)); k.put(ease(.045, .02, np.hypot((S - .07), (V - .34) * .35)), (.80, .28, .03)); k.fins((.85, .82, .55), rays=26, k=.15)
    m, k, l = fish(.17, [(0, .015), (.08, .045), (.18, .20), (.36, .33), (.7, .24), (.94, .07), (1, .06)], [(0, -.03), (.08, -.05), (.2, -.19), (.4, -.31), (.7, -.23), (.94, -.07), (1, -.06)], [(0, .012), (.1, .04), (.3, .065), (.6, .05), (.9, .022), (1, .012)], k, (.17, .30, .021), [(.42, .93, [.16, .12, .07, .02], .6)], [(.46, .93, [.12, .13, .07, .02], .6)], (.17, .17, .08, 1), (.30, .55, .15, .08, .1), (.36, .12, .03)); L = .17
    a = np.array([[.18 - .02, .30, 0], [.06, .325, 0]]) * L; p = np.linspace(0, 1, 16); t = np.stack([.10 - .95 * p**1.25, .30 + .62 * np.sin(p * 1.9)**.9, 0 * p], -1) * L; q = t + np.stack([-.03 * (1 - p), -.07 * (1 - p) - .004, 0 * p], -1) * L; sheet(m, t, q, 16, 3, flex=(.4, .9)); return m, k, l


@kind
def sergeant():  # Abudefduf saxatilis
    k = Skin((.42, .42, .10), (.42, .50, .48), (.62, .66, .66), (.22, .5), gloss=.55).scales(38, 22, .25).mouth(.05, .54, .3)
    for s in (.27, .43, .59, .75, .91): k.put(band(s, .062, .02, .02, -1, .80), (.018, .02, .025), .95)
    k.fins((.20, .22, .20))
    return fish(.17, [(0, .02), (.06, .10), (.2, .22), (.42, .265), (.7, .18), (.93, .07), (1, .065)], [(0, -.02), (.06, -.09), (.2, -.19), (.42, -.235), (.7, -.17), (.93, -.07), (1, -.065)], [(0, .012), (.1, .05), (.3, .08), (.6, .06), (.9, .022), (1, .012)], k, (.12, .33, .027), [(.26, .90, [.03, .07, .075, .13, .03], .5)], [(.55, .90, [.03, .13, .11, .02], .6)], (.24, .19, .42, 1), (.27, .55, .18, .09, .1), (.34, .16, .04))


@kind
def tuna():  # Thunnus albacares
    k = Skin((.012, .022, .07), (.30, .34, .40), (.70, .72, .72), (.26, .50), gloss=.9, rough=.05).mouth(.09, .60, .5, .6).gill(.27, .5, 1, .25, .82, bend=.035); k.put(ease(.05, .015, np.abs(V - .33)) * ease(.28, .4, S) * ease(.98, .85, S), (.55, .42, .05), .55)
    for i in range(22): k.put(ease(.008, .002, np.abs(S - (.34 + i * .027) - .02 * V)) * ease(.52, .6, V) * ease(.95, .9, V) * (.5 + .5 * (i % 2)), (.92, .93, .92), .35)
    k.fins((.62, .47, .04), (.75, .58, .05), rays=20, k=.2)
    m, k, l = fish(1.45, [(0, .0), (.1, .062), (.3, .115), (.5, .118), (.75, .065), (.94, .016), (1, .014)], [(0, -.012), (.1, -.062), (.3, -.125), (.5, -.122), (.75, -.065), (.94, -.016), (1, -.014)], [(0, .008), (.1, .045), (.3, .082), (.5, .08), (.75, .042), (.93, .022), (1, .012)], k, (.095, .40, .0135), [(.30, .52, [.105, .05, .03, .015], .7), (.55, .63, [.20, .10, .02], 1.1)], [(.60, .67, [.19, .10, .02], 1.15)], (.085, .165, .80, 1), (.30, .50, .27, .05, .12), (.32, .09, .03), 1.0)
    for i in range(9):
        for y, sg in ((0, 1), (math.pi, -1)):
            s = .66 + i * .034; r = curve([(0, 0), (.3, .115), (.5, .118), (.75, .065), (.94, .016), (1, .014)], np.array([s]))[0]; b = np.array([.5 - s, sg * r * .97, 0]) * 1.45; sheet(m, [b, b - [.028, 0, 0]], [b + [-.028, sg * .032, 0], b + [-.034, sg * .026, 0]], 4, 3)
    return m, k, l


def shark(L, back, side, belly, tips=None, slim=1.0, pec=.20, nose=.0):
    k = Skin(back, side, belly, (.34, .56), gloss=.3, rough=.07).gill(.215, .6, 5, .38, .62, .014, .004); k.put(ease(.012, .004, np.abs(V - .80 - (S - .06) * .4)) * ease(.10, .085, S) * ease(.045, .055, S), (.03, .02, .02), .8); k.fins(side, back, tips, rays=5, k=.05, gloss=.25); k.iris = rgb(.20, .21, .19); k.pupil = .42; w = slim
    top = [(0, -.008), (.05, .025 * w), (.18, .066 * w), (.36, .088 * w), (.6, .055 * w), (.85, .022 * w), (1, .017)]; bot = [(0, -.016), (.05, -.028 * w), (.18, -.062 * w), (.36, -.078 * w), (.6, -.05 * w), (.85, -.02 * w), (1, -.017)]; wid = [(0, .012), (.05, .042 * w), (.18, .068 * w), (.36, .075 * w), (.6, .045 * w), (.85, .019), (1, .011)]
    m = Mesh(); at = body(m, L, top, bot, wid, 1.0, 80, 30); X = lambda s: at(s, 0) - [0, .006 * L, 0]; Y = lambda s: at(s, math.pi) + [0, .006 * L, 0]
    for z in (1, -1):
        c = at(.082, 1.30); c[2] = abs(c[2]) * z * .96; ball(m, c, .0072 * L, eye_uv, 3, 12, (.1, 0, z), .6); c = at(.27, 2.05); c[2] = abs(c[2]) * z * .9; w1 = .085 * L; sheet(m, [c + [w1 * .55, 0, 0], c - [w1 * .45, 0, 0]], [c + [-pec * L * .55, -pec * L * .32, z * pec * L * .92], c + [-pec * L * .75, -pec * L * .33, z * pec * L * .95], c + [-pec * L * .52, -pec * L * .10, z * pec * L * .30]], 18, 9, 0, 1, thick=.010 * L); c = at(.62, 2.5); c[2] = abs(c[2]) * z * .9; sheet(m, [c + [.02 * L, 0, 0], c - [.03 * L, 0, 0]], [c + [-.035 * L, -.03 * L, z * .045 * L], c + [-.055 * L, -.02 * L, z * .03 * L]], 8, 4, 0, 1, thick=.004 * L)
    for a, b, h, sw, f in ((.36, .475, .105, .75, X), (.76, .80, .026, 1.0, X), (.755, .80, .030, 1.0, Y)):
        g = 1 if f is X else -1; p, q = f(a), f(b); sheet(m, [p, q], [p + [-h * sw * L, g * h * .97 * L, 0], p + [-h * (sw + .12) * L, g * h * L, 0], q + [-h * .10 * L, g * h * .30 * L, 0], q + [-h * .30 * L, g * h * .05 * L, 0]], 16, 7, thick=.007 * L)
    e = at(1, 0); f = at(1, math.pi); x0 = e[0]; sheet(m, [[x0 + .05 * L, .017 * L, 0], [x0 - .005 * L, 0, 0], [x0 + .035 * L, -.016 * L, 0]], [[x0 - .185 * L, .185 * L, 0], [x0 - .205 * L, .175 * L, 0], [x0 - .175 * L, .150 * L, 0], [x0 - .055 * L, .018 * L, 0], [x0 - .045 * L, -.012 * L, 0], [x0 - .075 * L, -.085 * L, 0], [x0 - .055 * L, -.085 * L, 0]], 30, 9, flex=(.3, 1), thick=.006 * L); return m, k, (1, .22, .05)


@kind
def reefshark(): return shark(1.6, (.12, .115, .10), (.20, .19, .165), (.68, .67, .63), (.05, .05, .05))
@kind
def blueshark(): return shark(2.6, (.012, .035, .13), (.05, .12, .30), (.74, .76, .77), None, .80, .235)


@kind
def sardine():
    k = Skin((.02, .06, .08), (.48, .54, .58), (.74, .77, .78), (.24, .40), gloss=.95).scales(56, 16, .20).gill(.22, .4).mouth(.05, .5, .6)
    for i in range(7): k.put(ease(.016, .006, np.hypot(S - .28 - i * .075, (V - .36) * .28)), (.02, .03, .04), .75)
    k.fins((.30, .33, .30), rays=20)
    return fish(.20, [(0, .01), (.08, .05), (.3, .09), (.55, .085), (.85, .04), (1, .03)], [(0, -.012), (.08, -.055), (.3, -.10), (.55, -.095), (.85, -.04), (1, -.03)], [(0, .008), (.1, .035), (.35, .052), (.65, .042), (.9, .016), (1, .008)], k, (.10, .42, .019), [(.44, .56, [.075, .04, .01], .7)], [(.78, .92, [.022, .015, .01], .5)], (.17, .13, .62, 1), (.25, .78, .11, .035, .2), (.52, .06, .03), 1.0, 40, 20, (1, .25, .08))


@kind
def cod():
    n = noise(W, BODY, 46, 22, 31, 3); k = Skin((.16, .13, .06), (.30, .27, .15), (.66, .64, .56), (.30, .66), gloss=.35).mouth(.085, .62, .5).gill(.27, .35, bend=.04); k.put(ease(.54, .60, n) * ease(.78, .60, V), (.10, .07, .03), .65); y = .30 + .16 * ease(.38, .62, S); k.put(ease(.012, .005, np.abs(V - y)) * ease(.22, .26, S), (.70, .68, .58), .85); k.fins((.17, .14, .07), rays=40)
    m, k, l = fish(.85, [(0, .0), (.06, .045), (.2, .098), (.4, .105), (.7, .055), (.94, .024), (1, .024)], [(0, -.02), (.06, -.055), (.2, -.105), (.4, -.115), (.7, -.055), (.94, -.024), (1, -.024)], [(0, .015), (.08, .05), (.25, .078), (.45, .068), (.75, .032), (1, .011)], k, (.125, .30, .018), [(.31, .45, [.05, .095, .05, .01], .35), (.47, .67, [.055, .065, .035, .01], .35), (.69, .87, [.05, .05, .025, .01], .35)], [(.52, .69, [.045, .055, .03, .01], .35), (.71, .87, [.045, .045, .02, .01], .35)], (.095, .092, .06, 1), (.29, .55, .12, .06, .15), (.24, .07, .025)); tube(m, np.array([[.455, -.052, 0], [.45, -.075, 0], [.438, -.092, 0]]) * .85, [.0025, .0018, .0008], 6, kind=2); return m, k, l


@kind
def hatchetfish():
    k = Skin((.03, .035, .045), (.52, .56, .60), (.60, .64, .68), (.16, .30), gloss=1.0).gill(.33, .4); k.fins((.30, .30, .30), rays=16); k.iris = rgb(.42, .46, .50); k.pupil = .66
    m, k, l = fish(.07, [(0, .05), (.06, .13), (.25, .21), (.45, .19), (.66, .10), (.85, .055), (1, .045)], [(0, .00), (.06, -.10), (.25, -.29), (.42, -.30), (.62, -.12), (.85, -.03), (1, -.03)], [(0, .012), (.1, .05), (.3, .062), (.5, .05), (.7, .028), (1, .012)], k, (.15, .20, .058), [(.42, .60, [.16, .09, .02], .5)], [(.66, .92, [.05, .05, .02], .5)], (.20, .17, .55, 1), (.36, .62, .20, .07, -.3), None, .85, 40, 22, (1, .25, .08))
    for i in range(12):
        s = .20 + .28 * i / 11; y = curve([(0, .0), (.06, -.10), (.25, -.29), (.42, -.30), (.62, -.12)], np.array([s]))[0]
        for z in (1, -1): ball(m, np.array([.5 - s, y * .94, z * .014]) * .07, .0012, glow_uv, 4, 6, (0, -.8, z * .6))
    return m, k, l


@kind
def lanternfish():
    k = Skin((.03, .03, .035), (.22, .24, .26), (.30, .32, .35), (.25, .5), gloss=.85).scales(34, 12, .35).gill(.27, .5).mouth(.13, .60, .35); k.fins((.20, .19, .18), rays=18); k.pupil = .62
    m, k, l = fish(.085, [(0, .02), (.07, .085), (.2, .115), (.5, .095), (.85, .045), (1, .04)], [(0, -.03), (.07, -.09), (.2, -.115), (.5, -.095), (.85, -.045), (1, -.04)], [(0, .02), (.1, .055), (.3, .06), (.6, .04), (1, .01)], k, (.11, .36, .040), [(.44, .62, [.10, .07, .02], .5)], [(.60, .80, [.08, .05, .015], .5)], (.18, .15, .6, 1), (.28, .60, .17, .04, .2), (.42, .08, .03), 1.0, 40, 20, (1, .25, .08))
    for i in range(14):
        s = .24 + .68 * i / 13; y = curve([(0, -.03), (.07, -.09), (.2, -.115), (.5, -.095), (.85, -.045), (1, -.04)], np.array([s]))[0]
        for z in (1, -1): ball(m, np.array([.5 - s, y * (.90 if i % 3 else .45), z * (.018 if i % 3 else curve([(0, .02), (.3, .06), (.6, .04), (1, .012)], np.array([s]))[0] * .92)]) * .085, .0011, glow_uv, 4, 6, (0, -.7, z * .7))
    return m, k, l


@kind
def anglerfish():  # Melanocetus johnsonii, the female
    k = Skin((.018, .014, .012), (.026, .020, .017), (.022, .017, .015), gloss=.35, rough=.5); k.fins((.05, .04, .035), (.09, .075, .065), rays=14, k=.5); k.iris = rgb(.10, .10, .10); k.glow = rgb(.35, .85, 1.); L = .15
    m = Mesh(); at = body(m, L, [(0, .30), (.06, .36), (.2, .40), (.45, .37), (.75, .19), (1, .09)], [(0, .08), (.05, .02), (.2, -.22), (.45, -.30), (.75, -.16), (1, -.07)], [(0, .17), (.08, .25), (.3, .31), (.55, .26), (.8, .11), (1, .03)], k and .95, 50, 32)
    # the lower jaw hangs open below the throat
    s = np.linspace(-1, 1, 25); rim = np.stack([.42 + .16 * (1 - s**2), .02 + .10 * (1 - np.abs(s)**2.5) * .6, .235 * s], -1) * L; deep = np.stack([.24 + .10 * (1 - s**2), -.20 + 0 * s, .16 * s], -1) * L; sheet(m, rim, deep, 25, 8, -.02 * L, 0, (0, 0)); sheet(m, rim * [.985, 1, .97], deep * [1, .85, .8] + [0, .02 * L, 0], 25, 6, 0, 0, (0, 0))
    tooth = lambda c, d, r: tube(m, [c, c + np.array(d) * .55, c + np.array(d)], [r, r * .7, r * .08], 5, lambda a, b: np.stack([.955 + 0 * a, (BODY + 8 + 2 * b) / H], -1), 0, [0, 0])
    r2 = np.random.default_rng(3)
    for i in range(17): q = -.92 + 1.84 * i / 16; c = np.array([.42 + .16 * (1 - q * q), .02 + .06 * (1 - abs(q)**2.5), .235 * q]) * L; h = (.05 + .07 * r2.random()) * L; tooth(c, [-.25 * h, h, -.12 * q * h], .0045 * L)
    for i in range(15): q = -.9 + 1.8 * i / 14; c = np.array([.47 + .035 * (1 - q * q), .115 - .02 * abs(q), .175 * q]) * L; h = (.05 + .075 * r2.random()) * L; tooth(c, [-.2 * h, -h, -.1 * q * h], .0045 * L)
    for z in (1, -1): c = at(.13, 1.0); c[2] = abs(c[2]) * z * .97; ball(m, c, .022 * L, eye_uv, 3, 10, (.3, .3, z), .6); c = at(.55, 1.55); c[2] = abs(c[2]) * z * .95; sheet(m, [c + [0, .06 * L, 0], c - [0, .06 * L, 0]], [c + [-.15 * L, .08 * L, z * .09 * L], c + [-.17 * L, -.07 * L, z * .09 * L]], 12, 5, 0, 1)
    p = np.linspace(0, 1, 14); rod = np.stack([.30 + .30 * p, .38 + .20 * np.sin(p * 2.4), 0 * p], -1) * L; tube(m, rod, np.linspace(.012, .006, 14) * L, 7, flex=[0, .5]); ball(m, rod[-1], .034 * L, glow_uv, 4, 12, (1, 0, 0), 1.0, .5); ball(m, rod[-1], .034 * L, glow_uv, 4, 12, (-1, 0, 0), 1.0, .5)
    e = np.linspace(-1, 1, 17); sheet(m, np.stack([np.full(17, -.47), .01 + e * .07, 0 * e], -1) * L, np.stack([-.47 - .30 * (1 - .15 * e * e), .01 + e * .22, 0 * e], -1) * L, 17, 6, flex=(.3, 1)); sheet(m, [at(.62, 0) - [0, .004, 0], at(.92, 0) - [0, .001, 0]], [at(.62, 0) + [-.07 * L, .11 * L, 0], at(.92, 0) + [-.09 * L, .06 * L, 0]], 14, 5); sheet(m, [at(.78, math.pi) + [0, .003, 0], at(.92, math.pi) + [0, .001, 0]], [at(.78, math.pi) + [-.08 * L, -.08 * L, 0], at(.92, math.pi) + [-.09 * L, -.05 * L, 0]], 8, 4); return m, k, (1, .25, .06)


@kind
def oarfish():
    k = Skin((.45, .48, .52), (.62, .66, .70), (.60, .64, .68), gloss=1.0).mouth(.012, .55, .3); n = noise(W, BODY, 90, 9, 12, 3); k.put(ease(.58, .64, n), (.05, .07, .10), .7); k.fins((.62, .07, .04), (.75, .12, .06), rays=90, k=.35)
    m, k, l = fish(5.0, [(0, .004), (.012, .022), (.05, .032), (.2, .034), (.6, .026), (1, .004)], [(0, -.006), (.012, -.018), (.05, -.030), (.2, -.034), (.6, -.026), (1, -.004)], [(0, .003), (.03, .010), (.2, .011), (.6, .008), (1, .002)], k, (.018, .36, .0052), [(.022, .985, [.012, .020, .021, .020, .015, .004], .3)], (), None, (.05, .55, .02, .012, .2), None, 1.0, 120, 14, (1, .3, .08))
    for i in range(11): x = .478 - i * .0035; t = np.linspace(0, 1, 9); tube(m, np.stack([x - .10 * t**1.6 - i * .004 * t, .02 + (.10 - .004 * i) * np.sin(t * 1.9), .004 * np.sin(t * 5 + i)], -1) * 5, np.linspace(.0011, .0004, 9) * 5, 5)
    for z in (1, -1): t = np.linspace(0, 1, 14); tube(m, np.stack([.455 - .20 * t, -.03 - .07 * t**.7, z * (.008 + .02 * t)], -1) * 5, np.linspace(.0009, .0005, 14) * 5, 5)
    return m, k, l


@kind
def rattail():  # Coryphaenoides armatus
    k = Skin((.075, .065, .06), (.13, .115, .105), (.10, .09, .085), (.3, .7), gloss=.35).scales(80, 26, .30).mouth(.075, .74, .2).gill(.20, .5); k.fins((.05, .043, .04), rays=60); k.iris = rgb(.25, .28, .32); k.pupil = .60
    return fish(.70, [(0, .005), (.04, .04), (.14, .085), (.28, .088), (.5, .045), (.8, .014), (1, .002)], [(0, -.02), (.04, -.045), (.14, -.082), (.28, -.085), (.5, -.045), (.8, -.014), (1, -.002)], [(0, .015), (.05, .05), (.16, .062), (.3, .05), (.6, .016), (1, .002)], k, (.075, .32, .023), [(.21, .30, [.09, .05, .015], .4), (.36, .98, [.006, .012, .012, .004], .3)], [(.27, .98, [.025, .035, .028, .008], .3)], None, (.21, .50, .13, .03, .2), (.23, .09, .015), 1.0, 70, 24)


@kind
def tripodfish():
    k = Skin((.05, .045, .045), (.09, .08, .08), (.07, .065, .06), gloss=.3).scales(60, 14, .3).mouth(.07, .55, .3); k.fins((.30, .27, .25), rays=8, k=.3)
    m, k, l = fish(.33, [(0, .005), (.05, .035), (.2, .055), (.6, .042), (1, .022)], [(0, -.012), (.05, -.035), (.2, -.055), (.6, -.042), (1, -.022)], [(0, .015), (.08, .04), (.25, .048), (.6, .032), (1, .012)], k, (.05, .3, .006), [(.40, .50, [.13, .08, .02], .3)], [(.60, .70, [.08, .05, .02], .3)], (.17, .12, .5, 1), None, None, 1.0, 44, 18, (1, .3, .1)); L = .33; t = np.linspace(0, 1, 16)
    for z in (1, -1):
        tube(m, np.stack([.14 - .22 * t, -.05 - .95 * t, z * (.03 + .30 * t)], -1) * L, np.linspace(.0075, .0022, 16) * L, 6, kind=0, flex=[0, 0])
        for i in range(8): a = -.5 + i * .17; tube(m, np.stack([.20 + .28 * t * math.cos(a), .02 + (.62 * t * math.cos(a * .6)) * .9 + .1 * t, z * (.045 + .30 * t * (.6 + .4 * math.sin(a + 1)))], -1) * L, np.linspace(.003, .0009, 16) * L, 4, flex=[0, .5])
    tube(m, np.stack([-.50 - .05 * t, -.03 - .97 * t, 0 * t], -1) * L, np.linspace(.008, .0022, 16) * L, 6, kind=0, flex=[0, 0]); return m, k, l


@kind
def snailfish():  # Pseudoliparis swirei
    k = Skin((.55, .42, .40), (.66, .50, .47), (.62, .40, .38), gloss=.55, rough=.06).mouth(.04, .62, .3, .4); k.put(ease(.30, .1, np.hypot((S - .28) * 1.6, V - .66)), (.45, .16, .15), .6); k.fins((.66, .54, .52), rays=70, k=.12); k.iris = rgb(.02, .02, .02)
    return fish(.21, [(0, .03), (.05, .085), (.18, .115), (.35, .095), (.7, .045), (1, .008)], [(0, -.04), (.05, -.085), (.18, -.125), (.35, -.11), (.7, -.045), (1, -.008)], [(0, .06), (.08, .105), (.2, .115), (.4, .075), (.75, .022), (1, .003)], k, (.075, .33, .009), [(.27, .99, [.02, .045, .04, .012], .3)], [(.40, .99, [.02, .045, .035, .012], .3)], None, (.21, .66, .17, .15, .1), None, 1.0, 50, 26, (1, .25, .08))


# ----- whales, rays, turtles -----
def whale(L, top, bot, wid, k, eye, pec, dorsal, fluke, square=.95, ns=90, na=36):
    m = Mesh(); at = body(m, L, top, bot, wid, square, ns, na); s, v, l, w, dn, ragged = pec
    for z in (1, -1):
        c = at(eye[0], eye[1] * math.pi); c[2] = abs(c[2]) * z * .985; ball(m, c, eye[2] * L, eye_uv, 3, 10, (.1, 0, z), .5); c = at(s, v * math.pi); c[2] = abs(c[2]) * z * .93
        out = np.array([-.52, -dn, z * .82]); out /= np.linalg.norm(out); q = np.linspace(0, 1, 26); lead = c + out * (q * l * L)[:, None] + np.stack([(.5 * w * L) * (1 - q**2.2) + (ragged * np.abs(np.sin(q * 17)) * .06 * w * L), 0 * q, 0 * q], -1); trail = c + out * (q * l * L * .97)[:, None] - np.stack([(.5 * w * L) * (1 - q**2.0) * (1 + .15 * np.sin(q * 3)) + ragged * np.abs(np.sin(q * 23 + 1)) * .03 * w * L, 0 * q, 0 * q], -1)
        p = np.zeros((26, 16, 3)); a = np.linspace(0, 2 * math.pi, 16, endpoint=False); mid, hw = (lead + trail) / 2, (lead - trail) / 2; nr = np.cross(out, [1, 0, 0]); nr /= np.linalg.norm(nr); p = mid[:, None] + hw[:, None] * np.cos(a)[None, :, None] + nr * (np.sin(a)[None] * (w * L * .13 * (1 - .8 * q))[:, None])[..., None]; m.grid(p, fin_uv(*np.broadcast_arrays(q[:, None], (.5 + .5 * np.cos(a))[None])), np.broadcast_to(q[:, None], (26, 16)), 1, True)
    if dorsal: a0, a1, h, sw = dorsal; p, q = at(a0, 0) - [0, .004 * L, 0], at(a1, 0) - [0, .004 * L, 0]; sheet(m, [p, q], [p + [-h * sw * L, h * L, 0], q + [-h * .35 * L, h * .30 * L, 0]], 16, 8, thick=.006 * L)
    e = np.linspace(-1, 1, 41); l, sp = fluke; x0 = -.5 * L; b = np.stack([x0 + .035 * L * (1 - np.abs(e)), 0 * e, e * .03 * L], -1); t = np.stack([x0 - (l * (.30 + .75 * np.abs(e)**1.3) - .10 * l * ease(.15, 0, np.abs(e))) * L, 0 * e, np.sign(e) * np.abs(e)**.8 * sp * L], -1)
    n, kk = 41, 9; u = np.linspace(0, 1, kk); le = np.stack([x0 + .035 * L - (np.abs(e)**1.5) * l * .95 * L, 0 * e, np.sign(e) * np.abs(e)**.9 * sp * L], -1); p = le[:, None] * (1 - u)[None, :, None] + t[:, None] * u[None, :, None]; th = np.sin(np.clip(u * 1.25, 0, 1) * math.pi)[None] * (1 - np.abs(e)[:, None]**1.5 * .8) * .008 * L
    for sg in (1, -1): q = p.copy(); q[..., 1] += sg * th; m.grid(q, fin_uv(*np.broadcast_arrays(np.linspace(0, 1, n)[:, None], u[None])), .3 + .7 * np.abs(e)[:, None] * np.ones(kk), 6)
    return m, k, (1, .25, .06)


@kind
def humpback():
    k = Skin((.018, .020, .024), (.026, .028, .033), (.45, .45, .44), (.45, .80), gloss=.35, rough=.35); g = .5 + .5 * np.cos(V * 2 * math.pi * 46); k.put(ease(.35, .05, g) * ease(.60, .66, V) * ease(.56, .44, S) * ease(.02, .06, S), (.012, .012, .014), .7); d, _ = cells(W, BODY, 90, 30, 4); k.put(ease(.22, .12, d) * ease(.60, .68, noise(W, BODY, 9, 6, 8)) * ease(.26, .16, S) * ease(.3, .5, V), (.55, .53, .48), .8); k.fins((.05, .052, .056), (.55, .55, .54), rays=3, k=.1, gloss=.3)
    m, k, l = whale(13.5, [(0, .000), (.06, .020), (.18, .038), (.32, .075), (.5, .082), (.72, .048), (.93, .020), (1, .010)], [(0, -.020), (.06, -.055), (.18, -.092), (.32, -.105), (.5, -.082), (.72, -.044), (.93, -.018), (1, -.010)], [(0, .012), (.06, .045), (.18, .072), (.32, .092), (.5, .086), (.72, .042), (.93, .013), (1, .006)], k, (.215, .52, .0036), (.30, .66, .30, .075, .30, 1), (.62, .70, .022, 1.2), (.085, .15))
    r = np.random.default_rng(5)
    for i in range(46): s = .02 + .17 * r.random(); a = (.10 + .30 * (i % 3) + .03 * r.random()) * math.pi * .5; t, b, w = (curve(q, np.array([s]))[0] for q in ([(0, 0), (.06, .02), (.18, .038), (.32, .075)], [(0, -.02), (.06, -.055), (.18, -.092), (.32, -.105)], [(0, .012), (.06, .045), (.18, .072), (.32, .092)])); z = 1 if i % 2 else -1; ball(m, np.array([.5 - s, (t + b) / 2 + (t - b) / 2 * math.cos(a), z * w * math.sin(a)]) * 13.5, .055, lambda a, b: np.stack([.1 + 0 * a, .1 + 0 * b], -1), 0, 8, (.1, math.cos(a), z * math.sin(a)), .8)
    return m, k, l


@kind
def spermwhale():
    n = noise(W, BODY, 70, 7, 21, 3); k = Skin((.045, .043, .042), (.060, .056, .053), (.085, .08, .076), (.4, .8), gloss=.3, rough=.25); wr = .5 + .5 * np.sin(V * 95 + noise(W, BODY, 26, 9, 3) * 16); k.put(ease(.3, .05, wr) * ease(.33, .42, S), (.02, .019, .018), .6); k.put(ease(.014, .004, np.abs(V - .80)) * ease(.235, .22, S) * ease(.03, .05, S), (.32, .30, .28), .8); k.put(ease(.70, .76, n) * ease(.35, .2, S), (.20, .19, .18), .5); k.gloss = .3; k.fins((.05, .047, .045), rays=2, k=.05)
    m, k, l = whale(15.0, [(0, .072), (.012, .092), (.1, .098), (.28, .090), (.45, .082), (.66, .060), (.72, .050), (.93, .020), (1, .012)], [(0, -.035), (.012, -.060), (.1, -.075), (.28, -.090), (.45, -.095), (.66, -.055), (.72, -.044), (.93, -.018), (1, -.010)], [(0, .040), (.012, .058), (.1, .066), (.28, .082), (.45, .084), (.66, .048), (.72, .038), (.93, .012), (1, .006)], k, (.27, .60, .0032), (.335, .68, .085, .055, .55, 0), (.655, .72, .016, .9), (.085, .13), .80)
    j = np.linspace(0, 1, 16); tube(m, np.stack([.425 - .19 * j, -.078 - .006 * j, 0 * j], -1) * 15, np.interp(j, [0, .1, .6, 1], [.004, .007, .010, .022]) * 15, 10, lambda a, b: np.stack([.1 + .1 * b, .60 + .01 * a], -1), 0, [0, 0]); return m, k, l


@kind
def dolphin():
    k = Skin((.075, .080, .090), (.20, .21, .23), (.62, .61, .60), (.36, .64), gloss=.7, rough=.04).mouth(.135, .60, -.25, .5, .010); k.fins((.085, .09, .10), rays=2, k=.03, gloss=.6)
    return whale(2.6, [(0, .004), (.045, .014), (.065, .028), (.10, .062), (.2, .092), (.42, .108), (.7, .058), (.93, .022), (1, .012)], [(0, -.012), (.05, -.022), (.10, -.045), (.2, -.082), (.42, -.100), (.7, -.050), (.93, -.018), (1, -.010)], [(0, .010), (.045, .020), (.07, .030), (.10, .052), (.2, .080), (.42, .090), (.7, .040), (.93, .012), (1, .007)], k, (.125, .50, .0055), (.25, .72, .16, .065, .55, 0), (.44, .56, .095, .85), (.075, .125))


@kind
def manta():
    m = Mesh(); L = 4.6; nx, nz = 46, 61; z = np.linspace(-1, 1, nz); a = np.abs(z); lead = .30 - .36 * a**1.5; trail = -.21 + .10 * a**.7 - .11 * a**2.4 + .02 * np.cos(a * 6); trail = trail + (lead - .02 - trail) * a**7; trail = np.minimum(trail, lead - .004); u = np.linspace(0, 1, nx); x = lead[None] * (1 - u)[:, None] + trail[None] * u[:, None]
    th = (.085 * np.exp(-(a / .16)**2) + .030 * (1 - a**.8)) * np.ones((nx, 1)); th = th * (np.sin(np.clip(u, 0, 1)**.62 * math.pi)**.8)[:, None]; k = Skin((.02, .02, .022), (.02, .02, .022), (.02, .02, .022), gloss=.3)
    for sg in (1, -1):
        p = np.stack([x, sg * th * (1 if sg > 0 else .75) + .02 * a[None]**2 * 0, np.broadcast_to(z * .5, x.shape)], -1) * L; v = np.broadcast_to((z + 1) / 2, x.shape); uv = np.stack([.004 + .992 * v, ((.004 + .488 * u[:, None] * np.ones(nz)) + (.5 if sg < 0 else 0)) * (BODY - 4) / H], -1); m.grid(p, uv, np.broadcast_to(a[None]**1.5, x.shape), 1)
    X = np.abs(S * 2 - 1); up = V < .5; q = np.where(up, V, V - .5) * 2; n = noise(W, BODY, 14, 8, 3); c = np.zeros((BODY, W, 3)) + rgb(.018, .018, .021); sh = up * ease(.10, .02, np.abs(q - .22 - (X - .3)**2 * .5) - .05 * (1 - X)) * ease(.06, .16, X) * ease(.62, .40, X); c = mixc(c, rgb(.62, .63, .64), np.clip(sh * (n + .55), 0, 1) * .85); lo = (~up) * ease(.98, .72, q + X * .15); c = mixc(c, rgb(.70, .70, .69), lo * (.75 + .35 * n))
    for i in range(5): c = mixc(c, rgb(.04, .04, .045), (~up) * ease(.010, .004, np.abs(q - .26 - i * .055)) * ease(.05, .07, X) * ease(.19, .17, X) * .9)
    r = np.random.default_rng(9)
    for i in range(26): c = mixc(c, rgb(.05, .05, .055), (~up) * ease(1.2, .8, np.hypot((S - (.5 + .30 * (r.random() - .5))) / (.006 + .014 * r.random()), (q - .42 - .4 * r.random()) / (.012 + .03 * r.random()))) * .85)
    k.c = c; k.g[:] = .35; k.fins((.02, .02, .022), rays=2, k=0)
    for s in (1, -1):
        t = np.linspace(0, 1, 10); w = .032 * np.sin(np.clip(t * .9 + .1, 0, 1) * math.pi)**.6; b = np.stack([.235 + .13 * t, -.005 - .035 * t, s * (.085 - .012 * t)], -1); p = np.stack([b + [0, 1, 0] * w[:, None], b + [0, 0, s * .012], b - [0, 1, 0] * w[:, None], b - [0, 0, s * .004]], 1) * L; m.grid(p, fin_uv(*np.broadcast_arrays(t[:, None], np.linspace(0, 1, 4)[None])), .05, 0, True); ball(m, np.array([.205, .012, s * .108]) * L, .0085 * L, eye_uv, 3, 10, (.2, .1, s))
    t = np.linspace(0, 1, 20); tube(m, np.stack([-.20 - .45 * t, .012 + 0 * t, 0 * t], -1) * L, np.linspace(.010, .0015, 20) * L, 6, kind=6, flex=[0, 1]); sheet(m, np.array([[-.16, .02, 0], [-.21, .016, 0]]) * L, np.array([[-.205, .055, 0], [-.225, .045, 0]]) * L, 6, 4, flex=(0, 0)); return m, k, (1, .3, .07)


@kind
def turtle():  # Chelonia mydas
    m = Mesh(); L = 1.05; n = 30; t = np.linspace(0, math.pi, n); a = np.linspace(0, 2 * math.pi, 41); X = np.cos(t); R = np.sin(t)**.72 * (1 + .16 * X); p = np.stack([np.broadcast_to((X * .42)[:, None], (n, 41)), np.where(np.cos(a) > 0, .165, .085)[None] * np.cos(a)[None] * (np.sin(t)**.6)[:, None], .335 * R[:, None] * np.sin(a)[None] * (1 + .06 * (np.abs(np.sin(a)) > .97))], -1) * L; v = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(p, np.stack(np.broadcast_arrays((.004 + .992 * t / math.pi)[:, None], (2 + (BODY - 5) * v[None]) / H), -1))
    d, e = cells(W, BODY, 9, 7, 11, .35); rad = noise(W, BODY, 60, 40, 6, 3); k = Skin((.16, .105, .04), (.20, .14, .055), (.62, .56, .36), (.46, .56), gloss=.5); k.put(ease(.30, .75, rad + .35 * np.cos(np.arctan2((S * 9) % 1 - .5, (V * 7) % 1 - .5) * 14) * .5) * ease(.52, .46, V), (.055, .035, .014), .75); k.put(ease(.10, .03, e) * ease(.54, .48, V), (.40, .34, .20), .75)
    x, y = np.meshgrid((np.arange(W) + .5) / W, (np.arange(H - BODY) + .5) / (H - BODY)); d2, e2 = cells(W, H - BODY, 34, 9, 13, .7); k.fin = mixc(np.broadcast_to(rgb(.52, .47, .30), (H - BODY, W, 3)), rgb(.085, .06, .03), ease(.10, .24, e2)); k.fg[:] = .4; k.iris = rgb(.03, .025, .02)
    s = np.linspace(0, 1, 14); q = np.stack([.36 + .22 * s, .015 + .02 * s, 0 * s], -1) * L; tube(m, q, np.interp(s, [0, .3, .62, .85, 1], [.075, .062, .078, .058, .012]) * L, 18, kind=0, flex=[0, 0])
    for z in (1, -1):
        ball(m, np.array([.515, .055, z * .058]) * L, .014 * L, eye_uv, 3, 10, (.25, .2, z), .7); b = np.array([[.32, -.005, z * .20], [.20, -.01, z * .27]]) * L; sheet(m, b, np.array([[.16, -.09, z * .72], [.02, -.11, z * .80], [-.02, -.10, z * .74], [.10, -.05, z * .48]]) * L, 22, 9, 0, 1, (0, 1), thick=.018 * L); b = np.array([[-.27, -.015, z * .20], [-.36, -.015, z * .12]]) * L; sheet(m, b, np.array([[-.40, -.04, z * .34], [-.55, -.045, z * .32], [-.56, -.045, z * .22], [-.46, -.03, z * .13]]) * L, 14, 7, 0, 6, (0, .5), thick=.014 * L)
    return m, k, (1, .25, .06)


# ----- jellies and cephalopods: they stand upright, y up -----
def jelly(R, prof, k, na=48, rim=16, arms=(), tent=None, lobes=0, folds=.0):
    m = Mesh(); revolve(m, np.array(prof) * R, na, None, 5, (0, .1, .35, .7, 1, .6, .2), lambda t, a: 1 + (lobes and .05 * ease(.35, .6, t) * ease(.95, .7, t) * np.cos(a * lobes)) + folds * np.cos(a * rim) * ease(.4, .65, t)); r = np.random.default_rng(2)
    for i in some(tent[0]) if tent else ():
        a = 2 * math.pi * (i + .3 * r.random()) / len(some(tent[0])); l = tent[1] * R * (.7 + .6 * r.random()); s = np.linspace(0, 1, 9); y0 = tent[3] * R; q = np.stack([math.cos(a) * R * (tent[4] + .06 * s), y0 - l * s, math.sin(a) * R * (tent[4] + .06 * s)], -1) + np.stack([np.sin(s * 5 + a * 7), 0 * s, np.cos(s * 4 + a * 5)], -1) * .05 * R * s[:, None]; tube(m, q, np.linspace(tent[2], tent[2] * .3, 9) * R * thick(), 4, kind=2, cap=False)
    for i in range(arms[0] if arms else 0):
        a = 2 * math.pi * (i + .5) / arms[0]; s = np.linspace(0, 1, 18); w = arms[2] * R * np.sin(np.clip(s * .92 + .08, 0, 1) * math.pi)**.5; c = np.stack([math.cos(a) * R * (.10 + .20 * s), -arms[3] * R - arms[1] * R * s, math.sin(a) * R * (.10 + .20 * s)], -1); e = np.linspace(-1, 1, 7); side = np.array([-math.sin(a), 0, math.cos(a)]); out = np.array([math.cos(a), 0, math.sin(a)]); p = c[:, None] + side * (w[:, None] * e[None])[..., None] + out * (.35 * w[:, None] * np.sin(s * 34)[:, None] * np.abs(e)[None] + .5 * w[:, None] * np.abs(e)[None])[..., None]; m.grid(p, fin_uv(*np.broadcast_arrays(np.abs(e)[None], s[:, None])), np.broadcast_to(s[:, None], (18, 7)), 2)
    return m, k, (1, .3, .08)


def bell(c0, c1, c2): k = Skin(c0, c1, c2, (.3, .6), gloss=.35, rough=.06); return k


@kind
def moonjelly():
    k = bell((.42, .46, .52), (.44, .48, .56), (.55, .58, .64)); ang = np.abs((S * 4) % 1 - .5) * 2; r = V / .52; ring = np.hypot((ang) * 1.5, (r - .27) * 5.5); k.put(ease(.30, .10, np.abs(ring - .72)) * (V < .52), (.50, .30, .42), .7); k.put(ease(.3, .0, .5 + .5 * np.cos(S * 2 * math.pi * 64)) * ease(.24, .5, V), (.62, .66, .72), .35); k.fins((.60, .60, .66), rays=3, k=.1)
    return jelly(.15, [(0.001, .40), (.25, .385), (.5, .335), (.75, .235), (.93, .09), (1, -.04), (.96, -.07), (.85, .03), (.62, .15), (.35, .22), (.05, .24)], k, 64, 16, (4, .85, .12, -.16), (110, .22, .006, -.05, .985), 8)


@kind
def crownjelly():  # Periphylla periphylla
    k = bell((.30, .03, .02), (.38, .04, .025), (.42, .06, .04)); k.put(ease(.35, 0, .5 + .5 * np.cos(S * 2 * math.pi * 16)) * ease(.30, .42, V), (.62, .20, .14), .5); k.put(ease(.18, .02, V), (.50, .36, .38), .6); k.fins((.36, .05, .035), rays=3, k=.1)
    return jelly(.11, [(.001, 1.55), (.18, 1.35), (.42, 1.0), (.66, .62), (.80, .42), (.78, .36), (.95, .18), (1.0, -.10), (.92, -.28), (.80, -.10), (.60, .25), (.30, .7), (.05, .95)], k, 64, 16, (), (12, 2.6, .028, -.05, .92), 16, .05)


@kind
def atolla():
    k = bell((.40, .03, .02), (.34, .02, .018), (.42, .05, .04)); k.put(ease(.35, 0, .5 + .5 * np.cos(S * 2 * math.pi * 22)) * ease(.30, .40, V), (.10, .01, .01), .7); k.fins((.40, .04, .03), rays=2, k=.05)
    m, k, l = jelly(.07, [(.001, .32), (.35, .31), (.60, .25), (.68, .14), (.66, .11), (.80, .11), (.92, .03), (1.0, -.10), (.92, -.10), (.75, .02), (.4, .10), (.05, .12)], k, 88, 22, (), (22, 1.9, .022, .06, .80), 22, .03); s = np.linspace(0, 1, 16); tube(m, np.stack([.05 + .10 * s, -.42 * s, .05 * np.sin(s * 5)], -1), np.linspace(.0026, .0010, 16), 6); return m, k, l


def arms(m, n, L, r, base, y0, spread, web=0.0, curl=.25, kindof=2, seed=1, wide=None, hang=1.0):
    g = np.random.default_rng(seed); s = np.linspace(0, 1, 16); paths = []
    for i in range(n):
        a = 2 * math.pi * (i + .5) / n; l = L * (.9 + .2 * g.random()); out = base + spread * l * np.sin(s * 1.5) * (1 + .1 * np.sin(s * 6 + i)); q = np.stack([math.cos(a) * out, y0 - hang * l * s * (1 - .15 * s), math.sin(a) * out], -1) + np.stack([np.sin(s * 5 + i * 2), 0 * s, np.cos(s * 4.4 + i * 3)], -1) * curl * .12 * L * (s**2)[:, None]; paths.append(q); tube(m, q, np.interp(s, [0, .25, 1], [r, r * .8, r * .10]), 8, kind=kindof)
    if web:
        k = int(16 * web)
        for i in range(n):
            p, q = paths[i][:k], paths[(i + 1) % n][:k]; e = np.linspace(0, 1, 7); w = p[:, None] * (1 - e)[None, :, None] + q[:, None] * e[None, :, None]; mid = w.copy(); mid[..., [0, 2]] *= (1 - .10 * np.sin(e * math.pi))[None, :, None]; mid[-1, :, 1] += .10 * L * np.sin(e * math.pi); m.grid(mid, fin_uv(*np.broadcast_arrays(e[None] * .3, s[:k][:, None])), np.broadcast_to(s[:k][:, None], (k, 7)), 2)
    return paths


@kind
def dumbo():  # Grimpoteuthis
    k = Skin((.62, .36, .26), (.66, .40, .30), (.60, .34, .27), gloss=.4, rough=.08); k.fins((.62, .36, .28), rays=10, k=.12); k.iris = rgb(.02, .02, .025); m = Mesh(); R = .11; revolve(m, np.array([(.001, 1.25), (.35, 1.20), (.72, .95), (.92, .55), (.90, .10), (.72, -.12), (.62, -.25)]) * R, 36, None, 0, 0.0)
    for z in (1, -1):
        c = np.array([0, .72 * R, z * .80 * R]); sheet(m, [c + [.42 * R, -.10 * R, 0], c + [-.42 * R, -.10 * R, 0]], [c + [.34 * R, .42 * R, z * .95 * R], c + [.10 * R, .62 * R, z * 1.30 * R], c + [-.20 * R, .55 * R, z * 1.25 * R], c + [-.40 * R, .30 * R, z * .80 * R]], 18, 8, .05 * R, 1, (0, 1), thick=.05 * R); ball(m, np.array([.35, .02, z * .80]) * R, .15 * R, eye_uv, 3, 12, (.4, 0, z), .8)
    arms(m, 8, 2.0 * R, .13 * R, .55 * R, -.10 * R, .62, .85, .3, seed=4, hang=.72); return m, k, (1, .28, .07)


@kind
def vampire():  # Vampyroteuthis infernalis
    k = Skin((.09, .018, .015), (.12, .022, .018), (.10, .02, .017), gloss=.4, rough=.2); k.fins((.10, .018, .016), (.05, .008, .008), rays=8, k=.2); k.iris = rgb(.12, .35, .75); k.pupil = .40; k.glow = rgb(.25, .7, 1.); m = Mesh(); R = .055; revolve(m, np.array([(.001, 1.9), (.4, 1.78), (.80, 1.25), (.98, .5), (.95, -.1), (.8, -.35)]) * R, 34, None, 0, 0.0)
    for z in (1, -1): c = np.array([0, 1.25 * R, z * .75 * R]); sheet(m, [c + [.30 * R, 0, 0], c + [-.30 * R, 0, 0]], [c + [.22 * R, .45 * R, z * .75 * R], c + [-.10 * R, .55 * R, z * .95 * R], c + [-.28 * R, .30 * R, z * .6 * R]], 14, 6, 0, 1, (0, 1), thick=.05 * R); ball(m, np.array([.45, -.05, z * .80]) * R, .27 * R, eye_uv, 3, 14, (.5, 0, z), .8); ball(m, np.array([.10, 1.72 * 1, z * .35]) * R, .08 * R, glow_uv, 4, 8, (0, .6, z))
    p = arms(m, 8, 2.9 * R, .15 * R, .70 * R, -.25 * R, .50, .88, .3, seed=6, hang=.80)
    for q in p: ball(m, q[-1], .05 * R, glow_uv, 4, 6, (0, -1, .01), 1, 1.0)
    return m, k, (1, .28, .07)


@kind
def squid():  # Architeuthis dux; nose (fin end) at +x: it swims backwards
    k = Skin((.42, .10, .06), (.50, .14, .085), (.55, .20, .13), (.3, .7), gloss=.5, rough=.25); k.put(ease(.55, .7, noise(W, BODY, 50, 18, 3, 3)), (.62, .34, .26), .5); k.fins((.52, .16, .10), (.60, .26, .18), rays=3, k=.1); k.iris = rgb(.42, .44, .42); k.pupil = .48; L = 8.5; m = Mesh()
    s = np.linspace(0, 1, 40); tube(m, np.stack([.50 - .30 * s, 0 * s, 0 * s], -1)[::-1] * L, np.interp(s, [0, .06, .3, .7, .96, 1], [.001, .010, .024, .030, .031, .026])[::-1] * L, 26, lambda a, b: np.stack([.004 + .992 * b, (2 + 250 * a) / H], -1), 0, [0, 0]); tube(m, np.stack([.215 - .075 * s, 0 * s, 0 * s], -1) * L, np.interp(s, [0, .3, .7, 1], [.018, .021, .021, .016]) * L, 18, lambda a, b: np.stack([.6 + .2 * b, (2 + 250 * a) / H], -1), 0, [0, 0])
    for z in (1, -1): ball(m, np.array([.172, 0, z * .0165]) * L, .0135 * L, eye_uv, 3, 16, (0, 0, z), .6); c = np.array([.42, .008, 0]) * L; sheet(m, np.array([[.49, .006, z * .004], [.385, .012, z * .018]]) * L, np.array([[.475, .006, z * .030], [.43, .008, z * .058], [.39, .010, z * .040]]) * L, 14, 6, 0, 1, thick=.002 * L)
    r = np.random.default_rng(8); t = np.linspace(0, 1, 26)
    for i in range(10):
        a = 2 * math.pi * (i + .5) / 10; long = i in (3, 6); l = .62 if long else .20 + .03 * r.random(); w = .05 * l; q = np.stack([.145 - l * t, math.cos(a) * (.010 + w * np.sin(t * 2.4)) + .012 * np.sin(t * 7 + i) * t, math.sin(a) * (.010 + w * np.sin(t * 2.4)) + .012 * np.cos(t * 6 + i * 2) * t], -1) * L; tube(m, q, (np.interp(t, [0, .86, .92, .97, 1], [.0038, .0022, .0060, .0050, .0006]) if long else np.linspace(.0072, .0008, 26)) * L, 8)
    return m, k, (1, .28, .07)


# ----- on the bed -----
@kind
def seapig():  # Scotoplanes globosa
    k = Skin((.62, .42, .40), (.70, .50, .47), (.62, .42, .40), gloss=.6, rough=.06); k.fins((.68, .48, .45), rays=2, k=.05); L = .11; m = Mesh(); at = body(m, L, [(0, .02), (.08, .14), (.35, .23), (.7, .20), (.95, .08), (1, .03)], [(0, -.06), (.08, -.13), (.35, -.18), (.7, -.16), (.95, -.06), (1, -.02)], [(0, .05), (.1, .16), (.4, .24), (.75, .20), (1, .04)], k and 1.0, 34, 24)
    for z in (1, -1):
        for i in range(6): s = .18 + i * .13; c = at(s, 2.3) * [1, 1, z]; t = np.linspace(0, 1, 7); tube(m, c + np.stack([.04 * np.sin(t * 2) * (1 if i < 3 else -1), -.17 * t, z * (.10 * np.sin(t * 2.2))], -1) * L, np.interp(t, [0, .6, 1], [.045, .036, .030]) * L, 8, flex=[0, .3])
        for s, h in ((.22, .55), (.66, .42)): c = at(s, .45) * [1, 1, z]; t = np.linspace(0, 1, 10); tube(m, c + np.stack([(.18 if s < .4 else -.12) * t, h * t, z * .12 * np.sin(t * 2)], -1) * L, np.linspace(.030, .008, 10) * L, 7, flex=[0, .8])
    for i in range(10): a = 2 * math.pi * i / 10; t = np.linspace(0, 1, 6); tube(m, np.array([.49, -.05, 0]) * L + np.stack([.03 + .05 * t, (.05 + .05 * t) * math.cos(a) - .05 * t, (.05 + .05 * t) * math.sin(a)], -1) * L, np.interp(t, [0, .7, 1], [.010, .010, .020]) * L, 6)
    return m, k, (1, .3, .08)


def armour(L, k, seg, w, h, legs, horns, tail, hump=0.0):  # isopods and amphipods, shrimps
    m = Mesh(); s = np.linspace(0, 1, seg * 6 + 1); step = (s * seg) % 1; r = np.sin(np.clip(s * .93 + .05, 0, 1) * math.pi)**.42 * (1 + .05 * step); a = np.linspace(0, 2 * math.pi, 27); y = np.where(np.cos(a) > 0, h, h * .45)[None] * np.cos(a)[None] * r[:, None] + hump * np.sin(s * math.pi)[:, None] - hump * 1.4 * (s[:, None] > .75) * (s[:, None] - .75) * 2; v = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(np.stack([np.broadcast_to((.5 - s)[:, None], y.shape), y, w * r[:, None] * np.sin(a)[None]], -1) * L, np.stack(np.broadcast_arrays((.004 + .992 * s)[:, None], (2 + (BODY - 5) * v[None]) / H), -1)); k.put(ease(.12, .02, (S * seg) % 1), k.c[0, 0] * .25, .7); t = np.linspace(0, 1, 7)
    for z in (1, -1):
        for i in range(legs[0]): x = .5 - (.16 + .60 * i / legs[0]); q = np.stack([x + .10 * (i / legs[0] - .5) * 2 * t, hump * .8 - h * .3 + legs[1] * np.sin(t * 2.2) * .35 - legs[1] * t**2, z * (w * .7 + legs[1] * .9 * np.sin(t * 1.7))], -1) * L; tube(m, q, np.linspace(legs[2], legs[2] * .25, 7) * L, 5, flex=[0, .5])
        for l in horns: q = np.stack([.47 + l * t, .0 + .25 * l * np.sin(t * 2), z * (.05 + .35 * l * t)], -1) * L; tube(m, q, np.linspace(.010, .002, 7) * L, 5, flex=[0, .7])
        ball(m, np.array([.44, .03 + h * .25, z * w * .62]) * L, .030 * L, eye_uv, 3, 8, (.5, .3, z)); c = np.array([-.46, hump * -.35, z * w * .25]) * L; sheet(m, [c + [0, 0, 0], c + [0, 0, z * w * .35 * L]], [c + [-tail * L, 0, z * w * .1 * L], c + [-tail * L * .9, 0, z * w * .7 * L]], 8, 4, flex=(0, .3), thick=.008 * L)
    return m, k, (1, .3, .08)


@kind
def isopod(): k = Skin((.46, .37, .36), (.50, .40, .38), (.45, .34, .32), gloss=.5); k.fins((.48, .37, .35), rays=2, k=.05); k.iris = rgb(.55, .58, .55); k.pupil = .1; return armour(.32, k, 12, .24, .17, (7, .20, .018), (.10, .24), .10)
@kind
def amphipod(): k = Skin((.62, .52, .42), (.68, .56, .45), (.62, .48, .38), gloss=.6); k.fins((.62, .48, .38), rays=2, k=.05); return armour(.045, k, 12, .10, .17, (7, .20, .016), (.18, .22), .10, .10)
@kind
def ventshrimp(): k = Skin((.62, .50, .42), (.60, .52, .46), (.55, .47, .42), gloss=.6); k.fins((.60, .48, .42), rays=2, k=.05); k.put(ease(.2, .1, np.abs(S - .22) + ease(.2, .5, V)), (.75, .35, .25), .5); return armour(.05, k, 8, .10, .13, (6, .16, .014), (.25, .35), .14, .07)


@kind
def riftia():
    k = Skin((.62, .60, .54), (.66, .64, .57), (.50, .48, .42), gloss=.25, rough=.2); k.put(ease(.10, .02, (S * 26) % 1), (.34, .32, .27), .4); k.fins((.55, .02, .015), (.68, .04, .03), rays=30, k=.4, gloss=.6); m = Mesh(); r = np.random.default_rng(4); t = np.linspace(0, 1, 16)
    for i in range(24):
        a = 2.4 * i; d = .055 * math.sqrt(i + .4); h = 1.0 * (1.15 - .5 * r.random()) * (1 - .3 * d); b = np.array([d * math.cos(a), 0, d * math.sin(a)]); lean = np.array([math.cos(a), 0, math.sin(a)]) * (.25 * d / .27 + .1 * r.random()); q = b + np.stack([lean[0] * h * t**1.6 + .02 * np.sin(t * 5 + i), h * t, lean[2] * h * t**1.6 + .02 * np.cos(t * 4 + i * 2)], -1); tube(m, q, np.interp(t, [0, 1], [.013, .019]), 9, lambda a, b: np.stack([.01 + .98 * b, (4 + 240 * a) / H], -1), 0, [0, .02]); e = q[-1]; dr = q[-1] - q[-2]; dr /= np.linalg.norm(dr); x = np.cross(dr, [0, 0, 1]); x /= np.linalg.norm(x); y = np.cross(dr, x); c = np.linspace(0, 2 * math.pi, 15); u = np.linspace(0, 1, 8); rad = np.interp(u, [0, .25, .7, 1], [.012, .034, .030, .005]) * (1 + .1 * r.random()); p = e + dr * (u[:, None, None] * .22) + rad[:, None, None] * ((1 + .22 * np.cos(c * 7))[:, None] * (np.cos(c)[:, None] * x + np.sin(c)[:, None] * y))[None]; m.grid(p, fin_uv(*np.broadcast_arrays(c[None] / 6.284, u[:, None])), .03 + .12 * u[:, None] * np.ones(15), 2)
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
    m = Mesh(); a = np.arctan2(v[:, 2], v[:, 0]) / (2 * math.pi) + .5; h = v[:, 1] - v[:, 1].min(); u = 1 - np.abs((a * tiles[0]) % 2 - 1); w = 1 - np.abs((h * tiles[1] + np.hypot(v[:, 0], v[:, 2]) * tiles[1] * .7) % 2 - 1); return m.add(v, f, np.stack([.004 + .99 * u, (3 + 248 * w) / H], -1), flex, 0)


@kind
def staghorn():  # Acropora
    r = np.random.default_rng(12); m = Mesh(); t = np.linspace(0, 1, 6)
    def grow(p, d, l, rad, deep):
        q = p + d * (l * t)[:, None] + np.array([0, .10 * l, 0]) * (t**2)[:, None]; tube(m, q, np.linspace(rad, rad * .72, 6), 7); e = q[-1]; dd = q[-1] - q[-2]; dd /= np.linalg.norm(dd)
        if deep: 
            for _ in range(2 + (r.random() < .55)): n = dd + r.normal(0, .55, 3) + [0, .25, 0]; grow(e - dd * rad * .3, n / np.linalg.norm(n), l * (.72 + .2 * r.random()), rad * .80, deep - 1)
    for i in range(9): a = 2 * math.pi * i / 9 + r.random() * .4; d = np.array([math.cos(a) * .8, .55 + .5 * r.random(), math.sin(a) * .8]); grow(np.array([math.cos(a) * .03, -.03, math.sin(a) * .03]), d / np.linalg.norm(d), .13, .021, 4)
    v, f = rough(m, (.003,), (.012,), .0058, .28); k = Skin((.30, .20, .09), (.34, .23, .10), (.30, .20, .09), gloss=.12, rough=.2); d, _ = cells(W, BODY, 90, 50, 3); k.put(ease(.30, .16, d), (.52, .42, .26), .7); return stony(v, f, k, (6, 5)), k, (1, .25, .08)


@kind
def tablecoral():
    r = np.random.default_rng(3); m = Mesh(); s = np.linspace(0, 1, 6); tube(m, np.stack([0 * s, -.08 + .36 * s, 0 * s], -1), np.interp(s, [0, .5, 1], [.12, .07, .16]), 12)
    n = 260
    for i in range(n):
        a = 2.39996 * i; q = math.sqrt((i + .5) / n); R = .62 * q * (1 + .10 * math.sin(a * 3)); c = np.array([R * math.cos(a), .26 + .07 * q * q, R * math.sin(a)]); tube(m, [c * [.80, 1, .80] + [0, -.045, 0], c, c + [.012 * math.cos(a), .045 + .025 * r.random(), .012 * math.sin(a)]], [.050, .040, .014], 6)
    v, f = rough(m, (.010,), (.02,), .011, .34); k = Skin((.26, .19, .11), (.30, .22, .13), (.24, .17, .10), gloss=.12, rough=.2); d, _ = cells(W, BODY, 110, 60, 5); k.put(ease(.30, .16, d), (.46, .39, .27), .6); return stony(v, f, k, (8, 4)), k, (1, .25, .08)


@kind
def braincoral():
    n = 48; t = np.linspace(0, math.pi * .60, n); a = np.linspace(0, 2 * math.pi, 97); p = np.stack([np.sin(t)[:, None] * np.cos(a)[None], (np.cos(t)[:, None] * .82 + .10) * np.ones(97), np.sin(t)[:, None] * np.sin(a)[None]], -1) * .42; p *= (1 + .05 * np.sin(a * 3 + 1) * np.sin(t)[:, None] + .04 * np.cos(a * 5) * np.sin(t)[:, None])[..., None]; m = Mesh(); u = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(p, np.stack(np.broadcast_arrays((.004 + .992 * u)[None], ((2 + 250 * (t / t[-1]))[:, None] / H)), -1))
    # valleys that wind: noise of one wavelength
    f = np.hypot(np.fft.fftfreq(BODY)[:, None] * BODY / 1.0, np.fft.fftfreq(W)[None] * W * .55); B = np.fft.ifft2(np.fft.fft2(np.random.default_rng(2).normal(size=(BODY, W))) * np.exp(-((f - 26) / 2.2)**2)).real; B = np.clip(.5 + .45 * B / B.std(), 0, 1); k = Skin((.30, .25, .09), (.30, .25, .09), (.26, .20, .08), gloss=.15, rough=.12); k.put(ease(.55, .20, B), (.07, .10, .03), .9); k.put(ease(.70, .95, B), (.46, .38, .16), .7); return m, k, (1, .3, .08)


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
    for i in range(1, len(P)): a, b = P[par[i]], P[i]; z = lambda q: .05 * math.sin(q[0] * 5 + 1) * q[1]; tube(m, [[a[0], a[1], z(a)], [b[0], b[1], z(b)]], [rad[i], rad[i]], 4, lambda u, v, y=b[1]: np.stack([.01 + .5 * u, (BODY + 6 + 100 * min(y, 1) + 0 * v) / H], -1), 2, [min(a[1], 1) * .5, min(b[1], 1) * .5], False)
    k = Skin((.30, .08, .30), (.30, .08, .30), (.30, .08, .30), gloss=.1); k.fins((.26, .08, .27), (.42, .16, .44), rays=2, k=.1, gloss=.1); return m, k, (1, .4, .15)


@kind
def anemone():  # Heteractis magnifica
    m = Mesh(); R = .22; revolve(m, np.array([(.55, -.35), (.60, .10), (.85, .42), (.98, .50), (.80, .52), (.40, .46), (.05, .44)]) * R, 36, None, 0, 0.0); r = np.random.default_rng(1); t = np.linspace(0, 1, 8)
    for i in some(300): q = math.sqrt((i + 1) / len(some(300))); a = 2.39996 * i; b = np.array([q * .95 * math.cos(a), .47 + .05 * (1 - q), q * .95 * math.sin(a)]) * R; o = np.array([math.cos(a), 0, math.sin(a)]) * (.15 + .55 * q * q); l = R * (.42 + .16 * r.random()); w = r.normal(0, .12, 3); tube(m, b + (o + w)[None] * (l * t**1.3)[:, None] + np.stack([0 * t, l * t * (1.05 - .35 * q), 0 * t], -1), np.interp(t, [0, .8, .95, 1], [.032, .026, .030, .010]) * R * thick(), 5, cap=False)
    k = Skin((.42, .10, .34), (.46, .12, .36), (.40, .10, .30), gloss=.3); k.fins((.34, .27, .14), (.62, .56, .36), rays=2, k=.05, gloss=.3); return m, k, (1, .3, .08)


@kind
def giantclam():
    m = Mesh(); L = .75; a = np.linspace(0, math.pi, 61); u = np.linspace(0, 1, 16)
    for z in (1, -1): wave = .16 * np.abs(np.sin(a * 2.5)); rim = np.stack([.5 * np.cos(a), .30 * np.sin(a)**.5 + wave * .45 + .08, z * (.05 + .10 * wave / .16)], -1); root = np.stack([.36 * np.cos(a), -.08 - .05 * np.sin(a), z * .02 + 0 * a], -1); p = root[:, None] * (1 - u)[None, :, None] + rim[:, None] * u[None, :, None]; p[..., 2] += z * (.21 * np.sin(u * 2.5) * (np.sin(a)[:, None]**.4) * (1 + .22 * np.cos(a[:, None] * 5))); m.grid(p * L, np.stack(np.broadcast_arrays((.004 + .992 * a / math.pi)[:, None], (4 + 246 * u)[None] / H), -1)); q = np.linspace(0, 1, 7); inner = rim * [.86, .92, .1]; p = rim[:, None] * (1 - q)[None, :, None] + inner[:, None] * q[None, :, None]; p[..., 1] += .035 * np.sin(q * math.pi)[None]; m.grid(p * L, fin_uv(*np.broadcast_arrays((a / math.pi)[:, None], q[None])), .15, 2)
    k = Skin((.50, .47, .40), (.52, .49, .42), (.46, .42, .35), gloss=.2, rough=.25); k.put(ease(.3, 0, (V * 26) % 1), (.30, .27, .22), .5); x, y = np.meshgrid(np.arange(W) / W, np.arange(H - BODY) / (H - BODY)); d, _ = cells(W, H - BODY, 70, 12, 8); c = mixc(np.broadcast_to(rgb(.05, .16, .30), (H - BODY, W, 3)), rgb(.30, .22, .07), ease(.4, .65, noise(W, H - BODY, 12, 5, 3))); k.fin = mixc(c, rgb(.05, .62, .72), ease(.26, .12, d) * .9); k.fg[:] = .6; return m, k, (1, .3, .08)


@kind
def seastar():  # Linckia laevigata
    m = Mesh(); n = 121; a = np.linspace(0, 2 * math.pi, n); arm = np.abs(((a / (2 * math.pi) * 5) % 1) - .5) * 2; u = np.linspace(0, 1, 12); R = .034 + .116 * arm**4.5
    for sg, h in ((1, .024), (-1, .004)): p = np.stack([R[:, None] * u[None] * np.cos(a)[:, None], .006 + sg * h * np.sqrt(np.clip(1 - u**3, 0, 1))[None] * (1 - .35 * arm[:, None] * u[None]), R[:, None] * u[None] * np.sin(a)[:, None]], -1); m.grid(p, np.stack(np.broadcast_arrays((.004 + .992 * a / 6.2832)[:, None], (4 + 246 * u)[None] / H), -1))
    k = Skin((.03, .10, .42), (.04, .13, .50), (.05, .15, .50), gloss=.3, rough=.2); return m, k, (1, .3, .1)


@kind
def urchin():  # Diadema setosum
    m = Mesh(); revolve(m, np.array([(.001, .055), (.03, .05), (.045, .025), (.03, 0), (.001, -.004)]), 20, None, 0, 0.0); r = np.random.default_rng(1)
    for i in some(150): z = 1 - 1.55 * (i + .5) / len(some(150)); a = 2.39996 * i; d = np.array([math.sqrt(1 - z * z) * math.cos(a), z, math.sqrt(1 - z * z) * math.sin(a)]); l = .09 + .11 * r.random(); tube(m, [d * .04 + [0, .025, 0], d * (.04 + l) + [0, .025, 0]], np.array([.0016, .0003]) * thick(), 4, flex=[0, .4], cap=False)
    k = Skin((.012, .010, .014), (.014, .012, .018), (.012, .010, .014), gloss=.6); k.fins((.014, .012, .018), rays=1, k=0, gloss=.6); return m, k, (1, .5, .25)


@kind
def barrelsponge():  # Xestospongia muta
    m = Mesh(); a = np.linspace(0, 2 * math.pi, 121); prof = np.array([(.30, 0), (.42, .25), (.50, .55), (.47, .85), (.40, 1.0), (.33, .98), (.30, .8), (.24, .4), (.001, .3)]); s = np.linspace(0, 1, 34); r, y = (np.interp(s, np.linspace(0, 1, len(prof)), prof[:, i]) for i in (0, 1)); rib = 1 + (.10 * np.abs(np.sin(a * 11 + .8 * np.sin(a * 3)))[None] + .03 * np.sin(a * 37)[None]) * ease(.62, .4, s)[:, None]; u = np.where(a <= math.pi, a / math.pi, 2 - a / math.pi); m.grid(np.stack([r[:, None] * np.cos(a)[None] * rib, y[:, None] + .02 * np.sin(a * 4)[None] * y[:, None], r[:, None] * np.sin(a)[None] * rib], -1), np.stack(np.broadcast_arrays((.004 + .992 * u)[None], (4 + 246 * s)[:, None] / H), -1)); k = Skin((.30, .13, .10), (.34, .15, .11), (.05, .03, .025), (.4, .62), gloss=.1, rough=.4); return m, k, (1, .3, .08)


@kind
def seapen():  # Umbellula, the deep sea pen
    k = Skin((.70, .42, .30), (.72, .45, .32), (.70, .42, .30), gloss=.4); k.fins((.66, .36, .26), (.80, .55, .42), rays=2, k=.05); m = Mesh(); s = np.linspace(0, 1, 24); st = np.stack([.10 * np.sin(s * 2.2), .95 * s, .03 * np.sin(s * 4)], -1); tube(m, st, np.interp(s, [0, .06, .2, 1], [.012, .012, .0045, .0035]), 6, flex=[0, .5]); e = st[-1]; t = np.linspace(0, 1, 8)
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
    v, f = rough(m, (.16, .05), (.55, .10), .050, .45); k = Skin((.05, .045, .04), (.06, .052, .045), (.05, .045, .04), gloss=.15, rough=.5); n = noise(W, BODY, 18, 12, 4); k.put(ease(.55, .70, n), (.34, .17, .05), .75); k.put(ease(.60, .72, noise(W, BODY, 30, 20, 7)), (.50, .47, .40), .6); return stony(v, f, k, (6, .5)), k, (1, .3, .08)


@kind
def kelp(k=None):  # stands in until Terra grows it: a stalk of Macrocystis with blades and floats
    if k is None: k = Skin((.10, .075, .012), (.12, .09, .015), (.10, .075, .012), gloss=.5); k.fins((.13, .095, .014), (.19, .15, .025), rays=12, k=.25, gloss=.5)
    m = Mesh(); H1 = 14.0; r = np.random.default_rng(3); s = np.linspace(0, 1, 40)
    for g in range(3):
        a = 2.1 * g; st = np.stack([.10 * math.cos(a) + .5 * s * math.cos(a) + .15 * np.sin(s * 9 + g), H1 * (1 - .12 * g) * s, .10 * math.sin(a) + .5 * s * math.sin(a) + .15 * np.cos(s * 8 + g)], -1); tube(m, st, .009, 5, flex=[0, 1])
        for i in range(46): u = .05 + .94 * i / 46; c = np.array([np.interp(u, s, st[:, j]) for j in range(3)]); b = 2.4 * i + g; d = np.array([math.cos(b), .35, math.sin(b)]); l = .55 + .25 * r.random(); t = np.linspace(0, 1, 8); w = .10 * np.sin(np.clip(t * .93 + .07, 0, 1) * math.pi)**.7; x = np.array([-math.sin(b), .3, math.cos(b)]); q = c + d[None] * (l * t)[:, None] - np.stack([0 * t, .30 * l * t**2, 0 * t], -1); e = np.linspace(-1, 1, 4); p = q[:, None] + x * (w[:, None] * e[None])[..., None] + np.array([0, 1, 0]) * (.02 * np.sin(t * 16)[:, None] * e[None])[..., None]; m.grid(p, fin_uv(*np.broadcast_arrays(np.abs(e)[None], t[:, None])), np.broadcast_to(u + 0 * t[:, None], (8, 4)), 2); tube(m, c + d[None] * (np.linspace(0, .09, 5))[:, None], [.005, .022, .027, .020, .004], 6, flex=[u, u])
    return m, k, (1, .3, .08)


@kind
def seagrass():  # stands in until Terra grows it: Posidonia oceanica
    k = Skin((.05, .09, .02), (.05, .09, .02), (.05, .09, .02)); k.fins((.045, .085, .018), (.10, .13, .035), rays=5, k=.2, gloss=.4); m = Mesh(); r = np.random.default_rng(1); t = np.linspace(0, 1, 8)
    for i in range(46): a = 2.4 * i; d = .32 * math.sqrt(i / 46); l = .45 + .35 * r.random(); b = r.random() * 6.28; lean = r.normal(0, .22, 2); c = np.stack([d * math.cos(a) + lean[0] * l * t**2, l * t * (1 - .12 * t), d * math.sin(a) + lean[1] * l * t**2], -1); x = np.array([math.cos(b), 0, math.sin(b)]) * .0048; p = np.stack([c - x * (1 - .5 * t**6)[:, None], c + x * (1 - .5 * t**6)[:, None]], 1); m.grid(p, fin_uv(*np.broadcast_arrays(np.array([0, 1.])[None], t[:, None])), np.broadcast_to(t[:, None], (8, 2)), 2)
    return m, k, (1, .4, .12)


# ----- bodies the model of a planet asks for -----
# GENESIS gives a computed swimmer its plan, length, height, width and colours. These are the plans at a length of one metre: the
# viewer stretches them to the numbers and mixes the skin: red is the share of the body's colour, green of its second colour, blue
# what stays grey (eyes, the inside of a mouth).
def plan_skin(gloss=.5, seed=1): k = Skin((.80, .0, .0), (.62, .26, .0), (.16, .74, .03), (.30, .60), gloss=gloss, seed=seed, rough=.14); k.iris = rgb(.10, .55, .02); k.pupil = .50; return k


@kind
def plan_finned():  # two pairs of side fins, one on the back, one tail
    k = plan_skin(.55).scales(58, 30, .26).mouth(.06, .60, .4, .7).gill(.235, .55, 1, .25, .82, bend=.03).line(.40, .06, .35); k.put(ease(.62, .30, cells(W, BODY, 30, 13, 21)[0]) * ease(.52, .25, V) * ease(.18, .30, S), (.30, .02, .0), .55); k.fins((.52, .20, .0), (.20, .70, .02), rays=30, k=.4)
    m, k, l = fish(1.0, [(0, .0), (.05, .050), (.16, .108), (.32, .135), (.55, .115), (.80, .055), (.95, .030), (1, .030)], [(0, -.02), (.05, -.052), (.16, -.095), (.32, -.115), (.55, -.10), (.80, -.05), (.95, -.030), (1, -.030)], [(0, .012), (.06, .045), (.18, .080), (.34, .090), (.6, .066), (.85, .024), (1, .010)], k, (.115, .36, .0215), [(.30, .66, [.02, .105, .085, .05, .015], .7)], [(.62, .82, [.02, .075, .05, .01], .7)], (.21, .165, .62, 1), (.26, .60, .20, .085, .18), None)
    for z in (1, -1): c = np.array([-.06, -.092, z * .035]); sheet(m, [c + [.045, 0, 0], c - [.045, 0, 0]], [c + [-.055, -.10, z * .075], c + [-.125, -.085, z * .070], c + [-.10, -.02, z * .03]], 12, 5, .004, 1)
    return m, k, l


@kind
def plan_tentacled():  # a soft body with eight arms below the head: it stands upright and lives by its arms
    k = plan_skin(.5, 4); k.put(ease(.50, .72, noise(W, BODY, 34, 20, 3, 3)), (.22, .72, .0), .75); k.put(ease(.16, .04, cells(W, BODY, 60, 30, 5)[0]), (.95, .0, .0), .45); k.fins((.60, .22, .0), (.16, .74, .02), rays=26, k=.16, gloss=.45); k.pupil = .44; m = Mesh(); R = .165
    q = np.array([(.001, 3.55), (.28, 3.48), (.62, 3.20), (.90, 2.62), (1.0, 1.95), (.90, 1.30), (.66, .88), (.60, .62), (.70, .30), (.72, .0), (.55, -.28), (.02, -.36)]); i, j = np.arange(len(q)), np.linspace(0, len(q) - 1, 45); revolve(m, np.stack([curve(np.stack([i, q[:, c]], -1), j) for c in (0, 1)], -1) * R, 44, None, 0, 0.0)
    for z in (1, -1): ball(m, np.array([.14, .42, z * .60]) * R, .24 * R, eye_uv, 3, 16, (.3, .05, z), .8)
    arms(m, 8, 3.1 * R, .17 * R, .50 * R, -.05 * R, .42, .30, .55, seed=4, hang=.86); return m, k, (1, .3, .08)


@kind
def plan_radial():  # a bell with a ring of tentacles; the height is that of the bell, the size is its width
    k = bell((.50, .26, .06), (.62, .20, .05), (.30, .56, .08)); k.put(ease(.35, 0, .5 + .5 * np.cos(S * 2 * math.pi * 16)) * ease(.22, .42, V), (.95, .02, .0), .6); k.put(ease(.16, .02, V), (.10, .80, .06), .6); k.fins((.45, .42, .06), rays=3, k=.1); return jelly(.5, [(.001, .62), (.22, .60), (.48, .52), (.74, .35), (.92, .12), (1, -.05), (.95, -.10), (.84, .02), (.62, .20), (.34, .32), (.05, .36)], k, 72, 16, (4, 1.0, .13, -.24), (24, 2.2, .020, -.06, .965), 16, .02)


@kind
def plan_flippered():  # breathes air: a long body, four flippers, a head on a short neck
    k = plan_skin(.6, 6).mouth(.055, .60, .5, .6); k.put(ease(.60, .30, noise(W, BODY, 26, 16, 12, 3)) * ease(.55, .35, V), (.95, .0, .0), .5); k.fins((.62, .16, .0), (.80, .04, .0), rays=6, k=.10, gloss=.5); k.iris = rgb(.02, .04, .02); m = Mesh()
    at = body(m, 1.0, [(0, .004), (.03, .036), (.10, .066), (.17, .064), (.23, .066), (.36, .118), (.52, .128), (.74, .080), (.92, .026), (1, .008)], [(0, -.012), (.03, -.040), (.10, -.054), (.17, -.056), (.23, -.070), (.36, -.112), (.52, -.118), (.74, -.072), (.92, -.024), (1, -.008)], [(0, .008), (.03, .030), (.10, .058), (.17, .056), (.23, .064), (.36, .108), (.52, .116), (.74, .072), (.92, .026), (1, .008)], 1.0, 72, 32)
    for z in (1, -1):
        c = at(.085, .30 * math.pi); c[2] = abs(c[2]) * z * .95; ball(m, c, .0165, eye_uv, 3, 14, (.25, .15, z), .6)
        for x, l, w, sw in ((.17, .34, .085, .16), (-.20, .24, .070, .16)): b = np.array([[x + w / 2, -.045, z * .080], [x - w / 2, -.045, z * .080]]); sheet(m, b, np.array([[x - sw * .5, -.075, z * (.08 + l * .93)], [x - sw, -.085, z * (.08 + l)], [x - sw * 1.1, -.075, z * (.08 + l * .80)], [x - sw * .9, -.06, z * (.08 + l * .45)]]), 20, 8, 0, 1, (0, 1), thick=.022)
    return m, k, (1, .25, .06)


@kind
def plan_frond():  # a water plant of fronds, one metre tall
    k = plan_skin(); k.fins((.80, .10, .0), (.95, .16, .0), rays=14, k=.3, gloss=.5); m = Mesh(); r = np.random.default_rng(3); s = np.linspace(0, 1, 30)
    for g in range(5):
        a = 1.257 * g; h = 1 - .09 * g; st = np.stack([(.012 + .10 * s**1.5) * math.cos(a) + .012 * np.sin(s * 8 + g), h * s, (.012 + .10 * s**1.5) * math.sin(a) + .012 * np.cos(s * 7 + g)], -1); tube(m, st, np.interp(s, [0, 1], [.0045, .0012]), 5, uvf=None, flex=[0, 1])
        for i in range(34): u = .06 + .93 * i / 34; c = np.array([np.interp(u, s, st[:, j]) for j in range(3)]); b = 2.4 * i + g; d = np.array([math.cos(b), .55, math.sin(b)]); l = (.10 + .05 * r.random()) * (1.15 - .6 * u); t = np.linspace(0, 1, 7); w = .16 * l * np.sin(np.clip(t * .93 + .07, 0, 1) * math.pi)**.7; x = np.array([-math.sin(b), .2, math.cos(b)]); q = c + d[None] * (l * t)[:, None] - np.stack([0 * t, .35 * l * t**2, 0 * t], -1); e = np.linspace(-1, 1, 4); p = q[:, None] + x * (w[:, None] * e[None])[..., None] + np.array([0, 1, 0]) * (.05 * l * np.sin(t * 14)[:, None] * e[None])[..., None]; m.grid(p, fin_uv(*np.broadcast_arrays(np.abs(e)[None], t[:, None])), np.broadcast_to(u + 0 * t[:, None], (7, 4)), 2)
    return m, k, (1, .3, .08)


@kind
def plan_tall():  # fronds of a plant taller than three metres: its leaves do not grow with it. 14 metres, like the kelp
    k = plan_skin(); k.fins((.80, .10, .0), (.95, .16, .0), rays=12, k=.25, gloss=.5); return kelp(k)


@kind
def plan_tuft():  # a tuft of narrow blades, one metre tall
    k = plan_skin(); k.fins((.80, .08, .0), (.92, .20, .0), rays=5, k=.2, gloss=.4); m = Mesh(); r = np.random.default_rng(1); t = np.linspace(0, 1, 9)
    for i in range(40): a = 2.4 * i; d = .10 * math.sqrt(i / 40); l = .72 + .30 * r.random(); b = r.random() * 6.28; out = .10 + .22 * r.random(); c = np.stack([(d + out * l * t**1.8) * math.cos(a), l * t * (1 - .16 * t), (d + out * l * t**1.8) * math.sin(a)], -1); x = np.array([math.cos(b), 0, math.sin(b)]) * .0085; p = np.stack([c - x * (1 - .8 * t**4)[:, None], c + x * (1 - .8 * t**4)[:, None]], 1); m.grid(p, fin_uv(*np.broadcast_arrays(np.array([0, 1.])[None], t[:, None])), np.broadcast_to(t[:, None], (9, 2)), 2)
    return m, k, (1, .4, .12)


REMESHED = ("staghorn", "tablecoral", "smoker")  # one skin without rows: Blender thins it out
if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[2:] or KINDS:
        FINE = 1.0; m, skin, levels = KINDS[name]()
        if name not in REMESHED:
            levels = [m]
            for FINE in (.5, .25): levels.append(KINDS[name]()[0])
            FINE = 1.0
        save(out, name, m, skin, levels)
