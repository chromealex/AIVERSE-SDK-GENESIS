"""The place where the control car of the Hindenburg came down: a patch of ground inside a yellow chain, a bronze plate of 1987 and a small airship on a pole.

By descriptions (hmdb.org 4628, dark-tourism.com, unearththevoyage.com): the outline follows the car, the plate lies in the ground, the cut-out stands on a pole beside it and
points at it. No size is published; the sizes here are drawn, the outline as long as the car, 9 m. y runs as the airship flew.
"""
import math

import numpy as np

from hindenburg import RINGS, radius
from kit import Frame, srgb

YELLOW, GRAVEL, BRONZE, WHITE, STEEL = (srgb(h) for h in ('#d9a71f', '#8d8779', '#6a4a2a', '#dcdcd6', '#8b8f90'))


def outline(k=1., n=40):
    a = np.linspace(0, 2 * math.pi, n + 1)[:-1]; return [(math.copysign(abs(math.cos(t)) ** .7, math.cos(t)) * 1.9 * k, math.copysign(abs(math.sin(t)) ** .85, math.sin(t)) * (4.6 + 1.9 * (k - 1)) ) for t in a]


def chain(B, a, b, sag=.0, link=.16):
    a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; l = float(np.linalg.norm(d)); n = max(1, round(l / link)); x = d / l
    if not B.fine(.03):
        B.beam(a, b, .06, .05, 'paint', YELLOW); return
    for i in range(n):
        c = a + d * (i + .5) / n; u = np.array([-x[1], x[0], 0]) if i % 2 else np.array([0, 0, 1.]); t = np.linspace(0, 2 * math.pi, 13); B.tube([c + x * math.cos(q) * link * .66 + u * math.sin(q) * .05 + (0, 0, .05) for q in t], .016, 6, 'paint', YELLOW)


def build(B):
    up = Frame((0, 0, .03), (1, 0, 0), (0, 1, 0)); o = outline(); B.face(up, outline(1.06), (), 0, 'concrete', GRAVEL)
    B.sides(Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)), outline(1.06), 0, .03, 'concrete', GRAVEL)
    m = 12; ring = [np.array([*o[int(i * len(o) / m)], .03]) for i in range(m)]
    for a, b in zip(ring, ring[1:] + ring[:1]):
        chain(B, a, b)
    # The plate on its slab.
    B.box(up, -.55, .55, -.42, .42, 0, .10, 'ashlar', srgb('#a39d92')); B.box(up, -.42, .42, -.31, .31, .10, .125, 'copper', BRONZE)
    if B.fine(.02):
        for i, w in enumerate((.5, .62, .56, .6, .44, .3)):          # lines of raised letters, not legible: the text is told on the card
            for j in range(int(w / .035)):
                x = -w / 2 + j * .035; B.box(up, x, x + .022, .19 - i * .075, .215 - i * .075, .125, .129, 'copper', srgb('#b08a4e'))
    # The airship on its pole, nose towards the plate.
    at = np.array([5.6, 3.4]); B.lathe(at, [(.28, 0), (.28, .12), (.06, .14)], B.round(16, 6), 'concrete', GRAVEL); B.tube([(*at, .1), (*at, 3.5)], .042, B.round(12, 5), 'iron', STEEL)
    f = np.array([-at[0], -at[1], 0]); f /= np.linalg.norm(f); s = np.linspace(.5, 246, 22 if B.detail < 2 else 8); k = 2.44 / 245; top = [((v - 123) * k, radius(v) * k) for v in s]; p = top[::-1] + [(x, -y) for x, y in top]
    fins = [[(-1.02, .05), (-1.02, .215), (-.74, .235), (-.62, .13)], [(-.62, -.13), (-.74, -.225), (-1.02, -.2), (-1.02, -.05)]]; w = np.array([0, 0, 1.])
    for d in (1, -1):
        g = Frame((*at, 3.72), f * d, w); q = lambda l: [(x * d, y) for x, y in l]; a = lambda l: l if sum(u[0] * v[1] - v[0] * u[1] for u, v in zip(l, l[1:] + l[:1])) > 0 else l[::-1]
        for l in [p] + fins + [[(.78, -.2), (.93, -.2), (.93, -.14), (.78, -.14)]]:
            B.slab(g, a(q(l)), 0, .012, 'paint', WHITE)
