"""The southern approach of the Golden Gate Bridge: two pairs of pylons, the arch over Fort Point, the anchorage and the viaduct (goldengate.py)."""
from goldengate import *

FAR = True
MID = 1150.
GROUND = lambda s: float(np.interp(s, [985, 1040, 1100, 1140, 1170, 1200, 1230, 1260, 1290, 1320], [1, 3.4, 5.5, 9.5, 13.5, 23, 33, 41, 48, 55]))


def build(B):
    at = Piece(MID); h = high(PYLON)
    for s0, s1, top in ((979, 989, high(985) + 8.6), (1092.5, 1102.5, high(1098) + 8.)):
        for k in (-1, 1):
            a, b = sorted((k * 14.35, k * 18.6)); pylon(B, at, a, b, s0, s1, -4, top)
        concrete(B, at, -14.35, 14.35, s0 + 2, s1 - 2, -4, high((s0 + s1) / 2) - 9.2); stiffening(B, at, s0 - 6 if s0 < 1000 else s0, s1, lamps=False)
    stiffening(B, at, 989, 1092.5, lamps=True)
    # The arch: two ribs of lattice, posts from them to the trusses.
    n = 14; s = np.linspace(990, 1091.5, n + 1); mid, half = 1040.75, 50.75; out = lambda v: 20.5 + 34.6 * (1 - ((v - mid) / half) ** 2); inn = lambda v: 12.5 + 36.6 * (1 - ((v - mid) / half) ** 2)
    for k in (-1, 1):
        x = k * X; m = (k, 0, 0); P = lambda v, z: at(x, v, z, False)
        for i in range(n):
            a, b = s[i], s[i + 1]
            for f in (out, inn):
                B.beam(P(a, f(a)), P(b, f(b)), 1., .9, S, RED)
            u, v = (a, b) if i < n / 2 else (b, a); truss(B, P(u, out(u)), P(v, inn(v)), .7, .6, m, RED)
            if i:
                truss(B, P(a, inn(a)), P(a, out(a)), .7, .6, m, RED); low = high(a) - 8.6
                if low - out(a) > .8:
                    truss(B, P(a, out(a)), P(a, low), .8, .7, m, RED)
                    if B.detail < 4 and i + 1 < n and high(b) - 8.6 - out(b) > 6:
                        c = min(low, out(a) + 99); cross(B, P(a, max(out(a), out(b))), P(b, max(out(a), out(b))), P(b, high(b) - 8.6), P(a, c), .45, .3, RED, sub=False)
    for i in range(1, n, 1 if B.detail < 3 else 3):
        a = s[i]
        if B.detail < 4:
            truss(B, at(-X, a, out(a), False), at(X, a, out(a), False), .7, .5, (0, 0, 1), RED); cross(B, at(-X, a, inn(a), False), at(X, a, inn(a), False), at(X, a, out(a), False), at(-X, a, out(a), False), .5, .4, RED, sub=False)
            if high(a) - 8.6 - out(a) > 7:
                cross(B, at(-X, a, out(a), False), at(X, a, out(a), False), at(X, a, high(a) - 8.6, False), at(-X, a, high(a) - 8.6, False), .55, .4, RED, sub=False)
    # The anchorage that holds the cables and the viaduct on its trestles.
    concrete(B, at, -14.5, 14.5, 1102.5, 1164, -2, 19); concrete(B, at, -17.5, 21.5, 1164, 1201, 0, 27); concrete(B, at, -12, 12, 1108, 1158, 19, 24)
    if B.fine(.3):
        for v in np.arange(1106, 1162, 6.):
            for k in (-1, 1):
                concrete(B, at, *sorted((k * 14.5, k * 15.1)), v, v + 1.6, -2, 17.6)
    stiffening(B, at, 1102.5, 1300)
    for v, z in ((1131, 24.), (1182, 27.), (1222, GROUND(1222)), (1262, GROUND(1262))):
        trestle(B, at, v, z - (1.5 if v > 1200 else 0))
    concrete(B, at, -13.2, 13.2, 1299, 1324, 38, high(1300) - .6, top=False); concrete(B, at, -14.4, -13.4, 1296, 1324, 38, high(1300) + 1.2); concrete(B, at, 13.4, 14.4, 1296, 1324, 38, high(1300) + 1.2)
