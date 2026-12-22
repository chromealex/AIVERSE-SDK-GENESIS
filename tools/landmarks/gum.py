"""GUM, the Upper Trading Rows on Red Square, 1893, by Pomerantsev, with Shukhov's glass vaults. Outline, towers and lines of the vaults from the map, the front after photographs.
x away from Red Square, y to the north-west."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, keel, rect, ring, srgb, wall

STONE, PALE, ROOF, IRON, GLASS, GOLD = srgb('#968f7f'), srgb('#aaa394'), srgb('#454c4b'), srgb('#8d959a'), srgb('#9fb2ba'), srgb('#d9a942')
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


def lights(B, f, line, step=1, closed=False):
    """Bulbs along a line drawn on a wall: points (x, y) at a depth each, or one for all."""
    [garland(B, f(*u), f(*v)) for u, v in zip(line[::step], line[::step][1:])]


def pane(B, f, o, z, color=PANE, lit=None):
    """Plain glass: the stuff has small leaded panes, a shop has not, so the picture on it stands still. lit: the colour of a lamp behind it."""
    B.face(f, o, (), z, 'paint' if lit else 'glass', lit or color, gloss=0. if lit else 1.); u = B.uv[-1]; B.uv[-1] = (u - u.mean(0)) * .02 + .075


def curve(w, rise, y, n, x=0.):
    return [(x + w / 2 * math.cos(t), y + rise * math.sin(t)) for t in np.linspace(0, math.pi, n + 1)]


def column(B, f, x, y0, y1, r, z=0., color=PALE):
    """A half column with a ring at its waist, as on old Russian porches."""
    if not B.fine(r * 2):
        return
    h, g = y1 - y0, f(x, 0, z); p = [(r * 1.35, y0), (r * 1.35, y0 + r), (r, y0 + r * 1.5), (r * .92, y0 + h * .42), (r * 1.3, y0 + h * .46), (r * 1.3, y0 + h * .54), (r * .92, y0 + h * .58), (r * .85, y1 - r * 1.8), (r * 1.4, y1 - r * .8), (r * 1.4, y1)]
    B.lathe(g[:2], p if B.fine(.25) else [p[0], p[-1]], B.round(9, 4), 'plaster', color, z=f.at[2])


def dentils(B, f, x0, x1, y, h=.28, w=.16, step=.34, d=.2):
    if B.fine(.15):
        n = max(1, int((x1 - x0) / step)); s = (x1 - x0) / n
        for k in range(n):
            x = x0 + (k + .5) * s; B.box(f, x - w / 2, x + w / 2, y, y + h, 0, d, 'plaster', PALE)


def studs(B, f, x, y, s=.62, z=0.):
    """A sunk square with a faceted stone in it."""
    if B.fine(.15):
        B.slab(f, rect(s, s, x, y - s / 2), z, z + .07, 'ashlar', PALE, [rect(s * .74, s * .74, x, y - s * .37)]); k = s * .28; q = [f(x - k, y - k, z + .01), f(x + k, y - k, z + .01), f(x + k, y + k, z + .01), f(x - k, y + k, z + .01)]; t = f(x, y, z + .13); [B.quad(q[i], q[(i + 1) % 4], t, t, 'ashlar', PALE) for i in range(4)]


def belt(B, f, x0, x1, y, h=.4, d=.3):
    B.box(f, x0, x1, y + h * .55, y + h, 0, d, 'plaster', PALE); B.box(f, x0, x1, y, y + h * .55, 0, d * .55, 'plaster', PALE)


def rustic(B, f, x0, x1, y0, y1, course=.46):
    """Rounded courses of the lowest storey."""
    if x1 - x0 < .05:
        return
    if not B.fine(.2):
        B.face(f, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)], (), .1, 'ashlar', STONE); return
    n = max(1, int(round((y1 - y0) / course))); h = (y1 - y0) / n; r = [(0, .0), (.09, .13), (.12, .3), (.12, .7), (.09, .87), (0, 1.)]
    for k in range(n):
        q = [(z, y0 + (k + t) * h) for z, t in r]
        for (z0, a), (z1, b) in zip(q, q[1:]):
            B.quad(f(x0, a, z0), f(x1, a, z0), f(x1, b, z1), f(x0, b, z1), 'plaster', STONE, [(x0, a), (x1, a), (x1, b), (x0, b)])
        for x, e in ((x0, -1), (x1, 1)):
            B.face(Frame(f(x, 0, 0), f.z * -e, f.y), [(-e * z, y) for z, y in q][::e], (), 0, 'plaster', STONE)


WOOD, SHOP, ROOM = srgb('#4a3526'), tuple(np.multiply(srgb('#ffc37a'), .05)), tuple(np.multiply(srgb('#ffd08a'), .035))


def shop(B, f, x, w, awning=True, high=3.05, rise=.85, seed=0):
    """A shop window under a flat arch; returns its hole."""
    n = B.round(16, 5); o = [(x - w / 2, .55), (x + w / 2, .55)] + curve(w, rise, high, n, x); B.sides(f, o, -.75, 0, 'ashlar', PALE, True); pane(B, f, o, -.75, lit=SHOP if seed % 5 else None)
    if B.fine(.12):
        for u in (-w / 2 + .05, -w / 6, w / 6, w / 2 - .05) if w > 2.6 else (-w / 2 + .05, w / 2 - .05):
            B.box(f, x + u - .05, x + u + .05, .55, high + rise * math.sqrt(max(0, 1 - (2 * u / w) ** 2)), -.75, -.62, 'wood', WOOD)
        B.box(f, x - w / 2, x + w / 2, 2.72, 2.84, -.75, -.6, 'wood', WOOD); B.box(f, x - w / 2, x + w / 2, .55, .95, -.75, -.6, 'wood', WOOD)
    if B.fine(.3):      # the ring of wedge stones
        B.hood(f, curve(w + .9, rise + .45, high, n, x), curve(w, rise, high, n, x), 0, .2, 'ashlar', PALE)
    if awning and B.fine(.4):
        c = srgb('#6d2529'), srgb('#7d2f31'); t = np.linspace(0, math.pi / 2, 5 if B.detail < 2 else 3); q = [(high + rise * .92 - 1.12 * (1 - math.cos(a)), .12 + 1.05 * math.sin(a)) for a in t]; m = 7 if B.detail < 1 else 1; e = w * .52
        for i in range(m):
            u, v = x - e + 2 * e * i / m, x - e + 2 * e * (i + 1) / m
            for (y0, z0), (y1, z1) in zip(q, q[1:]):
                B.quad(f(u, y1, z1), f(v, y1, z1), f(v, y0, z0), f(u, y0, z0), 'paint', c[i % 2], gloss=.2); B.quad(f(v, y1, z1 - .02), f(u, y1, z1 - .02), f(u, y0, z0 - .02), f(v, y0, z0 - .02), 'paint', c[i % 2], gloss=.2)
            y, z = q[-1]; B.face(f, [(u, y + .01), (u, y - .2), ((u + v) / 2, y - .32), (v, y - .2), (v, y + .01)], (), z, 'paint', c[i % 2], gloss=.2)
    return o


def arcade(B, f, x, w, y0, spring, n, trim=.42, seed=0, deep=.55):
    """A large round window: n lights with round heads, a carved field over them, a ring of beads. Returns the hole."""
    m = B.round(20, 6); o = arch(w, spring - y0, x, y0, m); B.sides(f, o, -deep, 0, 'ashlar', PALE, True); lit = ROOM if seed % 7 in (2, 5) else None
    if not B.fine(.2):
        pane(B, f, o, -deep); return o
    s = w / n; r = s * .43; head = spring + (0 if n > 2 else .07 * w); g = f.move(0, 0, -deep + .22); holes = [arch(2 * r, head - y0 - .02, x + (k - (n - 1) / 2) * s, y0 + .02, B.round(12, 5)) for k in range(n)]; B.face(g, o, holes, 0, 'plaster', PALE)
    for k, h in enumerate(holes):
        B.sides(g, h, -.22, 0, 'plaster', PALE, True); pane(B, g, h, -.22, np.multiply(PANE, .8 + .13 * ((seed * 3 + k * 5) % 4)), lit)
        if B.fine(.12):
            c = x + (k - (n - 1) / 2) * s; B.box(g, c - r, c + r, head - .06, head + .04, -.22, -.1, 'wood', WOOD); B.box(g, c - .035, c + .035, y0, head, -.22, -.13, 'wood', WOOD); [B.box(g, c + e * r - .06, c + e * r + .06, y0, head, -.2, .03, 'wood', WOOD) for e in (-1, 1)]
            B.hood(g, arc(r + .13, 0, math.pi, 8, c, head), arc(r + .02, 0, math.pi, 8, c, head), 0, .08, 'plaster', PALE)
    if n > 2 and B.fine(.12):
        studs(B, g, x, spring + w * .335, .42)
        for e in (-1, 1):
            studs(B, g, x + e * w * .2, spring + w * .29, .34)
    R = w / 2; B.hood(f, arc(R + trim, 0, math.pi, m, x, spring), arc(R + trim * .55, 0, math.pi, m, x, spring), 0, .26, 'plaster', PALE); B.hood(f, arc(R + trim * .55, 0, math.pi, m, x, spring), arc(R, 0, math.pi, m, x, spring), 0, .12, 'plaster', STONE)
    if B.fine(.12):
        k = int(math.pi * (R + trim * .3) / .3)
        for i in range(k):
            a = math.pi * (i + .5) / k; u = f.x * math.cos(a) + f.y * math.sin(a); v = f.y * math.cos(a) - f.x * math.sin(a); q = Frame(f(x + (R + trim * .28) * math.cos(a), spring + (R + trim * .28) * math.sin(a), .12), v * -1, u); q = Frame(q.at, q.x, q.y, f.z) if np.dot(np.cross(q.x, q.y), f.z) > 0 else Frame(q.at, -q.x, q.y, f.z); B.box(q, -.08, .08, -trim * .2, trim * .2, 0, .09, 'plaster', PALE)
    for e in (-1, 1):
        column(B, f, x + e * (R + trim * .5), y0, spring, trim * .36, .06); B.box(f, x + e * (R + trim * .5) - trim * .55, x + e * (R + trim * .5) + trim * .55, spring - .1, spring + .06, 0, .3, 'plaster', PALE)
    line = [(*q, .3) for q in arc(R + trim * .78, 0, math.pi, m if B.detail < 2 else 6, x, spring)]
    if NIGHT(f):
        lights(B, f, line); [lights(B, f, [(x + e * (R + trim * .78), y0, .3), (x + e * (R + trim * .78), spring, .3)]) for e in (-1, 1)]
    return o


NIGHT = lambda f: f.z[0] < -.9 and abs(f.z[2]) < .1      # the lights hang on the side of Red Square


def wave(B, f, x0, n, s, spring, rise, d=.34):
    """Flat arches that run from pier to pier over a row of windows."""
    m = B.round(14, 5)
    for k in range(n):
        x = x0 + (k + .5) * s; B.hood(f, curve(s, rise, spring, m, x), curve(s - .44, rise - .24, spring, m, x), 0, d, 'plaster', PALE)
        if B.fine(.3):
            B.hood(f, curve(s - .44, rise - .24, spring, m, x), curve(s - .74, rise - .42, spring, m, x), 0, d * .5, 'plaster', STONE)
        if NIGHT(f):
            lights(B, f, [(*q, d + .04) for q in curve(s - .16, rise - .08, spring, 8 if B.detail < 2 else 4, x)])
    if B.fine(.3):
        for k in range(n + 1):
            x = x0 + k * s; B.slab(f, [(x - .12, spring - .75), (x + .12, spring - .75), (x + .34, spring), (x - .34, spring)], 0, d * .9, 'plaster', PALE)


def gabled(B, f, x, y0, h, w, top, tail=.35, seed=0, tip=.34):
    """A narrow window between two colonnettes under a pointed kokoshnik. Returns its hole."""
    o = rect(w, h, x, y0); B.sides(f, o, -.4, 0, 'plaster', PALE, True); pane(B, f, o, -.4, np.multiply(PANE, .75 + .15 * (seed % 4)), ROOM if seed % 9 == 4 else None)
    if B.fine(.12):
        for e in (-1, 1):
            B.box(f, x + e * (w / 2 - .04) - .04, x + e * (w / 2 - .04) + .04, y0, y0 + h, -.4, -.3, 'wood', WOOD)
        B.box(f, x - .035, x + .035, y0, y0 + h, -.4, -.3, 'wood', WOOD); B.box(f, x - w / 2, x + w / 2, y0 + h * .68, y0 + h * .68 + .07, -.4, -.3, 'wood', WOOD)
    if not B.fine(.3):
        return o
    c = w / 2 + .17; [column(B, f, x + e * c, y0 - .05, y0 + h + .1, .12, .06) for e in (-1, 1)]; B.box(f, x - c - .2, x + c + .2, y0 - .3, y0 - .05, 0, .3, 'plaster', PALE); y = y0 + h + .1; B.box(f, x - c - .2, x + c + .2, y, y + .22, 0, .3, 'plaster', PALE); n = B.round(16, 8); W, T = 2 * c + .3, top - y - .22; a, b = keel(W, T, n, x, y + .22, tip), keel(W * .72, T * .72, n, x, y + .22, tip); B.hood(f, a, b, 0, .26, 'plaster', PALE); B.face(f, b, (), .06, 'plaster', STONE)
    if B.fine(.12):
        k = 5; [B.globe(f(x + W * .27 * math.cos(math.pi * i / (k - 1)), y + .24 + T * .42 * math.sin(math.pi * i / (k - 1)), .07), W * .055, 6, 'plaster', PALE) for i in range(k)]
    if NIGHT(f):
        lights(B, f, [(*q, .3) for q in keel(W, T, 8 if B.detail < 2 else 4, x, y + .22, tip)]); [lights(B, f, [(x + e * c, y0 - .1, .26), (x + e * c, y + .2, .26)]) for e in (-1, 1)]
    return o


def pilaster(B, f, x, w, y0, y1, d=.24, stones=True):
    B.box(f, x - w / 2, x + w / 2, y0, y1, 0, d, 'ashlar', PALE)
    if stones and B.fine(.15):
        n = max(1, int((y1 - y0) / 1.25)); [studs(B, f, x, y0 + (k + .5) * (y1 - y0) / n, min(.62, w * .7), d) for k in range(n)]


def cornice(B, f, x0, x1, y, d=.75, row=True):
    """The head of a wall 1.5 m high: a row of squares, teeth, a drip."""
    B.box(f, x0, x1, y - 1.62, y - 1.46, 0, .2, 'plaster', PALE); dentils(B, f, x0, x1, y - .78, .3, .16, .36, d * .55); B.box(f, x0, x1, y - .48, y - .22, 0, d * .8, 'plaster', PALE); B.box(f, x0, x1, y - .22, y, 0, d, 'plaster', PALE)
    if row and B.fine(.15):
        n = max(1, int((x1 - x0) / 1.05)); s = (x1 - x0) / n; [studs(B, f, x0 + (k + .5) * s, y - 1.13, .52) for k in range(n)]
    if NIGHT(f):
        lights(B, f, [(x0, y + .05, d), (x1, y + .05, d)])


def front(B, f, l, high=H, seed=0):
    """Bays 5.2 m wide: a shop, a great window of three lights, a pair of small ones under pointed heads."""
    if l < 3:
        B.face(f, rect(l, high), (), 0, 'ashlar', STONE); belt(B, f, -l / 2, l / 2, 5., .4, .3); cornice(B, f, -l / 2, l / 2, high); return
    n = max(1, int(round(l / 5.2))); s = l / n; w = min(3.5, s * .67); low, mid, top = [], [], []
    for k in range(n):
        x = -l / 2 + (k + .5) * s; e = seed * 7 + k; low.append(shop(B, f, x, w, NIGHT(f), seed=e)); mid.append(arcade(B, f, x, w, 5.7, 10.25 - w / 2, 3, min(.42, (s - w) * .27), e)); [top.append(gabled(B, f, x + d * s * .19, 12.55, 1.75, .8, 15.1, seed=e * 2 + d)) for d in (-1, 1)]
    q = B.fine(.2); edge = [-l / 2] + [v for k in range(n) for v in (-l / 2 + (k + .5) * s - w / 2 - .45, -l / 2 + (k + .5) * s + w / 2 + .45)] + [l / 2]
    B.face(f, rect(l, 5.1), low, 0, 'ashlar', STONE); B.face(f, rect(l, 7.1, 0, 5.1), mid, 0, 'ashlar', STONE); B.face(f, rect(l, high - 12.2, 0, 12.2), top, 0, 'ashlar', STONE)
    if q:
        [rustic(B, f, a, b, .55, 4.7) for a, b in zip(edge[::2], edge[1::2])]
    B.box(f, -l / 2 - .1, l / 2 + .1, 0, .55, 0, .3, 'ashlar', srgb('#6d5a50')); belt(B, f, -l / 2 - .1, l / 2 + .1, 4.95, .5, .4); belt(B, f, -l / 2 - .05, l / 2 + .05, 11.95, .34, .34); dentils(B, f, -l / 2, l / 2, 4.75, .2, .14, .32, .2)
    wave(B, f, -l / 2, n, s, 10.75, .95)
    for k in range(n + 1):
        x = min(max(-l / 2 + k * s, -l / 2 + .35), l / 2 - .35); pilaster(B, f, x, min(.72, s - w - .9), 5.5, 10.); column(B, f, x, 12.35, 14.9, .26, .06); B.fine(.3) and B.box(f, x - .38, x + .38, 14.9, 15.1, 0, .36, 'plaster', PALE)
    cornice(B, f, -l / 2 - .1, l / 2 + .1, high); B.box(f, -l / 2 + .55, l / 2 - .55, high - 1.8, high + .05, -.5, -.02, 'plaster', PALE, True)
    if NIGHT(f):
        lights(B, f, [(-l / 2, 5.5, .44), (l / 2, 5.5, .44)])


def strip(B, f, w, high, seed=0):
    """One of the narrow upright parts that carry a tower: a door, a small window, a tall one with a balcony under a carved head, two above."""
    low = [shop(B, f, 0, 1.9, False, 2.9, .95, seed=seed)]; m = gabled(B, f, 0, 6.3, 1.7, .95, 9.6, seed=seed + 1); t = gabled(B, f, 0, 11.7, 3.3, 1.25, 17.6, seed=seed + 2, tip=.22); up = [opening(B, f, d * .82, 19.5, .8, 1.25, PALE, False, .35, .14, (2, 1), 'ashlar', bars=WOOD) for d in (-1, 1)] if high > 21 else []
    B.face(f, rect(w, 5.1), low, 0, 'ashlar', STONE); B.face(f, rect(w, high - 5.1, 0, 5.1), [m, t] + up, 0, 'ashlar', STONE)
    if B.fine(.2):
        [rustic(B, f, a, b, .55, 4.7) for a, b in ((-w / 2, -1.4), (1.4, w / 2))]; B.box(f, -1.75, 1.75, 11.1, 11.5, 0, .75, 'plaster', PALE); [B.box(f, e * 1.5 - .22, e * 1.5 + .22, 9.7, 11.1, 0, .5, 'plaster', PALE) for e in (-1, 1)]
    B.box(f, -w / 2 - .1, w / 2 + .1, 0, .55, 0, .3, 'ashlar', srgb('#6d5a50')); belt(B, f, -w / 2 - .1, w / 2 + .1, 4.95, .5, .4); belt(B, f, -w / 2 - .05, w / 2 + .05, 18.2, .5, .3)
    if high > 21:
        for d in (-1, 1):
            B.fine(.3) and B.hood(f, arc(.68, 0, math.pi, B.round(12, 5), d * .82, 21.6), arc(.42, 0, math.pi, B.round(12, 5), d * .82, 21.6), 0, .24, 'plaster', PALE)
            NIGHT(f) and lights(B, f, [(*q, .3) for q in arc(.62, 0, math.pi, 6, d * .82, 21.6)])
        cornice(B, f, -w / 2 - .1, w / 2 + .1, high - 1.5, .6, False); cornice(B, f, -w / 2 - .1, w / 2 + .1, high, .8)
    else:
        cornice(B, f, -w / 2 - .1, w / 2 + .1, high)
    if NIGHT(f):
        [lights(B, f, [(e * w / 2, 5.5, .1), (e * w / 2, high, .1)]) for e in (-1, 1)]; lights(B, f, [(-w / 2, 5.5, .44), (w / 2, 5.5, .44)]); lights(B, f, [(-1.75, 9.7, .55), (-1.75, 11.5, .8), (1.75, 11.5, .8), (1.75, 9.7, .55)])


def icon(B, f, x, y, w, h, mother=False):
    """A sacred picture in flat pieces of colour: the ground of gold, a halo, a robe, a face."""
    n = 14; el = lambda a, b, u, v: [(u + a * math.cos(t), v + b * math.sin(t)) for t in np.linspace(0, 2 * math.pi, n + 1)[:-1]]; z = .02
    for o, c, m in ((arch(w, h - w / 2, x, y, 12), '#c7a14a', 'gold'), (el(w * .36, w * .36, x, y + h * .60), '#e6bf55', 'gold'), ([(x - w * .44, y), (x + w * .44, y), (x + w * .36, y + h * .30), (x + w * .12, y + h * .44), (x - w * .12, y + h * .44), (x - w * .36, y + h * .30)], '#5d2026' if mother else '#3a3f5e', 'paint'), (el(w * .22, w * .27, x, y + h * .59), '#5d2026' if mother else '#3b2417', 'paint'), (el(w * .135, w * .19, x - (.02 * w if mother else 0), y + h * .575), '#b58763', 'paint')):
        B.face(f, o, (), z, m, srgb(c)); z += .012
    if mother:
        for o, c in ((el(w * .13, w * .13, x + w * .24, y + h * .40), '#e6bf55'), (el(w * .07, w * .09, x + w * .235, y + h * .40), '#b58763'), ([(x + w * .10, y + h * .06), (x + w * .36, y + h * .06), (x + w * .32, y + h * .30), (x + w * .15, y + h * .30)], '#a8622f')):
            B.face(f, o, (), z, 'paint', srgb(c)); z += .012
    else:
        B.face(f, [(x - w * .10, y + h * .50), (x + w * .10, y + h * .50), (x + w * .05, y + h * .38), (x - w * .05, y + h * .38)], (), z, 'paint', srgb('#3b2417'))
    if B.fine(.08):
        c = x - (.02 * w if mother else 0); [B.face(f, el(w * .022, w * .012, c + e * w * .055, y + h * .60), (), z, 'paint', srgb('#2a1a12')) for e in (-1, 1)]; B.box(f, c - w * .008, c + w * .008, y + h * .54, y + h * .60, 0, z + .004, 'paint', srgb('#8a6246')); B.box(f, c - w * .03, c + w * .03, y + h * .512, y + h * .52, 0, z + .004, 'paint', srgb('#7a3a30'))


def middle(B, f, w, high):
    """Between the towers: the great door, its porch behind, five windows under a wave, seven small ones."""
    n = B.round(32, 10); door = [(-3.9, 0), (3.9, 0)] + curve(7.8, 4.1, 5.1, n); B.sides(f, door, -5., 0, 'plaster', PALE, True); B.quad(f(-3.9, .02, 0), f(3.9, .02, 0), f(3.9, .02, -5), f(-3.9, .02, -5), 'ashlar', STONE); five, seven = [], []
    for k in range(5):
        five.append(arcade(B, f, (k - 2) * 2.4, 1.6, 13.1, 15.85, 2, .3, k + 3, .45))
    for k in range(7):
        x = (k - 3) * 1.68; seven.append(opening(B, f, x, 19.5, .85, 1.25, PALE, False, .35, .12, (2, 1), 'ashlar', bars=WOOD)); B.fine(.3) and B.hood(f, arc(.72, 0, math.pi, B.round(12, 5), x, 21.5), arc(.46, 0, math.pi, B.round(12, 5), x, 21.5), 0, .24, 'plaster', PALE)
        NIGHT(f) and lights(B, f, [(*q, .3) for q in arc(.66, 0, math.pi, 6, x, 21.5)])
    B.face(f, [(-w / 2, 0), (-3.9, 0), (-3.9, 5.1)] + curve(7.8, 4.1, 5.1, n)[::-1][1:-1] + [(3.9, 5.1), (3.9, 0), (w / 2, 0), (w / 2, 12.4), (-w / 2, 12.4)], (), 0, 'ashlar', STONE); B.face(f, rect(w, high - 12.4, 0, 12.4), five + seven, 0, 'ashlar', STONE)
    for r0, r1, d in ((5.2, 4.75, .5), (4.75, 4.2, .34), (4.2, 3.9, .18)):
        B.hood(f, curve(2 * r0, r0 + .2, 5.1, n), curve(2 * r1, r1 + .2, 5.1, n), 0, d, 'plaster', PALE)
    if B.fine(.12):      # beads on the arch, facets beside it
        for i in range(44):
            a = math.pi * (i + .5) / 44; B.globe(f(4.47 * math.cos(a), 5.1 + 4.67 * math.sin(a), .36), .11, 6, 'plaster', PALE)
    for i in range(3):
        for j in range(5):
            x, y = 5.55 - i * .8, 6. + j * .95; math.hypot(x, y - 5.1) > 5.6 and [studs(B, f, e * x, y, .7) for e in (-1, 1)]
    for e in (-1, 1):
        rustic(B, f, *sorted((e * 3.95, e * w / 2)), .55, 4.7); B.box(f, *sorted((e * 3.95, e * w / 2)), 0, .55, 0, .3, 'ashlar', srgb('#6d5a50')); belt(B, f, *sorted((e * 3.9, e * w / 2)), 4.95, .5, .4)
    belt(B, f, -w / 2, w / 2, 11.3, .3, .24); belt(B, f, -w / 2, w / 2, 12.5, .4, .32); belt(B, f, -w / 2, w / 2, 18.2, .5, .3); wave(B, f, -6., 5, 2.4, 17., .62, .3)
    [studs(B, f, e * x, 12.02, .6) for e in (-1, 1) for x in (1.9, 3.1, 4.3, 5.4)]
    if B.fine(.2):
        g = f.move(0, 0, .2); a = keel(2.3, 3.0, 16, 0, 10.3, .25); B.slab(g, a, -.2, .2, 'plaster', PALE, [arch(1.15, 1.2, 0, 10.6, 10)]); icon(B, g, 0, 10.6, 1.15, 1.775); NIGHT(f) and lights(B, g, [(*q, .24) for q in a])
        for k in range(6):
            studs(B, f, (k - 2.5) * 2.4, 14.6, .36); studs(B, f, (k - 2.5) * 2.4, 15.4, .36)
    cornice(B, f, -w / 2, w / 2, high, .7)
    # inside the porch: a warm hall, a stair to both sides, doors, lamps
    b = f.move(0, 0, -5.); B.face(b, door, (), 0, 'plaster', srgb('#a8794a')); warm = tuple(np.multiply(srgb('#ff9a3c'), .055)); [pane(B, b, arch(q, h, x, y, B.round(12, 5)), .03, lit=warm) for x, y, q, h in ((0, 5.5, 2.4, 1.5), (-2.4, 5.5, 1.3, 1.2), (2.4, 5.5, 1.3, 1.2), (-1.35, .1, 1.9, 1.8), (1.35, .1, 1.9, 1.8), (-3.2, .1, 1.1, 1.6), (3.2, .1, 1.1, 1.6))]; B.box(b, -3.9, 3.9, 4.1, 5.2, 0, 1.6, 'plaster', PALE); B.quad(b(-3.9, 4.1, 0), b(3.9, 4.1, 0), b(3.9, 4.1, 1.6), b(-3.9, 4.1, 1.6), 'plaster', PALE)
    if B.fine(.2):
        [B.box(b, x - .09, x + .09, 0, 4.1, 1.3, 1.5, 'plaster', PALE) for x in (-3.6, -2.4, 0, 2.4, 3.6)]; [B.globe(f(x, y, -2.4), .28, 8, 'paint', srgb('#ffdf9a'), 0.) for x, y in ((0, 8.1), (0, 6.9))]; B.beam(f(0, 6.9, -2.4), f(0, 9.1, -2.4), .05, .05, 'iron', srgb('#2f3233'))
    if NIGHT(f):
        lights(B, f, [(*q, .54) for q in curve(10.2, 5.25, 5.1, 20 if B.detail < 2 else 8)]); lights(B, f, [(*q, .24) for q in curve(8.1, 4.25, 5.1, 20 if B.detail < 2 else 8)]); [lights(B, f, [(*sorted((e * 5.1, e * w / 2))[:1], 5.5, .44), (sorted((e * 5.1, e * w / 2))[1], 5.5, .44)]) for e in (-1, 1)]


def flank(B, f, w, high, out, seed=0):
    """Beside the towers: one bay of three storeys that ends in a gabled pier; out: on which side that pier stands."""
    g = f.move(-out * 1.15); k = w - 2.3; low = [shop(B, g, 0, 3.4, True, seed=seed)]; mid = arcade(B, g, 0, 3.3, 5.7, 8.6, 3, .36, seed); up = [arcade(B, g, d * 1.12, 1.45, 12.6, 15., 2, .28, seed + d + 1, .45) for d in (-1, 1)]; B.face(g, rect(k, high), low + [mid] + up, 0, 'ashlar', STONE)
    wave(B, g, -k / 2, 1, k, 10.75, .95); wave(B, g, -2.24, 2, 2.24, 16.4, .7, .28); [rustic(B, g, *sorted((e * 2.15, e * k / 2)), .55, 4.7) for e in (-1, 1)]; B.box(f, -w / 2, w / 2, 0, .55, 0, .3, 'ashlar', srgb('#6d5a50')); belt(B, f, -w / 2, w / 2, 4.95, .5, .4); belt(B, f, -w / 2, w / 2, 11.95, .34, .34); belt(B, g, -k / 2, k / 2, 18., .4, .24); dentils(B, g, -k / 2, k / 2, 17.75, .22); cornice(B, g, -k / 2, k / 2, high)
    p = f.move(out * (w / 2 - 1.15)); B.box(p, -1.15, 1.15, 0, high, -.3, .32, 'ashlar', STONE); q = p.move(0, 0, .32); [studs(B, q, 0, y, .8) for y in (6.4, 7.6, 8.8, 13., 14.2, 15.4, 19.6)]; cornice(B, q, -1.2, 1.2, high, .5, False); B.slab(q, [(-1.6, high), (1.6, high), (0, high + 1.5)], -4., .55, 'plaster', PALE, rim=ROOF); B.fine(.3) and B.slab(q, [(-.95, high + .15), (.95, high + .15), (0, high + 1.05)], .5, .62, 'plaster', STONE)
    if B.fine(.2):
        rustic(B, q, -1.15, 1.15, .55, 4.7)
    if NIGHT(f):
        [lights(B, q, [(e * 1.15, .4 + 5.1, .05), (e * 1.15, high, .05)]) for e in (-1, 1)]; lights(B, q, [(-1.6, high + .05, .6), (0, high + 1.55, .6), (1.6, high + .05, .6)]); lights(B, f, [(-w / 2, 5.5, .44), (w / 2, 5.5, .44)])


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


def tower(B, x, y, z=25.3):
    """A dark tent over the cornice: a steep foot with a dormer on every side, a lantern, a spire."""
    p = [(x - 2.55, y - 2.55), (x + 2.55, y - 2.55), (x + 2.55, y + 2.55), (x - 2.55, y + 2.55)]; foot = [(.25, z), (.2, z + .25), (-.1, z + .6), (-1.25, z + 5.7)]; B.moulding(p, foot, 'scales', ROOF); IR = srgb('#2f3233')
    for i in range(4):
        f, l = wall(p[i], p[(i + 1) % 4]); g = f.move(0, z + .9, .0); B.slab(g, keel(1.6, 2.3, B.round(14, 6), 0, 0, .3), -1.1, .1, 'seam', ROOF); B.face(g, arch(.85, .9, 0, .2, B.round(12, 4)), (), .13, 'glass', PANE); NIGHT(f) and lights(B, g, [(*q, .16) for q in keel(1.4, 2.1, 8 if B.detail < 2 else 4, 0, 0, .3)])
    for a, b in zip(foot, foot[1:]):
        [garland(B, (*grow(p, a[0] + .06)[i], a[1]), (*grow(p, b[0] + .06)[i], b[1])) for i in range(4)]
    q = grow(p, -1.3); B.moulding(q, [(0, z + 5.6), (.3, z + 5.75), (.3, z + 5.95), (0, z + 6.05), (0, z + 7.3), (.32, z + 7.5), (.32, z + 7.7), (-.3, z + 7.95), (-1.2, z + 13.4)], 'seam', ROOF)
    for i in range(4):
        f, l = wall(q[i], q[(i + 1) % 4]); [B.face(f, arch(.6, .5, d, z + 6.2, B.round(10, 4)), (), .02, 'glass', PANE) for d in (-.55, .55)]; r = [grow(q, k)[i] for k in (.36, -.26, -1.15)]; garland(B, (*r[0], z + 7.75), (*grow(q, .36)[(i + 1) % 4], z + 7.75)); garland(B, (*r[1], z + 8.), (*r[2], z + 13.4))
    B.beam((x, y, z + 13.3), (x, y, z + 15.6), .07, .07, 'iron', IR); B.globe((x, y, z + 13.7), .2, B.round(10, 5), 'gold', GOLD); B.fine(.1) and B.beam((x, y - .45, z + 15.), (x, y + .45, z + 15.), .05, .05, 'gold', GOLD)


CY = 2.8      # the middle of the front


def heart(B):
    """The middle of the front: the door between two towers, a bay on each side, a great roof with the sign."""
    x, back = -45.6, -33.; box = lambda x0, x1, y0, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; f, _ = wall((x, CY + 1), (x, CY - 1)); flat = lambda p, z: B.face(Frame((0, 0, z), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', ROOF)
    middle(B, f.move(0, 0, -.35), 12.3, 24.); top = 25.3
    for e in (-1, 1):      # e: along the wall as one looks at it, so against y
        strip(B, f.move(e * 8.9), 5.5, top, 11 + e); flank(B, f.move(e * 15.1, 0, -.9), 6.9, 21.1, e, 20 + e); a, b = sorted((CY - e * 11.65, CY - e * 18.55)); p = box(x + .9, back, a, b)
        for i, (u, v) in enumerate(zip(p, p[1:] + p[:1])):
            g, l = wall(u, v)
            if i != 3:
                B.face(g, rect(l, 4.52, 0, 16.58), (), 0, 'ashlar', STONE); cornice(B, g, -l / 2, l / 2, 21.1)
        flat(p, 21.05); a, b = sorted((CY - e * 6.15, CY - e * 11.65)); p = box(x, x + 5.5, a, b)
        for i, (u, v) in enumerate(zip(p, p[1:] + p[:1])):
            g, l = wall(u, v)
            if i != 3:
                B.face(g, rect(l, top), (), 0, 'ashlar', STONE); cornice(B, g, -l / 2, l / 2, top, .8)
        flat(p, top - .02); tower(B, x + 2.75, CY - e * 8.9, top)
    p = box(x + .5, back, CY - 11.6, CY + 11.6)
    for i, (u, v) in enumerate(zip(p, p[1:] + p[:1])):
        g, l = wall(u, v)
        if i != 3:
            B.face(g, rect(l, 7.42, 0, 16.58), (), 0, 'ashlar', STONE); cornice(B, g, -l / 2, l / 2, 24.)
    flat(p, 23.95); a, b = (x + 1.6, CY - 10.8), (back - .4, CY + 10.8); steep(B, a, b, 24., 31.2, 4.4, False)
    for k in (-3.6, 0, 3.6):      # dormers
        g = f.move(k, 25., -2.4); B.slab(g, keel(1.9, 3., B.round(14, 6), 0, 0, .3), -2.2, .1, 'seam', ROOF); B.face(g, arch(1., 1.3, 0, .25, B.round(12, 4)), (), .13, 'glass', PANE); lights(B, g, [(*q, .16) for q in keel(1.7, 2.8, 8 if B.detail < 2 else 4, 0, 0, .3)])
    IR = srgb('#3a4142'); g = f.move(0, 31.75, -6.2)
    if B.fine(.45):      # the sign, seen through
        for y in (0, 2.2):
            B.beam(g(-4.8, y), g(4.8, y), .1, .1, 'iron', IR)
        for k in range(9):
            u = -4.8 + k * 1.2; B.beam(g(u, 0), g(u, 2.5), .07, .07, 'iron', IR)
            if k < 8 and B.fine(.2) and k not in (2, 3, 4, 5):
                B.beam(g(u, 0), g(u + 1.2, 2.2), .05, .05, 'iron', IR); B.beam(g(u, 2.2), g(u + 1.2, 0), .05, .05, 'iron', IR)
        O = srgb('#d8703a')
        for c, m in ((-1.9, (((-.45, 0), (-.45, 1.4)), ((-.5, 1.4), (.45, 1.4)))), (0, (((-.45, 1.4), (0, .65)), ((.45, 1.4), (-.3, 0)))), (1.9, (((-.5, 0), (-.5, 1.4)), ((.5, 0), (.5, 1.4)), ((-.5, 1.4), (0, .6)), ((.5, 1.4), (0, .6))))):
            [B.beam(g(c + u[0], u[1] + .4, .12), g(c + v[0], v[1] + .4, .12), .2, .14, 'paint', O, up=f.z, gloss=0.) for u, v in m]


def block(B, x0, y0, y1, roof):
    """One of the four higher houses in the row: narrow parts at its ends, great windows between."""
    p = [(x0, y0), (-35.1, y0), (-35.1, y1), (x0, y1)]; f, l = wall(p[3], p[0]); w = 4.6; [strip(B, f.move(e * (l - w) / 2, 0, 0.), w, 21., 31 + e + int(y0)) for e in (-1, 1)]; g, m = f, l - 2 * w; n = 2 if m < 9.6 else 3; s = m / n; five, up = [], []
    low = [shop(B, g, (k - (n - 1) / 2) * s, 3., True, seed=k + int(y0)) for k in range(n)]
    for k in range(n):
        x = (k - (n - 1) / 2) * s; five.append(arcade(B, g, x, 2.6, 5.7, 8.9, 3, .34, k + int(y0))); up.append(arcade(B, g, x, 2.2, 12.6, 15.1, 2, .32, k + int(y1)))
    B.face(g, rect(m, 21.), low + five + up, 0, 'ashlar', STONE); [B.box(g, -m / 2, m / 2, 0, .55, 0, .3, 'ashlar', srgb('#6d5a50')), belt(B, g, -m / 2, m / 2, 4.95, .5, .4), belt(B, g, -m / 2, m / 2, 11.95, .34, .34), belt(B, g, -m / 2, m / 2, 18.2, .5, .3)]; wave(B, g, -m / 2, n, s, 10.75, .95); wave(B, g, -m / 2, n, s, 16.5, .8, .3); cornice(B, g, -m / 2, m / 2, 21.); c = [-m / 2] + [v for k in range(n) for v in ((k - (n - 1) / 2) * s - 1.95, (k - (n - 1) / 2) * s + 1.95)] + [m / 2]; [rustic(B, g, u, v, .55, 4.7) for u, v in zip(c[::2], c[1::2])]
    for i in (0, 1, 2):
        q, d = wall(p[i], p[(i + 1) % 4]); B.face(q, rect(d, 4.42, 0, 16.58), (), 0, 'ashlar', STONE); cornice(B, q, -d / 2, d / 2, 21.); belt(B, q, -d / 2, d / 2, 18.2, .4, .2)
    B.face(Frame((0, 0, 20.95), (1, 0, 0), (0, 1, 0)), p, (), 0, 'seam', ROOF); steep(B, (x0 + 1., y0 + 1.), (-36., y1 - 1.), 21., roof, 4.6)
    for d in (-1.3, 1.3):
        g = f.move(d, 22.6, -2.4); B.slab(g, [(-.6, 0), (.6, 0), (.6, 1.5), (0, 2.2), (-.6, 1.5)], -1.8, .1, 'seam', ROOF); B.face(g, rect(.7, 1.1, 0, .3), (), .12, 'glass', PANE)


def build(B):
    B.foot = 5.
    for i, (a, b) in enumerate(zip(OUT, OUT[1:] + OUT[:1])):
        f, l = wall(a, b)
        if a[0] == b[0] == -44.6:
            continue
        if f.z[0] < -.9 and 15 < l < 19:
            continue      # `block` has its own front there
        fine = B.small; B.small = fine if NIGHT(f) else max(fine, .28 if B.detail < 1 else .5); front(B, f, l, seed=i); B.small = fine      # the streets behind are worth less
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
    heart(B)
    for y0, y1, x0, top in ((-72.6, -54.2, -49.3, 29.5), (60.6, 78.4, -48.6, 29.5), (-116.6, -99.4, -49.3, 27.5), (105.5, 123.1, -48.4, 27.5)):
        block(B, x0, y0, y1, top)
