"""Parts of old Russian churches and towers: onion domes and their skins, kokoshniks, tents, crosses."""
import math

import numpy as np

from kit import Frame, arc, arch, grow, keel, rect, ring, srgb, wall

BRICK, WHITE, GREEN = srgb('#9d5743'), srgb('#e6e0d2'), srgb('#4d836b')
ROOF, GOLD, DARK = srgb('#5a8058'), srgb('#e0b04a'), srgb('#20262b')

# Radius by height, both in shares of the widest radius: measured on the domes of the map (Overture), 27 to 36.5 m of the south chapel.
ONION = [(.68, 0), (.80, .12), (.873, .22), (.936, .33), (.98, .44), (1, .57), (1, .68), (.98, .78), (.936, .88), (.873, .98), (.80, 1.09), (.72, 1.21), (.62, 1.33), (.51, 1.46), (.41, 1.59), (.32, 1.72), (.245, 1.86), (.185, 1.99), (.14, 2.12), (.115, 2.25)]


def onion(R, high=None, n=64):
    """Points along the outline of a dome: radius, height, way along it."""
    q = np.asarray(ONION); k = np.linspace(0, len(q) - 1, 400); r, z = np.interp(k, range(len(q)), q[:, 0]), np.interp(k, range(len(q)), q[:, 1])
    w = np.exp(-.5 * (np.arange(-24, 25) / 9) ** 2); w /= w.sum(); r, z = (np.convolve(np.pad(v, 24, 'reflect', reflect_type='odd'), w, 'valid') for v in (r, z))
    r, z = r * R, z * (high / q[-1, 1] if high else R); s = np.concatenate([[0], np.cumsum(np.hypot(np.diff(r), np.diff(z)))]); t = np.linspace(0, s[-1], n)
    return np.interp(t, s, r), np.interp(t, s, z), t


class Skin:
    """A dome as a surface: at(angle, way along the outline, height over it)."""

    def __init__(self, x, y, z, R, high=None):
        self.o = np.array([x, y, z]); self.R = R; self.r, self.z, self.s = onion(R, high, 256); self.long = self.s[-1]
        dr, dz = np.gradient(self.r, self.s), np.gradient(self.z, self.s); l = np.hypot(dr, dz); self.nr, self.nz = dz / l, -dr / l

    def wide(self, s):
        return np.interp(s, self.s, self.r)

    def at(self, a, s, h=0.):
        a, s, h = np.broadcast_arrays(np.asarray(a, float), np.asarray(s, float), np.asarray(h, float)); f = lambda v: np.interp(s, self.s, v); r = f(self.r) + h * f(self.nr)
        return np.stack([self.o[0] + r * np.cos(a), self.o[1] + r * np.sin(a), self.o[2] + f(self.z) + h * f(self.nz)], -1)


def lobes(B, d, n, colors, twist=0., deep=.07, turn=0.):
    """Swollen strips from foot to tip, wound round by `twist` turns."""
    rows, k = B.round(44, 7), {0: 7, 1: 5, 2: 3, 3: 2}[B.detail]; n = n if B.detail < 3 else max(n // 2, 8); s = np.linspace(0, d.long, rows)[:, None]; t = np.linspace(0, 1, k)[None]
    for i in range(n):
        a = turn + 2 * math.pi * ((i + t) / n + twist * (s / d.long) ** 1.25); h = d.wide(s) * deep * (np.sqrt(np.maximum(1 - (2 * t - 1) ** 2, 0)) - .75) * 32 / n
        P = d.at(a, s, h); w = d.wide(s) * 2 * math.pi / n; B.grid(P, np.stack(np.broadcast_arrays(t * w, s), -1), 'paint', colors[i % len(colors)])


def rows_of(d, n, a=0., b=1., ratio=1.):
    """Heights of a net of diamonds, n round about, that stay as wide as high."""
    s = [d.long * a]
    while s[-1] < d.long * b and len(s) < 90:
        s.append(s[-1] + max(float(d.wide(s[-1])), d.R * .10) * math.pi / n * ratio)
    return s


def spikes(B, d, n, color, high=.55, ribs=None, ratio=1.):
    """A net of diamonds, each a pyramid; color(row, column); ribs: a raised bar between them."""
    if B.detail == 3:
        n = max(n // 2, 7)
    s = rows_of(d, n, .0, .93, ratio); step = math.pi / n; P, U, C, N = [], [], [], []
    for k in range(-1, len(s) - 1):
        lo, mid, hi = s[max(k, 0)], s[max(k + 1, 0)] if k + 1 < len(s) else s[-1], s[min(k + 2, len(s) - 1)]
        if k < 0:
            lo, mid, hi = s[0], s[0], s[1]
        i = np.arange(n); a = step * (2 * i + (k & 1)); w = d.wide(mid) * step; g = 1. if ribs is None else .84
        m = (lo + hi) / 2 if k >= 0 else mid; q = lambda da, v: d.at(a + da * step * g, m + (v - m) * g)
        c = [q(0, lo), q(1, mid), q(0, hi), q(-1, mid)]; top = d.at(a, mid, w * high)
        for e in range(4):
            u, v = c[e], c[(e + 1) % 4]; t = np.stack([u, v, top], 1); nn = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); l = np.linalg.norm(nn, axis=1); ok = l > 1e-9
            if ok.any():
                P.append(t[ok].reshape(-1, 3)); N.append(np.repeat(nn[ok] / l[ok, None], 3, 0)); U.append(np.tile([(0, 0), (w * 1.4, 0), (w * .7, w)], (int(ok.sum()), 1))); C.append(np.repeat(np.array([color(k + 1, j) for j in i])[ok], 3, 0))
    P = np.concatenate(P); B.add(P, np.concatenate(N), np.concatenate(U), np.arange(len(P)), 'paint', np.concatenate(C))
    if ribs is not None:
        for way in (1, -1):
            for i in range(n):
                a = np.array([step * (2 * i + way * k) for k in range(len(s))]); v = np.array(s); w = d.wide(v) * step * .17
                rows = [d.at(a - way * w / np.maximum(d.wide(v), .05), v, 0.), d.at(a, v, w * .9 + .01), d.at(a + way * w / np.maximum(d.wide(v), .05), v, 0.)]
                G = np.stack(rows if way > 0 else rows[::-1], 1); G = G if way > 0 else G[:, ::1]; B.grid(G, np.stack(np.broadcast_arrays(np.array([[0, .1, .2]]), v[:, None]), -1), 'paint', ribs, False)
    foot(B, d, .0)
    neck(B, d, s[-3], color(0, 0) if ribs is None else ribs)


def foot(B, d, s):
    n = B.round(48, 10); r = float(d.wide(s)); B.lathe(d.o[:2], [(r * .82, d.o[2] - .05), (r, d.o[2] + .02)], n, 'paint', GREEN)


def neck(B, d, s, color):
    """The smooth tip over the last whole diamonds."""
    v = np.linspace(s, d.long, 8); r = d.wide(v) + d.R * .012; z = np.interp(v, d.s, d.z); B.lathe(d.o[:2], list(zip(r, d.o[2] + z)), B.round(20, 6), 'paint', color)


def zigzag(B, d, n, bands, colors, high=.42):
    """Courses of sheet with a toothed edge, each lying over the one below."""
    n = n if B.detail < 3 else n // 2; s = [0.]
    for k in range(bands):
        s.append(s[-1] + .35 + float(d.wide(min(s[-1], d.long))) / d.R)
    s = np.array(s) / s[-1] * d.long * .97; a = np.arange(2 * n + 1) * math.pi / n; tooth = np.where(np.arange(2 * n + 1) % 2, 1., 0.)
    for k in range(bands):
        amp = lambda v: high * float(d.wide(v)) * math.pi / n * 1.5; lo = s[k] + tooth * amp(s[k]) * (k > 0); hi = np.minimum(s[k + 1] + tooth * amp(s[k + 1]), d.long); t = np.linspace(0, 1, 3 if B.detail < 2 else 2)[:, None]; v = lo + (hi - lo) * t
        P = d.at(a[None], v, (.075 * (1 - t) + .0) * d.R / 4.5); U = np.stack(np.broadcast_arrays(a[None] * d.R, v), -1); B.grid(P, U, 'paint', colors[k % len(colors)], False)
        if B.fine(.1):
            e = np.stack([d.at(a, lo, 0.), P[0]], 0); B.grid(e, U[:2], 'paint', colors[k % len(colors)], False)
    neck(B, d, s[-3], colors[0])


def cross(B, x, y, z, high, turn, R=0., chains=0.):
    """A ball and a cross of eight ends, its arms along `turn` radians; chains go down to a dome of radius `chains`."""
    r = high * .062; B.lathe((x, y), [(r * 1.0, z - r * 7), (r * .62, z - r * 2.2), (r * .5, z - r)], B.round(14, 5), 'gold', GOLD); B.globe((x, y, z), r * 1.35, B.round(20, 6), 'gold', GOLD)
    u = np.array([math.cos(turn), math.sin(turn), 0]); o = np.array([x, y, z + r]); t = high * .02; h = high - r
    if B.detail == 3:
        B.beam(o, o + (0, 0, h), t * 2, t * 2, 'gold', GOLD); return
    B.beam(o, o + (0, 0, h), t, t, 'gold', GOLD); e = np.array([0, 0, 1.])
    for v, w, lean in ((.80, .19, 0.), (.92, .075, 0.), (.26, .10, .055)):
        a, b = o + e * h * v - u * high * w - e * high * lean * .5, o + e * h * v + u * high * w + e * high * lean * .5; B.beam(a, b, t, t, 'gold', GOLD)
        if B.fine(.12):
            for q in (a, b):
                B.globe(q, t * .95, 8, 'gold', GOLD)
    if B.fine(.12):
        B.globe(o + e * h, t * .95, 8, 'gold', GOLD)
        for i in range(2 if not chains else 4):
            if chains:
                w = u * (1 if i & 1 else -1); s = np.cross(u, e) * (1 if i & 2 else -1); p = o + e * h * .80 + w * high * .19; q = np.array([x, y, z - high * .95]) + (w * .8 + s * .6) * chains * .75
                B.tube([p + (q - p) * k - e * high * .035 * math.sin(math.pi * k) for k in np.linspace(0, 1, 7)], .012, 4, 'iron', DARK)


def fresh(B, stuffs=('brick', 'plaster')):
    """Newly painted walls: a low gloss of these stuffs tells the shader to leave out bare joints and chips."""
    add = B.add; B.add = lambda p, n, uv, f, stuff, color, gloss=1.: add(p, n, uv, f, stuff, color, .4 if stuff in stuffs and gloss > 0 else gloss)


def valance(B, poly, z, high=.42, color=GOLD):
    """Gilded lace that hangs under a dome."""
    B.moulding(poly, [(.05, z), (.16, z + .03), (.18, z + .10), (.13, z + .13)], 'gold', color)
    if not B.fine(.2):
        B.moulding(poly, [(.12, z - high * .6), (.13, z)], 'gold', color); return
    p = grow(poly, .13)
    for i in range(len(p)):
        f, w = wall(p[i], p[(i + 1) % len(p)], z - high); k = max(int(w / .27), 1); s = w / k; q = [(-w / 2, high), ]
        teeth = []
        for j in range(k):
            x = -w / 2 + s * (j + .5); teeth.append([(x - s * .47, high), (x - s * .47, high * .52), (x - s * .30, high * .34), (x - s * .13, high * .30), (x, 0), (x + s * .13, high * .30), (x + s * .30, high * .34), (x + s * .47, high * .52), (x + s * .47, high)][::-1])
            hole = arc(s * .15, 0, 2 * math.pi, 6, x, high * .62)[:-1]
            B.slab(f, teeth[-1][::-1], 0, .025, 'gold', color, [hole] if B.detail == 0 else ())


def kokoshnik(B, f, w, h, deep, style='white', back=None, tip=0., star=False, dots=False):
    """A round gable that stands on its frame: rings of brick and white, a sunk field, a green sheet over its back."""
    n = B.round(18, 5); shape = (lambda k, y=0.: keel(w * k, h * k, n, tip=tip)) if tip else (lambda k, y=0.: arc(w / 2 * k, 0, math.pi, n, 0, 0, h * k))
    o = shape(1.); B.sides(f, o, -deep, .06, 'seam', back or GREEN, closed=False)
    if B.detail == 3:
        B.face(f, o, (), 0, 'brick', BRICK); return
    a, b, c = shape(.90), shape(.80), shape(.68); B.hood(f, o, a, -.1, .06, 'brick', BRICK); B.hood(f, a, b, -.16, -.02, 'plaster', WHITE)
    if B.detail < 2:
        B.hood(f, b, c, -.24, -.10, 'brick', BRICK)
    else:
        c = b
    B.face(f, c, (), -.24, 'plaster' if style == 'white' else 'brick', WHITE if style == 'white' else BRICK)
    if dots and B.fine(.1):
        for t in np.linspace(.12, math.pi - .12, 13):
            q = f.move(w * .425 * math.cos(t), h * .85 * math.sin(t), -.02); B.slab(q, arc(w * .017, 0, 2 * math.pi, 6)[:-1], -.05, .012, 'paint', DARK)
    if star and B.fine(.2):
        r = min(w, h) * .19; q = f.move(0, h * .33, -.24); B.slab(q, [(r * (1 if k % 2 == 0 else .38) * math.cos(k * math.pi / 8 + math.pi / 2), r * (1 if k % 2 == 0 else .38) * math.sin(k * math.pi / 8 + math.pi / 2)) for k in range(16)], 0, .05, 'paint', srgb('#1f3a31')); B.globe(q(0, 0, .05), r * .2, 6, 'gold', GOLD)


def crown(B, poly, z, high, deep, **how):
    """A kokoshnik on every side of an outline."""
    for i in range(len(poly)):
        f, w = wall(poly[i], poly[(i + 1) % len(poly)], z); kokoshnik(B, f, w * .985, high, deep, **how)


def tent(B, n, turn, at, r0, r1, z0, z1, stuff, color, ribs=None, bulge=0., rib=.09):
    """A steep roof of many sides with ribs along its edges."""
    a, b = ring(n, r0, turn, at), ring(n, r1, turn, at)
    for i in range(n):
        j = (i + 1) % n; w, v = np.hypot(*(np.subtract(a[j], a[i]))), np.hypot(*(np.subtract(b[j], b[i]))); l = math.hypot(z1 - z0, r0 - r1); B.quad((*a[i], z0), (*a[j], z0), (*b[j], z1), (*b[i], z1), stuff, color, [(-w / 2, 0), (w / 2, 0), (v / 2, l), (-v / 2, l)])
        if ribs and B.fine(.17):
            m = max(int(l / .42), 1) if B.detail == 0 else 1; p, q = np.array([*a[i], z0]), np.array([*b[i], z1])
            for k in range(m):
                B.beam(p + (q - p) * k / m, p + (q - p) * (k + 1) / m, rib * 2, rib * 2, 'plaster' if len(ribs) > 1 else 'paint', ribs[k % len(ribs)], up=(math.cos(turn + 2 * math.pi * i / n), math.sin(turn + 2 * math.pi * i / n), 0))


def slit(B, f, w, h, y, frame=WHITE, deep=.35, point=0., bars=True):
    """The hole of a window with its white frame; returns the outline to cut out of the wall."""
    o = arch(w, h, 0, y, B.round(12, 4), point); deep = deep if B.fine(.15) else .02      # far away no reveal is drawn, so no gap may stay
    if B.fine(.15):
        B.sides(f, o, -deep, 0, 'plaster', frame, True)
    B.face(f, o, (), -deep, 'glass', srgb('#2a3138'))
    if frame is not None and B.fine(.15):
        g = [(-w * .5 - .16, y - .12), (w * .5 + .16, y - .12), (w * .5 + .16, y + h + w * .5 + .2), (-w * .5 - .16, y + h + w * .5 + .2)]; B.slab(f, g, 0, .07, 'plaster', frame, [o])
    if bars and B.fine(.05):
        for k in range(1, int((h + w / 2) / .32)):
            B.box(f, -w / 2, w / 2, y + k * .32 - .012, y + k * .32 + .012, -.2, -.176, 'iron', DARK)
        B.box(f, -.012, .012, y, y + h + w * .45, -.2, -.17, 'iron', DARK)
    return o
