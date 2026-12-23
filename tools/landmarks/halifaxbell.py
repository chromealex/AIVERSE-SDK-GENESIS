"""The Memorial Bell Tower on Fort Needham, Halifax, 1985: about sixty feet at its highest, narrow and angular, falling in a steep jagged slope, cut through near its north end, standing on granite
almost along the harbour, copper on its slopes and round the bells (veterans.gc.ca, memorial 150788). Its breadth, the steps of the outline and the openings by eye. Metres from 44.66577 N 63.60111 W."""
import math

import numpy as np

from kit import Frame, rect, srgb
from works import *

STONE, GRANITE, COPPER, BRONZE = (np.asarray(srgb(c)) for c in ('#a9a294', '#77746f', '#6d7f74', '#5a4326'))


def build(B):
    T = Turned(B, 0, 0, math.radians(143.7)); W = 2.6; S = 'ashlar'       # x towards the north west, the harbour on the other side
    T.prism(rect(22, 11), -1.2, .18, 'paint', GRANITE); T.prism(rect(19, 7.4), .1, .36, 'paint', GRANITE * 1.12)
    tall = [(-8.2, .3), (2.6, .3), (2.6, 9.8), (1.9, 18.3), (-.4, 15.2), (-1., 16.), (-3., 10.6), (-3.8, 11.2), (-5.6, 5.8), (-6.4, 6.2)]; low = [(3.7, .3), (8.4, .3), (7., 4.4), (6.2, 4.), (4.4, 9.), (3.7, 8.4)]
    bells = [(-.55, 11.6, 1.5, 2.), (1.3, 13.4, 1., 1.6), (-.6, 8.4, 1.6, 2.1), (1.5, 9., 1.2, 1.9), (-2.7, 7.5, 1.3, 1.7), (-.6, 5.4, 1.4, 1.8), (1.4, 5.5, 1.2, 1.8), (-2.9, 4.6, 1.3, 1.7), (-4.8, 3.2, 1.2, 1.5)]
    holes = [[(x - w / 2, z - h / 2), (x - w / 2, z + h / 2), (x + w / 2, z + h / 2), (x + w / 2, z - h / 2)] for x, z, w, h in bells]
    for out, hs in ((tall, holes), (low, [])):
        T.face(Frame((0, -W / 2, 0), (1, 0, 0), (0, 0, 1)), out, hs, 0, S, STONE)
        T.face(Frame((0, W / 2, 0), (-1, 0, 0), (0, 0, 1)), [(-x, z) for x, z in out[::-1]], [[(-x, z) for x, z in h[::-1]] for h in hs], 0, S, STONE)
        for (x0, z0), (x1, z1) in zip(out, out[1:] + out[:1]):
            sheet = abs(x1 - x0) > .5 and z0 + z1 > 6
            T.quad((x0, -W / 2, z0), (x0, W / 2, z0), (x1, W / 2, z1), (x1, -W / 2, z1), 'copper' if sheet else S, COPPER if sheet else STONE)
        for h in hs:
            for (x0, z0), (x1, z1) in zip(h, h[1:] + h[:1]):
                T.quad((x0, -W / 2, z0), (x0, W / 2, z0), (x1, W / 2, z1), (x1, -W / 2, z1), 'copper', COPPER * .8)
    if B.fine(.3):
        for x, z, w, h in bells:
            r = w * .36; q = z + h / 2 - .22; T.lathe((x, 0), [(r * .92, q - r * 2.1), (r, q - r * 2.05), (r * .86, q - r * 1.8), (r * .62, q - r * 1.1), (r * .52, q - r * .4), (r * .3, q - r * .12), (.03, q)], B.round(32, 8), 'copper', BRONZE); T.beam((x - w / 2, 0, q + .06), (x + w / 2, 0, q + .06), .14, .14, 'iron', BRONZE * .5)
