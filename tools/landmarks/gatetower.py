"""A tower of the Golden Gate Bridge (goldengate.py): x across the bridge, y along it, z above the sea."""
from goldengate import *

FAR = True
# Height of a stage and the crossed oblongs of its plan, half widths across and along.
STAGES = ((13, 21, ((4.8, 2.9), (3.9, 5.0), (2.65, 7.9))), (21, 74.3, ((3.9, 2.0), (2.8, 3.65), (1.65, 6.9))), (74.3, 123, ((3.9, 2.0), (2.8, 3.7), (1.65, 5.95))), (123, 162, ((3.7, 1.9), (2.75, 2.8), (1.65, 4.8))), (162, 195, ((2.85, 1.8), (1.7, 4.75))), (195, 224.2, ((2.2, 1.7), (1.7, 3.8))))
STRUTS = ((109.2, 123, 2.0), (148, 161.5, 1.85), (182.6, 194, 1.7), (212.6, 224, 1.6))      # bottom, top, half its thickness


def build(B):
    at = Piece(TOWER); at.s0 = TOWER; h = high(TOWER)
    for k in (-1, 1):
        for z0, z1, plan in STAGES:
            last = z1 > 200; B.prism(stepped(plan, k * X), z0, z1, S, RED, False); z = z1; cap = [(a + .22, b + .22) for a, b in plan]
            if B.fine(.3):      # the band of plates under each step
                B.prism(stepped(cap, k * X), z1 - 1.5, z1 - .1, S, RED)
            B.prism(stepped([(a + .02, b + .02) for a, b in plan], k * X), z1 - .1, z1, S, RED)
            if B.fine(.3) and z0 > 20:      # upright ribs on the plates
                for (a, b), (c, d) in zip(plan, plan[1:]):
                    for q in (-1, 1):
                        for r in (-1, 1):
                            u = (c + a) / 2; B.beam((k * X + r * u, q * (b + .06), z0 + .4), (k * X + r * u, q * (b + .06), z1 - 1.6), .22, .14, S, RED, up=(0, 1, 0))
                a, b = plan[-1]
                for q in (-1, 1):
                    for r in (-.55, .55):
                        B.beam((k * X + r * a, q * (b + .07), z0 + .4), (k * X + r * a, q * (b + .07), z1 - 1.6), .3, .16, S, RED, up=(0, 1, 0))
        # The saddle of the cable under its hood, the lamp for aircraft over it.
        B.prism(stepped(((1.5, 2.3), (1.15, 3.4)), k * X), 224.2, 226.3, S, RED); B.prism(stepped(((.95, 1.2), (.7, 1.9)), k * X), 226.3, 227.4, S, RED)
        if B.fine(.3):
            B.lathe((k * X, 0), [(.12, 0), (.12, 1.6), (.3, 1.7), (.3, 2.3), (.1, 2.45)], B.round(10, 5), S, RED, z=227.4); B.lathe((k * X, 0), [(.31, 1.75), (.31, 2.25)], B.round(10, 5), 'paint', srgb('#ff3020'), gloss=0., z=227.4)
            for q in (-1, 1):
                for r in (-1, 1):
                    B.beam((k * X + r * 1.6, q * 3.7, 224.2), (k * X + r * 1.6, q * 3.7, 225.3), .07, .07, S, RED)
                B.beam((k * X - 1.6, q * 3.7, 225.3), (k * X + 1.6, q * 3.7, 225.3), .07, .07, S, RED)
    for z0, z1, t in STRUTS:      # over the road: smooth plates with flutes, stepped brackets in the corners
        i = sum(z1 > s[1] + .5 for s in STAGES); x = X - STAGES[i][2][0][0] + .3; f = Frame((0, 0, 0), (1, 0, 0), (0, 0, 1)); w = lambda a, y0, y1, d: [B.quad(*([(-a * q, -d * q, y0), (a * q, -d * q, y0), (a * q, -d * q, y1), (-a * q, -d * q, y1)]), S, RED) for q in (1, -1)]
        steps = [(x, z1 - .05), (-x, z1 - .05)]; low = [(-x, z0 - 6.4), (-x + 1., z0 - 6.4), (-x + 1., z0 - 4.), (-x + 1.75, z0 - 4.), (-x + 1.75, z0 - 2.3), (-x + 2.9, z0 - 2.3), (-x + 2.9, z0 - 1.1), (-x + 4.6, z0 - 1.1), (-x + 4.6, z0)]
        if z0 > 200:
            low = [(a if a == -x else -x + (a + x) * .7, z0 + (b - z0) * .6) for a, b in low]
        o = low + [(-a, b) for a, b in low[::-1]] + steps
        for q in (1, -1):
            g = Frame((0, 0, 0), (q, 0, 0), (0, 0, 1)); B.slab(g, o, 0., t, S, RED)
            if B.fine(.3):      # raised borders and a row of upright flutes that grow towards the middle
                for a, b in ((z0 + .5, z0 + 1.7), (z1 - 1.8, z1 - .5)):
                    B.box(g, -x, x, a, b, t, t + .22, S, RED)
                n = 13
                for j in range(n):
                    u = (j - (n - 1) / 2) / n * 2 * (x - 1.6); c = abs(j - (n - 1) / 2) / n; B.box(g, u - .42, u + .42, z0 + 2.4 + 3. * c, z1 - 2.5 - 1.5 * c, t, t + .3, S, RED)
                    if B.fine(.15):
                        B.box(g, u - .16, u + .16, z0 + 2.8 + 3. * c, z1 - 2.9 - 1.5 * c, t + .3, t + .42, S, RED)
        if z0 > 200 and B.fine(.3):
            for q in (-1, 1):
                for a in np.linspace(-x, x, 9):
                    B.beam((a, q * 1.4, z1), (a, q * 1.4, z1 + 1.1), .07, .07, S, RED)
                B.beam((-x, q * 1.4, z1 + 1.1), (x, q * 1.4, z1 + 1.1), .07, .07, S, RED)
            B.lathe((0, 0), [(.5, 0), (.5, .5), (.75, .7), (.75, 1.9), (.4, 2.2)], B.round(12, 5), S, RED, z=z1); B.lathe((0, 0), [(.76, .9), (.76, 1.8)], B.round(12, 5), 'paint', srgb('#ff3020'), gloss=0., z=z1)
    # Below the road: two fields braced crosswise between three struts.
    x = X - 2.6
    for z0, z1 in ((21.5, 26), (47.6, 52), (69.5, 74)):
        for q in (1, -1):
            B.box(Frame((0, 0, 0), (q, 0, 0), (0, 0, 1)), -x, x, z0, z1, 0., 1.9, S, RED)
        B.quad((-x, -1.9, z1), (x, -1.9, z1), (x, 1.9, z1), (-x, 1.9, z1), S, RED); B.quad((-x, 1.9, z0), (x, 1.9, z0), (x, -1.9, z0), (-x, -1.9, z0), S, RED)
        if B.fine(.3):
            for q in (1, -1):
                for u in np.linspace(-x + 2, x - 2, 7):
                    B.box(Frame((0, 0, 0), (q, 0, 0), (0, 0, 1)), u - .3, u + .3, z0 + .5, z1 - .5, 1.9, 2.1, S, RED)
    for z0, z1 in ((26, 47.6), (52, 69.5)):
        for a, b in (((-x, z0), (x, z1)), ((x, z0), (-x, z1))):
            for y in (-1.25, 1.25) if B.detail < 3 else (0,):
                B.beam((a[0], y, a[1]), (b[0], y, b[1]), 1. if B.detail < 3 else 2.8, 2.2, S, RED, up=(0, 1, 0)) if B.detail > 2 else B.beam((a[0], y, a[1]), (b[0], y, b[1]), 2.1, .9, S, RED, up=(0, 1, 0))
        if B.fine(.5):
            m = (z0 + z1) / 2
            for y in (1.72, -1.72):
                o = [(-2.6, m), (0, m - 2.4), (2.6, m), (0, m + 2.4)]; B.quad(*[(a, y, b) for a, b in (o if y < 0 else o[::-1])], S, RED)
    # The pier: concrete with rounded ends, wider at the water.
    for z0, z1, g in ((-30, 4.6, 1.6), (4.6, 12.2, .4), (12.2, 13, .9)):
        c = [(10.2, -18.5), (10.2, 18.5), (6, 21.2), (-6, 21.2), (-10.2, 18.5), (-10.2, -18.5), (-6, -21.2), (6, -21.2)]; B.prism([(-b * (1 + g / 21), a * (1 + g / 10)) for a, b in c], z0, z1, 'concrete', STONE)
    # The walk goes round the legs on a platform.
    for k in (-1, 1):
        plan = [(k * 12.4, -10.2), (k * 17., -10.2), (k * 20., -6.8), (k * 21.2, -2.2), (k * 21.2, 2.2), (k * 20., 6.8), (k * 17., 10.2), (k * 12.4, 10.2)]; o = plan if k > 0 else plan[::-1]; hole = stepped(STAGES[2][2], k * X)
        B.prism(o, h - 1.5, h - .5, S, RED, False)
        for z, s in ((h - .5, 1), (h - 1.5, -1)):
            f = Frame((0, 0, z), (1, 0, 0), (0, s, 0)); B.face(f, [(a, s * b) for a, b in o], [[(a, s * b) for a, b in hole]], 0, 'concrete' if s > 0 else S, GREY if s > 0 else RED)
        railing(B, lambda x, s, z: np.array([x, s - TOWER, h + z]), [(k * (abs(a) - .12), TOWER + b) for a, b in [(k * 13.4, -10.1)] + plan[1:-1] + [(k * 13.4, 10.1)]][::1], k)
        if B.fine(.5):
            for y in (-8, -4, 0, 4, 8):
                r = 20.6 if abs(y) < 5 else 18.; B.beam((k * 16.5, y, h - 5.5), (k * r, y, h - 1.5), .3, .3, S, RED, up=(0, 1, 0))
    for y in (-1, 1):      # the ends of the stiffening trusses lean on the legs
        for k in (-1, 1):
            B.beam((k * X, y * 5.9, h - .5), (k * X, y * 10.4, h - .5), .8, .8, S, RED); B.beam((k * X, y * 6.8, h - 8.12), (k * X, y * 10.4, h - 8.12), .8, .7, S, RED); B.beam((k * X, y * 10.4, h - .5), (k * X, y * 6.9, h - 8.), .6, .6, S, RED, up=(1, 0, 0))
    for k in (-1, 1):
        hangers(B, at, TOWER - 11, TOWER + 11) if k > 0 else None
