"""Hulls of ships of plates that lie broken or whole: sides in bands of paint, torn ends, decks, ports, gunwales; heavy turrets and their pits."""
import math

import numpy as np

from yard import TAU, Yard, kit, sm, steps, wob, wrecks  # noqa: F401


class Hulk(Yard):
    def lift(self, s, out=0.):
        """The plates of a side as f(z, y); y is measured amidships and follows the sheer."""
        def f(z, y):
            t = self.s_of(z)
            return self.at_(t, np.clip(np.asarray(y, float) / self.D, 0, 1), s) + np.array([s * out, 0, 0])
        return f

    def torn(self, z0, z1, a, b, worn=None):
        """How far the plates are eaten: `worn`, and all of it towards the ends torn over a and b metres."""
        def eat(p):
            e = worn(p) if worn else 0 * p[..., 0]
            for on, end, s in ((a, z0, 1), (b, z1, -1)):
                if on:
                    e = np.maximum(e, np.clip(1 - s * (p[..., 2] - end) / on, 0, 1) * (.74 + .95 * wob(p, 7.5, end) + .5 * wob(p, 2.6, end + 2)))
            return np.clip(e, 0, 1)
        return eat

    def plates(self, z0, z1, bands, shots=(), worn=None, torn=(0, 0), step=1.3, rows=1.1, sides=(-1, 1), out=0., dark=True):
        """bands: [(y0, y1, material)]; shots: (side, z, y, radius[, stretch])."""
        eat = self.torn(z0, z1, *torn, worn)
        for s in sides:
            f = self.lift(s, out)
            done = []
            for y0, y1, m in bands:
                done += self.skin(m, f, steps(z0, z1, step), steps(y0, y1, rows), s > 0, [h[1:] for h in shots if h[0] == s and y0 < h[2] < y1], True, eat, False)
            lo, hi = bands[0][0], bands[-1][1]
            for on, a, b in ((torn[0], z0, z0 + 1.7 * torn[0]), (torn[1], z1 - 1.7 * torn[1], z1)):
                if on:
                    self.sheet_("rust", (f(steps(a, b, step)[:, None], steps(lo, hi, 1.6)[None]) - [s * .06, 0, 0])[::s], worn=eat)
            if dark:
                g = f(steps(z0 + 1.4 * torn[0], z1 - 1.4 * torn[1], 3.5)[:, None], steps(lo + (.35 if lo < 1 else 0), hi, 2.2)[None])
                g[..., 0] = s * np.maximum(np.abs(g[..., 0]) - .7, 0)
                self.sheet_("hole", g[::-s], True)
        return eat

    def broken(self, z, s, torn, levels, clutter=30, bulkhead=True):
        """What a torn end shows, the ship going on towards s: ribs, decks that hang, a bulkhead, pipes and cables. levels: heights of the decks."""
        R, W, back = self.rng, self.lift(1), z + s * torn * 1.5
        y = np.linspace(.3, self.D * .995, 15)
        rib = lambda q, h: np.concatenate([(W(np.full(15, q), y) - [h, 0, 0])[::-1] * [-1, 1, 1], W(np.full(15, q), y) - [h, 0, 0]])
        for q in np.arange(z + s * .4, back, s * .95):
            bend = s * (.5 * R.normal(0, .3)) * np.linspace(-1, 1, 30)[:, None] * [0, 0, 1]
            stay = np.clip(abs(q - z) / torn, 0, 1)
            w = lambda p, stay=stay: np.clip(.95 - .8 * stay + .5 * wob(p, 6, q), 0, 1)
            self.sheet_("rust", np.stack([rib(q, .08) + bend, rib(q, .42) + bend], 1), True, worn=w)
            self.sheet_("rust", np.stack([rib(q, .42) + bend, rib(q + .16, .42) + bend], 1), True, worn=w)
        k, u = np.linspace(-1, 1, 25), np.linspace(0, 1, 13)
        for i, v in enumerate(levels):
            zz = back - s * u * torn * 1.45
            w = self.half(self.s_of(zz), v / self.D) * .97
            g = np.stack([k[:, None] * w[None], np.repeat((self.top(self.s_of(zz)) * v / self.D)[None], 25, 0) - .12, np.repeat(zz[None], 25, 0)], -1)
            g[..., 1] -= u[None] ** 2 * (.5 + 1.1 * np.clip(.4 + wob(g, 9, i * 3.1), 0, 2)) * min(1.6, torn * .28)
            g[..., 1] += u[None] * .4 * wob(g, 3, i)
            self.sheet_("rust", g, True, worn=lambda p, i=i: np.clip(.10 + np.clip(1 - s * (p[:, 2] - z) / torn, 0, 1) * (.75 + 1.1 * wob(p, 5, i + 20)), 0, 1))
            self.tufts(g[:, 8], 26, 1.1, .034)
        if bulkhead:
            a = np.linspace(-1, 1, 23)
            e = np.stack([a[:, None] * W(np.full(9, back), np.linspace(.4, self.D * .985, 9))[None, :, 0], np.repeat(W(np.full(9, back), np.linspace(.4, self.D * .985, 9))[None, :, 1], 23, 0), np.full((23, 9), back)], -1)
            e[..., 2] += s * .5 * wob(e, 6, 3)
            self.sheet_("rust", e, True, worn=self.eaten(12, .42, 5))
            self.sheet_("hole", e + [0, 0, s * 1.4], True)
        for _ in range(clutter):
            h = R.uniform(1.5, self.D * .95)
            w = float(self.half(self.s_of(back), h / self.D)) * .85
            c = np.array([R.uniform(-w, w), h, back])
            n = np.linspace(0, 1, 7)[:, None]
            long = R.uniform(.5, 1.3) * torn
            way = c - n * [0, 0, s * long] + np.cumsum(R.normal(0, .09 * torn ** .7, (7, 3)), 0) * [1, 1, .4] - n ** 2 * [0, R.uniform(0, 2.2), 0]
            self.line(("iron", "rust")[R.random() < .4], way, R.choice([.025, .05, .09, .16]), 6)

    def planking(self, z0, z1, material="planks", worn=.35, up=0., pits=(), torn=(0, 0), step=1.2, cols=21, width=.985, under=True, seed=3):
        """The upper deck, eaten by `worn`; pits: (z, radius[, x]) left open."""
        f = lambda z, k: self.deck_(z, k * width, up)
        away = lambda p: np.max([r - np.hypot(p[..., 0] - (x[0] if x else 0), p[..., 2] - z) for z, r, *x in pits], 0) if len(pits) else 0 * p[..., 0] - 1
        eat = self.torn(z0, z1, *torn, self.eaten(seed, worn, 6))
        self.cut_sheet(material, f, steps(z0, z1, step), np.linspace(-1, 1, cols), away, worn=eat)
        if under:
            steel = self.torn(z0, z1, *torn, self.eaten(seed + 5, worn * .55, 9))
            self.cut_sheet("rust", lambda z, k: f(z, k) - [0, .10, 0], steps(z0, z1, step * 1.6), np.linspace(-1, 1, 13), away, worn=steel, both=True)
            a, b = z0 + 1.5 * torn[0] + .5, z1 - 1.5 * torn[1] - .5
            self.cut_sheet("hole", lambda z, k: f(z, k * .95) - [0, 1.5, 0], steps(a, b, 4), np.linspace(-1, 1, 7), away, both=True)

    def cutup(self, z0, z1, high):
        """The run aft: from z0 to z1 the bottom rises by `high` under the counter, the deck stays."""
        self.bend(lambda p: p + np.stack([0 * p[:, 0], high * sm(z0, z1, p[:, 2]) * np.clip(1 - p[:, 1] / self.D, 0, 1), 0 * p[:, 0]], 1))

    def gunwale(self, z0, z1, material, hang=1., long=1.4, aprons=0., rail=0., cut=(0, 0), h=1.05):
        """The rounded edge of the upper deck, rust hanging from it, what stands of the railing."""
        z = steps(z0 + cut[0], z1 - cut[1], 1.2)
        for s in (-1, 1):
            e = self.deck_(z, s)
            g = np.stack([e + [s * .02, -.30, 0], e + [s * .05, 0, 0], e + [s * .03, .08, 0], e + [-s * .10, .09, 0], e + [-s * .13, .02, 0]], 1)
            self.sheet_(material, g if s < 0 else g[::-1], True)
            self.tufts(e + [s * .05, -.03, 0], int(len(z) * hang), long, .034)
            if aprons:
                self.aprons(e + [s * .03, -.10, 0], s, max(1, int(len(z) * aprons * self.hang)), (.5, long * 1.3))
            if rail:
                for a, b in zip(z[::6], z[6::6]):
                    if self.rng.random() < rail:
                        self.rail("iron", self.deck_(np.linspace(a, b, 4), s) - [s * .2, 0, 0], h, 1.8, 3, .25)

    def ports(self, z0, z1, y, every=2.4, r=.19, sides=(-1, 1), gone=.12, group=0, out=0., f=None, flip=None):
        """A row of round ports; group: so many together, then a gap."""
        for s in sides:
            g = f or self.lift(s, out)
            i = 0
            for z in np.arange(z0, z1, every):
                i += 1
                if self.rng.random() < gone or group and i % (group + 1) == 0:
                    continue
                self.eye(g, z, y, r, s > 0 if flip is None else flip)

    def eye(self, f, u, y, r=.19, flip=False, rim="iron"):
        c, a, b, n = self.frame_at(f, u, y, flip)
        t = np.linspace(0, TAU, 10)
        o = np.cos(t)[:, None] * a + np.sin(t)[:, None] * b
        g = np.stack([c + n * h + o * q * r for q, h in ((1.36, 0), (1.26, .05), (1.02, .05), (.95, -.02))], 1)
        self.sheet_(rim, g if np.cross(a, b) @ n < 0 else g[::-1])
        self.sheet_("hole", np.stack([c + n * .018 + o * r, c + n * .018 + 0 * o], 1), True)

    def windows(self, f, us, y, w=.5, h=.8, flip=True, frame="iron"):
        """Square windows on a wall: a frame proud of it and the dark."""
        for u in us:
            c, a, b, n = self.frame_at(f, u, y, flip)
            q = np.array([(-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1)], float)
            o = q[:, :1] * a * w / 2 + q[:, 1:] * b * h / 2
            g = np.stack([c + o * 1.22 + n * .0, c + o * 1.18 + n * .05, c + o + n * .05, c + o * .97 - n * .02], 1)
            self.sheet_(frame, g, True)
            self.sheet_("hole", np.stack([c + o + n * .02, c + 0 * o + n * .02], 1), True)

    def screw3(self, at, r, blades=3, wide=1., turn=1, miss=(), hub=.2):
        """A ship's propeller of broad blades, axis along z."""
        at = np.asarray(at, float)
        t = np.linspace(0, TAU, 25)
        self.sheet_("bronze", np.stack([np.stack([at[0] + q * r * np.cos(t), at[1] + q * r * np.sin(t), np.full(25, at[2] + h * r)], 1) for q, h in ((0, -.50), (.07, -.46), (.15, -.22), (.19, .0), (.19, .24), (.14, .30), (0, .30))], 1), True)
        for i in range(blades):
            if i in miss:
                continue
            u, v = np.linspace(0, 1, 15), np.linspace(-1, 1, 11)
            rr = r * (hub + (1 - hub) * u)
            w = .40 * r * wide * np.sqrt(np.clip(np.sin((u * .80 + .19) * math.pi), 0, 1))
            a = i * TAU / blades + .4 + v[None] * (w / rr)[:, None] * .72
            z = at[2] - v[None] * (w * .70)[:, None] * turn * (1 - .5 * u)[:, None]
            for off in (-.02, .02):
                self.sheet_("bronze", np.stack([at[0] + rr[:, None] * np.cos(a), at[1] + rr[:, None] * np.sin(a), z + off * r * (1 - u[:, None]) * (1 - v[None] ** 2)], -1), True)

    def slab(self, material, zy, thick, x=0., yaw=0., both=None):
        """A rudder or a skeg: the outline [(z, y)] swept to a rounded thickness."""
        P = np.asarray(zy, float)
        c = P.mean(0)
        rows = []
        for q, h in ((1, 0), (.97, .55), (.86, .95), (.4, 1), (0, 1)):
            e = c + (np.concatenate([P, P[:1]]) - c) * q
            rows.append(np.stack([np.full(len(e), h * thick / 2), e[:, 1], e[:, 0]], 1))
        g = np.stack(rows, 1)
        a, b = math.cos(yaw), math.sin(yaw)
        for s in (-1, 1):
            h = g * [s, 1, 1]
            z = h[..., 2] - P[:, 0].max()
            self.sheet_(material, np.stack([x + h[..., 0] * a + z * b, h[..., 1], P[:, 0].max() + z * a - h[..., 0] * b], -1), True)


def gunhouse(m, at, yaw, w, l, h, guns, long, r, up=.03, gap=None, eaten=.0, material="hullgrey", rise=()):
    """A heavy turret: w, l half breadth and half length, faceted face plate, roof plates, barrels with their gaiters gone."""
    with m.at(kit.move(at) @ kit.turn(yaw, "Y")):
        base = [(-w * .62, l), (w * .62, l), (w, l * .30), (w, -l * .62), (w * .66, -l), (-w * .66, -l), (-w, -l * .62), (-w, l * .30)]
        top = [(-w * .58, l * .58), (w * .58, l * .58), (w * .92, l * .10), (w * .92, -l * .62), (w * .62, -l * .97), (-w * .62, -l * .97), (-w * .92, -l * .62), (-w * .92, l * .10)]
        m.shell(material, [(0, base), (h, top)], material)
        for x in (-.32, .32):
            m.box_(material, (x * w, h + .12, l * .28), (.30, .14, .5))
        for s in (-1, 1):                                                                            # arms of the range finder
            m.bar(material, (s * w * .8, h * .72, -l * .55), (s * w * 1.24, h * .72, -l * .55), .62, 16)
            m.box_("hole", (s * w * 1.15, h * .72, -l * .55 + .60), (.34, .22, .06))
        gap = gap or w * (.92 if guns == 2 else .60)
        for k in range(guns):
            x = (k - (guns - 1) / 2) * gap * (1 if guns != 2 else 1)
            u = up + (rise[k] if rise else 0)
            m.box_("hole", (x, h * .50, l * .82), (r * 1.7, h * .34, .22), kit.turn(-.42, "X"))
            m.barrel((x, h * .48, l * .60), (0, math.sin(u), math.cos(u)), long, r * 1.35, r * .72, .42)
        e = np.array([(a, h, b) for a, b in top + top[:1]], float)
        m.tufts(e - [0, .02, 0], 30, .9, .03)


def pit(m, z, rise, shots=(), wreck=True, r=5.0):
    """A barbette without its turret: the armoured ring, the roller path inside it, the well going down into the ship."""
    R, y = m.rng, m.y_deck(z)
    ring = lambda q: lambda u, h: np.stack(np.broadcast_arrays(q * np.sin(u / q), h, z + q * np.cos(u / q)), -1)
    m.skin("hullgrey", ring(r), steps(0, TAU * r, .8), steps(y - .3, y + rise, .55), False, shots)
    t = np.linspace(0, TAU, 65)
    o = np.stack([np.sin(t), 0 * t, np.cos(t)], 1)
    c = np.array([0, y + rise, z])
    prof = [(r, 0), (r - .02, .03), (r - .34, .03), (r - .37, -.02), (r - .37, -.75), (r - .95, -.78), (r - .95, -.62), (r - 1.25, -.62), (r - 1.27, -1.0), (r - 1.3, -3.2 - rise)]
    g = np.stack([c + o * q + [0, h, 0] for q, h in prof], 1)
    m.sheet_("hullgrey", g[:, :6][::-1], True)
    m.sheet_("iron", g[:, 5:][::-1], True)
    m.sheet_("hole", np.stack([c + o * q - [0, 2.6 + rise, 0] for q in (r - 1.2, 0)], 1), True)
    for a in np.arange(0, TAU, TAU / 24):                                                               # stiffeners of the well
        d = np.array([math.sin(a), 0, math.cos(a)])
        m.bar("rust", c + d * (r - 1.3) - [0, 1.0, 0], c + d * (r - 1.3) - [0, 2.6 + rise, 0], .07, 4)
        m.bar("iron", c + d * (r - .8) - [0, .63, 0], c + d * (r - .8) - [0, .55, 0], .10, 8)                       # rollers
    m.tufts((c + o * (r + .02) - [0, .02, 0]), 60, 1.0, .034)
    m.tufts((c + o * (r - .4) - [0, .1, 0]), 30, .7, .03)
    for a in np.arange(0, TAU, TAU / 8):                                                                # butts of the armour
        d = np.array([math.sin(a + .2), 0, math.cos(a + .2)])
        m.seam("iron", [c + d * r - [0, h, 0] for h in (0, rise)], .02)
    if wreck:
        for _ in range(16):
            a, q = R.uniform(0, TAU), R.uniform(0, r - 1.6)
            p = np.array([q * math.sin(a), y - 1.4 + R.uniform(0, .8), z + q * math.cos(a)])
            d = R.normal(size=3) * [1, .4, 1]
            m.line("iron", np.stack([p - d, p + R.normal(0, .15, 3), p + d * .9]), R.uniform(.04, .14), 6)


def stump(m, pts, w=.16, material="rust"):
    """A torn length of angle iron along pts: two flanges, twisted, eaten away towards its end, with threads of rust under it."""
    R, p = m.rng, np.asarray(pts, float)
    t = np.linspace(0, 1, 7)
    k = np.linspace(0, 1, len(p))
    p = np.stack([np.interp(t, k, p[:, i]) for i in range(3)], 1) + np.cumsum(R.normal(0, .022, (7, 3)), 0) * np.linalg.norm(p[-1] - p[0])
    d = np.gradient(p, axis=0)
    d /= np.linalg.norm(d, axis=1, keepdims=True)
    a = R.uniform(0, TAU) + t[:, None] * R.normal(0, 1.1)
    x = np.cross(d, [.13, .99, .07]); x /= np.maximum(np.linalg.norm(x, axis=1, keepdims=True), 1e-6)
    y = np.cross(x, d)
    u, v = x * np.cos(a) + y * np.sin(a), y * np.cos(a) - x * np.sin(a)
    end, L = p[-1], np.linalg.norm(p[-1] - p[0])
    eat = lambda P: np.clip(1.0 - 1.1 * np.linalg.norm(P - end, axis=1) / max(L, .3) + .35 * wob(P, .5, 3), 0, .93)
    m.sheet_(material, np.stack([p + u * w, p, p + v * w * .8], 1), True, worn=eat)
    if m.beards:
        m.beard(p[:4] - [0, .03, 0], 8, .5)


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
            m.line("iron", c + s * d + np.cumsum(R.normal(0, .07 * L, (6, 3)) * [1, .5, 1], 0), R.uniform(.015, .06), 5)
        else:                                                                                           # a frame with its flange
            stump(m, c + np.linspace(-.5, .5, 4)[:, None] * d + np.cumsum(R.normal(0, .08 * L, (4, 3)), 0) * [1, .6, 1], R.uniform(.10, .24))
