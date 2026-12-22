"""Lenin square of Pripyat today: the palace of culture Energetik and the hotel Polissya, joined by a curved colonnade. Outlines and storeys from the map (Overture);
heights from the storeys, the tall glass front, the pillars, the letters on the roofs and which panes are gone are by eye. Metres from 51.40685 N 30.05641 E."""
import math

import numpy as np

from kit import Frame, grow, rect, srgb, wall
from works import *

STONE, PALE, GREY, ROOF, DARK, RED, RUST = srgb('#a8a294'), srgb('#b3aea1'), srgb('#8b887f'), srgb('#4d4c44'), srgb('#2b2a27'), srgb('#7d3327'), srgb('#6d4630')
MOSS = srgb('#5a6038')


def ccw(p):
    a = sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(p, p[1:] + p[:1])); return p if a > 0 else p[::-1]


def moss(B, p, z, seed):
    """Cushions of moss and drifts of leaves on a roof that nobody swept."""
    if not B.fine(1.2):
        return
    r = np.random.default_rng(seed); q = np.array(p, float); lo, hi = q.min(0), q.max(0); area = (hi - lo).prod(); inside = lambda x, y: sum(((y0 > y) != (y1 > y)) and x < (x1 - x0) * (y - y0) / (y1 - y0) + x0 for (x0, y0), (x1, y1) in zip(p, list(p[1:]) + [p[0]])) % 2
    for _ in range(int(area / 14)):
        x, y = r.uniform(lo, hi)
        if not inside(x, y):
            continue
        n = 9; s = r.uniform(.6, 2.6)
        if not all(inside(x + 1.5 * s * math.cos(a), y + 1.5 * s * math.sin(a)) for a in np.arange(8) * math.pi / 4):
            continue
        t = np.arange(n) * 2 * math.pi / n; B.face(FLAT(z + .015 + r.uniform(0, .02)), [(x + s * r.uniform(.5, 1.2) * math.cos(a), y + s * r.uniform(.5, 1.2) * math.sin(a)) for a in t], (), 0, 'plaster', MOSS * r.uniform(.6, 1.1) if isinstance(MOSS, np.ndarray) else np.array(MOSS) * r.uniform(.6, 1.1))


def front(B, a, b, z0, z1, seed, bay=5.7):
    """A front of glass three storeys high between slabs that stand out."""
    f, l = wall(a, b); n = round(l / bay); s = l / n; r = np.random.default_rng(seed)
    panels(B, f, l, z0, z1, STONE, bay=s, ribbons=((.5, z1 - z0 - 1.6),), lost=.86, mullion=1.42, deep=.9, seed=seed, bars=srgb('#6f6a60'))
    if B.fine(.4):
        for k in range(n + 1):
            x = -l / 2 + k * s; B.box(f, x - .22, x + .22, z0, z1 - .4, -.9, 1.25, 'plaster', np.asarray(PALE) * r.uniform(.8, 1.05))
    B.box(f, -l / 2 - .8, l / 2 + .8, z1 - 1.9, z1, -.2, 2.3, 'plaster', PALE, back=True)
    return f, l


def palace(B):
    body = [(-34, -44), (-29, -51), (-2, -40), (45, -8), (42, -3), (26, 20), (19, 18), (11, 30), (0, 23), (10, 9), (-23, -14), (-25, -15), (-38, -24), (-45, -29), (-38, -38)]
    old = dict(lost=.85, bay=6., row=1.6, mullion=1.5, deep=.35, stuff='plaster', bars=srgb('#6f6a60'), dirt=.3, spread=.05)
    main = [(-34, -44), (-29, -51), (-23, -47), (-5, -35), (-2, -40), (45, -8), (26, 20), (17, 22), (11, 30), (0, 23), (10, 9), (-23, -14), (-25, -15), (-45, -29), (-38, -38)]
    block(B, main, 0, 12.6, STONE, ROOF, sides={4: None, 5: dict(ribbons=((1., 4.), (6.6, 10.4))), 0: dict(ribbons=())}, ribbons=((1.2, 3.2), (5.4, 7.4)), **old); moss(B, main, 12.6, 1)
    f, l = front(B, (-2, -40), (45, -8), 0, 13.4, 5)
    stage = [(-41, -26), (-39, -29), (-32, -38), (-30, -41), (-17, -32), (-28, -17)]; block(B, ccw(stage), 12.6, 20.6, GREY, ROOF, ribbons=(), **old); moss(B, ccw(stage), 20.6, 2)
    sport = [(10, 43), (5, 50), (-32, 25), (-25, 15), (-21, 9), (0, 23), (16, 34)]; sport = ccw(sport); block(B, sport, 0, 11.2, PALE, ROOF, ribbons=((1., 3.4), (4.6, 10.)), **{**old, 'mullion': 1.7}); moss(B, sport, 11.2, 3)
    low = ccw([(10, 43), (12, 40), (33, 55), (32, 60), (36, 66), (31, 73), (23, 68), (3, 54)]); block(B, low, 0, 4.4, PALE, ROOF, ribbons=((.9, 3.2),), **old); moss(B, low, 4.4, 4)
    # ДК ЭНЕРГЕТИК on the roof over the square.
    if B.fine(1.5):
        g = f.move(0, 13.9, .4); letters(B, g, 'ДК  ЭНЕРГЕТИК', 2.3, .28, 'iron', RED, 1.12)
        if B.fine(.1):
            for x in np.arange(-17, 17.1, 2.2):
                B.beam(g(x, -.5, -.1), g(x, 2., -.1), .06, .06, 'iron', RUST); B.beam(g(x, -.5, -1.4), g(x, 1.7, -.1), .05, .05, 'iron', RUST)
            for y in (.1, 1.9):
                B.beam(g(-18, y, -.12), g(18, y, -.12), .06, .06, 'iron', RUST)
    if B.fine(.3):      # steps before the front, a floor of slabs strewn with broken glass
        for k in range(5):
            w = l / 2 + .5; B.box(f, -w, w, 0, .75 - k * .15, 0, 2.6 + k * .4, 'ashlar', GREY)
        r = np.random.default_rng(3)
        for _ in range(900 if B.detail == 0 else 150):
            x, z, s, t = r.uniform(-l / 2, l / 2), r.uniform(.2, 2.4), r.uniform(.05, .3), r.uniform(0, 6.3); c = f(x, .77 + r.uniform(0, .02), z); q = [c + s * r.uniform(.4, 1) * (f.x * math.cos(t + a) - f.z * math.sin(t + a)) for a in (0, 2.1, 4.2)]; B.add(q, (0, 0, 1), [(0, 0), (.1, 0), (0, .1)], [(0, 1, 2)], 'glass' if r.random() < .6 else 'plaster', srgb('#6d7a78') if r.random() < .6 else STONE)


def colonnade(B):
    out = [(45, -8), (54, -4), (60, -3), (67, -3), (75, -3), (81, -5), (86, -8), (91, -10), (96, -13), (101, -18), (106, -23)]; back = [(42, -3), (51, 1), (59, 3), (68, 3), (75, 3), (82, 1), (88, -1), (94, -4), (99, -8), (104, -12), (110, -18)]
    o = np.array([[np.interp(t, np.linspace(0, 1, 11), [p[i] for p in out]) for i in (0, 1)] for t in np.linspace(0, 1, 41)]); b = np.array([[np.interp(t, np.linspace(0, 1, 11), [p[i] for p in back]) for i in (0, 1)] for t in np.linspace(0, 1, 41)]); p = [tuple(q) for q in o] + [tuple(q) for q in b[::-1]]; p = ccw(p); step = 1 if B.detail < 2 else 4
    B.prism(p[::1] if step == 1 else [tuple(q) for q in np.array(p)[::4]], 4.5, 5.3, 'plaster', PALE, False); q = p if step == 1 else [tuple(v) for v in np.array(p)[::4]]; B.face(FLAT(5.3), q, (), 0, 'concrete', ROOF); B.face(Frame((0, 0, 4.5), (1, 0, 0), (0, -1, 0)), [(x, -y) for x, y in q][::-1], (), 0, 'plaster', GREY); moss(B, q, 5.3, 8)
    for k in range(0, 41, 4):
        for a, c in ((o[k], b[k]), (b[k], o[k])):
            m = a * .86 + c * .14; B.prism([tuple(m + v) for v in ((-.2, -.2), (.2, -.2), (.2, .2), (-.2, .2))], 0, 4.5, 'plaster', np.asarray(PALE) * .9)


def hotel(B):
    old = dict(lost=.9, bay=3.3, row=3.2, mullion=1.1, deep=.5, stuff='plaster', bars=srgb('#6f6a60'), dirt=.3, spread=.045); h = 3.2
    floors = lambda n: tuple((k * h + .9, k * h + 2.6) for k in range(n))
    seven = ccw([(129, 21), (133, 15), (143, 2), (145, -1), (146, -1), (156, 6), (155, 7), (151, 13), (140, 29)]); six = ccw([(129, 21), (140, 29), (127, 48), (116, 41), (119, 37)]); block(B, six, 0, 6 * h + .6, PALE, ROOF, ribbons=floors(6), **old); block(B, seven, 0, 7 * h + .6, STONE, ROOF, ribbons=floors(7), **old); moss(B, seven, 7 * h + .6, 5); moss(B, six, 6 * h + .6, 6)
    if B.fine(.3):      # the ledges of the storeys
        for p, n in ((seven, 7), (six, 6)):
            for k in range(1, n + 1):
                B.moulding(p, [(0, k * h + .15), (.45, k * h + .15), (.45, k * h + .42), (0, k * h + .45)], 'plaster', np.asarray(PALE) * .95)
    top = ccw([(131, 21), (143.5, 4), (153, 10), (141, 27)]); z = 7 * h + .6      # the frame of the summer cafe
    if B.fine(.4):
        for (x0, y0), (x1, y1) in zip(top, top[1:] + top[:1]):
            for t in np.linspace(0, 1, 7)[:-1]:
                x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t; B.box(Frame((x, y, z), (1, 0, 0), (0, 1, 0)), -.16, .16, -.16, .16, 0, 3.4, 'plaster', PALE)
            B.beam((x0, y0, z + 3.6), (x1, y1, z + 3.6), .5, .45, 'plaster', PALE)
    if B.fine(1.5):
        f, l = wall((133, 15), (143, 2)); f, l = wall((129, 21), (143, 2)); g = f.move(0, z + 4., -1.); letters(B, g, 'Готель ПОЛІССЯ', 1.9, .25, 'iron', RED, 1.05)
    link = ccw([(143, 2), (133, 15), (104, -2), (108, -7), (111, -20), (117, -16), (123, -12)]); block(B, link, 0, 4.6, PALE, ROOF, ribbons=((.5, 3.7),), **old); moss(B, link, 4.6, 9); upper = ccw([(121, 10), (104, -2), (108, -7), (125, 4)]); block(B, upper, 4.6, 8.6, STONE, ROOF, ribbons=((.6, 3.),), **old)


def build(B):
    palace(B); colonnade(B); hotel(B)
