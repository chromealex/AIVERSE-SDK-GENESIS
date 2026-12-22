"""GUM, the Upper Trading Rows on Red Square, 1893, by Pomerantsev, with Shukhov's glass vaults. Outline, towers and lines of the vaults from the map, the front after photographs.
x away from Red Square, y to the north-west."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

STONE, PALE, ROOF, IRON, GLASS, GOLD = srgb('#b3a48b'), srgb('#c2b59f'), srgb('#7b827f'), srgb('#8d959a'), srgb('#9fb2ba'), srgb('#d9a942')
OUT = [(-49.3, -116.6), (42.6, -133.1), (48.5, -133.2), (49.2, -125.7), (49.2, 127.9), (-36.2, 133.6), (-42.1, 129.2), (-41.6, 123.1), (-48.4, 123.1), (-48.4, 105.5), (-47., 105.5), (-47., 78.4), (-48.6, 78.4), (-48.6, 60.6),
       (-42.6, 60.6), (-42.6, 21.4), (-44.6, 21.4), (-44.6, -15.8), (-42.6, -15.8), (-42.6, -54.2), (-49.3, -54.2), (-49.3, -72.6), (-47.7, -72.6), (-47.7, -99.4), (-49.3, -99.4)]
H = 19.


def front(B, f, l, high=H):
    n = max(1, int(round(l / 5.3))); s = l / n; holes = []
    for k in range(n):
        x = -l / 2 + (k + .5) * s
        if s < 2.4:
            continue
        w = min(3.3, s * .64); holes.append(opening(B, f, x, .7, w, 4.9, PALE, True, .6, .24, (3, 2), 'ashlar', bars=srgb('#5b4a38'))); holes.append(opening(B, f, x, 7.6, w * .92, 4.3, PALE, True, .5, .2, (3, 3), 'ashlar', bars=srgb('#6a5a48')))
        for d in (-1, 0, 1):      # three small arches on the upper floor
            holes.append(opening(B, f, x + d * s * .24, 13.6, s * .17, 2.7, PALE, True, .4, .1, (1, 3), 'ashlar', bars=srgb('#6a5a48')))
            if B.fine(.25) and d < 1:
                g = f(x + (d + .5) * s * .24, 0, .16); B.lathe(g[:2], [(.16, 13.5), (.1, 13.8), (.1, 15.7), (.2, 16.2)], 8, 'plaster', PALE)
    B.face(f, rect(l, high), holes, 0, 'ashlar', STONE)
    for y, h, d in ((0, .6, .3), (6.4, .5, .4), (12.3, .45, .36), (17.7, .4, .4), (high - .5, .5, .8)):
        B.box(f, -l / 2 - .1, l / 2 + .1, y, y + h, 0, d, 'plaster', PALE)
    for k in range(n + 1):      # pilasters, faceted stones on them
        x = min(max(-l / 2 + k * s, -l / 2 + .4), l / 2 - .4)
        if B.fine(.45):
            B.box(f, x - .38, x + .38, .6, 17.7, 0, .24, 'ashlar', PALE)
        if B.fine(.2):
            for y in (2., 4.4, 8.6, 10.8, 14.2, 16.2):
                q = [f(x - .3, y - .4, .24), f(x + .3, y - .4, .24), f(x + .3, y + .4, .24), f(x - .3, y + .4, .24)]; t = f(x, y, .42); [B.quad(q[i], q[(i + 1) % 4], t, t, 'ashlar', PALE) for i in range(4)]
        if B.fine(.35):      # vases on the parapet
            g = f(x, 0, -.2); B.lathe(g[:2], [(.3, high), (.3, high + 1.2), (.14, high + 1.4), (.32, high + 1.9), (.1, high + 2.4), (0, high + 2.8)], B.round(10, 5), 'plaster', PALE)
    if B.fine(.3):      # brackets
        for x in np.arange(-l / 2 + .4, l / 2, .75):
            B.box(f, x - .13, x + .13, high - 1., high - .5, 0, .6, 'plaster', PALE)
    B.box(f, -l / 2, l / 2, 17.2, high + .9, -.5, -.01, 'plaster', PALE, True)


def steep(B, a, b, z0, z1, inset, crest=True):
    """A roof of the Russian kind: steep sides, a flat top with iron lace."""
    p = [(a[0], a[1]), (b[0], a[1]), (b[0], b[1]), (a[0], b[1])]; B.moulding(p, [(.4, z0), (0, z0 + .5), (-inset, z1), (-inset + .15, z1 + .1), (-inset + .15, z1 + .4), (-inset - .1, z1 + .5)], 'seam', ROOF); t = [tuple(q) for q in grow(p, -inset - .1)]; B.face(Frame((0, 0, z1 + .5), (1, 0, 0), (0, 1, 0)), t, (), 0, 'seam', ROOF)
    if crest and B.fine(.3):
        for i in range(4):
            f, l = wall(t[i], t[(i + 1) % 4], z1 + .5); B.box(f, -l / 2, l / 2, .8, .87, -.04, 0, 'iron', srgb('#2f3233'), True)
            for x in np.arange(-l / 2, l / 2, .4):
                B.beam(f(x, 0), f(x, 1.15), .05, .05, 'iron', srgb('#2f3233'))


def vault(B, x, w, y0, y1, spring=17.2, rise=5.2, across=False):
    """Shukhov's roof: a barrel of small panes on arches of iron."""
    n = B.round(16, 5); m = max(1, int((y1 - y0) / (1.5 if B.fine(.2) else 8))); t = np.linspace(0, math.pi, n + 1); u, v = x + w / 2 * np.cos(t), spring + rise * np.sin(t); y = np.linspace(y0, y1, m + 1); P = np.empty((n + 1, m + 1, 3)); P[..., 0], P[..., 1], P[..., 2] = u[:, None], y[None], v[:, None]
    if across:
        P = P[..., [1, 0, 2]]; P = P[:, ::-1]
    s = np.concatenate([[0], np.cumsum(np.hypot(np.diff(u), np.diff(v)))]); r = np.random.default_rng(int(abs(x * 7 + y0))); C = np.asarray(GLASS) * np.exp(r.normal(0, .1, (n + 1, m + 1)))[..., None]; B.grid(P, np.stack(np.broadcast_arrays(y[None] * .02, s[:, None] * .02), -1), 'glass', C, False)
    if B.fine(.2):
        for j in range(m + 1):
            for i in range(n):
                B.beam(P[i, j], P[i + 1, j], .09, .14, 'paint', IRON)
        for i in range(0, n + 1):
            B.beam(P[i, 0], P[i, -1], .06, .1, 'paint', IRON)
    for j, back in ((0, False), (-1, True)):      # the ends
        q = P[:, j]; c = q.mean(0) * (1, 1, 0) + (0, 0, spring); N = (0, -1 if j == 0 else 1, 0) if not across else ((1 if j == 0 else -1), 0, 0)
        for i in range(n):
            a, b = (q[i], q[i + 1]); B.quad(c, a, b, b, 'glass', GLASS) if np.dot(np.cross(a - c, b - c), N) > 0 else B.quad(c, b, a, a, 'glass', GLASS)


def gable(B, f, w, h, deep):
    """A round gable of stone, a fan of leaves in it."""
    n = B.round(18, 6); a, b = arc(w / 2, 0, math.pi, n, 0, 0, h), arc(w * .39, 0, math.pi, n, 0, 0, h * .8); B.sides(f, a, -deep, .1, 'seam', ROOF, closed=False); B.hood(f, a, b, -.2, .1, 'plaster', PALE); B.face(f, b, (), -.2, 'ashlar', STONE)
    if B.fine(.2):
        for t in np.linspace(.25, math.pi - .25, 9):
            B.beam(f(0, .1, -.14), f(w * .35 * math.cos(t), h * .7 * math.sin(t), -.14), .12, .12, 'plaster', PALE)


def tower(B, x, y):
    p = [(x - 2.9, y - 2.9), (x + 2.9, y - 2.9), (x + 2.9, y + 2.9), (x - 2.9, y + 2.9)]; B.prism(p, 18, 24, 'ashlar', STONE)
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); o = arch(1.6, 2.3, 0, 19.8, B.round(12, 4)); B.face(f, o, (), .04, 'glass', PANE); B.hood(f, arc(1.15, 0, math.pi, B.round(12, 4), 0, 22.1), arc(.8, 0, math.pi, B.round(12, 4), 0, 22.1), 0, .2, 'plaster', PALE); [B.box(f, s * 2.4 - .35, s * 2.4 + .35, 18, 23.4, 0, .25, 'plaster', PALE) for s in (-1, 1)]; gable(B, f.move(0, 24.1, .2), 4.6, 2.5, 1.4)
    B.moulding(p, [(0, 23.3), (.5, 23.7), (.5, 24.1), (0, 24.2)], 'plaster', PALE); B.moulding(grow(p, .2), [(0, 24.2), (-1., 26.5), (-1.9, 31.4)], 'scales', ROOF)
    q = [(x - 1.1, y - 1.1), (x + 1.1, y - 1.1), (x + 1.1, y + 1.1), (x - 1.1, y + 1.1)]; B.prism(q, 31, 33.4, 'plaster', PALE); [B.face(wall(q[i], q[(i + 1) % 4])[0], arch(.9, 1., 0, 31.6, 6), (), .03, 'glass', PANE) for i in range(4)]; B.moulding(q, [(0, 33.2), (.3, 33.4), (.3, 33.6), (-.6, 35.6), (-1., 37.4)], 'scales', ROOF)
    B.lathe((x, y), [(.12, 37.2), (.08, 38.3)], 6, 'gold', GOLD); B.globe((x, y, 38.5), .25, B.round(10, 5), 'gold', GOLD); B.beam((x, y, 38.6), (x, y, 41.2), .06, .06, 'gold', GOLD)


def build(B):
    B.foot = 5.
    for a, b in zip(OUT, OUT[1:] + OUT[:1]):
        f, l = wall(a, b); front(B, f, l)
    B.face(Frame((0, 0, 17.3), (1, 0, 0), (0, 1, 0)), OUT, (), 0, 'seam', ROOF)
    for x, w, spans in ((-19.8, 14.5, ((-110.5, -4.5), (10.5, 122.))), (3.4, 13.4, ((-115.5, -5.5), (11.5, 122.))), (28., 14.5, ((-122., -4.5), (10.5, 122.)))):      # the three lines
        for y0, y1 in spans:
            vault(B, x, w, y0, y1)
    for x0, x1 in ((-33., -5.), (12., 40.)):
        vault(B, 3., 11., x0, x1, 17.6, 5., True)
    n = B.round(32, 16); at = (3.4, 3.); B.lathe(at, [(8.4, 17.3), (8.4, 20.6), (8.7, 20.8), (8.3, 21.)], n, 'plaster', PALE); t = np.linspace(0, math.pi / 2, B.round(10, 4)); B.lathe(at, [(8.3 * math.cos(a) + .02, 21 + 5.6 * math.sin(a)) for a in t], n, 'glass', GLASS)      # the dome over the fountain
    if B.fine(.2):
        for k in range(32):
            a = 2 * math.pi * k / 32; B.tube([(at[0] + 8.33 * math.cos(b) * math.cos(a), at[1] + 8.33 * math.cos(b) * math.sin(a), 21 + 5.65 * math.sin(b)) for b in np.linspace(0, 1.5, 9)], .06, 4, 'paint', IRON)
    # The middle: an attic between two towers; steep roofs over the side blocks.
    a, b = (-44.6, -5.2), (-33.2, 10.3); p = [(a[0], a[1]), (b[0], a[1]), (b[0], b[1]), (a[0], b[1])]; B.prism(p, 18, 22, 'ashlar', STONE); steep(B, a, b, 22, 27, 2.6); f, l = wall((a[0], b[1]), (a[0], a[1]))
    B.box(f, -l / 2, l / 2, 21.5, 22.1, 0, .5, 'plaster', PALE); [B.face(f, arch(1.5, 1.2, x, 19.3, B.round(10, 4)), (), .04, 'glass', PANE) for x in (-4.8, -1.6, 1.6, 4.8)]; gable(B, f.move(0, 22.1, .1), 6., 3.6, 1.6)
    if B.fine(.3):      # the door in the middle, with an icon over it
        B.hood(f, arc(2.7, 0, math.pi, 16, 0, 5.), arc(2.1, 0, math.pi, 16, 0, 5.), 0, .5, 'plaster', PALE); B.box(f, -.9, .9, 14.2, 16.8, .02, .1, 'gold', GOLD)
    tower(B, -41.4, 13.5); tower(B, -41.4, -8.1)
    for y0, y1 in ((-72.6, -54.2), (60.6, 78.4)):
        steep(B, (-49., y0), (-35.1, y1), H + .2, 28., 4.4)
    for y0, y1 in ((-116., -99.4), (105.5, 123.1)):
        steep(B, (-48.6, y0), (-36.5, y1), H + .2, 25., 3.6)
