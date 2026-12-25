"""One of the two pools of the memorial at the World Trade Center: a square of 54 m where a tower stood, water that falls 9 m on all four sides
and once more into the middle. What lies under the ground the shader draws on the lid (gloss WELL, examples/world/Landmarks.h); here is the rim."""
import numpy as np

from kit import Frame, srgb

BRONZE, STONE = srgb('#5c4a3b'), srgb('#4d4f51')
A, WELL = 26.4, 1 / 255      # half the opening; the gloss that means: look down into the well
FAR = True


def ring_of(B, profile, stuff, color, gloss=1.):
    """A profile of (half the side, height) led round the square."""
    for (a, y), (b, z) in zip(profile, profile[1:]):
        l = float(np.hypot(b - a, z - y))
        for k in range(4):
            c, s = ((1, 0), (0, 1), (-1, 0), (0, -1))[k]; at = lambda u, h, t: (u * c + h * s, u * s - h * c, t)
            n = 2 if B.detail < 2 else 1
            for i in range(n):
                f, g = -1 + 2 * i / n, -1 + 2 * (i + 1) / n; B.quad(at(f * a, a, y), at(g * a, a, y), at(g * b, b, z), at(f * b, b, z), stuff, color, [(f * a + 60, 0), (g * a + 60, 0), (g * b + 60, l), (f * b + 60, l)], gloss)


def build(B):
    z = .12; P = [(-A, -A, z), (A, -A, z), (A, A, z), (-A, A, z)]; B.add(P, (0, 0, 1), [(x + 27, y + 27) for x, y, _ in P], [(0, 1, 2), (0, 2, 3)], 'paint', STONE, WELL)
    # The table of bronze round the edge leans to the reader; under it the shadow of a recess, inside a trough whose teeth part the water.
    ring_of(B, [(28.5, 0), (28.5, .28), (28.05, .3), (28.05, .86)], 'panel', srgb('#6a6b6b')); ring_of(B, [(28.62, .84), (28.62, .93), (27.35, 1.08), (27.35, .98)], 'gold', BRONZE, .55); ring_of(B, [(27.35, .98), (27.35, .56)], 'gold', BRONZE, .4)
    ring_of(B, [(27.35, .56), (26.75, .56)], 'glass', srgb('#1b2224')); ring_of(B, [(26.75, .56), (26.75, .62), (26.4, .62), (26.4, .0)], 'panel', STONE)
    if B.fine(.1):
        for k in range(4):
            c, s = ((1, 0), (0, 1), (-1, 0), (0, -1))[k]; f = Frame((0, 0, 0), (c, s, 0), (0, 0, 1), (s, -c, 0))
            for x in np.arange(-26.6, 26.7, 1.52):      # joints of the plates of bronze
                B.quad(f(x - .008, .932, 28.61), f(x + .008, .932, 28.61), f(x + .008, 1.083, 27.36), f(x - .008, 1.083, 27.36), 'paint', srgb('#17130f'))
                B.box(f, x - .01, x + .01, .3, .86, 28.05, 28.06, 'paint', srgb('#2c2d2d'))
            if B.fine(.05):
                for x in np.arange(-26.2, 26.3, .38):
                    B.box(f, x - .06, x + .06, .5, .7, 26.42, 26.8, 'panel', STONE)
