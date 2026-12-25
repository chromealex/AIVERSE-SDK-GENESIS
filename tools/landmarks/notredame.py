"""Notre-Dame de Paris as it stands since 2024. Metres: x from the west front (zero) to the east, y to the north; the map (OpenStreetMap through Overture) gives the plan,
the lines of the buttresses and the heights of the parts, what lies between them is drawn after the known order of the front and of the flanks."""
import math

import numpy as np

from gothic import *
from kit import Frame, arc, arch, grow, rect, ring, srgb, wall

DOOR = srgb('#33241b')
PLACE = dict(name='notredame', lat=48.8530165, lon=2.3499099, turn=24.57)
C = -1.2                                                    # the middle of the nave lies a little south of the middle of the front
NAVE, CHOIR = (21.3, 27.4, 33.4, 39.2, 44.9, 50.4, 56.0), (85.3, 90.7, 96.1, 101.3, 106.3)
W0, W1 = 61.3, 79.6                                          # transept
APSE = 110.3; HIGH, MID, LOW = 8.1, 14.1, 23.2
LINES = (-90, -77, -64, -50, -36, -22, -7.3, 7.3, 22, 36, 50, 64, 77, 90); MAIN = (-64, -22, 22, 64)


def flank(s, half, xa, xb, z=0.):
    a, b = (xa, C + s * half), (xb, C + s * half); return wall(a, b, z) if s < 0 else wall(b, a, z)


def bay(B, f, l, z0, z1, w, y, top, lights, steps=1, hood=True, deep=.7):
    """One field of a wall with its window."""
    w = min(w, l - .5); o = tip(w, top, y, .6, B.round(16, 6)); B.face(f, rect(l, z1 - z0, 0, z0), [o], 0, S, STONE); window(B, f, w, y, top, lights, deep, steps=steps)
    if hood and B.fine(.2):
        B.hood(f, tip(w + .56, top + .4, y, .6, B.round(16, 6))[2:], tip(w + .02, top + .01, y, .6, B.round(16, 6))[2:], 0, .16, S, STONE)


def pier(B, at, way, l, t, z, spire=5.5):
    """An outer pier of the flying buttresses with its little tower; way: outwards."""
    c, s = math.cos(way), math.sin(way); r = lambda a, b, h: [(at[0] + u * c - v * s, at[1] + u * s + v * c) for u, v in ((a, -h), (b, -h), (b, h), (a, h))]
    B.prism(r(0, l + .5, t / 2 + .1), 0, 9.6, S, STONE, True); B.prism(r(0, l, t / 2), 9.6, z - 3, S, STONE, True); B.prism(r(0, l - .5, t / 2 - .08), z - 3, z, S, STONE, True)
    if B.fine(.3):
        for h, e, q in ((1.6, l + .5, .1), (9.6, l + .2, .02), (z - 3, l, 0)):
            B.moulding(r(0, e, t / 2 + q), [(0, h - .3), (.16, h - .15), (.16, h), (0, h + .12)], S, STONE)
    e = l - 1.0; q = (at[0] + e * c, at[1] + e * s); pinnacle(B, q, z, t * .95, 2.6, spire, turn=way); gargoyle(B, (at[0] + l * c, at[1] + l * s, z - 3.4), way, 1.5)


def flanks(B):
    for s in (-1, 1):
        for lines, x0, x1, choir in ((NAVE, 18.3, W0, 0), (CHOIR, W1, APSE, 1)):
            xs = [x0, *lines, x1]; way = s * math.pi / 2
            for a, b in zip(xs, xs[1:]):
                if b - a < 1.5:
                    continue
                f, l = flank(s, LOW, a, b); bay(B, f, l, 0, 11, 3.7, 3.4, 9.7, 4, 2)
                if B.fine(.3):
                    course(B, f, -l / 2, l / 2, [(0, 0), (.35, 0), (.35, 1.3), (.0, 1.7)]); course(B, f, -l / 2, l / 2, drip(.3, 2.7)); course(B, f, -l / 2, l / 2, drip(.45, 10.6, .5))
                if choir and B.fine(.4):
                    gable(B, f.move(0, 0, .15), 4.6, 5.0, 9.0, .35, eye=.55)
                else:
                    balustrade(B, f, -l / 2 + .7, l / 2 - .7, 11.05, 1.1, -.1)
                g, l = flank(s, MID, a, b); bay(B, g, l, 11, 20.6, 3.0, 13.2, 19.5, 2, 2); course(B, g, -l / 2, l / 2, drip(.4, 20.2, .6)); balustrade(B, g, -l / 2, l / 2, 20.8, .95, -.15)
                g, l = flank(s, HIGH, a, b); bay(B, g, l, 22, 33, 4.1, 23.8, 32.2, 2, 2); course(B, g, -l / 2, l / 2, [(0, 32.6), (.25, 32.8), (.35, 33.1), (.7, 33.3), (.7, 33.6), (0, 33.6)]); balustrade(B, g, -l / 2, l / 2, 33.6, 1.05, .45)
            f, l = flank(s, LOW, x0, x1); y = lambda h, z: f(0, z, h - LOW)
            for (ha, za), (hb, zb) in (((LOW, 11.05), (MID, 11.6)), ((MID, 20.7), (HIGH, 23.6))):      # lower roofs
                p = [(x0, C + s * ha, za), (x1, C + s * ha, za), (x1, C + s * hb, zb), (x0, C + s * hb, zb)]; p = p if s < 0 else [p[1], p[0], p[3], p[2]]; B.quad(*p, 'lead', LEAD)
            for x in lines:
                out, h = (3.0, 25.6) if not choir else (1.9, 21.6); pier(B, (x, C + s * (LOW - out)), way, 3.6 if not choir else 3.4, 1.35 if not choir else 1.2, h, 5.2 if not choir else 6.2)
                flyer(B, (x, C + s * HIGH), (x, C + s * (LOW - out + .2)), 31.6, h - 1.1, .72 if not choir else .62, rise=.45 if not choir else .62)
                if B.fine(.5):
                    e = C + s * HIGH; B.prism([(x - .45, min(e, e + s * .8)), (x + .45, min(e, e + s * .8)), (x + .45, max(e, e + s * .8)), (x - .45, max(e, e + s * .8))], 21, 33, S, STONE); shaft(B, Frame((x, e + s * 1.05, 0), (1, 0, 0), (0, 0, 1)), 0, 23.5, 30.3, .16)
    B.quad((18.3, C - HIGH - .6, 33.6), (W1 + 31, C - HIGH - .6, 33.6), (W1 + 31, C + HIGH + .6, 33.6), (18.3, C + HIGH + .6, 33.6), 'lead', LEAD)
    pitched(B, (18.0, C), (APSE, C), HIGH - .3, 33.7, 44)


def apse(B):
    at = lambda r, a: (APSE + r * math.cos(math.radians(a)), C + r * math.sin(math.radians(a)))
    for a, b in zip(LINES, LINES[1:]):
        f, l = wall(at(LOW, a), at(LOW, b)); bay(B, f, l, 0, 11, 3.0, 3.4, 9.6, 3, 2)
        if B.fine(.3):
            course(B, f, -l / 2, l / 2, [(0, 0), (.35, 0), (.35, 1.3), (.0, 1.7)]); course(B, f, -l / 2, l / 2, drip(.3, 2.7)); course(B, f, -l / 2, l / 2, drip(.45, 10.6, .5)); gable(B, f.move(0, 0, .15), 3.9, 5.0, 9.0, .35, eye=.5)
        p = [(*at(LOW, a), 11.05), (*at(LOW, b), 11.05), (*at(MID, b), 11.6), (*at(MID, a), 11.6)]; B.quad(*p, 'lead', LEAD)
        if a not in MAIN and a > -90 and B.fine(.6):
            t = math.radians(a); pier(B, at(LOW - .6, a), t, 1.6, .9, 12.6, 3.6)
    five = (-90, *MAIN, 90)
    for a, b in zip(five, five[1:]):
        m = (a + b) / 2; f, l = wall(at(MID, a), at(MID, m)); g, l2 = wall(at(MID, m), at(MID, b))
        for h, k in ((f, l), (g, l2)):
            bay(B, h, k, 11, 20.6, 2.6, 13.2, 19.4, 2, 2); course(B, h, -k / 2, k / 2, drip(.4, 20.2, .6)); balustrade(B, h, -k / 2, k / 2, 20.8, .95, -.15)
        for p, q in ((a, m), (m, b)):
            B.quad((*at(MID, p), 20.7), (*at(MID, q), 20.7), (*at(HIGH, q), 23.6), (*at(HIGH, p), 23.6), 'lead', LEAD)
        f, l = wall(at(HIGH, a), at(HIGH, b)); bay(B, f, l, 22, 33, 3.4, 23.8, 32.2, 2, 2); course(B, f, -l / 2, l / 2, [(0, 32.6), (.25, 32.8), (.35, 33.1), (.7, 33.3), (.7, 33.6), (0, 33.6)]); balustrade(B, f, -l / 2, l / 2, 33.6, 1.05, .45)
        p, q, e = np.array((*at(HIGH - .3, a), 33.7)), np.array((*at(HIGH - .3, b), 33.7)), np.array((APSE, C, 44.)); n = np.cross(q - p, e - p); k = np.linalg.norm(q - p); B.add([p, q, e], n / np.linalg.norm(n), [(0, 0), (k, 0), (k / 2, 13)], [(0, 1, 2)], 'lead', LEAD)
        B.face(Frame((0, 0, 33.6), (1, 0, 0), (0, 1, 0)), [at(HIGH + .7, a), at(HIGH + .7, b), (APSE, C)], (), 0, 'lead', LEAD)
    B.beam((APSE, C, 43.5), (APSE, C, 50.5), .16, .16, 'lead', LEAD); B.beam((APSE, C - 1.3, 48.9), (APSE, C + 1.3, 48.9), .14, .14, 'lead', LEAD)
    if B.fine(.2):
        for k in range(8):
            q = k * math.pi / 4; B.beam((APSE, C + .3 * math.cos(q), 48.9 + .3 * math.sin(q)), (APSE, C + 1.0 * math.cos(q), 48.9 + 1.0 * math.sin(q)), .07, .07, 'lead', LEAD)
    for a in MAIN:
        t = math.radians(a); pier(B, at(LOW - 1.9, a), t, 3.4, 1.2, 21.6, 6.2); flyer(B, at(HIGH, a), at(LOW - 1.7, a), 31.6, 20.6, .62, rise=.62)


def transept(B):
    M = (W0 + W1) / 2; H = 25.6
    for s in (-1, 1):
        for x, k in ((W0, -1), (W1, 1)):      # its flanks
            a, b = (x, C + s * MID), (x, C + s * H); f, l = wall(a, b) if s * k > 0 else wall(b, a); bay(B, f, l, 0, 33, 3.6, 13.5, 31, 2, 3); course(B, f, -l / 2, l / 2, [(0, 32.6), (.7, 33.3), (.7, 33.6), (0, 33.6)]); balustrade(B, f, -l / 2, l / 2, 33.6, 1.05, .45)
            a, b = (x, C + s * HIGH), (x, C + s * MID); f, l = wall(a, b) if s * k > 0 else wall(b, a); bay(B, f, l, 20, 33, 2.4, 24, 31.5, 2, 2); course(B, f, -l / 2, l / 2, [(0, 32.6), (.7, 33.3), (.7, 33.6), (0, 33.6)]); balustrade(B, f, -l / 2, l / 2, 33.6, 1.05, .45)
        f, l = flank(s, H, W0, W1); half = l / 2; R = 6.45; Y = 25.2
        # The wall under the rose, the rose in its square, the gallery of lights beneath it.
        door = tip(5.2, 9.6, 0, .6, B.round(16, 6)); lights = [tip(.66, 18.0, 14.0, .6, 6, (k - 7.5) * .86) for k in range(16)] if B.fine(.3) else [rect(13.4, 3.8, 0, 14)]
        B.face(f, rect(l, 13.4), [door], 0, S, STONE); B.face(f, rect(l, 5.2, 0, 13.4), lights, -.4, S, STONE); B.face(f, rect(l, 14.4, 0, 18.6), [arc(R, 0, 2 * math.pi, B.round(48, 12), 0, Y)[:-1]], 0, S, STONE)
        for o in lights:
            B.sides(f, o, -.9, -.4, S, STONE, True)
        B.face(f, rect(l, 4.4, 0, 13.8), (), -.9, 'glass', PANE); course(B, f, -half, half, [(-.4, 13.4), (0, 13.4)]); course(B, f, -half, half, drip(.4, 18.4, .5)); course(B, f, -half, half, drip(.5, 13.0, .5)); balustrade(B, f, -half + 1, half - 1, 18.9, .8, .2) if B.fine(.3) else None
        [rose(B, f.move(0, 0, -.7), 2.0, 37.6, ((6, .2, .92),), .3)] ; rose(B, f, R, Y, ((12, .13, .42), (24, .42, .74), (24, .75, .97)), .6); B.hood(f, arc(R + .5, 0, 2 * math.pi, B.round(48, 12), 0, Y), arc(R, 0, 2 * math.pi, B.round(48, 12), 0, Y), 0, .22, S, STONE)
        w = 5.2
        for k in range(4):      # the doorway goes in by steps
            o, i = tip(w, 9.6 - .32 * k, 0, .6, B.round(16, 6)), tip(w - .7, 9.6 - .32 * (k + 1), 0, .6, B.round(16, 6)); B.sides(f, o, -.45 * (k + 1), -.45 * k, S, STONE, True); B.face(f, o, [i], -.45 * (k + 1), S, STONE); w -= .7
            for e in (-1, 1):
                shaft(B, f, e * (w / 2 + .2), 1, 5.2, .11, -.45 * (k + 1) + .16)
        B.sides(f, i, -2.2, -1.8, S, STONE, True); B.face(f, i, (), -2.2, S, OLD); B.face(f, rect(w, 4.6), (), -2.15, 'wood', DOOR); gable(B, f.move(0, 0, .5), 7.4, 7.2, 8.6, .5, eye=1.)
        for e in (-1, 1):
            g = f.move(e * 6.2, 0, .45); gable(B, g, 3.6, 4.6, 8.9, .45, eye=.6); window(B, f.move(e * 6.2, 0, .02), 2.6, 1.6, 8.6, 2, -.01, glass=OLD) if False else None
            if B.fine(.2):
                for q in (-1.7, 1.7):
                    shaft(B, g, q, 1, 9, .14)
                statue(B, g(-.7, 2.6, -.1), 2.2, math.atan2(f.z[1], f.z[0])); statue(B, g(.7, 2.6, -.1), 2.2, math.atan2(f.z[1], f.z[0]), seed=2); B.box(g, -1.6, 1.6, 2.2, 2.6, -.5, .2, S, STONE)
        course(B, f, -half, half, [(0, 32.6), (.25, 32.8), (.35, 33.1), (.7, 33.3), (.7, 33.6), (0, 33.6)]); balustrade(B, f, -half + 1.4, half - 1.4, 33.6, 1.05, .45)
        gable(B, f.move(0, 0, -1.2), 14.6, 10.8, 33.6, .8, eye=0); B.hood(f.move(0, 0, -.9), arc(2.35, 0, 2 * math.pi, B.round(32, 10), 0, 37.6), arc(2., 0, 2 * math.pi, B.round(32, 10), 0, 37.6), 0, .35, S, STONE)
        if B.fine(.3):
            for x in (-3.6, 3.6):
                pass
            statue(B, f(0, 41.0, -.6), 1.9, math.atan2(f.z[1], f.z[0]))
        for e in (-1, 1):      # stair towers at the corners
            q = f(e * (half - .1), 0, .2); B.prism(ring(8, 1.45, math.pi / 8, q[:2]), 0, 34, S, STONE); pinnacle(B, q[:2], 34, 2.5, 4.8, 7.4)
            if B.fine(.3):
                for h in (2.4, 13.4, 18.8, 27, 33.6):
                    B.moulding(ring(8, 1.45, math.pi / 8, q[:2]), [(0, h - .3), (.18, h - .12), (.18, h), (0, h + .12)], S, STONE)
    B.quad((W0, C - H, 33.6), (W1, C - H, 33.6), (W1, C + H, 33.6), (W0, C + H, 33.6), 'lead', LEAD); pitched(B, (M, C - H + 1), (M, C + H - 1), 7.4, 33.7, 44)


def spire(B):
    """Oak and lead after Viollet-le-Duc, set up again in 2024."""
    x, y = 70.1, C; dark = srgb('#545c63'); o = lambda r, t=math.pi / 8: ring(8, r, t, (x, y))
    B.prism(o(3.7), 36, 45.2, 'lead', dark)
    for z, r, h in ((45.2, 3.25, 6.6), (52.6, 2.75, 7.4)):
        B.moulding(o(r + .15), [(0, z - .5), (.45, z - .15), (.45, z + .1), (-.2, z + .35)], 'lead', dark); n = o(r); B.prism(o(r * .45), z, z + h, 'lead', dark)
        for k in range(8):
            a, b = n[k], n[(k + 1) % 8]; f, l = wall(a, b, z); w = l - .5; t = tip(w, h - .7, .7, .7, B.round(10, 6)); plate(B, f, rect(l, h), .3, dark, [t] if B.fine(.3) else (), 'lead')
            if B.fine(.3):
                window_bar(B, f, w, h - .7, dark); q = [(-w / 2 - .1, h - 1.4), (w / 2 + .1, h - 1.4), (0, h + 1.5)]; B.slab(f.move(0, 0, .2), q, 0, .14, 'lead', dark); crockets(B, [f(-w / 2, h - 1.3, .3), f(0, h + 1.5, .3)], .22, .5, dark, 'lead'); crockets(B, [f(w / 2, h - 1.3, .3), f(0, h + 1.5, .3)], .22, .5, dark, 'lead')
                pinnacle_lead(B, (a[0] + (a[0] - x) * .08, a[1] + (a[1] - y) * .08), z + h * .1, .42, h * .95, 2.4, dark)
    z = 60; B.moulding(o(2.6), [(0, z - .2), (.5, z + .15), (.5, z + .35), (-.1, z + .7)], 'lead', dark); base, top = o(2.35), 91.5
    for k in range(8):
        a, b = np.array((*base[k], z + .6)), np.array((*base[(k + 1) % 8], z + .6)); e = np.array((x, y, top)); ea, eb = a + (e - a) * .965, b + (e - b) * .965; l = np.linalg.norm(b - a); B.quad(a, b, eb, ea, 'lead', dark, [(0, 0), (l, 0), (l * .52, 31), (l * .48, 31)]); crockets(B, [a, ea], .36, 1.05, dark, 'lead')
    B.lathe((x, y), [(.12, 90), (.42, 90.6), (.3, 91.1), (.5, 91.6), (.12, 92.1), (.09, 94.9), (0, 95)], B.round(10, 5), 'gold', srgb('#d9b25a'))
    if B.fine(.12):
        B.beam((x, y - .8, 93.6), (x, y + .8, 93.6), .14, .14, 'gold', srgb('#d9b25a')); B.globe((x, y, 95.3), .28, 10, 'gold', srgb('#d9b25a')); B.globe((x - .35, y, 95.5), .16, 8, 'gold', srgb('#d9b25a'))
    # Twelve apostles and four beasts of copper go up the four valleys.
    for s, t in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
        for k in range(4):
            d = 7.0 - 1.35 * k; h = 35.2 + 2.35 * k; p = (x + s * d * .98, y + t * d * .98, h); B.box(Frame((*p[:2], 0), (1, 0, 0), (0, 0, 1)), -.55, .55, h - 2.5, h, -.55, .55, 'lead', dark) if B.fine(.7) else None; statue(B, p, 3.0 if k else 2.0, math.atan2(t, s), VERDIGRIS, 'copper', seed=k)


def window_bar(B, f, w, top, color):
    shaft(B, f, 0, .7, top - 1.2, .07, 0, color, 'lead')


def pinnacle_lead(B, at, z, w, body, spike, color):
    q = w / 2; B.prism([(at[0] - q, at[1] - q), (at[0] + q, at[1] - q), (at[0] + q, at[1] + q), (at[0] - q, at[1] + q)], z, z + body, 'lead', color); B.lathe(at, [(q * 1.5, z + body), (q * .9, z + body + .2), (0, z + body + spike)], 4, 'lead', color, smooth=False)


def portal(B, f, x, w, top, steps, seed):
    """A doorway of the front: steps with statues, a relief over two leaves of a door with iron vines."""
    g = f.move(x); n = B.round(24, 8); z = 0.; ws, t = w, top; spring = 6.1
    for k in range(steps):
        a = tip(ws, t, 0, .62, n); ws -= .74; t -= .5; b = tip(ws, t, 0, .62, n); B.sides(g, a, z - .5, z, S, STONE, True); z -= .5; B.face(g, a, [b], z, S, STONE)
        if B.fine(.16):      # carved rows in the arches: small figures one over another
            q = tip(ws + .37, t + .25, 0, .62, 60)[2:]; q = np.array(q); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))])
            for u in np.arange(.4, s[-1] - .3, .74):
                v = (u, u + .62) if u < s[-1] / 2 else (u + .62, u); p, c = (g(np.interp(t_, s, q[:, 0]), np.interp(t_, s, q[:, 1]), z + .06) for t_ in v); saint(B, p, np.subtract(c, p), g.z, .62, seed=int(u * 3) + k)
            B.tube([g(p, r, z + .02) for p, r in tip(ws, t, 0, .62, 20)[2:]], .07, 6, 'plaster', STONE)
        for e in (-1, 1):
            p = e * (ws / 2 + .3); d = math.atan2(f.z[1] - e * f.x[1] * .8, f.z[0] - e * f.x[0] * .8)
            if 0 < k and B.fine(.2):
                shaft(B, g, p, .9, 2.5, .15, z + .34); statue(B, g(p, 2.5, z + .36), 2.35, d, seed=seed + k * 2 + (e > 0), crown=(seed + k) % 3 == 0)
                if B.fine(.15):
                    q = g(p, 0, z + .34); B.lathe(q[:2], [(.24, 5.1), (.33, 5.2), (.33, 5.55), (.38, 5.6), (.38, 5.7), (.2, 5.8), (.2, 6.1), (.25, 6.15), (.0, 6.6)], 6, 'plaster', STONE, smooth=False)
    B.face(g, b, (), z - .25, S, OLD); B.sides(g, b, z - .25, z, S, STONE, True); lint = 5.4; W = ws
    if B.fine(.16):      # the relief: rows of figures under one that sits in glory
        for y, h, k in ((lint + .15, .95, .36), (lint + 1.35, .95, .36)):
            u = W * .9 if y < spring else W * .9 - (y - spring) * .9; B.box(g, -u / 2, u / 2, y - .15, y, z - .25, z - .02, S, STONE)
            for i in range(int(u / k)):
                statue(B, g(-u / 2 + (i + .5) * k, y, z - .12), h, math.atan2(f.z[1], f.z[0]), seed=i + seed)
        y = lint + 2.6
        for p, h in ((0, 2.0), (-.95, 1.35), (.95, 1.35)):
            if y + h < t:
                statue(B, g(p, y, z - .1), h, math.atan2(f.z[1], f.z[0]), seed=seed, crown=p == 0)
    for e in (-1, 1):
        q = rect(W / 2 - .35, lint, e * (W / 4 + .08)); B.face(g, q, (), z - .2, 'wood', DOOR); l = W / 2 - .5
        if B.fine(.1):
            for y in (.9, 2.4, 3.9):      # the iron vines of Biscornet
                h = g.move(e * W / 2 - e * .2, y, z - .16); B.tube([h(-e * u, 0) for u in np.linspace(0, l, 6)], .05, 6, 'iron', srgb('#2a2622'))
                for u in np.arange(.35, l - .2, .5):
                    for v in (-1, 1):
                        r = .26; B.tube([h(-e * (u + r * math.sin(q) * (1 - q / 9)), v * (r - r * math.cos(q) * (1 - q / 9))) for q in np.linspace(0, 4.6, 10)], .024, 5, 'iron', srgb('#2a2622'))
    B.box(g, -W / 2, W / 2, lint - .3, lint, z - .25, z - .05, S, STONE); B.box(g, -.3, .3, 0, lint - .3, z - .3, z, S, STONE); statue(B, g(0, 1.6, z + .1), 2.7, math.atan2(f.z[1], f.z[0]), seed=seed, crown=True); B.box(g, -.35, .35, 0, 1.6, z - .1, z + .35, S, STONE)


def front(B):
    f = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1)); L = 23.6; look = math.pi; pil = [(-21.9, 3.4), (-6.9, 3.2), (6.9, 3.2), (21.9, 3.4)]; bays = [(-14.4, 11.7), (0., 10.6), (14.4, 11.7)]
    doors = [(-14.4, 9.4, 12.6, 5, 3), (0., 10.2, 13.8, 6, 1), (14.4, 9.4, 12.6, 5, 5)]
    B.face(f, rect(2 * L, 15.4), [tip(w, t, 0, .62, B.round(24, 8), x) for x, w, t, _, _ in doors], 0, S, STONE)
    for d in doors:
        portal(B, f, *d)
    if B.fine(.4):
        gable(B, f.move(-14.4, 0, .15), 10.4, 4.6, 10.6, .3) if False else None
    for x, w in pil:
        B.box(f, x - w / 2, x + w / 2, 0, 15.4, 0, 1.4, S, STONE); B.box(f, x - w / 2 - .15, x + w / 2 + .15, 0, 1.2, 0, 1.6, S, STONE)
        if B.fine(.3):      # a statue under a canopy on each
            q = tip(1.5, 9.6, 4.6, .6, 10); B.slab(f.move(x), grow(np.array(q), .22), 1.4, 1.55, S, STONE, [q]); B.face(f.move(x), q, (), 1.42, S, OLD); B.box(f, x - .6, x + .6, 4.3, 4.6, 1.4, 1.95, S, STONE); statue(B, f(x, 4.6, 1.72), 2.6, look, seed=int(abs(x))); gable(B, f.move(x, 0, 1.6), 1.9, 2.4, 9.0, .3)
    # Kings: twenty-eight under one arcade.
    y0 = 15.4; n = 28; s = 2 * (L - .3) / n; B.box(f, -L, L, y0 - .25, y0 + .35, 0, 1.75, S, STONE); course(B, f, -L, L, [(1.4, y0 - .7), (1.75, y0 - .25)]); holes = [tip(s * .8, y0 + 4.35, y0 + .45, .45, B.round(10, 4), -L + .3 + (k + .5) * s) for k in range(n)]
    if B.fine(.4):
        B.face(f, rect(2 * L, 4.75, 0, y0 + .35), holes, 1.45, S, STONE); B.face(f, rect(2 * L, 4.75, 0, y0 + .35), (), .35, S, OLD)
        for k, h in enumerate(holes):
            B.sides(f, h, 1.05, 1.45, S, STONE, True); x = -L + .3 + (k + .5) * s; statue(B, f(x, y0 + .4, 1.05), 3.35, look, seed=k, crown=True); shaft(B, f, x - s / 2, y0 + .45, y0 + 3.4, .14, 1.5)
    else:
        B.face(f, rect(2 * L, 4.75, 0, y0 + .35), (), 1.45, S, OLD)
    y1 = 20.5; B.box(f, -L, L, y0 + 5.1, y1 + .3, -1.2, 1.85, S, STONE); balustrade(B, f, -L, L, y1 + .3, 1.15, 1.6)
    if B.fine(.4):
        statue(B, f(0, y1 + .5, 1.0), 3.4, look, crown=True); statue(B, f(-1.7, y1 + .5, 1.0), 2.7, look, seed=1); statue(B, f(1.7, y1 + .5, 1.0), 2.7, look, seed=4); statue(B, f(-14.4, y1 + .5, 1.0), 3.0, look, seed=3); statue(B, f(14.4, y1 + .5, 1.0), 3.0, look, seed=2)
    # The rose and the twin windows beside it.
    R, Y, y2 = 4.85, 27.2, 33.4
    B.face(f, rect(10.6, y2 - y1, 0, y1), [arc(R, 0, 2 * math.pi, B.round(48, 12), 0, Y)[:-1]], -.9, S, STONE); rose(B, f.move(0, 0, -.9), R, Y, ((12, .16, .55), (24, .55, .97)), .7); B.hood(f, arc(R + .55, 0, 2 * math.pi, B.round(48, 12), 0, Y), arc(R, 0, 2 * math.pi, B.round(48, 12), 0, Y), -.9, -.55, S, STONE)
    for x in (-14.4, 14.4):
        g = f.move(x, 0, -.3); w = 11.7; big = tip(9.6, 32.5, y1 + .3, .35, B.round(24, 8)); B.face(g, rect(w, y2 - y1, 0, y1), [big], 0, S, STONE); B.sides(g, big, -.9, 0, S, STONE, True); two = [tip(3.3, 29.6, 22.4, .6, B.round(16, 6), q) for q in (-2.35, 2.35)]; B.face(g, big, two, -.9, S, STONE)
        B.hood(g, tip(10.3, 33.0, y1 + .3, .35, B.round(24, 8))[2:], tip(9.6, 32.5, y1 + .3, .35, B.round(24, 8))[2:], 0, .25, S, STONE); h = g.move(0, 0, -.9)
        for q in (-2.35, 2.35):
            window(B, h.move(q), 3.3, 22.4, 29.6, 1, .8, steps=3, glass=srgb('#2c2f31')); B.hood(h.move(q), tip(3.9, 30.0, 22.4, .6, 14)[2:], tip(3.32, 29.62, 22.4, .6, 14)[2:], 0, .18, S, STONE)
        e = foil(1.0, 6 if B.fine(.1) else 0, 0, 30.4, 18); B.slab(h, arc(1.25, 0, 2 * math.pi, 20, 0, 30.4)[:-1], 0, .15, S, STONE, [e]); B.face(h, e, (), .03, S, OLD)
        if B.fine(.2):
            for q in (-4.65, -.35, .35, 4.65):
                shaft(B, h, q, 22.4, 27.0, .16, .25)
    for x, w in pil:
        B.box(f, x - w / 2, x + w / 2, y1, y2, -.9, 1.0, S, STONE)
        if B.fine(.3):
            for h in (24.6, 29.0):
                course(B, f.move(x, 0, 1.0), -w / 2 - .05, w / 2 + .05, drip(.2, h, .35))
            for e in (-1, 1):
                shaft(B, f, x + e * (w / 2 - .15), y1 + .5, y2 - .3, .13, 1.05)
    # The great open gallery.
    y3, y4 = 34.1, 43.4; B.box(f, -L, L, y2 - .2, y3, -2.6, 1.35, S, STONE); course(B, f, -L, L, [(1.35, y2 + .1), (1.7, y2 + .4), (1.7, y3), (1.2, y3)])
    m = 26; s = 2 * L / m; top = y4 - .5
    if B.fine(.35):
        holes = [tip(s * .84, top, 40.0, .55, B.round(12, 6), -L + (k + .5) * s) for k in range(m)] if B.fine(.2) else [tip(s * .84, top, 40.0, .55, 6, -L + (k + .5) * s) for k in range(m)]
        # Only the heads are a wall, the rest are poles.
        head = [(-L, 40.0)]
        for h in holes:
            head += [h[0]] + h[2:][::-1][1:-1] + [h[1]]
        head += [(L, 40.0), (L, y4), (-L, y4)]; plate(B, f.move(0, 0, .8), head, .42)
        for k in range(m + 1):
            x = -L + k * s; x = min(max(x, -L + .2), L - .2); shaft(B, f, x, y3, 40.05, .17, .8); shaft(B, f, x, y3, 40.05, .13, -.5)
            if B.fine(.12) and k < m:
                h = foil(.34, 4, x + s / 2, 0); pass
    else:
        for k in range(14):
            x = -L + (k + .5) * 2 * L / 14; B.box(f, x - .35, x + .35, y3, y4, -.2, 1.0, S, STONE)
    for x in (-14.2, 14.2):      # what stands behind it under the towers
        g = f.move(x, 0, -2.4); two = [tip(3.0, 42.2, 35.0, .6, B.round(14, 6), q) for q in (-3, 3)]; B.face(g, rect(16.4, y4 - y3, 0, y3), two, 0, S, OLD); [window(B, g.move(q), 3.0, 35.0, 42.2, 1, .7, steps=2, glass=srgb('#23272a')) for q in (-3, 3)]
        e = 1 if x > 0 else -1; B.face(f, [(u, v) for u, v in ((22.3, y3), (L, y3), (L, y4), (22.3, y4))] if e > 0 else [(-L, y3), (-22.3, y3), (-22.3, y4), (-L, y4)], (), -2.4, S, OLD)      # and the sides of the way between the towers
        c = [f(e * (L - .05), y3, .8), f(e * (L - .05), y3, -2.4), f(e * (L - .05), y4, -2.4), f(e * (L - .05), y4, .8)]; B.quad(*c, S, OLD); B.quad(c[1], c[0], c[3], c[2], S, OLD)
        c = [f(e * 6., y3, -2.4), f(e * 6., y3, -12.), f(e * 6., y4, -12.), f(e * 6., y4, -2.4)]; B.quad(*(c if e < 0 else [c[1], c[0], c[3], c[2]]), S, OLD)
    B.box(f, -L, L, y4, y4 + .8, -3.2, 1.2, S, STONE, True); course(B, f, -L, L, [(1.2, y4), (1.4, y4 + .25), (1.45, y4 + .55), (1.9, y4 + .9), (1.9, y4 + 1.25), (1.0, y4 + 1.3)]); balustrade(B, f, -L, L, y4 + 1.3, 1.3, 1.65)
    if B.fine(.3):
        for x in (-22.5, -15.2, -6.4, -2.4, 2.6, 6.2, 14.8, 22.6):      # chimeras lean over the rail
            q = f(x, y4 + 2.6, 1.6); B.globe(q + (0, 0, .35), .33, B.round(10, 5), 'plaster', OLD); B.globe(q + (-.35, 0, .85), .21, B.round(9, 5), 'plaster', OLD); B.tube([q + (.2, -.3, .5), q + (.45, -.5, 1.1), q + (.7, -.35, .5)], [.05, .12, .03], 5, 'plaster', OLD); B.tube([q + (.2, .3, .5), q + (.45, .5, 1.1), q + (.7, .35, .5)], [.05, .12, .03], 5, 'plaster', OLD)
        for x, w in pil:
            gargoyle(B, f(x, y4 + .7, 1.8), look, 1.7, .2)


def block(B):
    """The mass behind the front and the two towers."""
    X = 18.3; L = 23.6
    for s in (-1, 1):
        a, b = (0., s * L), (X, s * L); f, l = wall(a, b) if s < 0 else wall(b, a); B.face(f, rect(l, 33.4), [tip(3.2, 31, 22.6, .6, B.round(14, 6))], 0, S, STONE); window(B, f, 3.2, 22.6, 31, 1, .8, steps=3); B.face(f, rect(l, 10.7, 0, 33.4), [tip(3., 42, 35, .6, B.round(14, 6), q) for q in (-3.5, 3.5)], 0, S, STONE); [window(B, f.move(q), 3., 35, 42, 1, .7, steps=2) for q in (-3.5, 3.5)]
        for e in (-l / 2 + 1.6, l / 2 - 1.6):
            B.box(f, e - 1.6, e + 1.6, 0, 43.4, 0, 1.3, S, STONE)
        for h in (15.4, 20.5, 33.6):
            course(B, f, -l / 2, l / 2, drip(1.5, h, .5))
        course(B, f, -l / 2, l / 2, [(0, 43.4), (1.45, 43.95), (1.9, 44.3), (1.9, 44.65), (.8, 44.7)]); balustrade(B, f, -l / 2, l / 2, 44.7, 1.3, 1.65)
        a, b = (X, s * 7.0), (X, s * L); f, l = wall(a, b) if s > 0 else wall(b, a); B.face(f, rect(l, 44.2), [tip(3., 42, 35, .6, B.round(14, 6), q) for q in (-3.6, 3.6)], 0, S, STONE); [window(B, f.move(q), 3., 35, 42, 1, .7, steps=2) for q in (-3.6, 3.6)]; course(B, f, -l / 2, l / 2, [(0, 43.4), (.9, 44.2), (.9, 44.65), (0, 44.7)])
        if s < 0:      # the round stairs beside the tower
            B.lathe((9.4, -L - .6), [(2.1, 0), (2.1, 22), (2.4, 22.3), (2.4, 22.7), (0, 28.5)], B.round(20, 8), S, STONE, smooth=False)
        i, l = wall((2.6, s * 6.4), (X, s * 6.4)) if s > 0 else wall((X, s * 6.4), (2.6, s * 6.4)); B.face(i, rect(l, 11, 0, 33.4), (), 0, S, OLD)      # looks at its neighbour over the open gallery
        B.quad(*[(x, y, 44.65) for x, y in (((-1.6), s * 6 if s > 0 else -L - 1), (X, s * 6 if s > 0 else -L - 1), (X, L + 1 if s > 0 else -6), (-1.6, L + 1 if s > 0 else -6))], 'lead', LEAD); tower(B, (9.4, s * 14.1))
    B.quad((2.6, -6.4, 33.5), (X, -6.4, 33.5), (X, 6.4, 33.5), (2.6, 6.4, 33.5), 'lead', LEAD); g, l = wall((X, 7), (X, -7)); B.slab(g, [(-7, 33.5), (7, 33.5), (C * -1, 44.6)], -.8, 0, S, STONE)


def tower(B, at):
    H = 7.3; z0, z1 = 44.7, 66.4; c = lambda h: [(at[0] - h, at[1] - h), (at[0] + h, at[1] - h), (at[0] + h, at[1] + h), (at[0] - h, at[1] + h)]; p = c(H); dark = srgb('#1d2022')
    for k in range(4):
        f, l = wall(p[k], p[(k + 1) % 4]); two = [tip(3.9, 64.4, 47.6, .6, B.round(18, 6), q) for q in (-2.6, 2.6)]; B.face(f, rect(l, z1 - z0, 0, z0), two, 0, S, STONE); way = math.atan2(f.z[1], f.z[0])
        for q in (-2.6, 2.6):
            window(B, f.move(q), 3.9, 47.6, 64.4, 0, 1.1, steps=4, glass=dark); B.hood(f.move(q), tip(4.5, 64.8, 47.6, .6, B.round(18, 6))[2:], tip(3.92, 64.42, 47.6, .6, B.round(18, 6))[2:], 0, .22, S, STONE)
            if B.fine(.4):
                for h in np.arange(48.4, 61.2, .95):      # slats that send the sound of the bells down
                    B.quad(f(q - 1.2, h, -1.25), f(q + 1.2, h, -1.25), f(q + 1.2, h + .75, -2.05), f(q - 1.2, h + .75, -2.05), 'wood', srgb('#6d675d'))
            if B.fine(.2):
                crockets(B, [f(q - 2.35, 47.8, .1), f(q - 2.35, 60.5, .1)], .26, .85); crockets(B, [f(q + 2.35, 47.8, .1), f(q + 2.35, 60.5, .1)], .26, .85)
        course(B, f, -l / 2, l / 2, drip(.4, 46.6, .6)); course(B, f, -l / 2 - .9, l / 2 + .9, [(0, 65.4), (.5, 65.8), (.7, 66.2), (1.3, 66.6), (1.3, 67.1), (0, 67.2)]); balustrade(B, f, -l / 2 - .9, l / 2 + .9, 67.1, 1.7, 1.05, .28, .95)
        if B.fine(.3):
            for h in (-4.7, 0, 4.7):
                gargoyle(B, f(h, 66.5, 1.2), way, 1.6, .19)
    for x, y in p:      # corner buttresses, thinner as they rise
        d = (1 if x > at[0] else -1, 1 if y > at[1] else -1); r = lambda h: [(x + d[0] * .15 + u * h, y + d[1] * .15 + v * h) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for a, b, h in ((z0, 52, 1.35), (52, 59, 1.22), (59, 66.6, 1.08)):
            B.prism(r(h), a, b, S, STONE)
            if B.fine(.3):
                B.moulding(r(h), [(0, b - .45), (.2, b - .2), (.2, b), (-.12, b + .3)], S, STONE)
                for e in r(h + .06):
                    crockets(B, [(*e, a + .5), (*e, b - .5)], .24, .8)
        pinnacle(B, (x, y), 67.1, 1.1, 1.9, 2.3, gables=False)
    e = (at[0] + 5.6, at[1] + (5.6 if at[1] > 0 else -5.6)); B.lathe(e, [(1.5, 67), (1.5, 69.6), (1.75, 69.8), (1.75, 70.1), (0, 74.6)], B.round(16, 7), S, STONE, smooth=False)      # the head of the stairs
    B.quad(*[(*q, 67.0) for q in c(H + .8)], 'lead', LEAD); q = c(5.2)
    for k in range(4):
        a, b = q[k], q[(k + 1) % 4]; e = (*at, 72.4); n = np.cross(np.subtract((*b, 67), (*a, 67)), np.subtract(e, (*a, 67))); B.add([(*a, 67), (*b, 67), e], n / np.linalg.norm(n), [(0, 0), (10.4, 0), (5.2, 7.5)], [(0, 1, 2)], 'lead', LEAD)


def sacristy(B):
    """The sacristy of Viollet-le-Duc and the cloister that ties it to the choir."""
    x0, x1, y0, y1 = 94.8, 104.6, -53.6, -38.5
    p = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    for k in range(4):
        f, l = wall(p[k], p[(k + 1) % 4]); n = 2 if l < 11 else 3; s = l / n
        for i in range(n):
            bay(B, f.move(-l / 2 + (i + .5) * s), s, 0, 10.4, 2.6, 2.6, 9.4, 2, 2)
        course(B, f, -l / 2, l / 2, drip(.4, 10, .6)); balustrade(B, f, -l / 2, l / 2, 10.6, .9, .1)
        if n == 2 and k == 0:
            gable(B, f, 9.4, 8, 10.4, .5, eye=1.)
        for i in range(n + 1):
            q = f(-l / 2 + i * s, 0, .4); pinnacle(B, q[:2], 0, 1.0, 11.2, 3.4)
    pitched(B, ((x0 + x1) / 2, y0 + .3), ((x0 + x1) / 2, y1), 4.7, 10.5, 18.4); g, l = wall((x1, y1), (x0, y1)); B.slab(g, [(-4.7, 10.5), (4.7, 10.5), (0, 18.4)], -.3, .02, S, STONE)
    for xa, xb in ((86.4, 90.2), (105.6, 109.4)):
        for a, b in (((xa, -46), (xa, -26)), ((xb, -46), (xb, -26))):
            f, l = wall(b, a) if a[0] == xa else wall(a, b); n = 6
            for i in range(n):
                bay(B, f.move(-l / 2 + (i + .5) * l / n), l / n, 0, 5.6, 1.9, 1.8, 4.9, 2, 1)
            balustrade(B, f, -l / 2, l / 2, 5.6, .8, .0)
        B.quad((xa, -46, 5.7), (xb, -46, 5.7), (xb, -26, 5.7), (xa, -26, 5.7), 'lead', LEAD); f, l = wall((xa, -46), (xb, -46)); bay(B, f, l, 0, 5.6, 1.9, 1.8, 4.9, 2, 1)


def build(B):
    B.shift = (-66., 0., 0.); front(B); block(B); flanks(B); transept(B); apse(B); spire(B); sacristy(B)
