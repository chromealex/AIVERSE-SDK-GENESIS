"""The pavilion of the memorial museum between the two pools, and the two vents of steel by West Street. Metres east and north of the middle; plan from the map, heights by eye."""
import numpy as np

from facade import PANE, many
from kit import Frame, grow, rect, srgb, wall

STEEL, MATTE, GLASS = srgb('#a3a8ab'), srgb('#6f7579'), srgb('#7f95a3')
BASE = np.array([(15.2, -11.7), (26.9, -19.), (60.9, -35.7), (70.8, -.4), (35.1, 1.), (13.4, 6.), (4.8, -4.9)]); PEAK = 5
VENTS = ([(-53.6, 38.1), (-64, 44.9), (-71.3, 11.8), (-60.9, 6)], [(-64, -7.2), (-70.8, -3.1), (-75.8, -27.1), (-69, -30.7)])
FAR = True


def high(p):
    """The roof: one plane that rises to the corner by the northern pool."""
    d = np.asarray(p) - BASE[PEAK]; return 21.5 - .115 * (d @ np.array([.94, -.34])) - .3 * abs(d @ np.array([.34, .94]))


def skin(B, a, b, c, d, glass, seed):
    """A leaning wall in level stripes: every second one is polished, so that it takes another colour from the sky."""
    a, b, c, d = (np.asarray(v, float) for v in (a, b, c, d)); r = np.random.default_rng(seed); n = {0: 40, 1: 40, 2: 14, 3: 5}.get(B.detail, 1); long = np.hypot(*(b - a)[:2]); m = max(1, int(long / (3.1 if B.detail < 2 else 12)))
    cut = np.concatenate([[0], np.sort(r.uniform(0, 1, n - 1)) * .25 + np.arange(1, n) / n * .75, [1]]) if n > 1 else np.array([0, 1])
    for i in range(n):
        lo = [a + (d - a) * cut[i], b + (c - b) * cut[i]]; hi = [a + (d - a) * cut[i + 1], b + (c - b) * cut[i + 1]]; k = i % 2 if n > 5 else 0
        for j in range(m):
            f, g = j / m, (j + 1) / m; q = [lo[0] + (lo[1] - lo[0]) * f, lo[0] + (lo[1] - lo[0]) * g, hi[0] + (hi[1] - hi[0]) * g, hi[0] + (hi[1] - hi[0]) * f]
            if glass:
                B.quad(*q, 'glass', np.clip(np.asarray(GLASS) * r.uniform(.75, 1.15), 0, 1), [(0, 0), (.03, 0), (.03, .03), (0, .03)])
            else:
                B.quad(*q, 'gold' if k else 'seam', np.asarray(STEEL if k else MATTE) * r.uniform(.94, 1.05), [(f * long, cut[i]), (g * long, cut[i]), (g * long, cut[i + 1]), (f * long, cut[i + 1])], .7 if k else .5)
    if glass and B.detail < 3:      # the net of bars behind the glass leans both ways
        N = np.cross(b - a, d - a); N /= np.linalg.norm(N); at = lambda u, v: a + (b - a) * u + (d + (c - d) * u - a - (b - a) * u) * v + N * .05; w = max(2, int(long / 3.4))
        for i in range(-3, w + 3):
            for s in (-1, 1):
                p, q = np.array([i / w, 0.]), np.array([(i + s * 2.4) / w, 1.]); t = [0, 1]
                for e in (0, 1):
                    if q[0] != p[0]:
                        x = (e - p[0]) / (q[0] - p[0]); t = [max(t[0], x), t[1]] if (q[0] > p[0]) == (e == 0) else [t[0], min(t[1], x)]
                if t[1] - t[0] > .03:
                    B.beam(at(*(p + (q - p) * t[0])), at(*(p + (q - p) * t[1])), .12, .16, 'paint', srgb('#d5d9da'), up=N)
        for v in np.linspace(0, 1, 8):
            B.beam(at(0, v), at(1, v), .07, .1, 'paint', srgb('#d5d9da'), up=N)


def build(B):
    k = len(BASE); c = BASE.mean(0); top = []
    for i, p in enumerate(BASE):      # the walls lean outwards, most at the peak
        o = (p - c) / np.linalg.norm(p - c); out = {PEAK: 4.2, 4: 1.2, 6: 1.5, 0: .4}.get(i, -.6); top.append((*(p + o * out), high(p)))
    for i in range(k):
        j = (i + 1) % k; skin(B, (*BASE[i], 0), (*BASE[j], 0), top[j], top[i], i in (5, 6), i)
        B.beam((*BASE[i], 0), top[i], .3, .3, 'paint', STEEL)
        B.beam(np.array(top[i]) + (0, 0, .12), np.array(top[j]) + (0, 0, .12), .5, .5, 'paint', STEEL)
    m = np.array([*c, high(c)]); r = {0: 14, 1: 14, 2: 6}.get(B.detail, 1)
    for i in range(k):      # the roof: sheets in bands
        a, b = np.array(top[i]), np.array(top[(i + 1) % k])
        for s in range(r):
            f, g = s / r, (s + 1) / r; B.quad(a + (m - a) * f, b + (m - b) * f, b + (m - b) * g, a + (m - a) * g, 'seam', np.asarray(MATTE) * (1.12 if s % 2 else 1.), gloss=.5)
    f = Frame((44, -16.4, high((44, -16.4)) - .6), (.62, .78, 0), (-.78, .62, 0)); B.slab(f, [(-7, -2.6), (7, -3.4), (7, 3.4), (-7, 2.6)], 0, 1.8, 'paint', STEEL); B.face(f, [(-6.4, -2.), (6.4, -2.8), (6.4, 2.8), (-6.4, 2.)], (), 1.84, 'glass', GLASS)
    if B.fine(.3):      # two forks of steel from the front of the old tower stand in the glass hall
        for x, y in ((14.2, -3.), (19.6, -4.8)):
            rust = srgb('#6b5848'); B.box(Frame((x, y, 0), (.9, -.43, 0), (0, 0, 1)), -.5, .5, 0, 8.6, -.4, .4, 'iron', rust, True)
            for s in (-1, 0, 1):
                B.beam((x, y, 8.4), (x + s * 1.35, y - s * .65, 11.4), .4, .4, 'iron', rust); B.beam((x + s * 1.35, y - s * .65, 11.3), (x + s * 1.35, y - s * .65, 15.6), .4, .4, 'iron', rust)
    a, b = (np.array((*BASE[i], 0)) for i in (6, 0)); f, l = wall(BASE[6], BASE[0])      # the doors
    B.box(f, -l / 2 + 1, l / 2 - 1, 0, 3.1, 0, .5, 'paint', srgb('#30363a'));
    if B.fine(.3):
        n = 5; w = (l - 2.4) / n
        for i in range(n):
            B.box(f, -l / 2 + 1.25 + i * w, -l / 2 + 1.1 + (i + 1) * w, .05, 2.8, .5, .53, 'glass', PANE)
    for v in VENTS:      # slabs of louvres under roofs of steel bars
        v = np.array(v, float); area = np.sum(v[:, 0] * np.roll(v[:, 1], -1) - np.roll(v[:, 0], -1) * v[:, 1]); v = v if area > 0 else v[::-1]; q = [tuple(p) for p in v]; B.prism(q, 0, 7.4, 'paint', srgb('#6d7274')); B.prism(grow(q, .35), 7.4, 7.9, 'paint', STEEL)
        if B.fine(.3):
            for a, b in zip(q, q[1:] + q[:1]):
                f, l = wall(a, b)
                for y in np.arange(.7, 7.3, .42):
                    B.quad(f(-l / 2, y, .02), f(l / 2, y, .02), f(l / 2, y + .26, .22), f(-l / 2, y + .26, .22), 'paint', srgb('#a4a9ab'))
            f, l = wall(q[0], q[1]); g, w = wall(q[1], q[2])
            for t in np.arange(.02, .99, .9 / w):
                a, b = np.array(q[1]) + (np.array(q[2]) - q[1]) * t, np.array(q[0]) + (np.array(q[3]) - q[0]) * t; B.beam((*a, 8.0), (*b, 8.0), .1, .22, 'paint', srgb('#a4a9ab'))
