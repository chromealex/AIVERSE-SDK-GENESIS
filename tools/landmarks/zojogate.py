"""Sangedatsumon, the gate of Zojo-ji in Tokyo (1622): 21 m high, painted vermilion, between two stair houses and tiled walls; the pavilion of the great bell.
Plan from the map, the total height as published; bays and heights of the storeys by eye from photographs. The street is on the side of -y."""
import numpy as np

from japan import *
from kit import rect

RED, DEEP, WHITE, STONE, DARK, GREEN = srgb('#844234'), srgb('#6c352a'), srgb('#d6d1c4'), srgb('#9a9992'), srgb('#221b18'), srgb('#5a6a63')


def storey(B, hx, hy, z0, z1, nx, ny, r, open_=()):
    c = [(-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)]
    for k in range(4):
        n = ny if k % 2 else nx; f, l = wall(c[k], c[(k + 1) % 4], z0); s = l / n; h = z1 - z0
        for i in range(n):
            x = -l / 2 + (i + .5) * s; free = k % 2 == 0 and i in open_
            if not free:
                B.face(f, rect(s, h, x), (), -.1, 'paint', DEEP); B.face(Frame(f(0, 0, -.22), -f.x, f.y), rect(s, h, -x), (), 0, 'paint', DEEP)
                if B.fine(.16):
                    for a in np.arange(x - s / 2 + .5, x + s / 2 - .3, .3):
                        B.box(f, a - .05, a + .05, h * .16, h * .56, -.1, 0, 'paint', RED)
            for y, t in ((.0, .3),) * (not free) + ((h * .6, .3), (h * .8, .22), (h - .4, .4)):
                B.box(f, x - s / 2, x + s / 2, y, y + t, -.2, .12, 'paint', RED, True)
        for i in range(n):
            B.lathe(f(-l / 2 + i * s, 0, 0)[:2], [(r * 1.5, 0), (r * 1.5, .22), (r, .3), (r, h)] if z0 < 2 else [(r, 0), (r, h)], B.round(16, 6), 'paint', RED, z=z0)
        for i in range(2 * n + 1):
            (B.fine(.45) and (i % 2 == 0 or B.fine(.4))) and bracket(B, f, -l / 2 + i * s / 2, h - .3, RED, 1.9, 3, 1.5)


def small(B, x, y, hx, hy, eaves, ridge, base=.5):
    """A stair house or a pavilion: red posts, white walls, a tiled roof."""
    k0 = len(B.p); B.prism(rect(2 * hx + .8, 2 * hy + .8, 0, -hy - .4), 0, base, 'ashlar', STONE); B.prism(rect(2 * hx, 2 * hy, 0, -hy), base, eaves + .3, 'lime', WHITE, False); c = [(-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)]
    for k in range(4):
        f, l = wall(c[k], c[(k + 1) % 4], base); n = max(2, round(l / 2.2)); B.box(f, -l / 2, l / 2, 0, 1.3, 0, .07, 'paint', RED); B.box(f, -l / 2, l / 2, eaves - base - .45, eaves - base, 0, .1, 'paint', RED)
        for i in range(n + 1):
            a = -l / 2 + l * i / n; B.box(f, a - .12, a + .12, 0, eaves - base, 0, .13, 'paint', RED)
    Roof(hx + 1.5, hy + 1.5, eaves, ridge, 2., .35).build(B, inner=(hx, hy), wood=DEEP, board=RED, end=srgb('#c79a3c'))
    for i in range(k0, len(B.p)):
        B.p[i] = B.p[i] + (x, y, 0.)


def fence(B, a, b, high=2.4):
    f, l = wall(a, b); B.box(f, -l / 2, l / 2, 0, .5, -.35, .35, 'ashlar', STONE, True); B.box(f, -l / 2, l / 2, .5, high, -.2, .2, 'lime', WHITE, True); n = max(1, round(l / 2.4))
    for i in range(n + 1):
        x = -l / 2 + l * i / n; B.box(f, x - .1, x + .1, .5, high, -.26, .26, 'paint', RED, True)
    B.box(f, -l / 2, l / 2, high - .25, high, -.25, .25, 'paint', RED, True)
    for s in (-1, 1):      # its own little roof
        g = Frame(f(0, high, 0), f.x * s, f.z * s * .86 + np.array([0, 0, -.51])); g = Frame(g.at + np.array([0, 0, .42]), g.x, g.y, np.cross(g.y, g.x) * 1.); P = lambda x, d, u: f(x, high + .45 - d * .5 + u, s * d); m = max(2, int(l / .3)) if B.fine(.16) else 1
        for i in range(m if B.fine(.16) else 0):
            x = -l / 2 + l * (i + .5) / m; B.beam(P(x, .02, .03), P(x, .75, .03), .13, .1, 'concrete', TILE)
        q = [P(-l / 2, .75, 0), P(l / 2, .75, 0), P(l / 2, 0, 0), P(-l / 2, 0, 0)]; q = q if s > 0 else [q[1], q[0], q[3], q[2]]; B.quad(*q, 'concrete', TILE); B.quad(q[1] - (0, 0, .1), q[0] - (0, 0, .1), q[3] - (0, 0, .1), q[2] - (0, 0, .1), 'wood', DEEP); B.quad(q[0] - (0, 0, .1), q[1] - (0, 0, .1), q[1], q[0], 'concrete', TILE)
    B.box(f, -l / 2, l / 2, high + .38, high + .66, -.13, .13, 'concrete', RIDGE, True)


def build(B):
    Z = .75; hx, hy = 9.6, 4.6
    for i in range(3):
        d = .4 * (2 - i); B.prism(rect(2 * hx + 5 + 2 * d, 2 * hy + 4 + 2 * d, 0, -hy - 2 - d), Z * i / 3, Z * (i + 1) / 3, 'ashlar', STONE)
    storey(B, hx, hy, Z, 7.2, 5, 2, .36, (1, 2, 3))
    for i in range(1, 5):      # the posts under the ridge, the doors stand open
        x = -hx + 2 * hx * i / 5; B.lathe((x, 0), [(.55, 0), (.55, .2), (.38, .28), (.38, 6.4)], B.round(16, 6), 'paint', RED, z=Z)
        for s in (-1, 1):
            B.box(Frame((x + s * .45, .2, Z + .15), (0, 1, 0), (0, 0, 1)), 0, 1.75, 0, 4.4, -.06, .06, 'paint', DEEP, True)
    B.box(Frame((0, 0, Z), (1, 0, 0), (0, 0, 1)), -hx, hx, 4.7, 6.4, -.12, .12, 'paint', DEEP, True)
    for a, b in ((-hx, -hx * .6), (hx * .6, hx)):
        B.box(Frame((0, 0, Z), (1, 0, 0), (0, 0, 1)), a, b, 0, 4.7, -.1, .1, 'paint', DEEP, True)
    f = Frame((0, 0, Z + 6.35), (1, 0, 0), (0, -1, 0)); B.face(f, rect(2 * hx, 2 * hy, 0, -hy), (), 0, 'wood', RED)
    if B.fine(.3):
        for x in np.arange(-hx + .6, hx, 1.2):
            B.box(f, x - .09, x + .09, -hy, hy, 0, .16, 'paint', DEEP)
    Roof(13.7, 8.6, 8., 14., 4, .85).build(B, stop=3.9, inner=(hx, hy), wood=RED, board=DEEP)
    ux, uy = 8.9, 4.; z0 = 10.4; B.prism(rect(2 * ux + 3, 2 * uy + 3, 0, -uy - 1.5), z0 - .3, z0, 'paint', RED); B.prism(rect(2 * ux + 1.6, 2 * uy + 1.6, 0, -uy - .8), 9., z0 - .3, 'paint', DEEP, False); B.face(Frame((0, 0, z0 - .3), (1, 0, 0), (0, -1, 0)), rect(2 * ux + 3, 2 * uy + 3, 0, -uy - 1.5), (), 0, 'paint', RED); balcony(B, ux + 1.45, uy + 1.45, z0, RED, high=.95, stuff='paint')
    storey(B, ux, uy, z0, 14., 5, 2, .3)
    B.box(Frame((0, -uy - 1.3, 13.4), (1, 0, 0), (0, .25, .97)), -1.5, 1.5, -.7, .7, -.08, .08, 'wood', DARK, True); B.box(Frame((0, -uy - 1.4, 13.4), (1, 0, 0), (0, .25, .97)), -1.25, 1.25, -.48, .48, 0, .02, 'gold', srgb('#c79a3c'))
    R = Roof(14.2, 8.7, 14.4, 20.1, 4.2, 1.1, 1.3); R.build(B, inner=(ux, uy), wood=RED, board=DEEP, end=srgb('#c79a3c'), ridge=GREEN)
    for s in (-1, 1):
        dolphin(B, s * (R.hx - R.gable - .4), R.ridge + .8, s, .62, 'copper', GREEN); small(B, s * 17.6, 0, 2.6, 2.1, 4.1, 6.2)
        fence(B, (s * 20.4, 0) if s > 0 else (-46, 0), (52, 0) if s > 0 else (-20.4, 0)); fence(B, (12.1, 0) if s > 0 else (-14.8, 0), (14.8, 0) if s > 0 else (-12.1, 0))
    small(B, 25.8, 47.4, 4., 3.5, 4.4, 7.8, .7)      # the round shelf of the sutras stands in here
    # The bell of 1673 in its open house, inside the walls.
    k0 = len(B.p); h = 3.1
    for i in range(3):
        d = .35 * (2 - i); B.prism(rect(2 * h + 2.4 + 2 * d, 2 * h + 2.4 + 2 * d, 0, -h - 1.2 - d), .5 * i, .5 * (i + 1), 'ashlar', STONE)
    for x in (-1, 1):
        for y in (-1, 1):
            B.beam((x * h, y * h, 1.4), (x * (h - .35), y * (h - .35), 6.2), .42, .42, 'wood', DARK)
        for z in (2.6, 5.6):
            B.beam((x * (h - .15), -h, z), (x * (h - .15), h, z), .24, .32, 'wood', DARK); B.beam((-h, x * (h - .15), z + .1), (h, x * (h - .15), z + .1), .24, .32, 'wood', DARK)
    B.beam((-h, 0, 5.9), (h, 0, 5.9), .4, .5, 'wood', DARK); bronze = srgb('#4c5a50')
    B.lathe((0, 0), [(.86, 2.1), (.89, 2.12), (.89, 2.35), (.85, 2.4), (.82, 3.3), (.84, 3.32), (.84, 3.44), (.81, 3.46), (.76, 4.3), (.77, 4.32), (.7, 4.62), (.45, 4.8), (0, 4.84)], B.round(32, 8), 'copper', bronze); B.beam((0, 0, 4.7), (0, 0, 5.7), .16, .3, 'copper', bronze); B.tube([(0, 1.3, 3.1), (0, 3.6, 3.1)], .13, B.round(12, 5), 'wood', srgb('#8a6a4a'), caps=True)
    Roof(5.2, 5.2, 6.4, 10., 2.1, .6).build(B, inner=(h, h), wood=DARK, board=srgb('#4a3428'), end=srgb('#c79a3c'))
    for i in range(k0, len(B.p)):
        B.p[i] = B.p[i] + (57., 49.9, 0.)
