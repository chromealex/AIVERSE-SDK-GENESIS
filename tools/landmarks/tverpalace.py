"""The travelling palace of Catherine II in Tver (Nikitin, Kazakov, Rossi, Rezanov) as restored by 2017. The outline is the map's: a house of 66 m to the garden and the Volga (plus x), two wings and
two pavilions with domes round a court open to the cathedral. Heights are measured on photographs against the map's widths: 9.6 m to the cornice of the wings, 14.2 of the middle, 28 to the stars."""
import math

import numpy as np

from facade import *
from gothic import balustrade, figure, shaft
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

WALL, WHITE, ROOF, STONE, IRON = srgb('#d3b36d'), srgb('#ebe8df'), srgb('#40694a'), srgb('#a8a297'), srgb('#26282a')
JOINT, RIDGE, GOLD, DOOR = srgb('#c9c3b4'), srgb('#385c41'), srgb('#d9b45a'), srgb('#4c3a2c')
TURN = math.radians(83.6)
# The house and the wings on the map, metres to the east and north of the middle, counterclockwise from the southern end of the eastern wing.
PLAN = [(32.3, -28.), (35.9, -4.3), (41.4, 39.2), (-24.5, 46.7), (-34.3, 7.8), (-36.9, -20.), (-26.4, -20.9), (-23.3, -1.), (-19.9, 20.9), (-15.7, 20.9), (-11.3, 24.4), (-10.5, 28.1), (22.2, 24.8), (22.5, 20.9), (25.9, 17.6), (24.5, 6.), (23.7, -6.8), (20.9, -27.)]
MIDDLE = [(-2.6, 43.9), (19.6, 41.4)]      # the ends of the part with three floors on the line of the garden front
HIGH, TOP = 9.6, 14.2


def at(p):
    e, n = p; return e * math.cos(TURN) + n * math.sin(TURN), -e * math.sin(TURN) + n * math.cos(TURN)


def bands(B, f, l, y0, y1, holes, step=.46, color=WHITE):
    """Rustication: white courses with deep joints between them, broken by the windows."""
    if not B.fine(.12):      # from afar one white sheet
        if B.detail < 3:
            B.face(f, [(-l / 2, y0), (l / 2, y0), (l / 2, y1), (-l / 2, y1)], [h for h in holes], .05, 'lime', color)
        return
    B.face(f, [(-l / 2, y0), (l / 2, y0), (l / 2, y1), (-l / 2, y1)], [h for h in holes], .02, 'lime', JOINT)
    q = [(min(x for x, _ in h), max(x for x, _ in h), min(y for _, y in h), max(y for _, y in h)) for h in holes]; n = max(1, round((y1 - y0) / step)); s = (y1 - y0) / n
    for k in range(n):
        a, b = y0 + k * s, y0 + (k + 1) * s - .055; x = -l / 2 - .07
        for u, v, lo, hi in sorted(q) + [(l / 2 + .07, 0, -9, 99)]:
            if lo - .05 < b and hi + .05 > a:
                if u - x > .05:
                    B.box(f, x, u - (.02 if u < l / 2 else 0), a, b, 0, .07, 'lime', color)
                x = v + .02


def window(B, f, x, y, w, h, round_=False, hood=0):
    """An opening in a white frame with a sill; hood 1: a small cornice, 2: a pediment."""
    o = opening(B, f, x, y, w, h, WHITE, round_, .28, .2, (2, 3 if h > 1.9 else 2), stuff='lime'); t = y + h + (w / 2 if round_ else 0)
    if B.fine(.2):
        B.box(f, x - w / 2 - .32, x + w / 2 + .32, y - .22, y - .04, 0, .2, 'lime', WHITE)
        if hood:
            B.box(f, x - w / 2 - .3, x + w / 2 + .3, t + .3, t + .5, 0, .26, 'lime', WHITE); [B.box(f, x + s * (w / 2 + .12) - .12, x + s * (w / 2 + .12) + .12, t - .15, t + .3, 0, .18, 'lime', WHITE) for s in (-1, 1)]
        if hood == 2:
            B.slab(f, [(x - w / 2 - .45, t + .5), (x + w / 2 + .45, t + .5), (x, t + 1.15)], 0, .3, 'lime', WHITE)
    return o


def pilaster(B, f, x, y0, y1, w=.62, deep=.16):
    if B.fine(.25):
        B.box(f, x - w / 2, x + w / 2, y0, y1, 0, deep, 'lime', WHITE); B.box(f, x - w / 2 - .09, x + w / 2 + .09, y0, y0 + .35, 0, deep + .07, 'lime', WHITE); B.box(f, x - w / 2 - .06, x + w / 2 + .06, y1 - .42, y1 - .3, 0, deep + .05, 'lime', WHITE); B.box(f, x - w / 2 - .13, x + w / 2 + .13, y1 - .16, y1, 0, deep + .1, 'lime', WHITE)


def cornice(B, p, z, out=.62, teeth=True):
    B.moulding(p, [(0, z - 1.05), (.1, z - 1.), (.1, z - .72), (.24, z - .62), (.24, z - .42), (out - .08, z - .28), (out, z - .2), (out, z), (0, z + .06)], 'lime', WHITE)
    if teeth and B.fine(.17):
        for a, b in zip(p, list(p[1:]) + [p[0]]):
            f, l = wall(a, b, z)
            for k in range(int(l / .55)):
                x = -l / 2 + .28 + k * .55; B.box(f, x - .11, x + .11, -.44, -.25, .2, .45, 'lime', WHITE)


def pipe(B, f, x, h):
    if B.fine(.1):
        B.tube([f(x, h - .35, .62), f(x, h - .9, .2), f(x, .35, .2), f(x, .12, .42)], .065, 6, 'seam', WHITE)


def cap(B, x, y, z, w=.9, d=.6, h=1.5):
    """A chimney under a small green roof."""
    if B.detail < 3:
        c, s = math.cos(TURN), math.sin(TURN); r = lambda k: [(x + u * k + 0, y + v * k) for u, v in ((-w / 2, -d / 2), (w / 2, -d / 2), (w / 2, d / 2), (-w / 2, d / 2))]
        B.prism(r(1), z - 1.4, z + h, 'lime', WALL, False); B.moulding(r(1), [(0, h + z - .25), (.09, h + z - .2), (.09, h + z - .05), (.16, h + z), (.16, h + z + .06), (-min(w, d) * .45, h + z + .42)], 'seam', RIDGE)


def dormer(B, f, y, r=.95, deep=3.2):
    """A round window in a small vault on the roof."""
    n = B.round(14, 5); o = arc(r, 0, math.pi, n, 0, y); B.slab(f, [(-r, y - 1.1)] + [(r, y - 1.1)] + o, -deep, 0, 'lime', WHITE); q = arc(r * .52, 0, 2 * math.pi, 16 if B.detail < 2 else 8, 0, y + .08)[:-1]; B.face(f, q, (), .03, 'glass', PANE); B.hood(f, arc(r + .16, 0, math.pi, n, 0, y), arc(r - .06, 0, math.pi, n, 0, y), -deep, .16, 'seam', ROOF)


def low(B, a, b, bays, middle=(), white=(), hood=True, balcony=None, blank=()):
    """A wall of two floors: small windows in white frames below, tall ones above, quoins at the ends."""
    f, l = wall(a, b); s = l / max(bays, 1); down, up = [], []
    for k in range(bays):
        x = -l / 2 + (k + .5) * s; down.append(window(B, f, x, 1.25, 1.15, 1.75)); r = balcony == k; up.append(window(B, f, x, 5.55 - (.6 if r else 0), 1.2, 2.45 + (.35 if r else 0), r, 1 if hood and not r else 0))
    B.face(f, rect(l, HIGH), down + up if B.detail < 3 else (), 0, 'lime', WALL)
    if B.detail == 3:
        [B.face(f, o, (), .03, 'glass', PANE) for o in down + up]
    B.box(f, -l / 2, l / 2, 0, .62, 0, .16, 'ashlar', STONE)
    if B.fine(.3):
        for y, h, d in ((4.3, .32, .16), (4.62, .1, .24), (5.0, .12, .12)):
            B.box(f, -l / 2 - .1, l / 2 + .1, y, y + h, 0, d, 'lime', WHITE)
        if l > 4:
            for x in (-l / 2 + .5, l / 2 - .5):      # quoins below, a flat pilaster above
                n = 8; [B.box(f, x - .5, x + .5, .62 + 3.68 * i / n, .62 + 3.68 * (i + 1) / n - .05, 0, .1, 'lime', WHITE) for i in range(n)]; B.box(f, x - .5, x + .5, 4.72, HIGH - 1., 0, .12, 'lime', WHITE)
    for u, v in white:      # stretches where the ground floor is white and flat pilasters stand above
        x0, x1 = -l / 2 + u * s, -l / 2 + v * s; g = f.move((x0 + x1) / 2); mine = [[(x - (x0 + x1) / 2, y) for x, y in o] for i, o in enumerate(down) if u <= i < v]; bands(B, g, x1 - x0, .62, 4.3, mine)
        for i in range(u, v + 1):
            pilaster(B, f, -l / 2 + i * s, 5.12, HIGH - 1., .6)
    for k in range(1, bays):
        if k % 4 == 0:
            pipe(B, f, -l / 2 + k * s + .45, HIGH)
    if balcony is not None:
        x = -l / 2 + (balcony + .5) * s; B.box(f, x - 1.9, x + 1.9, 4.35, 4.72, 0, 1.25, 'lime', WHITE); [B.box(f, x + u - .16, x + u + .16, 3.5, 4.35, 0, .8, 'lime', WHITE) for u in (-1.4, 1.4)]
        balustrade(B, f, x - 1.9, x + 1.9, 4.72, .95, 1.1, .2, .3, WHITE); [B.box(f, x + u - .11, x + u + .11, 4.72, 5.67, 0, 1.2, 'lime', WHITE) for u in (-1.79, 1.79)]
    return f, l


def eagle(B, f, y):
    """The arms on the middle of the house: an eagle with two heads behind a shield, banners, a crown."""
    half = [(0, .0), (.5, .15), (.35, .6), (.75, .55), (1.25, .25), (1.2, .7), (1.75, .75), (1.6, 1.15), (2.15, 1.35), (1.95, 1.7), (2.3, 2.15), (1.75, 2.3), (1.3, 2.75), (.95, 2.2), (.6, 1.95), (.5, 2.35), (.85, 2.6), (.6, 2.95), (.25, 2.75), (.12, 2.3)]
    o = [(x, y + v) for x, v in half] + [(-x, y + v) for x, v in half[:0:-1]]; B.slab(f, o, -.35, .25, 'lime', WHITE); B.slab(Frame(f(0, 0, -.35), -f.x, f.y), [(-x, v) for x, v in o][::-1], 0, .02, 'lime', WHITE)
    if B.detail < 3:
        B.slab(f, [(0, y + .35), (.62, y + .75), (.62, y + 1.75), (-.62, y + 1.75), (-.62, y + .75)], .25, .5, 'lime', WHITE); B.lathe(tuple(f(0, 0, -.05)[:2]), [(.42, y + f.at[2] + 2.75), (.46, y + f.at[2] + 2.95), (.52, y + f.at[2] + 3.2), (.3, y + f.at[2] + 3.45), (.08, y + f.at[2] + 3.55), (.1, y + f.at[2] + 3.75), (.01, y + f.at[2] + 3.9)], 12, 'lime', WHITE)
        for s in (-1, 1):      # banners and drums at the foot
            for k in range(3):
                a = f(s * (.9 + .25 * k), y + .1, .1); b = f(s * (1.9 + .55 * k), y + 1.5 - .42 * k, .1); B.tube([a, b], .07, 6, 'lime', WHITE); B.globe(b, .13, 8, 'lime', WHITE)
            B.lathe(tuple(f(s * 2.1, 0, .1)[:2]), [(.36, f.at[2] + y), (.42, f.at[2] + y + .1), (.42, f.at[2] + y + .6), (.36, f.at[2] + y + .7), (.01, f.at[2] + y + .72)], 14, 'lime', WHITE)
            for k in range(3):
                g = f(s * .85, y + .55 + .62 * k, .27); B.beam(g, f(s * (1.75 - .1 * k), y + 1.05 + .5 * k, .27), .09, .1, 'lime', WHITE)


def railing(B, f, x0, x1, y, z, h=1.):
    B.beam(f(x0, y + h, z), f(x1, y + h, z), .06, .05, 'iron', IRON); B.beam(f(x0, y + .1, z), f(x1, y + .1, z), .04, .04, 'iron', IRON); l = float(np.linalg.norm(f(x1, 0, 0) - f(x0, 0, 0)))
    if B.fine(.07):
        n = max(2, int(l / .16)); [B.beam(f(x0 + (x1 - x0) * i / n, y + .1, z), f(x0 + (x1 - x0) * i / n, y + h, z), .018, .018, 'iron', IRON) for i in range(n + 1)]


def middle(B):
    """Three floors in the middle of the house, from the garden through to the court."""
    n0, n1 = at(MIDDLE[0]), at(MIDDLE[1]); g = np.subtract(n1, n0); d = np.array((-g[1], g[0])); d = d / np.linalg.norm(d); d = d if d[0] > 0 else -d; near = 17.2; q = [tuple(np.asarray(n1) + d * .9), tuple(np.asarray(n0) + d * .9), tuple(np.asarray(n0) - d * (near + .9)), tuple(np.asarray(n1) - d * (near + .9))]
    for i, (a, b) in enumerate(zip(q, q[1:] + q[:1])):
        f, l = wall(a, b); holes = []; front = i in (0, 2); down = []
        if front:
            s = l / 7
            for k in range(7):
                x = -l / 2 + (k + .5) * s; mid = 1 <= k <= 5; down.append(window(B, f, x, .45 if mid else 1.2, 1.35, 2.3 if mid else 1.6, True)); holes += [window(B, f, x, 5.3, 1.35, 2.5, mid, 0 if mid else 2), window(B, f, x, 10.1, 1.2, 1.55)]
        B.face(f, rect(l, TOP), down + holes if B.detail < 3 else (), 0, 'lime', WALL)
        if B.detail == 3:
            [B.face(f, o, (), .03, 'glass', PANE) for o in down + holes]
        B.box(f, -l / 2, l / 2, 0, .45, 0, .2, 'ashlar', STONE)
        if front:
            bands(B, f, l, .45, 4.4, down); B.box(f, -l / 2 - .1, l / 2 + .1, 4.4, 4.85, 0, .24, 'lime', WHITE); B.box(f, -l / 2 - .05, l / 2 + .05, 9.15, 9.45, 0, .16, 'lime', WHITE)
            for k in range(8):
                x = min(max(-l / 2 + k * s, -l / 2 + .45), l / 2 - .45); pilaster(B, f, x, 4.85, TOP - 1., .7, .22)
                if B.fine(.3):
                    B.box(f, x - .42, x + .42, TOP - .1, TOP + 1.35, -.3, .4, 'lime', WHITE, True)
            B.box(f, -l / 2 + .4, l / 2 - .4, TOP, TOP + 1.05, -.2, .2, 'lime', WHITE, True); B.box(f, -l / 2 - .02, l / 2 + .02, TOP + 1.05, TOP + 1.25, -.3, .34, 'lime', WHITE, True)
            if B.fine(.2):
                for k in range(7):
                    x = -l / 2 + (k + .5) * s; B.box(f, x - 1., x + 1., TOP + .3, TOP + .85, .2, .24, 'lime', WALL)
                for x in (-l / 2 + .45, -l / 2 + .45 + s, l / 2 - .45 - s, l / 2 - .45):      # vases with stone fruit
                    c = f(x, 0, .05); z = TOP + 1.35; B.lathe(tuple(c[:2]), [(.22, z), (.12, z + .12), (.1, z + .22), (.34, z + .5), (.36, z + .62), (.3, z + .66), (.28, z + .85), (.12, z + 1.1), (.02, z + 1.25)], 12, 'lime', WHITE)
        if i == 0:      # to the garden: a balcony on thin iron columns, the arms of the empire
            B.box(f, -8.4, 8.4, 4.5, 4.72, 0, 3.1, 'iron', IRON, True)
            for k in range(8):
                x = -8.2 + k * 16.4 / 7; B.lathe(tuple(f(x, 0, 2.9)[:2]), [(.14, 0), (.14, .35), (.07, .45), (.06, 3.9), (.11, 4.05), (.16, 4.5)], B.round(10, 5), 'iron', IRON)
                if B.fine(.12):      # curls between them
                    for u in ((-1,) if k == 7 else (1,) if k == 0 else (-1, 1)):
                        B.tube([f(x + u * 1.1 * (1 - math.cos(t)), 3.45 + 1.03 * math.sin(t), 2.9) for t in np.linspace(0, math.pi / 2, 7)], .03, 5, 'iron', IRON)
            railing(B, f, -8.35, 8.35, 4.72, 3.0); side = lambda x, u: Frame(f(x, 0, 0), f.z * u, f.y, f.x); railing(B, side(-8.35, 1), 0, 3., 4.72, 0); railing(B, side(8.35, 1), 0, 3., 4.72, 0)
            B.box(f, -8.4, 8.4, 0, .3, 0, 3.4, 'ashlar', STONE); B.box(f, -4.4, 4.4, 0, .15, 3.4, 4., 'ashlar', STONE); B.box(f, -3.1, 3.1, TOP + 1.25, TOP + 1.75, -.3, .4, 'lime', WHITE, True); eagle(B, f, TOP + 1.7)
        if i == 2:      # to the court: a porch of white columns with a terrace on it
            B.box(f, -8.2, 8.2, 0, .3, 0, 5.6, 'ashlar', STONE); B.box(f, -8.2, 8.2, 4.4, 5.05, 0, 5.2, 'lime', WHITE, True); B.box(f, -8.45, 8.45, 5.05, 5.25, 0, 5.45, 'lime', WHITE, True)
            for x in (-7.8, -6.6, -2.4, 2.4, 6.6, 7.8):
                shaft(B, f, x, .3, 4.4, .3, 4.8, WHITE)
            railing(B, f, -8.1, 8.1, 5.25, 5.1); B.slab(f, [(-4.4, TOP + 1.25), (4.4, TOP + 1.25), (0, TOP + 3.)], -.3, .4, 'lime', WHITE); B.face(Frame(f(0, 0, -.3), -f.x, f.y), [(-4.4, TOP + 1.25), (4.4, TOP + 1.25), (0, TOP + 3.)], (), 0, 'lime', WHITE); B.box(f, -.75, .75, .3, 3.4, .29, .34, 'wood', DOOR)
    cornice(B, q, TOP, .75); hipped(B, grow(q, -.5), TOP + .1, TOP + 2.6, 5.4, 'seam', ROOF)
    c = np.mean(q, 0); [cap(B, c[0] + x, c[1] + y, TOP + 2.2) for x, y in ((-4, -7), (4, -7), (-4, 7), (4, 7))]; B.tube([(c[0], c[1], TOP + 2.5), (c[0], c[1], TOP + 9.)], .06, 6, 'iron', WHITE)


def pavilion(B, c, turn, star):
    """A cross of four arms under vaults, a round dome over the middle: the ground floor white with deep joints, the upper one yellow between white pilasters."""
    c = np.asarray(at(c)); u = np.array((math.cos(turn), math.sin(turn))); v = np.array((-u[1], u[0])); P = lambda a, b: tuple(c + u * a + v * b); W, Z, R = 6.2, 10.2, 5.9; n = B.round(28, 8)
    reach = (10.3, 10.4, 10.3, 10.4); r = (W * W + 3.1 ** 2) / 6.2; lift = r - 3.1; t0 = math.asin(lift / r); outline = []
    for k in range(4):
        a, L = k * math.pi / 2, reach[k]; q = lambda x, y, a=a: P(x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)); outline += [q(L, -W), q(L, W), q(W, W)]
        f, l = wall(q(L, -W), q(L, W)); low_ = [window(B, f, x, 1.35, 1.35, 1.75, True) for x in (-2.4, 2.4)]; high = [window(B, f, x, 5.75, 1.35, 2.35, True, 2) for x in (-2.4, 2.4)]
        curve = lambda rr, up=0., m=n: arc(rr, t0, math.pi - t0, m, 0, Z - lift + up); gate = curve(r); eye = arc(.95, 0, 2 * math.pi, B.round(28, 10), 0, 10.35)[:-1]
        B.face(f, [(-W, 0), (W, 0)] + gate, low_ + high + [eye] if B.detail < 3 else (), 0, 'lime', WALL); bands(B, f, l, .6, 4.55, low_); B.box(f, -W - .07, W + .07, 0, .6, 0, .18, 'ashlar', STONE); B.box(f, -W - .1, W + .1, 4.55, 4.85, 0, .26, 'lime', WHITE); B.face(f, eye, (), -.25 if B.detail < 3 else .03, 'glass' if k % 2 == 0 else 'lime', PANE if k % 2 == 0 else WHITE)
        if B.detail < 3:
            B.sides(f, eye, -.25, 0, 'lime', WHITE, True); B.hood(f, arc(1.55, 0, 2 * math.pi, n, 0, 10.35), arc(.95, 0, 2 * math.pi, n, 0, 10.35), 0, .24, 'lime', WHITE); B.box(f, -.3, .3, 11.75, 12.35, 0, .34, 'lime', WHITE); B.box(f, -1.15, 1.15, 5.7, 8.7, 0, .08, 'lime', WHITE); B.box(f, -W, W, 5.25, 5.4, 0, .1, 'lime', WHITE)
        for x in (-5.65, -4.45, 4.45, 5.65):
            pilaster(B, f, x, 4.85, Z - .95, .78, .24)
        # the cornice goes level at the corners, then over the window as an arch
        for s in (-1, 1):
            B.box(f, *sorted((s * 3.6, s * (W + .3))), Z - .95, Z - .55, 0, .34, 'lime', WHITE); B.box(f, *sorted((s * 3.6, s * (W + .5))), Z - .3, Z, 0, .6, 'lime', WHITE)
        big = lambda o, i, z, col=WHITE, stuff='lime': B.hood(f, curve(r + o), curve(r + i), 0, z, stuff, col); big(.28, -.12, .72); big(-.12, -.62, .4); big(.36, .28, .85, ROOF, 'seam')
        # the vault behind it
        G = np.array([[f(x, y, z) for x, y in curve(r + .34)] for z in (-L + 2., .7)]); B.grid(G, np.array([[(i * .5, z) for i in range(n + 1)] for z in (0, 8.)]), 'seam', ROOF, False); G = np.array([[f(x, y, z) for x, y in curve(r + .27)] for z in (.7, -L + 2.)]); B.grid(G, np.array([[(i * .5, z) for i in range(n + 1)] for z in (0, 8.)]), 'lime', WHITE, False)
        for x0, x1 in ((q(L, W), q(W, W)), (q(W, -W), q(L, -W))):      # the sides of the arm
            h, m = wall(x0, x1); o = [window(B, h, 0, 9., .95, 1.05)]; B.face(h, rect(m, 4.7), (), 0, 'lime', WALL); B.slab(h, arch(1.15, 1.2, 0, 1.4, B.round(12, 5)), 0, .12, 'lime', WHITE); B.face(h, rect(m, Z - 4.7, 0, 4.7), o[:1] if B.detail < 3 else (), 0, 'lime', WALL); B.box(h, -m / 2, m / 2, Z, Z + .5, -.3, .36, 'lime', WHITE); bands(B, h, m - .14, .6, 4.55, []); B.box(h, -m / 2, m / 2, 0, .6, 0, .18, 'ashlar', STONE); B.box(h, -m / 2, m / 2, 4.55, 4.85, 0, .26, 'lime', WHITE); B.box(h, -.8, .8, 5.7, 8.3, 0, .08, 'lime', WHITE); [pilaster(B, h, y, 4.85, Z - .95, .62, .2) for y in (-m / 2 + .45, m / 2 - .45)]; B.box(h, -m / 2, m / 2, Z - .95, Z - .55, 0, .3, 'lime', WHITE); B.box(h, -m / 2, m / 2, Z - .3, Z, 0, .55, 'lime', WHITE)
    # the drum on a square, the dome, the lantern
    sq = [P(a * W, b * W) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; B.prism(sq, Z, Z + 3.4, 'lime', WHITE); at_ = tuple(c); z = Z + 3.4; B.lathe(at_, [(R + .25, z - 1.2), (R + .25, z + .1), (R, z + .2), (R, z + 1.5), (R + .3, z + 1.65), (R + .42, z + 1.9), (R - .1, z + 2.)], B.round(56, 14), 'lime', WHITE)
    if B.fine(.3):
        for k in range(12):
            a = turn + 2 * math.pi * (k + .5) / 12; f = Frame((*(c + R * np.array((math.cos(a), math.sin(a)))), z), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); B.box(f, -.95, .95, .45, 1.3, -.2, .06, 'lime', WALL)
    z += 1.95; m = 32 if B.detail < 2 else 16; prof = [((R + .05) * math.cos(t) ** .92, 5.1 * math.sin(t)) for t in np.linspace(0, 1.36, B.round(16, 5))]; B.lathe(at_, [(a, z + b) for a, b in prof], B.round(64, 16), 'seam', ROOF)
    if B.fine(.09):
        for k in range(m):
            t = 2 * math.pi * k / m; B.tube([(c[0] + (a + .02) * math.cos(t), c[1] + (a + .02) * math.sin(t), z + b) for a, b in prof], .035, 4, 'seam', RIDGE)
    z += 4.95; B.lathe(at_, [(1.75, z - .25), (1.75, z), (1.2, z + .05), (1.12, z + .3), (1.12, z + 2.7), (1.4, z + 2.85), (1.45, z + 3.05), (1.1, z + 3.1)], B.round(24, 8), 'lime', WHITE)
    for k in range(8 if B.detail < 3 else 4):
        a = 2 * math.pi * k / (8 if B.detail < 3 else 4); f = Frame((*(c + 1.12 * np.array((math.cos(a), math.sin(a)))), z), (-math.sin(a), math.cos(a), 0), (0, 0, 1)); B.face(f, arch(.5, 1.5, 0, .5, 6), (), .06, 'lime', WALL)
        if B.fine(.1):
            for j in range(4):
                b = a + math.pi / 4 * j / 4; p = c + 1.68 * np.array((math.cos(b), math.sin(b))); B.beam((*p, z), (*p, z + .75), .025, .025, 'iron', IRON)
    if B.fine(.1):
        B.tube([(c[0] + 1.68 * math.cos(t), c[1] + 1.68 * math.sin(t), z + .75) for t in np.linspace(0, 2 * math.pi, 25)], .03, 5, 'iron', IRON)
    z += 3.05; B.lathe(at_, [(1.35 * math.cos(t), z + 1.45 * math.sin(t)) for t in np.linspace(0, 1.45, B.round(10, 4))], B.round(24, 8), 'seam', ROOF); z += 1.4; B.lathe(at_, [(.34, z - .1), (.2, z + .5), (.12, z + .95)], 12, 'gold', GOLD); B.globe((*c, z + 1.2), .33, B.round(18, 6), 'gold', GOLD)
    B.tube([(*c, z + 1.4), (*c, z + 2.5)], .05, 6, 'gold', GOLD); f = Frame((*c, z + 2.9), (*u, 0), (0, 0, 1))      # a star of eight points
    if star:
        o = [((.95 if i % 2 == 0 else .26) * math.sin(math.pi * i / 8), (.95 if i % 2 == 0 else .26) * math.cos(math.pi * i / 8)) for i in range(16)][::-1]; B.slab(f, o, -.05, .05, 'gold', GOLD); B.slab(Frame(f(0, 0, 0), -f.x, f.y), o, .04, .05, 'gold', GOLD)
    else:
        B.beam(f(0, -.5, 0), f(0, 1.5, 0), .09, .09, 'gold', GOLD); B.beam(f(-.55, .7, 0), f(.55, .7, 0), .09, .09, 'gold', GOLD); B.beam(f(-.28, 1.1, 0), f(.28, 1.1, 0), .07, .07, 'gold', GOLD); B.beam(f(-.3, .3, 0), f(.3, .12, 0), .07, .07, 'gold', GOLD)
    for a, b in ((-1, -1), (1, 1)):
        cap(B, *P(a * 5.3, b * 5.3), Z + 3.2, 1., .8, 1.4)


FENCE = [(-56.5, -30.), (-46.6, 28.), (-32.6, 110.)]      # along the avenue
GARDEN = [(-26.5, 50.5), (-22.8, 66.), (-14.5, 108.)]      # white, from the corner of the house to the river
LAMPS = [(-16.8, -14.), (-13.8, 15.), (11.5, 17.), (8.6, -12.), (-15.5, -40.), (9.5, -42.), (-46., -37.), (38.5, -47.), (-6., 52.), (24., 48.5)]


YARD = (([(39.13, -6.54), (91.37, -15.68), (93.65, -2.3), (41.42, 6.84)], 7.6, 2), ([(41.42, -40.82), (82.88, -48.), (87.45, -20.91), (80.92, -19.93), (77.98, -37.23), (43.05, -31.35)], 7.2, 2), ([(50.89, -59.75), (73.08, -63.34), (75.7, -47.67), (53.5, -44.08)], 4.7, 1))


def yard(B, p, h, floors):
    """An outbuilding: ochre walls, white frames, a green hipped roof; the one with a single floor hides behind a row of columns to the square."""
    q = p
    if floors == 1:      # the walls stand back behind the columns on two sides
        o = np.asarray(p); d = lambda i: -np.asarray(wall(p[i], p[(i + 1) % 4])[0].z[:2]) * 2.4; q = [tuple(v) for v in (o[0] + d(0) + d(3), o[1] + d(0), o[2], o[3] + d(3))]
        for i in (0, 3):
            f, l = wall(p[i], p[(i + 1) % 4]); m = max(2, round(l / 3.4)); B.box(f, -l / 2, l / 2, h - .75, h, -.45, 0, 'lime', WHITE, True); B.box(f, -l / 2 - .1, l / 2 + .1, 0, .2, -2.4, .1, 'ashlar', STONE); [B.box(f, x - .24, x + .24, .2, h - .75, -.43, -.02, 'lime', WHITE, True) for x in np.linspace(-l / 2 + .24, l / 2 - .24, m + 1)]
        B.face(Frame((0, 0, h - .4), (1, 0, 0), (0, -1, 0)), [(x, -y) for x, y in p[::-1]], (), 0, 'lime', WHITE)
    for a, b in zip(q, q[1:] + q[:1]):
        f, l = wall(a, b); n = max(1, round(l / 3.3)) if l > 5 else 0; s = l / max(n, 1); holes = []
        for k in range(n):
            x = -l / 2 + (k + .5) * s; holes += [window(B, f, x, 1.1, 1.15, 1.7)] + ([window(B, f, x, 4.4, 1.15, 1.8)] if floors > 1 else [])
        B.face(f, rect(l, h), holes if B.detail < 3 else (), 0, 'lime', WALL); B.box(f, -l / 2, l / 2, 0, .5, 0, .12, 'ashlar', STONE)
        if B.detail == 3:
            [B.face(f, o, (), .03, 'glass', PANE) for o in holes]
        if floors > 1:
            B.box(f, -l / 2 - .1, l / 2 + .1, 3.65, 3.9, 0, .14, 'lime', WHITE)
        for x in (-l / 2 + .3, l / 2 - .3):
            B.box(f, x - .3, x + .3, .5, h - .6, 0, .1, 'lime', WHITE)
    B.moulding(p, [(0, h - .55), (.1, h - .5), (.12, h - .25), (.4, h - .08), (.42, h), (0, h + .04)], 'lime', WHITE); w = min(math.dist(p[0], p[-1]), 13.4) if len(p) == 4 else 7.; hipped(B, grow(p, .5), h, h + (w / 2 - .4) * .46, w / 2 + .1, 'seam', ROOF)


def build(B):
    p = [at(q) for q in PLAN]; n = len(p); bays = {0: 7, 1: 13, 2: 20, 3: 12, 4: 8, 6: 6, 7: 6, 11: 10, 14: 3, 15: 4, 16: 6}; white = {1: [(4, 9)], 3: [(0, 4), (8, 12)], 4: [(0, 3)], 6: [(3, 6)], 7: [(0, 3)], 15: [(0, 4)]}; balcony = {1: 12, 3: 0}
    for i in range(n):
        a, b = p[i], p[(i + 1) % n]; l = math.dist(a, b)
        if i in (5, 17):
            f, l = wall(a, b); B.face(f, rect(l, HIGH), (), 0, 'lime', WALL); continue      # behind the pavilions
        f, l = low(B, a, b, bays.get(i, 1), white=white.get(i, ()), balcony=balcony.get(i))
        if i in (0, 1, 3, 4) and B.detail < 3:
            for x in ((-l / 4, l / 4) if i in (1, 3) else (0,)):
                dormer(B, f.move(x, 0, -1.3), HIGH + 1.15)
    cornice(B, p, HIGH); hipped(B, grow(p, .62), HIGH, HIGH + 2.7, 5.2, 'seam', ROOF)
    if B.detail < 3:      # chimneys along the ridges, a low railing over the eaves
        for a, b, k in (((-30.5, -12), (-27.5, 10), 4), ((-25, 20), (-19.5, 38), 4), ((26.5, -18), (29.5, 6), 4), ((31, 14), (34, 32), 4), ((-14, 37.5), (-5, 36.4), 2), ((23, 33.2), (30, 32.4), 2)):
            for t in np.linspace(0, 1, k):
                x, y = at((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)); cap(B, x, y, HIGH + 2.3, .95, .65, 1.35)
    middle(B); pavilion(B, (25.9, -36.4), 0, False); pavilion(B, (-33., -29.2), math.radians(1.9), True)
    posts(B, [at(q) for q in FENCE], 5.2, WALL, WHITE, high=1.75); posts(B, [at(q) for q in GARDEN], 5., WHITE, WHITE, high=2.1, foot=.7)
    for q in LAMPS:
        lantern(B, *at(q))
    for p, h, floors in YARD:
        yard(B, [at(q) for q in p], h, floors)
