"""LZ 129 Hindenburg as it hung over Lakehurst on May 6, 1937, before the fire, and the mast it was making for.

y runs forward, x to starboard, zero is the ground under the control car, where the memorial is now. Sources: rings and diameters are of the drawings by
D. Fowler (rings carry their distance from the stern post in metres), 245 m by 41.2 m, 36 gores, 4 engine cars at rings 92 and 140, propellers 6 m, decks
between rings 173 and 188; fins, car, inscriptions and the angles of the engine cars are measured from a photograph of 1936 over Lakehurst (Open Images
3ac15fbcbbc1e843), good to about a metre. Height and ropes: the report of the Commerce Department (180 feet when the ropes fell, ropes of 413 feet at ring
244.5, never nearer than 700 feet to the mast). The mast: 75 feet, its shape from the photographs of that evening. Drawn: tapes, struts, fittings.
The flags on the fins and the five rings of 1936 are left out.
"""
import json
import math
import os

import numpy as np
from scipy.interpolate import PchipInterpolator

from kit import Frame, srgb
from iron import truss

CAR, HIGH = 201., 55. + 21.6            # the ring over the origin; the axis above the ground
RINGS = np.array([(0, .5), (2, 2.6), (3.5, 4.0), (10, 9.6), (20, 15.9), (33.5, 22.6), (47, 28.0), (62, 32.6), (77, 35.8), (92, 37.9), (107, 39.5), (123.5, 40.6), (140, 41.2), (156.5, 41.2), (173, 40.4), (188, 38.7), (203, 35.6), (218, 30.4), (233, 20.8), (240, 13.4), (244.5, 5.8), (246.3, 2.)])
_r = PchipInterpolator(RINGS[:, 0], RINGS[:, 1] / 2)
MAIN = (20, 33.5, 47, 62, 77, 92, 107, 123.5, 140, 156.5, 173, 188, 203, 218, 233)
SILVER, WHITE, DARK, RED, STEEL, PANE, WOOD = (srgb(h) for h in ('#b4b8b9', '#c9cccb', '#17191b', '#8d1f1c', '#4a4d4f', '#2b343a', '#4a3526'))
GORES = 36


def radius(s):
    return float(_r(s))


def spot(s, a, out=0.):
    """A place on the hull: ring s, a degrees up from starboard; out: metres off the cloth. The hull has flat gores."""
    t = math.radians(a); k = math.pi / GORES; d = (t + k) % (2 * k) - k; r = radius(s) * math.cos(k) / math.cos(d) + out; return np.array([r * math.cos(t), s - CAR, HIGH + r * math.sin(t)])


def gore(s, a, port):
    """The frame of a flat gore as seen from outside: x to the right, y up, z out."""
    t = math.radians(180 - a if port else a); p = spot(s, math.degrees(t)); q, w = spot(s - .5, math.degrees(t)), spot(s + .5, math.degrees(t)); x = (w - q) / np.linalg.norm(w - q) * (-1 if port else 1); z = np.array([math.cos(t), 0, math.sin(t)]); z = z - x * z.dot(x); z /= np.linalg.norm(z); return Frame(p, x, np.cross(z, x), z)


def hull(B):
    d = B.detail; step = (2.5, 5, 7.5, 15, 15)[d]; s = sorted({0., 2., 3.5, 7., 10., 14., 237., 240., 242.5, 244.5, 245.6, 246.3} | set(np.arange(20, 236, step)) | set(MAIN)) if d < 3 else [0, 3.5, 10, 20, 33.5, 47, 77, 107, 140, 173, 203, 218, 233, 240, 244.5, 246.3]
    n = GORES if d < 3 else 18 if d == 3 else 12; a = np.linspace(0, 2 * math.pi, n + 1) - math.pi / n; r = np.array([radius(v) for v in s]); k = np.random.default_rng(129); part = k.normal(0, .014, 60)
    slope = np.gradient(r, s)
    for j in range(n):
        # The cloth of one gore: flat across, smooth along. Every bay has its own coat of dope.
        P = np.zeros((len(s), 2, 3)); N = np.zeros_like(P); t = (a[j] + a[j + 1]) / 2
        for c, v in enumerate((a[j], a[j + 1])):
            P[:, c] = np.stack([r * math.cos(v), np.asarray(s) - CAR, HIGH + r * math.sin(v)], 1)
            N[:, c] = np.stack([np.full(len(s), math.cos(t)), -slope, np.full(len(s), math.sin(t))], 1)
        N /= np.linalg.norm(N, axis=2, keepdims=True); w = r * 2 * math.sin(math.pi / n); m = len(s); e = np.arange(m - 1)
        tone = 1 + part[(np.searchsorted(MAIN, np.asarray(s)[:-1] + .1) * 3 + 0) % 60] + k.normal(0, .016, m - 1)
        tone = tone * (.90 if math.sin(t) < -.93 else 1.)        # the keel is dirty with oil and rain
        p = np.stack([P[:-1, 1], P[:-1, 0], P[1:, 0], P[1:, 1]], 1); q = np.stack([N[:-1, 1], N[:-1, 0], N[1:, 0], N[1:, 1]], 1); S = np.asarray(s)
        uv = np.stack([np.stack([w[:-1] / 2, S[:-1]], 1), np.stack([-w[:-1] / 2, S[:-1]], 1), np.stack([-w[1:] / 2, S[1:]], 1), np.stack([w[1:] / 2, S[1:]], 1)], 1) + (j * 3.7, 0)
        f = e[:, None] * 4; B.add(p, q.reshape(-1, 3), uv, np.concatenate([f + (0, 1, 2), f + (0, 2, 3)], 1), 'paint', np.repeat(np.asarray(SILVER) * tone[:, None], 4, 0), .72)
    if d < 2:        # tapes over the lacing: along each girder and round each frame
        bay = np.array(sorted(set(np.arange(20, 236, 5.)) | set(MAIN) | {10., 240.}))
        for v in bay:
            wide = .11 if v in MAIN else .06
            for j in range(GORES):
                g = [spot(v + q, math.degrees(b), .012) for q, b in ((-wide, a[j + 1]), (-wide, a[j]), (wide, a[j]), (wide, a[j + 1]))]; B.quad(*g, 'paint', np.asarray(SILVER) * 1.07, gloss=.8)
        line = np.concatenate([[5., 10., 15.], bay[1:], [244.]]) if d == 0 else np.array([5., 20., 47., 77., 107., 140., 173., 203., 218., 233., 244.])
        for j in range(GORES):
            c = a[j]
            for u, v in zip(line, line[1:]):
                w0, w1 = .05 / radius(u), .05 / radius(v); g = [spot(q, math.degrees(b), .014) for q, b in ((u, c + w0), (u, c - w0), (v, c - w1), (v, c + w1))]; B.quad(*g, 'paint', np.asarray(SILVER) * 1.05, gloss=.8)
    # The hoods of the gas valves along the back, the walk between them, the bow cone.
    if B.fine(.4):
        for v in (62, 92, 123.5, 156.5, 188, 218):
            o = spot(v, 90); B.lathe((0, v - CAR), [(1.25, -.1), (1.2, .35), (.8, .72), (0, .85)], B.round(20, 6), 'paint', WHITE, z=o[2])
        nose = [np.array([0, 246 + q - CAR, HIGH]) for q in (-.4, .3, .7, 1.4, 1.5)]; B.tube(nose, [1.05, .95, .5, .3, .02], B.round(18, 6), 'iron', STEEL)


FIN = [(48.5, 13.0), (45.5, 15.4), (41.5, 18.6), (37.5, 20.8), (33.5, 21.8), (17., 20.3)]        # leading edge and tip: ring, metres from the axis
RUDDER = [(16.6, 20.2), (12.2, 19.0), (10.2, 16.8), (9.6, 9.5), (11.4, 5.6)]


def fin(B, a, short=0.):
    """A thick fin: a frame box under cloth, its rudder behind a gap."""
    t = math.radians(a); o = np.array([math.cos(t), 0, math.sin(t)]); side = np.array([-math.sin(t), 0, math.cos(t)])
    at = lambda s, r, h: np.array([0, s - CAR, HIGH]) + o * r + side * h
    thick = lambda s, r: max(.09, 1.95 * (1 - (r - 6) / 21.5) * min(1, max(0, (lead(r) - s) / 9.) ** .55 + .03) * (1 if s > 17 else max(.12, (s - 8.4) / 8.6)))
    tip = np.array(FIN) - (0, short); lead = lambda r: float(np.interp(r, tip[:5, 1], tip[:5, 0], left=52.))
    top = lambda s: float(np.interp(s, [9.6, 10.2, 12.2, 16.6, 17., 33.5, 37.5, 41.5, 45.5, 48.5], [9.5, 16.8 - short, 19. - short, 20.2 - short, 20.3 - short, 21.8 - short, 20.8 - short, 18.6 - short, 15.4 - short, 13. - short]))
    m = B.round(16, 4); k = np.random.default_rng(int(a) + 7)
    for lo, hi, n in ((9.65, 16.4, B.round(6, 2)), (17., 48.5, m)):
        S = np.linspace(lo, hi, n + 1) if hi < 20 else np.concatenate([np.linspace(lo, 40, n), np.linspace(40, hi, max(n // 2, 2) + 1)[1:]]); rows = B.round(8, 3); P = {}
        for h in (1, -1):
            G = np.zeros((rows + 1, len(S), 3)); U = np.zeros((rows + 1, len(S), 2))
            for i, s in enumerate(S):
                r0 = max(radius(s) - .7, 1.) if hi > 20 else radius(s) + .35; r1 = max(top(s), r0 + .02)
                for j in range(rows + 1):
                    r = r0 + (r1 - r0) * j / rows; G[j, i] = at(s, r, h * thick(s, r)); U[j, i] = (s, r)
            P[h] = G; tone = np.asarray(WHITE) * (1 + k.normal(0, .012, (rows + 1, len(S), 1))); g = G if h > 0 else G[:, ::-1]; u = U if h > 0 else U[:, ::-1]
            # seen from its own side the fin runs the other way
            a0 = np.cross(g[0, 1] - g[0, 0], g[1, 0] - g[0, 0]); (g, u) = (g, u) if a0.dot(side * h) > 0 else (g[:, ::-1], u[:, ::-1]); B.grid(g, u, 'paint', tone, True, .72)
        for i in range(len(S) - 1):        # the edge round the tip
            q = [P[1][-1, i], P[1][-1, i + 1], P[-1][-1, i + 1], P[-1][-1, i]]; q = q if np.dot(np.cross(q[1] - q[0], q[3] - q[0]), o) > 0 else q[::-1]; B.quad(*q, 'paint', WHITE, gloss=.72)
        for i in ((0, -1) if hi < 20 else (0,)):         # the open ends towards the hinge
            for j in range(rows):
                q = [P[1][j, i], P[-1][j, i], P[-1][j + 1, i], P[1][j + 1, i]]; w = np.array([0, -1. if i == 0 else 1., 0]); q = q if np.dot(np.cross(q[1] - q[0], q[3] - q[0]), w) > 0 else q[::-1]; B.quad(*q, 'paint', np.asarray(WHITE) * .8)
        if B.fine(.1) and hi > 20:        # ribs under the cloth
            for h in (1, -1):
                for s in np.arange(20, 46, 3.375):
                    r = np.linspace(radius(s), top(s) - .1, 7)
                    for u, v in zip(r, r[1:]):
                        q = [at(s - .05, u, h * (thick(s, u) + .012)), at(s + .05, u, h * (thick(s, u) + .012)), at(s + .05, v, h * (thick(s, v) + .012)), at(s - .05, v, h * (thick(s, v) + .012))]; q = q if np.dot(np.cross(q[1] - q[0], q[3] - q[0]), side * h) > 0 else q[::-1]; B.quad(*q, 'paint', np.asarray(WHITE) * 1.04, gloss=.8)
    if B.fine(.15):          # hinges, and wires from the fin to the hull
        for r in np.linspace(radius(17) + 1, 18.5 - short, 5):
            B.beam(at(16.0, r, 0), at(17.4, r, 0), .5, .16, 'iron', STEEL, up=o)
        for h in (1, -1):
            B.tube([at(33.5, 17.2 - short, h * thick(33.5, 17)), spot(33.5, a + h * 41)], .022, 4, 'iron', STEEL); B.tube([at(20.2, 15 - short, h * thick(20.2, 15)), spot(20.2, a + h * 41)], .022, 4, 'iron', STEEL)


def wheel(B, at, r):
    at = np.asarray(at, float); a = np.linspace(0, 2 * math.pi, B.round(20, 8) + 1); B.tube([at + r * .72 * np.array([0, math.cos(t), math.sin(t)]) for t in a], r * .29, B.round(10, 5), 'paint', DARK, gloss=.2); B.tube([at - (r * .22, 0, 0), at + (r * .22, 0, 0)], r * .5, B.round(14, 6), 'iron', STEEL)
    for k in (1, -1):
        B.beam(at + (k * r * .42, 0, 0), at + (k * r * .3, .25, r * 2.3), .09, .16, 'iron', STEEL)


def egg(B, at, long, wide, tall, color, nose=.42, rows=14, sides=22, turn=0.):
    """A streamlined body along y."""
    s = np.linspace(0, 1, B.round(rows, 5) + 1); s = (1 - np.cos(s * math.pi)) / 2; a = np.linspace(0, 2 * math.pi, B.round(sides, 6) + 1); c, d = math.cos(turn), math.sin(turn); f = lambda v: max(.03, (1 - ((1 - nose - v) / (1 - nose)) ** 2) ** .75 if v < 1 - nose else (1 - ((v - 1 + nose) / nose) ** 2) ** .5 if v < 1 else .03); P = []
    for v in s:
        y = (v - .5) * long; w = f(v)
        P.append([(at[0] + math.cos(t) * wide / 2 * w * c + y * d, at[1] + y * c - math.cos(t) * wide / 2 * w * d, at[2] + math.sin(t) * tall / 2 * w) for t in a])
    P = np.array(P); U = np.stack(np.meshgrid(a * wide / 2, s * long), -1); g = P[:, ::-1]; B.grid(g, U, 'paint', color, True, .8)


def engine(B, ring, angle, side, toe):
    """A car with its diesel, four struts, a ladder and a propeller of four blades behind."""
    t = math.radians(angle); r = radius(ring) + 3.4; c = np.array([side * r * math.cos(t), ring - CAR, HIGH + r * math.sin(t)]); turn = side * math.radians(toe); egg(B, c, 7.4, 2.35, 2.7, WHITE, turn=turn)
    if B.fine(.12):
        for dy in (-1.5, 1.7):
            for k in (-13, 13):
                B.tube([c + (0, dy, .3), spot(ring + dy * 1.8, (180 - angle if side < 0 else angle) + k * .9)], .1, B.round(8, 4), 'paint', WHITE)
        for k in range(6):       # louvres and the round windows of the car
            for h in (1, -1):
                y = -1.2 + k * .55; e = c + (h * 1.17, y, .25); B.quad(*(e + q for q in ([(0, -.17, -.17), (0, .17, -.17), (0, .17, .17), (0, -.17, .17)] if h > 0 else [(0, .17, -.17), (0, -.17, -.17), (0, -.17, .17), (0, .17, .17)])), 'glass', PANE)
        B.box(Frame(c + (0, .3, -1.6), (1, 0, 0), (0, 1, 0)), -.35, .35, -.9, .9, 0, .6, 'paint', DARK, True)          # the radiator's scoop
        q = spot(ring + .5, 180 - angle if side < 0 else angle); B.beam(c + (0, .5, 1.2), q, .5, .05, 'iron', STEEL)
    h = c + np.array([-math.sin(turn) * 4.0, -4.0 * math.cos(turn), 0]); egg(B, h, 1.3, .62, .62, STEEL, .5, 6, 12)
    if B.fine(.3):
        for k in range(4):
            b = math.radians(28 + 90 * k + ring); u = np.array([math.cos(b), 0, math.sin(b)]); v = np.array([-math.sin(b), 0, math.cos(b)]); y = np.array([0, 1., 0]); n = B.round(9, 4); L = np.linspace(.3, 3., n + 1); w = .30 * np.sin(np.clip((L / 3.) ** .8, 0, 1) * math.pi * .86 + .33) + .05; tw = np.radians(np.interp(L, [0, 3], [62, 21])); e = [h + u * l + (v * math.cos(q) + y * math.sin(q)) * x for l, x, q in zip(L, w, tw)]; f = [h + u * l - (v * math.cos(q) + y * math.sin(q)) * x for l, x, q in zip(L, w, tw)]
            G = np.stack([np.array(f), np.array(e)], 1); U = np.stack([np.stack([-w, L], 1), np.stack([w, L], 1)], 1); B.grid(G, U, 'wood', WOOD, True, .9); off = np.cross(u, v) * .05; B.grid(G[:, ::-1] + off, U, 'wood', WOOD, True, .9)


def car(B):
    """The control car: glass all round, a wheel under it."""
    z = HIGH - radius(202) - 1.1; L, W, H = 9.2, 2.5, 2.6; n = B.round(30, 10); a = np.linspace(0, 2 * math.pi, n + 1); p = lambda t, k: (math.copysign(abs(math.cos(t)) ** .62, math.cos(t)) * W / 2 * k, math.copysign(abs(math.sin(t)) ** .8, math.sin(t)) * L / 2 * (.86 + .14 * k)); rows = [(.02, -1.75), (.62, -1.72), (.9, -1.5), (1., -1.1), (1.02, -.45), (1.02, .52), (.98, .9), (.94, 2.4)]; off = .7
    P = np.array([[(*p(t, k), z + h) for t in a] for k, h in rows]) + (0, off, 0); U = np.array([[(t * 2.9, h) for t in a] for k, h in rows]); B.grid(P, U, 'paint', WHITE, True, .8)
    if B.fine(.1):
        m = 26
        for i in range(m):
            t0, t1 = (2 * math.pi * (i + q) / m for q in (.09, .91)); c = (t0 + t1) / 2; g = np.array([(*p(t, 1.02 + .012), z + h) for t, h in ((t0, -.42), (t1, -.42), (t1, .5), (t0, .5))]) + (0, off, 0); B.quad(*g, 'glass', PANE); e = np.array([(*p(c, 1.02 + .02), z + h) for h in (-.42, .5)]) + (0, off, 0); B.beam(e[0], e[1], .03, .03, 'paint', SILVER)
        B.tube([np.array([*p(t, 1.12), z - 1.02]) + (0, off, 0) for t in a], .025, 5, 'iron', STEEL)         # the rail the ground crew holds
    wheel(B, (0, off + .3, z - 2.3), .5) if B.fine(.2) else None


def decks(B):
    """Two rows of slanting windows on each side, A deck above B deck."""
    for port in (False, True):
        for a, s0, s1, h, n in ((-50, 173.8, 187.4, .95, 11), (-60, 175.2, 186.2, .55, 9)):
            for i in range(n):
                s = s0 + (s1 - s0) * (i + .5) / n; f = gore(s, a, port); w = (s1 - s0) / n * .84
                if B.fine(.3):
                    B.face(f, [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)], (), .02, 'glass', PANE)
                if B.fine(.05):
                    for y in (-h / 2 - .04, h / 2 + .04):
                        B.box(f, -w / 2 - .08, w / 2 + .08, y - .04, y + .04, 0, .05, 'paint', WHITE)
                    for x in (-w / 2 - .04, 0, w / 2 + .04):
                        B.box(f, x - .025, x + .025, -h / 2, h / 2, 0, .045, 'paint', WHITE)


def letters(B):
    text = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'hindenburg.json')))
    if not B.fine(.4):
        return
    for name, s0, s1, tall, color in (('D-LZ129', 107.2, 121., 2.55, DARK), ('Hindenburg', 208.2, 223.6, 1.8, RED)):
        w = text[name]; k = (s1 - s0) / w['width']
        for port in (False, True):
            for x, wide, loops in w['letters']:
                m = (x + wide / 2) * k; s = s1 - m if port else s0 + m; f = gore(s, -30, port); area = lambda l: sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(l, l[1:] + l[:1]))
                big = sorted(([((p - wide / 2) * k, (q - .5) * tall) for p, q in l] for l in loops), key=lambda l: -abs(area(l)))
                own = []
                for l in big:
                    host = next((o for o in own if inside(l[0], o[0])), None)
                    if host is not None and not any(inside(l[0], h) for h in host[1]):
                        host[1].append(l)
                    else:
                        own.append((l, []))
                for l, holes in own:
                    B.face(f, l, holes, .02, 'paint', color, gloss=.5)


def inside(p, poly):
    x, y = p; c = False
    for (a, b), (d, e) in zip(poly, poly[1:] + poly[:1]):
        if (b > y) != (e > y) and x < (d - a) * (y - b) / (e - b) + a:
            c = not c
    return c


def ropes(B):
    if not B.fine(.03) and B.detail > 2:
        return
    r = .03 if B.detail == 0 else .05
    for k in (1, -1):        # 413 feet each, let down from the bow and lying over the field
        a = spot(244.2, -90 + 50 * k); t = np.linspace(0, 1, 15)[:, None]; b = np.array([k * 17., a[1] + 9, .05]); hang = a + (b - a) * np.concatenate([t ** 1.7, t ** 1.7, t], 1); u = np.linspace(0, 1, 14)[1:, None]; lie = b + np.concatenate([k * (u * 38 + 2.2 * np.sin(u * 9)), u * 20 + 1.7 * np.sin(u * 7 + 1), 0 * u], 1); B.tube(np.concatenate([hang, lie]), r, B.round(6, 3), 'wood', srgb('#8d7a57'))


def mast(B, y):
    """The mast on rails: a square tower on four splayed legs, a cup on its top. 22.9 m."""
    T = 22.9; c = STEEL; o = np.array([0, y, 0.])
    tower = [(1.35, 1.2), (1.35, 13.2), (1.05, 16.1), (.62, 19.6)]
    for (w0, z0), (w1, z1) in zip(tower, tower[1:]):
        for i in range(4):
            a, b = [((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))][i]; n = np.array([a[0] + b[0], a[1] + b[1], 0.]) / 2; p0, p1, q0, q1 = (o + np.array([v[0] * w, v[1] * w, z]) for v, w, z in ((a, w0, z0), (b, w0, z0), (a, w1, z1), (b, w1, z1))); truss(B, p0, q0, .2, .16, n, c)
            m = max(1, round((z1 - z0) / 2.2))
            for j in range(m):
                e = lambda v0, v1, t: v0 + (v1 - v0) * t; l0, r0, l1, r1 = e(p0, q0, j / m), e(p1, q1, j / m), e(p0, q0, (j + 1) / m), e(p1, q1, (j + 1) / m); truss(B, l1, r1, .13, .1, n, c)
                if B.fine(.12):
                    truss(B, l0, r1, .1, .06, n, c); truss(B, r0, l1, .1, .06, n, c)
    for a in ((-1, -1), (1, -1), (1, 1), (-1, 1)):            # legs: a truss that widens in the middle
        d = np.array([a[0], a[1], 0.]) / math.sqrt(2); top, low, foot = o + d * 1.9 + (0, 0, 13.), o + d * 2.0 + (0, 0, 6.2), o + d * 11.6 + (0, 0, 1.1); n = np.cross(d, (0, 0, 1)); truss(B, top, foot, .34, .26, n, c); truss(B, low, foot, .26, .2, n, c); truss(B, top, low, .2, .16, n, c)
        if B.fine(.12):
            for j in range(7):
                u, v = j / 7.4, (j + .5) / 7.4; truss(B, top + (foot - top) * u, low + (foot - low) * v, .11, .08, n, c); truss(B, low + (foot - low) * v, top + (foot - top) * (j + 1) / 7.4, .11, .08, n, c)
        f = o + d * 11.6; B.box(Frame(f, (1, 0, 0), (0, 1, 0)), -1.1, 1.1, -.6, .6, .35, 1.15, 'iron', c, True)
        for x in (-.7, .7):
            B.tube([f + (x, -.28, .42), f + (x, .28, .42)], .42, B.round(14, 6), 'iron', c, caps=True)
    B.box(Frame(o, (1, 0, 0), (0, 1, 0)), -1.7, 1.7, -1.7, 1.7, 1.0, 1.25, 'iron', c, True); B.box(Frame(o + (0, 0, 19.6), (1, 0, 0), (0, 1, 0)), -1.15, 1.15, -1.15, 1.15, 0, .12, 'iron', c, True)
    B.lathe(o[:2], [(.55, 19.7), (.5, 20.6), (.75, 20.7), (.75, 21.2), (.42, 21.3), (.36, 21.9), (.6, T), (.5, T), (.25, 22.2), (0, 22.2)], B.round(18, 6), 'iron', c)
    if B.fine(.1):
        for i in range(4):
            a, b = [((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))][i]
            for h in (.5, 1.):
                B.beam(o + (a[0] * 1.15, a[1] * 1.15, 19.7 + h), o + (b[0] * 1.15, b[1] * 1.15, 19.7 + h), .05, .05, 'iron', c)
        for k in np.arange(1.4, 19.4, .32):          # the ladder
            B.beam(o + (-.24, -1.45 + max(0, k - 13.2) * .11, k), o + (.24, -1.45 + max(0, k - 13.2) * .11, k), .03, .03, 'iron', c)


def build(B):
    hull(B)
    for a, short in ((0, 0), (90, 0), (180, 0), (270, 1.1)):          # the lower fin was cut to clear the ground
        fin(B, a, short)
    for ring, angle, toe in ((92, -55, 3), (140, -39, 4)):
        for side in (1, -1):
            engine(B, ring, angle, side, toe)
    car(B); decks(B); letters(B); ropes(B); mast(B, 244.5 - CAR + 217)
    if B.fine(.2):
        wheel(B, (0, 31.8 - CAR, HIGH - 21.7), .5)
