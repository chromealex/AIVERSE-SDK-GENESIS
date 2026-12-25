"""The place of remembrance on the ridge of Osutaka (Ueno, Gunma), where flight 123 fell on 12 August 1985.

Known from visitors' accounts (4travel.jp 11059991, hood-online.co.uk 2020): the slope is cut to a flat place; on a raised part in front stands the great stone of 1986, a slab with
the account of the accident behind it, a bell at its side, a statue of Kannon higher up, a wooden hut that has grown old, stairs of the path up from the valley.
Not published, drawn here: every size and the shape of the stone. The graves on the slope and names are left out on purpose.
y runs up the slope (west-south-west), x to the right of whoever looks up. The ground falls about as much as it runs, less steeply above; the flat place stands on two low walls of stones.
"""
import math

import numpy as np

from kit import Frame, rect, srgb

GRANITE, DARK, WALL, GRAVEL, WOOD, OLD, ROOF, BRONZE, PALE = (np.array(srgb(h)) for h in ('#8f8d88', '#3b3d3e', '#7a766c', '#77705f', '#6d5a45', '#5b5045', '#4b4f4d', '#5c5a3c', '#9d998e'))
TOP = 2.3            # the flat place over the ground at 0,0



def ground(y):
    """Measured heights round the place, metres."""
    return y * (.93 if y < 0 else .72)


def stone(B, at, w, d, h, seed, color, n=9, lean=.0, stuff='rubble'):
    """A rough block: a box of many faces whose points have been knocked about."""
    n = n if B.detail < 2 else 4; r = np.random.default_rng(seed); t = np.linspace(0, 2 * math.pi, 4 * n + 1); u = np.linspace(0, 1, n + 1); q = lambda v: np.sign(v) * np.abs(v) ** .42
    a, z = np.meshgrid(t, u); k = (1 - .34 * z ** 2.2) * (1 + .035 * np.sin(3 * a + seed) * z); cap = np.clip((z - .93) / .07, 0, 1)
    P = np.stack([at[0] + q(np.cos(a)) * w / 2 * k * (1 - cap * .5) + lean * z, at[1] + q(np.sin(a)) * d / 2 * k * (1 - cap * .5), at[2] + h * z], -1)
    P[1:-1, :-1] += r.normal(0, .018, P[1:-1, :-1].shape); P[:, -1] = P[:, 0]; B.grid(P, np.stack([a * w / 2, z * h], -1), stuff, color, False)
    B.prism([tuple(p[:2]) for p in P[-1, :-1]], at[2] + h - .01, at[2] + h, stuff, color)


def build(B):
    up = Frame((0, 0, TOP), (1, 0, 0), (0, 1, 0)); w, y0, y1 = 11.5, -2.6, 3.9
    # The flat place and its wall of laid stones towards the valley.
    for tier, (half, front, back, low, top) in enumerate(((w, y0, y1, ground(y0) - 2.5, TOP), (w - 2.2, y0 - 1.5, y0 + .5, ground(y0 - 1.5) - 3.5, TOP - 2.9))):
        B.box(Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)), -half, half, front + .1, back, low, top, 'concrete', GRAVEL); B.box(Frame((0, 0, 0), (1, 0, 0), (0, 1, 0)), -half, half, front + .06, front + .1, low, top - .02, 'rubble', WALL * .45)
        if B.detail < 3:
            r = np.random.default_rng(12 + tier); z = low
            while z < top - .1:
                h = min(r.uniform(.3, .52), top - z); x = -half
                while x < half - .05:
                    l = min(r.uniform(.35, 1.0), half - x); l = half - x if half - x - l < .25 else l; c = WALL * r.uniform(.7, 1.12) * (1, r.uniform(.96, 1.02), r.uniform(.86, 1.)); g = .012
                    B.box(Frame((0, front + .1, 0), (1, 0, 0), (0, 0, 1)), x + g, x + l - g, z + g, z + h - g, 0, r.uniform(.08, .22), 'rubble', c); x += l
                z += h
    # The raised part, two steps, the great stone, the slab behind it.
    for i, (a, b, c) in enumerate(((4.4, -.6, 3.8), (3.9, 0, 3.7))):
        B.box(up, -a, a, b, c, i * .2, .2 + i * .2, 'ashlar', PALE)
    B.box(up, -1.5, 1.5, 1.5, 3.1, .4, 1.1, 'ashlar', GRANITE); stone(B, (0, 2.3, TOP + 1.1), 1.9, .85, 3.1, 5, GRANITE)
    face = Frame((0, 1.88, TOP + 2.55), (1, 0, 0), (0, .06, 1)); B.box(face, -.34, .34, -.95, 1.05, -.05, .03, 'ashlar', DARK)
    if B.fine(.03):              # an incense stand and vases before it
        B.box(up, -.55, .55, .55, .95, .4, 1.0, 'ashlar', GRANITE); B.lathe((0, .75), [(.10, 0), (.16, .08), (.15, .16), (.13, .16)], B.round(16, 6), 'copper', BRONZE, z=TOP + 1.0)
        for s in (-1, 1):
            B.lathe((s * 1.0, .8), [(.09, 0), (.12, .2), (.08, .38), (.11, .42)], B.round(14, 6), 'ashlar', DARK, z=TOP + .4)
    B.box(up, 2.0, 3.6, 3.15, 3.4, .4, 1.9, 'ashlar', DARK); B.box(up, 1.9, 3.7, 3.05, 3.5, .4, .55, 'ashlar', GRANITE)
    # The bell in its frame of posts.
    for x, y in ((-6.6, 1.2), (-5.2, 1.2), (-6.6, 2.6), (-5.2, 2.6)):
        B.beam((x, y, TOP), (x, y, TOP + 2.3), .13, .13, 'wood', WOOD)
    for y in (1.2, 2.6):
        B.beam((-6.9, y, TOP + 2.3), (-4.9, y, TOP + 2.3), .13, .16, 'wood', WOOD)
    B.beam((-5.9, 1.0, TOP + 2.42), (-5.9, 2.8, TOP + 2.42), .12, .14, 'wood', WOOD); gable(B, (-5.9, 1.9, TOP + 2.5), 2.5, 2.3, .62)
    B.lathe((-5.9, 1.9), [(.30, 0), (.33, .02), (.29, .25), (.26, .55), (.17, .68), (.03, .72), (.03, .84)], B.round(28, 8), 'copper', BRONZE, z=TOP + 1.4)
    # The hut.
    h = Frame((8.6, 1.2, TOP), (1, 0, 0), (0, 1, 0)); B.box(h, -2.3, 2.3, -1.8, 1.8, 0, 2.3, 'wood', OLD); gable(B, (8.6, 1.2, TOP + 2.3), 5.4, 4.6, 1.3)
    wall = Frame((8.6, -.6, TOP), (1, 0, 0), (0, 0, 1)); B.box(wall, -.5, .5, .05, 1.95, 0, .05, 'wood', WOOD * .8)
    for x in (-1.5, 1.5):
        B.box(wall, x - .45, x + .45, .95, 1.75, 0, .04, 'glass', srgb('#4a5350'))
    if B.fine(.05):
        r = np.random.default_rng(8)
        for x in np.arange(-2.3, 2.3, .2):
            if abs(x + .1) > .6 and abs(abs(x + .1) - 1.5) > .56:
                B.box(wall, x + .008, x + .19, 0, 2.28, 0, .022, 'wood', OLD * r.uniform(.8, 1.2))
    # Kannon, higher on the slope: a pale figure on a block, no features.
    z = ground(9); k = Frame((-3.5, 9, 0), (1, 0, 0), (0, 1, 0)); B.box(k, -.6, .6, -.6, .6, z - 1.2, z + .7, 'ashlar', GRANITE); B.lathe((-3.5, 9), [(.42, 0), (.45, .1), (.30, .2), (.34, .5), (.30, 1.1), (.33, 1.5), (.27, 1.75), (.10, 1.86), (.13, 1.96), (.14, 2.1), (.09, 2.24), (.0, 2.3)], B.round(28, 8), 'ashlar', PALE, z=z + .7)
    # Stairs of the path beside the walls: logs set into the slope, a rope on posts beside them.
    for i in range(24):
        y = y0 - 1.9 - i * .42; x = w + 1.2 + .4 * math.sin(i * .35); z = ground(y) + .05
        if B.detail < 3:
            B.tube([(x - .75, y, z), (x + .75, y, z)], .075, B.round(8, 5), 'wood', WOOD * (.85 + .3 * ((i * 7) % 5) / 5), caps=True)
        if i % 4 == 0:
            B.beam((x + .95, y, z - 1), (x + .95, y, z + .95), .08, .08, 'wood', OLD)


def gable(B, at, w, d, h):
    """A roof of dull sheet metal, ridge along x."""
    x, y, z = at; t = .06
    for s in (-1, 1):
        a, b = np.array([x, y + s * d / 2, z - .1]), np.array([x, y, z + h]); u = b - a; l = np.linalg.norm(u); f = Frame(a, (s * -1., 0, 0) if s > 0 else (1, 0, 0), u / l); B.box(f, -w / 2, w / 2, 0, l, -t, 0, 'seam', ROOF, back=True)
    for s in (-1, 1):
        f = Frame((x + s * (w / 2 - .35), y, z), (0, s, 0), (0, 0, 1)); B.slab(f, [(-d / 2 + .3, 0), (d / 2 - .3, 0), (0, h - .16)], -.05, 0, 'wood', OLD)
