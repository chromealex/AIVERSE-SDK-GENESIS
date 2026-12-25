"""The Golden Gate Bridge (1937): towers, cables, the stiffening truss and the approaches; the roadway itself is laid by the town (examples/planet/Spans.h) and its
line and height are read from there, so that the two never part. The plan of the legs, struts, pylons and piers and the heights of the steps are from the map; towers
227.4 m, 152.4 m of them above the road, main span 1280 m, sag 143 m, hangers every 15.24 m, panels of 7.62 m: known numbers. The members, brackets, lamps,
railings, arch and trestles are drawn by eye from photographs of open licence.

Everything is built in the bridge's own metres: x to the right of who looks along it, y along it from the middle, z above the sea. A piece is grown round
its own middle, `Piece`, and stands in Landmarks.h with `sea`."""
import math
import pathlib
import re

import numpy as np

from iron import cross, truss
from kit import Frame, srgb, wall

RED, SHADE, STONE, GREY, ROPE = srgb('#ab4d3b'), srgb('#934435'), srgb('#a9a294'), srgb('#8c8a84'), srgb('#984538')
TEXT = (pathlib.Path(__file__).parents[2] / 'examples/planet/Spans.h').read_text(); KNOTS = np.array([[float(v) for v in q] for q in re.findall(r'\{(-?[\d.]+),(-?[\d.]+),([\d.]+)\}', re.search(r'kGoldenGate\[\]=\{(.*?)\};', TEXT).group(1))])
TOWER, PYLON, ROOT, X, PANEL, S = 642., 985., 225.6, 13.7, 7.62, 'iron'
high = lambda s: float(np.interp(s, KNOTS[:, 0], KNOTS[:, 2])); aside = lambda s: float(np.interp(s, KNOTS[:, 0], KNOTS[:, 1]))
BEND = 2 * (ROOT - 82.4) / TOWER ** 2


def cable(s):
    s = abs(s)
    if s <= TOWER:
        return 82.4 + BEND / 2 * s * s
    t = (s - TOWER) / (PYLON - TOWER); return ROOT + (high(PYLON) + 5.2 - ROOT) * t - BEND / 2 * (s - TOWER) * (PYLON - s)


class Piece:
    """Places along the bridge, seen from the middle of one piece of it."""
    def __init__(self, s0):
        self.s0 = s0

    def __call__(self, x, s, z=0., deck=True):
        """x across, s along; z from the roadway, or above the sea."""
        e = 1.; d = np.array([aside(s + e) - aside(s - e), 2 * e]); d /= np.linalg.norm(d); return np.array([aside(s) + x * d[1], s - x * d[0] - self.s0, (high(s) if deck else 0.) + z])


def hangers(B, at, s0, s1):
    """A stretch of the two cables with everything that hangs on them."""
    for k in (-1, 1):
        n = max(2, int((s1 - s0) / (3.8 if B.fine(.1) else 7.62 if B.fine(1.) else 24))); B.tube([at(k * X, s, cable(s), False) for s in np.linspace(s0, s1, n + 1)], .465, B.round(14, 4), 'paint', RED)
        if B.fine(.1):      # lines for the hands of those who walk on the cable
            for d in (-.42, .42):
                q = [at(k * X + d, s, cable(s) + 1.45, False) for s in np.linspace(s0, s1, n + 1)]
                for a, b in zip(q, q[1:]):
                    B.beam(a, b, .03, .03, S, GREY)
        if B.detail > 3:
            continue
        i = math.ceil(s0 / (2 * PANEL) + .01)
        while (s := i * 2 * PANEL) < s1 - .01:
            i += 1; c, h = cable(s), high(s)
            if abs(s) > PYLON - 5 or abs(abs(s) - TOWER) < 8 or c < h + .8:
                continue
            slope = (cable(s + 1) - cable(s - 1)) / 2; d = np.array([0, 1, slope]) / math.hypot(1, slope); p = at(k * X, s, c, False)
            if B.fine(.3):
                B.tube([p - d * .62, p - d * .6, p + d * .6, p + d * .62], [.47, .56, .56, .47], B.round(14, 5), S, RED)
            if B.fine(.08):
                for a in (-.42, .42):
                    for b in (-.17, .17):
                        q = at(k * X + a, s + b, h - .3, False); B.tube([q, p + (a, b, -.05)], .036, 5, 'paint', ROPE)
                    B.beam(p + d * a * .9 + (0, 0, .5), p + d * a * .9 + (0, 0, .75), .07, .9, S, RED, up=(1, 0, 0))
                B.beam(at(k * X, s, h + 1.7, False) - (.52, 0, 0), at(k * X, s, h + 1.7, False) + (.52, 0, 0), .46, .14, S, RED)
            elif B.fine(.16):
                for a in (-.42, .42):
                    B.beam(at(k * X + a, s, h - .3, False), p + (a, 0, 0), .16, .42, 'paint', ROPE, up=(1, 0, 0))
            else:
                B.beam(at(k * X, s, h - .3, False), p, .5 if B.detail < 3 else .75, .5 if B.detail < 3 else .75, 'paint', ROPE)


def stiffening(B, at, s0, s1, bottom=True, deep=7.62, lamps=True, half=X):
    """The truss at both sides of the roadway, the floor beams between them, railings and lamps, over whole panels from s0 to s1."""
    n = max(1, round((s1 - s0) / PANEL)); q = np.linspace(s0, s1, n + 1); top, low = -.5, -.5 - deep
    for k in (-1, 1):
        x = k * half; step = 1 if B.detail < 4 else 3; m = (k, 0, 0)
        for a, b in zip(q[:-1:step], np.append(q[step::step], q[-1])):
            if a == b:
                continue
            B.beam(at(x, a, top), at(x, b, top), .8, .8, S, RED); B.beam(at(x, a, low), at(x, b, low), .8, .7, S, RED)
        for i in range(n) if B.detail < 4 else ():
            a, b = q[i], q[i + 1]; up, down = (b, a) if i % 2 else (a, b); truss(B, at(x, up, top - .4), at(x, down, low + .35), .62, .6, m, RED)
            if B.fine(.4) and i:
                truss(B, at(x, a, top - .4), at(x, a, low + .35), .5, .5, m, RED)
            if B.fine(.3):      # plates at the joints
                for z, up2 in ((top, i % 2 == 0), (low, i % 2)):
                    if up2:
                        for g in (.33, -.33):
                            u, v = at(x + g, a - 1.05, z), at(x + g, a + 1.05, z); d = (0, 0, -1.) if z == top else (0, 0, 1.); f = [u, v, v + np.multiply(d, 1.1) + (0, -.45, 0), u + np.multiply(d, 1.1) + (0, .45, 0)]; B.quad(*(f if (g > 0) == (z != top) else f[::-1]), S, RED)
    for i in range(0, n + 1, 1 if B.detail < 3 else 2):      # below the slab
        if B.detail > 3:
            break
        s = q[i]; truss(B, at(-half, s, -1.9), at(half, s, -1.9), 2.3, .45, (0, 1, 0), SHADE)
        if bottom and B.fine(.5):
            truss(B, at(-half, s, low), at(half, s, low), .7, .5, (0, 0, 1), SHADE)
            if i % 2 == 0 and i + 2 <= n:
                for k in (-1, 1):
                    truss(B, at(k * half, s, low), at(0, q[i + 1], low), .55, .35, (0, 0, 1), SHADE); truss(B, at(0, q[i + 1], low), at(k * half, q[i + 2], low), .55, .35, (0, 0, 1), SHADE)
    if B.fine(.3):
        for a, b in zip(q, q[1:]):
            for x in np.linspace(-10.2, 10.2, 8):
                B.beam(at(x, a, -.72), at(x, b, -.72), .28, .5, S, SHADE)
    for k in (-1, 1):
        railing(B, at, [(k * 13.32, s) for s in q], k)
        if B.fine(.3):      # between road and walk: a pipe on posts with ropes
            for a, b in zip(q, q[1:]):
                B.beam(at(k * 9.85, a, 1.24), at(k * 9.85, b, 1.24), .15, .15, 'paint', RED); B.beam(at(k * 9.85, a, .12), at(k * 9.85, b, .12), .3, .34, 'concrete', GREY)
                if B.fine(.1):
                    for z in (.45, .65, .85, 1.03):
                        B.beam(at(k * 9.85, a, z), at(k * 9.85, b, z), .022, .022, S, GREY)
                    for t in (0, .333, .667):
                        s = a + (b - a) * t; B.beam(at(k * 9.85, s, .28), at(k * 9.85, s, 1.18), .16, .08, S, RED, up=(1, 0, 0))
        if lamps and B.detail < 4:
            for i in range(3, n, 6):
                lamp(B, at, k, q[i])


def railing(B, at, line, k):
    """The outer railing: broad flat bars between posts under pointed caps. It may go round a leg of a tower."""
    for (x0, a), (x1, b) in zip(line, line[1:]):
        p, q = at(x0, a, .12), at(x1, b, .12); l = np.linalg.norm(q - p); d = (q - p) / l; n = np.cross(d, (0, 0, 1)); up = np.array([0, 0, 1.])
        if B.detail > 2:
            if B.detail < 4:
                B.beam(p + up * .6, q + up * .6, .1, .9, S, RED)
            continue
        B.beam(p + up * 1.2, q + up * 1.2, .2, .12, S, RED); B.beam(p + up * .22, q + up * .22, .16, .14, S, RED); posts = max(1, round(l / 3.81))
        for i in range(posts):
            o = p + d * l * i / posts; B.beam(o + up * -.1, o + up * 1.34, .26, .26, S, RED, up=n)
            if B.fine(.1):
                B.beam(o + up * 1.34, o + up * 1.42, .34, .34, S, RED, up=n); m = max(1, round(l / posts / .32)); B.quad(o + up * 1.42 + (.13, -.13, 0), o + up * 1.42 + (.13, .13, 0), o + up * 1.5 + (0, .13, 0), o + up * 1.5 + (0, -.13, 0), S, RED)
                for j in range(1, m):
                    c = o + d * l / posts * j / m; B.beam(c + up * .28, c + up * 1.15, .035, .15, S, RED, up=n)
        if not B.fine(.1):      # from farther off: every second bar, broader
            m = max(1, round(l / (.8 if B.detail == 1 else 1.6)))
            for j in range(m):
                c = p + d * l * (j + .5) / m; B.beam(c + up * .28, c + up * 1.15, .05, .32 if B.detail == 1 else .7, S, RED, up=n)


def lamp(B, at, k, s):
    """A slender post at the kerb whose arm bends over the road; its glass shines by itself."""
    x = k * 10.15; o = at(x, s, .1)
    if B.fine(.16):
        B.beam(o, o + (0, 0, 1.3), .34, .34, S, RED, up=(1, 0, 0))
    r = 1.15; n = B.round(8, 3); path = [o + (0, 0, 1.2), o + (0, 0, 7.4)] + [o + (-k * r * (1 - math.cos(t)), 0, 7.4 + r * math.sin(t)) for t in np.linspace(0, math.pi / 2, n + 1)[1:]] + [o + (-k * 2.1, 0, 8.55)]
    for a, b in zip(path, path[1:]):
        B.beam(a, b, .15, .2, S, RED, up=(0, 1, 0))
    h = o + (-k * 2.55, 0, 8.45); B.beam(h - (.5, 0, 0), h + (.5, 0, 0), .42, .2, S, RED); B.quad(h + (-.45, -.18, -.11), h + (-.45, .18, -.11), h + (.45, .18, -.11), h + (.45, -.18, -.11), 'paint', srgb('#ffd9a0'), gloss=0.)
    if B.fine(.1):
        B.beam(h - (.45, 0, .16), h + (.45, 0, -.16 - .32 + .32), .02, .02, S, RED)


def stepped(steps, x=0., y=0.):
    """A plan of crossed oblongs: half widths (across, along) from the broadest across to the longest along."""
    q = []
    for i, (w, h) in enumerate(steps):
        q += [(w, steps[i - 1][1] if i else 0.)] if i else []; q.append((w, h))
    q = [p for i, p in enumerate(q) if not i or p != q[i - 1]]; r = q[::-1]
    return [(x + a, y + b) for a, b in [*q, *[(-a, b) for a, b in r], *[(-a, -b) for a, b in q], *[(a, -b) for a, b in r]]]


def concrete(B, at, x0, x1, s0, s1, z0, z1, color=STONE, stuff='concrete', top=True):
    c = [at(x, s, 0, False)[:2] for x, s in ((x0, s0), (x1, s0), (x1, s1), (x0, s1))]; B.prism(c, z0, z1, stuff, color, top)


def pylon(B, at, x0, x1, s0, s1, foot, top):
    """A concrete tower of the approaches: tapering in steps, fluted, with a crown."""
    for z0, z1, g in ((foot, foot + (top - foot) * .35, .5), (foot + (top - foot) * .35, top - 13, .25), (top - 13, top - 2.4, 0.), (top - 2.4, top, -.45)):
        concrete(B, at, x0 - g, x1 + g, s0 - g, s1 + g, z0, z1)
    if B.fine(.3):
        for x, n in ((x0, -1), (x1, 1)):
            for t in (.2, .4, .6, .8):
                s = s0 + (s1 - s0) * t; concrete(B, at, min(x, x + n * .3), max(x, x + n * .3), s - .45, s + .45, top - 13, top - 3.2)
        for s, n in ((s0, -1), (s1, 1)):
            for t in (.27, .73):
                x = x0 + (x1 - x0) * t; concrete(B, at, x - .4, x + .4, min(s, s + n * .3), max(s, s + n * .3), top - 13, top - 3.2)


def trestle(B, at, s, foot, half=11.5, long=7.5, top=-8.3):
    """A steel tower under the approach: four legs, braced crosswise on each side."""
    h = high(s) + top; n = max(1, round((h - foot) / 9.5)); z = np.linspace(foot, h, n + 1); c = lambda i, j: at((-half, half, half, -half)[i % 4], s + (-long, -long, long, long)[i % 4], z[j], False)
    for i in range(4):
        B.beam(c(i, 0), c(i, n), 1., 1., S, RED, up=(1, 0, 0)); f = c(i, 0); B.prism([(f[0] + a * 1.5, f[1] + b * 1.5) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))], foot - 5, foot + 1., 'concrete', STONE)
        for j in range(n):
            a, b = c(i, j), c(i + 1, j); u, v = c(i + 1, j + 1), c(i, j + 1); m = np.cross(b - a, v - a)
            if B.detail < 4:
                wide = np.linalg.norm(b - a) > 18; parts = 2 if wide else 1; L = lambda p, q, t: p + (q - p) * t
                for g in range(parts):
                    cross(B, L(a, b, g / parts), L(a, b, (g + 1) / parts), L(v, u, (g + 1) / parts), L(v, u, g / parts), .6, .4, RED, sub=False)
                    if g:
                        truss(B, L(a, b, .5), L(v, u, .5), .6, .5, m, RED)
            truss(B, v, u, .7, .6, m, RED)
