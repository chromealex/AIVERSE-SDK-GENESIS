"""International Tenerife Memorial on the Mesa Mota above La Laguna, by Rudi van de Wint, unveiled on 27 March 2007: a winding stair that breaks off in the air.

Known: steel, 18.25 m, no handrail, a see-through fence of bars 12 m high around it, plates in Spanish, English and Dutch (tenerife-memorial.org, des-presurizados.com).
Not published, drawn here: the width of the stair (2.6 m), the turn of its steps, the round of the fence, the paving. A likeness and not a copy of the sculpture.
"""
import math

import numpy as np

from kit import Frame, ring, srgb

STEEL, BARS, STONE, PAVE, BRONZE = (srgb(h) for h in ('#8e9294', '#7d8184', '#8a7f74', '#9b9186', '#54483a'))
HIGH, FENCE, RISE, TURN, WIDE = 18.25, 12., .18, math.radians(20), 1.3


def build(B):
    up = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)); n = B.round(48, 12)
    B.prism(ring(n, 6.2), 0, .12, 'ashlar', PAVE); B.prism(ring(n, 2.6), .12, .42, 'concrete', STONE)
    # The stair: treads and risers of plate, wound about a thin post.
    steps = int((HIGH - .42) / RISE); post = [(.09, .42), (.09, HIGH - RISE)]; B.lathe((0, 0), post, B.round(16, 6), 'iron', STEEL)
    if B.detail >= 3:
        k = 4; q = [(WIDE * (.80 if i % 2 else 1), .42 + (HIGH - .42) * i / 40) for i in range(41)]; B.lathe((0, 0), q, 8, 'iron', STEEL)
    else:
        for i in range(steps):
            a, z = i * TURN, .42 + i * RISE; m = 3 if B.fine(.06) else 1; t = np.linspace(a, a + TURN * 1.12, m + 1)
            plate = [(.07 * math.cos(a), .07 * math.sin(a)), *((WIDE * math.cos(v), WIDE * math.sin(v)) for v in t), (.07 * math.cos(t[-1]), .07 * math.sin(t[-1]))]
            B.prism(plate, z + RISE - .012, z + RISE, 'iron', STEEL); c, s = math.cos(a), math.sin(a)
            B.prism([(c * .07 + s * .006, s * .07 - c * .006), (c * WIDE + s * .006, s * WIDE - c * .006), (c * WIDE - s * .006, s * WIDE + c * .006), (c * .07 - s * .006, s * .07 + c * .006)], z, z + RISE - .012, 'iron', STEEL)
        t = np.linspace(0, steps * TURN, steps * (3 if B.fine(.06) else 1) + 1); B.tube([(WIDE * math.cos(v), WIDE * math.sin(v), .42 + v / TURN * RISE + .02) for v in t], .03, B.round(8, 4), 'iron', STEEL)
    # The fence: upright bars and three hoops.
    r, bars = 2.15, 96 if B.detail < 2 else 48 if B.detail < 4 else 16
    for i in range(bars):
        a = 2 * math.pi * i / bars; c, s = r * math.cos(a), r * math.sin(a); w = .035 if B.detail < 2 else .05
        B.beam((c, s, .42), (c, s, FENCE), w, w, 'iron', BARS, up=(math.cos(a), math.sin(a), 0))
    for z in (.7, 4.4, 8.2, FENCE - .05):
        t = np.linspace(0, 2 * math.pi, n + 1); B.tube([(r * math.cos(v), r * math.sin(v), z) for v in t], .03, B.round(8, 4), 'iron', BARS)
    # Three plates on slanting blocks, towards the airfield in the south-west.
    for k in (-1, 0, 1):
        a = math.radians(-90 + 26 * k); at = np.array([math.cos(a), math.sin(a)]) * 4.6; x = np.array([-math.sin(a), math.cos(a), 0]); out = np.array([math.cos(a), math.sin(a), 0]); f = Frame((*at, .12), x, (0, 0, 1), out)
        B.box(f, -.5, .5, 0, .62, -.28, .28, 'ashlar', STONE); g = Frame((*(at + out[:2] * .06), .76), x, (-out[0] * .9, -out[1] * .9, .44)); B.box(g, -.44, .44, -.27, .27, 0, .02, 'copper', BRONZE)
        if B.fine(.02):
            for i in range(6):
                l = (.5, .74, .7, .62, .3, .46)[(i + k) % 6]; B.box(g, -l / 2, l / 2, .19 - i * .075, .208 - i * .075, .02, .023, 'copper', srgb('#a08a5c'))
