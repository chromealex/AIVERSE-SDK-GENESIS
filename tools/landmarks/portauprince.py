"""The cathedral of Port-au-Prince after 12 January 2010: roof and both towers down, the front, the feet of the walls and some pillars of the nave left. Plan from the map (77 m long, a
transept of 46 m), heights and painting by eye after descriptions. North of the model runs from the front to the apse."""
import math

import numpy as np

from kit import Frame, arc, arch, srgb, wall
from ruin import heap, stand, torn

CREAM, ROSE, BARE, OLD = srgb('#857d72'), srgb('#86665b'), srgb('#8a857c'), srgb('#7c766b')


def build(B):
    B.shift = (0., 0., 3.); B.foot = 10.; B.deep = -.2      # the ground falls eight metres from the apse to the front
    n = B.round(18, 6); step = .7 if B.fine(.3) else 2.4; Y = -38.5
    # The front between the stumps of the towers.
    f, w = wall((-7.15, Y), (7.15, Y)); rose = arc(2.6, 0, 2 * math.pi, B.round(28, 8), 0, 12.4)[:-1]; stand(B, f.move(z=-.5), torn(w, [(-w / 2, 13.6), (-4, 16.8), (-1, 18.4), (1.6, 17.6), (4.2, 14.6), (w / 2, 11.8)], 1, step, .3), 1., CREAM, [arch(3.4, 5.2, 0, .05, n), rose], 'plaster')
    for q, s in ((arch(4.4, 5.3, 0, 0, n), .35),):
        i = arch(3.4, 5.2, 0, 0, n); B.slab(f, [q[1], *q[2:], q[0], i[0], *i[:1:-1], i[1]], 0, s, 'plaster', ROSE)
    if B.fine(.25):
        o = arc(3.1, 0, 2 * math.pi, B.round(28, 8), 0, 12.4)[:-1]; B.slab(f, o, 0, .3, 'plaster', ROSE, [rose])
        for y in (8.3, 8.9):
            B.box(f, -w / 2, w / 2, y, y + .28, 0, .28, 'plaster', ROSE)
        for t in np.arange(6) * math.pi / 3 + .2:
            if t < 4.5:
                B.beam(f(2.6 * math.cos(t), 12.4 + 2.6 * math.sin(t), -.5), f(.9 * math.cos(t), 12.4 + .9 * math.sin(t), -.5), .16, .22, 'concrete', BARE)
    for s, hs in ((-1, (9.5, 12.5, 7.2, 5.4)), (1, (7.4, 4.8, 9.2, 11.0))):      # square feet of the towers
        c = (s * 10.9, Y + 3.2); p = [(c[0] - 3.7, c[1] - 3.7), (c[0] + 3.7, c[1] - 3.7), (c[0] + 3.7, c[1] + 3.7), (c[0] - 3.7, c[1] + 3.7)]
        for i in range(4):
            g, l = wall(p[i], p[(i + 1) % 4]); l -= 1.6 * (i % 2); a, b = hs[i], hs[(i + 1) % 4]; hole = [arch(1.9, 2.6, 0, .03 if i in (0, 2) else 1.4, n)] if min(a, b) > 4.6 else []; stand(B, g.move(z=-.4), torn(l, [(-l / 2, a), (0, (a + b) / 2 - .4), (l / 2, b)], 20 + i + s, step, .35), .8, CREAM, hole, 'plaster')
            if B.fine(.3):
                [B.box(g, x - .45, x + .45, 0, min(a, b) * .8, 0, .28, 'plaster', ROSE) for x in (-l / 2 + .5, l / 2 - .5)]
        B.prism([(x * .97 + c[0] * .03, y * .97 + c[1] * .03) for x, y in p], 0, .06, 'concrete', OLD)
        heap(B, c, 3.2, 3.2, 1.8, 70, 7 + s, color=OLD, bars=30)
    for k in range(24):      # steps down to the street, which lies lower than the floor
        B.prism([(-3.4, Y - .7 - .36 * (k + 1)), (3.4, Y - .7 - .36 * (k + 1)), (3.4, Y - .7 - .36 * k), (-3.4, Y - .7 - .36 * k)], -9.9, .03 - .3 * k if k else .03, 'concrete', BARE)
    B.prism([(-3.4, Y - .7), (3.4, Y - .7), (3.4, Y), (-3.4, Y)], -9.9, .04, 'concrete', BARE)
    # Long walls, windows open to the sky; the transept's arms; the round apse.
    way = [((14.2, Y + 7), (14.2, 11), (7.5, 5.2, 8.4, 6.2)), ((14.2, 11), (22.8, 11), (6.2, 7.5, 9.0)), ((22.8, 11), (22.8, 27), (9.0, 14.2, 13.0, 8.2)), ((22.8, 27), (13.2, 27), (8.2, 5.0, 6.0)),
           ((-13.2, 27), (-22.8, 27), (6.2, 4.4, 7.4)), ((-22.8, 27), (-22.8, 11), (7.4, 12.0, 15.2, 9.4)), ((-22.8, 11), (-14.2, 11), (9.4, 6.0, 7.0)), ((-14.2, 11), (-14.2, Y + 7), (7.0, 8.6, 4.2, 7.8))]
    for k, (a, b, h) in enumerate(way):
        g, l = wall(a, b); l -= 1.4 * (k % 2); xs = np.linspace(-l / 2, l / 2, len(h)); m = max(1, int(l / 5.6)); holes = []
        for j in range(m):
            x = -l / 2 + (j + .5) * l / m; t = np.interp([x - 1.1, x, x + 1.1], xs, h).min()
            if t > 5.6:
                holes.append(arch(1.7, min(t - 3.4, 2.7), x, 1.5, n))
        if k in (2, 5):
            holes = [arc(2.3, 0, 2 * math.pi, B.round(24, 8), 0 if k == 2 else .4, 8.4)[:-1], arch(2.4, 2.4, 0, .05, n)]
        stand(B, g.move(z=-.35), torn(l, list(zip(xs, h)), 40 + k, step, .4), .7, CREAM, holes, 'plaster')
        if B.fine(.4):
            for j in range(m + 1):
                x = -l / 2 + j * l / m; t = np.interp(x, xs, h) * .82; B.box(g, max(x - .4, -l / 2 + .02), min(x + .4, l / 2 - .02), 0, t, 0, .45, 'plaster', ROSE)
    e = [(13.2 * math.cos(t), 27 + 11.4 * math.sin(t)) for t in np.linspace(0, math.pi, B.round(11, 6))]
    for k, (a, b) in enumerate(zip(e, e[1:])):
        g, l = wall(a, b); h = 5.2 + 3.4 * abs(math.sin(k * 1.3)); stand(B, g.move(z=-.35), torn(l, [(-l / 2, h), (l / 2, 5.2 + 3.4 * abs(math.sin(k * 1.3 + 1.3)))], 60 + k, step, .3), .7, CREAM, [arch(1.3, 1.6, 0, 1.6, n)], 'plaster')
    r = np.random.default_rng(3)
    for s in (-1, 1):      # pillars of the nave, most broken off
        for k in range(9):
            y = Y + 9 + k * 5.4; h = (9.2, 3.1, 1.4, 6.8, 9.4, .9, 4.6, 8.2, 2.2)[(k * (2 if s > 0 else 1) + (3 if s > 0 else 0)) % 9]; x = s * 6.6
            B.prism([(x - .75, y - .75), (x + .75, y - .75), (x + .75, y + .75), (x - .75, y + .75)], 0, .6, 'concrete', BARE); B.lathe((x, y), [(.5, .6), (.48, h), (0, h + .12)], B.round(16, 6), 'plaster', CREAM, smooth=B.fine(.4))
            if h > 8:
                B.prism([(x - .8, y - .8), (x + .8, y - .8), (x + .8, y + .8), (x - .8, y + .8)], h - .1, h + .5, 'plaster', ROSE)
            elif B.fine(.1):      # the bars stand out of the break
                for t in np.arange(6) * 1.05:
                    q = np.array([x + .36 * math.cos(t), y + .36 * math.sin(t), h]); B.tube([q, q + (0, 0, .5), q + (r.normal(0, .3), r.normal(0, .3), r.uniform(.8, 1.3))], .014, 4, 'iron', srgb('#6b4a37'))
    for k in range(7):
        heap(B, (r.uniform(-11, 11), Y + 10 + k * 7), r.uniform(1.4, 3), r.uniform(1.2, 2.4), r.uniform(.4, 1.1), 40, 100 + k, color=OLD, bars=10)
    B.prism([(-13.8, Y + 1), (13.8, Y + 1), (13.8, 27), (-13.8, 27)], 0, .08, 'concrete', srgb('#8b8579'))
