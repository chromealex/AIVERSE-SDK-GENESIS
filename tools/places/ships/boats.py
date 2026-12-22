"""Submarines: hulls of revolution that can be cut, crushed and torn, with towers, fins, screws and the wreckage of their inside."""
import math

import numpy as np

from yard import TAU, Yard, kit, sm, steps, wob, wrecks  # noqa: F401


kit.MATERIALS["coat"] = (wrecks.METAL, (.075, .078, .085))         # paint of a few years in the sea: whole, without rust


class Boat(Yard):
    """Lines of a boat L long and 2 R across. nose: (length, power) of the rounding ahead; tail: (length, power, share of the radius lost at the very end)."""

    def __init__(self, name, L, R, nose=(15, 2.3), tail=(40, 1.75, .93), lift=0.):
        super().__init__(name)
        self.L, self.R, self.nose, self.tail, self.lift = L, R, nose, tail, lift
        self.a, self.b = -L / 2, L / 2

    def part(self, name="part"):
        p = Boat(name, self.L, self.R, self.nose, self.tail, self.lift)
        p.hang = self.hang
        p.rng = self.rng
        return p

    def r(self, z):
        z = np.asarray(z, float)
        n = np.sqrt(np.clip(1 - np.clip((z - (self.b - self.nose[0])) / self.nose[0], 0, 1) ** self.nose[1], 0, 1))
        return self.R * n * (1 - np.clip((self.a + self.tail[0] - z) / self.tail[0], 0, 1) ** self.tail[1] * self.tail[2])

    def mid(self, z):
        return self.R + self.lift * np.clip((self.a + self.tail[0] - np.asarray(z, float)) / self.tail[0], 0, 1) ** 2

    def ring(self, q=1.):
        """The hull as f(z, metres round it from the top to port); q: share of the radius."""
        def f(z, a):
            z, a = np.broadcast_arrays(np.asarray(z, float), np.asarray(a, float))
            t, r = a / self.R, self.r(z) * q
            return np.stack([r * np.sin(t), self.mid(z) + r * np.cos(t), z], -1)
        return f

    def hull(self, z0, z1, material="hullblack", worn=None, double=False, torn=3., welds=6., cell=.95):
        """Plates from z0 to z1. An end inside the boat is torn over `torn` metres, frames and decks standing in it; `double`: a light hull over a pressure hull."""
        R, f, half = self.R, self.ring(), math.pi * self.R
        open0, open1 = z0 > self.a + .5, z1 < self.b - .5
        nose = self.b - self.nose[0]
        z = steps(z0 if open0 else self.a + .3, min(z1, nose), cell)
        if not open1:
            z = np.concatenate([z, nose + self.nose[0] * .9975 * np.sin(np.linspace(0, math.pi / 2, 18)[1:])])
        gone = worn or (lambda p: 0 * p[..., 0])

        def eat(p):
            e = 0 * p[..., 0]
            for on, end, s in ((open0, z0, 1), (open1, z1, -1)):
                if on:
                    e = np.maximum(e, np.clip(1 - s * (p[..., 2] - end) / torn, 0, 1) * (.78 + .85 * wob(p, 3.4, end) + .45 * wob(p, 1.3, end + 2)))
            return np.clip(np.maximum(gone(p), e), 0, 1)
        self.skin(material, f, z, np.linspace(-half, half, 49), True, worn=eat)
        low, high = z[0] + (1.2 if open0 else .3), z[-1] - (1.2 if open1 else self.nose[0] * .25)
        if double:
            self.skin("rust", self.ring(.81), steps(low, high, 2.4), np.linspace(-half, half, 25), True, both=False)
        frames = np.arange(z[0] + .5, high, cell) if double else np.concatenate([np.arange(z[0] + .3, z[0] + torn * 1.5, .62) if open0 else [], np.arange(z[-1] - torn * 1.5, z[-1] - .2, .62) if open1 else []])
        t = np.linspace(-half, half, 41)
        for q in frames:
            web = np.stack([self.ring(.985)(q, t), self.ring(.90 if double else .945)(q, t)], 1)
            self.sheet_("rust", web, True)
            if not double:
                w = self.ring(.945)
                self.sheet_("rust", np.stack([w(q - .07, t), w(q + .07, t)], 1), True)
        for q in np.arange(z[0] + torn + .7, z[-1] - (torn if open1 else self.nose[0] * .3), welds):
            self.seam(material, self.ring(1.0006)(q, np.linspace(-1.9, 1.9, 23) * R), .013)
        for on, end, s in ((open0, z0, 1), (open1, z1, -1)):
            if on:
                self.inside(end, s, torn)
        if not open0:                                                                                   # the cone behind the screw
            u, r = np.linspace(0, TAU, 25), float(self.r(z[0])) * 1.01
            self.sheet_(material, np.stack([np.stack([r * q * np.cos(u), self.mid(z[0]) + r * q * np.sin(u), np.full(25, z[0] - h)], 1) for q, h in ((1, 0), (.86, .2), (.5, .35), (0, .4))], 1), True)

    def inside(self, end, s, torn):
        """What a torn end shows: a bulkhead in the dark, decks, pipes, cables, crumpled ducts. s: the way into the boat."""
        R, g = self.R, self.rng
        r, c = float(self.r(end + s * torn)) * .93, float(self.mid(end + s * torn))
        z = end + s * (torn * 1.5)
        u, k = np.linspace(0, TAU, 33), np.linspace(0, 1, 7)
        wall = np.stack([r * k[None] * np.cos(u)[:, None], c + r * k[None] * np.sin(u)[:, None], np.full((33, 7), z)], -1)
        wall[..., 2] += s * .5 * wob(wall, 3, end) * (1 - k[None] ** 4)
        self.sheet_("rust", wall, True, worn=lambda p: np.clip(.16 + .55 * (wob(p, 2.6, end) + .5 * wob(p, 1, 3) - .5), 0, 1))
        self.sheet_("hole", wall + [0, 0, s * 1.3], True)
        for y in (-.42, .16, .58):                                                                         # decks
            w = r * math.sqrt(1 - y * y) * .97
            x, v = np.linspace(-1, 1, 13), np.linspace(0, 1, 8)
            d = np.stack([x[:, None] * w + 0 * v[None], c + y * r - 0 * x[:, None] * v[None], z - s * v[None] * torn * 1.25 + 0 * x[:, None]], -1)
            d[..., 1] += v[None] * (.35 * wob(d, 3, y * 9) - .30 * v[None])
            self.sheet_("rust", d, True, worn=lambda p, y=y: np.clip(.12 + .80 * np.abs(p[:, 2] - z) / (torn * 1.25) * (.7 + .8 * wob(p, 2.2, y * 7)), 0, 1))
        for _ in range(int(16 + 5 * R)):
            a, q = g.uniform(0, TAU), r * math.sqrt(g.uniform(.05, .85))
            p = np.array([q * math.cos(a), c + q * math.sin(a), z])
            long = g.uniform(.5, 1.25) * torn
            n = np.linspace(0, 1, 7)[:, None]
            way = p - n * [0, 0, s * long * 1.2] + np.cumsum(g.normal(0, .06 * torn, (7, 3)), 0) * [1, 1, .4] - n ** 2 * [0, g.uniform(0, .6), 0]
            self.line("iron" if g.random() < .6 else "rust", way, g.choice([.018, .03, .05, .09, .14]), 6)

    def panel(self, z, a, w, h, material="hullblack", up=.02):
        """A plate that follows the hull, a little proud of it: w along, h round."""
        f = self.ring()
        g = f(np.linspace(z - w / 2, z + w / 2, 4)[:, None], np.linspace(a - h / 2, a + h / 2, 4)[None])
        n = g - np.stack([0 * g[..., 0], self.mid(g[..., 2]), g[..., 2]], -1)
        self.sheet_(material, g + n / np.linalg.norm(n, axis=-1, keepdims=True) * up, True)

    def top(self, z):
        return float(self.mid(z) + self.r(z))

    def lid(self, z, gone=False, r=.40, material="hullblack"):
        y = self.top(z)
        self.post("iron", (0, y - .05, z), [(r * 1.35, 0), (r * 1.35, .09), (r * 1.2, .11), (r, .11), (r * .98, -.1)], 26)
        t = np.linspace(0, TAU, 27)
        if gone:
            self.sheet_("hole", np.stack([np.stack([r * np.sin(t), np.full(27, y + .05), z + r * np.cos(t)], 1), np.stack([0 * t, 0 * t + y + .05, 0 * t + z], 1)], 1), True)
        else:
            self.post(material, (0, y + .05, z), [(r * 1.18, 0), (r * 1.18, .05), (r * .8, .12), (.1, .15), (0, .15)], 26)

    def fins(self, z, y, x0, x1, chord, thick=.24, sweep=.25, taper=.62, sides=(-1, 1), upright=False, material="hullblack", bend=0.):
        """Fins with a rounded nose; upright ones stand above and below."""
        at = kit.move(0, y, z) @ (kit.turn(math.pi / 2, "Z") if upright else kit.move(0, 0, 0))
        with self.at(at):
            for s in sides:
                u, t = np.linspace(0, 1, 8), np.linspace(0, TAU, 23)
                c = chord * (1 - (1 - taper) * u)
                prof = np.sin(t) * (.30 + .70 * (np.cos(t) * .5 + .5) ** .6)
                g = np.stack([s * (x0 + (x1 - x0) * u)[:, None] + 0 * t[None], (thick * (1 - .5 * u))[:, None] * prof[None] + bend * u[:, None] ** 2 + .06 * wob(np.stack([u * 5, u * 0 + s, 0 * u], 1), 4, 2)[:, None], c[:, None] * np.cos(t)[None] / 2 - (sweep * chord * u)[:, None]], -1)
                self.sheet_(material, g if s > 0 else g[::-1], True, worn=lambda p: np.clip(.10 + .6 * (wob(p, 1.9, 21) - .55), 0, 1))
                self.sheet_(material, np.stack([g[-1], 0 * g[-1] + g[-1].mean(0)], 1), True)

    def screw(self, at, r, turn=1, blades=5, wide=.62, hub=.2, skew=.55, miss=()):
        at, s = np.asarray(at, float), r / 1.05
        t = np.linspace(0, TAU, 21)
        p = [(0, -.42), (.12, -.38), (.23, -.15), (.27, .15), (.25, .34), (0, .36)]
        self.sheet_("bronze", np.stack([np.stack([at[0] + q * s * np.cos(t), at[1] + q * s * np.sin(t), np.full(21, at[2] + h * s)], 1) for q, h in p], 1), True)
        for i in range(blades):
            if i in miss:
                continue
            a0 = i * TAU / blades + .3
            u, v = np.linspace(0, 1, 12), np.linspace(-1, 1, 8)
            rr = hub * s + (r - hub * s) * u
            w = .52 * np.sin(np.clip(u * .86 + .12, 0, 1) * math.pi) ** .6 * r * wide
            a = a0 + turn * (skew * u ** 1.6)[:, None] + v[None] * (w / rr)[:, None] * .62
            z = at[2] - v[None] * (w * .75)[:, None] * turn * (1 - .45 * u)[:, None]
            self.sheet_("bronze", np.stack([at[0] + rr[:, None] * np.cos(a), at[1] + rr[:, None] * np.sin(a), z], -1), True)

    def tower(self, z, l, w, h, y=None, lean=.05, windows=True, planes=None, masts=((.5, .3), (-.2, .24), (-1., .26)), shots=(), eaten=.13, blunt=.35, open_=True, material="hullblack"):
        """A sail: rounded ahead, drawn out astern. l, w: half length and half breadth. planes: (height, span, chord). Returns its surface f(round it, height)."""
        y = self.top(z) if y is None else y
        plan = lambda k: np.sqrt(np.clip(1 - (np.clip(k - blunt, 0, 1) / (1 - blunt)) ** 2, 0, 1)) * np.clip(1 - np.clip(-k - .1, 0, 1) ** 1.6 / .845, 0, 1)
        t = np.concatenate([np.linspace(-1, blunt, 17), blunt + (1 - blunt) * np.sin(np.linspace(0, math.pi / 2, 10)[1:])])
        half = np.maximum(plan(t), .015) * w
        half[-1] = 0
        side = np.stack([half, t * l], 1)
        ring = np.concatenate([side, (side * [-1, 1])[::-1][1:]])
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ring, axis=0), axis=1))])

        def f(u, v):
            u, v = np.broadcast_arrays(np.asarray(u, float), np.asarray(v, float))
            q = np.clip(v / h, -.2, 1.2)
            foot = 1 + .3 * np.exp(-np.maximum(q, 0) / .06)
            return np.stack([np.interp(u, d, ring[:, 0]) * foot * (1 - .14 * np.maximum(q, 0) ** 3), y + v, z + np.interp(u, d, ring[:, 1]) * (1 - .04 * q) - lean * v], -1)
        worn = lambda p: np.clip(eaten + .62 * (wob(p, 3.6, 12) + .6 * wob(p, 1.4, 13) - .62), 0, 1)
        U = np.unique(np.concatenate([d, steps(0, d[-1], .36)]).round(3))
        U = U[np.concatenate([[True], np.diff(U) > .04])]
        self.skin(material, f, U, np.linspace(-.5, h, 14), True, [(d[-1] * a, b, *c) for a, b, *c in shots], worn=worn)
        rim = f(U, h)
        c = np.stack([0 * U, rim[:, 1], rim[:, 2]], 1)
        hole = lambda p: np.where((np.abs(p[:, 0]) < w * .55) & (np.abs(p[:, 2] - z - l * .50) < l * .17), 1. if open_ else 0, eaten + .2 * (wob(p, 1.8, 4) > .5))
        self.sheet_(material, np.stack([rim, rim * [.93, 1, 1] + [0, .07, 0], rim * [.5, 1, 1] + [0, .12, 0], c + [0, .13, 0]], 1), True, worn=hole)
        for q, r in masts:
            self.post("iron", (0, y + h + .06, z + q * l * .8 - lean * h), [(r, 0), (r, .16), (r * .82, .18), (r * .8, .02), (0, .02)], 18)
        if windows:
            for k in (.930, .968, .992):
                for s in (-1, 1):
                    i = np.interp(k, t, d[:len(t)])
                    p, a, b, n = self.frame_at(f, i if s > 0 else d[-1] - i, h * .84)
                    self.sheet_("iron", np.array([[p + a * x * .19 + b * e * .17 + n * .02 for e in (-1, 1)] for x in (-1, 1)]), True)
                    self.sheet_("hole", np.array([[p + a * x * .14 + b * e * .12 + n * .035 for e in (-1, 1)] for x in (-1, 1)]), True)
        for e in np.arange(.8, h - .3, .42):                                                               # rungs to port
            p, a, b, n = self.frame_at(f, d[-1] * .34, e)
            self.line("iron", [p - a * .19, p - a * .19 + n * .11, p + a * .19 + n * .11, p + a * .19], .016, 4)
        if planes:
            self.fins(z + l * .30 - lean * planes[0], y + planes[0], w * .7, planes[1], planes[2], .15, .1, .75, material=material)
        self.tufts(rim, 24, .7, .024)
        return f, d

    def crush(self, much, wave=4., seed=1):
        """Buckled by the pressure: the hull falls in between its frames, folds run along it."""
        def go(p):
            c = np.stack([0 * p[:, 0], self.mid(p[:, 2]), p[:, 2]], 1)
            n = p - c
            t = np.arctan2(n[:, 0], n[:, 1])
            fold = np.clip(.45 + .55 * np.sin(3 * t + 1.6 * wob(p, 2.5 * wave, seed)) + .5 * wob(p, wave, seed + 1), 0, 1.4)
            return c + n * (1 - much * fold)[:, None]
        self.bend(go)

    def fresh(self):
        """A boat lost not long ago: her paint holds, nothing hangs."""
        self.grown = []
        self.parts["coat"], self.worn["coat"] = self.parts.pop("hullblack"), self.worn.pop("hullblack")
        return self

    def place(self, tmp, at, yaw=0., roll=0., sink=1.2, pitch=0.):
        """Lays a piece on the bed: roll and pitch in degrees, sunk by `sink`."""
        wrecks.lay(tmp, roll, sink, pitch)
        with self.at(kit.move(at) @ kit.turn(yaw, "Y")):
            for k, (p, n) in tmp.parts.items():
                P, w = self.flat(p), tmp.worn.get(k)
                self.tris(k, P, self.flat(n), None, None if w is None else np.concatenate([w, np.zeros(len(P) - len(w))]))
            M = np.array(self.frame)
            self.grown += [[k, i, p @ M[:3, :3].T + M[:3, 3], a @ M[:3, :3].T] for k, i, p, a in tmp.grown]

    def scrap(self, count, box, material="hullblack", big=2.4, R=None):
        """Pieces of the hull itself: bent plates with their frames, torn all round."""
        g, R = self.rng, R or self.R
        for _ in range(count):
            w, h = big * g.uniform(.3, 1), big * g.uniform(.3, 1)
            u, v = np.linspace(-1, 1, 9), np.linspace(-1, 1, 9)
            t = v[None] * h / R * g.uniform(.6, 1.8)
            P = np.stack([np.repeat((u * w)[:, None], 9, 1), R * (np.cos(t) - 1) * g.choice([-1, 1]) + 0 * u[:, None], R * np.sin(t) + 0 * u[:, None]], -1)
            P[..., 1] += .14 * w * wob(P, 1.8, w)
            ribs = [np.stack([P[i], P[i] - [0, .16, 0]], 1) for i in (2, 4, 6)]
            m = np.array(kit.move(g.uniform(box[0], box[1]), 0, g.uniform(box[2], box[3])) @ kit.turn(g.uniform(0, TAU), "Y") @ kit.turn(g.normal(0, .35), "Z") @ kit.turn(g.normal(0, .3), "X"))
            put = lambda q: q @ m[:3, :3].T + m[:3, 3]
            low = put(P)[..., 1].min()
            put = lambda q, f=.10 + .25 * g.random(): q @ m[:3, :3].T + m[:3, 3] - [0, low + f, 0]
            c = put(np.zeros(3))
            self.sheet_(material if g.random() < .7 else "rust", put(P), True, worn=lambda p, c=c, w=max(w, h): np.clip(.05 + .72 * (np.linalg.norm(p - c, axis=1) / w / 1.15) ** 2 + .25 * wob(p, 1.2, 4), 0, 1))
            for r in ribs:
                self.sheet_("rust", put(r), True, worn=lambda p, c=c, w=max(w, h): np.clip(.75 * (np.linalg.norm(p - c, axis=1) / w / 1.1) ** 2, 0, .95))

    def litter(self, count, box):
        """Small things of the inside: pipes, drums, boxes, coils of cable."""
        g = self.rng
        for _ in range(count):
            c = np.array([g.uniform(box[0], box[1]), 0, g.uniform(box[2], box[3])])
            k, a = g.random(), g.uniform(0, TAU)
            d = np.array([math.cos(a), g.normal(.02, .08), math.sin(a)])
            if k < .4:
                l, r = g.uniform(.3, 1.8), g.choice([.03, .05, .09, .14])
                s = np.linspace(-1, 1, 6)[:, None]
                self.line("iron", c + s * d * l + [0, r * .8, 0] + np.cross(d, [0, 1, 0]) * (s ** 2 * g.normal(0, .3) * l), r, 7)
            elif k < .6:
                r, l = g.uniform(.12, .4), g.uniform(.2, .8)
                self.bar("rust", c - d * l + [0, r * .6, 0], c + d * l + [0, r * .6, 0], r, 14)
                for s in (-1, 1):
                    self.bar("rust", c + d * l * s * .98 + [0, r * .6, 0], c + d * l * s * 1.0 + [0, r * .6, 0], (r * 1.12, r * 1.12), 14)
            elif k < .8:
                h = np.array([g.uniform(.1, .5), g.uniform(.1, .4), g.uniform(.1, .5)])
                self.box_(("iron", "rust", "hullgrey")[g.integers(3)], c + [0, h[1] * .5, 0], h, kit.turn(a, "Y") @ kit.turn(g.normal(0, .25), "X"))
            else:
                t = np.linspace(0, TAU * g.uniform(1, 2.6), 26)
                r = g.uniform(.2, .7) * (1 + .15 * np.sin(2.3 * t))
                self.line("iron", c + np.stack([r * np.cos(t), .04 + .02 * t / TAU, r * np.sin(t)], 1), .02, 4)


def limber(m, z0, z1, a, step, w=.30, h=.13, gone=.06):
    """A row of free flooding holes with their rims, `a` metres round the hull from its top on both sides."""
    f, t = m.ring(), np.linspace(0, TAU, 17)
    e = lambda q: np.sign(q) * np.abs(q) ** .5
    for s in (-1, 1):
        for z in np.arange(z0, z1, step):
            if m.rng.random() < gone:
                continue
            c, u, v, n = m.frame_at(f, z, s * a)
            n = n if n @ (c - [0, m.mid(z), z]) > 0 else -n
            o = (e(np.cos(t)) * w)[:, None] * u + (e(np.sin(t)) * h)[:, None] * v
            m.sheet_("iron", np.stack([c + o * 1.16 + n * .004, c + o * 1.10 + n * .05, c + o + n * .05, c + o * .98], 1), True)
            m.sheet_("hole", np.stack([c + o + n * .03, c + 0 * o + n * .045], 1), True)
