"""Pieces the airliners and trains of tools/traffic/models.py are built from: meshes in metres and a sheet of paint they are cut out of.

x to the right side, y up, +z ahead. A mesh is a list of parts; every part has positions, triangles, places on the sheet and a material.
"""
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

PAINT, METAL, RUBBER, GLASS, GEAR, GEAR_RUBBER, BLADE = range(7)      # GEAR*: gone in flight; BLADE turns round the hub
TAU = 2 * math.pi


class Sheet:
    """Colour, and beside it the finish: roughness, light at night, share of the operator's colour. Regions are cut in metres."""
    def __init__(s, size, density, over=2):
        s.size, s.density, s.over = size, density, over; n = size * over
        s.color = Image.new("RGB", (n, n), (150, 152, 155)); s.finish = Image.new("RGB", (n, n), (110, 0, 0))
        s.x = s.y = s.row = 4

    def region(s, w, h, density=None):
        d = density or s.density; pw, ph = math.ceil(w * d), math.ceil(h * d)
        if pw > s.size - 8: raise ValueError(f"a region {pw} px wide does not fit")
        if s.x + pw > s.size - 4: s.x, s.y, s.row = 4, s.y + s.row + 6, 0
        if s.y + ph > s.size - 4: raise ValueError(f"the sheet is full: {s.y + ph} of {s.size}")
        r = Region(s, s.x, s.y, d, w, h); s.x += pw + 6; s.row = max(s.row, ph); return r


class Region:
    def __init__(s, sheet, x, y, d, w, h): s.sheet, s.x, s.y, s.d, s.w, s.h = sheet, x, y, d, w, h

    def uv(s, u, v): return np.stack([(s.x + np.asarray(u, float) * s.d) / s.sheet.size, (s.y + np.asarray(v, float) * s.d) / s.sheet.size], -1)
    def _p(s, u, v): k = s.sheet.over; return ((s.x + u * s.d) * k, (s.y + v * s.d) * k)
    def _paint(s, how, color, finish):
        for im, c in ((s.sheet.color, color), (s.sheet.finish, finish)):
            if c is not None: how(ImageDraw.Draw(im), tuple(int(v) for v in c))

    def fill(s, color, finish=None):
        k = s.sheet.over; m = 3 / s.d; a, b = s._p(-m, -m), s._p(s.w + m, s.h + m); s._paint(lambda d, c: d.rectangle((*a, *b), fill=c), color, finish)
    def rect(s, u0, v0, u1, v1, color, finish=None, round=0):
        a, b = s._p(min(u0, u1), min(v0, v1)), s._p(max(u0, u1), max(v0, v1)); r = round * s.d * s.sheet.over
        s._paint(lambda d, c: d.rounded_rectangle((*a, *b), r, fill=c), color, finish)
    def frame(s, u0, v0, u1, v1, color, width=.02, round=0):
        a, b = s._p(min(u0, u1), min(v0, v1)), s._p(max(u0, u1), max(v0, v1)); k = s.d * s.sheet.over
        s._paint(lambda d, c: d.rounded_rectangle((*a, *b), round * k, outline=c, width=max(1, int(width * k))), color, None)
    def poly(s, pts, color, finish=None): q = [s._p(*p) for p in pts]; s._paint(lambda d, c: d.polygon(q, fill=c), color, finish)
    def line(s, pts, color, width=.012, finish=None):
        q = [s._p(*p) for p in pts]; w = max(1, round(width * s.d * s.sheet.over)); s._paint(lambda d, c: d.line(q, fill=c, width=w), color, finish)
    def disc(s, u, v, r, color, finish=None): a, b = s._p(u - r, v - r), s._p(u + r, v + r); s._paint(lambda d, c: d.ellipse((*a, *b), fill=c), color, finish)
    def pixels(s):
        k = s.sheet.over; return (slice(int(s.y * k), int((s.y + s.h * s.d) * k)), slice(int(s.x * k), int((s.x + s.w * s.d) * k)))
    def weather(s, seed, tone=.05, streaks=.05, low=0.):
        """Dirt: soft spots, streaks along the way, more of it where v is large."""
        rng = np.random.default_rng(seed); at = s.pixels(); a = np.asarray(s.sheet.color).copy(); q = a[at].astype(np.float32); h, w = q.shape[:2]
        def soft(nx, ny): return np.asarray(Image.fromarray((rng.random((max(2, ny), max(2, nx))) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC), np.float32) / 255 - .5
        m = 1 + tone * (soft(int(s.w * .8) + 2, int(s.h * .8) + 2) + .6 * soft(int(s.w * 4) + 2, int(s.h * 4) + 2)) * 2 + streaks * soft(int(s.w * .5) + 2, int(s.h * 14) + 2) * 2
        if low: m -= low * np.linspace(0, 1, h, dtype=np.float32)[:, None] ** 3
        a[at] = np.clip(q * m[..., None], 0, 255).astype(np.uint8); s.sheet.color = Image.fromarray(a)
    def text(s, u, v, words, height, color):
        f = ImageFont.load_default(size=max(8, int(height * s.d * s.sheet.over))); ImageDraw.Draw(s.sheet.color).text(s._p(u, v), words, fill=color, font=f)


class Part:
    def __init__(s, v, f, uv=None, material=PAINT, spot=None):
        s.v = np.asarray(v, float).reshape(-1, 3); s.f = np.asarray(f, int).reshape(-1, 3)
        s.uv = np.tile(spot if spot is not None else (0, 0), (len(s.v), 1)) if uv is None else np.asarray(uv, float).reshape(-1, 2)
        s.material = material; s.n = None

    def moved(s, by): return Part(s.v + np.asarray(by), s.f, s.uv, s.material)
    def mirror(s): return Part(s.v * (-1, 1, 1), s.f[:, ::-1], s.uv, s.material)

    def normals(s):
        """Smooth inside a part, also over the seams of the sheet."""
        if s.n is None:
            a, b, c = (s.v[s.f[:, k]] for k in range(3)); n = np.cross(b - a, c - a)
            _, at = np.unique(np.round(s.v * 1000).astype(int), axis=0, return_inverse=True); at = at.ravel(); total = np.zeros((at.max() + 1, 3))
            for k in range(3): np.add.at(total, at[s.f[:, k]], n)
            s.n = total[at]; s.n /= np.maximum(np.linalg.norm(s.n, axis=1, keepdims=True), 1e-12)
        return s.n


def grid(points, uv=None, material=PAINT, spot=None, flip=False):
    """A net of rows by columns; the outside is where rows x columns points, or the other way with flip."""
    p = np.asarray(points, float); r, c = p.shape[:2]; i = np.arange(r * c).reshape(r, c)
    a, b, d, e = i[:-1, :-1].ravel(), i[:-1, 1:].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel()
    f = np.r_[np.c_[a, d, b], np.c_[b, d, e]]
    if flip: f = f[:, ::-1]
    v = p.reshape(-1, 3); area = np.linalg.norm(np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]), axis=1); f = f[area > 1e-9]
    return Part(v, f, None if uv is None else np.asarray(uv).reshape(-1, 2), material, spot)


def outward(part, centre=None):
    """Turns a closed part inside out when its volume is negative."""
    a, b, c = (part.v[part.f[:, k]] - part.v.mean(0) for k in range(3))
    if np.einsum("ij,ij->i", a, np.cross(b, c)).sum() < 0: part.f = part.f[:, ::-1]
    return part


def lathe(profile, n, axis="z", at=(0, 0, 0), uv=None, material=PAINT, spot=None, flip=False, turn=0.):
    """profile: (along, radius) rows. uv: region, sheet runs along by half the way round."""
    pr = np.asarray(profile, float); a = np.linspace(0, TAU, n + 1) + turn; s, c = np.sin(a), np.cos(a)
    z = np.repeat(pr[:, :1], n + 1, 1); x, y = pr[:, 1:] * s, pr[:, 1:] * c
    p = np.stack({"z": (x, y, z), "x": (z, y, x), "y": (x, z, y)}[axis], -1) + np.asarray(at)
    t = None
    if uv is not None:
        along = np.r_[0, np.cumsum(np.hypot(*np.diff(pr, axis=0).T))]; along *= uv.w / along[-1]; half = np.abs((np.linspace(0, 2, n + 1) + 1) % 2 - 1)
        t = uv.uv(np.repeat(along[:, None], n + 1, 1), np.repeat(half[None] * uv.h, len(pr), 0))
    return grid(p, t, material, spot, flip != (axis != "z"))


def tube(a, b, r, n=8, material=METAL, spot=None, r2=None, caps=True):
    a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; l = np.linalg.norm(d); d /= l
    u = np.cross(d, (0, 1, 0) if abs(d[1]) < .9 else (1, 0, 0)); u /= np.linalg.norm(u); w = np.cross(d, u); t = np.linspace(0, TAU, n + 1)
    ring = np.cos(t)[:, None] * u + np.sin(t)[:, None] * w; r2 = r if r2 is None else r2
    rows = [a + ring * r, b + ring * r2]
    if caps: rows = [np.tile(a, (n + 1, 1)), *rows, np.tile(b, (n + 1, 1))]
    return outward(grid(rows, None, material, spot))


def box(lo, hi, material=METAL, spot=None, uv=None, taper=0.):
    """Six faces of their own, so the edges stay sharp. uv: a point of the sheet, or a region laid on the sides."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float); c = (lo + hi) / 2; out = []
    for k in range(3):
        for s in (-1, 1):
            i, j = (k + 1) % 3, (k + 2) % 3; q = np.empty((2, 2, 3))
            for a in (0, 1):
                for b in (0, 1): q[a, b, k] = (lo, hi)[s > 0][k]; q[a, b, i] = (lo, hi)[a][i]; q[a, b, j] = (lo, hi)[b][j]
            if taper: q[..., 0] = c[0] + (q[..., 0] - c[0]) * np.where(q[..., 1] > c[1], 1 - taper, 1)
            t = None if uv is None else uv.uv(q[..., 2] - lo[2], np.clip(hi[1] - q[..., 1], 0, uv.h)) if k == 0 else np.tile(uv.uv(.05, .05), (2, 2, 1))
            out.append(grid(q, t, material, spot, flip=s > 0))
    return join(out)


def join(parts):
    """One part of many of one material; normals stay each its own."""
    v, f, uv, n, k = [], [], [], [], 0
    for p in parts: v.append(p.v); f.append(p.f + k); uv.append(p.uv); n.append(p.normals()); k += len(p.v)
    q = Part(np.concatenate(v), np.concatenate(f), np.concatenate(uv), parts[0].material); q.n = np.concatenate(n); return q


def occlusion(parts, rays, reach, seed=1):
    """Open sky over every vertex, 0..1, from rays inside the model itself."""
    import bpy      # mathutils comes with it
    from mathutils.bvhtree import BVHTree
    v = np.concatenate([p.v for p in parts]); n = np.concatenate([p.normals() for p in parts]); k = np.cumsum([0] + [len(p.v) for p in parts]); f = np.concatenate([p.f + a for p, a in zip(parts, k)])
    tree = BVHTree.FromPolygons(v.tolist(), f.tolist()); rng = np.random.default_rng(seed); d = rng.normal(size=(rays, 3)); d /= np.linalg.norm(d, axis=1, keepdims=True)
    key, at = np.unique(np.round(np.c_[v * 200, n * 8]).astype(int), axis=0, return_index=True); back = np.unique(np.round(np.c_[v * 200, n * 8]).astype(int), axis=0, return_inverse=True)[1].ravel(); out = np.ones(len(key))
    for i, a in enumerate(at):
        w = d + n[a]; o = (v[a] + n[a] * .02).tolist(); hit = 0
        for q in w.tolist():
            if tree.ray_cast(o, q, reach)[0] is not None: hit += 1
        out[i] = 1 - hit / rays
    return out[back]
