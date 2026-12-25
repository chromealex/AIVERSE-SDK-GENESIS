"""The hospital of Armero, Colombia: the lahar of 13 November 1985 filled its ground floor, the upper one stands on the mud (USGS, G. Mayberry; guide of the Colombian survey). The outline, 17 by 63 m, is the
wall on the map beside the main road; windows, rooms and damage are by eye. North of the model runs along the road."""
import numpy as np

from kit import Frame, rect, srgb, wall
from ruin import heap, stand, torn

PALE, BARE, DAMP, MUD = srgb('#a39d8a'), srgb('#7f7a70'), srgb('#5e6350'), srgb('#7a6a55')


def build(B):
    r = np.random.default_rng(1); X, Y, H = 8.6, 31.6, 2.75; step = .6 if B.fine(.3) else 2.; fine = B.fine(.35)
    def side(a, b, seed, low=(), doors=()):
        f, l = wall(a, b); m = int(l / 3.5); xs = [-l / 2 + (j + .5) * l / m for j in range(m)]; tops = [(-l / 2, H)]
        for j, x in enumerate(xs):
            tops.append((x, H if j not in low else r.uniform(.7, 1.6)))
        tops.append((l / 2, H)); holes = [rect(1.0, 2.05, x, .05) if j in doors else rect(2.3, 1.25, x, .75) for j, x in enumerate(xs) if j not in low and j - 1 not in low and j + 1 not in low]
        stand(B, f, torn(l, tops, seed, step, .02), .2, PALE if seed % 2 else np.array(PALE) * .9, holes if fine else [], 'plaster')
        if B.fine(.1):      # what is left of the frames
            for j, x in enumerate(xs):
                if j not in low and r.random() < .45:
                    for u in (-1.12, 0, 1.12):
                        if r.random() < .7:
                            B.box(f, x + u - .025, x + u + .025, .75, 2.0, -.03, .03, 'iron', srgb('#5b4334'), True)
        for j in range(m + 1):      # pillars of the frame
            x = -l / 2 + j * l / m; B.box(f, x - .17, x + .17, 0, H if j not in low else 1.9, -.2, .2, 'concrete', BARE, True)
    side((X, -Y), (X, Y), 1, (4, 5), (9,)); side((-X, Y), (-X, -Y), 2, (11, 12, 13), (3, 7)); side((-X, -Y), (X, -Y), 3, (), (2,)); side((X, Y), (-X, Y), 4, (2,))
    # The passage in the middle and the rooms on both sides.
    for x, s in ((-1.3, 5), (1.3, 6)):
        f, l = wall((x, -Y + .3), (x, Y - .3)); holes = [rect(1.0, 2.05, -l / 2 + 2.6 + j * 5.15, .05) for j in range(12)]; stand(B, f, torn(l, [(-l / 2, H), (-6, H), (-4, 1.4), (5, 1.1), (7, H), (l / 2, H)], s, step, .02), .14, np.array(PALE) * .92, holes if fine else [], 'plaster')
    if B.fine(.2):
        for i, y in enumerate(np.arange(-Y + 5.2, Y - 3, 5.2)):
            for s in (-1, 1):
                h = H if r.random() < .75 else r.uniform(.6, 1.8); f, l = wall((s * 1.4, y), (s * 8.4, y)) if s > 0 else wall((-8.4, y), (-1.4, y)); stand(B, f, torn(l, [(-l / 2, h), (l / 2, h)], 20 + i, step, .03), .14, np.array(PALE) * r.uniform(.8, 1.02), (), 'plaster')
    B.prism([(-X + .1, -Y + .1), (X - .1, -Y + .1), (X - .1, Y - .1), (-X + .1, Y - .1)], 0, .04, 'rubble', MUD)
    # The roof slab: whole at both ends, fallen in the middle, stained.
    over = 1.05
    for y0, y1 in ((-Y - over, -9.), (7.4, Y + over)):
        k = 9 if fine else 3; e = np.linspace(-X - over, X + over, k); rag = lambda y, s: [(x, y + (r.normal(0, .55) if fine else 0)) for x in e][::s]
        ends = [(-X - over, y0), (X + over, y0)] if y0 < -Y else rag(y0, 1); back = rag(y1, -1) if y1 < 0 else [(X + over, y1), (-X - over, y1)]; q = ends + back; up = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)); holes = [[(-5 + y0 * .0, y0 + 9), (-3.4, y0 + 8.4), (-2.9, y0 + 10.4), (-4.6, y0 + 11)]] if fine else []
        B.slab(up, q, H, H + .2, 'concrete', DAMP, holes); B.face(Frame((0, 0, H), (-1, 0, 0), (0, 1, 0)), [(-x, y) for x, y in q[::-1]][::-1], [[(-x, y) for x, y in h] for h in holes], 0, 'concrete', BARE)
        if B.fine(.05):
            for x, y in (rag(y1, 1) if y1 < 0 else rag(y0, 1)):
                s = 1 if y1 < 0 else -1; B.tube([(x, y - s * .2, H + .1), (x + .05, y + s * .5, H + .06), (x + r.normal(0, .2), y + s * r.uniform(.7, 1.2), H - r.uniform(.1, .5))], .012, 4, 'iron', srgb('#6b4a37'))
    for k in range(4):      # plates of the fallen part lean on the walls
        y = -6.5 + k * 3.7; s = 1 if k % 2 else -1; f = Frame((s * 3.6, y, .9), (0, 1, 0), (s * .82, 0, .57)); B.box(f, -1.6, 1.6, -2.2, 2.2, -.1, .1, 'concrete', DAMP, True)
    for k in range(6):
        heap(B, (r.uniform(-7, 7), r.uniform(-7, 6)), r.uniform(1, 2.4), r.uniform(.9, 2), r.uniform(.3, .8), 30, 50 + k, 'rubble', BARE, bars=8)
    for k in range(7):
        heap(B, ((X + 1.6) * (1 if k % 2 else -1), r.uniform(-28, 28)), r.uniform(.8, 1.8), r.uniform(1, 2.6), r.uniform(.15, .45), 12, 70 + k, 'rubble', MUD)
