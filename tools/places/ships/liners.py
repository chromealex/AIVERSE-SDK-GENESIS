"""Passenger ships: hull, houses one upon another, funnels, davits, hatches, winches; each ship is built whole and upright, then bent and laid as she lies."""
import math

import numpy as np

from fleet import TAU, Hulk, kit, sm, steps, tangle, wob, wrecks  # noqa: F401


class Liner(Hulk):
    wear = 1.        # how far rust has eaten the houses

    def eaten(self, seed, much=.5, size=4.):
        return super().eaten(seed, much * self.wear, size)

    def y(self, z):
        return self.y_deck(z)

    def shell(self, bands, rows=(), worn=.2, z0=None, z1=None, torn=(0, 0), hang=1., aprons=.0, rail=.3, deck="planks", decks=.38, stem=.13, holes=None, step=1.3):
        """rows: (height, z0, z1, every, radius[, group]) of ports."""
        a, b = -self.L / 2 + .4 if z0 is None else z0, self.L / 2 - .4 if z1 is None else z1
        rot = self.eaten(5, worn, 8)
        self.plates(a, b, bands, worn=(lambda p: np.maximum(rot(p), holes(p))) if holes else rot, torn=torn, step=step)
        for y, q0, q1, every, r, *g in rows:
            q0, q1 = max(q0, a + torn[0] * 1.3), min(q1, b - torn[1] * 1.3)
            if q1 > q0:
                self.ports(q0, q1, y, every, r, group=g[0] if g else 0)
        self.planking(a + .6, b - 1.2, deck, decks, torn=torn, cols=17)
        self.gunwale(a + .3, b - .6, bands[-1][2], hang, 1.3, aprons, rail, cut=torn)
        for y in np.arange(bands[-1][0] + 2.2, self.D - 1, 2.6):                                              # rust hangs along the laps of the strakes
            z = steps(max(a, -self.L * .45), min(b, self.L * .47), 2)
            for s in (-1, 1):
                self.tufts(self.lift(s)(z, np.full(len(z), y)) + [s * .04, 0, 0], int(len(z) * .28 * hang), .9, .03)
        if torn[1] == 0:
            v = np.linspace(0, 1, 14)
            self.line(bands[-1][2], np.stack([0 * v, float(self.top(1.)) * v, self.z(1., v)], 1), stem, 9)
        for z, s, t in ((a, 1, torn[0]), (b, -1, torn[1])):
            if t:
                self.broken(z, s, t, np.arange(self.D * .22, self.D * .95, 2.7), 46)

    def drive(self, z, x, y, r, blades=3, rudder=None, turn=0., centre=None, bronze=(), long=9.):
        """Screws on their shafts, brackets, the rudder: outline [(z, y)]."""
        for s in ((-1, 1) if x else (0,)):
            c = np.array([s * x, y, z])
            self.bar("iron", c + [0, .3, long], c, r * .12, 14)
            self.bar("iron", c + [0, 0, 1.6], c - [0, 0, .1], (r * .26, r * .2), 18)
            if s:
                for d in ((-s * x * .8, 1.2), (-s * x * .6, 3.4)):
                    self.bar("hullred", c + [0, 0, .8], c + [d[0], d[1], 1.4], (r * .10, r * .10), 6)
            self.screw3(c - [0, 0, r * .4], r, blades, 1., s or 1)
        if centre:
            zz, yy, rr, n = centre
            self.bar("iron", (0, yy, zz + 5), (0, yy, zz), rr * .14, 14)
            self.screw3((0, yy, zz - rr * .4), rr, n, 1.)
        if rudder:
            self.slab("hullred", rudder, .55, 0, turn)

    def house_(self, z0, z1, w, y0, y1, m="hullwhite", win=(1.9, .8, 1.1), roof="planks", curve=0., rail=.0, side=0):
        """A house on the deck; its roof is a deck again, with an edge, a rail and what hangs from it."""
        self.house(z0, z1, w, y0, y1, m, win, roof, curve)
        z = steps(z0, z1, 1.6)
        half = np.minimum(w, self.half(self.s_of(z), .98) * .985) + .06
        up = self.top(self.s_of(z)) - self.D
        for s in (-1, 1):
            e = np.stack([s * half, y1 + up, z], 1)
            g = np.stack([e + [0, -.22, 0], e + [s * .05, .02, 0], e + [-s * .12, .05, 0]], 1)
            self.sheet_(m, g if s < 0 else g[::-1], True)
            self.tufts(e - [0, .2, 0], int(len(z) * .8), 1.0, .03)
            if rail:
                for a in range(0, len(z) - 3, 3):
                    if self.rng.random() < rail:
                        self.rail("iron", e[a:a + 4] - [s * .1, 0, 0], 1.05, 1.6, 3, .2)

    def promenade(self, z0, z1, w, y0, y1, every=3.1, back=2.6, m="hullwhite", win=(2.4, .75, .95)):
        """An open deck under a roof: posts along the edge, the wall of the cabins behind them."""
        z = steps(z0, z1, 1.6)
        self.house(z0, z1, w - back, y0, y1 - .05, m, win, "rust")
        half = np.minimum(w, self.half(self.s_of(z), .98) * .985)
        up = self.top(self.s_of(z)) - self.D
        k = np.linspace(-1, 1, 17)
        g = np.stack([k[None] * half[:, None], np.repeat((y1 + up)[:, None], 17, 1), np.repeat(z[:, None], 17, 1)], -1)
        self.sheet_("planks", g[:, ::-1], True, worn=self.eaten(int(y1 * 5), .5, 6))
        for s in (-1, 1):
            e = np.stack([s * half, y1 + up, z], 1)
            self.sheet_(m, np.stack([e - [0, .32, 0], e + [s * .05, .03, 0], e + [-s * .1, .05, 0]], 1), True)
            self.tufts(e - [0, .3, 0], int(len(z) * .9), 1.1, .03)
            for q in np.arange(z0 + .3, z1, every):
                if self.rng.random() < .93:
                    h, u = float(np.interp(q, z, half)), float(np.interp(q, z, up))
                    self.bar(m, (s * (h - .1), y0 + u, q), (s * (h - .1), y1 + u - .1, q), .075, 6)
            low = np.stack([s * (half - .08), y0 + up, z], 1)
            for a in range(0, len(z) - 3, 3):
                if self.rng.random() < .5:
                    self.rail("iron", low[a:a + 4], 1.05, 1.6, 3, .15)

    def stack(self, z, y, r, h, rake=.10, m="hullwhite", top="hullblack", oval=1.3, n=41, cap=.18, worn=.4):
        """A funnel standing: plates, hoops, the inner pipe, stays' eyes."""
        a, k = np.linspace(0, TAU, n), steps(0, 1, .9 / h)
        at = lambda q, u: np.stack(np.broadcast_arrays(r * q * np.sin(a)[:, None], y + h * u, z + r * oval * q * np.cos(a)[:, None] - rake * h * u), -1)
        eat = self.eaten(int(abs(z)) + 3, worn, 5)
        i = int(len(k) * (1 - cap))
        self.sheet_(m, at(1, k[None, :i + 1]), True, worn=eat)
        self.sheet_(top, at(1, k[None, i:]), True, worn=eat)
        self.sheet_("hole", at(.86, np.linspace(.02, .93, 9)[None]), True)
        self.sheet_("hole", at(np.array([.86, 0])[None], .93), True)
        for u in (.02, .5, 1 - cap, 1):
            self.sheet_(top if u > .7 else m, at(np.array([1., 1.035, 1.035, 1.])[None], u + np.array([-.012, -.012, .012, .012])[None]), True)
        self.tufts(at(1.03, np.array([[1.]]))[:, 0], 30, 1.0, .03)
        self.bar("iron", (0, y + 1, z + r * oval + .12), (0, y + h * 1.02, z + r * oval + .12 - rake * h), .09, 7)

    def shaft(self, z, y, r, oval=1.3, high=.9):
        """Where a funnel stood: a torn collar round the dark of the uptake."""
        t = np.linspace(0, TAU, 49)
        j = np.abs(np.sin(4 * t + z) * np.sin(2.7 * t)) * .9 + .15 + .2 * self.rng.random(49)
        j[-1] = j[0]
        o = np.stack([r * np.sin(t), 0 * t, r * oval * np.cos(t)], 1)
        c = np.array([0, y, z])
        self.sheet_("rust", np.stack([c + o * 1.08 - [0, .1, 0], c + o * 1.06 + [0, .3, 0], c + o * 1.0 + [0, .32, 0], c + o * 1.02 + (j * high)[:, None] * [0, 1, 0]], 1), True)
        self.sheet_("hole", np.stack([c + o * .99 + [0, .12, 0], c + 0 * o + [0, .12, 0]], 1), True)
        self.tufts(c + o * 1.08 + [0, .25, 0], 16, .6, .03)

    def hold(self, z, w=2.4, l=2.6, h=1.0):
        wrecks.Ship.hatch(self, (0, self.y(z), z), (w, l), h, int(abs(z)))

    def winch(self, x, z):
        y = self.y(z)
        for s in (-1, 1):
            self.box_("iron", (x + s * .55, y + .45, z), (.07, .45, .5))
            self.bar("iron", (x + s * .62, y + .65, z), (x + s * 1.0, y + .65, z), (.22, .26), 14)
        self.bar("rust", (x - .5, y + .65, z), (x + .5, y + .65, z), .30, 16)
        self.box_("iron", (x, y + .12, z), (.8, .12, .8))
        self.tufts(np.array([(x - 1, y + .8, z), (x + 1, y + .8, z)], float), 5, .5, .03)

    def horn(self, x, y, z, r=.38, h=2.2, yaw=0.):
        """A ventilator with its cowl."""
        with self.at(kit.move(x, y, z) @ kit.turn(yaw, "Y")):
            t, a = np.linspace(0, TAU, 17), np.linspace(0, math.pi / 2, 7)
            path = [(0, 0, r), (0, h * .7, r)] + [(r * 1.3 * (1 - math.cos(q)), h * .7 + r * 1.6 * math.sin(q), r * (1 + .55 * q / 1.57)) for q in a[1:]]
            rows = []
            for i, (fz, fy, rr) in enumerate(path):
                q = 0 if i < 2 else a[i - 1]
                rows.append(np.stack([rr * np.cos(t), fy + rr * np.sin(t) * math.sin(q), fz - rr * np.sin(t) * math.cos(q)], 1))
            self.sheet_("rust", np.stack(rows, 1), True)
            self.sheet_("hole", np.stack([rows[-1] - [0, 0, .12], rows[-1].mean(0) + 0 * rows[-1] - [0, 0, .12]], 1), True)

    def bow_gear(self, z, big=1.):
        for s in (-1, 1):
            y = self.y(z)
            self.post("iron", (s * 1.9 * big, y, z), [(.85 * big, 0), (.85 * big, .1), (.5 * big, .18), (.46 * big, .55 * big), (.68 * big, .75 * big), (.62 * big, .95 * big), (0, big)], 22)
            for q in (z + 9 * big, z - 5 * big, z - 14 * big):
                w = float(self.half(self.s_of(q), 1.)) - .7
                if w > 1:
                    self.bollards((s * w, self.y(q), q), 0, .19, .6, .85)
            e = steps(z + 1.2, min(z + 10 * big, self.L / 2 - 4), .30)
            for i in range(len(e) - 1):                                                                       # the cable on the deck
                a, b = (np.array([s * (1.9 * big - .02 * k), self.y(e[k]) + .14, e[k]]) for k in (i, i + 1))
                self.link("iron", a, b - a, .15, .035, bool(i % 2))
            f = self.lift(s)
            c, u, v, n = self.frame_at(f, min(z + 11 * big, self.L / 2 - 4), self.D - 1.6, s > 0)
            t = np.linspace(0, TAU, 23)
            o = np.cos(t)[:, None] * u * .5 * big + np.sin(t)[:, None] * v * .6 * big
            self.sheet_("iron", np.stack([c + o * q + n * h for q, h in ((1.4, 0), (1.25, .14), (1., .16), (.85, 0))], 1), True)
            self.sheet_("hole", np.stack([c + o + n * .04, c + 0 * o + n * .04], 1), True)
            if self.rng.random() < .8:                                                                         # the anchor in its pipe
                self.bar("iron", c + n * .35 + [0, .4, 0], c + n * .45 - [0, 1.3 * big, 0], .15 * big, 9)
                self.box_("iron", c + n * .45 - [0, 1.4 * big, 0], np.array([.22, .25, .9]) * big)
                for d in (-.75, .75):
                    self.bar("iron", c + n * .45 + np.array([0, -1.4, d]) * big, c + n * .7 + np.array([0, -.3, d]) * big, (.19 * big, .07), 8)

    def boom(self, z, y, h, r=.42, fall=None, arms=2, m="iron"):
        """A mast with its derricks; `fall`: where the top lies."""
        end = np.array(fall, float) if fall is not None else np.array([0, y + h, z - .04 * h])
        self.bar(m, (0, y, z), end, (r, r * .5), 16)
        self.post(m, (0, y, z), [(r * 1.5, 0), (r * 1.5, .3), (r * 1.05, .4)], 18)
        for i in range(arms):
            a = self.rng.uniform(-.5, .5) + (math.pi if i % 2 else 0)
            d = np.array([math.sin(a), self.rng.uniform(.05, .3), math.cos(a)]) * h * .5
            self.bar(m, (.7 * (1 if i % 2 else -1), y + 1.1, z), np.array([.7, y + 1.1, z]) + d, (.16, .09), 9)
        self.tufts(np.linspace((0, y, z), end, 8), 14, .9, .03)

    def skylight(self, z, y, w=1.6, l=2.4, h=.9):
        self.box_("hullwhite", (0, y + h / 2, z), (w, h / 2, l))
        for s in (-1, 1):
            g = np.array([[(s * w, y + h, z - l), (0, y + h * 1.8, z - l)], [(s * w, y + h, z + l), (0, y + h * 1.8, z + l)]])
            self.sheet_("rust", g, True)
            for q in np.linspace(z - l * .75, z + l * .75, 4):
                p = np.array([s * w * .5, y + h * 1.42, q])
                self.sheet_("hole", np.array([[p + [s * w * .3, -h * .24, d], p - [s * w * .3, -h * .24, -d]] for d in (-.36, .36)]), True)

    def falls(self, z0, z1, w, y, every=11., boats=0., reach=1.9):
        """Davits in pairs, a few with what is left of their tackles."""
        for z in np.arange(z0, z1, every):
            for s in (-1, 1):
                h = min(w, float(self.half(self.s_of(z), .98)))
                u = float(self.top(self.s_of(z))) - self.D
                for d in (-2.7, 2.7):
                    if self.rng.random() < .1:
                        continue
                    k = np.linspace(0, math.pi * .62, 9)
                    arc = np.stack([s * (h - .3 + reach * (1 - np.cos(k)) * .75), y + u + 1.6 + reach * .8 * np.sin(k), 0 * k + z + d], 1)
                    self.line("iron", np.concatenate([[(s * (h - .3), y + u, z + d)], arc]), .10, 8)
                    self.tufts(arc, 3, .7, .03)
                    if self.rng.random() < .5:
                        self.line("iron", [arc[-1], arc[-1] - [0, self.rng.uniform(.5, 2.4), 0]], .025, 4)
                if self.rng.random() < boats:
                    self.boat((s * (h + .3), y + u + .5, z), 8.5)

    def lie(self, roll, sink, crush=0., seed=2.):
        wrecks.lay(self, roll, sink, crush=crush, seed=seed)
        return self.settle()
