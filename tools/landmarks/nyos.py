"""The raft on Lake Nyos that holds the head of the pipe: water with gas from a depth of 203 m comes up by itself since January 2001. The pipe is 14 cm wide, the first jet rose some 48 m. The frame, the drums, the
rails and the size of the raft are by eye. The water of a lake lies half a metre over its ground, so the model stands so much higher; north of the model has no meaning."""
import math

import numpy as np

from kit import srgb

STEEL, DRUM, PLANK, PIPE = srgb('#8d9190'), (srgb('#2f5f93'), srgb('#335f8a'), srgb('#7d3b2c')), srgb('#8a7c66'), srgb('#2b2c2e')


def build(B):
    B.foot = .0; B.shift = (0, 0, .55); r = np.random.default_rng(2); W = 3.0; n = B.round(20, 6)
    for x in (-2.35, 2.35):      # drums under the two long sides, two under each end
        for y in np.arange(-2.4, 2.5, .96):
            c = DRUM[int(r.integers(3))]; q = [(x, y - .44, -.03), (x, y - .43, -.03), (x, y + .43, -.03), (x, y + .44, -.03)]; B.tube(q, [.01, .29, .29, .01], n, 'paint', c)
            if B.fine(.1):
                for d in (-.15, .15):
                    B.tube([(x, y + d - .015, -.03), (x, y + d + .015, -.03)], .302, n, 'paint', np.array(c) * .85)
    for x in (-2.35, -1., 1., 2.35):
        B.beam((x, -W, .3), (x, W, .3), .1, .1, 'iron', STEEL)
    for y in (-W, -1., 1., W):
        B.beam((-2.65, y, .4), (2.65, y, .4), .1, .1, 'iron', STEEL)
    y = -W
    while y < W - .05:      # the deck leaves a well for the pipe
        w = .19; t = np.array(PLANK) * r.uniform(.75, 1.15)
        for a, b in (((-2.6, -.55), (.55, 2.6)) if abs(y + w / 2) < .6 else ((-2.6, 2.6),)):
            B.beam((a + r.uniform(0, .05), y + w / 2, .475), (b - r.uniform(0, .05), y + w / 2, .475), w - .015, .04, 'wood', t)
        y += w if B.fine(.1) else .75
    for x, y in [(x, y) for x in (-2.5, 0, 2.5) for y in (-2.9, 2.9)] + [(-2.5, 0), (2.5, 0)]:
        B.beam((x, y, .45), (x, y, 1.5), .05, .05, 'iron', STEEL)
    for z in (.98, 1.5):
        for a, b in (((-2.5, -2.9), (2.5, -2.9)), ((2.5, -2.9), (2.5, 2.9)), ((-2.5, 2.9), (-2.5, -2.9))):
            B.tube([(*a, z), (*b, z)], .025, B.round(8, 4), 'iron', STEEL)
    B.tube([(0, 0, -1.2), (0, 0, 1.35)], .07, B.round(16, 6), 'paint', PIPE); B.lathe((0, 0), [(.07, 1.02), (.15, 1.02), (.15, 1.07), (.07, 1.07)], B.round(16, 6), 'iron', STEEL)
    for a in np.arange(4) * math.pi / 2 + .78:
        B.beam((.09 * math.cos(a), .09 * math.sin(a), 1.02), (.95 * math.cos(a), .95 * math.sin(a), .45), .05, .05, 'iron', STEEL)
    B.beam((1.5, 1.7, .5), (2.2, 1.7, .5), .5, .02, 'paint', STEEL); B.beam((1.55, 1.75, .78), (2.15, 1.75, .78), .4, .5, 'paint', srgb('#c9ccc8')); B.beam((1.85, 1.75, 1.0), (1.85, 1.75, 2.3), .04, .04, 'iron', STEEL)      # the box of the instruments
    if B.fine(.05):
        for s in (-1, 1):
            B.tube([(s * 2.6, -W, .35), (s * 3.4, -W - .8, .1), (s * 4.6, -W - 2., -.6)], .014, 5, 'wood', srgb('#b9ad8f'))
