"""Hangar No. 1 at Lakehurst, 1921, where the airships of the Navy and the Zeppelins stood.

y runs along the hangar, zero is its middle. Measured: the plan with its ten pairs of towers is of the map (Overture, 244.8 m by 106.9 m); the full length with the doors
293 m, height 68 m, clear opening 262 by 172 feet, door leaves 136 by 177 feet and 76 feet deep at the foot (J. Shock, American Airship Bases, by nlhs.com; National
Register form, three rows of windows on each side and one along the ridge). The section between those numbers is drawn by eye, and so are windows, girts and stains.
"""
import math

import numpy as np

from kit import Frame, rect, srgb, wall
from facade import many

L, OUT, IN, END = 122.4, 53.45, 48.8, 24.2
SIDE = [(IN, 0.), (IN, 9.6), (44.9, 13.6), (42.6, 51.5), (37.6, 57.6), (20., 63.4), (4.2, 65.2)]
TOWER = [(OUT, 0.), (OUT, 9.), (44.4, 47.)]
AT = [-L + 1.8] + [-L + 27.06 * k + .65 for k in range(1, 9)] + [L - 1.8]
CLAD, ROOF, STEEL, DOOR, RUST, WHITE, STONE = (srgb(h) for h in ('#a3a69f', '#7f868a', '#5f6462', '#9a9d97', '#6f4a35', '#c9c9c1', '#8f8b82'))
PATCH = [np.array(srgb(h)) for h in ('#a5a8a1', '#9d9f98', '#a8a79d', '#8f9590')]


def sheets(B, f, x0, x1, y0, y1, color, seed, w=5.4, h=3.05, stuff='seam', cut=None, spread=.05):
    """Corrugated sheets, each with its own age; lower rows are stained by what runs down. cut(x, y): how wide the wall is, to trim a gable."""
    if B.detail >= 3:
        w, h = max(w, (x1 - x0) / 3), max(h, (y1 - y0) / 2)
    n, m = max(1, round((x1 - x0) / w)), max(1, round((y1 - y0) / h)); r = np.random.default_rng(seed); X, Y = np.meshgrid(np.linspace(x0, x1, n + 1), np.linspace(y0, y1, m + 1)); w, h = (x1 - x0) / n, (y1 - y0) / m
    x, y = X[:-1, :-1].ravel(), Y[:-1, :-1].ravel(); base = np.array(color)[None] * np.exp(r.normal(0, spread, len(x)))[:, None]; old = r.random(len(x)) < .10; base[old] = base[old] * .55 + np.array(PATCH)[r.integers(0, 4, int(old.sum()))] * .45; bad = r.random(len(x)) < .03; base[bad] = base[bad] * .6 + np.array(RUST) * .4
    many(B, f, x, y, w, h, 0, stuff, np.clip(base, 0, 1), False)
    if B.fine(.05):          # laps: every row hangs over the one below
        for j in range(1, m):
            B.box(f, x0, x1, y0 + j * h - .05, y0 + j * h, 0, .025, stuff, np.asarray(color) * .93)


def band(B, f, x0, x1, y, h, seed, pane=1.05, bars=True):
    """A band of works windows: small panes in steel."""
    if B.detail >= 3:
        many(B, f, [x0], [y], [x1 - x0], [h], .06, 'glass', np.array(srgb('#56605f'))); return
    n = max(1, round((x1 - x0) / pane)); w = (x1 - x0) / n; m = max(1, round(h / 1.1)); X, Y = np.meshgrid(x0 + np.arange(n) * w, y + np.arange(m) * h / m); X, Y = X.ravel(), Y.ravel()
    B.sides(f, rect(x1 - x0, h, (x0 + x1) / 2, y), .02, .14, 'paint', STEEL); many(B, f, X, Y, w, h / m, .05, 'glass', np.exp(np.random.default_rng(seed).normal(0, .13, len(X)))[:, None] * np.array(srgb('#5a6764')))
    if B.fine(.1) and bars:
        many(B, f, x0 + np.arange(n + 1) * w - .03, y, .06, h, .12, 'paint', STEEL); many(B, f, x0, y + np.arange(m + 1) * h / m - .03, x1 - x0, .06, .125, 'paint', STEEL)
        B.box(f, x0 - .15, x1 + .15, y - .14, y, 0, .24, 'concrete', STONE)


def door(B, f, x, w=1.1, h=2.2, color=srgb('#5b6a66')):
    B.box(f, x - w / 2 - .12, x + w / 2 + .12, 0, h + .12, 0, .10, 'paint', STEEL); B.box(f, x - w / 2, x + w / 2, 0, h, .1, .14, 'paint', color)
    if B.fine(.05):
        B.box(f, x + w / 2 - .18, x + w / 2 - .1, 1., 1.12, .14, .24, 'iron', WHITE)


def flank(B, s):
    """One long side: s = 1 the side of +x."""
    pitch = lambda a, b: math.hypot(b[0] - a[0], b[1] - a[1])
    def plane(a, b):           # the strip between two corners of the section, x along the hangar as seen from outside
        x = np.array([0, s, 0.]); up = np.array([s * (b[0] - a[0]), 0, b[1] - a[1]]); up /= np.linalg.norm(up); return Frame((s * a[0], 0, a[1]), x, up), pitch(a, b)
    roof = [(4.2, 65.2), (4.2, 67.2), (0., 68.)]
    for i, (a, b) in enumerate(zip(SIDE, SIDE[1:])):
        f, h = plane(a, b); top = i in (1, 3, 4, 5)
        sheets(B, f, -L, L, 0, h, ROOF if top else CLAD, 10 * i + (3 if s > 0 else 0), stuff='seam')
    for i, (a, b) in enumerate(zip(roof, roof[1:])):
        f, h = plane(a, b); sheets(B, f, -L, L, 0, h, ROOF, 90 + i + (3 if s > 0 else 0))
    low, _ = plane(SIDE[0], SIDE[1]); tall, _ = plane(SIDE[2], SIDE[3]); lid, _ = plane(*roof[:2])
    for k in range(9):
        a, b = (AT[k] + 3.4 + .4, AT[k + 1] - 3.4 - .4); a, b = sorted((s * a, s * b)); mid = (a + b) / 2
        for y, h in ((1.3, 2.2), (5.6, 2.2)):
            band(B, low, a + 1, b - 1, y, h, 100 * k + int(y))
        for y in (7.5, 22.5):
            band(B, tall, a + 2.2, b - 2.2, y, 3.3, 100 * k + int(y) + 7)
        band(B, lid, a - 2, b + 2, .45, 1.1, 100 * k + 99, 1.4)
        if B.fine(.4) and k % 2 == 0:
            door(B, low, mid + 6, 1.8, 2.4)
        if B.fine(.12):          # a rain pipe by each tower, a gutter along the shed
            B.tube([(s * (IN + .14), a + .35, .2), (s * (IN + .14), a + .35, 9.5)] if s > 0 else [(s * (IN + .14), -(a + .35), .2), (s * (IN + .14), -(a + .35), 9.5)], .09, B.round(8, 4), 'iron', STEEL)
    if B.fine(.2):
        B.box(low, -L, L, 9.4, 9.62, 0, .3, 'iron', STEEL)
    for k, y in enumerate(AT):       # the steel towers under the arches, in their own coats
        w = 1.8 if k in (0, 9) else 3.1; c = [(s * p, z) for p, z in TOWER]
        for (a, b), j in zip(zip(TOWER, TOWER[1:]), range(2)):
            f, h = plane(a, b); sheets(B, f.move(s * y), -w, w, 0, h, CLAD, 300 + 20 * k + j + (7 if s > 0 else 0), 3.1)
        poly = [(IN - 5.5, 0), (OUT, 0), (OUT, 9.), (44.4, 47.), (IN - 5.5, 47.)]
        for e in (-1, 1):
            f = Frame((0, y + e * w, 0), (-e, 0, 0), (0, 0, 1)); B.face(f, [(-e * s * p, z) for p, z in (poly if -e * s > 0 else poly[::-1])], (), 0, 'seam', np.asarray(CLAD) * .94)
        if B.fine(.3):
            q = Frame((s * OUT, y, 0), (0, s, 0), (0, 0, 1)); B.box(q, -w - .15, w + .15, 0, .8, 0, .25, 'concrete', STONE)
        del c


def gable(B, e):
    """The wall round the door opening at one end."""
    f = Frame((0, e * L, 0), (-e, 0, 0), (0, 0, 1)); half = SIDE + [(4.2, 67.2), (0, 68.)]; o = [(x, z) for x, z in half] + [(-x, z) for x, z in half[-2::-1]]
    hole = rect(80., 53.2); B.face(f, [(-40., 0.), (-IN, 0.)][::-1] + [(-40., 53.2), (40., 53.2), (40., 0.)] + o, (), 0, 'seam', CLAD)
    if B.detail < 3:
        for i, z in enumerate((55.2, 58.4)):
            band(B, f, -24 + 5 * i, 24 - 5 * i, z, 1.7, 700 + i)
        B.box(f, -42., 42., 53.2, 54.1, 0, .9, 'iron', STEEL)
    if B.fine(.1):
        for x in np.arange(-36, 36.1, 6):
            B.box(f, x - .09, x + .09, 54.1, 57.4 if abs(x) > 33 else 58., 0, .2, 'iron', STEEL)
    # Behind the leaves it is dark.
    B.face(f.move(z=-1.5), hole, (), 0, 'paint', srgb('#101213')); return f


def leaf(B, e, k, slid=0.):
    """One leaf of a door, a wedge that stands by its own weight on two pairs of rails. k = 1: the right one from outside."""
    W, H, D, T = 41.45, 53.95, 23.2, 6.4; g = Frame((0, e * (L + .9), 0), (-e, 0, 0), (0, 0, 1)); x0, x1 = sorted((k * .06, k * (W + .06))); x0 += k * slid; x1 += k * slid; low = 1.35
    lean = math.atan2(D - T, H); face = g.move(0, 0, D).lean(lean); h = H / math.cos(lean); cut = low / math.cos(lean); seed = 900 + 10 * e + k
    sheets(B, face, x0, x1, cut, h, DOOR, seed, 4.6, 3.); back = Frame(g(0, 0, 0), -g.x, g.y); sheets(B, back, -x1, -x0, low, H, DOOR, seed + 4, 9, 6)
    B.quad(g(x0, H, T), g(x1, H, T), g(x1, H, 0), g(x0, H, 0), 'seam', ROOF); B.quad(g(x0, low, 0), g(x1, low, 0), g(x1, low, D - (D - T) * low / H), g(x0, low, D - (D - T) * low / H), 'iron', STEEL)
    for s, x in ((1, x1), (-1, x0)):          # the cheeks
        q = Frame(g(x, 0, 0), g.z * -s, g.y); p = [(0, low), (-s * D * 1. + s * (D - T) * low / H, low), (-s * T, H), (0, H)]; p = p if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1])) > 0 else p[::-1]; B.face(q, p, (), 0, 'seam', np.asarray(DOOR) * .96)
        if B.fine(.1):
            for z in np.arange(6, H - 1, 6.):
                far = D - (D - T) * z / H; a, b = sorted((-s * far, 0)); B.box(q, a, b, z - .09, z + .09, 0, .12, 'iron', DOOR)
    mid = (x0 + x1) / 2
    if B.detail < 3:
        for y in (12.5, 27.5, 42.5):
            for j in range(4):
                c = x0 + W * (j + .5) / 4; band(B, face, c - 3.1, c + 3.1, y, 3.3, seed * 3 + j + int(y))
        for j in range(5):          # upright ribs over the framing
            c = x0 + W * j / 4; B.box(face, max(c - .16, x0), min(c + .16, x1), cut, h, 0, .22, 'iron', DOOR)
        for y in np.arange(6, h - 1, 6.):
            B.box(face, x0, x1, y - .08, y + .08, 0, .14, 'iron', DOOR) if B.fine(.1) else None
    foot = g.move(0, 0, D - (D - T) * low / H); B.box(foot, x0, x1, low - .1, low + .5, -.3, .25, 'iron', STEEL)
    if B.fine(.5):
        door(B, face.move(0, cut, .02), mid + k * 9); B.box(foot, mid + k * 9 - 1.1, mid + k * 9 + 1.1, low - .02, low + .06, .2, 1.3, 'iron', STEEL)
        for j in range(5):
            B.box(foot, mid + k * 9 - .6, mid + k * 9 + .6, .23 * (j + 1) - .05, .23 * (j + 1), 1.3 - .0 + .28 * (4 - j), 1.3 + .28 * (5 - j), 'iron', STEEL)
        # Bogies: two wheels each, on both tracks.
        for z in (1.6, D - 2.2):
            for x in np.arange(x0 + 2.4, x1 - 1, 4.55):
                B.box(g, x - 1.25, x + 1.25, .55, low, z - .32, z + .32, 'iron', STEEL)
                for d in (-.75, .75):
                    c = g(x + d, .47, z); B.tube([c - g.z * .07, c + g.z * .07], .4, B.round(18, 7), 'iron', RUST); B.tube([c - g.z * .36, c + g.z * .36], .09, B.round(8, 4), 'iron', STEEL)


def yard(B, e):
    """The strips the doors roll on, their rails, and the paved floor going out."""
    g = Frame((0, e * (L + .9), 0), (-e, 0, 0), (0, 0, 1)); up = Frame((0, 0, .03), (1, 0, 0), (0, 1, 0))
    for z in (1.6, 21.):
        a, b = sorted((e * (L + .9 + z - 1.5), e * (L + .9 + z + 1.5))); r = np.random.default_rng(int(z)); n = 1 if B.detail > 2 else 32; x = np.linspace(-88, 88, n + 1); many(B, up, x[:-1], a, 176 / n, b - a, 0, 'concrete', np.array(STONE)[None] * np.exp(r.normal(0, .05, n))[:, None], False)
        if B.fine(.12):
            for d in (-.72, .72):
                B.box(g, -87, 87, .03, .1, z + d - .07, z + d + .07, 'iron', RUST); B.box(g, -87, 87, .1, .16, z + d - .035, z + d + .035, 'iron', srgb('#8a8580'))
    a, b = sorted((e * (L + 25.), e * (L + 75.))); n = 1 if B.detail > 2 else 12; m = 1 if B.detail > 2 else 8; X, Y = np.meshgrid(np.linspace(-36, 36, n + 1)[:-1], np.linspace(a, b, m + 1)[:-1]); r = np.random.default_rng(5 + e); many(B, up, X.ravel(), Y.ravel(), 72 / n - (.02 if B.fine(.02) else 0), (b - a) / m - (.02 if B.fine(.02) else 0), 0, 'concrete', np.array(STONE)[None] * np.exp(r.normal(0, .06, X.size))[:, None], False)


def build(B):
    for s in (1, -1):
        flank(B, s)
    for e in (1, -1):
        gable(B, e); yard(B, e)
        for k in (1, -1):
            leaf(B, e, k)
    if B.fine(.5):             # ventilators along the ridge, lamps for the flyers
        for y in np.arange(-L + 13.5, L - 5, 13.6):
            B.lathe((0, y), [(.8, 67.8), (.8, 68.7), (1.25, 68.8), (1.2, 69.2), (0, 69.6)], B.round(16, 6), 'iron', ROOF)
        for y in (-L + 1, 0, L - 1):
            B.tube([(0, y, 68), (0, y, 70.4)], .05, 5, 'iron', STEEL); B.globe((0, y, 70.5), .17, 10, 'glass', srgb('#c0281c'))
