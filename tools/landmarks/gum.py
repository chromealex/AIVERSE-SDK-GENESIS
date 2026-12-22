"""GUM, the Upper Trading Rows on Red Square, 1893, by Pomerantsev, with Shukhov's glass vaults. Outline, towers and lines of the vaults from the map, the front after photographs.
x away from Red Square, y to the north-west."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

STONE, PALE, ROOF, IRON, GLASS, GOLD = srgb('#a99d86'), srgb('#b9af9b'), srgb('#454c4b'), srgb('#8d959a'), srgb('#9fb2ba'), srgb('#d9a942')
OUT = [(-49.3, -116.6), (42.6, -133.1), (48.5, -133.2), (49.2, -125.7), (49.2, 127.9), (-36.2, 133.6), (-42.1, 129.2), (-41.6, 123.1), (-48.4, 123.1), (-48.4, 105.5), (-47., 105.5), (-47., 78.4), (-48.6, 78.4), (-48.6, 60.6),
       (-42.6, 60.6), (-42.6, 21.4), (-44.6, 21.4), (-44.6, -15.8), (-42.6, -15.8), (-42.6, -54.2), (-49.3, -54.2), (-49.3, -72.6), (-47.7, -72.6), (-47.7, -99.4), (-49.3, -99.4)]
H = 16.6      # to the top of the cornice


BULB = srgb('#ffb65c')


def garland(B, a, b, out=(0, 0, 1)):
    """The lights that draw the lines of the house at night: bulbs close by, a thin line from afar. Gloss 0 shines."""
    a, b = np.asarray(a, float), np.asarray(b, float); l = float(np.linalg.norm(b - a))
    if B.detail < 2:
        for t in (np.arange(max(1, int(l / (.84 if B.detail else .42)))) + .5) / max(1, int(l / (.84 if B.detail else .42))):
            p = a + (b - a) * t; B.beam(p - (0, 0, .045), p + (0, 0, .045), .09, .09, 'paint', BULB, gloss=0.)
    elif B.detail < 4 and l > .3:
        B.beam(a, b, .10, .10, 'paint', tuple(np.multiply(BULB, .5)), gloss=0.)


def front(B, f, l, high=H):
    n = max(1, int(round(l / 5.3))); s = l / n; holes = []; bars = srgb('#6a5a48')
    for k in range(n):
        x = -l / 2 + (k + .5) * s
        if s < 2.4:
            continue
        w = min(3.3, s * .64); holes.append(opening(B, f, x, .6, w, 4.6, PALE, True, .7, .26, (3, 2), 'ashlar', bars=srgb('#5b4a38')))
        if B.fine(.3) and abs(f.z[0]) > .9 and f.z[0] < 0:      # awnings of the shops
            q = [(x - w * .52, 3.5), (x + w * .52, 3.5)]; B.quad(f(q[0][0], 2.75, 1.15), f(q[1][0], 2.75, 1.15), f(q[1][0], 3.6, .05), f(q[0][0], 3.6, .05), 'paint', srgb('#6f2f2c'), gloss=.3); B.quad(f(q[1][0], 2.74, 1.14), f(q[0][0], 2.74, 1.14), f(q[0][0], 3.59, .04), f(q[1][0], 3.59, .04), 'paint', srgb('#5a2624'), gloss=.3); B.quad(f(q[0][0], 2.45, 1.15), f(q[1][0], 2.45, 1.15), f(q[1][0], 2.75, 1.15), f(q[0][0], 2.75, 1.15), 'paint', srgb('#6f2f2c'), gloss=.3)
        for d in (-1, 1):      # a pair of windows under one arch
            holes.append(opening(B, f, x + d * w * .27, 6.6, w * .4, 2.7, PALE, False, .5, .14, (2, 3), 'ashlar', bars=bars))
        o = arc(w * .47, 0, math.pi, B.round(14, 5), x, 9.6); holes.append(o); B.sides(f, o, -.5, 0, 'ashlar', PALE, True); B.face(f, o, (), -.5, 'glass', PANE)
        if B.fine(.2):
            B.hood(f, arc(w * .64, 0, math.pi, B.round(14, 5), x, 9.6), arc(w * .5, 0, math.pi, B.round(14, 5), x, 9.6), 0, .28, 'plaster', PALE); B.hood(f, arc(w * .66, 0, math.pi, B.round(14, 5), x, 3.6), arc(w * .54, 0, math.pi, B.round(14, 5), x, 3.6), 0, .22, 'ashlar', PALE)
        for d in (-1, 1):
            holes.append(opening(B, f, x + d * s * .17, 12.5, s * .2, 2.3, PALE, False, .4, .16, (2, 3), 'ashlar', .3, bars=bars))
    B.face(f, rect(l, high), holes, 0, 'ashlar', STONE)
    for y, h, d in ((0, .55, .3), (5.7, .5, .45), (11.6, .45, .4), (15.2, .35, .4), (high - .5, .5, .85)):
        B.box(f, -l / 2 - .1, l / 2 + .1, y, y + h, 0, d, 'plaster', PALE)
    for k in range(n + 1):      # half columns, faceted stones between them
        x = min(max(-l / 2 + k * s, -l / 2 + .4), l / 2 - .4)
        if B.fine(.45):
            B.box(f, x - .42, x + .42, .5, 15.2, 0, .2, 'ashlar', PALE)
        if B.fine(.3):
            for y0, y1 in ((.6, 5.6), (6.3, 11.5), (12.1, 15.1)):
                g = f(x, 0, .22); B.lathe(g[:2], [(.36, y0), (.36, y0 + .4), (.27, y0 + .55), (.25, y1 - .5), (.38, y1 - .15), (.4, y1)], B.round(12, 5), 'plaster', PALE)
        if B.fine(.2) and s > 3:
            for y in (7.2, 8.6, 13., 14.2):
                for d in (-.75, .75):
                    if abs(x + d) < l / 2 - .3:
                        q = [f(x + d - .24, y - .3, .02), f(x + d + .24, y - .3, .02), f(x + d + .24, y + .3, .02), f(x + d - .24, y + .3, .02)]; t = f(x + d, y, .16); [B.quad(q[i], q[(i + 1) % 4], t, t, 'ashlar', PALE) for i in range(4)]
        if B.fine(.35):
            g = f(x, 0, -.2); B.lathe(g[:2], [(.3, high), (.3, high + 1.), (.14, high + 1.2), (.3, high + 1.6), (.1, high + 2.), (0, high + 2.3)], B.round(10, 5), 'plaster', PALE)
    if B.fine(.3):      # brackets
        for x in np.arange(-l / 2 + .4, l / 2, .7):
            B.box(f, x - .13, x + .13, high - 1., high - .5, 0, .6, 'plaster', PALE)
    B.box(f, -l / 2, l / 2, high - 1.8, high + .8, -.5, -.01, 'plaster', PALE, True)
    if f.z[0] < -.9:      # to Red Square
        for y, d in ((high + .06, .8), (11.98, .46), (6.26, .5)):
            garland(B, f(-l / 2, y, d), f(l / 2, y, d))
        for k in range(n if s >= 2.4 else 0):
            x = -l / 2 + (k + .5) * s; w = min(3.3, s * .64)
            for y in (9.6, 3.6):
                q = arc(w * .67, 0, math.pi, 10 if B.detail < 2 else 5, x, y); [garland(B, f(*u, .33), f(*v, .33)) for u, v in zip(q, q[1:])]
            if B.detail < 3:
                [garland(B, f(x + e * w * .67, 7.2, .33), f(x + e * w * .67, 9.6, .33)) for e in (-1, 1)]


def loft(B, p, z0, z1):
    """The storey more of a block: a row of small arches between two belts."""
    for a, b in zip(p, p[1:] + p[:1]):
        f, l = wall(a, b); n = max(2, int(l / 1.7)); s = l / n; h = z1 - z0; holes = [opening(B, f, -l / 2 + (k + .5) * s, z0 + h * .26, s * .56, h * .46, PALE, True, .4, .1, (1, 2), 'ashlar', bars=srgb('#6a5a48')) for k in range(n)]; B.face(f, rect(l, h, 0, z0), holes, 0, 'ashlar', STONE)
        B.box(f, -l / 2 - .1, l / 2 + .1, z0, z0 + .4, 0, .35, 'plaster', PALE); B.box(f, -l / 2 - .3, l / 2 + .3, z1 - .5, z1, 0, .8, 'plaster', PALE); B.box(f, -l / 2 - .1, l / 2 + .1, z1 - .95, z1 - .75, 0, .3, 'plaster', PALE)
        if abs(f.z[0]) > .9 and f.z[0] < 0 or abs(f.z[1]) > .9:
            garland(B, f(-l / 2, z1 + .06, .7), f(l / 2, z1 + .06, .7)); garland(B, f(-l / 2, z0 + .45, .3), f(l / 2, z0 + .45, .3))
        if B.fine(.25):
            for x in np.arange(-l / 2 + .3, l / 2, .6):
                B.box(f, x - .12, x + .12, z1 - .75, z1 - .5, 0, .5, 'plaster', PALE)
    B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', ROOF)


def steep(B, a, b, z0, z1, inset, crest=True):
    """A roof of the Russian kind: steep sides, a flat top with iron lace."""
    p = [(a[0], a[1]), (b[0], a[1]), (b[0], b[1]), (a[0], b[1])]; B.moulding(p, [(.4, z0), (0, z0 + .5), (-inset, z1), (-inset + .15, z1 + .1), (-inset + .15, z1 + .4), (-inset - .1, z1 + .5)], 'seam', ROOF); t = [tuple(q) for q in grow(p, -inset - .1)]; B.face(Frame((0, 0, z1 + .5), (1, 0, 0), (0, 1, 0)), t, (), 0, 'seam', ROOF)
    q = [(*v, z1 + .55) for v in t]
    for i in range(4):
        garland(B, (*grow(p, .1)[i], z0 + .5), q[i]); garland(B, q[i], q[(i + 1) % 4])
    if crest and B.fine(.3):
        for i in range(4):
            f, l = wall(t[i], t[(i + 1) % 4], z1 + .5); B.box(f, -l / 2, l / 2, .8, .87, -.04, 0, 'iron', srgb('#2f3233'), True)
            for x in np.arange(-l / 2, l / 2, .4):
                B.beam(f(x, 0), f(x, 1.15), .05, .05, 'iron', srgb('#2f3233'))


def vault(B, x, w, y0, y1, spring=15.6, rise=5.6, across=False):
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


def tower(B, x, y):
    """A dark tent that starts on the cornice: broad foot, lantern, spire."""
    r = 3.5; p = [(x - r, y - r), (x + r, y - r), (x + r, y + r), (x - r, y + r)]; B.moulding(p, [(.5, 24.), (.1, 24.6), (-.5, 26.6), (-1.15, 29.4), (-1.55, 32.6)], 'scales', ROOF)
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); g = f.move(0, 24.6, .1); B.slab(g, arch(1.5, 1.2, 0, 0, B.round(12, 4)), -1.6, 0, 'seam', ROOF); B.face(g, arch(.95, 1., 0, .15, B.round(12, 4)), (), .03, 'glass', PANE)
        if B.fine(.2):
            a, b = np.array([*p[i], 24.6]), np.array(((x, y, 0),))[0]; d = (np.array(p[i]) - (x, y)) / r; B.tube([(*(np.array((x, y)) + d * k), z) for k, z in ((r + .1, 24.6), (r - .5, 26.6), (r - 1.15, 29.4), (r - 1.55, 32.6))], .1, 5, 'seam', ROOF); B.beam((*p[i], 24.4), (*p[i], 27.6), .16, .16, 'iron', srgb('#2f3233')); B.globe((*p[i], 27.7), .2, 8, 'iron', srgb('#2f3233'))
    o = [grow(p, k + .08) for k in (.1, -.5, -1.15, -1.55)]
    for i in range(4):
        [garland(B, (*o[j][i], z), (*o[j + 1][i], y2)) for j, (z, y2) in enumerate(((24.6, 26.6), (26.6, 29.4), (29.4, 32.6)))]
    q = grow(p, -1.5); B.moulding(q, [(0, 32.4), (.4, 32.7), (.4, 33.), (-.1, 33.1), (-.1, 34.7), (.4, 34.9), (.4, 35.2), (-.5, 36.), (-1.25, 38.6), (-1.85, 43.)], 'seam', ROOF)
    for i in range(4):
        f, l = wall(q[i], q[(i + 1) % 4]); [B.face(f, arch(.75, .75, d, 33.3, B.round(10, 4)), (), .0, 'glass', PANE) for d in (-.8, .8)]
    B.beam((x, y, 42.8), (x, y, 46.6), .09, .09, 'iron', srgb('#2f3233')); B.globe((x, y, 43.3), .24, B.round(10, 5), 'gold', GOLD); B.beam((x, y - .6, 45.2), (x, y + .6, 45.2), .06, .06, 'gold', GOLD)


def build(B):
    B.foot = 5.
    for a, b in zip(OUT, OUT[1:] + OUT[:1]):
        f, l = wall(a, b); front(B, f, l)
    B.face(Frame((0, 0, 15.6), (1, 0, 0), (0, 1, 0)), OUT, (), 0, 'seam', ROOF)
    for x, w, spans in ((-19.8, 14.5, ((-110.5, -4.5), (10.5, 122.))), (3.4, 13.4, ((-115.5, -5.5), (11.5, 122.))), (28., 14.5, ((-122., -4.5), (10.5, 122.)))):      # the three lines
        for y0, y1 in spans:
            vault(B, x, w, y0, y1)
    for x0, x1 in ((-33., -5.), (12., 40.)):
        vault(B, 3., 11., x0, x1, 16., 5.4, True)
    n = B.round(32, 16); at = (3.4, 3.); B.lathe(at, [(8.4, 17.3), (8.4, 20.6), (8.7, 20.8), (8.3, 21.)], n, 'plaster', PALE); t = np.linspace(0, math.pi / 2, B.round(10, 4)); B.lathe(at, [(8.3 * math.cos(a) + .02, 21 + 5.6 * math.sin(a)) for a in t], n, 'glass', GLASS)      # the dome over the fountain
    if B.fine(.2):
        for k in range(32):
            a = 2 * math.pi * k / 32; B.tube([(at[0] + 8.33 * math.cos(b) * math.cos(a), at[1] + 8.33 * math.cos(b) * math.sin(a), 21 + 5.65 * math.sin(b)) for b in np.linspace(0, 1.5, 9)], .06, 4, 'paint', IRON)
    # The middle: a high front with the door, between two towers.
    a, b = (-45.4, -11.8), (-33., 17.4); p = [(a[0], a[1]), (b[0], a[1]), (b[0], b[1]), (a[0], b[1])]; loft(B, p, 19.6, 24.); loft(B, p, 16.4, 19.6); steep(B, (a[0] + .6, a[1] + 1.5), (b[0], b[1] - 1.5), 24., 31.5, 4.2)
    f, l = wall((a[0], b[1]), (a[0], a[1])); g = arch(6.4, 5.4, 0, 0, B.round(24, 8)); holes = [g]
    B.sides(f, g, -.7, 0, 'ashlar', PALE, True); B.face(f, g, (), -.7, 'glass', PANE)
    for x in (-11.6, -6.9, 6.9, 11.6):
        holes.append(opening(B, f, x, .6, 2.9, 4.8, PALE, True, .7, .26, (3, 2), 'ashlar', bars=srgb('#5b4a38')))
    for x in (-11.6, -6.9, -2.3, 2.3, 6.9, 11.6):
        holes.append(opening(B, f, x, 9.6, 2.7, 4.9, PALE, True, .6, .24, (3, 4), 'ashlar', bars=srgb('#6a5a48')))
        if B.fine(.2):
            B.hood(f, arc(1.95, 0, math.pi, 14, x, 13.15), arc(1.55, 0, math.pi, 14, x, 13.15), 0, .3, 'plaster', PALE)
    B.face(f, rect(l, 16.4), holes, 0, 'ashlar', STONE); B.quad(*[(x, y, z) for x, y, z in ((a[0], a[1], 0), (a[0] + .9, a[1], 0), (a[0] + .9, a[1], 16.4), (a[0], a[1], 16.4))], 'ashlar', STONE); B.quad(*[(x, y, z) for x, y, z in ((a[0] + .9, b[1], 0), (a[0], b[1], 0), (a[0], b[1], 16.4), (a[0] + .9, b[1], 16.4))], 'ashlar', STONE)
    B.hood(f, arc(4.1, 0, math.pi, B.round(24, 8), 0, 5.4), arc(3.3, 0, math.pi, B.round(24, 8), 0, 5.4), 0, .55, 'ashlar', PALE); [B.box(f, u - .4, u + .4, 0, 5.4, 0, .5, 'ashlar', PALE) for u in (-3.7, 3.7)]
    for y, h, d in ((8.9, .5, .5), (15.6, .5, .6)):
        [B.box(f, u, v, y, y + h, 0, d, 'plaster', PALE) for u, v in (((-l / 2 - .1, l / 2 + .1),) if y > 9.6 else ((-l / 2 - .1, -4.2), (4.2, l / 2 + .1)))]
    if B.fine(.45):
        for x in (-14.1, -9.25, 9.25, 14.1, -4.6, 4.6, 0):
            for y0, y1 in ((.5, 8.9), (9.4, 15.6)):
                if y0 > 1 or abs(x) > 5:
                    v = f(x, 0, .3); B.lathe(v[:2], [(.5, y0), (.5, y0 + .5), (.36, y0 + .7), (.34, y1 - .6), (.52, y1 - .1), (.52, y1)], B.round(14, 6), 'plaster', PALE)
    if B.fine(.3):
        B.box(f, -.9, .9, 16.8, 19.2, .02, .12, 'gold', GOLD)
    tower(B, -41.8, 14.4); tower(B, -41.8, -8.8)
    for y0, y1, x0, top in ((-72.6, -54.2, -49.3, 30.4), (60.6, 78.4, -48.6, 30.4), (-116., -99.4, -49.3, 28.8), (105.5, 123.1, -48.4, 28.8)):
        p = [(x0, y0), (-35.1, y0), (-35.1, y1), (x0, y1)]; loft(B, p, H, 20.8); steep(B, (x0 + .5, y0 + .5), (-35.6, y1 - .5), 20.8, top, 4.6)
