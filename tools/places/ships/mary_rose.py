"""The Mary Rose at 11 m in the Solent as the divers had laid her open by 1982, before she was raised: the starboard half of the hull.

Numbers: keel 32 m, 12 m across, seven gunports to a side on the main deck, four levels parted by three decks (en.wikipedia.org). State: heeled 60 degrees to
starboard, a little down by the bow; the port side fallen and eaten by shipworm and currents, the starboard side whole in the clay up to a few planks of the upper
deck; scour pits on both sides. What lies on the decks, the sizes of beams and knees and the spoil round the pit are drawn.
"""
import math

import numpy as np

from vasa import port
from wooden import TAU, Wood, kit, sm, steps, wob, wrecks

kit.MATERIALS["brick"] = (wrecks.METAL, (.21, .085, .05))
S = -1                     # starboard


def build():
    D = 8.6
    m = Wood("mary-rose").lines(38, 12, D, sheer=(1.8, 1.2), stem=.13, counter=.05, fore=(.50, .24), aft=(.56, .20), bilge=.44)
    R = m.rng
    edge = lambda p: np.clip(sm(D * .80, D * 1.14, p[:, 1]) * .75 + .55 * wob(p, 3.6, 4) * sm(D * .7, D, p[:, 1]) + sm(15.2, 18.6, p[:, 2]) * (.9 + .5 * wob(p, 2.4, 6)) + sm(-17.4, -19.2, p[:, 2]) * .5, 0, 1)
    m.planked(.30, 7., .45, colours=("timberdark", "timber", "timber", "timbergrey"), gone=edge, sides=(S,), z=(-.985, .97))
    v = np.linspace(.02, 1, 25)
    # inside: ribs shoulder to shoulder, ceiling planks and stringers over them
    for s in np.arange(-.95, .86, .0265):
        end = np.clip(.93 + .10 * math.sin(s * 23) + R.normal(0, .05), .6, 1.02) * (1 if s < .7 else .85)
        k = v[v < end]
        o = m.at_(s, k, S)
        i = o + np.stack([0 * k - S * .34, 0 * k + .05, 0 * k], 1)
        i[:, 0] = np.where(i[:, 0] * S < .12, S * .12, i[:, 0])
        for h, q in ((-.13, i), (.13, i)):
            g = np.stack([o + [0, 0, h], q + [0, 0, h]], 1)
            m.sheet_("timberdark", g, True)
        m.sheet_("timber", np.stack([i + [0, 0, -.13], i + [0, 0, .13]], 1), True)
    n = 26
    s = np.linspace(-.93, .82, 74)
    for j in range(n):
        a = .06 + .80 * j / n
        if j % 4 == 3 or .60 < a < .70:
            continue
        g = m.at_(s[:, None], np.array([a, a + .004, a + .026, a + .030])[None], S) + [-S * .40, .05, 0]
        g[..., 0] = np.where(g[..., 0] * S < .2, S * .2, g[..., 0])
        m.sheet_("timber" if j % 3 else "timberpale", g, True, worn=lambda p, j=j: np.clip(.12 + .5 * wob(p, 5, j) + sm(9, 15, p[:, 2]) * .4, 0, 1))
    m.box_("timberdark", (0, -.12, -1.5), (.24, .30, 16))                                                  # keel, keelson, mast step
    m.box_("timber", (S * .02, .42, -2), (.20, .20, 13.5))
    m.box_("timber", (S * .1, .78, .8), (.42, .22, 1.5))
    # three decks: beams from the side to where they broke, hanging knees, half beams, planks
    for level, y0, out in (("orlop", 2.75, 3.6), ("main", 4.95, 4.4), ("upper", 7.05, 2.7)):
        rise = lambda z, y0=y0: y0 + .9 * (np.asarray(z) / 19) ** 2
        side = lambda z, y0=y0: S * (float(m.half(m.s_of(z), min(1, rise(z) / float(m.top(m.s_of(z)))))) - .42)
        for z in np.arange(-15.4, 12.5, 2.35 if level != "upper" else 1.9):
            x0, h = side(z), float(rise(z))
            if abs(x0) < 1.5:
                continue
            x1 = x0 - S * min(out * R.uniform(.7, 1.15), abs(x0) + 1.2)
            m.box_("timber", ((x0 + x1) / 2, h - .19, z), (abs(x1 - x0) / 2, .17, .19), kit.turn(R.normal(0, .015), "Z"))
            with m.at(kit.move(x0, h - .36, z + .3)):                                                  # the knee
                q = np.linspace(0, 1, 8)
                c = np.stack([-S * (.12 + 1.1 * q ** 1.6), -1.15 * (1 - q) ** 1.7, 0 * q], 1)
                m.line("timberdark", c, .115, 7)
            m.bar("timber", ((x0 + x1) / 2, h - .1, z + 1.2), ((x0 + x1) / 2, h - .1, z + 2.1), (.09, .08), 5)
        z = np.arange(-15.4, 12.2, .55)
        w = np.array([side(q) for q in z])
        for i in range(int(out / .30)):
            x = w - S * (.18 + .30 * i)
            for a, b in ((0, 9), (9, 19), (19, 30), (30, 41), (41, len(z))):
                if R.random() < 1.02 - .11 * i * (1.5 if level == "upper" else 1):
                    k = slice(a + int(R.integers(0, 3)), b)
                    if len(z[k]) < 3:
                        continue
                    o = R.normal(0, .008)
                    g = np.stack([np.stack([x[k] - S * e, rise(z[k]) + .05 + o + d, z[k]], 1) for e, d in ((.0, -.05), (.008, 0), (.27, 0), (.278, -.05))], 1)
                    m.sheet_("planks", g if S > 0 else g[::-1], True, worn=lambda p, i=i: np.clip(.05 + .035 * i + .4 * wob(p, 2.6, i), 0, .9))
        for z1 in np.arange(-14, 11, 4.7):                                                              # pillars
            x = side(z1) - S * out * .66
            m.bar("timber", (x, float(rise(z1)) - 2.0, z1), (x + R.normal(0, .05), float(rise(z1)) - .35, z1), .11, 9)
        if level != "orlop":                                                                            # cabins of upright boards along the side
            for a in ((-9.5, -6.6), (5.2, 7.6)) if level == "main" else ():
                x = side(sum(a) / 2) - S * 1.9
                for q in np.arange(a[0], a[1], .24):
                    if R.random() < .85:
                        m.box_("timberpale", (x + R.normal(0, .01), float(rise(q)) + R.uniform(.55, .95), q), (.022, .78, .112))
        # guns on their carriages, chests, casks, coils
        if level == "main":
            for i, q in enumerate((-13, -10.9, -4.6, -1.4, 1.8, 9.6)):
                x = side(q) - S * 1.7
                h = float(rise(q)) + .55
                mat = "bronze" if i % 2 == 0 else "iron"
                g = np.array([(-S * 1.5, .20), (-S * 1.35, .21), (0, .17), (S * 1.1, .13), (S * 1.55, .125), (S * 1.6, .16), (S * 1.68, .16), (S * 1.68, .075)])
                t = np.linspace(0, TAU, 17)
                m.sheet_(mat, np.stack([np.stack([0 * t + x + d, h + r * np.cos(t), q + r * np.sin(t)], 1) for d, r in g], 1), True)
                m.box_("timberdark", (x - S * .3, h - .30, q), (1.15, .12, .26))
                for d in (-.7, .6):
                    for e in (-1, 1):
                        m.bar("timberdark", (x + S * d, h - .38, q + e * .30), (x + S * d, h - .38, q + e * .42), .20, 14)
        for _ in range({"orlop": 26, "main": 14, "upper": 5}[level]):
            q = R.uniform(-14, 10)
            x = side(q) - S * R.uniform(.5, 1.6)
            h = float(rise(q)) + .06
            k = R.random()
            if k < .4:
                m.box_("timberpale", (x, h + .22, q), (.24, .20, R.uniform(.35, .75)), kit.turn(R.normal(0, .15), "Y"))
            elif k < .75:
                L, r = R.uniform(.35, .5), R.uniform(.24, .34)
                t = np.linspace(0, TAU, 19)
                m.sheet_("timber", np.stack([np.stack([x + r * e * np.cos(t), h + r + r * e * np.sin(t), q + 0 * t + L * d], 1) for d, e in ((-1, 0), (-1, .78), (-.6, .93), (0, 1), (.6, .93), (1, .78), (1, 0))], 1), True)
                for d in (-.75, -.35, .35, .75):
                    m.line("timberdark", np.stack([x + r * (1.03 - .1 * abs(d)) * np.cos(t), h + r + r * (1.03 - .1 * abs(d)) * np.sin(t), 0 * t + q + L * d], 1), .014, 4)
            else:
                t = np.linspace(0, TAU * 5, 70)
                r = .24 + .05 * t / TAU
                m.line("rope", np.stack([x + r * np.cos(t), h + .05 + .012 * np.sin(3 * t), q + r * np.sin(t)], 1), .032, 5)
    for i in range(7):                                                                                  # ports of the main deck, lids hanging outside in the clay
        a = -.66 + .20 * i
        c = m.at_(np.array(a), .69, S)
        m.box_("hole", c - [S * .43, -.05, 0], (.05, .36, .36))
        for e in (-1, 1):
            m.box_("timberdark", c - [S * .46, -.05, e * .42], (.06, .46, .06))
            m.box_("timberdark", c - [S * .46, -.05 - e * .42, 0], (.06, .06, .46))
    # the great sternpost, and the brick oven's heap in the hold
    m.bar("timberdark", (0, -.1, -17.6), (0, 7.6, -19.0), (.24, .3), 8)
    for _ in range(150):
        m.box_("brick", (S * R.uniform(.5, 2.6), 1.1 + R.uniform(0, .7), 3.4 + R.normal(0, .8)), (.11, .032, .055), kit.turn(R.uniform(0, 3), "Y") @ kit.turn(R.normal(0, .5), "X"))
    m.bend(lambda p: p + np.stack([.07 * wob(p, 9, 3), .07 * wob(p, 8, 5), .03 * wob(p, 6, 8)], 1))
    wrecks.lay(m, 60, 1.5, 1.2)
    m.grown = []
    # the pit and the spoil round it
    P = np.concatenate([m.flat(p) for p, _ in m.parts.values()])
    x0, x1 = P[:, 0].min(), P[:, 0].max()
    a, u = np.linspace(0, TAU, 90), np.linspace(0, 1, 17)
    e = lambda q: np.sign(q) * np.abs(q) ** .7
    c, rx, rz = (x0 + x1) / 2, (x1 - x0) / 2 - .5, 19.6
    g = np.stack([c + (rx + 6.5 * u[:, None]) * e(np.cos(a)), 2.1 * np.sin(u[:, None] ** .75 * math.pi) * (1 + .35 * wob(np.stack([9 * np.cos(a), 0 * a, 9 * np.sin(a)], 1), 11, 3)) - .06, (rz + 6.5 * u[:, None]) * e(np.sin(a))], -1)
    g[..., 1] += .10 * wob(g, 2.2, 5) * np.sin(u[:, None] * math.pi)
    m.sheet_("mud", g[:, ::-1], True)
    m.spill(30, (x0 - 5, x1 + 5, -22, 22), ("timber",), .7)
    return m.done()
