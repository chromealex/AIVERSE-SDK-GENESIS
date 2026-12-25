"""Parts of Gothic churches: tracery, roses, pinnacles, flying buttresses, statues. A frame looks out of the wall (kit.Frame)."""
import math

import numpy as np

from figures import kept
from kit import Frame, arc, arch, rect, srgb

STONE, OLD, LEAD, PANE = srgb('#c2b69b'), srgb('#a99d84'), srgb('#878d91'), srgb('#39444c')
OAK, VERDIGRIS = srgb('#5a4028'), srgb('#6f9a86')
S = 'ashlar'


def apex(w, point):
    """How far the tip of a pointed arch lies over the foot of its curve."""
    r = w / 2; R = r * (1 + point); return math.sqrt(R * R - (R - r) ** 2)


def tip(w, top, y, point=.6, n=12, x=0.):
    """A pointed opening from the sill y to its tip `top`."""
    return arch(w, top - y - apex(w, point), x, y, n, point)


def plate(B, f, outline, t, color=STONE, holes=(), stuff=S):
    """A free standing plate, t thick, the frame in its middle."""
    B.slab(f, outline, -t / 2, t / 2, stuff, color, holes); g = Frame(f.at, -f.x, f.y); B.face(g, [(-x, y) for x, y in outline], [[(-x, y) for x, y in h] for h in holes], t / 2, stuff, color)


def course(B, f, x0, x1, profile, color=STONE, stuff=S):
    """A band along a wall: profile of (out, height) from below upwards."""
    v = 0.
    for (a, ya), (b, yb) in zip(profile, profile[1:]):
        h = math.hypot(b - a, yb - ya); B.quad(f(x0, ya, a), f(x1, ya, a), f(x1, yb, b), f(x0, yb, b), stuff, color, [(x0, v), (x1, v), (x1, v + h), (x0, v + h)]); v += h
    p = [(q, y) for q, y in profile]
    for x, s in ((x0, -1), (x1, 1)):
        g = Frame(f(x, 0, 0), f.z * -s, f.y); B.face(g, [(-s * q, y) for q, y in [(0, p[0][1])] + p + [(0, p[-1][1])]], (), 0, stuff, color)


def drip(out, y, h=.45):
    """The profile of a string course that throws the rain off."""
    return [(0, y), (out * .45, y + h * .12), (out * .5, y + h * .3), (out, y + h * .5), (out, y + h * .65), (0, y + h)]


def shaft(B, f, x, y0, y1, r, z=0., color=STONE, stuff='plaster'):
    """A round column with foot and leafy head."""
    if not B.fine(r * 2):
        return
    q = f(x, 0, z); h = min(r * 3.2, (y1 - y0) * .2); p = [(r * 1.7, y0), (r * 1.7, y0 + h * .25), (r * 1.25, y0 + h * .5), (r, y0 + h * .65), (r, y1 - h * 1.25), (r * 1.25, y1 - h * 1.2), (r * 1.05, y1 - h * 1.05), (r * 1.35, y1 - h * .55), (r * 1.95, y1 - h * .3), (r * 1.95, y1)]
    B.lathe(q[:2], p if B.fine(r) else [(r * 1.2, y0), (r, y0 + h), (r, y1 - h), (r * 1.7, y1)], B.round(12, 5), stuff, color, z=float(f.at[2]))


def crockets(B, path, size, step, color=STONE, stuff='plaster'):
    """Leaves along an edge."""
    if not B.fine(size * 1.5):
        return
    p = np.asarray(path, float); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
    for t in np.arange(step * .5, s[-1] - step * .2, step):
        q = np.array([np.interp(t, s, p[:, k]) for k in range(3)]); B.globe(q, size * .5, B.round(6, 4), stuff, color)


def pinnacle(B, at, z, w, body, spire, color=STONE, turn=0., gables=True):
    """A small tower: a square body with four gables under a crocketed spike."""
    c, s = math.cos(turn), math.sin(turn); r = lambda k: [(at[0] + (x * c - y * s) * k, at[1] + (x * s + y * c) * k) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; h = w / 2
    B.prism(r(h), z, z + body, S, color, False); top = z + body
    if B.fine(w * .35):
        B.moulding(r(h), [(0, top - w * .18), (w * .12, top - w * .06), (w * .12, top), (0, top + w * .05)], S, color)
        if gables:
            for k in range(4):
                a = turn + k * math.pi / 2; f = Frame((at[0] + math.cos(a) * h, at[1] + math.sin(a) * h, top), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); B.slab(f, [(-h, 0), (h, 0), (0, w * 1.15)], -w * .3, w * .1, S, color)
                if B.fine(w * .3):
                    B.face(f, tip(w * .5, -w * .25, -body * .85, n=6), (), .02, S, tuple(v * .55 for v in color))
    p = [(at[0] + (x * c - y * s) * w * .36, at[1] + (x * s + y * c) * w * .36, top) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; e = (at[0], at[1], top + spire)
    for k in range(4):
        a, b = p[k], p[(k + 1) % 4]; B.quad(a, b, e, e, S, color, [(0, 0), (w, 0), (w / 2, spire), (w / 2, spire)]) if False else B.add([a, b, e], np.cross(np.subtract(b, a), np.subtract(e, a)) / np.linalg.norm(np.cross(np.subtract(b, a), np.subtract(e, a))), [(0, 0), (w, 0), (w / 2, spire)], [(0, 1, 2)], S, color)
        crockets(B, [a, e], w * .19, w * .5, color)
    if B.fine(w * .3):
        B.globe((e[0], e[1], e[2] - .02), w * .14, B.round(6, 4), 'plaster', color); B.globe((e[0], e[1], e[2] + w * .22), w * .09, B.round(6, 4), 'plaster', color)


def balustrade(B, f, x0, x1, y, h, z=0., t=.22, step=.8, color=STONE):
    """A pierced parapet between two rails."""
    if x1 - x0 < .2:
        return
    g = f.move(0, y, z); w = x1 - x0
    if not B.fine(.4):
        plate(B, g, rect(w, h, (x0 + x1) / 2), t, tuple(v * .72 for v in color)); return
    n = max(1, round(w / step)); s = w / n; holes = [tip(s * .68, h - .24, .22, .5, 6 if B.fine(.1) else 4, x0 + (k + .5) * s) for k in range(n)]; plate(B, g, rect(w, h, (x0 + x1) / 2), t, color, holes)
    course(B, g, x0, x1, [(t / 2, h - .16), (t / 2 + .08, h - .12), (t / 2 + .08, h), (-t / 2 - .08, h), (-t / 2 - .08, h - .12)], color)


def window(B, f, w, y, top, lights=2, deep=.7, point=.6, x=0., color=STONE, rose=True, glass=PANE, steps=1, x_glass=None):
    """What fills a pointed opening: reveal, glass, mullions and an eye or three. The wall leaves tip(w, top, y, point, x=x) free."""
    o = tip(w, top, y, point, B.round(16, 6), x); g = f.move(x); u = [(a - x, b) for a, b in o]; ws, z = w, 0.
    for k in range(steps - 1):       # the wall goes back in steps
        n = tip(ws - .5, top - .3 * (k + 1), y, point, B.round(16, 6)); m = tip(ws, top - .3 * k, y, point, B.round(16, 6)); B.sides(g, m, z - .35, z, S, color, True); z -= .35; B.face(g, m, [n], z, S, color)
        if B.fine(.16):
            for s in (-1, 1):
                shaft(B, g, s * (ws / 2 - .16), y, top - .3 * k - apex(ws, point) + .1, .09, z + .16, color)
        ws -= .5; top -= 0.; u = n
    if steps > 1:
        top = max(b for _, b in u)
    B.sides(g, u, -deep, z, S, color, True); B.face(g, u, (), -deep, 'glass', glass)
    if not B.fine(.18) or lights < 1:
        return
    r = ws / 2; spring = top - apex(ws, point); e = .11 + .012 * ws; s = (ws - e * (lights + 1)) / lights; holes = []; eye = min(r * .52, (top - spring) * .36) if rose and lights > 1 else 0; low = spring - (.15 if eye else -.1) * r
    for k in range(lights):
        c = -r + e + s / 2 + k * (s + e); holes.append(tip(s, max(low + apex(s, .6) - .1 + (0 if eye else .3 * r), y + s), y + .12, .6, B.round(8, 4), c))
    if eye:
        c = max(max(q[1] for q in h) for h in holes) + eye + .02 * ws; c = min(c, top - eye * 1.35); holes.append(foil(eye * .92, 6 if B.fine(.1) else 0, 0, c, B.round(18, 8)))
    B.slab(g, u, -deep * .55 - .14, -deep * .55, S, color, holes)


def foil(r, n, x=0., y=0., m=18):
    """A round eye with n leaves, or a plain one."""
    if not n:
        return arc(r, 0, 2 * math.pi, m, x, y)[:-1]
    out = []; q = r / (1 + 1 / math.sin(math.pi / n)) * 1.0 / math.sin(math.pi / n); c = r - q * math.sin(math.pi / n)
    for k in range(n):
        a = 2 * math.pi * k / n; out += [(x + c * math.cos(a) + (r - c) * math.cos(a + t), y + c * math.sin(a) + (r - c) * math.sin(a + t)) for t in np.linspace(-1.15, 1.15, 5)]
    return out


def rose(B, f, r, y, rings, deep=.6, x=0., color=STONE, glass=PANE):
    """A wheel of stone: rings of (count, from, to) in shares of r."""
    g = f.move(x, y); o = arc(r, 0, 2 * math.pi, B.round(48, 12))[:-1]; B.sides(g, o, -deep, 0, S, color, True); B.face(g, o, (), -deep, 'glass', glass); holes = [foil(r * rings[0][1] * .82, 6 if B.fine(.1) else 0, m=B.round(12, 6))]
    if not B.fine(.3):
        return
    for n, a, b in rings:
        half = math.pi / n; e = .02 + .06 / r
        for k in range(n):
            t = 2 * half * (k + .5 * (n > 12)); i, j = a * r + .06, b * r - .07; wi, wj = max(half - .065 / max(i, .3), half * .45), half - .075 / j; body = j - (j * wj) * .8
            rim = [(body, -wj)] + ([(body + (j - body) * .62, -wj * .72), (j, 0), (body + (j - body) * .62, wj * .72)] if B.fine(.12) else [(j, 0)]) + [(body, wj), (i, wi), (i, -wi)]; holes.append([(q * math.cos(t + d), q * math.sin(t + d)) for q, d in rim])
    B.slab(g, o, -deep * .5 - .16, -deep * .5, S, color, holes)
    if B.fine(.12):      # shafts of the wheel, each before a rib
        for n, a, b in rings[-2:]:
            for k in range(n):
                t = 2 * math.pi / n * (k + .5 + .5 * (n > 12)); B.tube([g(q * math.cos(t), q * math.sin(t), -deep * .5 + .03) for q in (a * r + .1, b * r - .35)], .055, 6, 'plaster', color)


def figure(B, name, at, h, face, color=STONE, stuff='plaster', up=None, uv=None):
    """A figure of figures.py: h its height (or its scale), `face` where it looks, radians; up, out: standing along another line, as in an arch."""
    k = 0 if B.fine(h * .03) and h > 1.4 else 1 if B.fine(h * .07) and h > .8 else 2; q = kept(); p, n, f = (q[f'{name}{"abc"[k]}{c}'].astype(float if c != 'f' else int) for c in 'pnf')
    if up is None:
        x, z = np.array((math.cos(face), math.sin(face), 0)), np.array((0, 0, 1.))
    else:
        z = np.asarray(up, float); z = z / np.linalg.norm(z); x = np.asarray(face, float); x = x - z * (x @ z); x /= np.linalg.norm(x)
    M = np.stack([x, np.cross(z, x), z]); a = np.arctan2(p[:, 1], p[:, 0]); B.add(np.asarray(at, float) + p @ M * h, n @ M, np.stack([p[:, 1] * h + .5 * a * 0, p[:, 2] * h], 1), f, stuff, color)


def statue(B, at, h, face, color=STONE, stuff='plaster', crown=False, seed=0):
    """A robed figure, `face` the direction it looks in, radians."""
    if B.fine(h * .22):
        figure(B, f'king{seed % 3}' if crown else ('saint0', 'saint1', 'saint2', 'angel')[seed % 4], at, h, face, color, stuff)


def gargoyle(B, a, way, l, r=.16, color=OLD):
    """A beast that spits the rain away from the wall."""
    if not B.fine(r * 2):
        return
    a = np.asarray(a, float); d = np.array([math.cos(way), math.sin(way), .12]); B.tube([a, a + d * l * .5, a + d * l * .8, a + d * l], [r * 1.2, r * .9, r * .65, r * .8], B.round(8, 5), 'plaster', color); B.globe(a + d * l * 1.03 + (0, 0, r * .2), r, B.round(8, 5), 'plaster', color)
    if B.fine(.15):
        for s in (-1, 1):
            e = a + d * l + np.array([-math.sin(way), math.cos(way), 0]) * s * r * .7; B.beam(e, e + np.array([-d[0] * .25, -d[1] * .25, .3]) * r * 3, r * .4, r * .4, 'plaster', color)


def saint(B, at, up, out, h, color=STONE, stuff='plaster', seed=0):
    """A small carved figure of an arch: `up` along the arch, `out` away from the wall."""
    figure(B, ('angel', 'saint1', 'saint2')[seed % 3], at, h, out, color, stuff, up=up)


def flyer(B, inner, outer, zi, zo, t, color=STONE, rise=.45):
    """A flying buttress from the wall (inner, its top at zi) to the pier (outer, zo): a straight chute over half an arch."""
    a, b = np.asarray(inner, float), np.asarray(outer, float); l = np.linalg.norm(b - a); f = Frame((*a, 0), (*((b - a) / l), 0), (0, 0, 1)); n = B.round(14, 4); deep = 1.0; foot = zo - l * rise
    under = [(l * math.sin(q), min(foot + (zi - deep - foot) * math.cos(q), zi - (zi - zo) * math.sin(q) - deep)) for q in np.linspace(0, math.pi / 2, n + 1)]; plate(B, f, [(l, zo), (0, zi)] + under[:-1] + [(l, foot)], t, color)
    if B.fine(.3):
        u = np.array([l, 0]); g = [f(0, zi, 0), f(l, zo, 0)]; B.beam(g[0], g[1], t + .3, .28, S, color)


def gable(B, f, w, h, y, t=.6, color=STONE, eye=0., top=1.):
    """A steep gable with leaves on its edges and a flower on its tip."""
    o = [(-w / 2, y), (w / 2, y), (0, y + h)]; holes = [foil(eye, 3 if B.fine(.12) else 0, 0, y + h * .33, 12)] if eye and B.fine(eye) else []; plate(B, f, o, t, color, holes)
    for s in (-1, 1):
        B.beam(f(s * w / 2, y, 0), f(0, y + h, 0), t + .16 * top, .2 * top, S, color) if B.fine(.2) else None; crockets(B, [f(s * w / 2, y + .1, 0), f(0, y + h + .1, 0)], .34 * top, .8 * top, color)
    if B.fine(.2):
        e = f(0, y + h, 0); B.lathe(e[:2], [(r * top, u * top) for r, u in ((.1, 0), (.1, .5), (.3, .75), (.12, .95), (.2, 1.15), (.0, 1.4))], 8, 'plaster', color, z=e[2])


def pitched(B, a, b, half, z0, z1, color=LEAD, stuff='lead', crest=True):
    """A steep roof along a - b, half: how far the eaves lie from the ridge."""
    a, b = np.asarray(a, float), np.asarray(b, float); d = (b - a) / np.linalg.norm(b - a); n = np.array([-d[1], d[0]]); l = np.linalg.norm(b - a); s = math.hypot(half, z1 - z0)
    for k in (1, -1):
        p, q = (b, a) if k > 0 else (a, b); B.quad((*(p + n * k * half), z0), (*(q + n * k * half), z0), (*q, z1), (*p, z1), stuff, color, [(0, 0), (l, 0), (l, s), (0, s)])
        if B.fine(.12):      # the seams of the sheets
            u = np.array((*(-n * k * half), z1 - z0)) / s; o = np.cross((*(d * -k), 0.), u)
            for t in np.arange(.45, l, .9):
                e = np.array((*(a + d * t + n * k * half), z0)) + o * .03 * (1 if o[2] > 0 else -1); B.beam(e, e + u * s, .06, .08, stuff, color)
    if crest and B.fine(.4):
        B.beam((*a, z1), (*b, z1), .3, .3, stuff, color)
        for t in np.arange(.5, l, 1.):
            q = a + d * t; B.beam((*q, z1 + .1), (*q, z1 + .75), .1, .1, stuff, color, up=(*d, 0)); B.globe((*q, z1 + .8), .13, B.round(6, 4), stuff, color)
