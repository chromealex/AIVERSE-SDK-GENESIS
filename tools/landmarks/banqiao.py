"""The dam of Banqiao built anew in 1993 where the flood of 1975 went through the old one: 50.5 m high, crest 120 m above the sea (en.wikipedia.org/wiki/Banqiao_Dam).
The line of the crest from the road of OpenStreetMap, the place and length of the spillway, the breadth of the banks and the pool below from Sentinel-2 (28 October 2025, 10 m a pixel).
By eye: number and shape of the gates, berms, parapet, lamps, the houses over the hoists. Metres from 32.98 N 113.62329 E, z from 70 m above the sea."""
import math

import numpy as np

from kit import rect, srgb
from works import *

TOP = 50.; CONC, PALE, ROAD, WET, STEEL, TILE = (np.asarray(srgb(c)) for c in ('#a8a498', '#b8b4a8', '#5a5a58', '#6c6a60', '#5c6a72', '#7d4436'))
NORTH = [(-30, 376), (-48, 483), (-155, 800), (-262, 1200), (-372, 1580), (-454, 1956)]; SOUTH = [(31, -575), (29, -400), (29, -151), (44, 50), (36, 160)]; A, C = np.array([36., 160.]), np.array([-30., 376.])


def bank(B, line):
    """An embankment along a line that runs north: water to the west, a dry slope with two berms to the east."""
    P = np.asarray(line, float); L = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(P, axis=0).T))]); n = max(2, int(L[-1] / (12, 24, 60, 150, 400)[B.detail])); s = np.linspace(0, L[-1], n + 1); Q = np.stack([np.interp(s, L, P[:, i]) for i in (0, 1)], -1)
    d = np.gradient(Q, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]; k = np.ones(max(1, min(7, n | 1))); m = np.stack([np.convolve(np.pad(d[:, i], len(k) // 2, 'edge'), k / len(k), 'valid') for i in (0, 1)], -1)[:n + 1]; m /= np.linalg.norm(m, axis=1)[:, None]; E = np.stack([m[:, 1], -m[:, 0]], -1)
    r = np.random.default_rng(1993); at = lambda e, z: np.concatenate([Q + E * e, np.full((n + 1, 1), z)], 1)
    def strip(prof, color, stuff='concrete', noise=.05):
        for (e0, z0), (e1, z1) in zip(prof, prof[1:]):
            a, b = at(e0, z0), at(e1, z1); w = math.hypot(e1 - e0, z1 - z0); c = np.repeat((color * np.exp(r.normal(0, noise, n + 1))[:, None])[None], 2, 0); uv = np.stack([np.stack([s, np.zeros(n + 1)], -1), np.stack([s, np.full(n + 1, w)], -1)]); B.grid(np.stack([b, a]), uv[::-1] * (1, 1), stuff, c)
    strip([(-4.6, TOP), (-4.6, TOP + 1.1), (-4.2, TOP + 1.1), (-4.2, TOP + .02)], PALE)       # the wave wall
    strip([(-4.2, TOP), (4.2, TOP)], ROAD, noise=.03); strip([(4.2, TOP), (4.2, TOP + .25), (4.6, TOP + .25), (4.6, TOP - .2)], PALE)
    strip([(-4.6 - 2.6 * TOP, 0), (-4.6, TOP + .0)], CONC); strip([(4.6, TOP - .1), (4.6 + 32, TOP - 15), (39.6, TOP - 15), (39.6 + 34, TOP - 31), (76.6, TOP - 31), (76.6 + 42, 0)], PALE * .95)
    if B.fine(.25):     # joints of the slabs, stairs down the slope
        q = at(4.6 + 32 * .5, TOP - 7.5 + .02); B.tube(q, .05, 3, 'concrete', WET)
        for i in range(0, n + 1, 2 if B.detail == 0 else 6):
            for e0, z0, e1, z1 in ((4.6, TOP - .1, 36.6, TOP - 15), (39.6, TOP - 15, 73.6, TOP - 31)):
                B.tube([(*(Q[i] + E[i] * e0), z0), (*(Q[i] + E[i] * e1), z1)], .05, 3, 'concrete', WET)
    if B.fine(.3):
        for i in range(8, n, 34 if B.detail == 0 else 68):
            for t in np.linspace(0, 1, 64 if B.detail == 0 else 16):
                p = Q[i] + E[i] * (5 + 31 * t); z = TOP - .1 - 14.9 * t; f = m[i]; B.beam((*(p - f * 1.1), z + .05), (*(p + f * 1.1), z + .05), .32, .16, 'concrete', PALE * 1.05)
    if B.fine(.1):      # lamps along the crest
        for i in range(2, n, 3):
            p = Q[i] + E[i] * 4.4; o = E[i]; B.tube([(*p, TOP), (*p, TOP + 7), (*(p - o * .3), TOP + 7.6), (*(p - o * 1.8), TOP + 7.9)], [.09, .06, .05, .04], 7, 'iron', PALE); B.beam((*(p - o * 1.6), TOP + 7.86), (*(p - o * 2.3), TOP + 7.95), .24, .08, 'iron', STEEL)


def spillway(B):
    u = (C - A) / np.linalg.norm(C - A); L = float(np.linalg.norm(C - A)); T = Turned(B, A[0], A[1], math.atan2(u[1], u[0])); r = np.random.default_rng(8); S = 'concrete'    # x along the crest to the north, y to the west, the water
    bays, bw, pw = 8, 14., 3.; x0 = (L - bays * bw - (bays + 1) * pw) / 2; H = TOP
    face = [(6, H), (-6, H), (-6, H - 6), (-38, 6), (-44, 0)]
    for a, b in ((-8, x0), (L - x0, L + 8)):        # solid parts at both ends
        for (y0, z0), (y1, z1) in zip([(8, 0)] + face, face):
            T.quad((a, y0, z0), (a, y1, z1), (b, y1, z1), (b, y0, z0), S, CONC)
        for x, e in ((a, 1), (b, -1)):
            q = [(x, y, z) for y, z in [(8, 0)] + face]; c = (x, 0, 10.)
            for p, w in zip(q, q[1:] + q[:1]):
                T.add([c, p, w], (-e, 0, 0), [(v[1], v[2]) for v in (c, p, w)], [(0, 1, 2)[::-e]], S, CONC)
    ogee = [(5, H - 34), (3, H - 17.5), (0, H - 16.5), (-4, H - 17.6), (-9, H - 22), (-16, H - 31), (-24, H - 40), (-32, 7), (-40, 4.5), (-46, 6.5), (-46, 0)]
    for k in range(bays):
        a = x0 + pw + k * (bw + pw); b = a + bw; n = B.round(8, 2)
        for (y0, z0), (y1, z1) in zip(ogee, ogee[1:]):
            for i in range(n):
                p, q = a + bw * i / n, a + bw * (i + 1) / n; c = CONC * math.exp(r.normal(0, .10)) * (.72 if z1 < H - 20 else .9); T.quad((p, y0, z0), (p, y1, z1), (q, y1, z1), (q, y0, z0), S, c)
        t = np.linspace(-.62, .42, B.round(16, 3) + 1); R = 13.; cy, cz = -11., H - 9.       # a curved gate with its arms
        arc = np.array([[(x, cy + R * math.cos(v), cz + R * math.sin(v)) for x in (a + .05, b - .05)] for v in t]); uv = np.array([[(x, v * R) for x in (a, b)] for v in t]); T.grid(arc[::-1], uv[::-1], 'iron', STEEL); T.grid(arc - (0, .05, 0), uv, 'iron', STEEL * .8)
        if B.fine(.5):
            for v in t[1:-1:2]:
                T.beam((a + .1, cy + (R - .4) * math.cos(v), cz + (R - .4) * math.sin(v)), (b - .1, cy + (R - .4) * math.cos(v), cz + (R - .4) * math.sin(v)), .25, .7, 'iron', STEEL * .85)
            for x in (a + 1.6, b - 1.6):
                for v in (-.35, .15):
                    T.beam((x, cy, cz), (x, cy + (R - .7) * math.cos(v), cz + (R - .7) * math.sin(v)), .45, .6, 'iron', STEEL)
        T.prism(rect(bw + .02, 9.6, (a + b) / 2, 0), H - 1.4, H, S, PALE)      # the bridge
        T.prism(rect(5.2, 5.6, (a + b) / 2, -9.5), H + 5.2, H + 8.6, 'plaster', PALE * 1.05); T.prism(rect(6.4, 6.8, (a + b) / 2, -9.5), H + 8.6, H + 9., 'plaster', TILE)
        if B.fine(.6):
            for y in (-6.68, -12.32):
                T.prism(rect(3.2, .05, (a + b) / 2, y), H + 6., H + 7.8, 'glass', (.05, .06, .07))
    for k in range(bays + 1):
        a = x0 + k * (bw + pw); T.prism([(a, -14), (a + pw, -14), (a + pw, 7), (a + pw / 2, 9.4), (a, 7)], 0, H - .02, S, CONC * math.exp(r.normal(0, .05)))
        T.prism([(a, -24), (a + pw, -24), (a + pw, -14), (a, -14)], 0, 31, S, CONC * .9); T.prism([(a, -46), (a + pw, -46), (a + pw, -24), (a, -24)], 0, 17, S, WET * 1.15); T.prism(rect(pw, 7., a + pw / 2, -9.5), H - .1, H + 5.2, S, PALE)
    T.prism(rect(L - 2 * x0, 4.6, L / 2, -9.5), H + 4.7, H + 5.2, S, PALE)
    if B.fine(.12):
        for y in (4.7, -4.7):
            rails(T, [(x, y, H) for x in np.linspace(0, L, 60)], PALE, step=2.)
    for x in (-8, L + 4):       # walls that hold the banks back
        q = [(6, 0), (6, H + 1.1), (-6, H + 1.1), (-38, H - 13.8), (-41, H - 13.8), (-75, H - 29.8), (-78, H - 29.8), (-120, 27), (-120, 0)]
        for (y0, z0), (y1, z1) in zip(q, q[1:]):
            T.quad((x, y0, z0), (x, y1, z1), (x + 4, y1, z1), (x + 4, y0, z0), S, PALE)
            if y0 != y1:
                T.quad((x, y0, 0), (x, y1, 0), (x, y1, z1), (x, y0, z0), S, CONC); T.quad((x + 4, y1, 0), (x + 4, y0, 0), (x + 4, y0, z0), (x + 4, y1, z1), S, CONC)
    for x in (-8, L + 4):       # walls of the pool below
        T.prism([(x, -160), (x + 4, -160), (x + 4, -120), (x, -120)], 0, 27, S, CONC)
    T.quad((-4, -160, 21.5), (L + 4, -160, 21.5), (L + 4, -38, 21.5), (-4, -38, 21.5), 'glass', (.018, .030, .032), uv=[(0, 0), (L, 0), (L, 130), (0, 130)])


def build(B):
    bank(B, NORTH); bank(B, SOUTH); spillway(B)
