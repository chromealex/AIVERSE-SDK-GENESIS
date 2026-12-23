"""The Eiffel Tower. Plan, turn and the heights of the floors from the map; widths and the order of the lattice from the measures its builder gave: 124.9 m
at the foot, floors at 57.6, 115.7 and 276.1 m, 330 m with the aerials. Metres from the middle of the square; the legs stand on the diagonals."""
import math

import numpy as np

from iron import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall
from places_kit import bar, clear, lantern

FAR = True
BROWN, DARK, STONE, PANE = srgb('#7a6a58'), srgb('#4f453b'), srgb('#c4b496'), srgb('#46525a')
OUT = ([4, 57.6, 115.7, 135, 160, 190, 220, 250, 276], [62.0, 33.0, 18.6, 14.6, 11.2, 8.8, 7.1, 5.8, 5.1])
IN = ([4, 57.6, 115.7, 135, 160, 190], [37.4, 18.4, 8.7, 5.6, 2.6, 0.])
o = lambda z: float(np.interp(z, *OUT)); i = lambda z: float(np.interp(z, *IN))
LOW, UP = (4, 17.6, 30.2, 41.6, 51.6), (61.2, 72., 82.4, 92.2, 101.4, 109.4)
SIGNS = ((1, 1), (-1, 1), (-1, -1), (1, -1))


def leg(B, sx, sy, levels, w, t, chord):
    P = lambda a, b, z: np.array([sx * (o(z) if a else i(z)), sy * (o(z) if b else i(z)), z]); ring_ = [(0, 0), (1, 0), (1, 1), (0, 1)]; ring_ = ring_ if sx * sy > 0 else ring_[::-1]
    for a, b in ring_:
        B.beam(P(a, b, levels[0]), P(a, b, levels[-1]), chord, chord, S, BROWN, up=(sx, 0, 0))
    for z0, z1 in zip(levels, levels[1:]):
        for k in range(4):
            p, q = ring_[k], ring_[(k + 1) % 4]; a, b, c, d = P(*p, z0), P(*q, z0), P(*q, z1), P(*p, z1); cross(B, a, b, c, d, w, t, BROWN); n = np.cross(b - a, d - a); truss(B, d, c, w * 1.1, t, n, BROWN)
            if B.fine(.3) and z0 < 57:      # half way up a second, lighter net
                m = [(a + b) / 2, (b + c) / 2, (c + d) / 2, (d + a) / 2]
                for u, v in zip(m, m[1:] + m[:1]):
                    truss(B, u, v, w * .5, t * .6, n, BROWN)


def belt(B, z0, z1, half, inner, step, w):
    """The girder that ties the legs under a floor, on the four sides."""
    for k in range(4):
        r = [((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))][k]; f, l = wall(np.multiply(r[0], half), np.multiply(r[1], half)); n = max(2, round(l / step)); s = l / n
        for y in (z0, z1):
            B.beam(f(-l / 2, y, 0), f(l / 2, y, 0), .5, .55, S, BROWN)
        for j in range(n):
            x = -l / 2 + j * s; cross(B, f(x, z0), f(x + s, z0), f(x + s, z1), f(x, z1), w, .25, BROWN, False); flat(B, f(x, z0), f(x, z1), .3, .25, f.z, BROWN)


def arches(B):
    n = 36 if B.fine(.3) else 14 if B.fine(1) else 8; R0, R1 = (36.6, 36.2), (40.2, 39.9)
    for k in range(4):
        c, s = ((1, 0), (0, 1), (-1, 0), (0, -1))[k]; at = lambda x, z, d=0.: np.array([-s * x + c * (o(z) + d - .4), c * x + s * (o(z) + d - .4), z]); t = np.linspace(.02, math.pi - .02, n + 1)
        a, b = [(R0[0] * math.cos(q), 3.6 + R0[1] * math.sin(q)) for q in t], [(R1[0] * math.cos(q) , 3.6 + R1[1] * math.sin(q)) for q in t]; b = [(x if abs(x) < i(max(z, 4)) + 4 else math.copysign(i(max(z, 4)) + 4, x), z) for x, z in b]; m = (c, s, .45)
        for j in range(n):
            for p in (a, b):
                flat(B, at(*p[j]), at(*p[j + 1]), .5, .9, m, BROWN)
            if B.fine(.3):      # the plate along the inner edge, a metre and a half deep, with the seams of its angles
                p, q = a[j], a[j + 1]; u, v = at(*p), at(*q); r = np.cross(v - u, m); r /= np.linalg.norm(r); r = r if r[2] < 0 or abs(p[0]) > 20 else -r; back = np.array([-c, -s, 0.]) * 1.5
                for k_ in (.34, -.34):
                    B.quad(u + r * k_, v + r * k_, v + r * k_ + back, u + r * k_ + back, S, BROWN)
                for off in (.62, -.62):
                    w_ = np.cross(np.asarray(m, float), v - u); w_ /= np.linalg.norm(w_); B.beam(u + w_ * off * .62 + np.multiply(m, .24), v + w_ * off * .62 + np.multiply(m, .24), .14, .10, S, BROWN)
            if B.fine(.5):
                truss(B, at(*a[j]), at(*b[j + 1]), .34, .2, m, BROWN); truss(B, at(*b[j]), at(*a[j + 1]), .34, .2, m, BROWN); flat(B, at(*a[j]), at(*b[j]), .28, .3, m, BROWN)
        # Hangers between the arch and the girder.
        for x in np.arange(-33, 33.1, 3.3 if B.fine(.5) else 6.6):
            z = 3.6 + R1[1] * math.sqrt(max(0, 1 - (x / R1[0]) ** 2))
            if z < 50 and abs(x) < i(z) + .5:
                flat(B, at(x, z), at(x, 51.8), .4, .3, m, BROWN)
                if B.fine(.3) and abs(x + 3.3) < i(min(z, 50)) + .5:
                    z2 = 3.6 + R1[1] * math.sqrt(max(0, 1 - ((x + 3.3) / R1[0]) ** 2)); h = np.arange(max(z, z2), 51.8, 3.4)
                    for u, v in zip(h, h[1:]):
                        cross(B, at(x, u), at(x + 3.3, u), at(x + 3.3, v), at(x, v), .3, .14, BROWN, False)


def upper(B):
    z = [118.6]
    while z[-1] < 267:
        z.append(z[-1] + (8.6 - 3.7 * (z[-1] - 118) / 150))
    z[-1] = 268.
    for sx, sy in SIGNS:
        for a, b in ((1, 1), (1, 0), (0, 1)):
            q = [(sx * (o(h) if a else i(h)), sy * (o(h) if b else i(h)), h) for h in z if a and b or h <= 192]
            for u, v in zip(q, q[1:]):
                B.beam(u, v, .75, .75, S, BROWN, up=(sx, 0, 0))
    for z0, z1 in zip(z, z[1:]):
        for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1)):
            at = lambda x, h: np.array([-s * x + c * o(h), c * x + s * o(h), h]); m = (c, s, 0)
            truss(B, at(-o(z1), z1), at(o(z1), z1), .7, .3, m, BROWN)
            for e in (-1, 1):
                p, q, r, t = at(e * i(z0), z0), at(e * o(z0), z0), at(e * o(z1), z1), at(e * i(z1), z1); cross(B, *((p, q, r, t) if e > 0 else (q, p, t, r)), .62, .26, BROWN)
            if z0 > 188:
                flat(B, at(0, z0), at(0, z1), .5, .4, m, BROWN)
            elif B.fine(.3):      # what runs between the legs
                cross(B, at(-i(z0), z0), at(i(z0), z0), at(i(z1), z1), at(-i(z1), z1), .3, .16, BROWN, False)
                for sg in (-1, 1):
                    h = lambda x, y, zz: np.array([-s * x + c * y, c * x + s * y, zz]); cross(B, h(sg * i(z0), i(z0), z0), h(sg * i(z0), o(z0), z0), h(sg * i(z1), o(z1), z1), h(sg * i(z1), i(z1), z1), .45, .2, BROWN, False)
    for x in (-1.6, 1.6):      # the lifts
        for y in (-1.6, 1.6):
            B.beam((x, y, 118), (x, y, 274), .3, .3, S, DARK) if B.fine(.25) else None
    B.box(Frame((0, 0, 0), (1, 0, 0), (0, 0, 1)), -1.5, 1.5, 176, 180, -1.5, 1.5, S, srgb('#a4352b'), True)


def gallery(B, half, z, h, step, color=BROWN):
    """The covered way on the edge of the first floor as it is now: paired posts, a beam over them, the shade of the glass behind."""
    if not B.fine(.4):
        return
    for k in range(4):
        r = [((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))][k]; f, l = wall(np.multiply(r[0], half), np.multiply(r[1], half)); n = round(l / step); s = l / n
        B.box(f, -l / 2, l / 2, z + h - .1, z + h + .62, -.2, .1, S, color, True)
        for j in range(n + 1):
            for e in (-.24, .24):
                B.beam(f(-l / 2 + j * s + e, z), f(-l / 2 + j * s + e, z + h), .13, .16, S, color)


LETTERS = {'P': ['0,0 0,7', '0,7 3,7 4,6 4,4.5 3,3.5 0,3.5'], 'I': ['0,0 0,7'], 'L': ['0,7 0,0 4,0'], 'E': ['4,0 0,0 0,7 4,7', '0,3.6 3.2,3.6'], 'R': ['0,0 0,7', '0,7 3,7 4,6 4,4.5 3,3.5 0,3.5', '2,3.5 4,0'], 'S': ['4,6 3,7 1,7 0,6 0,4.6 1,3.7 3,3.3 4,2.4 4,1 3,0 1,0 0,1'], 'T': ['-.4,7 4.4,7', '2,7 2,0'], 'U': ['0,7 0,1 1,0 3,0 4,1 4,7'], 'D': ['0,0 0,7', '0,7 2.6,7 4,5.6 4,1.4 2.6,0 0,0'], 'N': ['0,0 0,7 4,0 4,7'], 'O': ['1,0 3,0 4,1 4,6 3,7 1,7 0,6 0,1 1,0']}


def sign(B, f, text, x, y, high, z, color):
    """Letters of bars on a wall, x the middle."""
    k = high / 7; wide = [2.2 if c in 'I ' else 6. for c in text]; at = x - (sum(wide) - 2) * k / 2
    for c, w in zip(text, wide):
        for path in LETTERS.get(c, ()):
            p = [f(at + float(u.split(',')[0]) * k, y + float(u.split(',')[1]) * k, z) for u in path.split()]
            for a, b in zip(p, p[1:]):
                B.beam(a, b, k * .95, .05, 'gold', color, up=f.z)
        at += w * k


def feet(B):
    """What stands round the legs: the halls of the lifts under awnings with the name of the pillar, stairs, the wall of glass and the fence that close the court since 2018."""
    names = {(1, 1): 'PILIER NORD', (1, -1): 'PILIER EST', (-1, -1): 'PILIER SUD', (-1, 1): 'PILIER OUEST'}; amber, awn, frame, dark = srgb('#c9a45a'), srgb('#b99a55'), srgb('#4a4038'), srgb('#2f3438')
    for sx, sy in SIGNS:
        m = 49.7; q = [(sx * m + u * 9., sy * m + v * 9.) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for k in range(4):
            f, l = wall(q[k], q[(k + 1) % 4]); n = 9
            B.face(f, rect(l, 3.5), (), 0, 'glass', PANE); B.box(f, -l / 2 - .2, l / 2 + .2, 3.5, 4.45, -.3, .35, S, frame) if B.fine(3.) else None; B.box(f, -l / 2, l / 2, 0, .35, 0, .12, 'ashlar', STONE) if B.fine(.3) else None
            if B.fine(.12):
                for j in range(n + 1):
                    B.box(f, -l / 2 + j * l / n - .06, -l / 2 + j * l / n + .06, .35, 3.5, 0, .1, S, frame)
                B.box(f, -l / 2, l / 2, 2.55, 2.65, 0, .09, S, frame)
            out = f(0, 0, 1)[:2] - f(0, 0, 0)[:2]; inward = np.dot(out, (-sx, -sy)) > 0
            if B.fine(.3) and inward:      # the awning over the ticket windows, the name above it
                a, b, c, d = f(-l / 2, 3.45, .36), f(l / 2, 3.45, .36), f(l / 2, 2.75, 2.5), f(-l / 2, 2.75, 2.5); B.quad(d, c, b, a, 'paint', awn); B.box(f, -l / 2, l / 2, 2.5, 2.75, 2.49, 2.52, 'paint', awn, True)
                sign(B, f, names[(sx, sy)], 0, 3.68, .56, .38, amber)
                for x in (-l / 2 + .1, 0, l / 2 - .1):
                    B.beam(f(x, 2.75, 2.45), f(x, 0, 2.45), .07, .07, S, frame)
        B.prism([(sx * m + u * 9., sy * m + v * 9.) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))], 4.0, 4.4, S, dark)
        if B.fine(.12):      # rivets: on the corner posts and plates that stand within reach of the eye
            for a in (0, 1):
                for b in (0, 1):
                    P = lambda z: np.array([sx * (o(z) if a else i(z)), sy * (o(z) if b else i(z)), z]); u = P(20.) - P(4.); L = np.linalg.norm(u); u /= L
                    for n_ in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0)):
                        n_ = np.array(n_, float); n_ -= u * np.dot(n_, u); n_ /= np.linalg.norm(n_); t = np.cross(n_, u)
                        for e in (-.42, -.29, .29, .42):
                            c = P(4.) + n_ * .50 + t * e + u * np.arange(.3, 9., .17)[:, None]; studs(B, c, n_, u, t, .036)
    # The wall lets the eye through, so only the green edges of its panes are there.
    glass, post = srgb('#7fa59a'), srgb('#6d6f70')
    # The model's axes: x to the north-east, y to the river.
    for y, s in ((97., 1), (-65., -1)):
        f, l = wall((114., y), (-114., y)) if s > 0 else wall((-114., y), (114., y))
        for j in range(76):
            x = -114 + j * 3.; [B.box(f, u, u + .015, .35, 3.2, -.03, .03, 'glass', glass, True) for u in (x + .08, x + 1.49, x + 2.905)] if B.fine(.03) else None; B.box(f, x - .06, x + .06, 0, 3.3, -.1, .1, S, post, True) if B.fine(.12) else None
        if B.fine(.3):
            B.box(f, -l / 2, l / 2, 0, .35, -.22, .22, 'ashlar', STONE, True); B.box(f, -l / 2, l / 2, 3.2, 3.3, -.06, .06, S, post, True)
    for x, s in ((114., 1), (-114., -1)):
        f, l = wall((x, -65.), (x, 97.)) if s > 0 else wall((x, 97.), (x, -65.))
        if B.fine(.3):
            B.box(f, -l / 2, l / 2, 3.0, 3.08, -.04, .04, S, DARK, True); B.box(f, -l / 2, l / 2, .15, .23, -.04, .04, S, DARK, True)
        if B.fine(.12):
            for v in np.arange(-l / 2, l / 2, .16 if B.detail == 0 else .64):
                B.beam(f(v, 0), f(v, 3.25), .032, .032, S, DARK)


def studs(B, c, n, u, t, r):
    """Heads of rivets at the points c: low pyramids of four sides."""
    c = np.asarray(c, float); k = len(c); top = c + n * r * .75; ring_ = [c + (u * math.cos(a) + t * math.sin(a)) * r for a in (0, math.pi / 2, math.pi, 3 * math.pi / 2)]; P = np.stack([top, *ring_], 1).reshape(-1, 3); N = np.stack([np.broadcast_to(n, (k, 3))] + [(q - c) / r * .75 + n * .65 for q in ring_], 1).reshape(-1, 3); N /= np.linalg.norm(N, axis=1)[:, None]; e = np.arange(k)[:, None] * 5; F = np.concatenate([e + (0, 1 + j, 1 + (j + 1) % 4) for j in range(4)]); w = np.cross(P[F[0, 1]] - P[F[0, 0]], P[F[0, 2]] - P[F[0, 0]]); F = F if np.dot(w, n) > 0 else F[:, ::-1]; B.add(P, N, np.zeros((len(P), 2)), F, S, BROWN)


def under(B):
    """The girders under the first floor, one way and the other, round its opening."""
    for v in np.arange(-31., 31.1, 6.2 if B.fine(.3) else 12.4):
        for a, b in (((-34., -14.), (14., 34.)) if abs(v) < 13.6 else ((-34., 34.),)):
            for k in (0, 1):
                p, q = ((a, v), (b, v)) if k else ((v, a), (v, b)); n = (0, 1, 0) if k else (1, 0, 0)
                if B.fine(.3):
                    truss(B, (*p, 55.6), (*q, 55.6), 3.2, .3, n, DARK)
                else:
                    B.beam((*p, 56.6), (*q, 56.6), .4, 1.2, S, DARK)


def build(B):
    f0 = Frame((0, 0, 0), (1, 0, 0), (0, 0, 1))
    for sx, sy in SIGNS:
        for a in (0, 1):      # four blocks of stone under each leg, walls between them
            for b in (0, 1):
                x, y = sx * (62.0 if a else 37.4), sy * (62. if b else 37.4); q = lambda h, lean: [(x + u * h + lean * sx * .5, y + v * h + lean * sy * .5) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; B.prism(q(3.3, 1), 0, 2.2, 'ashlar', STONE); B.prism(q(2.4, .5), 2.2, 3.7, 'ashlar', STONE); B.prism(q(1.2, 0), 3.7, 4.5, S, DARK)
                if B.fine(.3):
                    B.moulding(q(3.3, 1), [(0, 1.8), (.15, 1.95), (.15, 2.2), (0, 2.25)], 'ashlar', STONE)
        
        leg(B, sx, sy, LOW, .95, .5, 1.0); leg(B, sx, sy, (51.6, 57.8), .8, .4, 1.0); leg(B, sx, sy, (57.8, *UP), .8, .4, .9); leg(B, sx, sy, (109.4, 115.9), .7, .4, .9)
        for e in (-1.3, 1.3):      # the track of the lifts and the stairs
            if B.fine(.3):
                a = lambda z, k=e: np.array([sx * ((o(z) + i(z)) / 2) + k, sy * ((o(z) + i(z)) / 2) - k * sx * sy, z]); B.beam(a(3), a(57), .4, .5, S, DARK); B.beam(a(58), a(115), .35, .45, S, DARK)
        if B.fine(.15) and (sx, sy) in ((-1, -1), (-1, 1)):
            z = np.arange(4, 57, 2.8); p = [np.array([sx * ((o(h) + i(h)) / 2 + (3 if j % 2 else -3)), sy * ((o(h) + i(h)) / 2 + 4.2), h]) for j, h in enumerate(z)]
            for u, v in zip(p, p[1:]):
                B.beam(u, v, 1.0, .12, S, BROWN); B.beam(u + (0, .5, 1), v + (0, .5, 1), .05, .05, S, BROWN); B.beam(u + (0, -.5, 1), v + (0, -.5, 1), .05, .05, S, BROWN)
    feet(B); under(B) if B.fine(3.) else None; arches(B); belt(B, 51.6, 57.2, 34.2, 0, 5.6, .5); belt(B, 109.6, 115.2, 19.4, 0, 4.3, .4); belt(B, 52.4, 57.2, 15.5, 0, 6, .4)
    # First floor: a band with the names of seventy-two scholars, consoles, an arcade.
    deck(B, 35.35, 57.6, .45, BROWN, 13.5)
    for k in range(4):
        r = [((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))][k]
        for half, z, h, step, names in ((35.35, 57.0, 2.3, 3.92, 1), (20.5, 115.4, 1.7, 2.9, 0)):
            f, l = wall(np.multiply(r[0], half), np.multiply(r[1], half)); n = round(l / step); s = l / n; B.box(f, -l / 2, l / 2, z, z + h, -.35, .05, S, BROWN, True)
            for y in (z, z + h - .2):
                B.box(f, -l / 2 - .15, l / 2 + .15, y, y + .22, 0, .3, S, BROWN)
            for j in range(n + 1):
                x = -l / 2 + j * s
                if B.fine(.4):
                    B.box(f, x - .16, x + .16, z, z + h, 0, .22, S, BROWN); q = [(0, z), (-2.4 if names else -1.5, z), (0, z - (3.4 if names else 2.3))]; g = Frame(f(x, 0, 0), -f.z, f.y) if False else Frame(f(x, 0, 0), f.z, f.y); B.slab(g, q[::-1], -.1, .1, S, BROWN); B.face(Frame(g.at, -g.x, g.y), [(-u, v) for u, v in q], (), .1, S, BROWN)
                if names and j < n and B.fine(.1):      # raised letters, too small to be read from the ground
                    c = 7 + (j * 5 + k * 3) % 5; w = .3
                    for m in range(c):
                        u = x + s / 2 + (m - (c - 1) / 2) * w; B.box(f, u - .1, u - .04, z + .85, z + 1.45, .05, .09, 'gold', srgb('#c79a4b')); B.box(f, u - .04, u + .08, z + (.85 if (m + j) % 2 else 1.38), z + (.92 if (m + j) % 2 else 1.45), .05, .09, 'gold', srgb('#c79a4b')); B.box(f, u + .04, u + .1, z + (.85 if (m * 3 + j) % 4 else 1.1), z + 1.45, .05, .09, 'gold', srgb('#c79a4b')) if (m + k) % 3 else None
    gallery(B, 34.9, 59.4, 4.0, 3.92); B.prism([(-35.3, -35.3), (35.3, -35.3), (35.3, 35.3), (-35.3, 35.3)], 64.05, 64.3, S, BROWN, False)
    for s in (-1, 1):
        for a, b in (((-35.3, s * 35.3), (35.3, s * 30.4)), ((s * 35.3, -35.3), (s * 30.4, 35.3))):
            x0, x1, y0, y1 = min(a[0], b[0]), max(a[0], b[0]), min(a[1], b[1]), max(a[1], b[1]); B.prism([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], 64.1, 64.3, S, DARK); B.face(Frame((0, 0, 64.08), (1, 0, 0), (0, -1, 0)), [(x0, -y1), (x1, -y1), (x1, -y0), (x0, -y0)], (), 0, S, BROWN)
    rail(B, 35.0, 59.3, 1.2, BROWN, .5 if B.fine(.1) else 2)
    red = srgb('#7a3a2c')
    for c, s in ((1, 0), (0, 1), (-1, 0)):      # the three houses between the legs, glass walls that lean out
        q = lambda x, y: (-s * x + c * y, c * x + s * y); a = [q(-13, 17.5), q(-13, 30), q(13, 30), q(13, 17.5)]; a = a if np.sum([a[j][0] * a[(j + 1) % 4][1] - a[(j + 1) % 4][0] * a[j][1] for j in range(4)]) > 0 else a[::-1]; B.moulding(a, [(0, 58.05), (.9, 63.4)], 'glass', srgb('#5a4038')); B.prism(grow(a, 1.1), 63.4, 63.9, S, red)
        if B.fine(.2):
            for u, v in zip(a, a[1:] + a[:1]):
                l = np.hypot(*np.subtract(v, u))
                for t in np.arange(0, 1.001, 1.6 / l):
                    p = np.array(u) + np.subtract(v, u) * min(t, 1); n = np.array([v[1] - u[1], u[0] - v[0]]) / l; B.beam((*p, 58.05), (*(p + n * .9), 63.4), .12, .2, S, red)
    # Second floor, two storeys.
    deck(B, 20.5, 115.7, .4, BROWN, 5); rail(B, 20.4, 117.1, 1.2, BROWN, .5 if B.fine(.1) else 2); deck(B, 16.4, 119.8, .5, BROWN, 4); rail(B, 16.3, 120.3, 1.3, BROWN, .5 if B.fine(.1) else 2); B.prism(grow([(-11, -11), (11, -11), (11, 11), (-11, 11)], 0), 116.1, 119.8, 'glass', PANE); B.prism(grow([(-8, -8), (8, -8), (8, 8), (-8, 8)], 0), 120.3, 123.3, S, DARK)
    if B.fine(.3):
        for x in np.arange(-15, 15.1, 5):
            for y in (-16, 16):
                B.beam((x, y, 116), (x, y, 119.9), .25, .25, S, BROWN); B.beam((y, x, 116), (y, x, 119.9), .25, .25, S, BROWN)
    upper(B)
    # The top: consoles, a closed room, an open one behind wire, the lantern, aerials.
    oct_ = lambda r, c=.32: [(r, -r + r * c), (r, r - r * c), (r - r * c, r), (-r + r * c, r), (-r, r - r * c), (-r, -r + r * c), (-r + r * c, -r), (r - r * c, -r)]
    B.moulding(oct_(5.1), [(0, 268), (.5, 270.6), (3.1, 275.3), (3.1, 276.1), (2.9, 276.1)], S, BROWN); B.prism(oct_(8.0), 276.1, 277.2, S, BROWN, False); B.prism(oct_(7.8), 277.2, 279.0, 'glass', PANE, False); B.moulding(oct_(8.0), [(0, 279.0), (.3, 279.1), (.3, 279.6), (0, 279.7)], S, BROWN); B.prism(oct_(8.0), 279.0, 279.7, S, BROWN)
    if B.fine(.12):
        q = oct_(7.7); m = grow(q, -.9)
        for u, v, p, r in zip(q, q[1:] + q[:1], m, np.roll(m, -1, 0)):
            l = np.hypot(*np.subtract(v, u)); n = max(2, round(l / .5))
            for j in range(n):
                t = j / n; a, b = np.array(u) + np.subtract(v, u) * t, p + (r - p) * t; B.beam((*a, 279.7), (*a, 281.7), .04, .04, S, BROWN); B.beam((*a, 281.7), (*b, 282.9), .04, .04, S, BROWN)
            for h in np.arange(280.1, 281.8, .4):
                B.beam((*u, h), (*v, h), .03, .03, S, BROWN)
    B.prism(oct_(4.4), 279.7, 283.6, S, BROWN); B.moulding(oct_(4.4), [(0, 283.4), (1.4, 283.6), (1.4, 284.), (0, 284.1)], S, BROWN); B.prism(oct_(5.7), 283.6, 284, S, BROWN); B.prism(oct_(2.6), 284, 288.6, S, BROWN)
    for sx, sy in SIGNS:      # four bows that carry the lantern
        B.tube([(sx * (3.6 * math.cos(t) + .5), sy * (3.6 * math.cos(t) + .5), 284.2 + 10.4 * math.sin(t)) for t in np.linspace(0, math.pi / 2, 8)], .28, B.round(8, 4), S, BROWN)
    B.lathe((0, 0), [(1.6, 294), (1.6, 294.5), (1.35, 294.6), (1.35, 298), (1.7, 298.1), (1.2, 299.4), (.7, 300.2)], B.round(16, 6), S, BROWN); B.lathe((0, 0), [(1.1, 288.6), (1.1, 294)], B.round(12, 5), S, BROWN)
    for z0, z1, h in ((300, 308, .62), (308, 316, .5)):
        for x, y in SIGNS:
            B.beam((x * h, y * h, z0), (x * h, y * h, z1), .14, .14, S, BROWN)
        for z in np.arange(z0, z1, 1.3 if B.fine(.3) else 4):
            for k in range(4):
                (a, b), (c, d) = SIGNS[k], SIGNS[(k + 1) % 4]; flat(B, (a * h, b * h, z), (c * h, d * h, z + 1.3), .09, .06, (a + c, b + d, 0), BROWN)
        if B.fine(.4):
            for z in np.arange(z0 + 1, z1 - 1, 2.6):
                for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1)):
                    p = np.array([c * (h + .45), s * (h + .45)]); u = np.array([-s, c]) * .5; B.box(Frame((*p, z), (-s, c, 0), (0, 0, 1)), -.5, .5, 0, 1.7, -.12, .12, 'paint', srgb('#c9c6bd'), True)
    B.lathe((0, 0), [(.42, 316), (.42, 324), (.3, 324.2), (.2, 327), (.05, 330)], B.round(12, 5), 'paint', srgb('#d6d3cb'))
    clear(B)
