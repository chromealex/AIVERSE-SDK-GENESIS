"""The battleship Bismarck as she stands at 4 790 m: upright, in the mud up to her designed waterline, the stern gone at frame 10.5.

Numbers: length 250.5 m over all and 241.55 m on the waterline, beam 36 m, 15 m from keel to upper deck, belt of 320 mm from frame 32 to frame 202.7
and from 1.5 m below to 3.3 m above the waterline, turrets at frames 192.55, 174.35, 64.35 and 46.15 (kbismarck.com: genedata, proteccioni, armament);
a frame is a metre from the after end of the waterline. Damage: Garzke, Dulin, Jurens and Cameron, "Bismarck's Final Battle" (navweaps.com, INRO).
Known and built: heavy turrets, funnel, masts and the upper part of the bridge tower gone; the tower broken at the lower bridge deck; both forward hangars
destroyed; the port crane lying on the open barbette of turret Caesar; three hits in the barbette of turret Dora; the forward port 150 mm turret trained on
the port quarter without its after roof plate, the after port one pointing ahead with four holes in the upper belt beside it; some 25 holes in the port side of
the conning tower and its door gone; a large hole in the deck at the port catapult; a hole 2 to 3 m long ahead of the starboard windlass; the stem torn, all anchors
gone; the teak nearly whole, burnt around turrets Anton, Bruno and Dora. The exact place of every other hole and fitting is drawn.
"""
import math

import numpy as np

from yard import TAU, Yard, kit, sm, steps, wob, wrecks

WATER = 9.33


def fr(frame):
    """Frame of the ship to z of the model: the middle of the waterline is frame 120.8, the stem reaches further out than the stern."""
    return frame - 120.3


def main_belt(m, s):
    """The thick belt with its butts, standing a hand's breadth off the plates of the ends."""
    f = m.side(s)
    z0, z1, y0, y1 = fr(32), fr(202.7), WATER - 1.5, WATER + 3.3
    out = lambda z, y: f(z, y) + np.array([s * .10, 0, 0])
    R = m.rng
    holes = [(R.uniform(z0 + 20, z1 - 20), R.uniform(WATER + .6, y1 - .5), R.uniform(.2, .34)) for _ in range(5 if s > 0 else 2)]
    m.skin("hullgrey", out, steps(z0, z1, 1.5), np.array([y0, WATER - .3, WATER + .5, WATER + 1.4, WATER + 2.4, y1]), s > 0, holes, both=False)
    for a, b in ((z0, z1),):
        z = steps(a, b, 2.)
        edge = np.stack([f(z, y1), out(z, y1)], 1)
        m.sheet_("hullgrey", edge if s < 0 else edge[::-1], True)
        m.tufts(out(z, y1 - .02) + [s * .02, 0, 0], 210, 1.3, .034)                                    # rust hangs from the hard armour, little elsewhere
    for z in (z0, z1):
        y = np.linspace(y0, y1, 5)
        m.sheet_("hullgrey", np.stack([f(np.full(5, z), y), out(np.full(5, z), y)], 1), True)
    for z in np.arange(z0 + 6, z1 - 2, 6.1):
        m.seam("iron", out(np.full(4, z), np.linspace(WATER - .6, y1, 4)) + [s * .004, 0, 0], .016)
        if R.random() < .6:
            m.tufts(out(np.full(3, z), np.linspace(WATER + 1, y1 - .1, 3)) + [s * .02, 0, 0], 3, .9, .03, (3, 7), .1)


def hull(m):
    aft, R = fr(10.5), m.rng
    for s in (-1, 1):
        f = m.side(s)
        tail = lambda p: np.clip(sm(aft + 5.5, aft - .4, p[:, 2]) * (.80 + .7 * wob(p, 5, 3) + .4 * wob(p, 1.9, 5)), 0, 1)
        top = 14.98
        shots = [(R.uniform(-88, 88), R.uniform(13.2, 14.3), R.uniform(.16, .42), R.uniform(.9, 1.5)) for _ in range(20 if s > 0 else 11)]
        if s > 0:                                                                                      # beside turret 64
            shots = [(-17.2, 13.6, .34), (-20.4, 14.0, .30), (-22.6, 13.2, .36), (-25.3, 13.8, .32)] + shots
            shots += [(98, 13.4, .55, 1.6), (107, 14.2, .4)]
        z = steps(aft, 113, 1.7)
        y = np.array([0, 2, 4, 6, 7.5, 8.4, 9.2, 10., 10.8, 11.6, 12.4, 13.1, 13.8, 14.4, top])
        lift = lambda z, y, f=f: f(z, y / 15. * m.top(m.s_of(z)))
        m.skin("hullgrey", lift, z, y, s > 0, shots, worn=tail, both=False)
        # the flared bow closes on the stem
        z = steps(113, 125.4, .8)
        torn = lambda p: np.clip(1.15 - np.hypot((p[:, 2] - 124.2) / 4.4, (p[:, 1] - 12.6) / 2.6) + .4 * wob(p, 2.6, 7), 0, 1) * .95
        m.skin("hullgrey", lift, z, y, s > 0, worn=torn)
        inner = lambda z, y: lift(z, y) * [.90, .985, 1] - [s * .15, 0, .0]
        m.skin("hole", inner, steps(aft + 3, 123.6, 4), np.linspace(1, 14.7, 7), s > 0)
        main_belt(m, s)
        for z in np.arange(aft + 9, 121, 7.6):
            q = np.linspace(8.6 if z > fr(204) or z < fr(31) else 12.7, 14.9, 5)
            m.seam("hullgrey", lift(np.full(5, z), q) + [s * .004, 0, 0], .013)
        for z in np.concatenate([np.arange(-104, -80, 3.6), np.arange(84, 112, 3.4)]):                    # portholes of the ends
            for yy in (11.5, 13.7):
                if R.random() < .85:
                    m.port(lift, z + R.uniform(-.3, .3), yy, .19, s > 0)
        # degaussing cable along the side, torn loose here and there
        z = steps(aft + 5, 116, .9)
        sag = -.9 * np.clip(wob(np.stack([z, 0 * z, 0 * z], 1), 31, 2) - .35, 0, 1) ** .7
        p = lift(z, 14.55) + np.stack([0 * z + s * .06, sag, 0 * z], 1)
        m.line("drip", p, .05, 4)
        # the edge of the deck: a rounded angle, the waterway inside it
        z = steps(aft + 2, 125.2, 1.4)
        e = m.deck_(z, s)
        g = np.stack([e + [s * .02, -.35, 0], e + [s * .05, 0, 0], e + [s * .03, .09, 0], e + [-s * .10, .10, 0], e + [-s * .13, .02, 0]], 1)
        m.sheet_("hullgrey", g if s < 0 else g[::-1], True)
        m.tufts(e + [s * .05, -.02, 0], 150, .8, .024)
        m.tufts(lift(steps(fr(202), 118, 2), 12.6) + [s * .03, 0, 0], 26, .7, .024)
        # eyes of the hawse pipes, empty
        c, a, b, n = m.frame_at(lift, 114.5, 14.2, s > 0)
        t = np.linspace(0, TAU, 25)
        o = np.cos(t)[:, None] * a * .75 + np.sin(t)[:, None] * b * .95
        m.sheet_("hullgrey", np.stack([c + o * q + n * h for q, h in ((1.35, 0), (1.22, .16), (1.0, .18), (.86, .02), (.8, -.25))], 1), True)
        m.sheet_("hole", np.stack([c + o * .97 + n * .05, c + n * .05 + 0 * o], 1), True)
        m.tufts(c - b * 1.1 + n * .15 + np.linspace(-.7, .7, 5)[:, None] * a, 9, 1.5, .034)
    # the stem: a cast bar, open where the plates are torn
    v = np.concatenate([np.linspace(.3, .60, 7), np.linspace(.85, 1, 5)])
    p = np.stack([0 * v, float(m.top(1.)) * v, m.z(1., v) + .02], 1)
    m.line("hullgrey", p[:7], .16, 9)
    m.line("hullgrey", p[7:], .16, 9)


def decks(m):
    aft, R = fr(10.5), m.rng
    burnt = lambda p: np.clip(1.05 - np.minimum(np.hypot(p[:, 0], p[:, 2] - fr(183)) / 14, np.hypot(p[:, 0], p[:, 2] - fr(46)) / 11.5), 0, 1)
    eat = lambda p: np.clip(.24 + .52 * burnt(p) + .32 * wob(p, 6, 3) * (.4 + burnt(p)), 0, .97)
    holes = [(-3 + 0, 0, 0)][:0]
    f = lambda z, x: m.deck_(z, x / np.maximum(m.half(m.s_of(z), 1.), .4))
    # steel below, teak above it: where the planks are gone one sees the plates
    z, k = steps(aft + 1.5, 124.6, 1.5), np.linspace(-1, 1, 25)
    pits = lambda p: 4.42 - np.min([np.hypot(p[..., 0], p[..., 2] - fr(q)) for q in (192.55, 174.35, 64.35, 46.15)], 0)
    m.cut_sheet("iron", lambda z, k: m.deck_(z, k * .995, -.07), z, k, pits, worn=lambda p: np.clip(sm(aft + 5, aft + 1.5, p[:, 2]) * (.8 + .6 * wob(p, 4, 8)), 0, 1))
    z = steps(aft + 4, 119.5, 1.2)
    edge = lambda z: 1 - .85 / np.maximum(m.half(m.s_of(z), 1.), 1.2)
    P = lambda z, q: m.deck_(z, q * edge(z), .0)
    shots = [(-13.5, .62, .0)][:0]
    keep_holes = [(-11., 12.6, 3.0, 1.35), (105.5, -2.7, .32, 3.8), (74, 9.4, .5), (60.5, -8.2, .7), (50, 11.5, .45), (-64, 9.8, .6), (-80, -6.4, .55), (-88, 4.6, .4), (31, -14.2, .5), (87, 5.3, .35)]
    U, V = z, np.linspace(-1, 1, 23)
    G = P(U[:, None], V[None])
    q = G[..., [0, 2]]
    keep = np.ones((len(U) - 1, 22), bool)
    mid = (q[:-1, :-1] + q[1:, 1:]) / 2
    done = []
    for hz, hx, r, *w in keep_holes:                                                                  # on the deck the grid is fine enough: ragged holes are eaten into it
        done.append((hz, hx, r, w[0] if w else 1.))
    gone = lambda p: np.clip(np.max([1.30 - .62 * np.hypot((p[:, 2] - a) / (r * w), (p[:, 0] - b) / r) + .16 * wob(p, 1.7, 5) for a, b, r, w in done], 0), 0, 1)
    fine = lambda p: np.maximum(eat(p), gone(p))
    for a, b, r, w in done:                                                                           # a closely meshed patch around every hole
        i = np.abs(U[:-1] / 2 + U[1:] / 2 - a) < r * w * 1.5 + 1.
        j = np.abs(mid[..., 0] - b) < r * 1.5 + 1.
        keep &= ~(i[:, None] & j)
    hollow = pits(G) > 0
    hollow = hollow[:-1, :-1] | hollow[1:, :-1] | hollow[1:, 1:] | hollow[:-1, 1:]
    m.sheet_("planks", G[:, ::-1], False, (keep & ~hollow)[:, ::-1], worn=eat)
    for i, j in zip(*np.nonzero(hollow)):
        g = P(np.linspace(U[i], U[i + 1], 5)[:, None], np.linspace(V[j], V[j + 1], 5)[None])
        rest = pits((g[:-1, :-1] + g[1:, 1:]) / 2) <= 0
        if rest.any():
            m.sheet_("planks", g[:, ::-1], False, rest[:, ::-1], worn=eat)
    for i, j in zip(*np.nonzero(~keep & ~hollow)):
        n = 7
        g = P(np.linspace(U[i], U[i + 1], n)[:, None], np.linspace(V[j], V[j + 1], n)[None])
        m.sheet_("planks", g[:, ::-1], worn=fine)
    for a, b, r, w in done:                                                                           # the pit under it, plates curling down
        t = np.linspace(0, TAU, 27)
        jag = 1 + .2 * np.sin(3 * t + a) + .12 * np.sin(7 * t)
        y = m.y_deck(a)
        for q0, q1, d in ((1.35, .92, .5), (1.3, .7, 1.0)):
            k = np.linspace(0, 1, 4)
            rr = r * (q0 + (q1 - q0) * k)[None] * jag[:, None]
            m.sheet_("rust", np.stack([b + rr * np.cos(t)[:, None], y - .03 - d * min(r, 1.6) * k[None] ** 2 * jag[:, None], a + w * rr * np.sin(t)[:, None]], -1), True)
        m.sheet_("hole", np.stack([b + r * 1.5 * np.outer(np.cos(t), [1, 0]), np.full((27, 2), y - .5 - .7 * min(r, 2.)), a + w * r * 1.5 * np.outer(np.sin(t), [1, 0])], -1), True)
    # iron strip between planks and edge
    for s in (-1, 1):
        m.seam("iron", P(z, s) + [0, .05, 0], .03)
    for z, w, h in ((86.5, 9.5, 1.15), (80.6, 11.2, 1.0)):                                                # breakwaters, arrow shaped
        for s in (-1, 1):
            u = np.linspace(0, 1, 9)
            x = s * u * min(w, float(m.half(m.s_of(z), 1)) - 1.4)
            y = m.deck_(z + 4 - 5.2 * u, x / m.half(m.s_of(z + 4 - 5.2 * u), 1.))
            m.sheet_("hullgrey", np.stack([y, y + np.stack([0 * u, h * (1 - .25 * u), 0 * u - .25], 1)], 1), True)
            for q in y[1:-1:2]:
                m.bar("hullgrey", q + [0, h * .8, -.2], q + [0, .02, -1.0], .05, 4)
    at = lambda x, z: (x, m.y_deck(z) + .02, z)
    for s in (-1, 1):
        m.post("iron", at(s * 2.4, 103.2), [(.95, 0), (.95, .1), (.62, .18), (.55, .55), (.74, .75), (.78, .95), (.6, 1.08), (0, 1.12)], 22)     # capstans
        m.post("iron", at(s * 3.0, 98.0), [(.75, 0), (.72, .1), (.45, .2), (.42, .5), (.58, .75), (.5, .9), (0, .93)], 20)
        for z in (118, 109, 95, 78, 34, 8, -30, -62, -92, -103):
            w = float(m.half(m.s_of(z), 1.)) - .75
            m.bollards(at(s * w, z), 0.)
        for z in np.concatenate([np.arange(-100, -84, 5.), np.arange(82, 112, 6.5)]):
            m.cowl(at(s * R.uniform(3.4, 5.2), z + R.uniform(-1, 1)), R.uniform(.22, .36), R.uniform(.6, 1.0))
        for z in (91, 107, -90):
            m.hatch(at(s * R.uniform(1.6, 2.8), z), .6, .8, .32, R.random() < .4)
        z = steps(aft + 7, 121, 6)
        for a, b in zip(z, z[1:]):                                                                    # what stands of the railing
            if R.random() < .22:
                q = np.linspace(a, b, 3)
                m.rail("iron", m.deck_(q, s) - [s * .25, 0, 0], 1.05, 1.9, 3, .3)
            elif R.random() < .5:
                for c in np.linspace(a, b, 4)[:-1]:
                    p = m.deck_(c, s) - [s * .25, 0, 0]
                    m.bar("iron", p, p + [R.normal(0, .25), R.uniform(.15, .8), R.normal(0, .25)], .03, 4)
    m.hatch(at(0, 93), 1.0, 1.4, .45)
    # the break at the after end: decks and the bulkhead behind the steering room
    k = np.linspace(-1, 1, 21)
    for v, lay in ((1., 0), (.84, 1), (.68, 2), (.53, 3)):
        u = np.linspace(0, 1, 12)
        w = m.half(m.s_of(aft + 3.6 - 3.4 * u), v) * .97
        g = np.stack([k[:, None] * w[None], np.full((21, 12), 15. * v - .12) - (.35 + .35 * (lay % 2)) * u[None] ** 2 * (1 + .6 * wob(np.stack([k * 9, 0 * k + lay, 0 * k], 1), 6, lay))[:, None], np.repeat((aft + 3.6 - 3.4 * u)[None], 21, 0)], -1)
        g[..., 1] += u[None] * .5 * wob(g, 2.6, lay)
        m.sheet_("rust", g, True, worn=lambda p, l=lay: np.clip(sm(aft + 3.4, aft - .4, p[:, 2]) * (.95 + 1.1 * wob(p, 3, l + 20)) + .1, 0, 1))
        m.tufts(g[:, 7], 14, .8, .03)
    e = np.stack([np.repeat(k[:, None], 7, 1) * m.half(m.s_of(aft + 5.), np.linspace(.05, .98, 7))[None], np.repeat(np.linspace(.8, 14.6, 7)[None], 21, 0), np.full((21, 7), aft + 4.6)], -1)
    m.sheet_("rust", e, True, worn=m.eaten(12, .45, 5))
    m.sheet_("hole", e + [0, 0, 1.2], True)
    for _ in range(26):
        c = np.array([R.uniform(-10, 10), R.uniform(8.6, 14.6), aft + 3.5])
        d = np.array([R.normal(0, .5), R.normal(-.5, .5), -R.uniform(1, 4)])
        m.line("iron", np.stack([c, c + d * .5 + R.normal(0, .15, 3), c + d]), R.uniform(.03, .1), 6)


def pit(m, z, rise, shots=(), wreck=True):
    """A barbette without its turret: the armoured ring, the roller path inside it, the well going down into the ship."""
    R, y, r = m.rng, m.y_deck(z), 5.0
    ring = lambda q: lambda u, h: np.stack(np.broadcast_arrays(q * np.sin(u / q), h, z + q * np.cos(u / q)), -1)
    m.skin("hullgrey", ring(r), steps(0, TAU * r, .8), steps(y - .3, y + rise, .55), False, shots)
    t = np.linspace(0, TAU, 65)
    o = np.stack([np.sin(t), 0 * t, np.cos(t)], 1)
    c = np.array([0, y + rise, z])
    prof = [(r, 0), (r - .02, .03), (r - .34, .03), (r - .37, -.02), (r - .37, -.75), (r - .95, -.78), (r - .95, -.62), (r - 1.25, -.62), (r - 1.27, -1.0), (r - 1.3, -3.2 - rise)]
    g = np.stack([c + o * q + [0, h, 0] for q, h in prof], 1)
    m.sheet_("hullgrey", g[:, :6][::-1], True)
    m.sheet_("iron", g[:, 5:][::-1], True)
    m.sheet_("hole", np.stack([c + o * q - [0, 2.6 + rise, 0] for q in (3.8, 0)], 1), True)
    for a in np.arange(0, TAU, TAU / 24):                                                               # stiffeners of the well
        d = np.array([math.sin(a), 0, math.cos(a)])
        m.bar("rust", c + d * 3.7 - [0, 1.0, 0], c + d * 3.7 - [0, 2.6 + rise, 0], .07, 4)
        m.bar("iron", c + d * 4.2 - [0, .63, 0], c + d * 4.2 - [0, .55, 0], .10, 8)                       # rollers
    m.tufts((c + o * 5.02 - [0, .02, 0]), 60, 1.0, .034)
    m.tufts((c + o * 4.6 - [0, .1, 0]), 30, .7, .03)
    for a in np.arange(0, TAU, TAU / 8):                                                                # butts of the armour
        d = np.array([math.sin(a + .2), 0, math.cos(a + .2)])
        m.seam("iron", [c + d * 5.0 - [0, h, 0] for h in (0, rise)], .02)
    if wreck:
        for _ in range(16):
            a, q = R.uniform(0, TAU), R.uniform(0, 3.4)
            p = np.array([q * math.sin(a), y - 1.4 + R.uniform(0, .8), z + q * math.cos(a)])
            d = R.normal(size=3) * [1, .4, 1]
            m.line("iron", np.stack([p - d, p + R.normal(0, .15, 3), p + d * .9]), R.uniform(.04, .14), 6)


def gun15(m, x, z, yaw, up=.05, roofless=False, shots=()):
    """A twin turret of 150 mm on its low ring; yaw from ahead to port."""
    y = m.y_deck(z)
    m.post("hullgrey", (x, y, z), [(2.55, 0), (2.5, .1), (2.35, .12), (2.35, .75), (0, .76)], 40)
    with m.at(kit.move(x, y + .62, z) @ kit.turn(yaw, "Y")):
        base = [(-1.55, 2.75), (1.55, 2.75), (2.45, 1.0), (2.45, -2.2), (1.7, -3.05), (-1.7, -3.05), (-2.45, -2.2), (-2.45, 1.0)]
        mid = [(-1.45, 2.45), (1.45, 2.45), (2.40, .9), (2.40, -2.2), (1.66, -3.0), (-1.66, -3.0), (-2.40, -2.2), (-2.40, .9)]
        top = [(-1.05, .95), (1.05, .95), (1.62, .35), (1.72, -1.9), (1.2, -2.6), (-1.2, -2.6), (-1.72, -1.9), (-1.62, .35)]
        m.shell("hullgrey", [(0, base), (1.15, mid), (2.35, top)], None if roofless else "hullgrey")
        if roofless:                                                                                    # the fore part of the roof is left, one looks at the breeches
            m.sheet_("hullgrey", np.array([[(-1.6, 2.36, .3), (-1.05, 2.36, .95)], [(0, 2.36, .1), (0, 2.36, .95)], [(1.6, 2.36, .3), (1.05, 2.36, .95)]], float), True)
            m.box_("hole", (0, .5, -.9), (1.6, .45, 1.6))
            for s in (-1, 1):
                m.bar("iron", (s * .78, 1.25, .8), (s * .78, 1.05, -1.7), (.24, .34), 14)
                m.box_("iron", (s * .78, 1.02, -1.9), (.36, .38, .32))
                m.line("rust", [(s * 1.5, .8, -2.2), (s * 1.3, 2.0, -1.2), (s * 1.4, 2.3, -.4)], .05, 5)
        else:
            m.post("iron", (-.9, 2.35, -.5), [(.34, 0), (.34, .2), (.26, .28), (0, .29)], 14)
            m.box_("hullgrey", (.6, 2.38, -1.6), (.4, .04, .5))
        for s in (-1, 1):
            d = np.array([0, up + s * .015, 1.])
            m.box_("hole", (s * .78, 1.32, 2.0), (.30, .46, .16), kit.turn(-.38, "X"))
            m.barrel((s * .78, 1.25, 1.9), d, 6.4, .33, .15, .30)
            m.box_("hullgrey", (s * 2.55, 1.6, -1.2), (.24, .22, .42))                                   # ears of the range finder
            m.box_("hole", (s * 2.6, 1.6, -.77), (.14, .12, .01))
        e = np.array([(*q[:1], 0, q[1]) for q in base[2:7]], float)
        m.tufts(e + [0, .02, 0], 20, .5, .022)
    m.tufts(np.stack([x + 2.36 * np.cos(np.linspace(0, TAU, 20)), np.full(20, y + .6), z + 2.36 * np.sin(np.linspace(0, TAU, 20))], 1), 16, .45, .02)


def flak105(m, x, y, z, yaw, up=.5, gone=False):
    """An open twin mount of 105 mm: pedestal, cradle, shield. `gone`: the base plate is all there is."""
    m.post("hullgrey", (x, y, z), [(1.75, 0), (1.7, .16), (1.2, .2), (1.1, .45), (0, .46)], 28)
    if gone:
        return
    with m.at(kit.move(x, y + .45, z) @ kit.turn(yaw, "Y")):
        m.box_("hullgrey", (0, .08, -.3), (1.35, .08, 1.7))
        g = np.array([[(a, 0.1, 1.25 - .25 * abs(a)), (a, .9, 1.2 - .25 * abs(a)), (a, 1.75, .8 - .25 * abs(a))] for a in (-1.5, -.9, -.3, .3, .9, 1.5)])
        m.sheet_("hullgrey", g, True, worn=m.eaten(int(abs(z)) + 3, .42, 1.6))
        for s in (-1, 1):
            m.sheet_("hullgrey", np.array([[(s * 1.5, .1, .87), (s * 1.5, 1.7, .43)], [(s * 1.55, .1, -1.3), (s * 1.55, 1.2, -1.2)]], float), True)
            m.box_("iron", (s * .95, .75, -.2), (.09, .7, .5))
            m.bar("iron", (s * 1.2, .9, -.6), (s * 1.2, .9, -1.2), (.28, .28), 12)
            m.barrel((s * .34, 1.15, -.9), (0, math.sin(up), math.cos(up)), 6.6, .17, .085, .32)
        m.box_("iron", (0, 1.05, -.8), (.62, .26, .75), kit.turn(-up, "X"))


def flak37(m, x, y, z, yaw, up=.7):
    m.post("hullgrey", (x, y, z), [(.8, 0), (.75, .1), (.3, .2), (.26, .95), (0, .96)], 16)
    with m.at(kit.move(x, y + .95, z) @ kit.turn(yaw, "Y")):
        m.box_("iron", (0, .15, -.1), (.42, .2, .5), kit.turn(-up, "X"))
        for s in (-1, 1):
            m.barrel((s * .15, .2, .1), (0, math.sin(up), math.cos(up)), 2.9, .055, .026, .4)
        m.line("iron", [(.5, -.2, -.6), (.55, .5, -.7), (.2, .8, -.5)], .025, 5)


def tangle(m, box, y, count, long=(.6, 3.2), seed=0):
    """Collapsed steelwork on a deck: bent plates, frames, pipes, cables."""
    R = m.rng
    for _ in range(count):
        c = np.array([R.uniform(box[0], box[1]), y + R.uniform(0, .5), R.uniform(box[2], box[3])])
        a, L, kind = R.uniform(0, TAU), R.uniform(*long), R.random()
        d = np.array([math.cos(a), R.normal(.12, .22), math.sin(a)]) * L
        if kind < .38:
            u, v = np.meshgrid(np.linspace(-.5, .5, 8), np.linspace(-.5, .5, 6), indexing="ij")
            e = np.cross(d, [0, 1, 0]) / L
            g = c + u[..., None] * d + v[..., None] * e * L * R.uniform(.35, .8)
            g[..., 1] += .25 * L * (wob(g, 1.8 * L, a) * .5 + (u * R.uniform(-1.6, 1.6)) ** 2) + .1
            m.sheet_(("hullgrey", "rust")[R.random() < .45], g, True, worn=lambda P, c=c, L=L: np.clip(.18 + .75 * np.linalg.norm(P - c, axis=1) / L + .25 * wob(P, 1.1, a), 0, .95))
        elif kind < .7:
            s = np.linspace(-.5, .5, 6)[:, None]
            m.line("iron", c + s * d + np.cumsum(R.normal(0, .07 * L, (6, 3)) * [1, .5, 1], 0), R.uniform(.03, .11), 4)
        else:                                                                                           # a frame with its flange
            s = np.linspace(-.5, .5, 7)[:, None]
            p = c + s * d + np.cumsum(R.normal(0, .04 * L, (7, 3)), 0) * [1, .5, 1]
            m.sheet_("rust", np.stack([p, p + [0, .26, 0]], 1), True)
            m.sheet_("rust", np.stack([p + [-.07, .26, 0], p + [.07, .26, .03]], 1), True)


def tops(m):
    y, R = 15.02, m.rng
    A, B = y + 2.5, y + 5.0                                                                            # superstructure deck and lower bridge deck
    outline = [(-46.5, 4.2), (-44, 6.6), (-37, 8.4), (-30, 9.6), (-12, 10.4), (24, 10.4), (33, 9.0), (41, 6.8), (45.8, 4.4)]
    m.block(outline, y - .15, A, shots=62, side=1, size=(.14, .55), eave=1.7, worn=.30, seed=3, rail=.25)
    # after house, with the pedestal of the command post and the stub of the mainmast; the big hangar under it, holed
    m.block([(-42, 3.4), (-39, 5.0), (-28, 6.2), (-18.5, 6.2)], A, B, shots=30, side=1, size=(.18, .6), eave=.9, worn=.42, seed=5, doors=6)
    m.block([(-41, 2.4), (-38, 3.4), (-31, 3.4)], B, B + 2.4, shots=14, side=1, eave=.5, worn=.45, seed=6)
    m.post("hullgrey", (0, B + 2.4, -36), [(1.75, 0), (1.72, 1.7), (1.9, 1.75), (1.85, 1.95), (0, 2.0)], 30)           # the after conning tower
    for a in np.linspace(-2.2, 2.2, 7):
        m.box_("hole", (1.75 * math.sin(a), B + 3.7, -36 + 1.75 * math.cos(a)), (.30, .08, .03), kit.turn(a, "Y"))
    m.post("rust", (0, B, -24.5), [(.62, 0), (.6, 2.2), (.7, 2.9), (.5, 3.2)], 20)                                   # mainmast, broken off
    m.drips(np.stack([.6 * np.cos(np.arange(30)), np.full(30, B + 3.0), -24.5 + .6 * np.sin(np.arange(30))], 1), .9, .03)
    # catapult across the ship between funnel and hangar
    for s in (-1, 1):
        m.box_("iron", (0, A + .55, -14 + s * .85), (13.5, .10, .07))
        m.box_("iron", (0, A + .16, -14 + s * .85), (13.5, .05, .10))
    for x in np.arange(-13, 13.2, 1.45):
        if not (8 < x < 13.6):
            m.bar("iron", (x, A + .16, -14.85), (x + .7, A + .55, -14.85), .035, 4)
            m.bar("iron", (x, A + .16, -13.15), (x + .7, A + .55, -13.15), .035, 4)
            m.bar("iron", (x, A + .35, -14.85), (x, A + .35, -13.15), .045, 4)
    # where the funnel stood: the oval opening of the uptakes, plates torn upwards round it
    t = np.linspace(0, TAU, 49)
    jag = .35 + .5 * np.abs(np.sin(5 * t + 1) * np.sin(3.3 * t)) + .25 * R.random(49)
    jag[-1] = jag[0]
    p = np.stack([3.5 * np.sin(t), 0 * t, 5.0 * np.cos(t) + 2], 1)
    m.block([(-5.5, 5.6), (-3, 6.6), (9, 6.6), (11, 5.4)], A, A + 1.5, shots=16, side=1, eave=.3, worn=.35, seed=8, ports=0)
    q = A + 1.56
    m.sheet_("rust", np.stack([p + [0, q - .1, 0], p * [1.02, 1, 1] + [0, q, 0] + jag[:, None] * [0, .5, 0], p * [1.08, 1, 1.0] + [0, q, 0] + jag[:, None] * [0, 1., 0]], 1), True)
    m.sheet_("hole", np.stack([p * [.98, 1, 1] + [0, q + .02, 0], 0 * p + [0, q + .02, 2]], 1), True)
    for x in np.arange(-2.8, 3, 1.1):                                                                    # armour grating
        h = 5 * math.sqrt(1 - (x / 3.5) ** 2)
        m.bar("iron", (x, q + .08, 2 - h), (x, q + .02, 2 + h), .06, 5)
    # both forward hangars: floors and the stumps of their frames
    for s in (-1, 1):
        for z in np.arange(-9.5, 10, 1.6):
            h = R.uniform(.3, 2.6) * (.55 if s > 0 else 1)
            c = np.array([s * 9.4, A, z])
            m.line("rust", np.stack([c, c + [R.normal(0, .1), h * .5, 0], c + [s * R.uniform(-.8, .5) * h * .4, h, R.normal(0, .3)]]), .07, 5)
        g = np.stack(np.meshgrid(np.linspace(-10, 8, 25), np.linspace(0, 1.9, 6), indexing="ij"), -1)
        w = np.stack([np.full(g.shape[:2], s * 7.0), A + g[..., 1], g[..., 0]], -1)
        w[..., 0] += .5 * wob(w, 4, 5 + s) * g[..., 1]
        m.sheet_("hullgrey", w, True, worn=lambda P: np.clip(.25 + .33 * (P[:, 1] - A) + .5 * wob(P, 2.4, 9), 0, 1))
    # forward: two decks of the bridge, the armoured conning tower, the root of the tower mast
    m.block([(15, 6.2), (18, 7.2), (33, 6.9), (38.5, 5.4), (41, 3.6)], A, B, shots=36, side=1, size=(.16, .6), eave=1.1, worn=.40, seed=11, doors=6)
    m.block([(17, 3.6), (19, 4.6), (28, 4.6), (31, 3.6)], B, B + 2.5, shots=30, side=1, size=(.2, .7), eave=.6, worn=.62, seed=13, ports=2.2)
    r0 = 3.3                                                                                             # 350 mm of armour, riddled to port
    wall = lambda u, h: np.stack(np.broadcast_arrays(r0 * np.sin(u / r0) * .92, h, 35.6 + r0 * np.cos(u / r0)), -1)
    holes = [(R.uniform(.35, 3.0) * r0 if k < 25 else R.uniform(3.5, 6) * r0, R.uniform(B + .5, B + 3.0), R.uniform(.10, .24)) for k in range(29)]
    m.skin("hullgrey", wall, steps(0, TAU * r0, .42), steps(B, B + 3.35, .42), False, holes)
    t = np.linspace(0, TAU, 41)
    e = np.stack([.92 * np.sin(t), 0 * t, np.cos(t)], 1)
    c = np.array([0, B + 3.35, 35.6])
    m.sheet_("hullgrey", np.stack([c + e * q + [0, h, 0] for q, h in ((r0, 0), (r0 + .12, .02), (r0 + .12, .24), (r0 - .1, .32), (0, .42))], 1)[::-1], True)
    for a in np.linspace(-1.9, 1.9, 9):                                                                  # sighting slits
        m.box_("hole", (.92 * (r0 + .02) * math.sin(a), B + 2.55, 35.6 + (r0 + .02) * math.cos(a)), (.34, .07, .03), kit.turn(a, "Y"))
    m.box_("hole", (.92 * r0 * math.sin(2.35), B + 1.1, 35.6 + r0 * math.cos(2.35)), (.42, .95, .06), kit.turn(2.35, "Y"))          # the missing door
    m.post("rust", (0, B + 3.7, 34.6), [(1.5, 0), (1.45, .55), (1.1, .6), (1.05, .35), (0, .3)], 26)                          # seat of the range finder
    m.tufts(c + e * (r0 + .12), 34, .9, .032)
    p = [(17.6, 2.2), (19.5, 2.9), (24.5, 2.9), (26.5, 2.0)]                                                # stump of the tower mast: walls torn off at different heights
    m.block(p, B + 2.5, B + 4.4, shots=12, side=1, eave=0, worn=.75, seed=17, doors=0, roof="rust")
    for _ in range(26):
        a = R.uniform(0, TAU)
        c0 = np.array([2.9 * math.sin(a), B + 4.2, 22 + 4 * math.cos(a)])
        m.line("rust", np.stack([c0, c0 + [R.normal(0, .3), R.uniform(.3, .9), R.normal(0, .3)], c0 + [R.normal(0, .9), R.uniform(.5, 1.9), R.normal(0, .9)]]), R.uniform(.04, .1), 5)
    tangle(m, (-3.2, 3.2, 15.5, 29), B + 2.6, 46)
    tangle(m, (-6, 6, 12, 36), B + .1, 40)
    tangle(m, (3, 10, -10, 12), A + .1, 70)
    tangle(m, (-10, -5, -10, 12), A + .1, 44)
    tangle(m, (-6, 6, -4, 9), A + 1.7, 26)
    tangle(m, (-5, 6, -40, -19), B + .1, 46)
    tangle(m, (4, 10, -40, -16), A + .1, 34)
    # guns: 150 mm, 105 mm, 37 mm
    gun15(m, 14.0, 27, 2.45, .10, roofless=True)
    gun15(m, -14.0, 27, -.5, .06)
    gun15(m, 14.4, 3, 1.35, .12)
    gun15(m, -14.4, 3, -1.45, .05)
    gun15(m, 14.0, -20, .04, .03)
    gun15(m, -14.0, -20, -2.2, .08)
    for x, z, w, u, g in ((11, 15.5, 1.2, .5, 1), (-11, 15.5, -1.0, .7, 0), (11, -7, 1.0, .3, 1), (-11, 9, -1.2, .4, 0), (10.4, -31, 1.9, .35, 0), (-10.4, -31, -1.8, .6, 0), (8.8, -40, 2.4, .2, 0), (-8.8, -40, -2.2, .5, 0)):
        flak105(m, x * .93, A + .05, z, w, u, bool(g))
    for x, y_, z, w in ((5.8, B, 30, .9), (-5.8, B, 30, -.8), (5.2, B, -30, 1.8), (-5.2, B, -30, -2.0), (-6.2, B, -21, -1.2)):
        flak37(m, x, y_ + .05, z, w)
    # cranes: starboard lies over the side, port on the barbette of Caesar
    def crane(a, b, w=.75):
        a, b = np.array(a, float), np.array(b, float)
        d = b - a
        L = np.linalg.norm(d); d /= L
        x = np.cross(d, [0, 1, 0]); x /= np.linalg.norm(x)
        h = np.cross(x, d)
        n = int(L / 1.1)
        rows = [[a + d * L * i / n + x * sx * w / 2 * (1 - .55 * i / n) + h * sy * w / 2 * (1 - .4 * i / n) for i in range(n + 1)] for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for r in rows:
            m.line("rust", r, .06, 5)
        for i in range(n):
            for j in range(4):
                m.bar("rust", rows[j][i], rows[(j + 1) % 4][i + 1], .032, 4)
        m.drips(np.array(rows[0] + rows[1]), .7, .03)
    crane((9.5, 16.2, -46), (-5.2, 19.6, -60.5))
    crane((-9, A + .3, 6), (-17.4, 15.4, -5.5))
    m.post("hullgrey", (-9, A, 7), [(1.1, 0), (1.0, 1.5), (.7, 2.4), (0, 2.45)], 22)


def build():
    m = Yard("bismarck").lines(250.5, 36, 15., sheer=(1.1, 3.6), stem=.030, counter=.03, fore=(.93, .60), aft=(.85, .42), bilge=.20)
    m.hang = .15
    hull(m)
    decks(m)
    tops(m)
    R = m.rng
    hits = [(5 * a, m.y_deck(fr(46.15)) + h, r, 1.2) for a, h, r in ((1.0, .45, .30), (1.6, .75, .26), (2.3, .4, .32))]
    pit(m, fr(192.55), .95)
    pit(m, fr(174.35), 3.3, [(R.uniform(3, 14), m.y_deck(fr(174)) + R.uniform(.8, 2.5), R.uniform(.25, .4)) for _ in range(5)])
    pit(m, fr(64.35), 3.2, [(5 * 1.2, 17., .34), (5 * 4.6, 16.4, .28)])
    pit(m, fr(46.15), 1.15, hits)
    top = lambda p: sm(17.3, 21, p[:, 1]) * sm(48, 44, np.abs(p[:, 2]))
    m.bend(lambda p: p + np.stack([.10 * wob(p, 24, 3) + top(p) * .24 * wob(p, 7, 2), .05 * wob(p, 17, 6) - top(p) * .16 * (1 + wob(p, 6, 8)), top(p) * .18 * wob(p, 6, 4)], 1))
    wrecks.lay(m, 2.2, 8.5)
    m.mound(-108, 128, .75, 9)
    for foot in getattr(m, "foot", ()):
        m.crumbs(450, foot, 1.2)
    m.spill(120, (-36, 36, -122, 120), ("hullgrey", "rust", "iron"), 2.4)
    return m.done()
