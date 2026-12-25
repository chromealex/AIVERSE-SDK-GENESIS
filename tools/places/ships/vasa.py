"""The Swedish warship Vasa as she lay at 32 m in Stockholm harbour from 1628 until she was raised in 1961.

Numbers: 47.5 m between the perpendiculars, 61 m with the beakhead, 11.7 m across, 4.8 m of draught, two tiers of gunports (en.wikipedia.org). State
(en.wikipedia.org; vasamuseet.se; abc.se/~pa/publ/vasa.htm): upright, buried to her old waterline in clay; one lower mast still standing, the mainmast
beside her; the high sterncastle fallen into the mud with its carvings, most planks of the upper deck taken by the divers of 1663, stones of the
blasting ashore lying on her; no shipworm in the brackish water, only the outer centimetre of the oak gone. Which mast stands, the lie of what has fallen and
the shapes of the carvings are drawn.
"""
import math

import numpy as np

from wooden import TAU, Wood, kit, sm, steps, wob, wrecks

DRAUGHT = 4.8


def port(m, s, v, side, w=.42, h=.40, lid=True, open_=1.9):
    """A gunport: its frame, the dark behind it, the lid on two straps raised over it or gone."""
    c = m.at_(np.array(s), v, side)
    a = m.at_(np.array(s + .01), v, side) - m.at_(np.array(s - .01), v, side)
    a /= np.linalg.norm(a)
    b = m.at_(np.array(s), v + .03, side) - m.at_(np.array(s), v - .03, side)
    b /= np.linalg.norm(b)
    n = np.cross(a, b)
    n *= side * np.sign(n[0] * side) * side
    q = lambda x, y, d: c + a * x + b * y + n * d
    m.sheet_("hole", np.array([[q(x * w, y * h, .055) for y in (-1, 1)] for x in (-1, 1)]), True)
    for x0, y0, x1, y1 in ((-w, -h, w, -h), (-w, h, w, h), (-w, -h, -w, h), (w, -h, w, h)):
        m.bar("timberdark", q(x0 * 1.1, y0 * 1.1, .05), q(x1 * 1.1, y1 * 1.1, .05), (.07, .07), 4)
    if lid:
        d = b * math.cos(open_) * -1 + n * math.sin(open_)
        g = np.array([[q(x * w * 1.05, h * 1.15, .09) + d * k * h * 2 for k in np.linspace(0, 1, 5)] for x in np.linspace(-1, 1, 7)])
        g += .012 * m.rng.normal(0, 1, (7, 5, 1)) * n
        e = np.cross(a, d)
        m.sheet_("timber", g, True)
        m.sheet_("timbergrey", g + e * .06, True)
        for x in (-.6, .6):
            m.bar("iron", q(x * w, h * 1.15, .10) + e * .08, q(x * w, h * 1.15, .10) + d * h * 1.7 + e * .08, (.035, .015), 4)


def carving(m, at, high, kind):
    """A figure of the stern, worn: a turned body, a head, a scroll at its foot."""
    R = m.rng
    with m.at(kit.move(at) @ kit.turn(R.uniform(0, TAU), "Y") @ kit.turn(R.normal(1.35, .15), "X")):
        prof = [(.02, 0), (.12, .02), (.15, .12), (.10, .26), (.13, .42), (.17, .58), (.15, .70), (.06, .76), (.075, .82), (.09, .90), (.06, .98), (0, 1.)]
        t = np.linspace(0, TAU, 15)
        g = np.stack([np.stack([r * high * np.cos(t) * (1 + .18 * np.sin(3 * t + h * 9)), 0 * t + h * high, r * high * .75 * np.sin(t)], 1) for r, h in prof], 1)
        m.sheet_("timbergrey" if kind else "timber", g + .02 * high * wob(g, .3 * high, kind)[..., None], True)


def build():
    D = 9.6
    m = Wood("vasa").lines(50, 11.7, D, sheer=(3.6, 1.3), stem=.12, counter=.03, fore=(.52, .22), aft=(.66, .22), bilge=.36)
    R = m.rng
    y = lambda z: float(m.top(m.s_of(z)))
    m.planked(.34, 8., .5, low=.34, colours=("timberdark", "timber", "timber", "timbergrey"), gone=lambda p: np.clip(sm(7.6, 12.6, p[:, 1]) * (.28 + .75 * wob(p, 4.2, 7) + .45 * wob(p, 1.6, 3)) * sm(-13, -21, p[:, 2]) * 1.2, 0, 1))
    for s in (-1, 1):                                                                                    # wales: five heavy belts
        for v, r in ((.56, .17), (.66, .16), (.79, .15), (.90, .13), (.995, .15)):
            q = np.linspace(-.985, .985, 70)
            m.line("timberdark", m.at_(q, v + .012 * q ** 2, s) + [s * .07, 0, 0], r, 8)
        for i in range(12):
            port(m, -.80 + .138 * i, .73 + .02 * (i / 6 - 1) ** 2, s, .43, .40, R.random() < .72, R.uniform(1.5, 2.2))
        for i in range(11):
            port(m, -.74 + .138 * i, .93, s, .38, .34, R.random() < .55, R.uniform(1.4, 2.3))
        q = np.linspace(-.9, .93, 74)                                                                  # timber heads where the bulwark was
        for u in q:
            if R.random() < .8:
                p = m.at_(np.array(u), 1., s)
                h = R.uniform(.25, 1.35) * (1.4 if u < -.5 else 1)
                m.bar("timbergrey", p - [s * .18, .3, 0], p + [-s * .16 + R.normal(0, .06), h, R.normal(0, .05)], (.12, .09), 5)
        for a, b in ((-.62, -.40), (-.1, .14), (.3, .52), (.7, .88)):                                     # lengths of its planking left
            u = np.linspace(a, b, 14)
            for h in (.25, .56):
                e = m.at_(u, 1., s)
                g = np.stack([e + [s * .02, h, 0], e + [s * .05, h + .01, 0], e + [s * .05, h + .27, 0], e + [s * .02, h + .28, 0]], 1)
                m.sheet_("timbergrey", g if s < 0 else g[::-1], True, worn=m.eaten(int(a * 50 + h * 9) % 17, .3, 2))
    # the upper deck: beams and carlings bare, a few planks; the gundeck under it in silt
    for z in np.arange(-21, 20.5, 1.32):
        w = float(m.half(m.s_of(z), 1.)) - .12
        if w > .5:
            x = np.linspace(-w, w, 9)
            c = np.stack([x, y(z) - .22 + .16 * (1 - (x / w) ** 2), 0 * x + z], 1)
            if R.random() < .9:
                for p, q in zip(c, c[1:]):
                    m.box_("timber", (p + q) / 2, (np.linalg.norm(q - p) / 2, .14, .15), kit.turn(math.atan2(q[1] - p[1], q[0] - p[0]), "Z"))
    for x in (-3.1, -1.2, 1.2, 3.1):
        z = np.arange(-19, 17, 1.32)
        k = np.abs(x) < m.half(m.s_of(z), 1.) - .3
        m.line("timber", np.stack([0 * z + x, m.top(m.s_of(z)) - .14, z], 1)[k], .12, 4)
    for _ in range(46):
        z, L = R.uniform(-19, 14), R.uniform(2, 6.5)
        w = float(min(m.half(m.s_of(z), 1.), m.half(m.s_of(z + L), 1.))) - .4
        if w > .6:
            x = R.uniform(-w, w)
            m.box_("planks", (x, (y(z) + y(z + L)) / 2 + .06 + .14 * (1 - (x / w) ** 2), z + L / 2), (.16, .035, L / 2), kit.turn(-math.atan2(y(z + L) - y(z), L), "X") @ kit.turn(R.normal(0, .02), "Y"))
    z = steps(-23.5, 20.5, 1.)
    x = np.linspace(-1, 1, 25)
    g = np.stack([x[None] * (m.half(m.s_of(z), .8) - .1)[:, None], np.repeat((m.top(m.s_of(z)) - 1.9)[:, None], 25, 1), np.repeat(z[:, None], 25, 1)], -1)
    g[..., 1] += .28 * wob(g, 4.5, 3) + .12 * wob(g, 1.4, 5) + .5 * np.abs(x[None]) ** 4
    m.sheet_("mud", g[:, ::-1], True)
    for _ in range(150):                                                                                # stones from the shore
        z = R.uniform(-21, 12)
        w = float(m.half(m.s_of(z), .9)) - .5
        if w > .5:
            r, x = R.uniform(.10, .42), R.uniform(-w, w)
            t, p = np.linspace(0, TAU, 9), np.linspace(-1.5, 1.5, 6)
            q = np.stack([np.cos(p)[:, None] * np.cos(t), .7 * np.repeat(np.sin(p)[:, None], 9, 1), np.cos(p)[:, None] * np.sin(t)], -1)
            q *= 1 + .16 * wob(q * r, r * 1.8, r * 90)[..., None]
            m.sheet_("mud", q * r + [x, y(z) - (1.75 if R.random() < .8 else .0) + r * .3, z], True)
    # the stern: flat, its lower part whole with two ports, above it frames sticking up
    face = m.transom(low=.36, up=.1, m="timber")
    top = y(-24.5)
    for x in (-1.5, 1.5):
        c = face(np.float64(x), np.float64(top * .76))
        m.box_("hole", c - [0, 0, .06], (.42, .40, .03))
        for q in (-1, 1):
            m.box_("timberdark", c + [q * .48, 0, -.07], (.06, .52, .05))
            m.box_("timberdark", c + [0, q * .46, -.07], (.52, .06, .05))
    for h in (.60, .70, .86, .97):
        u = np.linspace(-1, 1, 15) * float(m.half(-.99, h))
        m.line("timberdark", face(u, 0 * u + top * h) - [0, 0, .06], .12, 7)
    for x in np.linspace(-3.4, 3.4, 9):
        if R.random() < .85:
            c = face(np.float64(x), np.float64(top))
            m.bar("timber", c - [0, .5, -.1], c + [R.normal(0, .2), R.uniform(.8, 3.4), R.normal(.1, .3)], (.16, .13), 6)
    m.slab("timber", [(-24.7, 9.6), (-24.7, 2), (-26.2, 2), (-25.6, 9.6)], .22)                             # the rudder
    # the stem and what the beakhead has left
    v = np.linspace(.2, 1.06, 12)
    p = np.stack([0 * v, float(m.top(1.)) * v, m.z(1., np.minimum(v, 1)) + .1], 1)
    m.line("timberdark", p, .24, 8)
    a = p[-3]
    for s in (-1, 1):
        for h, L in ((0, 6.2), (.9, 5.2)):
            u = np.linspace(0, 1, 9)
            m.line("timber", np.stack([s * (1.1 * (1 - u) + .15), a[1] + h - 1.4 + .9 * u ** 2, a[2] - .8 + L * u], 1), .11, 6)
    m.slab("timberdark", [(a[2] - .3, a[1] - 3.2), (a[2] + 5.4, a[1] - .9), (a[2] + 5.6, a[1] - .4), (a[2] - .3, a[1] - 1.2)], .16)
    for x in np.arange(-3.6, 3.61, .30):                                                                  # the bulkhead abaft the beakhead, with its two doors
        z = 21.6 - .10 * x * x
        if abs(abs(x) - 1.8) > .3:
            m.box_("timber", (x, y(20.5) - .8 + R.normal(0, .05), z), (.146, 2.0 + R.uniform(-.2, .3), .045))
        else:
            m.box_("hole", (x, y(20.5) - 1.0, z - .1), (.16, 1.7, .02))
    for h in (-2.4, .7):
        x = np.linspace(-3.7, 3.7, 13)
        m.line("timberdark", np.stack([x, 0 * x + y(20.5) + h, 21.7 - .10 * x * x], 1), .13, 6)
    # masts: the lower foremast stands, stumps of the others, the mainmast on the clay beside her
    m.spar((0, y(13.5) - 2, 13.5), (.3, y(13.5) + 13.5, 12.6), .37, .28, "timber", bands=(.25, .4, .55, .7))
    c = np.array([.3, y(13.5) + 13.5, 12.6])
    m.box_("timberdark", c - [0, 1.2, 0], (.50, .55, .18))
    for x in (-.8, .8):
        m.box_("timber", c + [x * .9, -.6, 0], (.09, .10, 1.2))
    m.spar((0, y(-1.5) - 2, -1.5), (.1, y(-1.5) + 1.6, -1.6), .42, .40, "timber", bands=(.8,))
    m.spar((0, y(-15) - 2, -15), (-.1, y(-15) + 2.6, -15.2), .26, .24, "timber")
    m.spar((0, y(19) + .2, 18.5), (.1, y(19) + 4.6, 27.5), .34, .27, "timber", bands=(.3, .6))
    m.post("timber", (0, y(5) - .1, 5.4), [(.5, 0), (.48, .2), (.32, .3), (.30, 1.0), (.46, 1.1), (.44, 1.35), (0, 1.4)], 20)                    # the capstan
    for z, w, l in ((8.6, .9, .9), (2.2, .9, 1.1), (-7.5, .8, .9)):
        m.grating(0, y(z) + .06, z, w, l, .3)
    for z in (13.5, -1.5):                                                                             # channels with the deadeyes of the shrouds
        for s in (-1, 1):
            e = m.at_(m.s_of(np.linspace(z - 3.2, z + .4, 7)), .99, s)
            m.box_("timberdark", e.mean(0) + [s * .32, 0, 0], (.34, .07, 2.1))
            for p in e:
                m.bar("iron", p + [s * .6, 0, 0], p + [s * .08, -1.5, 0], .03, 5)
                m.post("timber", p + [s * .6, .08, 0], [(0, 0), (.13, .04), (.15, .14), (.12, .24), (0, .27)], 11)
    m.bend(lambda p: p + np.stack([.06 * wob(p, 10, 3), .05 * wob(p, 9, 5), .03 * wob(p, 7, 8)], 1))
    wrecks.lay(m, -3, DRAUGHT, .6)
    # the clay heaped against her sides
    z, u = np.linspace(-29, 28, 80), np.linspace(0, 1, 13)
    for s in (-1, 1):
        w = np.where(np.abs(z) < 25, m.half(m.s_of(np.clip(z, -24.6, 24.6)), .5), 0) - .15
        g = np.stack([s * (np.maximum(w, .1) + 6.5 * u[:, None]), 1.0 * (1 - u[:, None]) ** 2 * sm(30, 23, np.abs(z)) * (1 + .5 * wob(np.stack([z, 0 * z + s, 0 * z], 1), 9, 4)) - .05 + 0 * z, z + 0 * u[:, None]], -1)
        g[..., 1] += .07 * wob(g, 2.3, 5) * (1 - u[:, None])
        m.sheet_("mud", g if s > 0 else g[::-1], True)
    m.spar((8.4, .3, 12), (11.6, .35, -14), .42, .28, "timber", bands=(.1, .3, .5, .7, .9))
    # the sterncastle in the clay behind her: frames, planks, carvings
    for _ in range(90):
        c = np.array([R.normal(0, 5), R.uniform(0, .35), -29.5 + R.normal(0, 3)])
        d = np.array([R.normal(0, 1), R.normal(.05, .16), R.normal(0, 1)])
        d /= np.linalg.norm(d)
        L = R.uniform(.7, 3.6)
        if c[2] < -26.5 or abs(c[0]) > 6:
            m.box_("timber" if R.random() < .6 else "timbergrey", c, (L / 2, R.uniform(.03, .13), R.uniform(.10, .17)), kit.turn(-math.atan2(d[2], d[0]), "Y") @ kit.turn(d[1], "Z"))
    for i in range(26):
        carving(m, (R.normal(0, 4.4), .12, -30 + R.normal(0, 2.4)), R.uniform(.5, 1.7), i % 2)
    for s in (-1, 1):
        m.anchor((s * 8.6, .2, 17), s * .7, 3.6, 1.35)
    m.spill(26, (-13, 13, -30, 28), ("timber",), 1.1)
    m.hang = 0
    m.grown = []
    return m.done()
