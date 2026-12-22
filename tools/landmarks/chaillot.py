"""The Palais de Chaillot, 1937, by Carlu, Boileau and Azéma: two pavilions and two curved wings round a terrace. The western wing is in the map; the eastern one is missing there and is its
mirror here, as it was built. Heights and the pattern of the walls after photographs. x to the Eiffel Tower, y = 0 is the axis."""
import math

import numpy as np

from facade import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

STONE, PALE, ROOF, BRONZE, GOLD = srgb('#cdbf9f'), srgb('#d8ccb0'), srgb('#8b8c88'), srgb('#4e4437'), srgb('#c99b3f')
HEAD = [(-77.9, -62.6), (-71.9, -62.7), (-71.9, -69.8), (-27.5, -69.6), (-27.5, -62.4), (-21.7, -62.4), (-21.7, -58.7), (-19.5, -58.7), (-19.5, -56.4), (-22.4, -53.2), (-23.6, -49.), (-22.9, -44.8), (-19.5, -40.5), (-19.5, -38.3), (-21.7, -38.2), (-21.6, -34.5), (-27.4, -34.5), (-27.4, -27.2), (-72.2, -27.3), (-72., -34.5), (-77.9, -34.6)]
OUTER = [(-56.8, -69.7), (-53., -107.2), (-47.6, -132.6), (-37.9, -156.4), (-32.8, -166.3), (-24.4, -179.), (-18.9, -185.2), (-8.9, -193.7), (3.5, -200.6), (17.5, -204.9)]
INNER = [(22.3, -176.7), (14.4, -174.2), (9., -171.5), (4., -167.7), (-1.7, -161.9), (-8.4, -151.9), (-14.4, -139.7), (-20.7, -123.7), (-24.6, -107.6), (-28.4, -69.7)]
TAIL = [(17.6, -210.1), (25.4, -210.), (25.4, -212.1), (51.5, -212.2), (52.3, -207.5), (52.3, -190.6), (51.4, -186.), (46.7, -186.), (46.7, -178.5), (17.6, -177.)]


def smooth(p, step):
    """More corners along a curve, so that it is round."""
    p = np.asarray(p, float); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(p, axis=0).T))]); n = max(2, int(round(s[-1] / step))); t = np.linspace(0, s[-1], n + 1); k = np.exp(-.5 * (np.arange(-20, 21) / 9.) ** 2); k /= k.sum(); u = np.linspace(0, s[-1], 400); q = [np.convolve(np.pad(np.interp(u, s, p[:, i]), 20, 'reflect', reflect_type='odd'), k, 'valid') for i in (0, 1)]; return [tuple(v) for v in np.stack([np.interp(t, u, q[0]), np.interp(t, u, q[1])], 1)]


def tall(B, f, l, high, n, w, y0, y1):
    """Piers and windows as high as the wall, bronze between the floors."""
    s = l / n; holes = []
    for k in range(n):
        x = -l / 2 + (k + .5) * s; o = rect(w, y1 - y0, x, y0); holes.append(o); B.sides(f, o, -.9, 0, 'ashlar', PALE, True); B.face(f, o, (), -.9, 'glass', PANE)
        if B.fine(.3):
            for y in np.arange(y0 + 2., y1 - .5, 2.):
                B.box(f, x - w / 2, x + w / 2, y - .06, y + .06, -.9, -.78, 'iron', BRONZE)
            for u in (-.25, 0, .25):
                B.box(f, x + u * w - .05, x + u * w + .05, y0, y1, -.9, -.76, 'iron', BRONZE)
            for y in (y0 + (y1 - y0) * .36,):
                B.box(f, x - w / 2, x + w / 2, y - .6, y + .6, -.9, -.7, 'iron', BRONZE)
    B.face(f, rect(l, high), holes, 0, 'ashlar', STONE)


def plain(B, f, l, high, base=True):
    n = int(l / 4.4) if l > 8 else 0; holes = []
    for k in range(n):
        for y, h in ((3., 3.4), (9., 3.4), (15., 3.4)):
            if y + h < high - 3:
                x = -l / 2 + (k + .5) * l / n; o = rect(1.5, h, x, y); holes.append(o); B.sides(f, o, -.4, 0, 'ashlar', PALE, True); B.face(f, o, (), -.4, 'glass', PANE)
                if B.fine(.12):
                    B.box(f, x - .04, x + .04, y, y + h, -.4, -.32, 'iron', BRONZE); B.box(f, x - .75, x + .75, y + h * .6, y + h * .6 + .07, -.4, -.32, 'iron', BRONZE)
    B.face(f, rect(l, high), holes, 0, 'ashlar', STONE)


def block(B, p, high, front=(), attic=3.):
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b)
        if i in front:
            tall(B, f, l, high, max(3, int(round(l / 5.45))), 3.3, 3.2, high - 5.)
            if B.fine(.3) and l > 30:      # Valéry's words in gold are not copied: a row of strokes stands for them
                r = np.random.default_rng(5); x = -l * .36
                while x < l * .36:
                    w = r.uniform(.25, .5); B.box(f, x, x + w, high - 2.9, high - 2.1, 0, .05, 'gold', GOLD); x += w + (.9 if r.random() < .18 else .18)
        else:
            plain(B, f, l, high)
    B.moulding(p, [(0, high - 1.), (.3, high - .8), (.3, high - .4), (.55, high - .2), (.55, high), (-.4, high), (-.4, high - .8)], 'ashlar', PALE); B.face(Frame((0, 0, high - .8), (1, 0, 0), (0, 1, 0)), p, (), 0, 'concrete', ROOF)


def wing(B, s):
    m = (lambda p: p) if s > 0 else (lambda p: [(x, -y) for x, y in p][::-1]); step = 5.2 if B.detail < 3 else 12.; high = 22.
    outer, inner = smooth(OUTER, step), smooth(INNER, step)
    for path, show in ((outer, False), (inner, True)):      # both run so that the building is on their left
        q = m(path)
        for a, b in zip(q, q[1:]):
            f, l = wall(a, b); w = l * .5
            if show:
                tall(B, f, l, high, 1, l * .56, 4.4, high - 4.2)
                if B.fine(.5):
                    B.box(f, -l / 2 - .45, -l / 2 + .45, 0, high - 3., 0, .7, 'ashlar', PALE)
            else:
                plain(B, f, max(l, 8.1) if False else l, high); o = rect(l * .3, 10., 0, 5.); B.face(f, o, (), .03, 'glass', PANE)
            B.box(f, -l / 2 - .05, l / 2 + .05, high - 1.2, high - .3, 0, .4, 'ashlar', PALE); B.box(f, -l / 2 - .05, l / 2 + .05, high - .3, high + .5, -.5, .15, 'ashlar', PALE, True)
    ring_ = m(outer + inner); B.face(Frame((0, 0, high), (1, 0, 0), (0, 1, 0)), ring_, (), 0, 'concrete', ROOF)
    head, tail = m(HEAD), m(TAIL); find = lambda p, a, b: [i for i in range(len(p)) if math.dist(p[i], p[(i + 1) % len(p)]) > a and b(p[i], p[(i + 1) % len(p)])]
    block(B, head, 28., find(head, 40, lambda u, v: abs(u[1]) < 30 and abs(v[1]) < 30)); block(B, tail, 26., find(tail, 15, lambda u, v: abs(u[0] - v[0]) < 3 and u[0] > 50))
    # An attic set back over the pavilion.
    a = m([(-68., -64.), (-32., -64.), (-32., -33.), (-68., -33.)]); B.prism(a, 27.2, 30., 'ashlar', PALE); B.moulding(a, [(0, 29.6), (.4, 29.8), (.4, 30.1), (0, 30.2)], 'ashlar', PALE)
    if B.fine(.5):      # Apollo and Hercules by the terrace: figures 7 m high, only their mass
        x, y = -22., -30. * s; B.prism([(x - 2, y - 2), (x + 2, y - 2), (x + 2, y + 2), (x - 2, y + 2)], 0, 3., 'ashlar', PALE); B.tube([(x, y, 3.), (x + .2, y, 5.), (x, y, 6.6), (x + .1, y, 8.2), (x, y, 8.8)], [.6, .75, .95, .8, .3], B.round(14, 6), 'copper', srgb('#6f5a35')); B.globe((x + .1, y, 9.2), .45, B.round(12, 6), 'copper', srgb('#6f5a35')); B.tube([(x, y - .8, 8.1), (x + .9, y - 1.4, 7.2), (x + 1.6, y - .8, 8.)], .24, 7, 'copper', srgb('#6f5a35')); B.tube([(x, y + .8, 8.1), (x - .4, y + 1.6, 9.2), (x + .3, y + 1.9, 10.2)], .24, 7, 'copper', srgb('#6f5a35'))


def build(B):
    B.foot = 12.      # the hill falls towards the river
    wing(B, 1); wing(B, -1)
