"""What the famous buildings of the towns are put together from (docs/landmarks.md): walls with openings, mouldings, arches, domes, in metres.

A building is written once and grown at several details: `B.fine(x)` tells whether a thing of x metres is still worth its triangles, `B.round(n)` how
many sides a round thing gets. Every point carries its place on the stuff in metres, so bricks stay bricks at any size of a wall.
No light and no shadow is baked in: the engine has both.
"""
import math

import bpy  # noqa: F401  mathutils comes with it
import numpy as np
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

FOOT = 2.5
STUFFS = ('brick', 'plaster', 'ashlar', 'paint', 'seam', 'scales', 'gold', 'lead', 'glass', 'iron', 'flowers', 'rubble', 'wood', 'copper', 'concrete', 'cast', 'lime', 'panel', 'incertum', 'basalt', 'tiles')
ID = {n: i for i, n in enumerate(STUFFS)}
SMALL = (.0, .16, .45, 3., 6.)       # what is thinner is left out, by detail
SIDES = (1., .55, .3, .16, .1)


def srgb(h):
    """'#rrggbb' as the eye sees it to linear."""
    c = np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)]) / 255
    return tuple(np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4))


class Frame:
    """A flat place in space: x to the right, y up, z out of the wall."""

    def __init__(self, at, right, up, out=None):
        self.at, self.x, self.y = (np.asarray(v, float) for v in (at, right, up))
        self.z = np.cross(self.x, self.y) if out is None else np.asarray(out, float)

    def __call__(self, x, y, z=0.):
        return self.at + self.x * x + self.y * y + self.z * z

    def move(self, x=0, y=0, z=0):
        return Frame(self(x, y, z), self.x, self.y, self.z)

    def lean(self, angle):
        """Turned back about its own foot, radians."""
        c, s = math.cos(angle), math.sin(angle)
        return Frame(self.at, self.x, self.y * c - self.z * s, self.z * c + self.y * s)


def wall(a, b, z=0.):
    """The frame of a wall from a to b as seen from outside, its zero at the middle of the foot: a is on the left."""
    a, b = np.array([*a[:2], z], float), np.array([*b[:2], z], float)
    x = (b - a) / np.linalg.norm(b - a)
    return Frame((a + b) / 2, x, (0, 0, 1)), float(np.linalg.norm(b - a))


def arc(r, a0, a1, n, x=0., y=0., ry=None):
    ry = r if ry is None else ry
    return [(x + r * math.cos(t), y + ry * math.sin(t)) for t in np.linspace(a0, a1, n + 1)]


def rect(w, h, x=0., y=0.):
    """Width and height, x the middle, y the foot."""
    return [(x - w / 2, y), (x + w / 2, y), (x + w / 2, y + h), (x - w / 2, y + h)]


def arch(w, h, x=0., y=0., n=12, point=0.):
    """An opening w wide whose sides are h high under a round head; point > 0: a pointed one, how far its centres move out in halves of w."""
    r = w / 2
    if point <= 0:
        return [(x - r, y), (x + r, y)] + [(p, q) for p, q in arc(r, 0, math.pi, n, x, y + h)]
    R = r * (1 + point); a = math.acos((R - r) / R); half = max(n // 2, 2)
    right = arc(R, 0, a, half, x + r - R, y + h)
    return [(x - r, y), (x + r, y)] + right + [(2 * x - p, q) for p, q in right[-2::-1]]


def keel(w, h, n=10, x=0., y=0., tip=.28):
    """A kokoshnik: a round head drawn up into a point, w wide, h high in all."""
    out = []
    for t in np.linspace(0, math.pi, n + 1):
        c, s = math.cos(t), math.sin(t)
        out.append((x + w / 2 * c, y + (h * (1 - tip)) * s + h * tip * max(0, 1 - abs(c) / .42) ** 1.6))
    return out


def ring(n, r, turn=0., at=(0, 0)):
    """Corners of a regular polygon, counterclockwise; r to the corner."""
    return [(at[0] + r * math.cos(turn + 2 * math.pi * k / n), at[1] + r * math.sin(turn + 2 * math.pi * k / n)) for k in range(n)]


def grow(poly, d):
    """A closed counterclockwise outline moved outwards by d, corners mitred."""
    p = np.asarray(poly, float)[:, :2]; e = np.roll(p, -1, 0) - p; e /= np.linalg.norm(e, axis=1)[:, None]
    n = np.stack([e[:, 1], -e[:, 0]], 1); m = np.roll(n, 1, 0)
    k = 1 + (n * m).sum(1); return p + (n + m) / np.maximum(k, .25)[:, None] * d


class Build:
    def __init__(self, detail=0):
        self.detail, self.small = detail, SMALL[detail]
        self.p, self.n, self.uv, self.c, self.m, self.f = [], [], [], [], [], []; self.count = 0; self.shift = (0., 0., 0.); self.foot = FOOT; self.deep = -math.inf      # what stands lower than `deep` is where it should be and is not drawn down

    def fine(self, size):
        return size >= self.small

    def round(self, n, least=4):
        return max(least, int(round(n * SIDES[self.detail])))

    # ---- raw
    def add(self, points, normals, uvs, faces, stuff, color, gloss=1.):
        points = np.asarray(points, float).reshape(-1, 3); k = len(points)
        color = np.asarray(color, float); color = np.broadcast_to(color, (k, 3)) if color.ndim == 1 else color
        self.p.append(points); self.n.append(np.broadcast_to(np.asarray(normals, float), (k, 3))); self.uv.append(np.asarray(uvs, float).reshape(-1, 2))
        self.c.append(np.column_stack([color, np.full(k, gloss)])); self.m.append(np.full(k, ID[stuff])); self.f.append(np.asarray(faces, int).reshape(-1, 3) + self.count); self.count += k

    def quad(self, a, b, c, d, stuff, color, uv=None, gloss=1.):
        """Counterclockwise from outside."""
        a, b, c, d = (np.asarray(v, float) for v in (a, b, c, d)); n = np.cross(c - a, d - b); l = np.linalg.norm(n)
        if l < 1e-9:
            return
        if uv is None:
            u, v = np.linalg.norm(b - a), np.linalg.norm(d - a); uv = [(0, 0), (u, 0), (u, v), (0, v)]
        self.add([a, b, c, d], n / l, uv, [(0, 1, 2), (0, 2, 3)], stuff, color, gloss)

    # ---- flat things on a frame
    def face(self, frame, outline, holes=(), z=0., stuff='plaster', color=(.8, .8, .8), at=(0., 0.), gloss=1.):
        loops = [list(outline)] + [list(h) for h in holes]; flat = [q for l in loops for q in l]
        t = tessellate_polygon([[Vector((x, y, 0)) for x, y in l] for l in loops]); q = np.asarray(flat, float); tri = np.asarray(t, int).reshape(-1, 3)
        if not len(tri):
            return
        a, b, c = q[tri[:, 0]], q[tri[:, 1]], q[tri[:, 2]]; s = (b - a)[:, 0] * (c - a)[:, 1] - (b - a)[:, 1] * (c - a)[:, 0]; tri = np.where(s[:, None] < 0, tri[:, ::-1], tri)
        self.add([frame(x, y, z) for x, y in flat], frame.z, q + np.asarray(at), tri, stuff, color, gloss)

    def sides(self, frame, loop, z0, z1, stuff, color, inside=False, smooth=False, closed=True, gloss=1.):
        """The rim of an outline between two depths; inside: of a hole."""
        q = np.asarray(loop, float); area = np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1])
        if (area < 0) != inside:
            q = q[::-1]
        k = len(q); s = 0.
        for i in range(k if closed else k - 1):
            a, b = q[i], q[(i + 1) % k]; l = float(np.hypot(*(b - a)))
            if l > 1e-6:
                self.quad(frame(*a, z0), frame(*b, z0), frame(*b, z1), frame(*a, z1), stuff, color, [(s, z0), (s + l, z0), (s + l, z1), (s, z1)], gloss)
            s += l

    def slab(self, frame, outline, z0, z1, stuff, color, holes=(), at=(0., 0.), rim=None, gloss=1.):
        """A plate on a wall: its face at z1, its rims down to z0."""
        self.face(frame, outline, holes, z1, stuff, color, at, gloss); r = rim or color
        self.sides(frame, outline, z0, z1, stuff, r, gloss=gloss)
        for h in holes:
            self.sides(frame, h, z0, z1, stuff, r, True, gloss=gloss)

    def hood(self, frame, outer, inner, z0, z1, stuff, color, gloss=1.):
        """A band between two outlines of equal length that start and end on the same line: an archivolt."""
        o, i = np.asarray(outer, float), np.asarray(inner, float); so = 0.
        for k in range(len(o) - 1):
            l = float(np.hypot(*(o[k + 1] - o[k]))); w = float(np.hypot(*(o[k] - i[k])))
            self.quad(frame(*i[k], z1), frame(*o[k], z1), frame(*o[k + 1], z1), frame(*i[k + 1], z1), stuff, color, [(0, so), (w, so), (w, so + l), (0, so + l)], gloss)
            self.quad(frame(*o[k], z1), frame(*o[k], z0), frame(*o[k + 1], z0), frame(*o[k + 1], z1), stuff, color, [(0, so), (z1 - z0, so), (z1 - z0, so + l), (0, so + l)], gloss)
            self.quad(frame(*i[k], z0), frame(*i[k], z1), frame(*i[k + 1], z1), frame(*i[k + 1], z0), stuff, color, [(0, so), (z1 - z0, so), (z1 - z0, so + l), (0, so + l)], gloss)
            so += l
        for k in (0, -1):
            a, b = (i[k], o[k]) if k else (o[k], i[k]); self.quad(frame(*a, z0), frame(*b, z0), frame(*b, z1), frame(*a, z1), stuff, color, gloss=gloss)

    def box(self, frame, x0, x1, y0, y1, z0, z1, stuff, color, back=False, gloss=1.):
        c = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; self.slab(frame, c, z0, z1, stuff, color, gloss=gloss)
        if back:
            self.quad(frame(x1, y0, z0), frame(x0, y0, z0), frame(x0, y1, z0), frame(x1, y1, z0), stuff, color, gloss=gloss)

    # ---- things that go round
    def prism(self, poly, z0, z1, stuff, color, top=True, gloss=1.):
        q = np.asarray(poly, float); k = len(q); s = 0.
        for i in range(k):
            a, b = q[i], q[(i + 1) % k]; l = float(np.hypot(*(b - a))); self.quad((*a, z0), (*b, z0), (*b, z1), (*a, z1), stuff, color, [(s, z0), (s + l, z0), (s + l, z1), (s, z1)], gloss); s += l
        if top:
            self.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), [tuple(v) for v in q], (), 0, stuff, color, gloss=gloss)

    def moulding(self, poly, profile, stuff, color, gloss=1.):
        """A cornice round an outline: profile of (out, height), from below upwards."""
        rows = [(grow(poly, d), z) for d, z in profile]; k = len(poly); v = 0.
        for (a, za), (b, zb), (da, _), (db, _) in zip(rows, rows[1:], profile, profile[1:]):
            h = math.hypot(zb - za, db - da); s = 0.
            for i in range(k):
                j = (i + 1) % k; l = float(np.hypot(*(a[j] - a[i]))); self.quad((*a[i], za), (*a[j], za), (*b[j], zb), (*b[i], zb), stuff, color, [(s, v), (s + l, v), (s + l, v + h), (s, v + h)], gloss); s += l
            v += h

    def lathe(self, at, profile, n, stuff, color, turn=0., smooth=True, gloss=1., z=0.):
        """Round about an upright line; profile of (radius, height) from below upwards."""
        q = np.asarray(profile, float); a = turn + np.linspace(0, 2 * math.pi, n + 1); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))]); big = q[:, 0].max()
        P = np.stack([at[0] + q[:, None, 0] * np.cos(a), at[1] + q[:, None, 0] * np.sin(a), np.broadcast_to(z + q[:, None, 1], (len(q), n + 1))], -1)
        U = np.stack(np.broadcast_arrays((a - turn) * big, s[:, None]), -1); self.grid(P, U, stuff, color, smooth, gloss)

    def grid(self, P, U, stuff, color, smooth=True, gloss=1.):
        """Points of rows upwards and columns to the right as seen from outside."""
        r, c = P.shape[:2]; col = np.asarray(color, float)
        i, j = np.meshgrid(np.arange(r - 1), np.arange(c - 1), indexing='ij'); i, j = i.ravel(), j.ravel()
        if smooth:
            du = np.gradient(P, axis=1); dv = np.gradient(P, axis=0)
            if np.allclose(P[:, 0], P[:, -1]):
                du[:, 0] = du[:, -1] = (P[:, 1] - P[:, -2]) / 2
            n = np.cross(du, dv); l = np.linalg.norm(n, axis=-1, keepdims=True); n = n / np.maximum(l, 1e-12); k = lambda a, b: a * c + b
            self.add(P.reshape(-1, 3), n.reshape(-1, 3), U.reshape(-1, 2), np.stack([k(i, j), k(i, j + 1), k(i + 1, j + 1), k(i, j), k(i + 1, j + 1), k(i + 1, j)], 1).reshape(-1, 3), stuff, col.reshape(-1, 3) if col.ndim == 3 else col, gloss); return
        a, b, d, e = P[i, j], P[i, j + 1], P[i + 1, j + 1], P[i + 1, j]; n = np.cross(d - a, e - b); l = np.linalg.norm(n, axis=1); ok = l > 1e-9; n = n[ok] / l[ok, None]; k = int(ok.sum())
        if k:
            t = np.arange(k)[:, None] * 4; f = np.concatenate([t + (0, 1, 2), t + (0, 2, 3)], 1)
            cc = np.repeat(col[i, j][ok], 4, 0) if col.ndim == 3 else col
            self.add(np.stack([a[ok], b[ok], d[ok], e[ok]], 1), np.repeat(n, 4, 0), np.stack([U[i, j][ok], U[i, j + 1][ok], U[i + 1, j + 1][ok], U[i + 1, j][ok]], 1), f, stuff, cc, gloss)

    def tube(self, path, r, n, stuff, color, gloss=1., caps=False):
        """A round bar along points; r a number or one for each point."""
        p = np.asarray(path, float); r = np.broadcast_to(np.asarray(r, float), len(p)); t = np.gradient(p, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]
        u = np.cross(t[0], (0, 0, 1) if abs(t[0][2]) < .9 else (1, 0, 0)); rows = []
        for q, d, k in zip(p, t, r):
            u = u - d * np.dot(u, d); u /= np.linalg.norm(u); w = np.cross(d, u); a = np.linspace(0, 2 * math.pi, n + 1); rows.append(q + k * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * w))
        s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]); a = np.linspace(0, 2 * math.pi * r.max(), n + 1)
        self.grid(np.stack(rows), np.stack(np.broadcast_arrays(a[None], s[:, None]), -1), stuff, color, n > 5, gloss)

    def beam(self, a, b, w, h, stuff, color, up=(0, 0, 1), gloss=1.):
        """A square bar from a to b."""
        a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; l = np.linalg.norm(d)
        if l < 1e-6:
            return
        d /= l; x = np.cross(d, up); m = np.linalg.norm(x)
        if m < 1e-3:
            x = np.cross(d, (1, 0, 0)); m = np.linalg.norm(x)
        x /= m; y = np.cross(x, d); c = [x * w / 2 - y * h / 2, x * w / 2 + y * h / 2, -x * w / 2 + y * h / 2, -x * w / 2 - y * h / 2]
        for i in range(4):
            p, q = c[i], c[(i + 1) % 4]; s = np.linalg.norm(q - p); self.quad(a + q, a + p, b + p, b + q, stuff, color, [(0, 0), (s, 0), (s, l), (0, l)], gloss)

    def globe(self, at, r, n, stuff, color, gloss=1.):
        m = max(n // 2, 3); self.lathe(at[:2], [(r * math.cos(t), r * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, m + 1)], n, stuff, color, gloss=gloss, z=at[2])

    # ---- out
    def arrays(self):
        p, n, uv, c, m, f = (np.concatenate(v) for v in (self.p, self.n, self.uv, self.c, self.m, self.f))
        f = f[np.linalg.norm(np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]), axis=1) > 1e-7]; n = np.where(np.linalg.norm(n, axis=1)[:, None] > .5, n, (0., 0., 1.))
        # The ground is not level: what stands on it goes on below, and the picture on it goes on as it was.
        low = (p[:, 2] < .02) & (p[:, 2] > self.deep); t = f[low[f].any(1) & ~low[f].all(1)]; a, b, d = (p[t[:, k]] for k in range(3)); e1, e2 = b - a, d - a; N = np.cross(e1, e2); l = np.maximum((N * N).sum(1), 1e-18); down = np.array([0, 0, -self.foot])
        u = (np.cross(down, e2) * N).sum(1) / l; v = (np.cross(e1, down) * N).sum(1) / l; move = u[:, None] * (uv[t[:, 1]] - uv[t[:, 0]]) + v[:, None] * (uv[t[:, 2]] - uv[t[:, 0]])
        shift = np.zeros_like(uv)
        for k in range(3):
            q = low[t[:, k]]; shift[t[q, k]] = move[q]
        uv = uv + shift
        return p + low[:, None] * down + self.shift, n, uv, c, m, f
