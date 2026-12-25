"""The theatre of Saint-Pierre, Martinique, as the cloud of Mont Pelée left it on 8 May 1902 and the dig of 1935 cleared it: the double stairs with the fountain, the step, stumps of the front,
the walls of the hall and of the stage. What is left is listed at coord.info/WM14VGZ, the ring of the stairs is on the map; lengths, heights and masonry are by eye. North of the model runs from the stairs to the stage."""
import math

import numpy as np

from kit import Frame, arc, arch, srgb, wall
from ruin import heap, stand, torn

STONE, DARK, BRICK, MOSS, PAVE = srgb('#776d60'), srgb('#5c564d'), srgb('#7d5646'), srgb('#5f6347'), srgb('#6b665c')


def build(B):
    n = B.round(14, 6); step = .5 if B.fine(.3) else 1.6; T = 2.25; H = 1.7
    B.prism([(-9.5, -13), (9.5, -13), (9.5, 5.2), (-9.5, 5.2)], 0, .06, 'basalt', PAVE)
    # Two flights round the fountain.
    k = 14 if B.fine(.1) else 5; r0, r1 = 3.5, 5.9
    for s in (-1, 1):
        for i in range(k):
            a, b = (-math.pi / 2 + .5 + (math.pi - .62) * q / k for q in (i, i + 1)); z = T * (i + 1) / k; p = [(s * r0 * math.cos(a), r0 * math.sin(a)), (s * r1 * math.cos(a), r1 * math.sin(a)), (s * r1 * math.cos(b), r1 * math.sin(b)), (s * r0 * math.cos(b), r0 * math.sin(b))]
            B.prism(p if s > 0 else p[::-1], 0, z, 'ashlar', np.array(STONE) * (1.06 if i % 2 else .95))
        for r, w in ((r1 + .16, .3), (r0 - .16, .26)):      # the cheeks of the stairs, higher as they climb
            t = np.linspace(-math.pi / 2 + .42, math.pi / 2 - .1, B.round(16, 6)); 
            for a, b in zip(t, t[1:]):
                z = T * (b + math.pi / 2 - .42) / (math.pi - .5) + .42; q = [(s * (r - w / 2) * math.cos(a), (r - w / 2) * math.sin(a)), (s * (r + w / 2) * math.cos(a), (r + w / 2) * math.sin(a)), (s * (r + w / 2) * math.cos(b), (r + w / 2) * math.sin(b)), (s * (r - w / 2) * math.cos(b), (r - w / 2) * math.sin(b))]
                B.prism(q if s > 0 else q[::-1], 0, z, 'plaster', STONE)
    B.lathe((0, .3), [(1.75, 0), (1.75, .62), (1.62, .7), (1.45, .7), (1.45, .3), (0, .3)], B.round(28, 8), 'plaster', DARK, smooth=False); B.lathe((0, .3), [(.42, .3), (.3, .5), (.24, 1.1), (.62, 1.3), (.7, 1.42), (.6, 1.4), (0, 1.32)], B.round(16, 6), 'plaster', STONE)
    f, w = wall((-3.1, 3.0), (3.1, 3.0)); stand(B, f, [(-w / 2, 0), (w / 2, 0), (w / 2, T + .3), (-w / 2, T + .3)], .5, STONE, [arch(1.5, .9, 0, .25, n)], 'incertum')
    # The terrace with its step, the front.
    B.prism([(-9.5, 5.2), (9.5, 5.2), (9.5, 11), (-9.5, 11)], 0, T, 'ashlar', PAVE); B.prism([(-9.3, 9.2), (9.3, 9.2), (9.3, 11), (-9.3, 11)], T, T + .3, 'ashlar', STONE)
    f, w = wall((-9.5, 11.4), (9.5, 11.4)); f = f.move(y=T); arcs = [arch(1.7, 2.5, x, .06, n) for x in (-7.0, 0.)]
    stand(B, f, torn(w, [(-9.5, 5.6), (-5.9, 4.9), (-5.3, 1.2), (-2.4, 1.0), (-1.6, 4.6), (1.4, 5.2), (2.2, 1.6), (4, .6), (6.6, .9), (7.4, 3.0), (9.5, 4.1)], 3, step, .16), .9, STONE, arcs if B.fine(.4) else [], 'incertum')
    for x, h in ((-4.5, 2.7), (-2.9, 1.7), (2.9, 2.2), (4.6, .9), (6.2, 1.5)):      # the pillars
        q = [(x - .42, 8.1), (x + .42, 8.1), (x + .42, 8.94), (x - .42, 8.94)]; B.prism(q, T, T + .35, 'ashlar', DARK); B.lathe((x, 8.52), [(.34, .35), (.32, h), (.2, h + .1), (0, h + .06)], B.round(16, 6), 'plaster', STONE, z=T)
        if B.fine(.12):
            for y in np.arange(.8, h, .55):
                B.lathe((x, 8.52), [(.345, y), (.352, y + .02), (.345, y + .04)], B.round(16, 6), 'plaster', DARK, z=T)
    # The hall: floor, its horseshoe, the long walls.
    B.prism([(-9.5, 11.8), (9.5, 11.8), (9.5, 27.5), (-9.5, 27.5)], 0, H, 'rubble', MOSS); B.prism([(-9.5, 27.5), (9.5, 27.5), (9.5, 30.6), (-9.5, 30.6)], 0, H - 1.1, 'basalt', PAVE); B.prism([(-9.5, 30.6), (9.5, 30.6), (9.5, 42), (-9.5, 42)], 0, H + .75, 'incertum', DARK)
    t = np.linspace(-.35, math.pi + .35, B.round(18, 8)); P = [(-6.6 * math.cos(a), 20.5 - 7.2 * math.sin(a)) for a in t]
    for i, (a, b) in enumerate(zip(P, P[1:])):
        g, l = wall(a, b); h = (1.9, 1.3, 2.4, .7, 1.1, 2.9)[i % 6]; stand(B, g.move(y=H), torn(l, [(-l / 2, h), (l / 2, (1.9, 1.3, 2.4, .7, 1.1, 2.9)[(i + 1) % 6])], 40 + i, step, .12), .55, BRICK if i % 3 == 0 else STONE, (), 'brick' if i % 3 == 0 else 'incertum')
    for s, hs in ((-1, (5.4, 4.2, 4.6, 2.2, 2.8, 5.6, 6.4)), (1, (4.0, 2.0, 1.4, 3.2, 4.8, 3.4, 5.2))):
        a, b = (9.5, 11.8), (9.5, 42); g, l = wall(a, b) if s > 0 else wall((-9.5, 42), (-9.5, 11.8)); q = hs if s > 0 else hs[::-1]; xs = np.linspace(-l / 2, l / 2, 7); holes = []
        for j in range(5):
            x = -l / 2 + 3.4 + j * 5.7; h = np.interp([x - 1, x, x + 1], xs, q).min()
            if h > 3.1 and B.fine(.4):
                holes.append(arch(1.15, min(h - 1.6, 1.9), x, .06, n))
        stand(B, g.move(y=H), torn(l, list(zip(xs, q)), 60 + s, step, .22), .8, STONE, holes, 'incertum')
    f, w = wall((9.5, 42), (-9.5, 42)); stand(B, f.move(y=H), torn(w, [(-9.5, 5.2), (-5, 6.6), (-1.5, 6.1), (0, 4.2), (3.5, 3.4), (6, 5.4), (9.5, 6.4)], 8, step, .25), .9, STONE, [arch(3, 2.2, 0, .06, n), arch(1.2, 1.9, -6, .06, n), arch(1.2, 1.9, 6.4, .06, n)] if B.fine(.4) else [], 'incertum')
    r = np.random.default_rng(5)
    for i in range(9):
        y = r.uniform(13, 40); z = H if y < 27 else H + .75 if y > 31 else H - 1.1; B.shift = (0, 0, z); q = len(B.p); heap(B, (r.uniform(-8, 8), y), r.uniform(.6, 1.7), r.uniform(.5, 1.3), r.uniform(.2, .6), 16, 30 + i, 'rubble', DARK); B.shift = (0, 0, 0)
        for k in range(q, len(B.p)):
            B.p[k] = B.p[k] + (0, 0, z)
