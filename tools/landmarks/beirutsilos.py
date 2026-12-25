"""What is left of the grain silos of Beirut: the southern block, whose western row took the blow of 4 August 2020 last and stands; the northern block fell in July and August 2022.
Cylinders 8.5 m within, walls 17 cm, 48 m high, three rows (researchonline.ljmu.ac.uk/15968); the outline of what stands from the map (OpenStreetMap by Overture Maps).
By eye: which shells of the middle and eastern rows remain and how high, the heaps, the soot. Metres from 33.90081 N 35.51811 E, y along the rows."""
import math

import numpy as np

from kit import Frame, rect, srgb
from works import *

R, T, STEP = 4.42, .17, 8.84; TOP = 48.
CONC, DARK, SOOT, RUST, GRAIN = (np.asarray(srgb(c)) for c in ('#b3ab9b', '#8d8678', '#5c564d', '#7a5038', '#9a8152'))


def shell(B, x, y, top, a0=0., a1=2 * math.pi, seed=0, color=CONC):
    """A wall round a cylinder from angle a0 to a1; top: height or a function of the angle, torn where the wall is cut."""
    r = np.random.default_rng(seed); full = a1 - a0 > 6.28; n = max(4, int((40 if B.detail == 0 else 28 if B.detail == 1 else 16 if B.detail == 2 else 8) * (a1 - a0) / 6.283)); a = np.linspace(a0, a1, n + 1); h = np.array([top(t) if callable(top) else top for t in a]); m = 13 if B.detail < 2 else 5 if B.detail < 3 else 2
    if not full and B.detail < 3:
        h = h - np.abs(r.normal(0, 1.3, n + 1))
    s = np.linspace(0, 1, m)[:, None]; Z = s * h[None]; A = np.broadcast_to(a, Z.shape).copy()
    if not full and B.detail < 3:       # the cut edges run up and down unevenly
        for c, d in ((0, 1), (-1, -1)):
            A[:, c] += d * np.cumsum(r.normal(0, .035, m)) + d * np.abs(r.normal(0, .06, m))
    tone = color * np.exp(r.normal(0, .05))
    for rad, inner in ((R, False), (R - T, True)):
        P = np.stack([x + rad * np.cos(A), y + rad * np.sin(A), Z], -1); U = np.stack([A * rad, Z], -1)
        B.grid(P[:, ::-1] if inner else P, U[:, ::-1] if inner else U, 'concrete', tone * (.72 if inner else 1))
    if B.fine(.12):     # the thickness of the wall along its torn edges, and the bars that stick out of it
        for k in range(n):
            q = [(x + rr * math.cos(t), y + rr * math.sin(t), z) for rr, t, z in ((R, a[k], h[k]), (R, a[k + 1], h[k + 1]), (R - T, a[k + 1], h[k + 1]), (R - T, a[k], h[k]))]; B.quad(*q, 'concrete', DARK)
        if not full:
            for c, d in ((0, -1), (-1, 1)):
                for i in range(m - 1):
                    t0, t1, z0, z1 = A[i, c], A[i + 1, c], Z[i, c], Z[i + 1, c]; q = [(x + rr * math.cos(t), y + rr * math.sin(t), z) for rr, t, z in ((R - T, t0, z0), (R, t0, z0), (R, t1, z1), (R - T, t1, z1))]; B.quad(*(q if d < 0 else q[::-1]), 'concrete', DARK)
                if B.fine(.03):
                    for z in np.arange(1.5, h[c] - 1, .55):
                        t = np.interp(z, Z[:, c], A[:, c]); l = r.uniform(.2, 1.5); g = d * l / R; p = lambda u, dz, o: (x + (R - .08 + o) * math.cos(t + g * u), y + (R - .08 + o) * math.sin(t + g * u), z + dz)
                        B.tube([p(0, 0, 0), p(.5, r.uniform(-.1, .05), r.uniform(-.1, .2)), p(1, r.uniform(-.7, .1), r.uniform(-.2, .5))], .011, 3, 'iron', RUST)
            if B.fine(.03):
                for t in np.arange(a0 + .1, a1 - .1, .09):
                    z = np.interp(t, a, h); l = r.uniform(.2, 1.3); c, s2 = math.cos(t), math.sin(t); o = r.uniform(-.5, .5); B.tube([(x + (R - .08) * c, y + (R - .08) * s2, z - .1), (x + (R - .08 + o) * c, y + (R - .08 + o) * s2, z + l)], .011, 3, 'iron', RUST)
    if B.fine(.06) and full:        # marks of the sliding form
        for z in np.arange(3., (top if not callable(top) else 40), 6.):
            B.lathe((x, y), [(R + .004, z), (R + .02, z + .03), (R + .004, z + .06)], n, 'concrete', tone * .8)


def boulder(B, p, s, r, color, stuff='rubble'):
    """A broken block of wall: a box with moved corners."""
    q = np.array([[a, b, c] for c in (-1, 1) for b in (-1, 1) for a in (-1, 1)], float) * np.asarray(s) / 2 * r.uniform(.6, 1.1, (8, 3)); u = r.normal(size=(3, 3)); u, _ = np.linalg.qr(u)
    if np.linalg.det(u) < 0:
        u[0] *= -1
    q = q @ u + p
    for f in ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)):
        B.quad(*(q[i] for i in f), stuff, color)


def heap(B, x0, x1, y0, y1, h, count, seed):
    """Fallen concrete with grain between: an uneven mound, blocks on it."""
    r = np.random.default_rng(seed); n = 28 if B.detail < 2 else 12 if B.detail < 4 else 6; u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, n)); w = np.clip(np.sin(math.pi * u) * np.sin(math.pi * v), 0, 1) ** .6; bump = sum(a * np.sin(u * f + p) * np.cos(v * g + q) for a, f, g, p, q in ((.5, 7, 9, 1, 2), (.35, 13, 11, 4, 0), (.2, 23, 27, 2, 5))); z = h * w * (.75 + .25 * bump) - .4
    X, Y = x0 + (x1 - x0) * u, y0 + (y1 - y0) * v; B.grid(np.stack([X, Y, z], -1), np.stack([X, Y], -1), 'rubble', CONC * .85 * .7 + GRAIN * .3)
    if not B.fine(1.2):
        return
    for _ in range(count if B.detail == 0 else count // 3):
        a, b = r.uniform(.04, .96, 2); i, j = int(b * (n - 1)), int(a * (n - 1)); s = np.array([r.uniform(.4, 2.6), r.uniform(.4, 2.6), r.uniform(.17, .7)]) * r.uniform(.4, 1.2); p = np.array([x0 + (x1 - x0) * a, y0 + (y1 - y0) * b, z[i, j] + s[2] * .3]); boulder(B, p, s, r, CONC * r.uniform(.65, 1.05))
        if B.fine(.03) and r.random() < .4:
            q = p + r.normal(0, .3, 3); B.tube([q, q + r.normal(0, .5, 3) + (0, 0, .5), q + r.normal(0, .9, 3) + (0, 0, .7)], .011, 3, 'iron', RUST)


def build(B):
    ys = [-30.9 + k * STEP for k in range(8)]
    for k, y in enumerate(ys):      # the western row: whole, soot and stains, a roof slab with the stumps of the gallery
        shell(B, -5.6, y, TOP, seed=k, color=CONC * (1 - .05 * (k % 3))); B.lathe((-5.6, y), [(R, TOP), (.01, TOP)], B.round(28, 8), 'concrete', DARK)
        if k < 7 and B.detail < 4:      # the wedge between two neighbours
            B.prism([(-7.4, y + STEP / 2 - .9), (-3.8, y + STEP / 2 - .9), (-3.8, y + STEP / 2 + .9), (-7.4, y + STEP / 2 + .9)], 0, TOP - .1, 'concrete', DARK)
    r = np.random.default_rng(11)
    tops = (44., 46., 39., 47., 45., 41., 36., 30.)
    for k, y in enumerate(ys):      # the middle row: opened to the east, where the blow came from
        h = tops[k]; shell(B, -5.6 + STEP, y, lambda t, h=h: h * (.72 + .28 * abs(math.sin((t - .9) / 2))), .95 + r.uniform(-.15, .25), 5.35 + r.uniform(-.25, .15), seed=40 + k, color=CONC * .95)
    for k in (1, 2, 3, 6):       # low stumps of the eastern row
        shell(B, -5.6 + 2 * STEP, ys[k], lambda t, h=(9., 15., 12., 6.)[k % 4]: h * (.6 + .4 * abs(math.cos(t / 2))), 2.1, 4.4, seed=60 + k, color=CONC * .9)
    B.box(FLAT(TOP), -10.4, -.9, ys[0] - 4.6, ys[-1] + 4.6, 0, .45, 'concrete', DARK, back=True)
    if B.fine(9):
        for y in np.arange(ys[0] - 4, ys[-1] + 4, 4.4):     # posts of the gallery over the cells
            for x in (-9.8, -1.6):
                h = r.uniform(1., 5.4); B.prism(rect(.5, .5, x, y - .25), TOP + .45, TOP + .45 + h, 'concrete', CONC * .9)
        B.box(FLAT(TOP + 5.6), -10.2, -1.2, ys[0] - 4.4, ys[2], 0, .3, 'concrete', DARK, back=True)
    heap(B, -1, 27, -40, 40, 7.5, 900, 1); heap(B, -14, 26, 36, 104, 5.5, 1100, 2)
