"""Works and plants: walls of panels with ribbons of glass, roofs with vents, tanks, chimneys, pipes, ladders, rails."""
import math

import numpy as np

from facade import PANE, across, glow, many
from kit import Build, Frame, grow, rect, ring, srgb, wall

FLAT = lambda z: Frame((0, 0, z), (1, 0, 0), (0, 1, 0))


def panels(B, f, l, z0, z1, color, bay=6., row=1.8, ribbons=(), stuff='concrete', seed=0, spread=.035, deep=.16, lost=0., mullion=1.2, bars=srgb('#c9cbc8'), holes=(), dirt=.10, pane=PANE):
    """A wall of hung panels. ribbons: (from, to) in metres above z0 that are glass; holes: (x0, x1, y0, y1) left open for gates; lost: share of panes gone dark."""
    color = np.asarray(color, float); h = z1 - z0; r = np.random.default_rng(seed + int(l * 10) + int(z0)); g = f.move(0, z0)
    if B.detail == 4:
        many(B, g, [-l / 2], [0], [l], [h], 0, stuff, color * .92, False); [many(B, g, [-l / 2], [a], [l], [b - a], .02, 'glass', np.asarray(PANE)) for a, b in ribbons]; return
    cuts = [0.]; glass = []
    for a, b in sorted(ribbons):
        cuts += [a, b]; glass.append((a, b))
    cuts.append(h); n = max(1, round(l / bay)); s = l / n; X = -l / 2 + np.arange(n) * s; solid = [(cuts[k], cuts[k + 1]) for k in range(0, len(cuts), 2) if cuts[k + 1] - cuts[k] > .01]
    for a, b in solid:
        m = max(1, round((b - a) / row)) if B.detail < 3 else 1; q = (b - a) / m; x, y = (v.ravel() for v in np.meshgrid(X, a + np.arange(m) * q)); keep = np.ones(len(x), bool)
        for x0, x1, y0, y1 in holes:
            keep &= ~((x + s / 2 > x0) & (x + s / 2 < x1) & (y + q / 2 > y0) & (y + q / 2 < y1))
        x, y = x[keep], y[keep]; tone = np.exp(r.normal(0, spread, len(x)) - dirt * np.clip(1 - (y - a) / 4, 0, 1) * (a < .1) - dirt * r.random(len(x)) ** 4 * 2); many(B, g, x, y, s, q, 0, stuff, color * tone[:, None], False)
        if B.fine(.1):
            j = .035; many(B, g, x, y, j, q, .012, 'paint', color * .45); many(B, g, x, y, s, j, .012, 'paint', color * .5)
    for a, b in glass:
        w = mullion if B.detail < 2 else mullion * 3 if B.detail < 3 else s; k = max(1, round(l / w)); w = l / k; rows = max(1, round((b - a) / 1.2)) if B.detail < 2 else 1; q = (b - a) / rows; x, y = (v.ravel() for v in np.meshgrid(-l / 2 + np.arange(k) * w, a + np.arange(rows) * q)); c = glow(len(x), seed + int(a * 7), pane, .13); u = r.random(len(x)) < .9; c = np.where((c.mean(1) > .2)[:, None] & u[:, None], np.asarray(pane), c); out = r.random(len(x)) < lost
        if out.any():       # no pane: the dark of the room behind it
            near = B.fine(max(.3, deep)); back = deep + .5; dark = np.asarray(srgb('#1b1a18')) * np.exp(r.normal(0, .3, len(x)))[:, None]; o = np.ones(len(x), bool) if near else out
            if near:        # the room's floor and ceiling, and a post at each end, so that nobody sees round the corner
                across(B, g, [-l / 2], [a], [l], -back, -deep, 'plaster', srgb('#26241f')); across(B, g, [-l / 2], [b], [l], -back, -deep, 'plaster', srgb('#26241f'), False); post = min(back, l / 3); many(B, g, [-l / 2, l / 2 - post], a, post, b - a, 0, stuff, color * .9, False)
                for e, d in ((-l / 2 + post, 1), (l / 2 - post, -1)):
                    side = [g(e, a, 0), g(e, a, -back), g(e, b, -back), g(e, b, 0)]; B.quad(*side[::d], stuff, color * .7)
            if near:
                x0 = np.maximum(x, -l / 2 + post); x1 = np.minimum(x + w, l / 2 - post); o = x1 > x0 + .01; many(B, g, x0[o], y[o], (x1 - x0)[o], q, -back, 'plaster', dark[o], False)
            else:
                many(B, g, x[o], y[o], w, q, -deep - .02, 'plaster', dark[o], False)
        if (~out).any():
            many(B, g, x[~out], y[~out], w, q, -deep, 'glass', c[~out])
        if B.fine(max(.12, deep)):
            across(B, g, [-l / 2], [a], [l], -deep, 0, stuff, color * .9); across(B, g, [-l / 2], [b], [l], -deep, 0, stuff, color * .6, False)
        if B.fine(.12):
            many(B, g, x - .035, y, .07, q, -deep + .06, 'paint', bars); many(B, g, x, y - .03, w, .06, -deep + .06, 'paint', bars)
        if B.fine(.3) and l > bay * 1.5:
            many(B, g, X[1:] - .16, a, .32, b - a, -.02, stuff, color * .85)


def block(B, p, z0, z1, color, roof=srgb('#4b4a48'), parapet=.7, sides=None, cap=srgb('#8f9290'), **how):
    """A building over a counterclockwise outline; sides: {index: other settings of panels} for walls that differ, None for a wall that is not seen."""
    p = [tuple(map(float, q)) for q in p]; sides = sides or {}
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        o = sides.get(i, {})
        if o is None:
            continue
        f, l = wall(a, b); panels(B, f, l, z0, z1, **{'color': color, 'seed': i * 31, **how, **o})
    B.face(FLAT(z1), p, (), 0, 'concrete', roof)
    if parapet and B.fine(parapet):
        B.moulding(p, [(.0, z1), (.08, z1), (.08, z1 + parapet), (-.4, z1 + parapet), (-.4, z1)], 'paint', cap)


def vents(B, x0, x1, y0, y1, z, step, size, color=srgb('#9b9d9a'), seed=0, keep=.7):
    """What stands about on a flat roof."""
    r = np.random.default_rng(seed)
    if not B.fine(size[2]):
        return
    for x in np.arange(x0, x1, step):
        for y in np.arange(y0, y1, step):
            if r.random() > keep:
                continue
            w, d, h = (s * r.uniform(.7, 1.3) for s in size); X, Y = x + r.uniform(0, step * .4), y + r.uniform(0, step * .4); B.prism(rect(w, d, X, Y), z, z + h, 'seam', np.asarray(color) * r.uniform(.8, 1.1))
            if B.fine(.12):
                B.prism(rect(w + .36, d + .36, X, Y - .18), z + h, z + h + .12, 'paint', np.asarray(color) * .8)


def bands(B, at, z0, z1, r0, r1, colors, count, stuff='iron', n=40, top=True):
    """A chimney painted in rings."""
    n = B.round(n, 8); z = np.linspace(z0, z1, count + 1)
    for k in range(count):
        a, b = (r0 + (r1 - r0) * t / count for t in (k, k + 1)); B.lathe(at, [(a, z[k]), (b, z[k + 1])], n, stuff, colors[k % len(colors)])
    if top:
        B.lathe(at, [(r1, z1), (r1 * .9, z1), (r1 * .9, z1 - 4)], n, stuff, srgb('#241f1c'))


def collar(B, at, z, r, out=1.1, color=srgb('#8c8f8f'), posts=24):
    """A round walk with a rail about a chimney or a tank."""
    if not B.fine(.4):
        return
    n = B.round(40, 10); B.lathe(at, [(r, z - .1), (r + out, z - .1), (r + out, z), (r, z)], n, 'iron', color, smooth=False); a = np.linspace(0, 2 * math.pi, n + 1)
    for h in (1.1, .55):
        B.tube([(at[0] + (r + out) * math.cos(t), at[1] + (r + out) * math.sin(t), z + h) for t in a], .025 if B.detail == 0 else .05, 4, 'paint', color)
    if B.fine(.05):
        for t in np.linspace(0, 2 * math.pi, posts, endpoint=False):
            x, y = at[0] + (r + out) * math.cos(t), at[1] + (r + out) * math.sin(t); B.beam((x, y, z), (x, y, z + 1.1), .045, .045, 'paint', color, up=(1, 0, 0))


def tank(B, at, r, z0, z1, color, dome=.18, stuff='paint', n=48, rings=3, rail=True, streak=True):
    """An upright vessel with a low dome."""
    n = B.round(n, 8); rows = [(r, z0), (r, z1)] + [(r * math.cos(t), z1 + r * dome * math.sin(t)) for t in np.linspace(0, math.pi / 2, max(2, n // 8) + 1)[1:]]; B.lathe(at, rows, n, stuff, color)
    if B.fine(.1):
        for k in range(1, rings + 1):
            z = z0 + (z1 - z0) * k / (rings + 1); B.lathe(at, [(r, z - .06), (r + .05, z - .04), (r + .05, z + .04), (r, z + .06)], n, stuff, np.asarray(color) * .85)
        if rail:
            ladder(B, (at[0] + r + .25, at[1], z0), (at[0] + r + .25, at[1], z1 + .9), (1, 0, 0))


def ladder(B, a, b, out, color=srgb('#8c8f8f'), cage=True, wide=.45):
    """An upright ladder with hoops; `out` looks away from the wall."""
    if not B.fine(.1):
        return
    a, b, out = (np.asarray(v, float) for v in (a, b, out)); s = np.cross(out, (0, 0, 1)); h = b[2] - a[2]
    for k in (-1, 1):
        B.beam(a + s * k * wide / 2, b + s * k * wide / 2, .05, .02, 'paint', color, up=out)
    if B.detail:
        return
    for z in np.arange(.3, h, .32):
        p = a + (b - a) * z / h; B.beam(p - s * wide / 2, p + s * wide / 2, .025, .025, 'paint', color)
    if cage and h > 4:
        t = np.linspace(-math.pi / 2, math.pi / 2, 9); hoop = lambda p: [p + s * .36 * math.sin(q) + out * .72 * math.cos(q) for q in t]
        for z in np.arange(2.4, h, 1.):
            B.tube(hoop(a + (b - a) * z / h), .012, 3, 'paint', color)
        for q in (1, 4, 7):
            B.beam(hoop(a + (b - a) * 2.4 / h)[q], hoop(b)[q], .03, .01, 'paint', color, up=out)


def rails(B, path, color=srgb('#8c8f8f'), h=1.1, step=1.5, closed=False):
    """A hand rail along points."""
    if not B.fine(.4):
        return
    p = [np.asarray(q, float) for q in path] + ([np.asarray(path[0], float)] if closed else []); w = .045 if B.detail == 0 else .07
    for a, b in zip(p, p[1:]):
        for k in ((h, h * .5) if B.detail < 2 else (h,)):
            B.beam(a + (0, 0, k), b + (0, 0, k), w, w, 'paint', color)
        if B.fine(.1):
            for t in np.linspace(0, 1, max(2, int(np.linalg.norm(b - a) / step) + 1)):
                q = a + (b - a) * t; B.beam(q, q + (0, 0, h), .04, .04, 'paint', color, up=(1, 0, 0))


def frame(B, x, y, z0, z1, bays, floors, w, color, stuff='iron', brace=True, decks=True, seed=0):
    """An open frame of steel: bays = (along x, along y) of `x`, `y` = (from, to); floors: heights of its decks."""
    X, Y = np.linspace(*x, bays[0] + 1), np.linspace(*y, bays[1] + 1); r = np.random.default_rng(seed)
    for p in X:
        for q in Y:
            B.beam((p, q, z0), (p, q, z1), w, w, stuff, color, up=(1, 0, 0))
    for z in floors:
        for q in Y:
            B.beam((X[0], q, z), (X[-1], q, z), w * .8, w * 1.1, stuff, color)
        for p in X:
            B.beam((p, Y[0], z), (p, Y[-1], z), w * .8, w * 1.1, stuff, color)
        if decks:
            c = rect(X[-1] - X[0], Y[-1] - Y[0], (X[0] + X[-1]) / 2, Y[0]); B.prism(c, z + w * .55, z + w * .55 + .08, stuff, np.asarray(color) * .9); B.face(Frame((0, 0, z + w * .55), (1, 0, 0), (0, -1, 0)), [(a, -b) for a, b in c][::-1], (), 0, stuff, np.asarray(color) * .8)
    if brace and B.fine(.4):
        z = [z0, *floors]
        for a, b in zip(z, z[1:]):
            for q in (Y[0], Y[-1]):
                k = int(r.integers(len(X) - 1)); B.beam((X[k], q, a), (X[k + 1], q, b), w * .4, w * .4, stuff, color); B.beam((X[k + 1], q, a), (X[k], q, b), w * .4, w * .4, stuff, color)
            for p in (X[0], X[-1]):
                k = int(r.integers(len(Y) - 1)); B.beam((p, Y[k], a), (p, Y[k + 1], b), w * .4, w * .4, stuff, color)


def pipe(B, path, r, color, stuff='paint', n=16, flanges=0.):
    """A pipe with rounded knees; flanges every so many metres."""
    p = [np.asarray(q, float) for q in path]; out = [p[0]]
    for a, b, c in zip(p, p[1:], p[2:]):
        u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b); k = min(r * 2.2, np.linalg.norm(a - b) / 2, np.linalg.norm(c - b) / 2)
        out += [b + u * k * (1 - t) ** 2 + v * k * t ** 2 for t in ((0, .25, .5, .75, 1) if B.detail < 2 else (0, 1))]
    out.append(p[-1]); B.tube(out, r, B.round(n, 4), stuff, color)
    if B.fine(r):       # lids
        for q, u in ((out[0], out[0] - out[1]), (out[-1], out[-1] - out[-2])):
            u = u / np.linalg.norm(u); x = np.cross(u, (0, 0, 1) if abs(u[2]) < .9 else (1, 0, 0)); x /= np.linalg.norm(x); t = np.arange(B.round(n, 4)) * 2 * math.pi / B.round(n, 4); B.face(Frame(q, x, np.cross(u, x)), [(r * math.cos(a), r * math.sin(a)) for a in t], (), 0, 'iron', np.asarray(color) * .5)
    if flanges and B.fine(.08):
        for a, b in zip(p, p[1:]):
            l = np.linalg.norm(b - a)
            for d in np.arange(flanges * .5, l, flanges):
                q = a + (b - a) * d / l; u = (b - a) / l; B.tube([q - u * .045, q - u * .04, q + u * .04, q + u * .045], [r, r * 1.35, r * 1.35, r], B.round(n, 6), 'iron', np.asarray(color) * .8)


def letters(B, frame, text, h, depth, stuff, color, spacing=1.1, skip=()):
    """Raised letters on a frame, their foot on its zero, the middle of the line at x = 0; skip: numbers of letters that fell."""
    import bpy
    cu = bpy.data.curves.new('t', 'FONT'); cu.size = h / .73; cu.extrude = depth / 2; cu.space_character = spacing; cu.align_x = 'CENTER'; cu.resolution_u = 4 if B.detail == 0 else 1
    cu.body = ''.join(' ' if k in skip and c != ' ' else c for k, c in enumerate(text)); o = bpy.data.objects.new('t', cu); bpy.context.scene.collection.objects.link(o); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = e.to_mesh(); me.calc_loop_triangles()
    co = np.array([v.co for v in me.vertices]); t = np.array([q.vertices for q in me.loop_triangles]); p = co[t].reshape(-1, 3); n = np.cross(p[1::3] - p[::3], p[2::3] - p[::3]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; e.to_mesh_clear(); bpy.data.objects.remove(o); bpy.data.curves.remove(cu)
    M = np.stack([frame.x, frame.y, frame.z]); B.add(frame.at + (p + (0, 0, depth / 2)) @ M, np.repeat(n, 3, 0) @ M, p[:, :2] - p[:, :2].min(0), np.arange(len(p)).reshape(-1, 3), stuff, color)


class Turned:
    """The same builder with everything turned about the upright line, heeled about its own length and moved, so that a thing may be drawn along the axes."""
    def __init__(self, B, x, y, turn=0., heel=0., trim=0., z=0.):
        c, s, d, e, p, q = math.cos(turn), math.sin(turn), math.cos(heel), math.sin(heel), math.cos(trim), math.sin(trim); self.B, self.o, self.detail = B, np.array([x, y, z], float), B.detail
        self.M = np.array([[1, 0, 0], [0, d, e], [0, -e, d]]) @ np.array([[p, 0, q], [0, 1, 0], [-q, 0, p]]) @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1.]])

    def __getattr__(self, k):
        return getattr(self.B, k)

    def add(self, P, N, *a, **k):
        self.B.add(np.asarray(P, float) @ self.M + self.o, np.asarray(N, float) @ self.M, *a, **k)


for _name, _f in vars(Build).items():      # all that draws goes through the turned add
    if callable(_f) and _name not in ('add', 'arrays', 'fine', 'round') and not _name.startswith('__'):
        setattr(Turned, _name, _f)
