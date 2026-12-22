"""What stands on Red Square itself: posts and chains along the walk of GUM, cast-iron lanterns by the Historical Museum. Metres east and north of 55.7537 37.6199."""
import math

import numpy as np

from kit import ring, srgb
from necropolis import chain

IRON, PANE = srgb('#1d2022'), srgb('#d8d2bd')
AT = (20., 70.)


def at(s, v):
    """Along the square to the south-east and across it to GUM, as in examples/planet/places/RedSquare.h."""
    return (.7526 * s + .6585 * v, -.6585 * s + .7526 * v)


def lantern(B, x, y, turn):
    """A fluted post with a leafy foot and two four-sided lanterns on a scrolled arm, five metres high."""
    n = B.round(16, 5); B.lathe((x, y), [(.34, 0), (.34, .12), (.27, .16), (.25, .5), (.29, .56), (.19, .66), (.15, .9), (.17, .95), (.105, 1.05), (.085, 2.4), (.12, 2.44), (.12, 2.52), (.075, 2.58), (.06, 3.85), (.11, 3.9), (.11, 4.0), (.04, 4.1), (.03, 4.75), (.07, 4.82), (0, 4.95)], n, 'iron', IRON)
    c, s = math.cos(turn), math.sin(turn)
    for d in (-1, 1):
        q = lambda u, z: (x + c * u * d, y + s * u * d, z)
        if B.fine(.05):
            B.tube([q(.05, 3.55), q(.22, 3.42), q(.42, 3.5), q(.55, 3.72), q(.55, 3.95)], .028, 6, 'iron', IRON); B.tube([q(.05, 3.95), q(.3, 3.98), q(.55, 3.95)], .024, 6, 'iron', IRON); B.tube([q(.30 + .10 * math.cos(a) * (1 - k * .05), 3.72 + .10 * math.sin(a) * (1 - k * .05)) for k, a in enumerate(np.linspace(0, 8, 14))], .014, 5, 'iron', IRON)
        else:
            B.beam(q(0, 3.9), q(.55, 3.9), .06, .06, 'iron', IRON)
        a = q(.55, 0)[:2]; r = lambda w: ring(4, w * .7071, turn + math.pi / 4, a); lo, hi = r(.26), r(.44)
        B.quad(*[(*v, 3.94) for v in r(.28)[::-1]], 'iron', IRON)
        for i in range(4):
            j = (i + 1) % 4; B.quad((*lo[i], 4.02), (*lo[j], 4.02), (*hi[j], 4.56), (*hi[i], 4.56), 'paint', PANE, gloss=0.)
            B.beam((*lo[i], 4.0), (*hi[i], 4.58), .03, .03, 'iron', IRON) if B.fine(.05) else None
        B.moulding(r(.26), [(.02, 3.94), (.03, 4.02), (0, 4.03)], 'iron', IRON); B.moulding(r(.44), [(.0, 4.55), (.05, 4.57), (.05, 4.62), (-.12, 4.76), (-.15, 4.84), (-.2, 4.88)], 'iron', IRON); B.lathe(a, [(.05, 4.86), (.05, 4.92), (.02, 4.96), (.03, 5.0), (0, 5.05)], 6, 'iron', IRON)


def build(B):
    B.shift = (-AT[0], -AT[1], 0.); B.foot = 1.
    if B.detail < 3:
        for a, b in ((-124., -8.), (1., 116.)):      # open before the middle gate of GUM
            chain(B, [at(a, 85.6), at(b, 85.6)], 3.1, .9, IRON)
    for k in range(5):      # before the front of the Museum
        t = k / 4; lantern(B, -108. + 28. * t, 122.5 + 30. * t - 6.5, .82)
    for q in ((-58., 160.), (-36., 176.)):
        lantern(B, *q, .1)
