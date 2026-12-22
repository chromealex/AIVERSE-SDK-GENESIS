"""The nuclear submarine K-159 (project 627A) at 246 m in the Barents Sea: upright, silt on her deck, the hull broken near the stern.

Numbers: 107.4 m long, 7.9 m across, two shafts (en.wikipedia.org, November-class submarine). State: the Russian and Norwegian survey of 2014 (dsa.no,
StralevernInfo 7/2018; framsenteret.no) saw her upright, several hatches missing, the deck damaged fore and aft, a break in the hull near the stern; the light
hull had rusted through in many places long before she sank, so that empty tanks were welded to her for the tow. The lines, the place of every hole and what
is left of the tow gear are drawn.
"""
import math

import numpy as np

from yard import TAU, Yard, kit, sm, steps, wob, wrecks

L, R0 = 107.4, 3.95
A, B = -L / 2, L / 2
BREAK = -36.5


def radius(z):
    """Half breadth along the hull: a blunt round bow, a long parallel body, a tapering stern."""
    z = np.asarray(z, float)
    nose = np.sqrt(np.clip(1 - np.clip((z - (B - 15)) / 15, 0, 1) ** 2.3, 0, 1))
    tail = 1 - np.clip((A + 40 - z) / 40, 0, 1) ** 1.75 * .93
    return R0 * nose * tail


def middle(z):
    return R0 + .55 * np.clip((A + 40 - np.asarray(z, float)) / 40, 0, 1) ** 2 - .15 * np.clip((np.asarray(z, float) - 38) / 16, 0, 1)


def light(q=1.):
    """The light hull as f(z, metres round it from the top to port); q: share of the radius."""
    def f(z, a):
        z, a = np.broadcast_arrays(np.asarray(z, float), np.asarray(a, float))
        t, r = a / R0, radius(z) * q
        return np.stack([r * np.sin(t), middle(z) + r * np.cos(t), z], -1)
    return f


def rot(p):
    """How far the light hull is gone: worst along the old waterline and where the deck was hurt, a few holes elsewhere."""
    y = p[..., 1]
    line = np.exp(-((y - 5.9) / .75) ** 2)
    hurt = np.exp(-((p[..., 2] - 41) / 6) ** 2) + 1.2 * np.exp(-((p[..., 2] + 33) / 5) ** 2)
    n = wob(p, 5.2, 2) + .65 * wob(p, 1.9, 5) + .3 * wob(p, .8, 7)
    return np.clip(.20 + .70 * (n - .55) + .55 * line * (n + .20) + .45 * hurt * sm(4.5, 7.5, y) * (n + .55), 0, 1)


def body(m, z0, z1, torn_at, sign):
    """Light hull with its frames, and the pressure hull seen through what the rust has eaten."""
    f = light()
    a = np.linspace(-math.pi * R0, math.pi * R0, 53)
    end = lambda p: sm(torn_at + sign * 3.2, torn_at - sign * .2, p[..., 2]) if sign > 0 else sm(torn_at - 3.2, torn_at + .2, p[..., 2])
    worn = lambda p: np.clip(np.maximum(rot(p), end(p) * (.72 + .8 * wob(p, 3.1, 4) + .4 * wob(p, 1.2, 6))), 0, 1)
    top = min(z1, B - .05)
    z = np.concatenate([steps(z0, min(z1, B - 15), .95), B - 15 + 14.96 * np.sin(np.linspace(0, math.pi / 2, 20)[1:])]) if z1 > B - 15 else steps(z0, z1, .8)
    m.skin("hullblack", f, z, a, True, worn=worn)
    inner = lambda z, a: light(.80)(z, a)
    m.skin("rust", inner, steps(z0 + (2 if sign > 0 else .3), min(top, B - 5), 2.4), np.linspace(-math.pi * R0, math.pi * R0, 25), True, both=False)
    for z_ in np.arange(z0 + .6, min(top, B - 3), .95):                                                     # frames between the two hulls, above the mud
        t = np.linspace(-2.0, 2.0, 19) * R0
        m.sheet_("rust", np.stack([light(.982)(z_, t), light(.90)(z_, t)], 1), True)
    for t in (-1.9, -1.25, -.62, .62, 1.25, 1.9):                                                           # stringers and the welds of the plates
        q = steps(z0 + .5, min(top, B - 4), 2.6)
        m.line("rust", light(.975)(q, np.full(len(q), t * R0)), .045, 4)
    for z_ in np.arange(z0 + 3, min(top, B - 4), 5.8):
        t = np.linspace(-1.9, 1.9, 21) * R0
        m.seam("hullblack", light(1.0008)(z_, t), .012)


def slots(m, z0, z1):
    """Free flooding holes: a row under the deck, a sparser one low on the side."""
    f = light()
    for s in (-1, 1):
        for a, step, w, h in ((.50, 1.28, .30, .13), (1.42, 2.6, .36, .20)):
            for z in np.arange(z0, z1, step):
                if m.rng.random() < .06:
                    continue
                c, u, v, n = m.frame_at(f, z, s * a * R0)
                if n @ (c - [0, R0, z]) < 0:
                    n = -n
                t = np.linspace(0, TAU, 17)
                x = np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .5 * w
                y = np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .5 * h
                o = x[:, None] * u + y[:, None] * v
                m.sheet_("rust", np.stack([c + o * 1.16 + n * .004, c + o * 1.10 + n * .05, c + o + n * .05, c + o * .98 - n * .0], 1), True)
                m.sheet_("hole", np.stack([c + o + n * .03, c + 0 * o + n * .045], 1), True)
                if m.rng.random() < .3:
                    m.drips(c + n * .02 - v * h + u * m.rng.uniform(-.8, .8, (3, 1)) * w, .5, .016)


def casing(m, z0, z1):
    """The flat deck on top of the round hull, gone in places."""
    z, k = steps(z0, z1, .8), np.linspace(-1, 1, 11)
    w = 1.35 * sm(z0 - 1, z0 + 7, z) * (1 - .55 * sm(z1 - 9, z1 + 1, z))
    top = middle(z) + radius(z) + .16
    g = np.stack([k[None] * w[:, None], np.repeat(top[:, None], 11, 1) - .05 * k[None] ** 4, np.repeat(z[:, None], 11, 1)], -1)
    hurt = lambda p: np.clip(.20 + .55 * (wob(p, 3.4, 8) + .6 * wob(p, 1.3, 9) - .45) + .55 * np.exp(-((p[..., 2] - 41) / 4) ** 2) * (.6 + wob(p, 2, 3)) + .7 * np.exp(-((p[..., 2] + 33) / 4) ** 2) * (.7 + wob(p, 2, 4)), 0, 1)
    m.sheet_("hullblack", g[:, ::-1], True, worn=hurt)
    for s in (-1, 1):
        e = g[:, 10 if s > 0 else 0]
        x = np.abs(e[:, 0])
        low = middle(z) + np.sqrt(np.maximum(radius(z) ** 2 - (x + .12) ** 2, 0)) - .02
        side = np.stack([e, np.stack([e[:, 0] + s * .06, (e[:, 1] + low) / 2, z], 1), np.stack([e[:, 0] + s * .12, low, z], 1)], 1)
        m.sheet_("hullblack", side if s < 0 else side[::-1], True, worn=hurt)
        m.tufts(e, 70, .45, .02)
    y = lambda z: float(middle(z) + radius(z)) + .18
    for q, gone in ((-29, 1), (-21, 0), (-8.5, 1), (1.5, 0), (27, 1), (36, 1), (45, 0)):                      # hatches: rims, some without a cover
        m.post("iron", (0, y(q), q), [(.62, -.1), (.62, .10), (.56, .12), (.47, .12), (.46, -.12)], 28)
        t = np.linspace(0, TAU, 29)
        o = np.stack([np.sin(t), 0 * t, np.cos(t)], 1)
        if gone:
            m.sheet_("hole", np.stack([o * .47 + [0, y(q) + .03, q], 0 * o + [0, y(q) + .03, q]], 1), True)
        else:
            m.post("hullblack", (0, y(q) + .1, q), [(.57, 0), (.57, .05), (.4, .13), (.12, .16), (0, .16)], 28)
            m.line("iron", np.stack([.2 * np.sin(t), np.full(29, y(q) + .32), q + .2 * np.cos(t)], 1), .018, 4)
        m.box_("iron", (0, y(q) + .06, q - .74), (.16, .07, .12))
    for q in (-34, -14, 21, 33, 43):
        for s in (-1, 1):
            m.bollards((s * .98, y(q) - .02, q), 0, .10, .34, .52)
    for q in np.arange(-30, 46, 2.7):                                                                         # stanchions of the life line
        for s in (-1, 1):
            if m.rng.random() < .3:
                p = np.array([s * 1.22, y(q), q])
                m.line("iron", [p, p + [m.rng.normal(0, .1), .55, m.rng.normal(0, .15)], p + [m.rng.normal(0, .3), m.rng.uniform(.6, 1.0), m.rng.normal(0, .3)]], .022, 4)


def sail(m, z, l=5.6, w=1.35, h=4.1):
    """The tower: rounded ahead, drawn out astern, windows in the fore edge, the open bridge and the sleeves of the masts on top."""
    y = float(middle(z) + radius(z))
    def plan(k):                                                                                              # half breadth over -1 (aft) .. 1 (fore)
        return np.clip(1 - np.clip(k - .35, 0, 1) ** 2 / .4225, 0, 1) ** .5 * np.clip(1 - np.clip(-k - .1, 0, 1) ** 1.6 / .845, 0, 1)
    t = np.concatenate([np.linspace(-1, .4, 17), .4 + .6 * np.sin(np.linspace(0, math.pi / 2, 9)[1:])])
    ring = np.concatenate([np.stack([plan(t) * w, t * l], 1), np.stack([-plan(t) * w, t * l], 1)[::-1][1:]])
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ring, axis=0), axis=1))])
    def f(u, v):
        u, v = np.broadcast_arrays(np.asarray(u, float), np.asarray(v, float))
        q = v / h
        x, a = np.interp(u, d, ring[:, 0]), np.interp(u, d, ring[:, 1])
        k = 1 + .5 * np.exp(-q / .07) * .35
        return np.stack([x * k * (1 - .16 * q ** 3), y - .5 + v * 1.0 + .5 * q * 0, z + a * (1 - .05 * q) - .25 * q], -1)
    worn = lambda p: np.clip(.13 + .62 * (wob(p, 3.6, 12) + .6 * wob(p, 1.4, 13) - .62), 0, 1)
    U = np.unique(np.concatenate([d, steps(0, d[-1], .34)]).round(3))
    U = U[np.concatenate([[True], np.diff(U) > .04])]
    V = np.linspace(0, h + .5, 15)
    m.skin("hullblack", f, U, V, True, [(d[-1] * .30, 2.3, .22, 1.6), (d[-1] * .71, 1.4, .3, 1.3)], worn=worn)
    g = lambda q, r: f(d[-1] * np.asarray(q), np.asarray(r) * (h + .5))
    top = f(U, h + .5)
    c = np.stack([0 * U, top[:, 1], top[:, 2]], 1)
    lid = np.stack([top, top * [.93, 1, 1] + [0, .07, 0], c * .0 + top * [.5, 1, 1] + [0, .12, 0], c + [0, .13, 0]], 1)
    bridge = lambda p: np.where((np.abs(p[:, 0]) < .8) & (np.abs(p[:, 2] - z - 2.4) < 1.15), 1., .12 + .2 * (wob(p, 1.8, 4) > .5))
    m.sheet_("hullblack", lid, True, worn=bridge)
    for q, r in ((.6, .34), (-.5, .26), (-1.3, .30), (-2.1, .22), (-2.9, .18)):                                 # masts, let down, and their sleeves
        m.post("iron", (0, y + h + .08, z + q), [(r, 0), (r, .16), (r * .82, .18), (r * .8, .02), (0, .02)], 18)
    m.post("iron", (0, y + h + .1, z - .5), [(.12, 0), (.12, 1.25), (.16, 1.3), (.15, 1.55), (0, 1.6)], 12)
    for k in (.930, .968, .992):                                                                                # windows of the wheelhouse
        for s in (-1, 1):
            i = np.interp(k, t, np.interp(np.arange(len(t)), np.arange(len(t)), d[:len(t)]))
            u = i if s > 0 else d[-1] - i
            p, a, b, n = m.frame_at(f, u, h - .75)
            m.sheet_("iron", np.array([[p + a * x * .19 + b * e * .17 + n * .02 for e in (-1, 1)] for x in (-1, 1)]), True)
            m.sheet_("hole", np.array([[p + a * x * .14 + b * e * .12 + n * .035 for e in (-1, 1)] for x in (-1, 1)]), True)
    for s in (-1, 1):
        u = d[-1] * (.26 if s > 0 else .74)
        m.door(f, u, .75, open_=s > 0, w=.34, h=1.5)
        for e in np.arange(.8, h - .3, .42):                                                                # rungs
            p, a, b, n = m.frame_at(f, d[-1] * (.36 if s > 0 else .64), e)
            m.line("iron", [p - a * .19, p - a * .19 + n * .11, p + a * .19 + n * .11, p + a * .19], .016, 4)
    m.tufts(top, 30, .8, .024)


def planes(m, z, y, x0, x1, chord, thick, aft=.5):
    """A pair of fins with a rounded nose."""
    for s in (-1, 1):
        u, t = np.linspace(0, 1, 7), np.linspace(0, TAU, 21)
        c = chord * (1 - .38 * u)
        g = np.stack([s * (x0 + (x1 - x0) * u)[:, None] + 0 * t[None], y + (thick * (1 - .5 * u))[:, None] * np.sin(t)[None] * (.35 + .65 * (np.cos(t) * .5 + .5) ** .6)[None], z - (aft * chord * u)[:, None] * .5 + c[:, None] * np.cos(t)[None] / 2], -1)
        m.sheet_("hullblack", g if s > 0 else g[::-1], True, worn=lambda p: np.clip(.12 + .6 * (wob(p, 1.9, 21) - .5), 0, 1))
        m.sheet_("hullblack", np.stack([g[-1], 0 * g[-1] + g[-1].mean(0)], 1), True)


def stern(m):
    t = Yard("tail")
    t.hang = m.hang
    body(t, A + .3, BREAK, BREAK, -1)
    cy = lambda z: float(middle(z))
    u = np.linspace(0, TAU, 25)
    r = float(radius(A + .35)) * 1.01
    t.sheet_("rust", np.stack([np.stack([r * q * np.cos(u), cy(A) + r * q * np.sin(u), np.full(25, A + .35 - h)], 1) for q, h in ((1, 0), (.86, .16), (.5, .28), (0, .32))], 1), True)
    planes(t, A + 6.5, cy(A + 6), .5, 4.4, 4.2, .26)
    with t.at(kit.move(0, cy(A + 6), A + 6.3) @ kit.turn(math.pi / 2, "Z")):                                   # upper and lower rudder
        planes(t, 0, 0, .5, 3.3, 3.8, .24)
    for s in (-1, 1):                                                                                          # shafts in their fairings, brackets, screws
        x, y = s * 1.75, cy(A + 9) - .55
        t.line("rust", np.stack([np.full(9, x), np.full(9, y), np.linspace(A + 17, A + 7.6, 9)], 1), .30, 12)
        t.bar("iron", (x, y, A + 7.8), (x, y, A + 5.4), (.15, .15), 12)
        for q in (-.5, .9):
            t.bar("rust", (x, y, A + 7.9), (s * .25, y + q * 1.3, A + 8.6), (.11, .16), 8)
        screw(t, (x, y, A + 5.2), 1.05, s)
    return t


def screw(m, at, r, turn=1, blades=6):
    at = np.asarray(at, float)
    p = np.array([(0, -.42), (.12, -.38), (.23, -.15), (.27, .15), (.25, .34), (0, .36)])
    t = np.linspace(0, TAU, 19)
    m.sheet_("bronze", np.stack([np.stack([at[0] + q * np.cos(t), at[1] + q * np.sin(t), np.full(19, at[2] + h)], 1) for q, h in p], 1), True)
    for i in range(blades):
        a0 = i * TAU / blades + .3
        u, v = np.linspace(0, 1, 10), np.linspace(-1, 1, 7)
        rr = .2 + (r - .2) * u
        w = .52 * np.sin(np.clip(u * .86 + .12, 0, 1) * math.pi) ** .6 * r * .62
        a = a0 + turn * (.55 * u ** 1.6)[:, None] + v[None] * (w / rr)[:, None] * .62
        z = at[2] - v[None] * (w * .75)[:, None] * turn * (1 - .45 * u)[:, None] + .02
        m.sheet_("bronze", np.stack([at[0] + rr[:, None] * np.cos(a), at[1] + rr[:, None] * np.sin(a), z], -1), True)


def build():
    m = Yard("k159")
    m.hang = .6
    body(m, BREAK, B, BREAK, 1)
    slots(m, BREAK + 5, B - 9)
    casing(m, BREAK + 1.2, B - 6.5)
    sail(m, 15.5)
    R = m.rng
    # the bow: doors of the eight torpedo tubes, the dome of the hydrophones above them
    for x, y in ((-1.05, 5.1), (1.05, 5.1), (-1.15, 4.0), (1.15, 4.0), (-.38, 5.4), (.38, 5.4), (-.4, 4.4), (.4, 4.4)):
        rr = math.hypot(x, y - 3.8)
        z = B - 15 + 15 * (1 - (rr / R0) ** 2) ** (1 / 2.3)
        t = np.linspace(0, TAU, 21)
        g = np.stack([np.stack([x + q * np.cos(t), y + q * np.sin(t), B - 15 + 15 * (1 - np.clip(np.hypot(x + q * np.cos(t), y + q * np.sin(t) - 3.8) / R0, 0, .99) ** 2) ** (1 / 2.3) + e], 1) for q, e in ((.40, .0), (.375, .02), (.355, .0))], 1)
        m.sheet_("iron", g[::-1], True)
    # slings and the torn end of the tow: chain over the bow, wires that held the tanks
    y = lambda z: float(middle(z) + radius(z)) + .2
    for z in (-26.5, -12, 24, 38):
        a = np.linspace(-1.75, 1.75, 40) * R0
        p = light(1.012)(z + .25 * np.sin(a * .9 + z), a)
        p[np.abs(p[:, 0]) < 1.45, 1] = y(z) + .03
        m.line("iron", p, .035, 5)
        for s in (-1, 1):                                                                                      # brackets that were welded on in a hurry
            c, u, v, n = m.frame_at(light(), z, s * 1.15 * R0)
            n = n if n[0] * s > 0 else -n
            m.box_("rust", c + n * .08, (.10, .28, .22))
            m.line("iron", [c + n * .15, c + n * .5 + [0, -.5, .1], c + n * .4 + [0, -1.5, .3], c + n * .7 + [0, -2.7, .5]], .03, 5)
    q = np.array([[.1, y(46) + .05, 46], [.3, y(49) + .02, 49], [.7, 6.6, 52.0], [1.4, 4.0, 53.4], [2.0, 1.9, 54.6], [2.6, 1.35, 57.5], [1.5, 1.33, 61], [2.4, 1.32, 64]])
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    at = lambda u: np.stack([np.interp(u, s, q[:, k]) for k in range(3)], -1)
    for i, u in enumerate(np.arange(0, s[-1] - .2, .30)):
        m.link("iron", at(u), at(u + .1) - at(u), .20, .042, bool(i % 2))
    # the break: pipes, cables and bent frames in the gap
    tail = stern(m)
    for _ in range(26):
        a, r = R.uniform(-2.2, 2.2), R.uniform(1.2, 3.3)
        p = np.array([r * math.sin(a), R0 + r * math.cos(a), BREAK + 1.6])
        d = np.array([R.normal(0, .35), R.normal(-.2, .35), -R.uniform(.8, 3.2)])
        m.line("iron" if R.random() < .6 else "rust", np.stack([p, p + d * .4 + R.normal(0, .12, 3), p + d * .8 + R.normal(0, .2, 3), p + d]), R.uniform(.02, .09), 5)
    for x in (m, tail):
        x.bend(lambda p: p + np.stack([.06 * wob(p, 9, 3), .05 * wob(p, 7, 5) - .35 * np.exp(-((p[:, 2] - 41) / 4) ** 2) * sm(6, 8, p[:, 1]), 0 * p[:, 0]], 1))
    wrecks.lay(m, 3.5, 1.3)
    move = kit.move(.5, -1.45, BREAK - .9) @ kit.turn(math.radians(-7), "Z") @ kit.turn(-.075, "Y") @ kit.turn(math.radians(2.2), "X") @ kit.move(0, 0, -BREAK)
    tail.pose(move)
    for k, (p, n) in tail.parts.items():
        for a, b in zip(p, n):
            w = tail.worn.get(k)
            m.tris(k, a, b, None, None if w is None else np.concatenate([w, np.zeros(len(a) - len(w))]))
    m.mound(A + 1, B + 3, .55, 3.6)
    for foot in m.foot:
        m.crumbs(1500, foot, .9, (.02, .09))
    m.spill(70, (-12, 12, -58, 52), ("rust", "iron", "rustpale"), 1.3)
    m.spill(30, (-7, 7, BREAK - 9, BREAK + 5), ("rust", "iron"), 1.6)
    return m.done()
