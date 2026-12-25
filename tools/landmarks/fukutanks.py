"""The tanks of water on the plateau above Fukushima Daiichi: places and widths from the map (OpenStreetMap by Overture Maps), heights by eye from what such a tank holds.
Metres from the point named in fukutanks.txt."""
import math

import numpy as np

from kit import srgb

TANKS = np.loadtxt(__file__.rsplit('/', 1)[0] + '/fukutanks.txt')
SHADES = [srgb(c) for c in ('#a9b3b6', '#b4b8b6', '#9fb0b8', '#a7a9a5', '#8fa3ad')]; STEEL = srgb('#8c9294')


FAR = True      # hundreds of separate drums do not collapse into fewer


def field(B, north):
    """Half of the tanks, so that only the half that is near is drawn fully."""
    r0 = np.random.default_rng(37); n = B.round(22, 8)
    for x, y, r, g in TANKS[(TANKS[:, 1] > 60) == north]:
        k = int(abs(x) // 90 + abs(y) // 80) % len(SHADES); color = np.asarray(SHADES[k]) * math.exp(r0.normal(0, .035)); top = g + (11.4 if r < 5.8 else 10.4 if r < 7 else 9.); at = (x, y); turn = r0.uniform(0, 6.28)
        if B.detail == 4:
            B.lathe(at, [(r, g - 3), (r, top), (.01, top + r * .07)], 4, 'paint', color, smooth=False); continue
        B.lathe(at, [(r, g - 3), (r, top)], n, 'paint', color); B.lathe(at, [(r, top), (.01, top + r * .07)], n, 'paint', color * .92)
        if B.fine(.12):
            B.lathe(at, [(r + .35, g - 3), (r + .35, g + .25), (r, g + .25)], n, 'concrete', srgb('#8f8d86'), smooth=False)       # its foot
            B.lathe(at, [(r + .05, top - .2), (r + .05, top)], n, 'paint', color * .8)
        if B.fine(.05):
            q = np.linspace(0, 2 * math.pi, 13); p = np.stack([x + (r - .1) * np.cos(q), y + (r - .1) * np.sin(q)], 1)
            B.tube([(*v, top + 1.1) for v in p], .03, 3, 'paint', STEEL)
            for v in p[:-1:2]:
                B.beam((*v, top), (*v, top + 1.1), .05, .05, 'paint', STEEL, up=(1, 0, 0))
            c, s = math.cos(turn), math.sin(turn); f = lambda a, z, b=0: (x + a * c - b * s, y + a * s + b * c, z)
            B.tube([f(r + .2, g), f(r + .2, top + .2), f(r - .8, top + .3)], .1, 5, 'paint', STEEL); B.lathe(f(r * .5, 0)[:2], [(.4, top), (.4, top + .7), (.01, top + .75)], 8, 'paint', STEEL)
            for b in (-.25, .25):
                B.beam(f(r + .3, g, 1.2 + b), f(r + .3, top + 1.1, 1.2 + b), .05, .05, 'paint', STEEL, up=(1, 0, 0))


def build(B):
    field(B, True)
