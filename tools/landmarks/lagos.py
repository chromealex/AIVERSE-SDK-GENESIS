"""The National Arts Theatre in Lagos, 1976, now the Wole Soyinka Centre: a saddle of a hat on forty white ribs over a low terrace. The outline of the terrace (a drum of 62 m
with four wings that reach 93.5 m) from the map; 31 m at the peak is what the press gives, all else - radius of the hat, storeys, colours - by eye from photographs.
Which way the peak with the arms looks is a guess: over the court where the southern avenue ends."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, grow, rect, ring, srgb, wall

WHITE, SAND, DARK, SEAT, GLASS_ = srgb('#d3d1ca'), srgb('#a59c8c'), srgb('#3a322c'), srgb('#6d675d'), srgb('#39444a')
HALL = ((-1.5, 43.5), (88.2, 133.2), (178.3, 222.9), (268., 309.))      # degrees each wing takes
FRONT = math.radians(245.5); DECK, FLOOR, RIBS = 5.4, 8.9, 40


def outline(d=0.):
    out = []
    for i, (p, q) in enumerate(HALL):
        n = 10; out += [((93.5 + d) * math.cos(math.radians(t)), (93.5 + d) * math.sin(math.radians(t))) for t in np.linspace(p, q, n + 1)]; r = HALL[(i + 1) % 4][0] + (360 if i == 3 else 0); out += [((62. + d) * math.cos(math.radians(t)), (62. + d) * math.sin(math.radians(t))) for t in np.linspace(q + 1, r - 1, n + 1)]
    return out


def rim(a):
    """Height of the brim: a peak over the front, a lower one behind, dips at the sides."""
    c = np.cos(np.asarray(a) - FRONT); return 20.4 + 9.2 * np.abs(c) ** 1.7 * np.where(c > 0, 1., .72)


LEVELS = ((FLOOR, 44.5), (12.9, 46.6), (13.7, 47.2), (17.2, 49.2), (18., 49.6))


def radius(z, a):
    top = rim(a); z = np.asarray(z, float); return np.where(z < 18, np.interp(z, [l[0] for l in LEVELS], [l[1] for l in LEVELS]), 49.6 + 4.6 * np.clip((z - 18) / np.maximum(top - 18, .5), 0, 1) ** .8 * np.clip((top - 18) / 11.6, .35, 1))


def shell(B, z0, z1, stuff, color, inside=0., n=RIBS * 2, rows=1):
    """A ring of the hat between two heights; a height may be a function of the angle."""
    a = np.linspace(0, 2 * math.pi, n + 1); lo, hi = (np.broadcast_to(z(a) if callable(z) else z, a.shape) for z in (z0, z1)); Z = np.stack([lo + (hi - lo) * i / rows for i in range(rows + 1)]); R = np.stack([radius(z, a) for z in Z]) - inside
    B.grid(np.stack([R * np.cos(a), R * np.sin(a), Z], -1), np.stack([np.broadcast_to(a * 48, Z.shape), Z], -1), stuff, color)


def hat(B):
    fine = B.fine(.5); n = RIBS * (4 if fine else 1)
    B.lathe((0, 0), [(52, DECK), (52, FLOOR - 1.)], B.round(80, 24), 'glass', GLASS_); B.lathe((0, 0), [(52, FLOOR - 1.1), (57.5, FLOOR - .95), (57.6, FLOOR - .1), (57.4, FLOOR), (44, FLOOR + .02)], B.round(96, 24), 'concrete', WHITE, smooth=False)
    if B.fine(.3):
        for k in range(RIBS * 2):
            t = 2 * math.pi * k / RIBS / 2; c, s = math.cos(t), math.sin(t); B.beam((52.2 * c, 52.2 * s, DECK), (52.2 * c, 52.2 * s, FLOOR - 1), .5, .5, 'concrete', WHITE, up=(c, s, 0))
    shell(B, FLOOR, 13.35, 'glass', GLASS_, .9, n); shell(B, 13.6, 17.65, 'glass', srgb('#2b3236'), .9, n); shell(B, 18., lambda a: rim(a) - .5, 'seam', DARK, .5, n, 5 if fine else 2)
    a = np.linspace(0, 2 * math.pi, n + 1); hang = np.abs(np.sin(a * RIBS / 2)) if fine else np.zeros_like(a)      # beams that hang through between the ribs like cloth
    for z0, z1 in ((12.9, 13.7), (17.2, 18.)):
        rows = [(z0 + .35 * (1 - hang), 1.2 * 0 - .1), (z0 + .35 * (1 - hang), .35), (np.full_like(a, z1), .35), (np.full_like(a, z1), -1.)]; rows[0] = (rows[0][0], -1.)
        P = np.stack([np.stack([(radius(z, a) + d) * np.cos(a), (radius(z, a) + d) * np.sin(a), z], -1) for z, d in rows]); B.grid(P, np.stack(np.broadcast_arrays(a[None] * 48, np.array([0, 1.3, 2.1, 3.4])[:, None]), -1), 'concrete', WHITE, False)
    top = rim(a); r = radius(top, a); prof = [(-.6, -.9), (.25, -.8), (.5, -.1), (.35, .45), (-1.2, .5), (-1.3, -.4)]; P = np.stack([np.stack([(r + d) * np.cos(a), (r + d) * np.sin(a), top + h], -1) for d, h in prof]); B.grid(P, np.stack(np.broadcast_arrays(a[None] * 48, np.arange(6)[:, None] * .8), -1), 'concrete', WHITE, False)
    # The roof sinks from the brim to a flat middle.
    m = 10 if fine else 4; T = np.linspace(0, 1, m + 1)[:, None]; R = (r - 1.2) * (1 - T) + .5 * T; Z = (top + .1) * (1 - T) ** 1.5 + 21.4 * (1 - (1 - T) ** 1.5); B.grid(np.stack([R * np.cos(a), R * np.sin(a), Z], -1), np.stack(np.broadcast_arrays(a[None] * 48, T * 50), -1), 'concrete', srgb('#aaa89f'))
    B.lathe((0, 0), [(13, 21), (13, 23.6), (13.4, 23.7), (13.4, 24.2), (0, 24.6)], B.round(48, 12), 'concrete', WHITE)
    for k in range(RIBS):
        t = 2 * math.pi * (k + .5) / RIBS + FRONT; c, s = np.array([math.cos(t), math.sin(t)]), np.array([-math.sin(t), math.cos(t)]); h = float(rim(t)); zs = [FLOOR, 13.3, 17.6] + ([(18 + h) / 2] if fine and h > 21 else []) + [h + 1.7]; w = .34
        o = [(float(radius(min(z, h), t)) + e, z) for z, e in zip(zs, (.9, .95, 1., 1.05, 1.1) if len(zs) == 5 else (.9, .95, 1., 1.1))]; i = [(x - d, z) for (x, z), d in zip(o, (2.6, 2., 1.9, 1.7, .6) if len(zs) == 5 else (2.6, 2., 1.9, .6))]; P = lambda q, side: np.array([*(c * q[0] + s * side * w), q[1]])
        for (a0, a1), (b0, b1) in zip(zip(o, o[1:]), zip(i, i[1:])):
            B.quad(P(a0, -1), P(a0, 1), P(a1, 1), P(a1, -1), 'concrete', WHITE)
            B.quad(P(b0, -1), P(a0, -1), P(a1, -1), P(b1, -1), 'concrete', WHITE); B.quad(P(a0, 1), P(b0, 1), P(b1, 1), P(a1, 1), 'concrete', WHITE)
            B.quad(P(b0, 1), P(b0, -1), P(b1, -1), P(b1, 1), 'concrete', WHITE)
        B.quad(P(i[-1], -1), P(o[-1], -1), P(o[-1], 1), P(i[-1], 1), 'concrete', WHITE)
        if B.fine(.16):      # the bars of the windows, the folds of the dark wall
            for z0, z1, m in ((FLOOR, 12.95, 5), (13.7, 17.25, 5), (18., None, 9)):
                for j in range(1, m):
                    u = t + 2 * math.pi / RIBS * j / m; e = float(rim(u)) - .5 if z1 is None else z1; d = .4 if z1 is None else .82; q = [np.array([(float(radius(z, u)) - d) * math.cos(u), (float(radius(z, u)) - d) * math.sin(u), z]) for z in ((z0, e) if z1 else (z0, (z0 + e) / 2, e))]
                    for v0, v1 in zip(q, q[1:]):
                        B.beam(v0, v1, .1 if z1 else .16, .12, 'paint', WHITE if z0 < 13 else srgb('#4a4d4e') if z1 else srgb('#2c2520'), up=(math.cos(u), math.sin(u), 0))
            for z in (10.9,):
                u = np.linspace(t, t + 2 * math.pi / RIBS, 5); q = [np.array([(float(radius(z, v)) - .82) * math.cos(v), (float(radius(z, v)) - .82) * math.sin(v), z]) for v in u]
                for v0, v1 in zip(q, q[1:]):
                    B.beam(v0, v1, .12, .1, 'paint', WHITE)
    # The arms of the country over the front, much simplified: a shield with a wavy pall between two horses, an eagle over it.
    if B.fine(.8):
        z = 24.; r = float(radius(z, FRONT)) + .05; c, s = math.cos(FRONT), math.sin(FRONT); u = np.array([c * .37, s * .37, .93]); F = Frame((r * c, r * s, z), (-s, c, 0), u); PALE = srgb('#e2e1dc')
        B.slab(F, [(-.9, 1.4), (-.9, 0), (-.55, -.9), (0, -1.4), (.55, -.9), (.9, 0), (.9, 1.4)], 0, .16, 'paint', PALE)
        for a, b in (((-.7, 1.2), (0, .2)), ((.7, 1.2), (0, .2)), ((0, .2), (0, -1.2))):
            B.beam(F(*a, .2), F(*b, .2), .24, .06, 'paint', DARK, up=F.z)
        for k in (-1, 1):
            q = [(1.2, -1.5), (1.55, -1.5), (1.6, -.3), (2.2, -.6), (2.5, -1.4), (2.75, -1.3), (2.6, .1), (1.9, .7), (1.7, 1.6), (1.35, 1.9), (1.05, 1.5), (1.35, 1.2), (1.3, .2)]; B.slab(F, [(x * k, y) for x, y in (q if k > 0 else q[::-1])], 0, .16, 'paint', PALE)
        B.slab(F, [(-.3, 1.75), (.3, 1.75), (.45, 2.2), (1.2, 2.9), (.4, 2.75), (.15, 3.1), (-.15, 3.1), (-.4, 2.75), (-1.2, 2.9), (-.45, 2.2)], 0, .16, 'paint', srgb('#a3402f')); B.box(F, -2.2, 2.2, -2.1, -1.7, 0, .14, 'paint', PALE)


def terrace(B):
    """The low house under it: walls of leaning panels with dark gaps, a flat roof one walks on, broad stairs in the middle of the wings."""
    p = outline(); n = len(p); B.face(Frame((0, 0, DECK), (1, 0, 0), (0, 1, 0)), p, (), 0, 'panel', srgb('#a3a199'))
    for i in range(n):
        a, b = p[i], p[(i + 1) % n]; f, l = wall(a, b); wing = math.hypot(*a) > 80 and math.hypot(*b) > 80; B.face(f, rect(l, DECK), (), -.9 if wing else 0, 'concrete', DARK if wing else SEAT)
        if wing:      # two panels to a side, a slit between them
            for x in (-l / 4, l / 4):
                w = l / 4 - .45; q = [(x - w, .55, .1), (x + w, .55, .1), (x + w, 3.6, .75), (x - w, 3.6, .75)]; B.quad(*(f(*v) for v in q), 'concrete', SAND); B.quad(f(x - w, 0, -.9), f(x + w, 0, -.9), f(x + w, .55, .1), f(x - w, .55, .1), 'concrete', SEAT)
                B.quad(f(x - w, 3.6, .75), f(x + w, 3.6, .75), f(x + w, 3.6, -.9), f(x - w, 3.6, -.9), 'concrete', SAND)
                for k in (-1, 1):
                    e = [f(x + k * w, .55, .1), f(x + k * w, .55, -.9), f(x + k * w, 3.6, -.9), f(x + k * w, 3.6, .75)]; B.quad(*(e if k > 0 else e[::-1]), 'concrete', SAND)
            pane(B, f, 0, 3.7, l - .4, 1., -.86)
        else:
            w = max(1, int(l / 3.4)); X = -l / 2 + (np.arange(w) + .5) * l / w; many(B, f, X - l / w * .42, .15, l / w * .84, 3.3, .03, 'glass', glow(w, i)) if B.fine(.8) else None
            if B.fine(.3):
                for x in X:
                    B.box(f, x - l / w * .5 - .12, x - l / w * .5 + .12, 0, 3.7, 0, .3, 'concrete', WHITE)
    B.moulding(p, [(0, DECK - .75), (1.1, DECK - .7), (1.1, DECK + .9), (.8, DECK + .95), (.8, DECK)], 'concrete', WHITE)
    for k, (a, b) in enumerate(HALL):
        t = math.radians((a + b) / 2); f = Frame((94.4 * math.cos(t), 94.4 * math.sin(t), 0), (-math.sin(t), math.cos(t), 0), (0, 0, 1), (math.cos(t), math.sin(t), 0)); m = 32 if B.fine(.16) else 16 if B.fine(.3) else 5; h = (DECK + .9) / m
        for i in range(m):
            B.box(f, -11, 11, 0, DECK + .9 - h * i, .36 * 32 / m * i - .1, .36 * 32 / m * (i + 1), 'panel', srgb('#8c6f60'))
        for x in (-11.5, 11.5):
            u = [(0, -.5), (0, DECK + 1.9), (12.2, 1.), (12.2, -.5)]
            for d in (-.4, .4):
                q = [f(x + d, y, z) for z, y in u]; B.quad(*(q if d > 0 else q[::-1]), 'concrete', WHITE)
            B.quad(f(x - .4, 1., 12.2), f(x + .4, 1., 12.2), f(x + .4, DECK + 1.9, 0), f(x - .4, DECK + 1.9, 0), 'concrete', WHITE); B.quad(f(x - .4, -.5, 12.2), f(x + .4, -.5, 12.2), f(x + .4, 1, 12.2), f(x - .4, 1, 12.2), 'concrete', WHITE)
    # The front door in the court under the peak.
    c, s = math.cos(FRONT), math.sin(FRONT); f = Frame((61.6 * c, 61.6 * s, 0), (-s, c, 0), (0, 0, 1), (c, s, 0)); B.box(f, -13, 13, 3.7, 4.5, 0, 7, 'concrete', WHITE, True); B.box(f, -10, 10, 0, 3.7, .2, .5, 'concrete', DARK)
    for x in np.arange(-9, 9.1, 2.):
        pane(B, f, x, .1, 1.8, 3.3, .54, srgb('#5a5243')); B.fine(.16) and B.box(f, x - .98, x - .9, .1, 3.5, .54, .66, 'paint', srgb('#b9bbbb'))
    for x in (-12, 12):
        B.box(f, x - .3, x + .3, 0, 3.7, 5.9, 6.5, 'concrete', WHITE, True)


def build(B):
    hat(B); terrace(B)
