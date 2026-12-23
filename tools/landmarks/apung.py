"""PLTD Apung 1 in Banda Aceh: a floating power station of 2600 tons that the wave of 26 December 2004 carried kilometres inland; it lies where it stopped and is a museum.
Plan (63 m by 20) from the map, black hull, white windowless engine house and a stack at one end by descriptions; heights and small parts by eye."""
import math

import numpy as np

from kit import Frame, srgb, wall
from facade import many

HULL, RED, WHITE, GREY, RAIL = srgb('#23262a'), srgb('#6d342b'), srgb('#c9ccc8'), srgb('#8d9290'), srgb('#b7b9b2')
W, L, H = 19.7, 63.2, 5.6


def rail(B, a, b, z, posts=1.6, h=1.05):
    a, b = np.asarray(a, float), np.asarray(b, float); l = np.linalg.norm(b - a)
    if not B.fine(.2):
        return
    for t in np.linspace(0, 1, max(2, round(l / posts) + 1)):
        p = a + (b - a) * t; B.beam((*p, z), (*p, z + h), .05, .05, 'iron', RAIL)
    for k in (.35, .7, 1.05):
        B.tube([(*a, z + k), (*b, z + k)], .022, 5, 'iron', RAIL)


def build(B):
    # The hull: a box with raked ends, a red belly, plates and a rubbing strake.
    w, l = W / 2, L / 2; rake = 4.2; low = [(-w, -l + rake), (w, -l + rake), (w, l - rake), (-w, l - rake)]; mid = [(-w, -l + 1.2), (w, -l + 1.2), (w, l - 1.2), (-w, l - 1.2)]; top = [(-w, -l), (w, -l), (w, l), (-w, l)]
    for a, za, b, zb, c in ((low, 0, mid, 1.9, RED), (mid, 1.9, top, H, HULL)):
        for i in range(4):
            j = (i + 1) % 4; q, p = np.linalg.norm(np.subtract(a[j], a[i])), np.linalg.norm(np.subtract(b[j], b[i])); B.quad((*a[i], za), (*a[j], za), (*b[j], zb), (*b[i], zb), 'cast', c, [(-q / 2, za), (q / 2, za), (p / 2, zb), (-p / 2, zb)])
    B.face(Frame((0, 0, H), (1, 0, 0), (0, 1, 0)), top, (), 0, 'cast', srgb('#5b605f'))
    for z in (2.6, 5.35):
        for i in (1, 3):
            f, m = wall(top[i], top[(i + 1) % 4], 0); B.box(f, -m / 2 + 1, m / 2 - 1, z, z + .22, 0, .16, 'cast', HULL)
    if B.fine(.2):
        for i in (1, 3):
            f, m = wall(top[i], top[(i + 1) % 4], 0)
            for x in np.arange(-m / 2 + 4, m / 2 - 3, 3.05):
                B.box(f, x, x + .05, 1.9, H, 0, .025, 'cast', np.array(HULL) * .9)
            for x in np.arange(-m / 2 + 6, m / 2 - 3, 9.):
                B.lathe(f(x, 0, .12)[:2], [(.42, 2.95), (.42, 3.75), (0, 3.75)], B.round(10, 5), 'iron', srgb('#26241f'))
    # The engine house of ribbed sheet, louvres low on it, a lower house at the bow with the stairs on its roof.
    for x0, x1, y0, y1, z1 in ((-7.4, 7.4, -20, 21, H + 8.6), (-6.2, 6.2, 21, 27, H + 5.2), (-5, 5, -26, -20, H + 5.6)):
        p = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; B.prism(p, H, z1, 'paint', WHITE); B.moulding(p, [(0, z1 - .35), (.18, z1 - .3), (.18, z1 + .05), (0, z1 + .12)], 'paint', GREY)
        for i in range(4):
            f, m = wall(p[i], p[(i + 1) % 4], H)
            if B.fine(.25):
                for x in np.arange(-m / 2 + .4, m / 2 - .3, .8):
                    B.box(f, x, x + .12, .15, z1 - H - .4, 0, .06, 'paint', WHITE)
            if B.fine(.5) and m > 8:
                for x in np.arange(-m / 2 + 2.4, m / 2 - 3, 6.4):
                    B.box(f, x, x + 3., 1., 3.2, 0, .1, 'paint', GREY)
                    if B.fine(.1):
                        for y in np.arange(1.1, 3.1, .22):
                            B.box(f, x + .08, x + 2.92, y, y + .07, .1, .17, 'paint', srgb('#5f6566'))
    for x, y in ((-3.4, -15), (3.4, -15), (-3.4, -10.5), (3.4, -10.5)):      # stacks
        B.lathe((x, y), [(.95, 0), (.95, 5.2), (1.08, 5.3), (1.08, 5.7), (.8, 5.75), (.75, 5.0)], B.round(18, 6), 'iron', srgb('#6f6a62'), z=H + 8.6)
    for y in (-2, 6, 14):
        B.prism([(-2.6, y - 1.7), (2.6, y - 1.7), (2.6, y + 1.7), (-2.6, y + 1.7)], H + 8.6, H + 10.1, 'paint', GREY)
    e = .15
    for a, b in (((-w + e, -l + e), (w - e, -l + e)), ((w - e, -l + e), (w - e, l - e)), ((w - e, l - e), (-w + e, l - e)), ((-w + e, l - e), (-w + e, -l + e))):
        rail(B, a, b, H)
    for a, b in (((-7.2, -19.8), (7.2, -19.8)), ((7.2, -19.8), (7.2, 20.8)), ((7.2, 20.8), (-7.2, 20.8)), ((-7.2, 20.8), (-7.2, -19.8))):
        rail(B, a, b, H + 8.7)
    # The visitors' ramp up the side, and what was built round the ship.
    x = w + 1.5; n = 24; y0, y1 = -24., -6.
    B.quad((x - .9, y0, .05), (x + .9, y0, .05), (x + .9, y1, H), (x - .9, y1, H), 'cast', srgb('#777b78')); B.quad((x + .9, y0, .03), (x - .9, y0, .03), (x - .9, y1, H - .15), (x + .9, y1, H - .15), 'cast', GREY)
    B.prism([(w, y1), (x + .9, y1), (x + .9, y1 + 2), (w, y1 + 2)], H - .15, H, 'cast', GREY)
    for s in (-.9, .9):
        if B.fine(.2):
            for t in np.linspace(0, 1, 13):
                q = (x + s, y0 + (y1 - y0) * t, H * t); B.beam(q, (q[0], q[1], q[2] + 1.05), .05, .05, 'iron', RAIL)
            for k in (.5, 1.05):
                B.tube([(x + s, y0, k), (x + s, y1, H + k)], .025, 5, 'iron', RAIL)
    for t in (.35, .7, 1.):
        for s in (-.8, .8):
            B.beam((x + s, y0 + (y1 - y0) * t, 0), (x + s, y0 + (y1 - y0) * t, H * t - .1), .14, .14, 'iron', GREY)
    for i in range(4):      # a paved walk
        f = [(-w - 5, -l - 5), (w + 5, -l - 5), (w + 5, l + 5), (-w - 5, l + 5)]; g = [(-w - 2.4, -l - 2.4), (w + 2.4, -l - 2.4), (w + 2.4, l + 2.4), (-w - 2.4, l + 2.4)]; j = (i + 1) % 4; B.quad((*f[i], .06), (*f[j], .06), (*g[j], .06), (*g[i], .06), 'concrete', srgb('#9a8f82'))
