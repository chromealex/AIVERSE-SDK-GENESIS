"""Ruins over a plan: walls, pavements and roofs in map metres, cut into squares of the ground that each make one model of the Landmarks layer
(docs/land-places.md). Everything is drawn over a flat zero; the lie of the ground is put under it at the end, from the net the viewer smooths too.
"""
import math
import pathlib
import re
import sys

import numpy as np
from shapely.geometry import LineString, box
from shapely.geometry.polygon import orient
from shapely.ops import split, unary_union  # noqa: F401

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent.parent / 'landmarks'))
from kit import Build, Frame, srgb  # noqa: E402

HERE = pathlib.Path(__file__).resolve().parent
FLAT = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0))
LIFT = (.07, .05, .12, .3, .6)          # how far a pavement lies over the ground, by detail: the far ground is a coarse net; the finest over the next one, whose shadow is on it
STEPS = (.75, 1.6, 4., 12., 30.)
CUT = (6., 8., 12., 24., 60.)


class Ground:
    """A net of heights smoothed by a cubic B-spline: the same sum as net() of examples/planet/Patches.h."""

    def __init__(self, path, x0, y0, step, nx, ny):
        text = re.sub(r'//.*', '', pathlib.Path(path).read_text(encoding='utf-8')); self.h = np.array([float(v) for v in re.findall(r'-?\d+', text)]).reshape(ny, nx) / 100; self.at = x0, y0, step

    def __call__(self, x, y):
        x0, y0, s = self.at; u = (np.asarray(x, float) - x0) / s; v = (np.asarray(y, float) - y0) / s; ny, nx = self.h.shape; i, j = np.floor(u).astype(int), np.floor(v).astype(int); a, b = u - i, v - j
        w = lambda t: ((1 - t) ** 3 / 6, (3 * t ** 3 - 6 * t ** 2 + 4) / 6, (-3 * t ** 3 + 3 * t ** 2 + 3 * t + 1) / 6, t ** 3 / 6); wa, wb = w(a), w(b)
        return sum(wb[q] * sum(wa[p] * self.h[np.clip(j + q - 1, 0, ny - 1), np.clip(i + p - 1, 0, nx - 1)] for p in range(4)) for q in range(4))


def cross(a, b):
    """Of two flat vectors."""
    return a[0] * b[1] - a[1] * b[0]


def pieces(shape):
    if shape.is_empty:
        return []
    return [p for p in getattr(shape, 'geoms', [shape]) if p.geom_type == 'Polygon' and p.area > .01]


def lines(shape):
    if shape.is_empty:
        return []
    return [p for p in getattr(shape, 'geoms', [shape]) if p.geom_type == 'LineString' and p.length > .05]


class Lay:
    def __init__(self, detail, square=110.):
        self.detail, self.square, self.part = detail, square, {}

    def fine(self, x):
        return x >= (0, .12, .45, 2.2, 5.)[self.detail]

    def at(self, x, y):
        k = int(math.floor(x / self.square)), int(math.floor(y / self.square))
        if k not in self.part:
            self.part[k] = Build(self.detail)
        return self.part[k]

    def middle(self, k):
        return (k[0] + .5) * self.square, (k[1] + .5) * self.square

    # ---- walls
    def wall(self, line, high, thick=.42, stuff='incertum', color='#8f867a', cap='#91897b', seed=0, ragged=.35, plaster=.35, quoins=True, foot=0.):
        """A ruined wall along a line: a ragged top, scraps of plaster, brick at its ends."""
        p = np.asarray(line, float); d = np.hypot(*np.diff(p, axis=0).T); keep = np.concatenate([[True], d > .05]); p = p[keep]
        if len(p) < 2:
            return
        r = np.random.default_rng(seed & 0xffffffff); level = high * r.uniform(.8, 1.15); total = LineString(p).length
        for n, (a, b) in enumerate(zip(p, p[1:])):
            length = float(np.hypot(*(b - a))); x = (b - a) / length; out = np.array([x[1], -x[0]]); k = max(1, int(round(length / STEPS[self.detail])))
            # A run longer than a square goes in pieces, each to its own square.
            cuts = np.linspace(0, k, max(1, int(math.ceil(length / 40))) + 1).round().astype(int); s = np.linspace(0, length, k + 1); coarse = np.interp(s, np.linspace(0, length, max(2, int(length / 2.6) + 2)), r.normal(0, 1, max(2, int(length / 2.6) + 2)))
            top = level * (1 + ragged * .32 * coarse) + (r.normal(0, .05, k + 1) if self.detail == 0 else 0); step = np.repeat(r.normal(0, .16, k // 3 + 1), 3)[:k + 1] if self.detail == 0 else 0; top = np.maximum(top + step * ragged * 2, .35 * high) + foot
            tone = np.exp(r.normal(0, .05, k + 1) + np.interp(s, np.linspace(0, length, int(length / 5) + 2), r.normal(0, .12, int(length / 5) + 2))); half = thick / 2; e0, e1 = (half if n else 0), (half if n < len(p) - 2 else 0)
            col = np.asarray(srgb(color))[None] * tone[:, None]; capc = np.asarray(srgb(cap))[None] * tone[:, None]
            for c0, c1 in zip(cuts, cuts[1:]):
                if c1 <= c0:
                    continue
                q = np.arange(c0, c1 + 1); base = a + x * s[q][:, None]; B = self.at(*(a + x * (s[c0] + s[c1]) / 2)); m = len(q); t = s[q].copy()
                if c0 == 0:
                    base[0] -= x * e0; t[0] -= e0
                if c1 == k:
                    base[-1] += x * e1; t[-1] += e1
                for side in (1, -1):
                    f = base + out * half * side; row = np.stack([np.column_stack([f, np.zeros(m)]), np.column_stack([f, top[q]])]); u = np.stack([np.column_stack([t * side, np.zeros(m)]), np.column_stack([t * side, top[q]])]); cc = np.stack([col[q] * .8, col[q]])
                    if side < 0:
                        row, u, cc = row[:, ::-1], u[:, ::-1], cc[:, ::-1]
                    B.grid(row, u + n * 7.3, stuff, cc, True, .35)
                w = half + (.02 if self.detail == 0 else 0)
                row = np.stack([np.column_stack([base + out * w, top[q]]), np.column_stack([base - out * w, top[q] + (r.normal(0, .03, m) if self.detail == 0 else 0)])]); B.grid(row, np.stack([np.column_stack([t, np.zeros(m)]), np.column_stack([t, np.full(m, thick)])]), 'concrete', np.stack([capc[q]] * 2), True, .2)
                if c0 == 0 and self.detail < 4:
                    self.end(B, base[0], -x, out, half, top[0], color)
                if c1 == k and self.detail < 4:
                    self.end(B, base[-1], x, out, half, top[-1], color)
            if quoins and self.fine(.4) and length > 1.2:
                for first, at, way in ((n == 0, a, x), (n == len(p) - 2, b, -x)):
                    if first and r.uniform() < .55:
                        h = high * r.uniform(.75, 1.05) + foot; f = Frame((*(at - way * .02), 0), (*way, 0), (0, 0, 1)); w = r.uniform(.42, .62); B = self.at(*at); c = srgb(('#a5705a', '#9c7a62', '#b39a78')[r.integers(3)]); B.box(f, 0, w, 0, h, -half - .03, half + .03, 'brick' if r.uniform() < .7 else 'rubble', c, True, .4); g = Frame((*(at - way * .02), h), (*way, 0), (*out, 0)); g.z = np.array([0, 0, 1.])
                        z = half + .03; B.quad(g(0, -z), g(w, -z), g(w, z), g(0, z), 'concrete', srgb(cap)) if np.dot(np.cross(np.subtract(g(w, -z), g(0, -z)), np.subtract(g(0, z), g(0, -z))), (0, 0, 1)) > 0 else B.quad(g(0, z), g(w, z), g(w, -z), g(0, -z), 'concrete', srgb(cap)); self.end(B, np.array(at) - way * .02, -way, out, z, h, '#a5705a', 'brick')
            if plaster and self.detail < 3 and length > 1.5:
                for side in (1, -1):
                    s0 = r.uniform(0, 3)
                    while s0 < length - .8:
                        run = r.uniform(.9, 4.2)
                        if r.uniform() < plaster:
                            self.scrap(a, x, out * side, half, s0, min(run, length - s0 - .1), high, top, s, r)
                        s0 += run + r.uniform(.3, 4)

    def end(self, B, at, way, out, half, h, color, stuff='incertum'):
        a, b = np.array(at) - out * half, np.array(at) + out * half
        if np.dot(np.cross([*(b - a), 0], [0, 0, 1]), [*way, 0]) < 0:
            a, b = b, a
        B.quad((*a, 0), (*b, 0), (*b, h), (*a, h), stuff, srgb(color), [(0, 0), (2 * half, 0), (2 * half, h), (0, h)], .35)

    def scrap(self, a, x, out, half, s0, run, high, top, s, r):
        """What is left of the plaster: a sheet a finger thick with torn edges, pale, or with the red and ochre of the old painting faded in it."""
        n = max(2, int(run / (.22 if self.detail == 0 else .9))); t = np.linspace(s0, s0 + run, n + 1); lid = np.interp(t, s, top) - .06; bell = np.sin(np.linspace(.12, math.pi - .12, n + 1)) ** .4; up = np.minimum(lid, high * r.uniform(.45, 1.) * bell * np.exp(r.normal(0, .12, n + 1))); low = np.where(r.uniform() < .55, 0, high * r.uniform(.05, .3)) * np.exp(r.normal(0, .25, n + 1)); up = np.maximum(up, low + .03)
        kind = r.uniform(); c = srgb('#c3b8a2' if kind < .72 else '#a8604c' if kind < .87 else '#bd9a62'); f = a + x * t[:, None] + out * (half + .014); side = 1 if cross(x, out) < 0 else -1; row = np.stack([np.column_stack([f, low]), np.column_stack([f, up])]); u = np.stack([np.column_stack([t * side, low]), np.column_stack([t * side, up])]); tone = np.exp(r.normal(0, .04, n + 1))[:, None] * np.asarray(c); cc = np.stack([tone * .86, tone])
        if side < 0:
            row, u, cc = row[:, ::-1], u[:, ::-1], cc[:, ::-1]
        self.at(*(a + x * (s0 + run / 2))).grid(row, u, 'plaster', cc, True, .3)

    # ---- on the ground
    def floor(self, shape, lift, stuff, color, gloss=1., rim=None, spread=.0, seed=0):
        """A sheet on the ground; with a rim (stuff, colour) it has sides down to it."""
        c = CUT[self.detail]; r = np.random.default_rng(seed); base = np.asarray(srgb(color))
        for p in pieces(shape):
            x0, y0, x1, y1 = p.bounds
            for i in range(int(x0 // c), int(x1 // c) + 1):
                for j in range(int(y0 // c), int(y1 // c) + 1):
                    for q in pieces(p.intersection(box(i * c, j * c, (i + 1) * c, (j + 1) * c))):
                        m = q.representative_point(); self.at(m.x, m.y).face(FLAT, list(q.exterior.coords)[:-1], [list(h.coords)[:-1] for h in q.interiors], lift, stuff, base * math.exp(r.normal(0, spread)), gloss=gloss)
            if rim and self.detail < 3:
                p = orient(p)       # outside is on the right all the way
                for ring in (p.exterior, *p.interiors):
                    q = np.array(ring.coords)
                    for a, b in zip(q, q[1:]):
                        l = np.hypot(*(b - a)); t = np.linspace(0, 1, max(1, int(l / 8)) + 1)
                        for u, v in zip(t, t[1:]):
                            if l > .02:
                                c0, c1 = a + (b - a) * u, a + (b - a) * v; self.at(*((c0 + c1) / 2)).quad((*c0, .021), (*c1, .021), (*c1, lift), (*c0, lift), rim[0], srgb(rim[1]), gloss=.5)

    def stone(self, x, y, z, w, d, h, turn, stuff, color, seed=0, n=10, power=3.2, worn=True):
        """A worn block: rounded in plan, its edge taken off."""
        r = np.random.default_rng(seed); n = n if self.detail == 0 else 6; a = np.linspace(0, 2 * math.pi, n, endpoint=False) + .3; q = np.column_stack([np.sign(np.cos(a)) * np.abs(np.cos(a)) ** (2 / power) * w / 2, np.sign(np.sin(a)) * np.abs(np.sin(a)) ** (2 / power) * d / 2]) * r.uniform(.93, 1.06, (n, 1)); c, s = math.cos(turn), math.sin(turn); q = q @ np.array([[c, s], [-s, c]]) + (x, y); m = q.mean(0); rows = [(1., z), (1., z + h * .72), (.93, z + h * .93), (.82, z + h)] if self.detail == 0 and worn else [(1., z), (.95, z + h)]
        P = np.stack([np.column_stack([m + (np.vstack([q, q[:1]]) - m) * k, np.full(n + 1, v)]) for k, v in rows]); B = self.at(x, y); g = np.hypot(*np.diff(np.vstack([q, q[:1]]), axis=0).T).cumsum(); g = np.concatenate([[0], g]); U = np.stack([np.column_stack([g, np.full(n + 1, v)]) for _, v in rows]); col = np.asarray(srgb(color)) * math.exp(r.normal(0, .1)); B.grid(P, U, stuff, col, self.detail == 0, .7); B.face(FLAT, [tuple(v) for v in P[-1, :-1, :2]], (), rows[-1][1], stuff, col, (r.uniform(0, 4), r.uniform(0, 4)), .8)

    # ---- roofs
    def roof(self, shape, high, slope=.27, color='#8e6b58', turn=None, lean=False, over=.35):
        """Tiles over an outline: two planes from a ridge along its longer side, or one."""
        for p in pieces(shape):
            rect = np.array(p.minimum_rotated_rectangle.exterior.coords)[:4]; e = rect[1] - rect[0], rect[2] - rect[1]; long = e[0] if np.hypot(*e[0]) > np.hypot(*e[1]) else e[1]; x = long / np.hypot(*long)
            if turn is not None:
                x = np.array([math.cos(turn), math.sin(turn)])
            y = np.array([-x[1], x[0]]); m = np.array(p.minimum_rotated_rectangle.centroid.coords[0]); v = (rect - m) @ y; w = np.ptp(v) / 2 + over; q = p.buffer(over, join_style=2); B = self.at(*m)
            halves = [(q, -1)] if lean else [(g, 1 if np.dot(np.array(g.representative_point().coords[0]) - m, y) > 0 else -1) for g in pieces(split(q, LineString([m - x * 200, m + x * 200])))]
            for g, side in halves:
                fall = slope * (.6 if lean else 1.); up = y * -side; n = np.array([*(-up * fall), 1.]); n /= np.linalg.norm(n); run = np.array([*up, fall]) / math.hypot(1, fall); f = Frame((*m, high + fall * w), np.cross(run, n), run, n); flat = lambda c: ((c[0] - m[0]) * f.x[0] + (c[1] - m[1]) * f.x[1], ((c[0] - m[0]) * up[0] + (c[1] - m[1]) * up[1]) * math.hypot(1, fall))
                ring = [flat(c) for c in list(g.exterior.coords)[:-1]]; holes = [[flat(c) for c in list(h.coords)[:-1]] for h in g.interiors]
                # The outline counted from the side the tiles are seen from.
                B.face(f, ring, holes, 0, 'tiles', srgb(color), gloss=.3)
                if self.detail < 3:
                    under = Frame(f.at - f.z * .1, -f.x, f.y, -f.z); B.face(under, [(-a, b) for a, b in ring], [[(-a, b) for a, b in h] for h in holes], 0, 'wood', srgb('#6b5139'))
                    B.sides(f, ring, -.1, 0, 'tiles', srgb('#775848'))

    def column(self, x, y, r, h, stuff='plaster', color='#c8bda6', order='doric', whole=True, seed=0, flutes=0, z=0., base='#b8ae9a'):
        """A column or the stump that is left of one."""
        B = self.at(x, y); n = B.round(20, 5); c = srgb(color); q = np.random.default_rng(seed & 0xffffffff)
        if not whole:
            top = [(r * 1.0, h - .06), (r * .8, h + q.uniform(-.03, .05)), (r * .35, h + q.uniform(-.05, .08)), (.01, h)]; B.lathe((x, y), [(r * 1.02, 0), (r, h * .5)] + top, n, stuff, c, q.uniform(0, 6), z=z); return
        cap = r * (.9 if order == 'doric' else 2.); body = h - cap
        if self.fine(.1) and order != 'doric':
            B.lathe((x, y), [(r * 1.38, 0), (r * 1.38, r * .18), (r * 1.2, r * .3), (r * 1.28, r * .45), (r * 1.05, r * .6)], n, 'ashlar', srgb(base), z=z)
        if flutes and self.detail == 0:
            a = np.linspace(0, 2 * math.pi, flutes * 4 + 1); wave = 1 - .055 * np.abs(np.sin(a * flutes / 2)) ** .7; rows = []; U = []
            for t in np.linspace(0, 1, 7):
                k = r * (1 - .14 * t ** 1.5) * wave; rows.append(np.column_stack([x + k * np.cos(a), y + k * np.sin(a), np.full(len(a), z + body * t)])); U.append(np.column_stack([a * r, np.full(len(a), body * t)]))
            B.grid(np.stack(rows), np.stack(U), stuff, c)
        else:
            B.lathe((x, y), [(r * (1 - .14 * t ** 1.5), body * t) for t in ((0, .33, .66, 1) if self.detail < 2 else (0, 1))], n, stuff, c, z=z)
        k = r * .86
        if order == 'doric':
            B.lathe((x, y), [(k, body), (k * 1.08, body + cap * .1), (k * 1.32, body + cap * .5), (k * 1.38, body + cap * .6)], n, stuff, c, z=z); f = Frame((x, y, z + body + cap * .6), (1, 0, 0), (0, 1, 0)); w = k * 1.42; B.prism([(x - w, y - w), (x + w, y - w), (x + w, y + w), (x - w, y + w)], z + body + cap * .6, z + h, 'ashlar', c)
        else:
            B.lathe((x, y), [(k, body), (k * 1.12, body + .03), (k * 1.05, body + cap * .3), (k * 1.3, body + cap * .62), (k * 1.18, body + cap * .66), (k * 1.5, body + cap * .88)], n, 'ashlar', c, z=z); w = k * 1.36; B.prism([(x - w, y - w), (x + w, y - w), (x + w, y + w), (x - w, y + w)], z + body + cap * .88, z + h, 'ashlar', c)
            if self.detail == 0:       # two crowns of leaves
                for ring, (up, tall) in enumerate(((.04, .34), (.3, .36))):
                    for i in range(8):
                        a = (i + ring * .5) * math.pi / 4; o = np.array([math.cos(a), math.sin(a)]); s = np.array([-o[1], o[0]]); w0 = k * .33; z0 = z + body + cap * up; p = [(k * 1.08, 0, 1.), (k * 1.2, .5, 1.05), (k * 1.38, .86, .8), (k * 1.52, .9, .3)]; P = np.stack([np.stack([[x, y, 0] + np.array([*(o * d + s * e * w0 * f), z0 + cap * tall * g]) for d, g, f in p]) for e in (-1, 0, 1)], 1); B.grid(P, np.stack([np.stack([[e * w0, g * cap] for d, g, f in p]) for e in (-1, 0, 1)], 1), 'plaster', c)

    # ---- out
    def parts(self, ground):
        """(square, arrays of kit.Build) with the lie of the ground under every point; the middle of the square is its zero."""
        for k, B in sorted(self.part.items()):
            if not B.p:
                continue
            p, n, uv, c, m, f = B.arrays(); x, y = self.middle(k); g = ground(p[:, 0], p[:, 1]) - float(ground(x, y)); yield k, (np.column_stack([p[:, 0] - x, p[:, 1] - y, p[:, 2] + g]), n, uv, c, m, f)
