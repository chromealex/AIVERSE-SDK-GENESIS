"""The Empire State Building: 443 m. Outlines of the setbacks and their heights from the map; x across the block, minus y to Fifth Avenue."""
import math

import numpy as np

from facade import *
from kit import Frame, arch, grow, rect, ring, srgb, wall

STONE, STEEL, SPAN = srgb('#bdb6a9'), srgb('#c9cdd0'), srgb('#6f7478')
pairs = lambda s: [tuple(map(float, q.split(','))) for q in s.split()]
SETS = (
    (0, 21, '-29.8,64.7 -29.8,-64.7 29.8,-64.7 29.8,64.7'),
    (21, 75, '18.2,46.8 -23.0,46.9 -23.0,35.6 -27.9,35.6 -27.9,14.1 -23.1,14.1 -23.2,-14.0 -27.9,-14.0 -27.9,-35.4 -23.1,-35.4 -23.2,-47.2 18.1,-47.3 18.1,-35.5 22.6,-35.5 22.6,-14.1 18.1,-14.1 18.2,14.1 22.6,14.0 22.6,35.5 18.2,35.5'),
    (75, 90, '22.6,-35.5 22.6,-14.1 18.1,-14.1 18.2,14.1 22.6,14.0 22.6,35.5 4.6,35.5 4.6,34.0 -9.8,34.0 -9.8,35.6 -27.9,35.6 -27.9,14.1 -23.1,14.1 -23.2,-14.0 -27.9,-14.0 -27.9,-35.4 -10.4,-35.5 -10.4,-33.9 4.5,-33.9 4.5,-35.5'),
    (90, 115, '18.1,-27.8 18.2,27.9 11.9,27.9 11.9,34.0 -16.4,34.0 -16.4,28.0 -23.1,28.0 -23.2,-27.7 -16.6,-27.7 -16.6,-33.8 11.7,-33.9 11.7,-27.8'),
    (115, 255, '18.2,27.9 -23.1,28.0 -23.1,9.2 -16.9,9.1 -17.0,-9.0 -23.1,-9.0 -23.2,-27.7 18.1,-27.8 18.1,-9.2 11.8,-9.1 11.8,9.0 18.1,9.0'),
    (255, 290, '-16.9,11.1 -17.0,-11.0 -21.2,-11.0 -21.2,-25.7 16.1,-25.8 16.1,-11.2 11.8,-11.2 11.8,11.0 16.1,11.0 16.2,25.9 -21.1,26.0 -21.1,11.1'),
    (290, 310, '10.0,22.3 -15.0,22.5 -16.9,20.6 -17.0,-20.8 -15.4,-22.7 9.4,-22.8 11.8,-20.3 11.9,20.2'),
    (310, 320, '9.4,21.3 -14.6,21.4 -15.9,20.1 -16.0,-20.2 -14.8,-21.7 8.1,-21.8 10.8,-19.1 10.9,19.7'))
AT = (-2.6, -.45)


FAR = True      # detail 4 is built, not collapsed


def build(B):
    for z0, z1, o in SETS:
        floors(B, pairs(o), z0 if z0 else 11.5, z1, stone=STONE, spandrel=SPAN, floor=3.72, bay=2.85, share=.6, pair=.16, parapet=1.3, edge=1.9, stuff='panel', trim=.1)
    base = pairs(SETS[0][2])
    for i, (a, b) in enumerate(zip(base, base[1:] + base[:1])):      # shops, tall piers, the door on the Avenue
        f, l = wall(a, b); n = round(l / 7.2); s = l / n; door = i == 1; gate = abs(f.z[1] + 1) < .1
        for k in range(n):
            x = -l / 2 + (k + .5) * s; main = gate and k == n // 2; o = [rect(s - 1.5, 9.6 if not main else 10.6, x, 0)]; B.face(f, rect(s, 11.5, x), o, 0, 'panel', STONE); B.sides(f, o[0], -.6, 0, 'panel', STONE, True); (pane(B, f, x, 0, s - 1.5, 3.6, -.6, srgb('#6c675c') if k % 3 else srgb('#4a5258')), pane(B, f, x, 3.6, s - 1.5, (9.6 if not main else 10.6) - 3.6, -.6, srgb('#4c5c66')))
            if B.fine(.2):
                for y in (3.6, 4.4, 6.9):
                    B.box(f, x - s / 2 + .75, x + s / 2 - .75, y, y + (.6 if y == 3.6 else .1), -.6, -.42, 'gold', STEEL)
                for q in np.linspace(-(s - 1.5) / 2, (s - 1.5) / 2, 5):
                    B.box(f, x + q - .06, x + q + .06, 0, 9.6, -.6, -.45, 'gold', STEEL)
                B.box(f, x - s / 2, x + s / 2, 10.9, 11.5, 0, .22, 'panel', STONE); B.box(f, x - s / 2, x - s / 2 + .75, 0, .9, 0, .08, 'paint', srgb('#1f1e1f')); B.box(f, x + s / 2 - .75, x + s / 2, 0, .9, 0, .08, 'paint', srgb('#1f1e1f'))
        if gate:
            for x in (-5.4, 5.4):
                B.box(f, x - .9, x + .9, 0, 24, 0, 1.0, 'panel', STONE)
                if B.fine(.3):      # eagles
                    B.globe(f(x, 25., .5), .75, 12, 'panel', STONE); B.globe(f(x, 26.0, .8), .4, 10, 'panel', STONE)
                    for d in (-1, 1):
                        B.beam(f(x + d * .5, 25.6, .4), f(x + d * 1.1, 24.2, .3), .3, .8, 'panel', STONE)
            if B.fine(.1):
                letters(B, f, 'EMPIRE STATE', 0, 11.55, .95, .2, .3, 'gold', srgb('#b99a56'), 1.25)
    # Fins with round heads over the piers of the last floors, and corners that step back.
    for z0, z1, o in SETS[-3:-1]:
        q = pairs(o)
        for a, b in zip(q, q[1:] + q[:1]):
            f, l = wall(a, b); n = int(l / 2.85)
            if l > 5 and B.detail < 3:
                for k in range(n + 1):
                    x = -l / 2 + 1.2 + (l - 2.4) * k / n; h = 4.6 if k % 2 else 3.9; B.slab(f, [(x - .42, z1 - 5), (x + .42, z1 - 5)] + [(x + .42 * math.cos(t), z1 + h - 3 + .9 * math.sin(t)) for t in np.linspace(0, math.pi, B.round(8, 4))], 0, .45, 'panel', STONE)
    # The observatory, then the mast that was to hold airships.
    x, y = AT; p = pairs(SETS[-1][2]); at = lambda d: [(-15.9 + d, -21.7 + d), (10.8 - d, -21.7 + d), (10.8 - d, 21.3 - d), (-15.9 + d, 21.3 - d)]; B.prism(at(3.), 320, 324.5, 'glass', PANE); B.prism(at(2.6), 324.5, 325.4, 'gold', STEEL); B.prism(at(5.), 325.4, 330, 'panel', STONE)
    if B.fine(.12):
        for a, b in zip(grow(p, -.4), np.roll(grow(p, -.4), -1, 0)):      # the fence that bends inwards
            f, l = wall(a, b)
            for u in np.arange(-l / 2, l / 2, .3):
                B.beam(f(u, 321.3), f(u, 323.8), .03, .03, 'iron', SPAN); B.beam(f(u, 323.8), f(u, 324.6, -.6), .03, .03, 'iron', SPAN)
    for z0, z1, r in ((330, 336, 8.4), (336, 342, 7.4)):
        B.prism(ring(8, r, math.pi / 8, AT), z0, z1, 'gold', STEEL)
    o = ring(16, 5.2, math.pi / 16, AT); B.prism(o, 342, 369, 'glass', srgb('#59656d'))
    for k in range(4):      # four wings of aluminium against the shaft
        t = math.pi / 4 + k * math.pi / 2; c, s = math.cos(t), math.sin(t); f = Frame((x, y, 0), (c, s, 0), (0, 0, 1)); w = [(4.6, 342), (8.2, 342), (7.6, 350), (6.6, 358), (6.1, 366), (5.4, 370), (4.6, 370)]; B.slab(f, w, -.7, .7, 'gold', STEEL); B.face(Frame((x, y, 0), (-c, -s, 0), (0, 0, 1)), [(-u, v) for u, v in w], (), .7, 'gold', STEEL)
    if B.fine(.3):
        for k in range(16):
            t = 2 * math.pi * k / 16; B.beam((x + 5.25 * math.cos(t), y + 5.25 * math.sin(t), 342), (x + 5.25 * math.cos(t), y + 5.25 * math.sin(t), 369), .3, .3, 'gold', STEEL)
        for z in np.arange(345, 369, 3.6):
            B.lathe(AT, [(5.2, z), (5.34, z), (5.34, z + .5), (5.2, z + .5)], 24, 'gold', STEEL)
    B.lathe(AT, [(5.2, 369), (6.0, 369.4), (6.0, 370.4), (5.0, 371), (5.0, 374), (5.3, 374.2), (5.0, 375), (4.3, 377.5), (3., 379.7), (1.6, 381)], B.round(32, 8), 'gold', STEEL); B.lathe(AT, [(5.03, 371.2), (5.03, 373.8)], B.round(32, 8), 'glass', PANE)
    grey = srgb('#b8b6b0'); B.lathe(AT, [(1.5, 381), (1.3, 386), (.8, 386.2), (.8, 402), (.55, 402.2), (.55, 418), (.32, 418.2), (.3, 432), (.1, 432.3), (.05, 443.2)], B.round(12, 5), 'iron', grey)
    if B.fine(.3):
        for z in np.arange(388, 430, 2.4):
            r = .8 if z < 402 else .55 if z < 418 else .3
            for k in range(4):
                t = k * math.pi / 2; B.beam((x + r * math.cos(t), y + r * math.sin(t), z), (x + (r + .9) * math.cos(t), y + (r + .9) * math.sin(t), z), .08, .08, 'iron', grey); B.beam((x + (r + .9) * math.cos(t), y + (r + .9) * math.sin(t), z - .8), (x + (r + .9) * math.cos(t), y + (r + .9) * math.sin(t), z + .8), .08, .3, 'iron', grey)
