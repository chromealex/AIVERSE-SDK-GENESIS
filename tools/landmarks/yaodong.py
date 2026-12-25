"""Cave houses cut into a cliff of loess, yaodong, as people of the Wei valley lived in 1556 and some live now; those of the left end have fallen in. This is a likeness of the kind and not
a known place: the mark says so. Seven rooms three metres wide under round vaults, the cliff twelve metres high, sizes by common descriptions. The model looks to its south."""
import math

import numpy as np

from kit import Frame, arch, srgb
from ruin import heap

LOESS, DARKER, BRICK, WOOD, PAPER = srgb('#6f5a3b'), srgb('#5b4a31'), srgb('#7f7a72'), srgb('#5d4632'), srgb('#968c74')


def build(B):
    n = B.round(20, 8); W, H = 30., 12.; r = np.random.default_rng(8); k = 121 if B.fine(.2) else 61 if B.fine(.5) else 25; m = 25 if B.fine(.2) else 13 if B.fine(.5) else 6
    X = np.linspace(-W, W, k); T = np.linspace(0, 1, m); ph = r.uniform(0, 6.3, 12)
    noise = lambda x, z: .2 * np.sin(x * .9 + ph[0] + .3 * z) + .1 * np.sin(x * 2.3 + ph[1]) * (.4 + .6 * np.sin(z * .5 + 1)) + .05 * np.sin(x * 5.1 + ph[2] + z * .4)
    top = lambda x: H * (1 - .55 * np.clip((np.abs(x) - 20) / 10, 0, 1) ** 2) + .4 * np.sin(x * .5 + ph[3])
    back = 0 if B.fine(.2) else .2 if B.fine(.5) else .5      # a coarse level casts the shadow of a fine one: before it, it would lay black patches on it
    face = lambda x, z: .12 * z + (noise(x, z) + back) * np.clip((z - 4.2) / 2, 0, 1) + 9 * np.clip((np.abs(x) - 20) / 10, 0, 1) ** 2
    rooms = [(-17.5, 1), (-12.6, 1), (-7.4, 0), (-2.5, 0), (2.4, 0), (7.3, 0), (12.2, 0), (17.1, 0)]; f = Frame((0, 0, 0), (1, 0, 0), (0, 0, 1)); L = 4.2
    # Below, a dressed face with the openings; above it the raw cliff, then the field on top falling back to the ground.
    P = np.stack([np.broadcast_to(X, (m, k)), face(X, L + (top(X) - L) * T[:, None]), L + (top(X) - L) * T[:, None]], -1); shade = np.where(np.sin(P[..., 2:3] * 2.1 + .4 * np.sin(P[..., 0:1] * .3)) > .55, .86, 1.) * (1 + .08 * np.sin(P[..., 0:1] * 1.7)); B.grid(P, P[..., [0, 2]], 'concrete', np.array(LOESS) * shade, True)
    D = np.linspace(0, 1, 9); y0 = face(X, top(X)); Q = np.stack([np.broadcast_to(X, (9, k)), y0 + (30 - y0) * D[:, None], top(X) * (1 - D[:, None] ** 2)], -1); B.grid(Q, Q[..., [0, 1]], 'concrete', srgb('#5f5a3a'), True)
    for s in (-1, 1):
        x = s * W; zs = np.linspace(0, float(top(np.array(x))), 5); c = [(x, float(face(np.array(x), z)), z) for z in zs]; b = (x, 30., 0.)
        for p, q in zip(c, c[1:]):
            t = [p, b, q] if s > 0 else [p, q, b]; a = np.array(t, float); nn = np.cross(a[1] - a[0], a[2] - a[0]); B.add(a, nn / np.linalg.norm(nn), a[:, 1:], [(0, 1, 2)], 'concrete', LOESS)
    outline = [(-W, .03), (W, .03), (W, L), (-W, L)]; base = Frame((0, 0, 0), (1, 0, 0), (0, 0, 1)); holes = [arch(3.1, 1.75, x, .05, n) for x, _ in rooms]
    B.box(base, -W, W, 0, .03, -.5, 0, 'concrete', LOESS); lower = np.array([[x, float(face(np.array(x), L)), L] for x in X])
    B.face(base, outline, holes, 0, 'concrete', LOESS)
    for p, q in zip(lower, lower[1:]):      # the ledge between the two
        B.quad((p[0], 0, L), (q[0], 0, L), (q[0], q[1], L), (p[0], p[1], L), 'concrete', DARKER)
    for (x, fallen), h in zip(rooms, holes):
        deep = 6.5 if not fallen else 3.; B.sides(base, h, -deep, 0, 'concrete', DARKER, True); B.face(base, h, (), -deep, 'concrete', np.array(DARKER) * .6)
        if fallen:
            heap(B, (x, -.8), 2.6, 2.4, 1.9, 60, int(x * 10) % 97, 'concrete', LOESS, (.15, 1.1)); continue
        g = f.move(z=-.28); o = arch(3.1, 1.75, x, .05, n); w = 3.1      # brick below, a lattice under the arch, a plank door
        B.box(g, x - 1.5, x + .35, 0, .95, -.25, 0, 'brick', BRICK); B.box(g, x + .45, x + 1.42, 0, 2.1, -.12, -.04, 'wood', np.array(WOOD) * r.uniform(.8, 1.2)); B.face(g, [(a, max(b, .95)) for a, b in o], (), -.14, 'paint', PAPER)
        for q in ((x + .4, 0, 2.2), (x + 1.45, 0, 2.2)):
            B.box(g, q[0] - .05, q[0] + .05, q[1], q[2], -.14, .02, 'wood', WOOD)
        B.box(g, x - 1.52, x + 1.52, 2.15, 2.27, -.14, .02, 'wood', WOOD); B.box(g, x - 1.5, x + .4, .95, 1.05, -.2, .06, 'wood', WOOD)
        if B.fine(.08):
            for t in np.arange(-1.4, .4, .2):
                B.box(g, x + t, x + t + .035, 1.05, 2.15, -.14, -.05, 'wood', WOOD)
            for t in np.arange(1.2, 2.15, .2):
                B.box(g, x - 1.5, x + .4, t, t + .035, -.14, -.06, 'wood', WOOD)
            for t in np.arange(-1.2, 1.3, .24):
                top_ = 1.77 + math.sqrt(max(0, 1.5 ** 2 - t * t)); B.box(g, x + t, x + t + .035, 2.27, top_, -.14, -.05, 'wood', WOOD)
        o2 = arch(3.7, 1.75, x, .05, n); i2 = arch(3.1, 1.75, x, .05, n); B.slab(f, [o2[1], *o2[2:], o2[0], i2[0], *i2[:1:-1], i2[1]], 0, .1, 'brick', BRICK)
        B.box(f, x + 1.9, x + 2.3, 3.4, 3.6, 0, .02, 'concrete', DARKER)
    B.quad((-22, -9, .04), (22, -9, .04), (22, 0, .04), (-22, 0, .04), 'concrete', srgb('#6b5a3f'))      # the trodden yard and its low wall
    for a, b in ((-22, -3), (1.5, 22)):
        B.prism([(a, -9.4), (b, -9.4), (b, -9), (a, -9)], 0, 1.3, 'concrete', LOESS)
    heap(B, (-15, -2.6), 7.5, 3.4, 1.6, 160, 77, 'concrete', LOESS, (.2, 1.6))
