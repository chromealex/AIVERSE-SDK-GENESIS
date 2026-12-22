"""Wooden ships: every strake, deck plank and timber head by itself, spars, tackle, anchors of the Admiralty pattern."""
import math

import numpy as np

from fleet import TAU, Hulk, kit, sm, steps, wob, wrecks  # noqa: F401


class Wood(Hulk):
    def planked(self, wide=.24, long=6.5, step=.55, low=0., high=1., worn=0., gone=None, colours=("timber",), z=(-.992, .992)):
        """The sides, strake by strake: planks with butts, each a little proud of its neighbour or behind it."""
        R = self.rng
        n = max(6, round(1.12 * (self.D * (high - low) + self.B * .22) / wide))
        v = np.linspace(low, high, n + 1)
        s = np.linspace(*z, int(self.L * (z[1] - z[0]) / 2 / step) + 1)
        every = max(3, int(long / step))
        for side in (-1, 1):
            for i in range(n):
                a, b = v[i], v[i + 1]
                g = self.at_(s[:, None], np.array([a, a + .06 * (b - a), b - .06 * (b - a), b])[None], side)
                d = np.gradient(g, axis=0), np.gradient(g, axis=1)
                N = np.cross(*d) * (-side)
                N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
                N *= np.where((N[..., :1] * side) < 0, -1, 1)
                first = R.integers(1, every)
                cut = [0] + list(range(first, len(s) - 2, every)) + [len(s) - 1]
                for p, q in zip(cut, cut[1:]):
                    lift = R.normal(0, .006) + np.array([-.028, 0, 0, -.028])[None, :, None]
                    P = g[p:q + 1] + N[p:q + 1] * (lift + .012 * wob(g[p:q + 1], 2.4, i)[..., None])
                    e = P.copy()
                    e[0] -= N[p] * .02
                    e[-1] -= N[q] * .02
                    self.sheet_(colours[min(len(colours) - 1, int(i / n * len(colours)))], e if side < 0 else e[::-1], False, worn=gone or (lambda x: 0 * x[:, 0] + worn))
            q = self.at_(s[::4, None], np.linspace(low + .02, high, 7)[None], side)
            q[..., 0] = side * np.maximum(np.abs(q[..., 0]) - .30, 0)
            self.sheet_("hole", q if side < 0 else q[::-1], True)

    def transom(self, s=-.99, low=.02, round_=.30, up=.95, m="timber"):
        """Boards that close the stern, bowed outwards, up to the rail. Returns the point of its face at (x, height)."""
        top = float(self.top(s))

        def face(x, h):
            v = np.clip(np.asarray(h, float) / top, 0, 1)
            w = np.maximum(self.half(s, v), .02)
            return np.stack(np.broadcast_arrays(x, h, self.z(s, v) - round_ * (1 - np.clip(np.asarray(x) / w, -1, 1) ** 2)), -1)
        rows = np.linspace(low * top, top + up, 26)
        x = np.linspace(-1, 1, 19)
        for i, (a, b) in enumerate(zip(rows, rows[1:])):
            y = np.array([a, a + .012, b - .012, b])
            w = self.half(s, np.clip(y / top, 0, 1)) * np.where(y > top, 1.05, 1)
            g = face(x[:, None] * w[None], np.broadcast_to(y[None], (19, 4)))
            g[..., 2] += np.array([.025, 0, 0, .025]) + self.rng.normal(0, .004)
            self.sheet_(m, g[::-1], True)
        return face

    def floor(self, z0, z1, up=0., wide=.17, step=.8, inset=.12, holes=(), m="planks", worn=.12):
        """The deck, plank by plank; holes: (z0, z1, half width)."""
        R = self.rng
        z = steps(z0, z1, step)
        w = self.half(self.s_of(z), 1.) - inset
        y = self.top(self.s_of(z)) + up
        zz = self.z(self.s_of(z), 1.)
        n = int(2 * w.max() / wide)
        eat = self.eaten(9, worn, 3)
        for i in range(n):
            x0, x1 = (-n / 2 + i) * wide, (-n / 2 + i + 1) * wide
            x = (x0 + x1) / 2
            on = (np.abs(x) + wide / 2 < w) & ~np.any([(z > a) & (z < b) & (abs(x) < h) for a, b, h in holes] or [0 * z > 1], 0)
            k = 0
            while k < len(z) - 1:
                if not on[k]:
                    k += 1
                    continue
                e = k
                while e + 1 < len(z) and on[e + 1] and e - k < R.integers(7, 13):
                    e += 1
                if e > k:
                    lift = R.normal(0, .004) + .02 * (1 - (x / max(w.max(), 1)) ** 2) * 3
                    u = np.array([x0 + .004, x0 + .014, x1 - .014, x1 - .004])
                    h = np.array([-.02, 0, 0, -.02]) + lift
                    g = np.stack([np.repeat(u[None], e - k + 1, 0), y[k:e + 1, None] + h[None], np.repeat(zz[k:e + 1, None], 4, 1)], -1)
                    self.sheet_(m, g[:, ::-1], worn=eat)
                k = max(e, k + 1)
        g = np.stack([np.linspace(-1, 1, 5)[None] * w[:, None], np.repeat(y[:, None] - .12, 5, 1), np.repeat(zz[:, None], 5, 1)], -1)
        hole = lambda p: np.any([(p[:, 2] > a) & (p[:, 2] < b) & (np.abs(p[:, 0]) < h) for a, b, h in holes] or [0 * p[:, 0] > 1], 0)
        self.sheet_("hole", g[:, ::-1], True)

    def bulwark(self, s0, s1, high, every=.62, wide=.2, gone=.06, m="timber", cap=.11):
        """Timber heads with planks outside and a rail on top."""
        R = self.rng
        s = np.linspace(s0, s1, int((s1 - s0) * self.L / 2 / every) + 1)
        for side in (-1, 1):
            e = self.at_(s, 1., side)
            for p in e:
                self.box_(m, p + [-side * .10, high / 2, 0], (.06, high / 2 + .04, .07))
            n = max(2, round(high / wide))
            for i in range(n):
                y0, y1 = high * i / n, high * (i + 1) / n - .012
                k = 0
                while k < len(s) - 1:
                    q = min(len(s) - 1, k + int(R.integers(5, 11)))
                    if R.random() > gone:
                        out = side * (.02 + R.normal(0, .006))
                        P = e[k:q + 1]
                        g = np.stack([P + [out * .3, y0, 0], P + [out + side * .02, y0 + .012, 0], P + [out + side * .02, y1 - .012, 0], P + [out * .3, y1, 0]], 1)
                        self.sheet_(m, g if side < 0 else g[::-1], True)
                    k = q
            r = e + [0, high + .03, 0]
            g = np.stack([r + [-side * .17, -.03, 0], r + [-side * .17, .03, 0], r + [side * cap, .03, 0], r + [side * cap, -.03, 0], r + [-side * .17, -.03, 0]], 1)
            self.sheet_(m, g, True)

    def spar(self, a, b, r0, r1, m="timber", bands=()):
        a, b = np.asarray(a, float), np.asarray(b, float)
        k = np.linspace(0, 1, 14)[:, None]
        L = np.linalg.norm(b - a)
        way = a + (b - a) * k + np.stack([.006 * L * np.sin(2.6 * k[:, 0]), 0 * k[:, 0], 0 * k[:, 0]], 1)
        d = (b - a) / L
        x = np.cross(d, [0, 1., 0] if abs(d[1]) < .9 else [1., 0, 0]); x /= np.linalg.norm(x)
        y = np.cross(x, d)
        t = np.linspace(0, TAU, 17)
        r = r0 + (r1 - r0) * k
        o = np.cos(t)[None, :, None] * x + np.sin(t)[None, :, None] * y
        self.sheet_(m, (way[:, None] + o * r[:, None])[::-1], True)
        for q in (0, -1):
            self.sheet_(m, np.stack([way[q] + o[0] * r[q], way[q] + 0 * o[0]], 1), True)
        for q in bands:
            c, h = a + (b - a) * q, float(r0 + (r1 - r0) * q) * 1.07
            self.sheet_("iron", np.stack([c + o[0] * h - d * .05, c + o[0] * h + d * .05], 1), True)
        return way

    def rope(self, pts, r=.02, sag=0., n=16):
        pts = np.asarray(pts, float)
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
        u = np.linspace(0, d[-1], n)
        p = np.stack([np.interp(u, d, pts[:, i]) for i in range(3)], 1)
        p[:, 1] -= sag * np.sin(np.linspace(0, math.pi, n))
        self.line("rope", p + .03 * np.stack([wob(p, 1.3, 2), 0 * u, wob(p, 1.1, 5)], 1), r, 5)

    def heap(self, c, size, count, r=.018):
        """A tangle of rigging with blocks in it."""
        R, c = self.rng, np.asarray(c, float)
        for _ in range(count):
            t = np.linspace(0, R.uniform(4, 11), 30)
            a, b = R.uniform(0, 6, 2)
            q = R.uniform(.3, 1)
            p = c + np.stack([size[0] * q * np.cos(t + a) * (1 + .3 * np.sin(2.3 * t)), size[1] * (.25 + .5 * R.random()) * (1 + .5 * np.sin(1.7 * t + b)), size[2] * q * np.sin(1.1 * t + b)], 1)
            self.line("rope", p, r * R.uniform(.7, 1.6), 4)
            if R.random() < .5:
                self.box_("timber", p[8], (.09, .13, .06), kit.turn(R.uniform(0, 3), "Y") @ kit.turn(R.normal(0, .6), "X"))

    def wheel(self, at, r, spokes=8, m="timber"):
        x, y, z = at
        t = np.linspace(0, TAU, 41)
        o = np.stack([np.cos(t), np.sin(t), 0 * t], 1)
        c = np.array(at, float)
        for q, h, w in ((r, .035, .055), (r * .24, .05, .09)):
            self.sheet_(m, np.stack([c + o * (q + w * .5) - [0, 0, h], c + o * (q + w * .5) + [0, 0, h], c + o * (q - w * .5) + [0, 0, h], c + o * (q - w * .5) - [0, 0, h], c + o * (q + w * .5) - [0, 0, h]], 1), True)
        self.sheet_("bronze", np.stack([c + o * r * .12 + [0, 0, .05], c + 0 * o + [0, 0, .08]], 1), True)
        for i in range(spokes):
            a = TAU * i / spokes + .12
            d = np.array([math.cos(a), math.sin(a), 0])
            for p, q, u, v in ((.08, .5, .024, .034), (.5, .95, .034, .022), (1.0, 1.12, .02, .032), (1.12, 1.28, .032, .024)):
                self.bar(m, c + d * r * p, c + d * r * q, (u, v), 8)

    def anchor(self, at, yaw, L=2.6, roll=1.3):
        with self.at(kit.move(at) @ kit.turn(yaw, "Y") @ kit.turn(roll, "X")):
            self.bar("iron", (0, 0, 0), (0, L, 0), (.10, .075), 10)
            t = np.linspace(-1.15, 1.15, 13)
            self.line("iron", np.stack([.52 * L * np.sin(t), .52 * L * (1 - np.cos(t)), 0 * t], 1), .085, 8)
            for s in (-1, 1):
                p = np.array([s * .50 * L, .34 * L, 0])
                self.sheet_("iron", np.array([[p + [s * -.16, .30, 0], p + [s * -.05, .1, -.2]], [p + [-s * .05, .1, .2], p + [s * .06, -.16, 0]]]), True)
            self.bar("timber", (0, L * .92, -L * .48), (0, L * .92, L * .48), (.11, .11), 8)
            q = np.linspace(0, TAU, 17)
            self.line("iron", np.stack([.17 * np.cos(q), L + .16 + .17 * np.sin(q), 0 * q], 1), .035, 6)

    def grating(self, x, y, z, w, l, coaming=.32):
        for s in (-1, 1):
            self.box_("timber", (x + s * w, y + coaming / 2, z), (.07, coaming / 2, l + .07))
            self.box_("timber", (x, y + coaming / 2, z + s * l), (w + .07, coaming / 2, .07))
        self.sheet_("hole", np.array([[(x - w, y + .04, z - l), (x + w, y + .04, z - l)], [(x - w, y + .04, z + l), (x + w, y + .04, z + l)]]), True)
        for q in np.arange(-w + .12, w, .17):
            if self.rng.random() < .8:
                self.box_("timber", (x + q, y + coaming - .03, z), (.03, .03, l))
        for q in np.arange(-l + .12, l, .17):
            if self.rng.random() < .8:
                self.box_("timber", (x, y + coaming - .02, z + q), (w, .025, .03))

    def cabin(self, x, y, z, w, l, h, windows=3, m="timber", door=True, roof="planks", round_=False):
        """A deckhouse of upright boards with a roof that stands over."""
        R = self.rng
        for s in (-1, 1):
            for q in np.arange(-l, l - .01, .19):
                self.box_(m, (x + s * (w + R.normal(0, .004)), y + h / 2, z + q + .095), (.025, h / 2, .091))
            for q in np.arange(-w, w - .01, .19):
                self.box_(m, (x + q + .095, y + h / 2, z + s * (l + R.normal(0, .004))), (.091, h / 2, .025))
            for q in np.linspace(-l * .7, l * .7, windows) if windows else ():
                c = np.array([x + s * (w + .03), y + h * .62, z + q])
                if round_:
                    t = np.linspace(0, TAU, 21)
                    o = np.stack([0 * t, .15 * np.cos(t), .15 * np.sin(t)], 1)
                    self.sheet_("bronze", np.stack([c + o * 1.35, c + o * 1.28 + [s * .04, 0, 0], c + o + [s * .04, 0, 0]], 1), True)
                    self.sheet_("hole", np.stack([c + o + [s * .02, 0, 0], c + 0 * o + [s * .02, 0, 0]], 1), True)
                else:
                    self.box_("hole", c, (.012, .24, .20))
                    for d in (-1, 1):
                        self.box_(m, c + [s * .02, 0, d * .23], (.025, .30, .03))
                        self.box_(m, c + [s * .02, d * .27, 0], (.025, .03, .25))
        if door:
            self.box_("hole", (x + .15, y + h * .45, z + l + .03), (.33, h * .43, .012))
            with self.at(kit.move(x + .48, y + h * .45, z + l + .04) @ kit.turn(-1.0, "Y")):
                self.box_(m, (-.33, 0, 0), (.33, h * .43, .025))
        for q in np.arange(-w - .1, w + .1, .19):
            self.box_(roof, (x + q + .09, y + h + .03, z), (.088, .028, l + .12))
