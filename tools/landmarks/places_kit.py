"""What the models of a whole place share: figures, stairs, balustrades, walls along a line, and the ground they stand on."""
import math
from pathlib import Path

import numpy as np

from kit import STUFFS, Frame, grow, wall

_figures = {}


def figure(B, name, at, high, turn, stuff, color, gloss=1.):
    """A statue `high` metres tall (a horse: to its withers and head) that looks along `turn`, degrees from x; names are those of standing.npz."""
    if not _figures:
        with np.load(Path(__file__).with_name('standing.npz')) as z:
            _figures.update({k: z[k] for k in z.files})
    d = min((0, 1, 2, 2, 2)[B.detail], 2); v, f = _figures[f'{name}{d}v'].astype(float), _figures[f'{name}{d}f'].astype(int); a = math.radians(turn); c, s = math.cos(a), math.sin(a); p = v @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]]) * (high / v[:, 2].max()) + np.asarray(at, float)
    n = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]); q = np.zeros_like(p)
    for k in range(3):
        np.add.at(q, f[:, k], n)
    q /= np.maximum(np.linalg.norm(q, axis=1), 1e-12)[:, None]; k = np.argmax(np.abs(q), axis=1); o = p - np.asarray(at, float); uv = np.where((k == 0)[:, None], o[:, [1, 2]], np.where((k == 1)[:, None], o[:, [0, 2]], o[:, [0, 1]])); B.add(p, q, uv, f, stuff, color, gloss)


def parapet(B, path, z, high, thick, stuff, color, cap=None):
    """A solid stone parapet along an open line of points; z a number or one for each point. `path` runs with the outer side on its right."""
    z = np.broadcast_to(np.asarray(z, float), len(path)); t = thick / 2
    for i in range(len(path) - 1):
        a, b = np.array([*path[i], z[i]]), np.array([*path[i + 1], z[i + 1]]); d = b - a; l = math.hypot(d[0], d[1])
        if l < .05:
            continue
        n = np.array([d[1], -d[0], 0]) / l; u = np.array([0, 0, 1.]); bar(B, a, b, n, 0, high, -t, t, stuff, color)
        if cap and B.fine(.16):
            bar(B, a, b, n, high, high + cap, -t - .06, t + .06, stuff, color)


def bar(B, a, b, n, y0, y1, z0, z1, stuff, color, ends=True):
    """A straight bar from a to b: heights y0..y1 over the line, from z0 to z1 along the level normal n; five or six faces."""
    a, b, n = (np.asarray(v, float) for v in (a, b, n)); u = np.array([0, 0, 1.])
    if np.dot(np.cross(b - a, u), n) < 0:
        a, b = b, a
    P = lambda q, y, z: q + u * y + n * z
    B.quad(P(a, y0, z1), P(b, y0, z1), P(b, y1, z1), P(a, y1, z1), stuff, color); B.quad(P(b, y0, z0), P(a, y0, z0), P(a, y1, z0), P(b, y1, z0), stuff, color); B.quad(P(a, y1, z1), P(b, y1, z1), P(b, y1, z0), P(a, y1, z0), stuff, color)
    if ends:
        B.quad(P(a, y0, z0), P(a, y0, z1), P(a, y1, z1), P(a, y1, z0), stuff, color); B.quad(P(b, y0, z1), P(b, y0, z0), P(b, y1, z0), P(b, y1, z1), stuff, color)


def level(B, outline, z, stuff, color, holes=()):
    """A level face seen from above; the outline in either sense."""
    B.face(Frame((0, 0, z), (1, 0, 0), (0, 1, 0)), outline, holes, 0, stuff, color)


def solid(B, outline, z0, z1, stuff, color, top=True):
    """An upright body on an outline given in either sense."""
    q = np.asarray(outline, float); B.prism(q if np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]) > 0 else q[::-1], z0, z1, stuff, color, top)


def stairs(B, a, b, wide, low, high, steps, stuff, color, sides=True):
    """A straight flight from the foot a to the head b (points on the plan), `wide` metres across."""
    a, b = np.asarray(a, float), np.asarray(b, float); d = (b - a) / steps; l = np.linalg.norm(d); n = np.array([-d[1], d[0]]) / l * wide / 2; h = (high - low) / steps; k = steps if B.fine(.16) else max(1, steps // 6) if B.fine(1.) else 0
    if not k:      # from afar a slope
        B.quad((*(a - n)[::1], low), (*(a - n), low), (*(b - n), high), (*(b - n), high), stuff, color); B.quad((*(a + n), low), (*(a - n), low), (*(b - n), high), (*(b + n), high), stuff, color); return
    d, h = (b - a) / k, (high - low) / k
    for i in range(k):
        p, q = a + d * i, a + d * (i + 1); y0, y1 = low + h * i, low + h * (i + 1); r, l_ = p - n, p + n
        B.quad((*l_, y0), (*r, y0), (*r, y1), (*l_, y1), stuff, color); B.quad((*l_, y1), (*r, y1), (*(q - n), y1), (*(q + n), y1), stuff, color)
        if sides:
            B.quad((*r, low - .5), (*(q - n), low - .5), (*(q - n), y1), (*r, y1), stuff, color); B.quad((*(q + n), low - .5), (*l_, low - .5), (*l_, y1), (*(q + n), y1), stuff, color)


def balustrade(B, path, z, stuff, color, high=1., step=.34, thick=.34):
    """Turned balusters between a plinth and a rail, a pier every seven; z a number or one for each point."""
    z = np.broadcast_to(np.asarray(z, float), len(path))
    for i in range(len(path) - 1):
        a, b = np.array([*path[i], z[i]]), np.array([*path[i + 1], z[i + 1]]); d = b - a; l = math.hypot(d[0], d[1])
        if l < .2:
            continue
        n = np.array([d[1], -d[0], 0]) / l; t = thick / 2
        if not B.fine(.2):
            bar(B, a, b, n, 0, high, -t * .7, t * .7, stuff, color); continue
        bar(B, a, b, n, 0, .16, -t, t, stuff, color); bar(B, a, b, n, high - .16, high, -t * 1.1, t * 1.1, stuff, color); m = max(1, round(l / step))
        for k in range(m):
            p = a + d * (k + .5) / m
            if k % 8 == 0:
                e = d / l; q = [p[:2] + e[:2] * u + n[:2] * v for u, v in ((-.17, -t), (-.17, t), (.17, t), (.17, -t))]; solid(B, q, p[2] + .16, p[2] + high - .16, stuff, color, False)
            else:
                B.lathe(p[:2], [(.07, .16), (.055, .25), (.10, .40), (.085, .52), (.045, .68), (.075, high - .16)], B.round(8, 4), stuff, color, z=p[2])


def lantern(B, at, high, color, glass, stuff='cast'):
    """A cast lamp post with one round head."""
    B.lathe(at[:2], [(.22, 0), (.22, .3), (.13, .5), (.10, 1.2), (.075, 1.4), (.055, high - .7), (.10, high - .6), (.04, high - .5)], B.round(10, 5), stuff, color, z=at[2])
    if B.fine(.3):
        B.lathe(at[:2], [(.05, high - .52), (.17, high - .42), (.21, high - .1), (.15, high)], B.round(10, 5), 'glass', glass, z=at[2]); B.lathe(at[:2], [(.23, high - .1), (.17, high + .05), (.03, high + .2), (.0, high + .32)], B.round(10, 5), stuff, color, z=at[2])


# ---- Paris, between the Trocadero and the Ecole militaire. x runs along the axis from the Eiffel Tower to the Ecole militaire, y to its left, z in metres above the sea.
WATER, LOW, RIGHT, LEFT, TOWER = 27., 29.4, 34., 33.2, 33.5
RIGHT_WALL = [(-432, -280), (-291, -298), (-29, -323.5), (19, -325.5), (149, -337), (286, -347), (322, -345), (346, -339), (473, -291)]
RIGHT_EDGE = [(-450, -270.5), (-375, -281.7), (-300, -289), (-225, -296.3), (-150, -304), (-75, -312.8), (0, -319.6), (75, -325.6), (149, -331.5), (225, -336), (300, -337.5), (346, -332), (473, -283)]
LEFT_EDGE = [(-450, -114), (-375, -152.6), (-300, -181.7), (-225, -192.7), (-150, -196.9), (-75, -201.1), (-30, -200), (30, -200.7), (75, -204.7), (225, -205.4), (300, -200.3), (375, -187.1), (450, -166.3)]
LEFT_WALL = [(-450, -102), (-400, -122.3), (-350, -145.5), (-300, -160), (-241, -165), (-84, -167.5), (-20, -169.5), (124, -170), (228, -169), (294, -168), (338, -164), (397, -152), (440, -144)]


def along(table, b):
    """The tables of examples/planet/places/Relief.h; keep the two alike."""
    return float(np.interp(b, *zip(*table)))


def line(table, b0, b1, step=12.5, off=0.):
    return [(along(table, b) + off, b) for b in np.linspace(b0, b1, max(1, round((b1 - b0) / step)) + 1)]


def clear(B):
    """Panes of our day are one sheet each: the stuff "glass" is leaded, a pane of 15 cm, so every point takes the middle of one."""
    for m, uv in zip(B.m, B.uv):
        uv[np.asarray(m) == STUFFS.index('glass')] = .075


def settle(B):
    """The last thing a model of this place does: the metres of the map become those of the globe of the viewer (its radius is 6371 km, that of the map 6378.137), and heights are counted from the ground of the tower."""
    clear(B); k = 6371 / 6378.137
    for p in B.p:
        p *= (k, k, 1.); p[:, 2] -= (p[:, 0] ** 2 + p[:, 1] ** 2) / (2 * 6371000)
    B.shift = (0., 0., -TOWER)
