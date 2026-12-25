"""Furniture of streets for examples/world/Street.h: lamps, signals, benches, bins, stops, signs, bicycles, poles and wires, tables of cafes.

    python3 tools/street/things.py OUT [--preview sheet.jpg] [--only name,name]

Sizes are those of common street catalogues; no maker's name or mark is on anything. x is ahead (to the road), y to the left, z up,
the origin stands on the ground. Every thing has four details; a function gets the number of the detail and makes less when it grows.
"""
import argparse
import math
import pickle

import numpy as np

from pack import AMBER, CLOTH, GLASS, GLOW, INSIDE, LEAF, METAL, PLAIN, RED, SIGN, WHEEL, WHITE, Mesh, box, facets, grid, lathe, smooth, tube

ROUND = (14, 8, 5, 3)                        # sides of a pipe by detail
STEEL, DARK, GREEN, WOOD, CONCRETE = (.42, .43, .44), (.022, .023, .025), (.012, .045, .028), (.20, .105, .05), (.36, .35, .33)
NIGHT, STOP, WARN, GO, WAIT, WALK = [k / 8 for k in range(6)]        # which lamp a glow is: by night, or by the state of the signal


class Thing(Mesh):
    def __init__(self, d):
        super().__init__()
        self.d = d

    def block(self, x0, x1, y0, y1, z0, z1, color, rough=.6, bevel=0., made=PLAIN):
        return self.add(*(smooth(*box(x0, x1, y0, y1, z0, z1, bevel), 30) if bevel and self.d < 2 else facets(*box(x0, x1, y0, y1, z0, z1))), made, color, rough)

    def pipe(self, line, r, color=DARK, rough=.45, made=PLAIN, sides=None):
        n = sides or ROUND[self.d]
        if n < 3 or np.max(r) < (.0, .004, .012, .018)[self.d]:
            return self
        return self.add(*smooth(*tube(line, r, n), 70), made, color, rough)

    def turned(self, profile, color, rough=.5, at=(0, 0), made=PLAIN, sides=None, axis=2, angle=40):
        n = sides or (24, 14, 8, 5)[self.d]
        v, f = lathe(profile, n, axis)
        v[:, 0] += at[0]
        v[:, 1] += at[1]
        return self.add(*smooth(v, f, angle), made, color, rough)

    def sheet(self, c, made, color, rough=.4, uv=((0, 1), (1, 1), (1, 0), (0, 0)), layer=255, back=False):
        """A rectangle by its corners from the lower left as one faces it."""
        c, uv = np.asarray(c, float), np.asarray(uv, float)
        f = np.array([[0, 1, 2], [0, 2, 3]])
        p = c[f]
        n = np.cross(c[1] - c[0], c[2] - c[0])
        n /= np.linalg.norm(n)
        self.add(p, n, made, color, rough, uv[f], layer)
        if back:
            self.add(p[:, ::-1], -n, made, color, rough, uv[f][:, ::-1], layer)
        return self

    def picture(self, x, y0, y1, z0, z1, layer, cells, lit=0., face=1):
        """A picture that looks along x (face 1) or against it."""
        c = [(x, y0, z0), (x, y1, z0), (x, y1, z1), (x, y0, z1)] if face > 0 else [(x, y1, z0), (x, y0, z0), (x, y0, z1), (x, y1, z1)]
        return self.sheet(c, SIGN, ((cells / 255) ** 2, 0, 0), .8 if lit else .2, layer=layer)

    def across(self, y, x0, x1, z0, z1, layer, cells, lit=0., face=1):
        c = [(x1, y, z0), (x0, y, z0), (x0, y, z1), (x1, y, z1)] if face > 0 else [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]
        return self.sheet(c, SIGN, ((cells / 255) ** 2, 0, 0), .8 if lit else .2, layer=layer)

    def glow(self, c, which=NIGHT, color=(1., .9, .75)):
        return self.sheet(c, GLOW, color, .3, uv=[(which, 0)] * 4)

    def disc(self, x, y, z, r, color, which, face=1):
        """A lens that looks along x."""
        n = (16, 10, 6, 4)[self.d]
        t = np.linspace(0, 2 * np.pi, n, endpoint=False)
        e = np.stack([np.full(n, x), y + r * np.cos(t), z + r * np.sin(t)], 1)
        a = np.array([[[x + .012 * face, y, z], e[i], e[(i + 1) % n]][::1 if face > 0 else -1] for i in range(n)])
        nn = np.stack([np.full((n, 3), float(face)), (a[..., 1] - y) / r * .35, (a[..., 2] - z) / r * .35], -1)
        return self.add(a, nn / np.linalg.norm(nn, axis=-1, keepdims=True), GLOW, color, .2, np.broadcast_to([which, 0.], (n, 3, 2)))


def arc(a, b, c, n=8):
    t = np.linspace(0, 1, n)[:, None]
    a, b, c = (np.asarray(q, float) for q in (a, b, c))
    return (1 - t) ** 2 * a + 2 * t * (1 - t) * b + t * t * c


# ---- light

def lamp(d):
    m = Thing(d)
    m.turned([(0, 1.25), (.085, 1.25), (.085, 0), (.09, 0)][::-1] if d > 2 else [(.0, .02), (.16, .02), (.16, .0), (.095, .03), (.092, 1.25), (.07, 1.32), (.05, 7.4), (.035, 8.0)], STEEL, .5, sides=ROUND[d])
    if d > 2:
        m.pipe([(0, 0, 0), (0, 0, 8)], .07, STEEL)
    m.pipe([(0, 0, 7.7), *arc((0, 0, 7.9), (.05, 0, 8.35), (1.25, 0, 8.42), (7, 5, 3, 2)[d])], .032, STEEL)
    m.block(1.2, 1.92, -.15, .15, 8.38, 8.47, (.20, .205, .21), .5, .03)
    m.glow([(1.34, .12, 8.375), (1.88, .12, 8.375), (1.88, -.12, 8.375), (1.34, -.12, 8.375)], NIGHT, (1., .86, .62))
    if d < 2:
        m.block(.086, .096, -.05, .05, .45, .85, (.36, .37, .38), .5)
        m.block(1.30, 1.42, -.05, .05, 8.47, 8.53, DARK, .5)
    return m


def lantern(d, color=(.014, .022, .018)):
    m = Thing(d)
    p = [(.20, 0), (.20, .12), (.17, .16), (.17, .42), (.19, .46), (.13, .56), (.085, .72), (.095, .78), (.07, .84), (.05, 1.6), (.045, 2.9), (.07, 2.95), (.07, 3.02), (.045, 3.08), (.04, 3.30), (.10, 3.40), (.10, 3.44), (0, 3.45)]
    m.turned(p if d < 2 else [(.18, 0), (.17, .45), (.07, .8), (.045, 3.3), (.1, 3.42), (0, 3.43)], color, .42, sides=(16, 10, 6, 4)[d])
    if d < 2:                                 # flutes and leaves of the foot
        for k in range(8):
            a = k * math.pi / 4
            m.pipe([(.172 * math.cos(a), .172 * math.sin(a), .16), (.172 * math.cos(a), .172 * math.sin(a), .42)], .012, color)
            m.pipe([(.052 * math.cos(a), .052 * math.sin(a), .9), (.046 * math.cos(a), .046 * math.sin(a), 2.85)], .0075, color)
        m.pipe([(0, -.32, 3.1), (0, .32, 3.1)], .014, color)
    lo, hi, z0, z1 = .12, .21, 3.46, 4.0
    c = [(1, 1), (-1, 1), (-1, -1), (1, -1)]
    for k in range(4):
        a, b = np.array(c[k], float), np.array(c[(k + 1) % 4], float)
        m.glow([(*(a * lo), z0), (*(b * lo), z0), (*(b * hi), z1), (*(a * hi), z1)], NIGHT, (.95, .86, .70))
        m.pipe([(*(a * lo), z0), (*(a * hi), z1)], .012, color, sides=4)
        m.pipe([(*(a * hi), z1), (*(b * hi), z1)], .014, color, sides=4)
        t = np.array([[[*(a * (hi + .02)), z1], [*(b * (hi + .02)), z1], [*(b * .07), z1 + .20]], [[*(a * (hi + .02)), z1], [*(b * .07), z1 + .20], [*(a * .07), z1 + .20]]])
        n = np.cross(t[0, 1] - t[0, 0], t[0, 2] - t[0, 0])
        m.add(t, n / np.linalg.norm(n), PLAIN, color, .4)
    m.turned([(.085, 4.2), (.06, 4.27), (.03, 4.29), (.035, 4.33), (0, 4.38)], color, .4, sides=(12, 8, 5, 3)[d])
    return m


def head(m, x, y, z, face=1, black=True):
    """Three lights in a case; x is the side they look to."""
    case = DARK if black else (.55, .36, .02)
    m.block(x - .11, x + .10, y - .16, y + .16, z, z + .92, case, .5, .025)
    for k, (color, which) in enumerate((((.9, .03, .015), STOP), ((.95, .42, .02), WARN), ((.04, .75, .30), GO))):
        h = z + .77 - .30 * k
        m.disc(x + .105 * face, y, h, .10, color, which, face)
        if m.d < 2:                           # visors
            t = np.linspace(-.25, math.pi + .25, 9)
            rows = [np.stack([np.full(9, x + a * face), y + .115 * np.cos(t), h + .115 * np.sin(t)], 1) for a in (.09, .29)]
            v, f = grid(rows, False)
            m.add(*smooth(v, f, 80), PLAIN, case, .5)


def signal(d):
    m = Thing(d)
    m.turned([(.10, 0), (.10, .5), (.065, .56), (.055, 3.5), (0, 3.52)], (.10, .105, .11), .5, sides=ROUND[d])
    head(m, 0, -.24, 2.35, 1)
    if d < 3:                                 # for walkers, across the road
        m.block(-.10, .08, .10, .34, 2.15, 2.70, DARK, .5, .02)
        m.disc(-.105, .22, 2.57, .085, (.9, .03, .015), WAIT, -1)
        m.disc(-.105, .22, 2.30, .085, (.04, .75, .30), WALK, -1)
        m.block(-.05, .07, -.05, .05, 1.0, 1.18, (.6, .38, .02), .5, .01)
    return m


def signal_us(d):
    m = Thing(d)
    m.turned([(.17, 0), (.16, .2), (.12, .3), (.08, 6.0), (0, 6.02)], STEEL, .5, sides=ROUND[d])
    m.pipe([(0, 0, 5.5), *arc((.2, 0, 5.6), (2., 0, 6.1), (6.2, 0, 6.1), (7, 5, 3, 2)[d])], .055, STEEL)
    for x in (3.4, 5.9):
        a = Thing(d)
        head(a, 0, 0, 5.05, 1, False)
        m += a.moved((x, 0, 0), math.pi / 2)
    if d < 3:
        a = Thing(d)
        head(a, .24, 0, 2.6, 1, False)
        m += a.moved((0, 0, 0), math.pi / 2)
        m.block(.12, .26, -.2, .2, 2.4, 2.8, DARK, .5, .02)
    return m


# ---- to sit, to throw away

def bench(d, color=(.16, .085, .04), iron=DARK):
    m = Thing(d)
    n = (3, 3, 2, 1)[d]
    for k in range(n):                       # slats of the seat and the back
        w = .42 / n
        m.block(-.20 + k * w, -.20 + (k + .86) * w, -.9, .9, .43, .465, color, .62, .006)
        if k < 2:
            m.block(-.27 - k * .035, -.235 - k * .035, -.9, .9, .56 + k * .16, .69 + k * .16, color, .62, .006)
    if d < 3:
        for y in (-.68, .68):
            m.pipe([(.19, y, 0), (.17, y, .42), (-.17, y, .42), (-.24, y, 0)], .022, iron, sides=(6, 5, 4)[d])
            m.pipe([(-.17, y, .42), (-.31, y, .86)], .022, iron, sides=(6, 5, 4)[d])
            if d < 2:
                m.pipe([(.19, y, .43), (.20, y, .64), (-.24, y, .66)], .016, iron, sides=5)
    return m


def bench_paris(d):
    """Two seats back to back, dark green slats on cast iron."""
    m = Thing(d)
    n = (4, 4, 2, 1)[d]
    for e in (-1, 1):
        for k in range(n):
            w = .40 / n
            a = sorted((e * (.10 + k * w), e * (.10 + (k + .85) * w)))
            m.block(a[0], a[1], -1.15, 1.15, .42 + .004 * k, .45 + .004 * k, GREEN, .5, .006)
        m.block(*sorted((e * .035, e * .06)), -1.15, 1.15, .66, .80, GREEN, .5, .005)
    if d < 3:
        for y in (-.95, 0, .95):
            m.pipe([(.44, y, 0), (.40, y, .40), (-.40, y, .40), (-.44, y, 0)], .024, GREEN, sides=(6, 5, 4)[d])
            m.pipe([(0, y, .40), (0, y, .82)], .024, GREEN, sides=(6, 5, 4)[d])
    return m


def bin_(d):
    m = Thing(d)
    m.turned([(.17, .02), (.20, .06), (.21, .84), (.225, .86), (.225, .90), (.18, .905), (.17, .82), (0, .82)] if d < 3 else [(.2, 0), (.21, .9), (0, .9)], (.045, .05, .052), .55, sides=(18, 10, 6, 4)[d])
    if d < 2:
        for k in range(14):
            a = k * math.pi / 7
            m.pipe([(.205 * math.cos(a), .205 * math.sin(a), .10), (.212 * math.cos(a), .212 * math.sin(a), .80)], .006, (.10, .105, .11), sides=4)
    return m


def bin_paris(d):
    """A hoop on a post with a clear bag."""
    m = Thing(d)
    m.pipe([(-.24, 0, 0), (-.24, 0, 1.12)], .025, (.06, .07, .065))
    t = np.linspace(0, 2 * np.pi, (17, 10, 7, 5)[d])
    for z in (.98, .30):
        m.pipe(np.stack([.20 * np.cos(t), .20 * np.sin(t), np.full(len(t), z)], 1), .012, (.06, .07, .065), sides=5)
    w = np.array([1, .96, 1.03, .97, 1.02, .95, 1.01, .98])
    rows = [np.stack([r * np.cos(a) * w[:len(a)], r * np.sin(a) * w[:len(a)], np.full(len(a), h)], 1) for r, h, a in ((r, h, np.linspace(0, 2 * np.pi, (8, 8, 6, 4)[d], endpoint=False)) for r, h in ((.19, .98), (.20, .60), (.17, .34), (.05, .30)))]
    v, f = grid(rows[::-1])
    m.add(*smooth(v, f, 60), CLOTH, (.30, .36, .33), .25)
    return m


def dumpster(d):
    m = Thing(d)
    c = (.018, .085, .045)
    v, f = box(-.52, .52, -.66, .66, .18, 1.10, .03 if d < 2 else 0)
    v[:, 0] *= 1 - .22 * np.clip((1.1 - v[:, 2]) / .9, 0, 1)
    v[:, 1] *= 1 - .10 * np.clip((1.1 - v[:, 2]) / .9, 0, 1)
    m.add(*facets(v, f), PLAIN, c, .5)
    q = np.linspace(-.56, .56, (9, 6, 4, 3)[d])
    rows = [np.stack([q, np.full(len(q), y), 1.12 + .20 * np.cos(q / .56 * 1.45)], 1) for y in (.70, -.70)]
    v, f = grid(rows, False)
    m.add(*smooth(v, f, 60), PLAIN, (.02, .10, .05), .4)
    if d < 3:
        for x in (-.36, .36):
            for y in (-.5, .5):
                m.add(*smooth(*(lambda v, f: (v + np.array([x, y, .09]), f))(*lathe([(0, -.03), (.09, -.03), (.09, .03), (0, .03)], (10, 7, 5)[d], 1)), 40), PLAIN, DARK, .8)
    if d < 2:
        for y in (-.68, .68):
            m.pipe([(-.36, y, .98), (.36, y, .98)], .018, DARK)
    return m


def wheelie(d, color=(.030, .032, .034)):
    m = Thing(d)
    v, f = box(-.27, .27, -.24, .24, .06, .98, .02 if d < 2 else 0)
    v[:, 0] *= 1 - .20 * np.clip((.98 - v[:, 2]) / .9, 0, 1)
    v[:, 1] *= 1 - .16 * np.clip((.98 - v[:, 2]) / .9, 0, 1)
    m.add(*facets(v, f), PLAIN, color, .55)
    m.block(-.31, .30, -.27, .27, .98, 1.05, (.035, .085, .05), .5, .025)
    if d < 3:
        for y in (-.22, .22):
            v, f = lathe([(0, -.025), (.10, -.025), (.10, .025), (0, .025)], (12, 8, 5)[d], 1)
            m.add(*smooth(v + np.array([-.22, y, .10]), f, 40), PLAIN, DARK, .8)
        m.pipe([(-.33, -.2, .95), (-.33, .2, .95)], .014, color)
    return m


def bags(d):
    m = Thing(d)
    r = np.random.default_rng(4)
    for x, y, s in ((0, 0, .34), (.30, .34, .28), (-.10, .52, .30)):
        n = (12, 8, 6, 4)[d]
        t = np.linspace(0, 2 * np.pi, n, endpoint=False)
        rows = []
        for h, k in ((0, .75), (.25, 1.05), (.6, 1.), (1.0, .75), (1.35, .30), (1.5, .10), (1.75, .22))[:7 if d < 2 else 6]:
            rows.append(np.stack([x + s * k * np.cos(t) * r.uniform(.86, 1.1, n), y + s * k * np.sin(t) * r.uniform(.86, 1.1, n), np.full(n, h * s * 1.15)], 1))
        v, f = grid(rows)
        m.add(*smooth(v, f, 50), CLOTH, (.012, .012, .014), .28)
    return m


# ---- posts and guards

def bollard(d):
    return Thing(d).turned([(.06, 0), (.06, .80), (.05, .86), (0, .88)], DARK, .45, sides=(14, 9, 6, 4)[d]).turned([(.0615, .66), (.0615, .74)], (.6, .6, .6), .4, sides=(14, 9, 6, 4)[d])


def bollard_paris(d):
    return Thing(d).turned([(.05, 0), (.05, .06), (.034, .10), (.034, .98), (.05, 1.0), (.062, 1.05), (.055, 1.10), (.03, 1.13), (0, 1.135)] if d < 2 else [(.04, 0), (.036, 1.0), (.06, 1.06), (0, 1.13)], (.045, .032, .024), .45, sides=(12, 8, 5, 4)[d])


def cone(d):
    m = Thing(d)
    m.block(-.19, .19, -.19, .19, 0, .035, DARK, .8)
    for a, b, c in ((0, .30, (.62, .10, .01)), (.30, .42, (.7, .7, .68)), (.42, .52, (.62, .10, .01)), (.52, .60, (.7, .7, .68)), (.60, .72, (.62, .10, .01))):
        r = lambda h: .135 - h * .155  # noqa: E731
        m.turned([(r(a), .035 + a), (r(b), .035 + b)], c, .5, sides=(16, 10, 6, 4)[d])
    return m


def sign_post(d):
    """The picture stands in one of 8 x 8 cells; how large the panel is follows from the picture itself."""
    m = Thing(d)
    m.pipe([(0, 0, 0), (0, 0, 2.95)], .030, STEEL, .5)
    m.picture(.036, -.35, .35, 2.20, 2.90, 9, 8)
    if d < 2:
        for z in (2.40, 2.70):
            m.block(-.034, .034, -.05, .05, z - .015, z + .015, STEEL, .5)
    return m


def stop_pole(d):
    m = Thing(d)
    m.pipe([(0, 0, 0), (0, 0, 2.75)], .032, (.12, .125, .13), .5)
    m.across(.021, -.62, -.03, 2.12, 2.71, 9, 8, face=1)
    m.across(-.021, -.62, -.03, 2.12, 2.71, 9, 8, face=-1)
    m.block(-.06, .06, -.20, .20, 1.15, 1.70, (.3, .31, .32), .5, .01)
    if d < 3:
        m.sheet([(.062, -.18, 1.17), (.062, .18, 1.17), (.062, .18, 1.68), (.062, -.18, 1.68)], PLAIN, (.62, .62, .60), .2)
    if d < 2:
        for k in range(9):
            z = 1.62 - k * .05
            m.sheet([(.0635, -.15, z), (.0635, -.15 + .30 * (.55 + .45 * math.sin(k * 7.) ** 2), z), (.0635, -.15 + .30 * (.55 + .45 * math.sin(k * 7.) ** 2), z + .012), (.0635, -.15, z + .012)], PLAIN, (.05, .05, .06), .3)
    return m


# ---- waiting for a bus

def shelter(d):
    m = Thing(d)
    c = (.055, .058, .062)
    for y in (-1.85, 1.85):
        m.block(-.72, -.64, y - .04, y + .04, 0, 2.42, c, .4, .008)
    m.block(-.80, .72, -2.0, 2.0, 2.40, 2.50, c, .4, .02)
    m.block(-.73, -.67, -1.85, 1.85, .28, .33, c, .4)
    for a, b in ((-1.80, -.62), (-.60, .60), (.62, 1.80)):       # glass of the back
        m.sheet([(-.70, a, .34), (-.70, b, .34), (-.70, b, 2.36), (-.70, a, 2.36)], GLASS, (.02, .022, .022), .03)
    m.block(-.62, .30, 1.82, 1.94, .20, 2.05, c, .4, .015)       # the case of a poster
    m.across(1.945, -.56, .24, .40, 1.90, 11, 4, 1., 1)
    m.across(1.815, -.56, .24, .40, 1.90, 11, 4, 1., -1)
    if d < 3:
        m.block(-.58, -.24, -1.3, .9, .44, .49, (.18, .10, .05), .5, .01)
        for y in (-1.0, .6):
            m.block(-.60, -.30, y - .03, y + .03, 0, .44, c, .4)
        m.glow([(.5, -1.7, 2.395), (.4, -1.7, 2.395), (.4, 1.7, 2.395), (.5, 1.7, 2.395)][::-1])
    return m


def morris(d):
    """A round column for posters under a small dome."""
    m = Thing(d)
    n = (28, 16, 10, 6)[d]
    m.turned([(.78, 0), (.78, .30), (.70, .36), (.66, .38)], GREEN, .45, sides=n)
    for k in range(4):
        q = max(2, n // 4 + 1)
        t = np.linspace(k * np.pi / 2 + .03, (k + 1) * np.pi / 2 - .03, q)
        e = np.stack([.665 * np.cos(t), .665 * np.sin(t)], 1)
        for i in range(q - 1):
            u0, u1 = i / (q - 1), (i + 1) / (q - 1)
            m.sheet([(*e[i], .45), (*e[i + 1], .45), (*e[i + 1], 2.55), (*e[i], 2.55)], SIGN, ((4 / 255) ** 2, 0, 0), .8, uv=[(u0, 1), (u1, 1), (u1, 0), (u0, 0)], layer=11)
        if d < 3:
            a = k * np.pi / 2
            m.pipe([(.67 * math.cos(a), .67 * math.sin(a), .38), (.67 * math.cos(a), .67 * math.sin(a), 2.62)], .03, GREEN, sides=5)
    m.turned([(.66, 2.56), (.86, 2.66), (.90, 2.76), (.84, 2.80), (.80, 2.95), (.62, 3.22), (.34, 3.40), (.10, 3.48), (.08, 3.60), (.11, 3.66), (.03, 3.76), (0, 3.95)], GREEN, .45, sides=n)
    return m


def kiosk(d, color=(.05, .075, .07)):
    m = Thing(d)
    m.block(-1.0, 1.0, -1.5, 1.5, .05, 2.45, color, .5, .03)
    m.block(-1.25, 1.35, -1.75, 1.75, 2.45, 2.62, color, .45, .04)
    m.block(-.8, .8, -1.2, 1.2, 2.62, 2.80, (.09, .10, .10), .5)
    m.sheet([(1.004, -1.2, .95), (1.004, 1.2, .95), (1.004, 1.2, 2.10), (1.004, -1.2, 2.10)], INSIDE, (.012, .012, .013), .6)
    m.block(1.0, 1.42, -1.3, 1.3, .84, .92, (.25, .25, .25), .5, .01)
    m.glow([(1.006, -1.1, 1.98), (1.006, 1.1, 1.98), (1.006, 1.1, 2.04), (1.006, -1.1, 2.04)])
    if d < 3:                                 # covers of papers, bottles on the shelf
        r = np.random.default_rng(2)
        for row in range(3):
            for k in range(11):
                y, z = -1.1 + k * .2, 1.0 + row * .30
                c = np.array([(.5, .06, .05), (.06, .14, .4), (.62, .58, .5), (.6, .42, .05), (.05, .25, .12), (.65, .64, .62)][r.integers(6)])
                m.sheet([(1.008, y, z), (1.008, y + .16, z), (1.008, y + .16, z + .23), (1.008, y, z + .23)], PLAIN, c * r.uniform(.5, 1), .35)
    for y, f in ((1.505, 1), (-1.505, -1)):
        m.across(y, -.45, .45, .55, 2.05, 11, 4, 1., f)
    return m


# ---- boxes, holes, water

def cabinet(d):
    m = Thing(d)
    m.block(-.21, .21, -.62, .62, .10, 1.32, (.20, .235, .215), .6, .02)
    m.block(-.24, .24, -.65, .65, 1.32, 1.37, (.18, .21, .19), .6, .01)
    m.block(-.20, .20, -.60, .60, 0, .10, CONCRETE, .8)
    if d < 2:
        for y in (-.008, .0):
            m.block(.208, .214, y, y + .008, .12, 1.30, DARK, .7)
        for y in (-.12, .10):
            m.block(.21, .235, y, y + .025, .70, .86, STEEL, .4)
        for z in (.22, .26, .30, 1.14, 1.18):
            m.block(.209, .213, -.5, -.15, z, z + .015, DARK, .7)
    return m


def manhole(d):
    m = Thing(d)
    n = (32, 20, 12, 8)[d]
    c = (.085, .078, .072)
    m.turned([(.40, .004), (.40, .010), (.335, .010), (.33, .004), (.325, .010), (.0, .010)], c, .5, sides=n)
    if d < 2:
        for i in range(-6, 7):
            for j in range(-6, 7):
                if i * i + j * j < 38 and (i + j) % 2 == 0:
                    v, f = box(i * .046 - .018, i * .046 + .018, j * .046 - .009, j * .046 + .009, .010, .015)
                    m.add(*facets(v, f), PLAIN, (.13, .12, .11), .38)
    return m


def grate(d):
    m = Thing(d)
    m.block(-.20, .20, -.30, .30, .002, .008, (.012, .012, .012), .9)
    for k in range((8, 8, 4, 2)[d]):
        w = .56 / (8, 8, 4, 2)[d]
        m.block(-.17, .17, -.28 + k * w, -.28 + (k + .5) * w, .008, .014, (.10, .095, .088), .5)
    for x in (-.20, .17):
        m.block(x, x + .03, -.30, .30, .008, .014, (.10, .095, .088), .5)
    return m


def tree_grate(d):
    """The iron square around a trunk."""
    m = Thing(d)
    n = (11, 11, 6, 3)[d]
    for k in range(n):
        x = -.72 + 1.44 * k / n
        for a, b in ((-.72, -.25), (.25, .72)) if abs(x + .06) < .28 else ((-.72, .72),):
            m.block(x, x + 1.44 / n * .62, a, b, .006, .016, (.075, .062, .052), .55)
    m.block(-.74, .74, -.74, .74, .001, .005, (.05, .038, .026), .95)
    return m


def hydrant(d):
    m = Thing(d)
    c = (.42, .028, .016)
    m.turned([(.15, 0), (.15, .05), (.10, .06), (.095, .50), (.13, .52), (.13, .56), (.10, .57), (.09, .66), (.05, .72), (.03, .73), (.03, .78), (0, .78)], c, .45, sides=(16, 10, 7, 4)[d])
    if d < 3:
        for y, r in ((-1, .045), (1, .045)):
            m.pipe([(0, .08 * y, .42), (0, .17 * y, .42)], r, (.5, .5, .48), sides=(8, 6, 5)[d])
        m.pipe([(.08, 0, .40), (.19, 0, .40)], .062, (.5, .5, .48), sides=(8, 6, 5)[d])
    return m


def postbox(d):
    """A pillar in the colour that the country has."""
    m = Thing(d)
    m.block(-.20, .20, -.27, .27, .45, 1.32, (.5, .5, .5), 1., .03, METAL)
    m.block(-.23, .23, -.30, .30, 1.32, 1.38, (.5, .5, .5), 1., .02, METAL)
    m.block(-.10, .10, -.12, .12, 0, .45, (.12, .12, .13), .5)
    m.block(.198, .215, -.18, .18, 1.12, 1.16, DARK, .6)
    m.sheet([(.204, -.12, .72), (.204, .12, .72), (.204, .12, .92), (.204, -.12, .92)], PLAIN, (.6, .6, .58), .3)
    return m


def vending(d):
    m = Thing(d)
    m.block(-.36, .36, -.52, .52, .05, 1.85, (.5, .5, .5), 1., .02, METAL)
    m.sheet([(.366, -.46, .95), (.366, .46, .95), (.366, .46, 1.76), (.366, -.46, 1.76)], GLOW, (.62, .66, .68), .1, uv=[(0, 0)] * 4)
    if d < 3:
        r = np.random.default_rng(6)
        for row in range(3):
            for k in range(9):
                y, z = -.42 + k * .095, .99 + row * .26
                c = np.array([(.5, .03, .03), (.03, .2, .5), (.05, .35, .14), (.55, .33, .05), (.6, .6, .58), (.12, .05, .03)][r.integers(6)])
                m.block(.367, .385, y, y + .062, z, z + .19, c, .3)
        m.block(.36, .372, -.36, .20, .28, .50, DARK, .4)
        m.block(.36, .374, .27, .44, .56, .86, (.3, .31, .32), .4)
    return m


# ---- wheels of two

def wheel2(m, x, r, tyre=.018, d=0, spokes=14):
    n = (26, 16, 10, 7)[d]
    t = np.linspace(0, 2 * np.pi, n + 1)
    ring = lambda q: np.stack([x + q * np.cos(t), np.zeros(n + 1), r + q * np.sin(t)], 1)  # noqa: E731
    m.pipe(ring(r - tyre), tyre, (.016, .016, .017), .8, sides=(7, 5, 4, 3)[d])
    if d < 2:
        m.pipe(ring(r - tyre * 2.4), tyre * .5, STEEL, .3, METAL, sides=4)
        for k in range(spokes if not d else spokes // 2):
            a = 2 * np.pi * k / (spokes if not d else spokes // 2)
            m.pipe([(x, .02 * (-1) ** k, r), (x + (r - tyre * 2.4) * math.cos(a), 0, r + (r - tyre * 2.4) * math.sin(a))], .0016 if not d else .005, STEEL, .3, METAL, sides=3)
        m.pipe([(x, -.04, r), (x, .04, r)], .02, STEEL, .3, METAL, sides=6)


def bicycle(d):
    m = Thing(d)
    p = dict(color=(.5, .5, .5), rough=1., made=METAL)
    wheel2(m, .52, .34, d=d)
    wheel2(m, -.52, .34, d=d)
    seat, crank, neck, fork = (-.17, 0, .74), (-.04, 0, .29), (.36, 0, .80), (.40, 0, .66)
    for a, b, r in ((crank, seat, .015), (crank, fork, .018), ((-.155, 0, .70), neck, .015), (fork, neck, .019)):
        m.pipe([a, b], r if d < 2 else .024, sides=(8, 5, 4, 3)[d], **p)
    for y in (-.05, .05):
        m.pipe([crank, (-.52, y, .34)], .010 if d < 2 else .02, sides=(6, 4, 3, 3)[d], **p)
        m.pipe([(-.15, 0, .70), (-.52, y, .34)], .008 if d < 2 else .02, sides=(6, 4, 3, 3)[d], **p)
        m.pipe([fork, (.44, y, .60), (.52, y, .34)], .010 if d < 2 else .02, sides=(6, 4, 3, 3)[d], **p)
    m.pipe([seat, (-.20, 0, .90)], .013 if d < 2 else .02, STEEL, .3, METAL, sides=5)
    m.block(-.32, -.06, -.07 if d < 2 else -.05, .07 if d < 2 else .05, .89, .95, DARK, .7, .02)
    m.pipe([neck, (.34, 0, .96), (.36, 0, .98)], .013 if d < 2 else .02, STEEL, .3, METAL, sides=5)
    m.pipe([(.22, -.29, 1.0), (.34, -.20, 1.01), (.37, 0, .98), (.34, .20, 1.01), (.22, .29, 1.0)], .012 if d < 2 else .02, DARK, .5, sides=5)
    if d < 2:
        v, f = lathe([(0, .045), (.09, .045), (.095, .052), (.0, .055)], 18, 1)
        m.add(*smooth(v + np.array([-.04, 0, .29]), f, 40), METAL, STEEL, .35)
        m.pipe([(-.04, .05, .29), (.10, .06, .20), (.10, .16, .20)], .009, STEEL, .35, METAL, sides=5)
        m.pipe([(-.04, -.05, .29), (-.18, -.06, .38), (-.18, -.16, .38)], .009, STEEL, .35, METAL, sides=5)
        m.pipe([(-.04, .05, .38), (-.52, .05, .375)], .005, DARK, .5, sides=3)
        m.pipe([(-.04, .05, .20), (-.52, .05, .305)], .005, DARK, .5, sides=3)
        for x in (.52, -.52):                 # mudguards
            t = np.linspace(.5 if x > 0 else .1, 2.6 if x > 0 else 3.0, 10)
            rows = [np.stack([x + .365 * np.cos(t), np.full(10, y), .34 + .365 * np.sin(t)], 1) for y in (-.022, .022)]
            v, f = grid(rows, False)
            m.add(*smooth(v, f, 80), PLAIN, DARK, .35)
        m.pipe([(-.20, 0, .74), (-.72, 0, .72)], .006, DARK)
        for y in (-.06, .06):
            m.pipe([(-.24, y * .5, .72), (-.74, y, .72), (-.56, y, .36)], .006, DARK, sides=4)
        m.block(.42, .47, -.03, .03, .84, .90, (.7, .7, .68), .1, .01, WHITE)
        m.block(-.76, -.745, -.03, .03, .66, .72, (.4, .01, .01), .2, .0, RED)
    return m


def scooter(d):
    """A motor scooter on its stand."""
    m = Thing(d)
    p = (.5, .5, .5)
    for x in (.62, -.60):
        n = (20, 13, 8, 5)[d]
        v, f = lathe([(.10, -.05), (.20, -.055), (.24, -.035), (.25, 0), (.24, .035), (.20, .055), (.10, .05)], n, 1)
        m.add(*smooth(v + np.array([x, 0, .25]), f, 50), PLAIN, DARK, .8)
        v, f = lathe([(0, -.045), (.16, -.04), (.165, .04), (0, .045)], n, 1)
        m.add(*smooth(v + np.array([x, 0, .25]), f, 40), METAL, STEEL, .35)

    def hull(rows, color=p, rough=1., made=METAL):       # x, z, half width, half height of a cut; joined to a body
        n = (12, 8, 6, 4)[d]
        t = np.linspace(0, 2 * np.pi, n, endpoint=False)
        e = lambda q: np.sign(q) * np.abs(q) ** .75  # noqa: E731
        r = [np.stack([np.full(n, x) + tilt * h * np.sin(t), w * e(np.cos(t)), z + h * e(np.sin(t))], 1) for x, z, w, h, tilt in rows]
        r = [np.repeat(r[0].mean(0)[None], n, 0), *r, np.repeat(r[-1].mean(0)[None], n, 0)]
        v, f = grid(r)
        m.add(*smooth(v, f, 45), made, color, rough)
    hull([(-.86, .74, .05, .05, 0), (-.80, .70, .13, .11, 0), (-.50, .60, .19, .17, 0), (-.15, .52, .18, .17, 0), (-.02, .42, .15, .10, 0)])
    hull([(-.02, .30, .15, .05, 0), (.30, .27, .16, .045, 0), (.42, .30, .14, .05, 0)], (.03, .03, .032), .7, PLAIN)
    hull([(.40, .62, .20, .36, -.28), (.47, .62, .19, .36, -.28), (.55, .64, .10, .26, -.28)])
    hull([(.42, .54, .05, .05, 0), (.62, .53, .07, .03, 0), (.86, .42, .05, .03, 0)])
    hull([(-.80, .84, .11, .03, 0), (-.45, .82, .16, .045, 0), (-.10, .76, .13, .05, 0), (.0, .74, .08, .03, 0)], (.02, .018, .017), .7, PLAIN)
    hull([(.24, 1.02, .08, .05, 0), (.34, 1.0, .11, .075, 0), (.40, .98, .08, .05, 0)])
    m.pipe([(.16, -.34, 1.06), (.28, -.18, 1.04), (.30, .18, 1.04), (.16, .34, 1.06)], .015 if d < 2 else .025, DARK, sides=5)
    m.block(.39, .42, -.06, .06, .94, 1.04, (.7, .7, .68), .1, .01, WHITE)
    m.block(-.875, -.86, -.07, .07, .70, .76, (.4, .01, .01), .2, .0, RED)
    m.pipe([(.40, 0, .60), (.62, .08, .25)], .02, DARK, sides=5)
    if d < 2:
        for y in (-.26, .26):
            m.pipe([(.22, y, 1.05), (.25, y * 1.15, 1.22)], .006, DARK, sides=4)
            m.block(.24, .255, y * 1.15 - .055, y * 1.15 + .055, 1.20, 1.27, DARK, .4, .004)
        m.pipe([(-.25, -.17, .28), (-.72, -.19, .33)], .045, (.05, .05, .052), .4, sides=8)
        m.block(-.90, -.885, -.09, .09, .50, .62, (.6, .6, .58), .4)
    return m


def rack(d):
    m = Thing(d)
    for k in range(4 if d < 3 else 2):
        x = 0
        y = -1.2 + k * (.8 if d < 3 else 2.4)
        m.pipe([(x - .35, y, 0), (x - .35, y, .68), *arc((x - .35, y, .70), (x - .35, y, .82), (x - .23, y, .82), (5, 3, 2, 2)[d]), *arc((x + .23, y, .82), (x + .35, y, .82), (x + .35, y, .70), (5, 3, 2, 2)[d]), (x + .35, y, 0)], .024, STEEL, .35, METAL)
    return m


# ---- wires

def pole(d):
    """Concrete, with two arms, a transformer and a lamp; wires are things of their own."""
    m = Thing(d)
    m.turned([(.17, 0), (.095, 9.6), (0, 9.62)], CONCRETE, .85, sides=(14, 9, 6, 4)[d])
    for z in (9.1, 8.4):
        m.block(-.04, .04, -.95, .95, z, z + .08, (.25, .255, .26), .5)
        if d < 3:
            for y in (-.85, -.35, .35, .85):
                m.turned([(.02, z + .08), (.045, z + .11), (.03, z + .14), (.045, z + .17), (0, z + .21)], (.45, .42, .38), .2, at=(0, y), sides=(8, 6, 4)[d])
    m.turned([(0, 7.0), (.24, 7.0), (.25, 7.05), (.25, 7.75), (.22, 7.80), (0, 7.84)], (.33, .34, .34), .5, at=(-.38, 0), sides=(16, 10, 6, 4)[d])
    if d < 2:
        for k in range(10):
            m.pipe([(0, -.16, 2.2 + k * .45), (0, .16, 2.2 + k * .45)], .009, STEEL, .5, sides=4)
        m.block(.12, .20, -.10, .10, 1.9, 2.3, (.4, .41, .41), .5, .01)
        m.pipe([(.13, .05, 2.3), (.10, .05, 7.1)], .02, DARK, sides=5)
    return m


def wire(d):
    """A bundle one metre long: the engine stretches it to the span and lets it sag."""
    m = Thing(d)
    x = np.linspace(-.5, .5, (17, 13, 9, 5)[d])
    for y, z, r in ((-.85, 9.31, .007), (-.35, 9.31, .007), (.85, 9.31, .007), (.35, 8.61, .010), (-.35, 8.61, .010), (0, 7.2, .024), (.05, 6.7, .018)):
        if d > 1 and r < .01 and y > 0:
            continue
        m.add(*smooth(*tube(np.stack([x, np.full(len(x), y), np.full(len(x), z)], 1), r * (1, 1.2, 1.8, 2.5)[d], 3, False), 80), PLAIN, (.02, .02, .021), .6)
    return m


# ---- tables on the pavement

def cafe_table(d):
    m = Thing(d)
    n = (22, 14, 8, 6)[d]
    m.turned([(0, .705), (.30, .705), (.305, .715), (.305, .725), (.30, .73), (0, .73)], (.42, .40, .37), .25, sides=n)
    m.turned([(.303, .702), (.309, .712), (.309, .724), (.303, .732)], (.45, .30, .12), .3, made=METAL, sides=n)
    m.turned([(.21, 0), (.20, .02), (.05, .05), (.025, .09), (.025, .70)], DARK, .45, sides=(12, 8, 5, 4)[d])
    if d < 2:
        m.turned([(0, .732), (.055, .732), (.065, .742), (.0, .742)], (.62, .61, .58), .15, at=(.08, .07), sides=14)
        m.turned([(.02, .742), (.034, .755), (.038, .79), (.034, .79), (.03, .76), (0, .755)], (.62, .61, .58), .15, at=(.08, .07), sides=12)
    return m


def cafe_chair(d):
    m = Thing(d)
    cane = (.33, .19, .085)
    m.block(-.20, .20, -.20, .20, .43, .46, (.42, .36, .24), .6, .012)
    for y in (-.18, .18):
        m.pipe([(.19, y, 0), (.17, y, .44)], .013, cane, .5, sides=(7, 5, 4, 3)[d])
        m.pipe([(-.22, y, 0), (-.19, y, .44), (-.25, y * .95, .88)], .013 if d < 2 else .02, cane, .5, sides=(7, 5, 4, 3)[d])
    m.pipe([(-.25, -.17, .86), (-.28, -.09, .92), (-.28, .09, .92), (-.25, .17, .86)], .014 if d < 2 else .022, cane, .5, sides=(7, 5, 4, 3)[d])
    if d < 3:
        n = (6, 6, 2)[d]
        for k in range(n):                    # woven back: bands of two colours
            z = .56 + k * .30 / n
            x = -.205 - (z - .44) * .14
            m.sheet([(x, -.16, z), (x, .16, z), (x - .3 / n * .14, .16, z + .30 / n), (x - .3 / n * .14, -.16, z + .30 / n)], CLOTH, (.05, .12, .08) if k % 2 else (.55, .50, .40), .5, back=True)
    return m


def parasol(d):
    m = Thing(d)
    m.pipe([(0, 0, 0), (0, 0, 2.55)], .022, (.28, .18, .09), .5)
    m.block(-.25, .25, -.25, .25, 0, .06, CONCRETE, .8)
    r, h = 1.5, 2.15
    c = np.array([(r, r), (-r, r), (-r, -r), (r, -r)], float)
    for k in range(4):
        a, b = c[k], c[(k + 1) % 4]
        t = np.array([[[*a, h], [*b, h], [0, 0, 2.62]]])
        n = np.cross(t[0, 1] - t[0, 0], t[0, 2] - t[0, 0])
        n /= np.linalg.norm(n)
        m.add(t, n, METAL, (.5, .5, .5), .98).add(t[:, ::-1], -n, METAL, (.5, .5, .5), .98)
        m.sheet([(*a, h - .16), (*b, h - .16), (*b, h), (*a, h)], METAL, (.5, .5, .5), .98, back=True)
        if d < 2:
            m.pipe([(*a * .98, h), (0, 0, 2.58)], .009, (.28, .18, .09), sides=4)
    return m


def planter(d):
    m = Thing(d)
    m.block(-.24, .24, -.50, .50, 0, .48, (.055, .058, .06), .55, .015)
    r = np.random.default_rng(9)
    for k in range((150, 60, 20, 8)[d]):      # box leaves: a clipped bush
        q = r.normal(size=3)
        q /= np.linalg.norm(q)
        p = np.array([q[0] * .24, q[1] * .48, .72 + q[2] * .27])
        s = (.075, .12, .20, .30)[d] * r.uniform(.8, 1.3)
        u = np.cross(q, r.normal(size=3))
        u /= np.linalg.norm(u)
        w = np.cross(q, u) * .6
        m.sheet([p - u * s, p - w * s, p + u * s, p + w * s], LEAF, np.array([.035, .085, .022]) * r.uniform(.6, 1.4), .6)
    v, f = box(-.18, .18, -.42, .42, .45, .92)
    m.add(*facets(v, f), LEAF, (.018, .042, .012), .9)
    return m


def blade(d):
    """A shop's sign that sticks out of a wall: the wall is behind, at x = 0; hung at 3 m."""
    m = Thing(d)
    m.block(0, .10, -.03, .03, 3.15, 3.22, DARK, .5)
    m.block(0, .10, -.03, .03, 3.55, 3.62, DARK, .5)
    m.block(.10, .82, -.055, .055, 3.02, 3.74, (.10, .10, .105), .4, .01)
    m.across(.0565, .12, .80, 3.04, 3.72, 10, 8, 1., 1)
    m.across(-.0565, .12, .80, 3.04, 3.72, 10, 8, 1., -1)
    return m


def board(d):
    """A folding board with the menu in front of a door."""
    m = Thing(d)
    for f in (1, -1):
        a, b = np.array([.24 * f, 0, 0]), np.array([.03 * f, 0, 1.0])
        y = .30 * f
        m.sheet([a - [0, y, 0], a + [0, y, 0], b + [0, y, 0], b - [0, y, 0]], PLAIN, (.18, .10, .05), .6, back=True)
        o = np.array([.006 * f, 0, .002])
        a2, b2, y2 = a * .92 + b * .08 + o, a * .06 + b * .94 + o, y * .86
        m.sheet([a2 - [0, y2, 0], a2 + [0, y2, 0], b2 + [0, y2, 0], b2 - [0, y2, 0]], PLAIN, (.018, .019, .019), .8)
        if d < 2:
            r = np.random.default_rng(3)
            for k in range(8):
                u = b2 + (a2 - b2) * (.10 + k * .10)
                w = (a2 - b2) * .022
                l = r.uniform(.35, .9)
                q = np.array([0, y2, 0])
                n = np.array([.003 * f, 0, 0])
                m.sheet([u - q * .85 + w + n, u - q * .85 + q * 1.7 * l + w + n, u - q * .85 + q * 1.7 * l + n, u - q * .85 + n], PLAIN, (.45, .44, .40), .9)
    return m


# ---- fences and hedges: a piece two metres long, x looks across it

def railing(d, high=1.15, kerb=0., gap=.125, r=.0085):
    """Bars with points between two rails."""
    m = Thing(d)
    if kerb:
        m.block(-.15, .15, -1.0, 1.0, -.35, kerb, (.42, .39, .33), .85, .015)
    lo, hi = kerb + .12, high - .14
    for z in (lo, hi) + ((high - .32,) if high > 1.6 else ()):
        m.block(-.018, .018, -1.0, 1.0, z - .010, z + .010, DARK, .45)
    n = round(2 / gap)
    step = (1, 1, 2, 4)[d]
    for k in range(0, n, step):
        y = -1 + (k + .5 * step) * gap
        a = r if d < 2 else r * step * .8
        post = k in (0, n // 2) and d < 2
        if post:
            a = r * 2
        c = np.array([(a, 0), (0, a), (-a, 0), (0, -a)]) if d else a * np.stack([np.cos(np.arange(6) * np.pi / 3), np.sin(np.arange(6) * np.pi / 3)], 1)
        q = len(c)
        top = high - .06
        v = np.concatenate([np.column_stack([c[:, 0], c[:, 1] + y, np.full(q, z)]) for z in (-.2 if not kerb else kerb, top)])
        f = np.array([t for i in range(q) for t in ((i, (i + 1) % q, q + (i + 1) % q), (i, q + (i + 1) % q, q + i))])
        m.add(*smooth(v, f, 80), PLAIN, DARK, .45)
        if d < 2:      # the point: a small leaf of iron
            b = 2.1 * a
            v = np.array([(a * .7, y, top), (0, y + b, top + .035), (-a * .7, y, top), (0, y - b, top + .035), (0, y, high + (.05 if post else .02)), (0, y, top - .012)])
            f = np.array([(5, 0, 1), (5, 1, 2), (5, 2, 3), (5, 3, 0), (0, 4, 1), (1, 4, 2), (2, 4, 3), (3, 4, 0)])
            m.add(*facets(v, f), PLAIN, DARK, .45)
    return m


def railing_high(d):
    return railing(d, 2.25, .35, .14, .0105)


def hoops(d):
    """Low bent rods round the flower beds."""
    m = Thing(d)
    if d == 3:
        return m.block(-.01, .01, -1, 1, .33, .36, GREEN, .5)
    w = .30
    for k in range(10):
        y = -1 + .1 + k * .2
        m.pipe([(0, y - w / 2, -.1), (0, y - w / 2, .28), *arc((0, y - w / 2, .30), (0, y - w / 2, .46), (0, y, .46), (5, 3, 2)[d]), *arc((0, y, .46), (0, y + w / 2, .46), (0, y + w / 2, .30), (5, 3, 2)[d]), (0, y + w / 2, -.1)], .008, GREEN, sides=(6, 4, 3)[d])
    return m.block(-.006, .006, -1, 1, .14, .155, GREEN, .5)


def hedge(d):
    """A clipped hedge, 0.8 m high: leaves over a dark core."""
    m = Thing(d)
    r = np.random.default_rng(4)
    for k in range((900, 260, 70, 20)[d]):
        s = (.045, .075, .14, .27)[d] * r.uniform(.8, 1.25)
        side = r.choice(5, p=(.32, .32, .30, .03, .03))
        y, z, x = r.uniform(-1, 1), r.uniform(.02, .80), r.uniform(-.26, .26)
        p, q = [((.27, y, z), (1, 0, .15)), ((-.27, y, z), (-1, 0, .15)), ((x, y, .80), (0, 0, 1)), ((x, 1, z), (0, 1, .1)), ((x, -1, z), (0, -1, .1))][side]
        p = np.array(p) + r.normal(size=3) * .012
        q = np.array(q) + r.normal(size=3) * .45
        q /= np.linalg.norm(q)
        u = np.cross(q, r.normal(size=3))
        u /= np.linalg.norm(u)
        w = np.cross(q, u) * .6
        m.sheet([p - u * s, p - w * s, p + u * s, p + w * s], LEAF, np.array([.036, .080, .022]) * r.uniform(.6, 1.45), .6)
    v, f = box(-.245, .245, -1, 1, -.1, .775)
    m.add(*facets(v, f), LEAF, (.017, .038, .011), .9)
    return m


def flowers(d):
    """A metre of a bed: low green with blossoms of a summer bedding."""
    m = Thing(d)
    r = np.random.default_rng(12)
    hue = [(.80, .28, .02), (.75, .55, .03), (.55, .03, .04), (.42, .08, .35), (.70, .66, .55)]
    for k in range((110, 40, 14, 5)[d]):      # leaves
        x, y = r.uniform(-.5, .5, 2)
        h, w, a = r.uniform(.12, .30), (.022, .04, .08, .16)[d] * r.uniform(.8, 1.4), r.uniform(0, 6.3)
        u, v = np.array([math.cos(a), math.sin(a), 0]), np.array([-math.sin(a), math.cos(a), 0]) * .1
        m.sheet([np.array([x, y, 0]) - u * w * .4, np.array([x, y, h * .55]) - u * w + v * .4, np.array([x, y, h]) + v, np.array([x, y, h * .55]) + u * w + v * .4], LEAF, np.array([.05, .12, .03]) * r.uniform(.6, 1.5), .6)
    for k in range((64, 30, 14, 7)[d]):      # blossoms: a cup of petals
        x, y, z, q = *r.uniform(-.48, .48, 2), r.uniform(.24, .40), (.030, .042, .06, .085)[d] * r.uniform(.75, 1.25)
        c = np.array(hue[int((y + .5) * 2.4 + r.uniform(0, 2.6)) % 5]) * r.uniform(.8, 1.1)
        n = (6, 5, 4, 4)[d]
        t = r.uniform(0, 6.3) + np.arange(n) * 2 * np.pi / n
        rim = np.stack([x + q * np.cos(t), y + q * np.sin(t), np.full(n, z + q * .35)], 1)
        a = np.array([[[x, y, z], rim[i], rim[(i + 1) % n]] for i in range(n)])
        m.add(*facets(a.reshape(-1, 3), np.arange(3 * n).reshape(-1, 3)), LEAF, c, .7)
        if d == 0:
            m.pipe([(x, y, .05), (x, y, z)], .0025, (.05, .12, .03), sides=3)
    return m


THINGS = [('lamp', lamp), ('lantern', lantern), ('signal', signal), ('bench', bench), ('bin', bin_), ('benchParis', bench_paris), ('binParis', bin_paris), ('dumpster', dumpster), ('wheelie', wheelie), ('bollard', bollard),
          ('bollardParis', bollard_paris), ('bicycle', bicycle), ('rack', rack), ('shelter', shelter), ('stopPole', stop_pole), ('signPost', sign_post), ('cabinet', cabinet), ('manhole', manhole), ('grate', grate), ('morris', morris),
          ('kiosk', kiosk), ('postbox', postbox), ('hydrant', hydrant), ('vending', vending), ('pole', pole), ('wire', wire), ('cafeTable', cafe_table), ('cafeChair', cafe_chair), ('parasol', parasol), ('planter', planter), ('cone', cone),
          ('bags', bags), ('blade', blade), ('board', board), ('signalUS', signal_us), ('scooter', scooter), ('treeGrate', tree_grate), ('railing', railing), ('railingHigh', railing_high), ('hoops', hoops), ('hedge', hedge), ('flowers', flowers)]


def size_of(m):
    p = np.concatenate(m.parts)['at'].reshape(-1, 3) / 1000
    s = p.max(0) - p.min(0)
    return [float(s[0]), float(s[1]), float(p[:, 2].max())]


def main():
    a = argparse.ArgumentParser()
    a.add_argument('out')
    a.add_argument('--only')
    a.add_argument('--preview')
    q = a.parse_args()
    made = []
    for name, make in THINGS:
        if q.only and name not in q.only.split(','):
            continue
        details = [Mesh().__iadd__(make(d)) for d in range(4)]
        made.append((name, size_of(details[0]), details))
        pickle.dump((made[-1][1], details), open(f'{q.out}/{name}.part', 'wb'))
        print(name, [round(v, 2) for v in made[-1][1]], [len(m) for m in details], flush=True)
    if q.preview:
        from preview import sheet
        sheet(made, q.preview)


if __name__ == '__main__':
    main()
