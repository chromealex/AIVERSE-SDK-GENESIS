"""The amusement park of Pripyat, that was to open on 1 May 1986. Places of the wheel, the round-about and the swings from the map, the wheel 26 m high (Wikipedia: made by
the works Attraktsion of Yeysk); twenty cabins, the shapes and the place of the bumper cars by eye."""
import math

import numpy as np

from kit import Frame, rect, ring, srgb
from works import *

TURN = math.radians(-25.6)
YELLOW, RUST, PIPE, GREY, RED, BLUE, CREAM = srgb('#c79a1c'), srgb('#6d4630'), srgb('#93948a'), srgb('#7c7b73'), srgb('#8c3a2c'), srgb('#47647a'), srgb('#b5ab92')


def put(e, n):
    """East and north of the wheel to the axes of the model: x along the wheel."""
    return e * math.cos(TURN) - n * math.sin(TURN), e * math.sin(TURN) + n * math.cos(TURN)


def cabin(B, x, y, z, r, seed):
    """A round tub under an umbrella, hung from a cross bar."""
    n = B.round(24, 6); c = np.asarray(YELLOW) * r.uniform(.78, 1.08); at = (x, y)
    if B.detail > 2:
        B.lathe(at, [(.5, z - 2.35), (.92, z - 1.35)], n, 'paint', c); B.lathe(at, [(1.15, z - .35), (.05, z + .1)], n, 'paint', c); return
    B.lathe(at, [(.02, z - 2.4), (.55, z - 2.36), (.80, z - 2.12), (.93, z - 1.75), (.97, z - 1.42), (1.02, z - 1.36), (1.02, z - 1.30), (.94, z - 1.30), (.90, z - 1.45), (.74, z - 2.05), (.02, z - 2.1)], n, 'iron', c)
    B.lathe(at, [(1.22, z - .52), (1.24, z - .44), (1.02, z - .20), (.62, z + .02), (.10, z + .14), (.02, z + .15)], n, 'iron', c); B.lathe(at, [(.02, z + .10), (.60, z - .03), (1.0, z - .25), (1.21, z - .50)], n, 'iron', np.asarray(c) * .7)
    if B.fine(.05):
        B.tube([(x, y, z - 2.35), (x, y, z + .3)], .035, 6, 'iron', PIPE)
        for k in range(4):
            a = k * math.pi / 2 + seed; B.tube([(x + .95 * math.cos(a), y + .95 * math.sin(a), z - 1.32), (x + 1.02 * math.cos(a), y + 1.02 * math.sin(a), z - .3)], .02, 5, 'iron', PIPE)
        B.lathe(at, [(.30, z - 1.62), (.32, z - 1.60), (.30, z - 1.58), (.28, z - 1.60)], 14, 'iron', GREY)
        B.lathe(at, [(.80, z - 1.92), (.48, z - 1.92), (.48, z - 1.98)], 16, 'wood', RUST)


def wheel(B):
    H, R, D = 13.7, 10.9, 1.15; N = 20; r = np.random.default_rng(26); k = B.round(8, 4); rim = [(R * math.cos(t), R * math.sin(t)) for t in np.arange(N) * 2 * math.pi / N + .07]; inner = [(.90 * x, .90 * y) for x, y in rim]
    for s in (-1, 1):
        y = s * D
        for i in range(N):
            j = (i + 1) % N; a, b, c, d = rim[i], rim[j], inner[i], inner[j]; P = lambda q, w=y: (q[0], w, H + q[1])
            B.tube([P(a), P(b)], .055, k, 'iron', PIPE); B.tube([P(c), P(d)], .04, k, 'iron', PIPE)
            if B.fine(.1) or B.detail == 2:
                B.tube([P(c), P(b)], .025, max(4, k - 2), 'iron', PIPE)
            B.tube([(a[0] * .055, s * 1.5, H + a[1] * .055), P(a)], .045, k, 'iron', PIPE)
            if B.fine(.1):
                m = ((a[0] + b[0]) * .28, (a[1] + b[1]) * .28); B.tube([P((a[0] * .56, a[1] * .56), s * 1.31), P(m, s * 1.31), P((b[0] * .56, b[1] * .56), s * 1.31)], .022, 5, 'iron', PIPE)
        # Two legs a side, braced, on blocks of concrete.
        for x in (-6.2, 6.2):
            B.tube([(x, s * 4.6, .3), (x * .04, s * 1.95, H)], .15, B.round(14, 5), 'iron', GREY); B.box(Frame((x, s * 4.6, 0), (1, 0, 0), (0, 1, 0)), -.55, .55, -.55, .55, 0, .35, 'concrete', srgb('#8f8c83'))
            if B.fine(.1):
                B.tube([(x * .62, s * 3.6, H * .38), (0, s * 3.6, H * .38)], .07, 8, 'iron', GREY); B.tube([(x * .62, s * 3.6, H * .38), (0, s * 2.75, H * .70)], .05, 6, 'iron', GREY)
    B.tube([(0, -2.3, H), (0, 2.3, H)], .24, B.round(20, 6), 'iron', GREY); B.tube([(0, -1.6, H), (0, -1.4, H)], .75, B.round(24, 8), 'iron', GREY, caps=True); B.tube([(0, 1.4, H), (0, 1.6, H)], .75, B.round(24, 8), 'iron', GREY)
    for s in (-1, 1):
        n = B.round(24, 8); f = Frame((0, s * 1.6, H), (s * -1., 0, 0), (0, 0, 1)); B.face(f, ring(n, .75), (), 0, 'iron', GREY)
    for i, (x, z) in enumerate(rim):
        B.tube([(x, -D, H + z), (x, D, H + z)], .05, k, 'iron', PIPE); cabin(B, x, 0, H + z - .12, r, i)
    # The landing stage with its rails and the box of the man at the switch.
    B.prism(rect(9.5, 5.6, 0, -2.8), 0, .42, 'concrete', srgb('#8d897f'))
    B.prism(rect(3.4, 4.2, 0, -2.1), .42, .62, 'iron', RUST); rails(B, [(-4.6, -2.7, .42), (-1.8, -2.7, .42)], PIPE, 1., 1.2); rails(B, [(1.8, -2.7, .42), (4.6, -2.7, .42)], PIPE, 1., 1.2); rails(B, [(-4.6, 2.7, .42), (4.6, 2.7, .42)], PIPE, 1., 1.2)
    x, y = 7.8, -5.; B.prism(rect(1.9, 1.9, x, y - .95), 0, 2.3, 'iron', BLUE); B.prism(rect(2.3, 2.3, x, y - 1.15), 2.3, 2.42, 'iron', RUST); B.box(Frame((x, y - .95, 1.), (1, 0, 0), (0, 0, 1)), -.7, .7, 0, .9, 0, .02, 'glass', srgb('#22282a'))


def car(B, x, y, turn, color):
    """A bumper car: a tub on a black band of rubber, a seat, a wheel and the rod that reached for the net."""
    c, s = math.cos(turn), math.sin(turn); n = B.round(32, 8); t = np.linspace(0, 2 * math.pi, n + 1); sg = lambda v, p: np.sign(v) * np.abs(v) ** p
    def loop(l, w, z, shift=0.):
        X, Y = l * sg(np.cos(t), .72) + shift, w * sg(np.sin(t), .72); return np.stack([x + X * c - Y * s, y + X * s + Y * c, np.full(n + 1, z) if np.isscalar(z) else z], 1)
    def skin(rows, stuff, col):
        P = np.stack(rows); U = np.stack(np.broadcast_arrays(t[None] * 1.0, np.arange(len(rows))[:, None] * .15), -1); B.grid(P, U, stuff, col)
    z = lambda a: .62 + .16 * np.cos(t) * 1. + a
    skin([loop(.93, .60, .20), loop(1.0, .66, .22), loop(1.02, .68, .32), loop(.98, .64, .38), loop(.94, .60, .39)], 'paint', srgb('#1d1c1a'))
    skin([loop(.94, .60, .38), loop(.92, .58, .50), loop(.80, .52, z(0)), loop(.72, .46, z(.03)), loop(.66, .41, z(-.02)), loop(.60, .37, .36), loop(.02, .02, .33)], 'iron', color)
    if B.fine(.1):
        f = Frame((x, y, 0), (c, s, 0), (-s, c, 0)); B.box(f, -.55, -.12, -.36, .36, .33, .52, 'paint', srgb('#5b2a22')); B.box(f, -.62, -.50, -.36, .36, .36, .92, 'paint', srgb('#5b2a22')); p = f(-.78, 0, 0); B.tube([p + (0, 0, .6), p + (-.12 * c, -.12 * s, 2.75)], .018, 6, 'iron', RUST)
        q = f(.28, 0, .72); B.tube([f(.42, 0, .45), q], .02, 6, 'iron', GREY); B.tube([q + np.array([-s, c, 0]) * .17 * math.cos(a) + np.array([-.35 * c, -.35 * s, .9]) * .17 * math.sin(a) for a in np.linspace(0, 2 * math.pi, 15)], .013, 5, 'paint', srgb('#1d1c1a'))


def autodrome(B):
    X, Y = put(9., -31.); L, W = 21., 12.5; x0, x1, y0, y1 = X - L / 2, X + L / 2, Y - W / 2, Y + W / 2; r = np.random.default_rng(8)
    B.prism(rect(L + 3, W + 3, X, y0 - 1.5), 0, .30, 'concrete', srgb('#88847a')); B.prism(rect(L, W, X, y0), .30, .36, 'iron', srgb('#77593f'))
    k = B.round(10, 4); xs = np.linspace(x0, x1, 8)
    for y in (y0, y1):
        for x in xs:
            B.tube([(x, y, .3), (x, y, 4.1)], .055, k, 'iron', BLUE)
        for z in (3.45, 4.1):
            B.tube([(x0, y, z), (x1, y, z)], .04, k, 'iron', BLUE)
        if B.fine(.1):
            for a, b in zip(xs, xs[1:]):
                B.tube([(a, y, 3.45), ((a + b) / 2, y, 4.1), (b, y, 3.45)], .022, 5, 'iron', BLUE)
    for x in xs:        # low trusses across; the cloth over them is long gone
        z = lambda q: 4.1 + 1.25 * (1 - ((q - Y) / (W / 2)) ** 2); q = np.linspace(y0, y1, 11); B.tube([(x, v, z(v)) for v in q], .045, k, 'iron', BLUE)
        if B.fine(.1):
            B.tube([(x, v, 4.05) for v in (y0, y1)], .03, 6, 'iron', BLUE)
            for i in range(1, 10):
                B.tube([(x, q[i], 4.05), (x, q[i], z(q[i]))], .018, 5, 'iron', BLUE); B.tube([(x, q[i - 1], 4.05), (x, q[i], z(q[i]))], .016, 4, 'iron', BLUE)
    for v in np.linspace(y0, y1, 7):
        z = 4.12 + 1.25 * (1 - ((v - Y) / (W / 2)) ** 2); B.tube([(x0, v, z), (x1, v, z)], .025, max(4, k - 3), 'iron', BLUE)
    for (a, b) in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):       # the kerb the cars ran against
        a, b = np.array([*a, .52]), np.array([*b, .52]); B.beam(a, b, .22, .3, 'wood', RUST)
    colors = [srgb(v) for v in ('#8f2f26', '#b08a22', '#38597a', '#9a4d22', '#5f7a4a', '#8c8574', '#8f2f26', '#38597a', '#b08a22')]
    for i, c in enumerate(colors):
        car(B, x0 + 2 + (i % 5) * 4.1 + r.uniform(-.7, .7), y0 + 2.4 + (i // 5) * 6.2 + r.uniform(-1.2, 1.8), r.uniform(0, 6.28), np.asarray(c) * r.uniform(.8, 1.05))


def swings(B):
    """Two boats that swung in frames of pipe."""
    for e, n, turn in ((-19, -46, .4), (-33, -56, 1.3)):
        X, Y = put(e, n); c, s = math.cos(turn), math.sin(turn); P = lambda x, y, z: (X + x * c - y * s, Y + x * s + y * c, z); k = B.round(10, 4)
        for y in (-1.2, 1.2):
            B.tube([P(-1.9, y * 1.5, 0), P(0, y, 4.6), P(1.9, y * 1.5, 0)], .06, k, 'iron', PIPE); B.tube([P(-1.05, y * 1.28, 2.), P(1.05, y * 1.28, 2.)], .04, k, 'iron', PIPE)
        B.tube([P(0, -1.3, 4.6), P(0, 1.3, 4.6)], .07, k, 'iron', PIPE); f = Frame(P(0, 0, 0), (c, s, 0), (0, 0, 1)); hull = [(-1.7, 1.55), (-1.45, .95), (-.7, .62), (.7, .62), (1.45, .95), (1.7, 1.55), (1.45, 1.45), (-1.45, 1.45)]
        for z in (-.62, .56):
            B.slab(f, hull, z, z + .06, 'iron', RED if e > -30 else BLUE)
            if B.fine(.05):
                B.face(Frame(f.at, -f.x, f.y), [(-a, b) for a, b in hull[::-1]], (), -z, 'iron', RED if e > -30 else BLUE)
        B.quad(P(-.7, -.6, .64), P(.7, -.6, .64), P(.7, .6, .64), P(-.7, .6, .64), 'wood', RUST)
        for x in (-1.2, 1.2):
            for y in (-.55, .55):
                B.tube([P(x, y, 1.4), P(0, y, 4.55)], .03, max(4, k - 3), 'iron', PIPE)


def roundabout(B):
    """The round-about of six arms on its round floor."""
    X, Y = put(-20., -30.); n = B.round(48, 12); B.lathe((X, Y), [(7.2, 0), (7.2, .35), (.02, .36)], n, 'concrete', srgb('#87837a'), smooth=False); B.lathe((X, Y), [(1.3, .36), (1.1, .9), (.55, 1.2), (.42, 3.7), (.8, 3.9), (.8, 4.2), (.05, 4.5)], B.round(28, 8), 'iron', CREAM, smooth=False)
    for i in range(12):
        a = i * math.pi / 6; c, s = math.cos(a), math.sin(a); P = lambda r, z, w=0.: (X + r * c - w * s, Y + r * s + w * c, z); B.tube([P(.7, 4.0), P(3.2, 3.5), P(5.6, 1.9)], .06, B.round(10, 4), 'iron', PIPE); B.tube([P(.5, 1.6), P(5.4, 1.75)], .035, B.round(8, 4), 'iron', PIPE)
        col = YELLOW if i % 2 else RED; f = Frame(P(5.7, 0), (-s, c, 0), (0, 0, 1)); B.box(f, -.55, .55, .75, .85, -.45, .25, 'wood', col); B.box(f, -.55, .55, .85, 1.45, .2, .28, 'wood', col, back=True)
        for w in (-.55, .55):
            B.tube([P(5.5, 1.9, w), P(5.7, .75, w)], .02, 5, 'iron', PIPE)
        B.tube([P(5.55, 1.9, -.6), P(5.55, 1.9, .6)], .03, 5, 'iron', PIPE)
    if B.fine(.3):
        t = np.linspace(.35, 2 * math.pi, 29); rails(B, [(X + 7.1 * math.cos(a), Y + 7.1 * math.sin(a), .35) for a in t], PIPE, 1., 1.6)


def build(B):
    wheel(B); autodrome(B); swings(B); roundabout(B)
