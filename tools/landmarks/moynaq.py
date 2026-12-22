"""The ships of Moynaq on what was the bed of the Aral Sea: thirteen, ten in a line under the lighthouse and three farther to the right (khaleejtimes.com on the ship cemetery).
Their places in the line, sizes, types and rust by eye: no plan of them was found. Metres from 43.79105 N 59.03360 E."""
import math

import numpy as np

from kit import rect, srgb
from works import *

RUST, DEEP, OCHRE, WHITE, BLUE, SAND = (np.asarray(srgb(c)) for c in ('#7b452b', '#4b2e24', '#96603a', '#a59c8d', '#5b7078', '#b59a72'))


def breadth(s, h, W, full):
    """Half a hull at s along it (0 stern, 1 bow) and h of its depth."""
    bow = np.clip((1 - s) / (.42 - .12 * h), 0, 1); aft = np.clip(s / .16, 0, 1); plan = (1 - (1 - bow) ** 2.1) ** .8 * (.74 + .26 * (1 - (1 - aft) ** 2)); low = np.clip(h / .55, 0, 1); round_ = (1 - (1 - low) ** 2.4) ** (.62 if full else .85)
    return W / 2 * plan * np.maximum(round_, .04) * (.93 + .07 * h)


def sheet(B, q, c, back):
    """A plate seen from both sides, three centimetres thick."""
    q = np.array(q, float); n = np.cross(q[2] - q[0], q[3] - q[1]); k = np.linalg.norm(n)
    if k > 1e-9:
        B.quad(*q, 'iron', c); B.quad(*(q - n / k * .03)[::-1], 'iron', back[::-1] if np.ndim(back) == 2 else back)


def ship(B, L, W, D, seed, house=(.12, .36), color=RUST, paint=None, full=False, mast=True, holes=.5):
    """A small steel ship along x, its keel on z = 0: plates gone in places, ribs behind them."""
    r = np.random.default_rng(seed); nx, nz = ((56, 12), (32, 8), (18, 5), (10, 3), (6, 2))[B.detail]; S, K = np.linspace(0, 1, nx + 1), np.linspace(0, 1, nz + 1)
    sheer = lambda s: D * (1 + .30 * np.clip((s - .55) / .45, 0, 1) ** 2 + .07 * np.clip((.3 - s) / .3, 0, 1) ** 2); X = lambda s, h: (s - .5) * L + np.where(s > .8, (h - .6) * L * .05 * (s - .8) / .2, 0) + np.where(s < .12, -(h - .4) * L * .03 * (.12 - s) / .12, 0)
    at = lambda s, h, side: np.stack(np.broadcast_arrays(X(s, h), side * breadth(s, h, W, full), sheer(s) * h), -1)
    u, v = np.meshgrid((S[1:] + S[:-1]) / 2, (K[1:] + K[:-1]) / 2)
    for side in (-1, 1):
        field = sum(a * np.sin(u * f * 6.3 + p) * np.sin(v * g * 6.3 + q) for a, f, g, p, q in zip((.6, .5, .4, .3), r.uniform(1, 9, 4), r.uniform(.5, 4, 4), r.uniform(0, 6, 4), r.uniform(0, 6, 4))); gone = (field > 1.02 - holes * .35) & (v > .12) & (v < .93) & (u > .05) & (u < .95)
        P = at(*np.meshgrid(S, K), side)      # rows upwards
        gs, gk = np.meshgrid(S, K); wave = lambda n, f0, f1, g0, g1: sum(np.sin(gs * f * 6.3 + p) * np.sin(gk * g * 6.3 + q) for f, g, p, q in zip(r.uniform(f0, f1, n), r.uniform(g0, g1, n), r.uniform(0, 6, n), r.uniform(0, 6, n))) / n ** .5
        run = np.clip(wave(5, 6, 26, .1, .5) + .4 * wave(3, 1, 5, .5, 2), -1, 1.4)[..., None]; tone = np.where(run > 0, color * (1 - run) + OCHRE * run, color * (1 + run) - DEEP * run); tone = tone * (1 - .35 * np.clip(1 - gk * 2.2, 0, 1))[..., None]      # rust runs down the plates
        if paint is not None:
            left = np.clip((wave(4, .8, 5, .4, 2) + .8 * wave(4, 6, 22, .3, 1.5) + 1.6 * (gk - .52)) * 1.6 + .2, 0, 1)[..., None]; tone = tone * (1 - left) + (paint * .85 + color * .15) * left
        plate = np.exp(r.normal(0, .05, (nz // 3 + 1, nx // 7 + 1)))
        for i in range(nz):
            for j in range(nx):
                if gone[i, j] and B.detail < 3:
                    continue
                q = [P[i, j], P[i, j + 1], P[i + 1, j + 1], P[i + 1, j]]; q = q if side < 0 else q[::-1]; c = np.array([tone[i, j], tone[i, j + 1], tone[i + 1, j + 1], tone[i + 1, j]]) * plate[i // 3, j // 7]; c = c if side < 0 else c[::-1]; sheet(B, q, c, c * .55)
        if B.fine(.12):
            for s in np.linspace(.04, .96, int(L / .62)):       # ribs
                h = np.linspace(0, 1, 9); p = at(np.full(9, s), h, side) - np.array([0, side * .07, 0]); p[:, 1] = np.where(np.abs(p[:, 1]) < .02, side * .02, p[:, 1]); B.tube(p, .035, 4, 'iron', DEEP * 1.1)
            p = at(S, np.full(len(S), 1.), side); B.tube(p + (0, side * .03, 0), .07, 6, 'iron', color * .8); p = at(S, np.full(len(S), .74), side); B.tube(p + (0, side * .05, 0), .06, 5, 'iron', color * .75)       # rail and rubbing strake
    a, b = at(np.array(0.), K, -1), at(np.array(0.), K, 1)       # the transom
    for i in range(nz):
        sheet(B, [b[i], a[i], a[i + 1], b[i + 1]], color * .9, color * .5)
    d = .80; hold = (house[1] + .06, min(house[1] + .36, .86))        # the deck inside the bulwark, open over the hold
    for s0, s1 in zip(S, S[1:]):
        m = (s0 + s1) / 2; y0, y1 = (float(breadth(np.array(q), np.array(d), W, full)) for q in (s0, s1)); z0, z1 = float(sheer(np.array(s0))) * d, float(sheer(np.array(s1))) * d; x0, x1 = float(X(np.array(s0), d)), float(X(np.array(s1), d)); c = color * math.exp(r.normal(0, .14)) * .9
        parts = ((-1., -.45), (.45, 1.)) if hold[0] < m < hold[1] else ((-1., 1.),)
        if r.random() < .10 * holes and len(parts) == 1 and B.detail < 3:
            continue
        for a, b in parts:
            q = [(x0, y0 * a, z0), (x1, y1 * a, z1), (x1, y1 * b, z1), (x0, y0 * b, z0)]; sheet(B, q, c, c * .5)
    zd = D * d
    if B.fine(.4):      # the coaming of the hold
        xa, xb, w = (hold[0] - .5) * L, (hold[1] - .5) * L, W / 2 * .45
        for p, q in (((xa, -w), (xb, -w)), ((xb, -w), (xb, w)), ((xb, w), (xa, w)), ((xa, w), (xa, -w))):
            sheet(B, [(*p, zd - .1), (*q, zd - .1), (*q, zd + .65), (*p, zd + .65)], color * .85, color * .6)
    # The house aft: walls with empty windows, a wheelhouse above, a funnel.
    xa, xb = ((h - .5) * L for h in house); w = W * .62; old = dict(stuff='iron', lost=1., bay=1.6, row=1.3, mullion=1.05, deep=.12, bars=DEEP, spread=.12, dirt=.4); tint = color if paint is None else np.asarray(WHITE) * .8
    block(B, [(xa, -w / 2), (xb, -w / 2), (xb, w / 2), (xa, w / 2)], zd, zd + 2.3, tint, DEEP, parapet=0, ribbons=((1.05, 1.6),), **old)
    if L > 14:      # the small boats have one storey only
        k = xb - (xb - xa) * .52; v = w * .82; block(B, [(k, -v / 2), (xb - .3, -v / 2), (xb - .3, v / 2), (k, v / 2)], zd + 2.3, zd + 4.5, tint * .95, DEEP, parapet=0, ribbons=((.95, 1.75),), **old)
        B.lathe((xa + (k - xa) * .5, 0), [(.55, zd + 2.3), (.5, zd + 4.4), (.58, zd + 4.45), (.44, zd + 4.4), (.42, zd + 2.6)], B.round(20, 6), 'iron', color)
        rails(B, [(xa, -w / 2, zd + 2.3), (k, -w / 2, zd + 2.3)], DEEP * 1.3, step=1.2); rails(B, [(xa, w / 2, zd + 2.3), (k, w / 2, zd + 2.3)], DEEP * 1.3, step=1.2)
    if mast and B.fine(1):
        x = (hold[1] + .03 - .5) * L; B.tube([(x, 0, zd), (x, 0, zd + min(6.5, L * .3))], [.14, .08], B.round(12, 5), 'iron', color); B.tube([(x - .1, 0, zd + 1.2), (x - L * .2, .6, zd + min(4.6, L * .2))], .07, B.round(8, 4), 'iron', OCHRE)
        if B.fine(.05):
            for y in (-W * .38, W * .38):
                B.tube([(x, 0, zd + min(6.2, L * .28)), (x - 1.2, y, zd + .8)], .015, 3, 'iron', DEEP)
    if B.fine(.1) and L > 12:
        m = min(1., L / 26); x = L * .36; z = float(sheer(np.array(.86))) * d
        for y in (-.5, .5):     # the winch on the forecastle
            n = 16; t = np.arange(n) * 2 * math.pi / n; B.tube([(x, (y + e) * m, z + .5 * m) for e in (-.3, -.28, .28, .3)], [.01, .3 * m, .3 * m, .01], 14, 'iron', DEEP)
        for y in np.linspace(-.3, .3, 3):
            B.prism(rect(.12, .6 * m, x + m * (1.2 + y), -.3 * m), z, z + .5 * m, 'iron', color)
        s = -L * .47        # the screw and the rudder
        B.beam((s - .55, 0, .15), (s - .55, 0, D * .55), .5, .06, 'iron', DEEP, up=(0, 1, 0))
        for a in (0, 2.09, 4.19):
            p = np.array([s - .15, 0, D * .28]); e = np.array([0, math.cos(a), math.sin(a)]); q = np.array([.18, -.24 * math.sin(a), .24 * math.cos(a)]); f = [p + (e * .1 - q * .4) * m, p + (e * .55 - q) * m, p + (e * .62 + q) * m, p + (e * .1 + q * .4) * m]; B.quad(*f, 'iron', OCHRE); B.quad(*f[::-1], 'iron', OCHRE)


def drift(B, L, W, seed):
    """Sand blown against the hull."""
    r = np.random.default_rng(seed); n = 48 if B.detail < 2 else 16; a = np.linspace(0, 2 * math.pi, n + 1); w = sum(.07 / k * np.sin(k * a + r.uniform(0, 6)) for k in (1, 2, 3, 5)); P = np.array([[(L * .5 * k * (1 + q) * math.cos(t), (W * .5 + L * .12 * (k - .75)) * (1 + q) * math.sin(t), z) for t, q in zip(a, w)] for k, z in ((1.34, -.3), (1.22, -.02), (1.12, .16), (1.0, .36), (.92, .50), (.7, .55))]); B.grid(P, P[..., :2], 'rubble', SAND)


# Thirteen outlines of the map: centre east and north of 43.79132 N 59.03379 E, length, breadth, the way the bow points (degrees from east to north; which end is the bow by eye).
SHIPS = [(25.8, -104.6, 16.3, 3.9, 5), (21.2, -83.4, 16.8, 4.6, 2), (36.9, -128.2, 13.1, 4.3, 175), (53.3, -156.2, 8.4, 2.9, 23), (51.1, -146., 8.9, 3., 179), (41.8, -134.3, 8.7, 2.8, 9), (38.9, -115.2, 13., 3.2, 12), (60.9, -173.6, 20.6, 5.2, 1), (53.3, -185.3, 13., 4.3, 161),
         (98.9, -505.7, 26.2, 6.3, 29), (65.9, -521.4, 22.9, 6.4, 229), (96.7, -480.5, 22.9, 6.4, 69)]


def fleet(B, ships, cx, cy, first):
    r = np.random.default_rng(1960 + first)
    for i, (x, y, L, W, a) in enumerate(ships):
        k = i + first; D = min(W * .52, L * .15) * r.uniform(.95, 1.1); a = math.radians(a); x, y = x - cx, y - cy
        T = Turned(B, x, y, a, math.radians(r.normal(0, 4.5)), math.radians(r.normal(0, 1.2)), -.25 - r.uniform(0, .2)); ship(T, L, W, D, 100 + k, color=RUST * r.uniform(.85, 1.15), paint=(WHITE, None, BLUE, None)[k % 4], full=k % 5 in (1, 4), mast=L > 12 and k % 3 != 2, holes=.35 + r.uniform(0, .45))
        if B.fine(.6):
            drift(Turned(B, x, y, a), L, W, k)


def build(B):
    fleet(B, SHIPS[:9], 40., -130., 0)
