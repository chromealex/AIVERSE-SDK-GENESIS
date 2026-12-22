"""The church of the Carmo convent in Lisbon as the earthquake of 1 November 1755 left it: Gothic, 1389 to 1423, its vaults fallen and never closed again, bare pointed ribs over an open
nave. Width of the front (24 m) and length from the map; bays, heights and carving by eye. North of the model runs along the nave, from the front to the apse."""
import math

import numpy as np

from gothic import apex, course, drip, plate, shaft, tip
from kit import Frame, arc, srgb, wall
from ruin import block, stand, torn

STONE, OLD, DARK, TILE, GRASS = srgb('#a0957f'), srgb('#8a806c'), srgb('#6f6658'), srgb('#9a5b41'), srgb('#6d7449')
X, IN, BAY, Y0 = 11.2, 4.7, 7.6, -35.5      # half the width, half the nave, a bay, the front


def ribs(B, f, w, spring, top, thick, deep, color=STONE):
    """A free pointed arch over a span w: a band `thick` high and `deep` wide, seen all round."""
    n = B.round(22, 8); i = tip(w, top, spring, .55, n)[2:]; o = tip(w + 2 * thick, top + thick * 1.15, spring, .55, n)[2:]; k = min(len(i), len(o)); i, o = i[:k], o[:k]
    plate(B, f, [*o, *i[::-1]], deep, color)
    if B.fine(.12):
        plate(B, f, [*tip(w + .02, top + .01, spring, .55, n)[2:][:k], *[(x * .955, y - .16) for x, y in i][::-1]], deep * .5, OLD)


def pier(B, x, y, h, r=.72):
    a = np.linspace(0, 2 * math.pi, 9)[:-1] + math.pi / 8; p = [(x + r * math.cos(t), y + r * math.sin(t)) for t in a]; q = [(x + r * 1.45 * math.cos(t), y + r * 1.45 * math.sin(t)) for t in a]
    B.prism(q, 0, .7, 'ashlar', OLD); B.prism(p, .7, h - .5, 'ashlar', STONE, False); B.moulding(p, [(0, h - .7), (.08, h - .6), (.3, h - .15), (.3, h)], 'ashlar', STONE); B.face(Frame((0, 0, h), (1, 0, 0), (0, 1, 0)), [(x + (u - x) * 1.42, y + (v - y) * 1.42) for u, v in p], (), 0, 'ashlar', OLD)
    if B.fine(.25):
        for t in np.arange(4) * math.pi / 2:
            B.lathe((x + r * 1.02 * math.cos(t), y + r * 1.02 * math.sin(t)), [(.16, .7), (.16, h - .7), (.27, h - .3)], B.round(8, 4), 'ashlar', STONE)


def front(B):
    f, w = wall((-X - 1.1, Y0), (X + 1.1, Y0)); r = 2.75; n = B.round(26, 8); rose = arc(r, 0, 2 * math.pi, n, 0, 13.4)[:-1]; door = tip(3.1, 6.6, .05, .4, n)
    tops = [(-w / 2, 11.5), (-6.6, 12.2), (-6.2, 17.6), (-3.2, 18.4), (0, 17.6), (2.4, 18.6), (5.9, 17.4), (6.3, 12.6), (w / 2, 11.2)]; g = f.move(z=-.75); stand(B, g, torn(w, tops, 1, .6 if B.fine(.3) else 2, .14, .38), 1.5, STONE, [door, rose])
    for k in range(5):      # the portal steps in, arch behind arch
        a, b = 3.1 + 2 * (.42 * (k + 1)), 3.1 + 2 * .42 * k; m = B.round(18, 6); o, i = tip(a, 6.6 + .46 * (k + 1), 0, .4, m), tip(b, 6.6 + .46 * k, 0, .4, m); order = lambda t: [t[0], *t[:1:-1], t[1]]
        B.slab(f, [*order(o), *order(i)[::-1]], 0, .2 * (k + 1), 'ashlar', STONE if k % 2 else OLD)
        if k < 4 and B.fine(.2):
            for s in (-1, 1):
                x = s * (b / 2 + .21); z = .2 * (k + 1) + .1; shaft(B, f, x, 0, 4.3, .1, z, STONE, 'ashlar'); B.box(f, x - .2, x + .2, 4.28, 4.42, 0, z + .2, 'ashlar', STONE)
    if B.fine(.3):
        B.sides(f, arc(r + .45, 0, 2 * math.pi, n, 0, 13.4)[:-1], 0, .25, 'ashlar', OLD); ring = arc(r + .45, 0, 2 * math.pi, n, 0, 13.4)[:-1]; B.face(f, ring, [rose], .25, 'ashlar', OLD); B.sides(f, rose, 0, .25, 'ashlar', OLD, True)
        for t in (.3, 1.15, 2.4):      # stumps of the tracery that the shocks tore out
            B.beam(f(r * math.cos(t), 13.4 + r * math.sin(t), -.7), f(r * .52 * math.cos(t + .06), 13.4 + r * .52 * math.sin(t + .06), -.7), .2, .3, 'ashlar', OLD)
    for x, h in ((-X - .2, 10.2), (-6.3, 15.8), (6.3, 15.2), (X + .2, 9.8)):
        for d, k in ((1.9, .45), (1.3, .75), (.8, 1.)):
            e = .8 - .03 * (d < 1.8) - .03 * (d < 1); B.box(f, x - e, x + e, 0, h * k, 0, d, 'ashlar', STONE)
    course(B, f, -5.4, 5.4, drip(.3, 9.9), OLD, 'ashlar')


def build(B):
    # The hill falls fourteen metres from the square before the front to the apse: the floor is level with the square, the walls go down to the slope.
    B.shift = (0., 0., 6.6); B.foot = 15.
    front(B); ys = [Y0 + BAY * k for k in range(1, 6)]; end = Y0 + BAY * 6
    for s in (-1, 1):      # aisle walls with lancets, buttresses on the south
        a, b = (s * X, Y0 + 1.5), (s * X, end - .65); f, l = wall(a, b) if s > 0 else wall(b, a); mid = Y0 + 1.5 + l / 2; holes = [tip(1.5, 8.2, 3.6, .7, B.round(12, 6), (Y0 + BAY * (k + .5) - mid) * s) for k in range(6)]
        stand(B, f.move(z=-.5), torn(l, [(-l / 2, 10.6), (-l * .2, 10.2), (l * .1, 10.7), (l / 2, 10.1)], 3 + s, .7 if B.fine(.3) else 4, .12, .36), 1., STONE, holes, 'ashlar')
        for k in range(1, 6):
            B.box(f, (ys[k - 1] - mid) * s - .6, (ys[k - 1] - mid) * s + .6, 0, 9.2 if s > 0 else 8.4, 0, 1.7 if s > 0 else .8, 'ashlar', OLD)
        course(B, f, -l / 2, l / 2, drip(.22, 2.7), OLD, 'ashlar')
        for y in ys:
            pier(B, s * IN, y, 7.4)
        g, m = wall((s * IN, Y0 + 1.5), (s * IN, end - .65)); mid = (Y0 + 1.5 + end - .65) / 2      # the arcade: arches along the nave under a torn strip of wall
        o = torn(m, [(-m / 2, 14.2), (-m * .22, 13.1), (0, 13.7), (m * .25, 12.9), (m / 2, 14.6)], 9 + s, .6 if B.fine(.3) else 3, .16, .38); top = [p for p in o[2:]]; foot = [(-m / 2, 7.4)]
        for k in range(6):
            c = Y0 + BAY * (k + .5) - mid; e = tip(BAY - 1.45, 11.9, 7.4, .5, B.round(16, 6), c); foot += [e[0], *e[:1:-1], e[1]]
        foot += [(m / 2, 7.4)]; plate(B, g, [*foot, *top], .95, STONE)
        for y in ys:      # small arches over the aisles
            ribs(B, Frame((s * (IN + X) / 2, y, 0), (1, 0, 0), (0, 0, 1)), X - IN - 1.1, 6.2, 9.0, .42, .55)
    for i, y in enumerate(ys):      # the ribs that stand under the sky
        ribs(B, Frame((0, y, 0), (1, 0, 0), (0, 0, 1)), 2 * IN - 1.0, 12.4, 17.6, .72, .85); [B.box(Frame((s * IN, y, 0), (1, 0, 0), (0, 0, 1)), -.5, .5, 12.2, 15.2, -.42, .42, 'ashlar', STONE, True) for s in (-1, 1)]
    # Transept and choir: whole walls, a tiled roof over the chapels, the great arch open to the nave.
    y1 = end + 8.6; y2 = 35.; f = Frame((0, end, 0), (1, 0, 0), (0, 0, 1)); W = X + 1.4
    stand(B, f, torn(2 * W, [(-W, 11.2), (-6.2, 11.6), (-5.9, 18.8), (0, 19.8), (5.9, 18.9), (6.2, 11.4), (W, 11.)], 21, .6 if B.fine(.3) else 3, .12, .38), 1.3, STONE, [tip(7.6, 17.0, .05, .5, B.round(20, 8)), tip(4.6, 9.4, .05, .5, B.round(14, 6), -8.6), tip(4.6, 9.4, .05, .5, B.round(14, 6), 8.6)])
    body = [(-W, end + .6), (W, end + .6), (W, y1), (-W, y1)]; choir = [(-4.9, y1), (4.9, y1), (4.9, y2 - 3), (2.6, y2), (-2.6, y2), (-4.9, y2 - 3)]
    for s in (-1, 1):
        chapel = [(s * 6.9 + 2 * math.cos(t), y1 + 4.4 + 2.0 * math.sin(t)) for t in np.linspace(0, math.pi, 5)]; q = [(s * 6.9 - 2, y1 - .2), (s * 6.9 + 2, y1 - .2), *chapel]; [stand(B, wall(a, b)[0].move(z=-.3), [(-math.dist(a, b) / 2, 0), (math.dist(a, b) / 2, 0), (math.dist(a, b) / 2, 8.4), (-math.dist(a, b) / 2, 8.4)], .6, STONE) for a, b in zip(q, [*q[1:], q[0]]) if a[1] >= y1 or b[1] >= y1]; c = (s * 6.9, y1 + 1.5)
        for i in range(len(q)):
            a, b = q[i], q[(i + 1) % len(q)]; B.quad((*a, 8.4), (*b, 8.4), (c[0] + .01 * (b[0] - c[0]), c[1] + .01 * (b[1] - c[1]), 10.4), (c[0] + .01 * (a[0] - c[0]), c[1] + .01 * (a[1] - c[1]), 10.4), 'scales', TILE)
    for p, h, hole in ((body, 10.8, 1), (choir, 15.2, 2)):
        for i in range(len(p)):
            if (hole == 1 and i == 0) or (hole == 2 and i == 0):
                continue
            g, l = wall(p[i], p[(i + 1) % len(p)]); holes = [tip(min(1.7, l * .36), h - 2.4, 3.8, .7, B.round(12, 6))] if l > 3.5 else []; stand(B, g.move(z=-.45), [(-l / 2, 0), (l / 2, 0), (l / 2, h), (-l / 2, h)], .9, STONE, holes); [B.face(k, o if k is g else [(-x, y) for x, y in o], (), z, 'glass', srgb('#39444c')) for k, z in ((g, -.6), (Frame(g.at, -g.x, g.y), .62)) for o in holes]; course(B, g, -l / 2, l / 2, drip(.3, h - .5), OLD, 'ashlar')
            if hole == 2:
                B.box(g, l / 2 - .5, l / 2 + .5, 0, h - 1.5, -.3, 1.2, 'ashlar', OLD)
        B.face(Frame((0, 0, h - .2), (1, 0, 0), (0, -1, 0)), [(x, -y) for x, y in p[::-1]], (), 0, 'plaster', OLD); c = np.mean(p, 0); up = 2.2 if hole == 1 else 3.6
        for i in range(len(p)):
            a, b = np.array(p[i]), np.array(p[(i + 1) % len(p)]); q = lambda v: np.array([c[0] + (v[0] - c[0]) * (.55 if hole == 1 else .04), c[1] + (v[1] - c[1]) * (.04 if hole == 1 else .45)]); B.quad((*(a + (a - c) * .02), h), (*(b + (b - c) * .02), h), (*q(b), h + up), (*q(a), h + up), 'scales', TILE)
    B.prism([(-X, Y0), (X, Y0), (X, y1), (4.9, y1), (4.9, y2 - 3), (-4.9, y2 - 3), (-4.9, y1), (-X, y1)], 0, .1, 'concrete', srgb('#8f8673'))      # gravel of the open nave
    r = np.random.default_rng(4)
    if B.fine(.3):
        for k in range(34):      # stones of the museum along the walls
            s = r.choice((-1, 1)); y = r.uniform(Y0 + 2, end - 2); z = r.uniform(.4, 1.2); block(B, (s * r.uniform(X - 2.2, X - 1.4), y, .1 + z / 2), (r.uniform(.4, 1.3), r.uniform(.4, .8), z), r.normal(0, .12), 0, 'ashlar', np.array(OLD) * r.uniform(.8, 1.2))
