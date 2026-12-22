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


def pane(B, f, x, y, w, h, z, color=PANE):
    """One sheet of clear glass, w wide round x, h high from y: the picture of the stuff has small panes, so it is held still."""
    many(B, f, [x - w / 2], [y], [w], [h], z, 'glass', color)


def letters(B, f, text, x, y, high, z0, z1, stuff, color, space=1.):
    """Raised letters on a wall round x, their feet on y; from the font that comes with Blender."""
    import bpy
    c = bpy.data.curves.new('t', 'FONT'); c.body = text; c.align_x = 'CENTER'; c.space_character = space; c.resolution_u = 3 if B.detail else 6; o = bpy.data.objects.new('t', c); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update(); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); m = e.to_mesh(); m.calc_loop_triangles()
    v = np.array([q.co[:2] for q in m.vertices]); t = np.array([q.vertices[:] for q in m.loop_triangles]); k = high / .7; P = v * k + (x, y); a, b, d = (P[t[:, i]] for i in range(3)); s = (b - a)[:, 0] * (d - a)[:, 1] - (b - a)[:, 1] * (d - a)[:, 0]; t[s < 0] = t[s < 0][:, ::-1]
    B.add(f.at + P[:, :1] * f.x + P[:, 1:] * f.y + z1 * f.z, f.z, P, t, stuff, color); edge = {}
    for i in t:
        for a, b in ((i[0], i[1]), (i[1], i[2]), (i[2], i[0])):
            edge[(a, b)] = edge.get((a, b), 0) + 1
    for a, b in edge:
        if (b, a) not in edge:
            B.quad(f(*P[a], z0), f(*P[b], z0), f(*P[b], z1), f(*P[a], z1), stuff, color)
    e.to_mesh_clear(); bpy.data.objects.remove(o); bpy.data.curves.remove(c)


def glow(n, seed, base=PANE, spread=.35):
    """Panes are never quite alike: blinds, reflections."""
    r = np.random.default_rng(seed); k = np.exp(r.normal(0, spread, n))[:, None] * np.asarray(base); blind = r.random(n) < .16; k[blind] = np.array(srgb('#a9a596')) * r.uniform(.5, .9, (int(blind.sum()), 1)); return np.clip(k, 0, 1)


def strips(B, f, l, z0, z1, floor, bay, share, stone, spandrel, deep=.28, sill=.36, stuff='ashlar', span='paint', edge=1.6, pair=0., mullion=None, seed=0, trim=0.):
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
            if trim and B.fine(.1):      # strips of steel along the stone
                for d in (-1, 1):
                    B.box(f, x + d * (w / 2 - trim / 2) - trim / 2, x + d * (w / 2 - trim / 2) + trim / 2, z0, z1, -deep, -deep + .2, 'gold', srgb('#aab0b4'))


def floors(B, outline, z0, z1, roof='concrete', color=srgb('#8b8880'), parapet=0., stone=None, **how):
    p = [tuple(q) for q in outline]
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b); strips(B, f, l, z0, z1, seed=i, stone=stone, **{**how, 'edge': min(how.get('edge', 1.6), l * .2)}) if l > 2.6 else many(B, f, [-l / 2], [z0], [l], [z1 - z0], 0, how.get('stuff', 'ashlar'), stone, False)
    if parapet:
        B.moulding(p, [(0, z1), (.06, z1 + .01), (.06, z1 + parapet), (-.45, z1 + parapet), (-.45, z1)], how.get('stuff', 'ashlar'), stone)
    B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), p, (), 0, roof, color)


def opening(B, f, x, y, w, h, frame, round_=False, deep=.32, trim=.18, cross=(2, 3), stuff='plaster', head=0., bars=srgb('#e8e4da')):
    """A window of an old house in its frame; returns the hole."""
    o = arch(w, h - w / 2, x, y, B.round(12, 4)) if round_ else rect(w, h, x, y); B.sides(f, o, -deep, 0, stuff, frame, True); B.face(f, o, (), -deep, 'glass', PANE)
    if B.fine(.16):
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


def lantern(B, x, y, arms=4, high=4.6, iron=srgb('#1f2224')):
    """A black iron post with glazed lanterns on curled arms and one on top, as on the squares of old Russian towns."""
    B.lathe((x, y), [(.34, 0), (.34, .14), (.24, .2), (.24, .5), (.3, .56), (.3, .64), (.13, .85), (.11, 1.1), (.075, 1.3), (.065, high * .62), (.1, high * .64), (.1, high * .67), (.055, high * .7), (.045, high - .35), (.09, high - .3), (.05, high - .2)], B.round(14, 5), 'iron', iron)
    for k in range(arms + 1):
        t = 2 * math.pi * k / max(arms, 1) + .4; r = .72 if k < arms else 0; z = high * .8 if k < arms else high; c, s = math.cos(t), math.sin(t); at = (x + r * c, y + r * s)
        if r and B.fine(.05):
            B.tube([(x + u * c, y + u * s, z - .2 + v) for u, v in ((.05, -.5), (.25, -.62), (.5, -.55), (.68, -.3), (.72, -.02))], .028, 6, 'iron', iron); B.tube([(x + u * c, y + u * s, z - .2 + v) for u, v in ((.05, -.2), (.2, -.12), (.33, -.22), (.3, -.38), (.2, -.36))], .02, 5, 'iron', iron)
        z -= .2; B.lathe(at, [(.05, z - .04), (.13, z), (.13, z + .03)], 6, 'iron', iron, smooth=False); B.lathe(at, [(.115, z + .03), (.2, z + .42)], 6, 'glass', srgb('#cfc9b4'), smooth=False); B.lathe(at, [(.235, z + .42), (.235, z + .45), (.12, z + .58), (.05, z + .62), (.05, z + .68), (.01, z + .78)], 6, 'iron', iron, smooth=False)
        if B.fine(.03):
            for i in range(6):
                a = 2 * math.pi * i / 6; B.beam((at[0] + .118 * math.cos(a), at[1] + .118 * math.sin(a), z + .03), (at[0] + .205 * math.cos(a), at[1] + .205 * math.sin(a), z + .42), .014, .014, 'iron', iron)


def posts(B, line, step, body, cap, iron=srgb('#1f2224'), high=1.9, foot=.55, w=.5):
    """A garden fence: square posts under caps, a low wall and an iron railing between them."""
    for a, b in zip(line, line[1:]):
        f, l = wall(a, b); n = max(1, round(l / step)); s = l / n; B.box(f, -l / 2, l / 2, -.8, foot, -.16, .16, 'lime', body, True); B.box(f, -l / 2, l / 2, foot, foot + .08, -.21, .21, 'lime', cap, True)
        for k in range(n + 1):
            x = -l / 2 + k * s; B.box(f, x - w / 2, x + w / 2, -.8, high, -w / 2, w / 2, 'lime', body, True); B.box(f, x - w / 2 - .08, x + w / 2 + .08, high, high + .12, -w / 2 - .08, w / 2 + .08, 'lime', cap, True)
            B.moulding([tuple(f(x + u * w / 2, 0, v * w / 2)[:2]) for u, v in ((-1, 1), (1, 1), (1, -1), (-1, -1))], [(.02, high + .12), (-w * .45, high + .36)], 'lime', cap)
        if B.detail < 3:
            for k in range(n):
                x0, x1 = -l / 2 + k * s + w / 2, -l / 2 + (k + 1) * s - w / 2; [B.beam(f(x0, y, 0), f(x1, y, 0), .04, .04, 'iron', iron) for y in (foot + .2, high - .2)]
                if B.fine(.09):
                    m = max(1, int((x1 - x0) / .14)); [B.beam(f(x0 + (x1 - x0) * i / m, foot + .08, 0), f(x0 + (x1 - x0) * i / m, high - .06, 0), .02, .02, 'iron', iron) for i in range(1, m)]


def rows(B, f, x0, x1, y, h, xs, w, stuff, color, z=0., deep=.22, glass=PANE, frame=srgb('#8d9195'), seed=0, still=False):
    """Level bands of wall from x0 to x1 with upright windows cut through: y feet of the bands, h their height, xs middles of the windows."""
    y = np.asarray(y, float); xs = np.asarray(xs, float); a = np.concatenate([[x0], xs + w / 2]); b = np.concatenate([xs - w / 2, [x1]]); X, Y = np.meshgrid(a, y); L = np.meshgrid(b - a, y)[0]; many(B, f, X, Y, L, h, z, stuff, color, still)
    X, Y = np.meshgrid(xs - w / 2, y); X, Y = X.ravel(), Y.ravel(); deep = deep if B.fine(.3) else 0.; many(B, f, X, Y, w, h, z - deep, 'glass', glow(len(X), seed, glass))
    if not deep:
        return
    across(B, f, X, Y, w, z - deep, z, stuff, color); across(B, f, X, Y + h, w, z - deep, z, stuff, color, False)
    for s in (0, 1):      # the reveals
        x = X + s * w; k = len(x); P = np.stack([f.at + x[:, None] * f.x + u[:, None] * f.y + v * f.z for u, v in ((Y, z - deep if s else z), (Y, z if s else z - deep), (Y + h, z if s else z - deep), (Y + h, z - deep if s else z))], 1); t = np.arange(k)[:, None] * 4; P = P if not s else P[:, [1, 0, 3, 2]]
        B.add(P if s == 0 else P, f.x * (1 if s == 0 else -1), np.tile([(0, 0), (deep, 0), (deep, h), (0, h)], (k, 1)), np.concatenate([t + ((0, 1, 2) if s == 0 else (0, 1, 2)), t + (0, 2, 3)], 1), stuff, color)
    if B.fine(.1):      # sashes: an upper and a lower one
        many(B, f, X, Y + h * .5 - .035, w, .07, z - deep + .05, 'paint', frame); many(B, f, X, Y, w, .06, z - deep + .05, 'paint', frame); many(B, f, X, Y + h - .06, w, .06, z - deep + .05, 'paint', frame); many(B, f, X, Y, .06, h, z - deep + .05, 'paint', frame); many(B, f, X + w - .06, Y, .06, h, z - deep + .05, 'paint', frame)


def shops(B, f, l, high, stone, stuff='panel', bay=7.2, pier=1.5, deep=.6, steel=srgb('#b4b8ba'), foot=srgb('#1f1e1f'), rail=3.6):
    """The foot of a tower: broad sheets of glass between piers, a rail over the shops."""
    n = max(1, round(l / bay)); s = l / n
    for k in range(n):
        x = -l / 2 + (k + .5) * s; o = rect(s - pier, high - 1.6, x, 0); B.face(f, rect(s, high, x), [o], 0, stuff, stone); B.sides(f, o, -deep, 0, stuff, stone, True); w = s - pier
        pane(B, f, x, 0, w, rail, -deep, srgb('#6c675c') if k % 3 else srgb('#4a5258')); pane(B, f, x, rail, w, high - 1.6 - rail, -deep, srgb('#4c5c66'))
        if B.fine(.2):
            for y, h in ((rail, .6), ((rail + high - 1.) / 2, .1)):
                B.box(f, x - w / 2, x + w / 2, y, y + h, -deep, -deep + .18, 'gold', steel)
            for q in np.linspace(-w / 2, w / 2, 5):
                B.box(f, x + q - .05, x + q + .05, 0, high - 1.6, -deep, -deep + .14, 'gold', steel)
            B.box(f, x - s / 2, x + s / 2, high - .6, high, 0, .2, stuff, stone)
            for q in (-1, 1):
                B.box(f, x + q * (s / 2 - pier / 4) - pier / 4, x + q * (s / 2 - pier / 4) + pier / 4, 0, .9, 0, .07, 'panel', foot)
