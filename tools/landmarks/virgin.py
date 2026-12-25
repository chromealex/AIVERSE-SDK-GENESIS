"""The Fountain of the Virgin (Alphonse Vigoureux, 1845) and the bandstand in the garden behind Notre-Dame."""
import math

import numpy as np

from gothic import *
from kit import Frame, arch, grow, ring, srgb, wall

PLACE = dict(name='virgin', lat=48.8525606, lon=2.3513817, turn=24.57)
IRON, ZINC, WATER, GRAY = srgb('#2f4038'), srgb('#8b9295'), srgb('#2c3a38'), srgb('#aaa08a')


def basin(B, n, r, z0, z1, t, turn=0., water=.22):
    """A many-sided trough with a rounded rim."""
    o, i = ring(n, r, turn), ring(n, r - t, turn); B.prism(o, z0, z1, 'ashlar', GRAY, False)
    for k in range(n):
        a, b, c, d = o[k], o[(k + 1) % n], i[(k + 1) % n], i[k]; B.quad((*a, z1), (*b, z1), (*c, z1), (*d, z1), 'ashlar', GRAY); B.quad((*d, z1 - water), (*c, z1 - water), (*c, z1), (*d, z1), 'ashlar', GRAY)
    B.face(Frame((0, 0, z1 - water), (1, 0, 0), (0, 1, 0)), i, (), 0, 'glass', WATER)
    if B.fine(.2):
        B.moulding(o, [(0, z1 - .26), (.09, z1 - .18), (.11, z1 - .06), (.05, z1 + .02), (-.05, z1 + .03)], 'ashlar', GRAY); B.moulding(o, [(.14, z0), (.14, .16), (0, .26)], 'ashlar', GRAY)


def fountain(B):
    S = 'plaster'; basin(B, 6, 5.4, -.5, .62, .42); basin(B, 6, 3.0, .3, 1.45, .3)
    six, three = ring(6, 1.75), [2 * math.pi * k / 3 for k in range(3)]; B.prism(six, .5, 4.4, 'ashlar', STONE)
    if B.fine(.3):
        B.moulding(six, [(0, 1.5), (.2, 1.6), (.2, 1.75), (0, 1.95)], 'ashlar', STONE); B.moulding(six, [(0, 4.0), (.12, 4.1), (.3, 4.3), (.3, 4.5), (-.2, 4.7)], 'ashlar', STONE)
        for k in range(6):
            f, l = wall(six[k], six[(k + 1) % 6]); B.hood(f, tip(1.36, 3.95, 2.0, .6, B.round(12, 6))[2:], tip(1.14, 3.78, 2.0, .6, B.round(12, 6))[2:], 0, .1, S, STONE); B.face(f, tip(1.1, 3.74, 2.0, .6, 8), (), .012, S, OLD)
            if B.fine(.16):
                gable(B, f.move(0, 0, .06), 1.5, 1.2, 3.35, .16, eye=.6, top=.4)
    for a in three:      # an archangel before every other side, a dragon at his feet pours the water
        c, s = math.cos(a + math.pi / 6), math.sin(a + math.pi / 6); q = lambda r, z: (r * c, r * s, z); B.prism(ring(6, .42, a, q(1.95, 0)[:2]), .9, 2.05, 'ashlar', STONE); figure(B, 'angel', q(1.98, 2.05), 1.75, a + math.pi / 6)
        if B.fine(.2):
            for e in (-1, 1):      # wings
                w = Frame(q(1.80, 3.1), (-s * e, c * e, 0), (0, 0, 1)); plate(B, w, [(.08, 0), (.42, .25), (.46, .62), (.30, .52), (.10, .30)], .08, STONE, stuff=S)
            B.tube([q(2.2, 1.75), q(2.5, 1.85), q(2.75, 1.7)], [.16, .13, .07], 7, S, OLD); B.tube([q(2.78, 1.7), q(2.95, 1.5), q(3.02, 1.24)], .022, 5, 'glass', srgb('#9fb0b4'))
    # The open storey: three bundles of shafts, the Virgin under a vault.
    B.prism(ring(6, 1.62), 4.5, 4.75, 'ashlar', STONE)
    for a in three:
        x, y = 1.22 * math.cos(a), 1.22 * math.sin(a); B.prism(ring(4, .24, a, (x, y)), 4.7, 9.0, S, STONE)
        if B.fine(.12):
            for k in range(4):
                B.lathe((x + .25 * math.cos(a + math.pi / 4 + k * math.pi / 2), y + .25 * math.sin(a + math.pi / 4 + k * math.pi / 2)), [(.1, 4.75), (.1, 4.9), (.06, 5.0), (.06, 8.0), (.11, 8.25), (.11, 8.35)], 7, S, STONE)
        pinnacle(B, (1.45 * math.cos(a), 1.45 * math.sin(a)), 8.3, .42, 1.5, 1.7, turn=a)
    B.lathe((0, 0), [(.5, 4.75), (.5, 4.95), (.36, 5.05), (.36, 5.35), (.46, 5.45), (.46, 5.55), (0, 5.56)], B.round(16, 8), S, STONE); figure(B, 'virgin', (0, 0, 5.55), 2.15, 0)
    tri = [(1.42 * math.cos(a), 1.42 * math.sin(a)) for a in three]
    for k in range(3):
        f, l = wall(tri[k], tri[(k + 1) % 3]); plate(B, f, [(-l / 2, 8.25), (-l / 2 + .28, 8.25)] + tip(l - .56, 9.25, 8.25, .6, B.round(12, 6))[:1:-1] + [(l / 2 - .28, 8.25), (l / 2, 8.25), (l / 2, 9.6), (-l / 2, 9.6)], .28, STONE, stuff=S); gable(B, f.move(0, 0, .16), l * .86, 2.0, 9.0, .2, eye=.8, top=.45)
    B.face(Frame((0, 0, 9.3), (-1, 0, 0), (0, 1, 0)), [(-x, y) for x, y in tri[::-1]][::-1], (), 0, S, OLD); B.face(Frame((0, 0, 9.6), (1, 0, 0), (0, 1, 0)), tri, (), 0, S, STONE); base = ring(6, .82); e = np.array((0, 0, 14.6)); B.prism(base, 9.6, 10.3, S, STONE)
    if B.fine(.12):
        B.moulding(base, [(0, 10.1), (.1, 10.2), (.1, 10.3), (0, 10.42)], S, STONE)
    for k in range(6):
        a, b = np.array((*base[k], 10.3)), np.array((*base[(k + 1) % 6], 10.3)); n = np.cross(b - a, e - a); l = np.linalg.norm(b - a); B.add([a, b, e], n / np.linalg.norm(n), [(0, 0), (l, 0), (l / 2, 4.3)], [(0, 1, 2)], S, STONE); crockets(B, [a, e], .17, .42)
    if B.fine(.1):
        B.globe((0, 0, 14.62), .13, 8, S, STONE); B.beam((0, 0, 14.6), (0, 0, 15.3), .05, .05, 'iron', IRON); B.beam((0, -.18, 15.05), (0, .18, 15.05), .05, .05, 'iron', IRON)


def bandstand(B, at):
    x, y = at; o = ring(8, 4.3, math.pi / 8, at); B.prism(o, -.4, .75, 'ashlar', GRAY); p = ring(8, 4.0, math.pi / 8, at); e = np.array((x, y, 6.7)); r = ring(8, 4.75, math.pi / 8, at); u = ring(8, 1.5, math.pi / 8, at)
    for k in range(8):
        B.lathe(p[k], [(.13, .75), (.13, .95), (.065, 1.05), (.055, 3.6), (.12, 3.8), (.12, 3.9)], B.round(10, 5), 'iron', IRON)
        a, b = r[k], r[(k + 1) % 8]; c, d = u[(k + 1) % 8], u[k]; q = [np.array((*v, z)) for v, z in ((a, 4.15), (b, 4.15), (c, 5.55), (d, 5.55))]; B.quad(*q, 'seam', ZINC); B.quad(*[v - (0, 0, .06) for v in q[::-1]], 'wood', srgb('#8a8272')); n = np.cross(q[2] - q[3], e - q[3]); l = np.linalg.norm(q[2] - q[3]); B.add([q[3], q[2], e], n / np.linalg.norm(n), [(0, 0), (l, 0), (l / 2, 1.9)], [(0, 1, 2)], 'seam', ZINC)
        f, l = wall(p[k], p[(k + 1) % 8]); B.box(f, -l / 2, l / 2, 3.9, 4.12, -.06, .06, 'iron', IRON)
        if B.fine(.08):
            B.tube([f(a_, b_) for a_, b_ in arch(l - .2, .01, 0, 2.95, 14)[2:]], .035, 6, 'iron', IRON); w, m = wall(a, b); s = .24
            for i in range(int(m / s)):      # the cut edge under the eaves
                v = -m / 2 + (i + .5) * m / int(m / s); plate(B, w, [(v - .115, 3.98), (v, 3.88), (v + .115, 3.98), (v + .115, 4.16), (v - .115, 4.16)], .02, IRON, stuff='paint')
            if k:
                B.box(f, -l / 2, l / 2, 1.62, 1.67, -.025, .025, 'iron', IRON)
                for i in range(int(l / .14)):
                    v = -l / 2 + (i + .5) * .14; B.beam(f(v, .75), f(v, 1.62), .018, .018, 'iron', IRON)
    B.lathe(at, [(.12, 6.6), (.2, 6.9), (.05, 7.1), (.02, 7.7), (0, 7.7)], 8, 'iron', IRON)


def build(B):
    fountain(B); u = (-11.8, -29.3); t = math.radians(-24.57); bandstand(B, (u[0] * math.cos(t) + u[1] * math.sin(t), -u[0] * math.sin(t) + u[1] * math.cos(t)))
