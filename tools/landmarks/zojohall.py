"""The great hall of Zojo-ji in Tokyo (1974) and the smaller hall beside it. Plan from the map; heights, bays and the shape of the roofs by eye from photographs.
The front looks to -y. Behind the hall the roof of its lower rooms is flat."""
import numpy as np

from japan import *
from kit import grow, rect

WOOD, BOARD, WHITE, STONE, DARK, GOLD = srgb('#4d2f29'), srgb('#604338'), srgb('#d9d6cc'), srgb('#a9a8a2'), srgb('#1e1a18'), srgb('#d8a13a')


def pillars(B, k, hx, hy, z0, z1, n, r, blind, back=.12):
    """A side of a storey: pillars, beams, between them plaster or, where `blind` has the bay, doors of dark lattice."""
    c = [(-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)]; f, l = wall(c[k], c[(k + 1) % 4], z0); h = z1 - z0; s = l / n
    for i in range(n):
        x = -l / 2 + (i + .5) * s; door = i in blind; B.face(f, rect(s, h, x), (), -back, 'wood' if door else 'lime', DARK if door else WHITE)
        for y, t in ((.0, .3), (h * .62, .24), (h - .5, .5)):
            B.box(f, x - s / 2, x + s / 2, y, y + t, -back, .08, 'wood', WOOD)
        if door and B.fine(.16):
            for a in np.linspace(x - s / 2 + .5, x + s / 2 - .5, 5):
                B.box(f, a - .06, a + .06, .3, h * .62, -back, -back + .1, 'wood', WOOD)
            for a in np.arange(.6, h * .62, .42):
                B.fine(.05) and B.box(f, x - s / 2 + .4, x + s / 2 - .4, a, a + .05, -back, -back + .07, 'wood', BOARD)
        elif B.fine(.3):
            B.box(f, x - .09, x + .09, .3, h * .62, -back, .02, 'wood', WOOD)
    for i in range(n + 1):
        p = f(-l / 2 + i * s, 0, 0)
        if i < n:
            B.lathe(p[:2], [(r, 0), (r, h)], B.round(14, 5), 'wood', WOOD, z=z0)
    return f, l, h, s


def build(B):
    # The terrace, the hall on it.
    Z = 2.6; hx, hy = 18.6, 15.; B.prism(rect(2 * hx + 8, 2 * hy + 8, 0, -hy - 4), 0, Z, 'panel', STONE); B.prism([(-23, 19), (23, 19), (23, 31.5), (-23, 31.5)], 0, 7.4, 'lime', WHITE); B.moulding([(-23, 19), (23, 19), (23, 31.5), (-23, 31.5)], [(0, 7.4), (.4, 7.5), (.4, 8), (-.3, 8), (-.3, 7.4)], 'concrete', RIDGE)
    if B.fine(.16):
        for x in range(-20, 21, 4):
            f, _ = wall((x + 1.2, 31.5), (x - 1.2, 31.5)); B.box(f, -1, 1, 3., 5., 0, .06, 'glass', srgb('#3a464e')); B.box(f, -1.1, 1.1, 2.9, 3., 0, .16, 'concrete', RIDGE)
    n = 14; w = 15.
    for i in range(n):      # the broad steps
        y = -hy - 4 - .42 * (n - i); B.prism([(-w, y), (w, y), (w, -hy - 4), (-w, -hy - 4)], Z * i / n, Z * (i + 1) / n, 'panel', srgb('#b5b4ae'))
    for x in (-w - .25, w + .25, -5., 5.):
        for h in (.9, .55):
            p = [(x, -hy - 4 - .42 * n, .1 + h), (x, -hy - 4, Z + h), (x, -hy - 3, Z + h)]; B.tube(p, .035, B.round(10, 4), 'iron', srgb('#9a9c9c'))
        for i in range(0, n + 1, 3):
            y = -hy - 4 - .42 * (n - i); B.fine(.1) and B.tube([(x, y, Z * i / n - .1), (x, y, Z * i / n + .9)], .03, B.round(8, 4), 'iron', srgb('#9a9c9c'))
    top = 9.6
    for k in range(4):
        m = 7 if k % 2 == 0 else 6; f, l, h, s = pillars(B, k, hx, hy, Z, top, m, .42, (1, 2, 3, 4, 5) if k == 0 else ())
        for i in range(m + 1):
            B.fine(.45) and bracket(B, f, -l / 2 + i * s, h - .55, WOOD, 1.8, 3, 1.7)
    balcony(B, hx + 3.6, hy + 3.6, Z, WOOD, gaps=((0, -w, w),))
    Roof(25.6, 21.4, 9.9, 19.5, 8, 1.35).build(B, stop=9.6, inner=(hx, hy), wood=WOOD, board=BOARD, fill=WHITE)
    B.box(Frame((0, -hy - 1.9, 9.3), (1, 0, 0), (0, .25, .97)), -.8, .8, -1.5, .9, -.08, .08, 'wood', DARK, True); B.box(Frame((0, -hy - 1.99, 9.3), (1, 0, 0), (0, .25, .97)), -.55, .55, -1.25, .65, 0, .02, 'gold', GOLD)
    # The upper storey.
    ux, uy = 14.2, 10.2; z0, z1 = 13.6, 18.4
    for k in range(4):
        m = 7 if k % 2 == 0 else 5; f, l, h, s = pillars(B, k, ux, uy, z0, z1, m, .34, ())
        for i in range(m + 1):
            B.fine(.45) and bracket(B, f, -l / 2 + i * s, h - .75, WOOD, 1.7, 3, 1.6)
        if B.fine(.3):
            for i in range(m):
                B.box(f, -l / 2 + (i + .5) * s - .9, -l / 2 + (i + .5) * s + .9, h * .3, h * .56, -.1, -.06, 'wood', DARK)
    balcony(B, ux + 1.7, uy + 1.7, z0 + .55, WOOD); B.prism([(-ux - 1.8, -uy - 1.8), (ux + 1.8, -uy - 1.8), (ux + 1.8, uy + 1.8), (-ux - 1.8, uy + 1.8)], z0 + .3, z0 + .55, 'wood', WOOD)
    R = Roof(20.6, 16.4, 18.6, 27.6, 6.9, 1.5, 1.34); R.build(B, inner=(ux, uy), wood=WOOD, board=BOARD, fill=WHITE, end=GOLD)
    for s in (-1, 1):
        dolphin(B, s * (R.hx - R.gable - .8), R.ridge + .85, s, 1.35, 'gold', GOLD)
    # On the forecourt: the bronze burner for incense, two poles for flags.
    M = srgb('#5b5a45'); B.lathe((0, -33.5), [(1.15, 0), (1.15, .25), (.7, .32), (.6, .8), (1.05, 1.1), (1.2, 1.45), (1.15, 1.62), (1.25, 1.66), (1.25, 1.74), (1.05, 1.74), (.95, 1.5), (0, 1.5)], B.round(32, 8), 'copper', M)
    for x in (-19, 19):
        B.lathe((x, -52), [(.3, 0), (.3, .3), (.09, .34), (.05, 14.5), (.1, 14.52), (.1, 14.7), (0, 14.74)], B.round(12, 5), 'iron', srgb('#b9bbbb'))
    # The hall of the black Amida beside it, a single roof.
    B.shift = (0., 0., 0.); at = (46.2, 9.3); p0 = len(B.p); hx, hy = 13.4, 8.6
    B.prism(rect(2 * hx + 3, 2 * hy + 3, 0, -hy - 1.5), 0, .9, 'panel', STONE)
    for k in range(4):
        m = 7 if k % 2 == 0 else 4; f, l, h, s = pillars(B, k, hx, hy, .9, 6., m, .26, (2, 3, 4) if k == 0 else ())
        for i in range(m + 1):
            B.fine(.45) and bracket(B, f, -l / 2 + i * s, h - .45, WOOD, 1.2, 2, 1.2)
    Roof(16.8, 11.6, 6.3, 12.6, 4.6, .8).build(B, inner=(hx, hy), wood=WOOD, board=BOARD, fill=WHITE, end=GOLD)
    for i in range(p0, len(B.p)):
        B.p[i] = B.p[i] + (*at, 0.)
