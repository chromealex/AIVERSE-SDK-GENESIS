"""Walls of houses along the main road of Armero that still stand out of the mud of 1985. Their plan is the map's (Overture, ODbL), heights, windows and plaster are by eye."""
import numpy as np

from kit import rect, srgb, wall
from ruin import heap, stand, torn

WALLS = [[(-88.0, 144.1), (-79.7, 142.9), (-80.9, 131.0), (-83.3, 131.0)], [(-85.6, 367.3), (-80.9, 367.3), (-80.9, 354.2), (-84.5, 354.2)], [(-86.8, 347.1), (-88.0, 332.9), (-76.1, 331.7), (-76.1, 345.9), (-86.8, 347.1)], [(-63.0, 150.0), (-64.2, 129.8)],
         [(-85.6, 191.6), (-77.3, 191.6), (-77.3, 186.8), (-85.6, 186.8), (-85.6, 191.6)], [(3.6, 171.4), (4.8, 179.7), (-7.1, 182.1), (-8.3, 177.3)], [(-29.7, 303.2), (-29.7, 290.1), (-3.5, 288.9)], [(-61.8, 180.9), (-61.8, 174.9), (-45.2, 173.7)],
         [(-11.9, 197.5), (-11.9, 195.1), (9.5, 190.4), (10.7, 202.2)], [(-51.1, 273.5), (-51.1, 264.0), (-55.9, 264.0), (-55.9, 278.2), (-44.0, 278.2)], [(-52.3, 305.6), (-51.1, 340.0), (-34.5, 340.0), (-33.3, 304.4), (-52.3, 305.6)], [(39.3, 123.9), (39.3, 112.0), (51.2, 110.8), (48.8, 123.9), (39.3, 123.9)],
         [(-88.0, 158.3), (-79.7, 158.3), (-78.5, 174.9), (-90.4, 174.9)], [(-91.6, 185.6), (-78.5, 184.4), (-78.5, 177.3), (-88.0, 178.5)], [(-90.4, 252.1), (-90.4, 259.2), (-85.6, 258.1), (-84.5, 284.2), (-95.2, 284.2)]]
AT = (-55.5, 166.6)      # of the model in the metres of that table
PAINT = [srgb(c) for c in ('#a09782', '#8f9a8a', '#a08a74', '#8b8b84', '#947f6c')]


def build(B):
    B.foot = 5.; r = np.random.default_rng(4); step = .45 if B.fine(.3) else 1.5
    for i, line in enumerate(WALLS):
        q = [(x - AT[0], y - AT[1]) for x, y in line]; tone = PAINT[i % 5]; top = r.uniform(1.8, 3.4)
        for j, (a, b) in enumerate(zip(q, q[1:])):
            f, l = wall(a, b); m = max(2, int(l / 2.6)); xs = np.linspace(-l / 2, l / 2, m + 1); hs = np.clip(top * r.uniform(.35, 1.08, m + 1), .5, 3.4); hs[r.integers(m + 1)] = top; holes = []
            for k in range(m):
                x = (xs[k] + xs[k + 1]) / 2; h = np.interp([x - .7, x + .7], xs, hs).min()
                if h > 2.1 and r.random() < .7 and B.fine(.4):
                    holes.append(rect(1.05, 1.0, x, .55) if r.random() < .6 else rect(.95, 1.8, x, .05))
            stand(B, f, torn(l, list(zip(xs, hs)), 10 * i + j, step, .1), .18, np.array(tone) * r.uniform(.85, 1.08), holes, 'plaster' if (i + j) % 3 else 'brick')
            if j % 2 == 0:
                heap(B, tuple(np.asarray(f(r.uniform(-l / 3, l / 3), 0, .9))[:2]), r.uniform(.6, 1.5), r.uniform(.5, .9), r.uniform(.15, .5), 14, 300 + 10 * i + j, 'rubble', srgb('#7a6a55'), bars=3)
