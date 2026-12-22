"""The wooden chapel beside the Transfiguration cathedral in Tver: ochre boards between pale corner stones, a brown roof in two steps, a small gilded dome. Plan from the map, the rest by photographs."""
import math

from facade import *
from kit import Frame, arch, grow, rect, ring, srgb, wall
from russian import cross, onion

BOARD, PALE, ROOF, BASE, GOLD = srgb('#b98a55'), srgb('#d9cfb4'), srgb('#4d3a35'), srgb('#6d6058'), srgb('#e0b04a')


def build(B):
    r = lambda a, b=None: [(-a, -(b or a)), (a, -(b or a)), (a, b or a), (-a, b or a)]; H = 3.9; p = r(2.55, 2.15); B.prism(r(3.3, 2.9), -.6, .22, 'ashlar', BASE); B.prism(r(2.68, 2.28), .22, .6, 'ashlar', BASE)
    for i, (a, b) in enumerate(zip(p, p[1:] + p[:1])):
        f, l = wall(a, b); door = i == 0; o = arch(1.2, 1.75, 0, .6, B.round(12, 5)) if door else rect(1.5, 1.25, 0, 1.75); B.sides(f, o, -.14, 0, 'wood', PALE, True); B.face(f, o, (), -.14, 'wood' if door else 'glass', srgb('#54402e') if door else PANE); B.face(f, rect(l, H), [o], 0, 'wood', BOARD)
        if B.fine(.04):
            [B.box(f, -l / 2, l / 2, y, y + .15, 0, .025, 'wood', BOARD) for y in [.62 + .17 * k for k in range(6)] + [3.1 + .17 * k for k in range(3)]] if not door else None
        if B.fine(.1):
            for s in (-1, 1):
                for k in range(9):
                    w = .36 if k % 2 else .24; B.box(f, *sorted((s * l / 2 + s * .05, s * (l / 2 - w))), .6 + .34 * k, .6 + .34 * (k + 1) - .03, 0, .07, 'plaster', PALE)
            if not door:
                B.slab(f, rect(1.9, 1.65, 0, 1.55), 0, .08, 'plaster', PALE, [o]); [B.box(f, x - .025, x + .025, 1.75, 3., -.14, -.06, 'paint', PALE) for x in (-.4, 0, .4)]; [B.box(f, -.75, .75, y - .025, y + .025, -.14, -.07, 'paint', PALE) for y in (2.17, 2.6)]; B.slab(f, [(-1.1, 3.25), (1.1, 3.25), (0, 3.62)], 0, .14, 'plaster', PALE)
            else:
                B.hood(f, [(.95, .6)] + [(x * 1.58, .6 + 1.75 + (y - 2.35) * 1.4) for x, y in o[2:]] + [(-.95, .6)], [(.6, .6)] + o[2:] + [(-.6, .6)], 0, .1, 'plaster', PALE); [B.box(f, -1.3 + .2 * k, 1.3 - .2 * k, 0, .2 * (k + 1), 0, 1.5 - .35 * k, 'ashlar', BASE) for k in range(3)]
    B.moulding(p, [(0, H - .5), (.1, H - .45), (.12, H - .2), (.35, H), (.75, H + .02), (.78, H + .1), (.2, H + .5), (-.45, H + 1.15), (-.85, H + 1.85)], 'seam', ROOF); q = grow(p, -.85); q = [tuple(v) for v in q]
    B.prism(q, H + 1.85, H + 2.35, 'wood', PALE, False); B.moulding(q, [(0, H + 2.3), (.3, H + 2.35), (.3, H + 2.42), (-.5, H + 2.95), (-1.0, H + 3.25)], 'seam', ROOF)
    for a, b in zip(q, q[1:] + q[:1]):      # dormers with a round light
        if B.fine(.2):
            f, l = wall(a, b, H + 1.); f = f.move(0, 0, .35); B.slab(f, [(-.5, -.2), (.5, -.2), (.5, .45), (0, .95), (-.5, .45)], -1., 0, 'wood', PALE); B.face(f, [(.24 * math.cos(t), .3 + .24 * math.sin(t)) for t in [2 * math.pi * k / 12 for k in range(12)]], (), .02, 'glass', PANE); [B.quad(*(lambda v: v if s < 0 else v[::-1])([f(s * .62, .3, .1), f(0, 1.04, .1), f(0, 1.04, -1.), f(s * .62, .3, -1.)]), 'seam', ROOF) for s in (1, -1)]
    z = H + 3.2; B.prism(ring(8, .46, math.pi / 8), z - .3, z + .95, 'plaster', PALE); B.moulding(ring(8, .46, math.pi / 8), [(0, z + .75), (.12, z + .85), (.12, z + .95), (-.1, z + 1.)], 'gold', GOLD); rr, zz, _ = onion(.62, 1.25, B.round(24, 7)); B.lathe((0, 0), [(a, z + .95 + b) for a, b in zip(rr, zz)], B.round(28, 8), 'gold', GOLD); cross(B, 0, 0, z + 2.28, 1.15, 0)
