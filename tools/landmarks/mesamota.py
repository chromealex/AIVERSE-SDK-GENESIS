"""A plain sign on the Mesa Mota above La Laguna, where the International Tenerife Memorial of 27 March 2007 stands.

The memorial itself is a sculpture by Rudi van de Wint, a work under copyright, and is not shown: the card names it in words. This low slab with an empty plate is our own,
it copies nothing and only marks the place. y looks away from whoever stands before it.
"""
import numpy as np

from kit import Frame, rect, ring, srgb

PAVE, STONE, PLATE = (srgb(h) for h in ('#8f867b', '#85817a', '#54483a'))


def build(B):
    up = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)); B.prism(ring(B.round(48, 12), 1.7), -.9, .14, 'ashlar', PAVE); B.box(up, -.95, .95, -.4, .4, .14, .28, 'ashlar', np.array(STONE) * .85)
    # The slab, a little narrower at its top, and the plate without words.
    lean = Frame((0, -.2, .28), (1, 0, 0), (0, .05, 1)); B.box(lean, -.7, .7, 0, 1.35, -.34, 0, 'ashlar', STONE)
    if B.detail < 3:
        B.box(lean, -.42, .42, .62, 1.08, 0, .025, 'copper', PLATE)
    if B.fine(.02):
        for x in (-.38, .38):
            for z in (.66, 1.04):
                B.box(lean, x - .012, x + .012, z - .012, z + .012, .025, .034, 'copper', np.array(PLATE) * 1.3)
