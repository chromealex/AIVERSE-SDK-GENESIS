"""Charlemagne and his men, bronze by the brothers Rochet (1878, set up 1882) on the square before Notre-Dame."""
import math

from gothic import *
from kit import grow, rect, srgb, wall

PLACE = dict(name='charlemagne', lat=48.8530165, lon=2.3499099, turn=0)
BRONZE, STAIN, PALE = srgb('#4d6b5c'), srgb('#3b4f45'), srgb('#b5ab96')
; MOUTH = (1.37, 1.10)


def build(B):
    # The plinth: two steps, a base, the block with panels, a cornice.
    r = lambda a, b: [(-a, -b), (a, -b), (a, b), (-a, b)]; S = 'ashlar'
    for a, b, z0, z1 in ((3.1, 2.35, -.6, .18), (2.75, 2.0, .18, .38), (2.45, 1.7, .38, 1.0), (2.1, 1.35, 1.0, 3.75), (2.15, 1.4, 3.75, 4.35)):
        B.prism(r(a, b), z0, z1, S, PALE)
    if B.fine(.3):
        B.moulding(r(2.45, 1.7), [(0, .9), (.06, .95), (.06, 1.05), (-.3, 1.3)], S, PALE); B.moulding(r(2.1, 1.35), [(0, 3.6), (.1, 3.7), (.12, 3.8), (.32, 3.95), (.32, 4.12), (.05, 4.2)], S, PALE)
        for s in (-1, 1):
            f, l = wall((-2.1 * s, 1.35 * -s), (2.1 * s, 1.35 * -s)); o = rect(3.7, 1.8, 0, 1.45); B.hood(f, [(x * 1.03, 2.35 + (y - 2.35) * 1.07) for x, y in o] + [(-1.85 * 1.03, 2.35 - .9 * 1.07)], o + [o[0]], 0, .05, S, PALE)
        for f, l in (wall((2.1, -1.35), (2.1, 1.35)), wall((-2.1, 1.35), (-2.1, -1.35))):
            o = rect(1.9, 1.8, 0, 1.45); B.hood(f, [(x * 1.06, 2.35 + (y - 2.35) * 1.07) for x, y in o] + [(-.95 * 1.06, 2.35 - .9 * 1.07)], o + [o[0]], 0, .05, S, PALE)
    B.prism(r(2.05, 1.3), 4.35, 4.52, 'copper', STAIN)
    k = 1.95; z = 4.52 + .06 * k; h = lambda x, y, u: (-.6 + x * k, y * k, z + u * k)      # places on the horse, in metres of a living one
    figure(B, 'horse', h(0, 0, 0), k, 0, BRONZE, 'copper')
    figure(B, 'rider', h(.06, 0, 1.36), 1.8, 0, BRONZE, 'copper')
    figure(B, 'leude0', (1.2, -1.0, 4.52), 1.7, 0, BRONZE, 'copper'); figure(B, 'leude1', (.8, 1.0, 4.52), 1.7, 0, BRONZE, 'copper')
    if B.fine(.06):      # the bridle
        for s in (-1, 1):
            B.tube([h(MOUTH[0] - .06, s * .07, MOUTH[1]), h(.95, s * .13, 1.36), h(.42, .06 + s * .04, 1.62)], .016, 5, 'copper', STAIN)
