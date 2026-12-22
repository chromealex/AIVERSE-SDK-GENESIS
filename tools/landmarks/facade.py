"""Walls with many windows: strips between piers, floors, dormers, plain roofs."""
import math

import numpy as np

from kit import ID, Frame, arch, grow, rect, srgb, wall

PANE = srgb('#3c4a55')


def many(B, f, x, y, w, h, z, stuff, color, still=True):
    """Upright rectangles in the plane of a wall: arrays of their left feet, one size or a size for each."""
    x, y, w, h = np.broadcast_arrays(*(np.asarray(v, float).ravel() for v in (x, y, w, h))); k = len(x)
    if not k:
        return
    X = np.stack([x, x + w, x + w, x], 1); Y = np.stack([y, y, y + h, y + h], 1); P = f.at + X[..., None] * f.x + Y[..., None] * f.y + z * f.z; U = np.stack([X, Y], -1) * (.02 if still else 1); t = np.arange(k)[:, None] * 4; color = np.asarray(color, float)
    B.add(P, f.z, U, np.concatenate([t + (0, 1, 2), t + (0, 2, 3)], 1), stuff, np.repeat(color, 4, 0) if color.ndim == 2 else color)


def across(B, f, x, y, w, z0, z1, stuff, color, up=True):
    """Level strips between two depths: sills and heads of windows."""
    x, y, w = np.broadcast_arrays(*(np.asarray(v, float).ravel() for v in (x, y, w))); k = len(x); X = np.stack([x, x + w, x + w, x], 1); Z = np.array([z1, z1, z0, z0]) if up else np.array([z0, z0, z1, z1]); P = f.at + X[..., None] * f.x + y[:, None, None] * f.y + Z[None, :, None] * f.z; t = np.arange(k)[:, None] * 4
    B.add(P, f.y if up else -f.y, np.stack([X, np.broadcast_to(Z, X.shape)], -1), np.concatenate([t + (0, 1, 2), t + (0, 2, 3)], 1), stuff, color)


def glow(n, seed, base=PANE, spread=.35):
    """Panes are never quite alike: blinds, reflections."""
    r = np.random.default_rng(seed); k = np.exp(r.normal(0, spread, n))[:, None] * np.asarray(base); blind = r.random(n) < .16; k[blind] = np.array(srgb('#a9a596')) * r.uniform(.5, .9, (int(blind.sum()), 1)); return np.clip(k, 0, 1)


def strips(B, f, l, z0, z1, floor, bay, share, stone, spandrel, deep=.28, sill=.36, stuff='ashlar', span='paint', edge=1.6, pair=0., mullion=None, seed=0):
    """A tower's wall: piers of stone, between them strips of windows and spandrels sunk by `deep`. share: of a bay that is strip."""
    dark = np.asarray(PANE) * (1 - sill) + np.asarray(spandrel) * sill
    if B.detail == 4:      # from kilometres away a wall is one tone
        many(B, f, [-l / 2], [z0], [l], [z1 - z0], 0, stuff, np.asarray(stone) * (1 - share) + dark * share, False); return
    n = max(1, int(round((l - 2 * edge) / bay))); s = (l - 2 * edge) / n; w = s * share; c = -l / 2 + edge + (np.arange(n) + .5) * s; m = max(1, int(round((z1 - z0) / floor))); h = (z1 - z0) / m; y = z0 + np.arange(m) * h
    e = np.concatenate([[-l / 2], c + w / 2]), np.concatenate([c - w / 2, [l / 2]]); many(B, f, e[0], z0, e[1] - e[0], z1 - z0, 0, stuff, stone, False)
    if B.fine(.5):
        for q, d in ((c - w / 2, 1), (c + w / 2, -1)):
            for x in q:
                back = deep + .09
                a, b = (f(x, z0, 0), f(x, z0, -back)) if d > 0 else (f(x, z0, -back), f(x, z0, 0)); up = f.y * (z1 - z0); B.quad(a, b, b + up, a + up, stuff, stone, [(0, z0), (deep, z0), (deep, z1), (0, z1)])
    if B.detail == 3:
        many(B, f, c - w / 2, z0, w, z1 - z0, -deep, 'glass', dark); return
    X, Y = np.meshgrid(c - w / 2, y); X, Y = X.ravel(), Y.ravel(); g = h * sill
    many(B, f, X, Y, w, g, -deep, span, spandrel); many(B, f, X, Y + g, w, h - g, -deep - (.08 if B.fine(.1) else 0), 'glass', glow(len(X), seed + int(z0) + int(l * 7)))
    if B.fine(.1):
        across(B, f, X, Y + g, w, -deep - .08, -deep + .05, span, spandrel); many(B, f, X, Y + g - .1, w, .1, -deep + .05, span, spandrel); across(B, f, X, Y + g - .1, w, -deep, -deep + .05, span, spandrel, False); across(B, f, X, Y + h, w, -deep - .08, -deep, span, spandrel, False)
        many(B, f, X, Y + g + (h - g) * .5 - .03, w, .06, -deep - .04, 'paint', mullion or srgb('#6b2f2a')); many(B, f, X, Y + g, .07, h - g, -deep - .04, 'paint', mullion or srgb('#6b2f2a')); many(B, f, X + w - .07, Y + g, .07, h - g, -deep - .04, 'paint', mullion or srgb('#6b2f2a'))
    if pair and B.fine(.2):
        for x in c:
            B.box(f, x - pair / 2, x + pair / 2, z0, z1, -deep, -deep + .16, 'gold', srgb('#aab0b4'))


def floors(B, outline, z0, z1, roof='concrete', color=srgb('#8b8880'), parapet=0., stone=None, **how):
    p = [tuple(q) for q in outline]
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b); strips(B, f, l, z0, z1, seed=i, stone=stone, **{**how, 'edge': min(how.get('edge', 1.6), l * .2)}) if l > 2.6 else many(B, f, [-l / 2], [z0], [l], [z1 - z0], 0, 'ashlar', stone, False)
    if parapet:
        B.moulding(p, [(0, z1), (.06, z1 + .01), (.06, z1 + parapet), (-.45, z1 + parapet), (-.45, z1)], 'ashlar', stone)
    B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), p, (), 0, roof, color)


def opening(B, f, x, y, w, h, frame, round_=False, deep=.32, trim=.18, cross=(2, 3), stuff='plaster', head=0., bars=srgb('#e8e4da')):
    """A window of an old house in its frame; returns the hole."""
    o = arch(w, h - w / 2, x, y, B.round(12, 4)) if round_ else rect(w, h, x, y); B.sides(f, o, -deep, 0, stuff, frame, True); B.face(f, o, (), -deep, 'glass', PANE)
    if B.fine(.12):
        for k in range(1, cross[0]):
            B.box(f, x - w / 2 + w * k / cross[0] - .035, x - w / 2 + w * k / cross[0] + .035, y, y + h, -deep, -deep + .07, 'paint', bars)
        for k in range(1, cross[1]):
            B.box(f, x - w / 2, x + w / 2, y + h * k / cross[1] - .03, y + h * k / cross[1] + .03, -deep, -deep + .06, 'paint', bars)
    if trim and B.fine(trim):
        g = [(x - w / 2 - trim, y - trim)] + [(x + w / 2 + trim, y - trim)] + ([(p + math.copysign(trim, p - x) if abs(p - x) > .01 else p, q + (trim if q > y + h - w / 2 + .01 else 0)) for p, q in o[2:]] if round_ else [(x + w / 2 + trim, y + h + trim), (x - w / 2 - trim, y + h + trim)]); B.slab(f, g, 0, .1, stuff, frame, [o]); B.box(f, x - w / 2 - trim * 1.5, x + w / 2 + trim * 1.5, y - trim - .12, y - trim, 0, .24, stuff, frame)
        if head:
            q = [(x - w / 2 - .4, y + h + .35), (x + w / 2 + .4, y + h + .35), (x + w / 2 + .4, y + h + .5), (x, y + h + .5 + head), (x - w / 2 - .4, y + h + .5)]; B.slab(f, q, 0, .28, stuff, frame)
    return o


def hipped(B, p, z0, z1, inset, stuff, color, top=True):
    """A roof over an outline that draws in by `inset`."""
    B.moulding(p, [(0, z0), (-inset, z1)], stuff, color)
    if top:
        B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), [tuple(q) for q in grow(p, -inset)], (), 0, stuff, color)
