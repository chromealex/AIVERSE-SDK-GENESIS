"""The New Safe Confinement over the fourth reactor of Chernobyl, as it stands in 2026. Span 257 m, length 162 m, height 108 m from chnpp.gov.ua, its place and axis
from the map. The hole of the drone of 14 February 2025 (15 m2, about 330 small cuts round it made against the fire) from the IAEA through world-nuclear-news.org; how the
sheet over it looks, the doors, the walks and the grain of the end walls are drawn by eye."""
import math

import numpy as np

from kit import Frame, arch, rect, srgb

HALF, LONG, TOP = 128.5, 81., 108.
R = (HALF ** 2 + TOP ** 2) / (2 * TOP); ZC = TOP - R; EDGE = math.asin(HALF / R) if ZC > 0 else math.pi - math.asin(HALF / R)      # the shell is a part of a circle through both feet and the crown
SHELL, WALL, RIM, STEEL, FOOT, DOOR, PATCH = srgb('#b3b8bb'), srgb('#9ea3a6'), srgb('#8f959a'), srgb('#9aa0a3'), srgb('#a29e95'), srgb('#7d858b'), srgb('#d6d8d6')
HIT = (-52., math.radians(33))        # where the drone struck: 87 m up by the plant; metres along the arch and the side are by eye


def on(x, a, out=0.):
    """A place on the shell: x along the arch, a the angle from the crown."""
    return np.array([x, (R + out) * math.sin(a), ZC + (R + out) * math.cos(a)])


def plate(B, x, a, w, l, out, stuff, color, turn=0.):
    """A small sheet lying on the shell."""
    n = np.array([0, math.sin(a), math.cos(a)]); u = np.array([1., 0, 0]); v = np.cross(n, u); c, s = math.cos(turn), math.sin(turn); f = Frame(on(x, a), u * c + v * s, v * c - u * s, n); B.box(f, -w / 2, w / 2, -l / 2, l / 2, 0, out, stuff, color)


def shell(B):
    n = (120, 72, 44, 30, 18)[B.detail]; a = np.linspace(-EDGE, EDGE, n + 1); m = (28, 14, 7, 2, 1)[B.detail]; x = np.linspace(LONG, -LONG, m + 1); wave = np.random.default_rng(4)
    def sheet(r, turn):
        P = np.stack([np.broadcast_to(x[:, None], (m + 1, n + 1)), np.broadcast_to(r * np.sin(a), (m + 1, n + 1)), np.broadcast_to(ZC + r * np.cos(a), (m + 1, n + 1))], -1); return P if turn else P[::-1]
    # Each strip of cladding took the light a little differently from the day it was laid.
    tone = np.asarray(SHELL) * np.exp(wave.normal(0, .035, (m + 1, n + 1, 1))) if m > 2 else SHELL; P = sheet(R, True).transpose(1, 0, 2)[:, ::-1]; U = np.stack(np.broadcast_arrays(x[None, ::-1], (a * R)[:, None]), -1); B.grid(P, U, 'lead', tone.transpose(1, 0, 2) if m > 2 else tone, True, .72)
    # The mouth: a rim that stands out beyond the end wall.
    for s in (-1, 1):
        for r0, r1, x0, x1, c in ((R - 2.2, R, LONG, LONG, RIM), (R - 2.2, R - 2.2, LONG - 3, LONG, RIM)):
            for p, q in zip(a[:-1], a[1:]):
                f = lambda r, t, d: (s * d, r * math.sin(t), ZC + r * math.cos(t)); k = [f(r0, p, x0), f(r1, p, x1), f(r1, q, x1), f(r0, q, x0)] if r0 != r1 else [f(r0, p, x0), f(r0, p, x1), f(r0, q, x1), f(r0, q, x0)]
                k = k if s < 0 else k[::-1]; k = k if r0 != r1 else k[::-1]; n0 = np.cross(np.subtract(k[2], k[0]), np.subtract(k[3], k[1])); want = np.array([s, 0, 0]) if r0 != r1 else -np.array([0, math.sin(p), math.cos(p)]); B.quad(*(k if np.dot(n0, want) > 0 else k[::-1]), 'paint', c, gloss=.6)


def ends(B):
    r = R - 2.2; n = B.round(96, 14); half = r * math.sin(EDGE)
    for s in (-1, 1):
        f = Frame((s * (LONG - 3), 0, 0), (0, s, 0), (0, 0, 1)); e = math.pi / 2 - math.acos(min(1, -ZC / r)) if ZC < 0 else 0; o = [(r * math.cos(t), max(0, ZC + r * math.sin(t))) for t in np.linspace(e if ZC < 0 else 0, math.pi - e, n + 1)]
        top = lambda x: ZC + math.sqrt(max(r * r - x * x, 0)); step = 5.4; ys = np.arange(-half, half + .01, step / (1 if B.fine(1) else .5)); rng = np.random.default_rng(6 + s)
        # Sheets as wide as a bay, each its own shade.
        for a, b in zip(ys, list(ys[1:]) + [half]):
            if b - a < .1:
                continue
            c = np.asarray(WALL) * math.exp(rng.normal(0, .03)); B.quad(f(a, 0), f(b, 0), f(b, top(b)), f(a, top(a)), 'seam', c, [(a, 0), (b, 0), (b, top(b)), (a, top(a))], .55)
        if B.fine(.5):      # posts of the wall and its level joints
            for y in ys[1:-1]:
                B.box(f, y - .14, y + .14, 0, top(y) - .3, 0, .22, 'paint', RIM)
            for z in (12., 27., 42., 57., 72., 87., 98.):
                w = math.sqrt(max(r * r - (z - ZC) ** 2, 0)) - 1; B.box(f, -w, w, z - .2, z + .2, 0, .34, 'paint', RIM)
        if s < 0:           # the west: gates for the parts of the cranes, a door for people
            for y, w, h in ((-58., 15., 17.), (30., 9., 10.), (70., 5., 5.6)):
                B.slab(f, rect(w + 1.6, h + .8, y), 0, .5, 'paint', RIM); B.slab(f, rect(w, h, y), .5, .62, 'seam', DOOR)
                if B.fine(.1):
                    for k in range(1, int(h / 1.1)):
                        B.box(f, y - w / 2, y + w / 2, k * 1.1 - .04, k * 1.1 + .04, .62, .7, 'paint', RIM)
        # A canopy and a row of vents under the crown.
        if B.fine(.4):
            for k in range(-4, 5):
                y = k * 7.; B.box(f, y - 1.6, y + 1.6, 91, 93.4, 0, .5, 'paint', DOOR)
                if B.fine(.05):
                    for j in range(9):
                        B.box(f, y - 1.5, y + 1.5, 91.15 + j * .25, 91.27 + j * .25, .5, .62, 'paint', RIM)


def feet(B):
    for s in (-1, 1):
        B.prism([(-LONG - 6, s * 124 - 7), (LONG - 1, s * 124 - 7), (LONG - 1, s * 124 + 14.5 if s > 0 else s * 124 + 7), (-LONG - 6, s * 124 + 14.5 if s > 0 else s * 124 + 7)] if s > 0 else [(-LONG - 6, -138.5), (LONG - 1, -138.5), (LONG - 1, -117), (-LONG - 6, -117)], 0, 1.4, 'concrete', FOOT)
        if B.fine(.4):      # blocks between the arches, where the shell meets its beam
            for k in range(13):
                x = -LONG + 5 + k * 12.6; B.box(Frame((x, s * 129.5, 1.4), (-s, 0, 0), (0, 0, 1)), -1.5, 1.5, 0, 3.1, -3, 1.3, 'concrete', FOOT)
            B.box(Frame((0, s * 128.7, 1.4), (-s, 0, 0), (0, 0, 1)), -LONG, LONG, 0, 1.1, -1, .5, 'paint', RIM)


def walks(B):
    for x in np.linspace(-LONG + 8, LONG - 8, 7):       # masts against lightning: far off too, or the height of the whole would jump
        B.tube([(x, 1.1, TOP - .1), (x, 1.1, TOP + 6.5)], [.09, .03], 6 if B.detail == 0 else 3, 'paint', STEEL)
    if not B.fine(.4):
        return
    # Steps with rails up both edges and along the crown.
    n = B.round(150, 20); t = np.linspace(-EDGE * .985, EDGE * .985, n + 1)
    for x in (-LONG + 2.2, LONG - 2.2):
        for d in (-.55, .55):
            for h in ((1.1, .6) if B.fine(.05) else (1.1,)):
                B.tube([on(x + d, a, h) for a in t[::2]], .035 if B.detail == 0 else .06, 4, 'paint', STEEL)
        if B.fine(.05):
            for a in t:
                for d in (-.55, .55):
                    B.beam(on(x + d, a), on(x + d, a, 1.12), .05, .05, 'paint', STEEL, up=(1, 0, 0))
            for a in np.linspace(t[0], t[-1], 3 * n):
                v = np.array([0, math.cos(a), -math.sin(a)]) * .13; p = on(x, a, .13); u = np.array([.5, 0, 0]); B.quad(p - u - v, p + u - v, p + u + v, p - u + v, 'iron', STEEL)
    for y in (-.6, .6):
        for h in (1.1, .6):
            B.beam((-LONG + 2, y, TOP + h), (LONG - 2, y, TOP + h), .06, .06, 'paint', STEEL)
        if B.fine(.05):
            for x in np.arange(-LONG + 2, LONG - 1.9, 2.):
                B.beam((x, y, TOP - .02), (x, y, TOP + 1.12), .05, .05, 'paint', STEEL, up=(1, 0, 0))
    B.quad((-LONG + 2, -.6, TOP + .14), (LONG - 2, -.6, TOP + .14), (LONG - 2, .6, TOP + .14), (-LONG + 2, .6, TOP + .14), 'iron', STEEL)


def wound(B):
    """What the drone and the fire crews left, under the sheet of October 2025."""
    if not B.fine(6):
        return
    x, a = HIT; plate(B, x, a, 8.4, 7.2, .1, 'paint', PATCH)
    if B.fine(.3):
        for k in range(5):
            B.box(Frame(on(x - 4.2 + k * 2.1, a, .1), (1, 0, 0), (0, math.cos(a), -math.sin(a)), (0, math.sin(a), math.cos(a))), -.05, .05, -3.6, 3.6, 0, .05, 'paint', RIM)
        r = np.random.default_rng(14)
        for _ in range(330):
            d = 5.5 + abs(r.normal(0, 9)); t = r.uniform(0, 2 * math.pi); w = r.uniform(.45, .8); plate(B, float(np.clip(x + d * math.cos(t), -LONG + 4, LONG - 4)), a + d * math.sin(t) / R, w, w * r.uniform(.8, 1.3), .03, 'paint', PATCH if r.random() < .7 else RIM, r.uniform(-.1, .1))


def build(B):
    shell(B); ends(B); feet(B); walks(B); wound(B)
