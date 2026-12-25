"""What the wrecks of warships and submarines share, on top of tools/places/wrecks.py: skins with shell holes, deckhouses, gun mounts, fittings.

Axes and units are those of wrecks.py: metres, +Y up, +Z to the bow, port is +X. Surfaces take their place in metres, so a hole is put where a source names it.
"""
import math
import sys
from pathlib import Path

import numpy as np

sys.path[:0] = [str(Path(__file__).resolve().parents[1])]
import wrecks  # noqa: E402
from wrecks import Ship, kit, sm, wob  # noqa: E402,F401

TAU = math.tau


def steps(a, b, size):
    return np.linspace(a, b, max(2, int(math.ceil(abs(b - a) / size)) + 1))


def normal(f, u, v, flip=False, e=.05):
    n = np.cross(f(u + e, v) - f(u - e, v), f(u, v + e) - f(u, v - e))
    return n / np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-9) * (-1 if flip else 1)


kit.MATERIALS["hullpale"] = (wrecks.PAINT, (.33, .35, .32))          # light grey of the upper works, off-white under a lamp


class Yard(Ship):
    hang = 1.       # how much of the rust that hangs from the edges: steel of the forties in the deep is far less eaten than that of 1912

    beards = 0.     # threads of rust to the metre under the eaves of deckhouses
    coat = {}       # material: what to paint instead of it, for a part of the ship under another paint

    def tris(self, material, *a, **k):
        super().tris(self.coat.get(material, material), *a, **k)

    def beard(self, line, each, long, m="drip"):
        """A thin close fringe of rust under an edge, `each` threads to the metre, in company here and missing there."""
        line, r = np.asarray(line, float), self.rng
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        u = r.uniform(0, d[-1], int(d[-1] * each))
        p = np.stack([np.interp(u, d, line[:, i]) for i in range(3)], 1)
        thick = np.clip(.5 + wob(p, 3.1, 4) + .5 * wob(p, 1.1, 7), 0, 1)
        k = r.random(len(p)) < thick
        p, L = p[k] + r.normal(0, .02, (int(k.sum()), 3)) * [1, 0, 1], np.maximum(long * (.35 + .65 * thick[k]) * r.uniform(.15, 1, int(k.sum())), .10)
        w = np.clip(.16 * L, .03, .13) * r.uniform(.7, 1.5, len(L))
        self.grow("cord", p, np.stack([w, L, w], 1), None, m)

    def crust(self, a, b, r0, r1, each=5, size=(.10, .3), m="pale"):
        """Lumps that have grown round a bar from a to b."""
        r, a, b = self.rng, np.asarray(a, float), np.asarray(b, float)
        long = np.linalg.norm(b - a)
        d, n = (b - a) / long, max(2, int(long * each))
        x = np.cross(d, [0, 1., 0] if abs(d[1]) < .9 else [1., 0, 0]); x /= np.linalg.norm(x)
        y, u, t = np.cross(x, d), r.uniform(0, 1, n), r.uniform(0, TAU, n)
        o = np.cos(t)[:, None] * x + np.sin(t)[:, None] * y
        S = r.uniform(*size, n)
        self.grow("crust", a + d * long * u[:, None] + o * (r0 + (r1 - r0) * u)[:, None], np.stack([S, S, S * .7], 1), o + 1e-3, m)

    def tufts(self, line, count, *a, **k):
        super().tufts(line, max(1, round(count * self.hang)), *a, **k)

    def part(self, name="part"):
        """An empty body with the lines of this ship, for a piece that lies by itself."""
        p = type(self)(name)
        p.__dict__.update({k: v for k, v in self.__dict__.items() if k not in ("parts", "grown", "worn", "extra", "name", "frame", "ridge", "foot")})
        return p

    def settle(self):
        """Rust hangs straight down also on a ship that has rolled over; curtains that would lie on their back go."""
        for g in self.grown:
            size, axes = np.linalg.norm(g[3], axis=2), g[3].copy()
            out = axes[:, 2] * [1, 0, 1]
            flat = np.linalg.norm(out, axis=1)
            aside = axes[:, 0] * [1, 0, 1]
            out = np.where((flat > .25 * size[:, 2])[:, None], out, np.where((np.linalg.norm(aside, axis=1) > 1e-3)[:, None], aside, [0, 0, 1.]))
            out /= np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-9)
            x = np.stack([out[:, 2], 0 * out[:, 0], -out[:, 0]], 1)
            keep = ~(np.array([wrecks.GROWN[i] == "apron" for i in g[1]], bool) & (flat < .7 * size[:, 2]))
            g[3] = np.stack([x, np.tile([0., 1, 0], (len(x), 1)), out], 1) * size[:, :, None]
            g[1], g[2], g[3] = g[1][keep], g[2][keep], g[3][keep]
        return self

    def place(self, tmp, at, yaw=0., roll=0., sink=1.2, pitch=0.):
        """Lays a piece on the bed: roll and pitch in degrees, sunk by `sink`."""
        wrecks.lay(tmp, roll, sink, pitch)
        if abs(roll) > 20 or abs(pitch) > 20:
            tmp.settle()
        with self.at(kit.move(at) @ kit.turn(yaw, "Y")):
            for k, (p, n) in tmp.parts.items():
                P, w, e = self.flat(p), tmp.worn.get(k), tmp.extra.get(k)
                fill = lambda a: None if a is None else np.concatenate([a, np.zeros(len(P) - len(a))])
                self.tris(k, P, self.flat(n), fill(e), fill(w))
            M = np.array(self.frame)
            self.grown += [[k, i, p @ M[:3, :3].T + M[:3, 3], a @ M[:3, :3].T] for k, i, p, a in tmp.grown]

    def done(self, low=-1.5, longest=2.8):
        """The viewer squeezes depth at the corners only: a long triangle of the dark behind a wall would come out in front of it, so it is cut."""
        if "hole" in self.parts:
            p, n = (self.flat(a).reshape(-1, 3, 3) for a in self.parts["hole"])
            w = self.worn.pop("hole", None)
            w = np.zeros(len(p) * 3) if w is None else np.concatenate([w, np.zeros(len(p) * 3 - len(w))])
            t = np.concatenate([p, n, w.reshape(-1, 3, 1)], 2)
            ready = []
            while len(t):
                e = np.linalg.norm(t[:, [1, 2, 0], :3] - t[:, :, :3], axis=2)
                far = e.max(1) > longest
                ready.append(t[~far])
                t, k = t[far], e[far].argmax(1)
                i = np.arange(len(t))
                a, b, c = t[i, k], t[i, (k + 1) % 3], t[i, (k + 2) % 3]
                h = (a + b) / 2
                t = np.concatenate([np.stack([a, h, c], 1), np.stack([h, b, c], 1)])
            t = np.concatenate(ready).reshape(-1, 7)
            self.parts["hole"] = ([t[:, :3]], [t[:, 3:6]])
            self.worn["hole"] = t[:, 6]
        for k in self.extra:                                 # plates that face the bow or the stern exactly have no "along" for the shader: they come out black
            p, n = self.parts[k]
            n = self.flat(n).copy()
            n[np.abs(n[:, 2]) > .998] += [.05, 0, 0]
            self.parts[k] = (p, [n])
        return super().done(low)

    def mound(self, *a, **k):
        """wrecks.mound() looks for the hull among black, red and rusty plates; here it may be grey."""
        have = self.parts.get("hullred")
        mine = [self.parts[k] for k in ("hullgrey", "hullwhite", "hullblue", "timber", "titanium", "hullred") if k in self.parts]
        self.parts["hullred"] = [[x for p in mine for x in p[i]] for i in (0, 1)]
        super().mound(*a, **k)
        self.parts.pop("hullred")
        if have:
            self.parts["hullred"] = have

    def cut_sheet(self, material, f, U, V, out, worn=None, both=False, flip=True, fine=4):
        """A sheet f(u, v) without the part where out(points) > 0; cells on the border are cut finer."""
        U, V = np.asarray(U, float), np.asarray(V, float)
        g = f(U[:, None], V[None])
        o = out(g) > 0
        c = np.stack([o[:-1, :-1], o[1:, :-1], o[1:, 1:], o[:-1, 1:]], -1)
        some, whole = c.any(-1), c.all(-1)
        w = (lambda a: a[:, ::-1]) if flip else (lambda a: a)
        sound = worn or (lambda p: 0 * p[:, 0])
        self.sheet_(material, w(g), both, w(~some), worn=sound)
        for i, j in zip(*np.nonzero(some & ~whole)):
            h = f(np.linspace(U[i], U[i + 1], fine + 1)[:, None], np.linspace(V[j], V[j + 1], fine + 1)[None])
            k = out((h[:-1, :-1] + h[1:, 1:]) / 2) <= 0
            if k.any():
                self.sheet_(material, w(h), both, w(k), worn=sound)

    def skin(self, material, f, U, V, flip=False, holes=(), plated=False, worn=None, both=True):
        """The surface f(u, v) in metres over the lines U and V, outwards along du x dv (`flip`: the other way). A hole is (u, v, radius) or
        (u, v, radius, stretch along u): shot through, its lip bent inwards, dark behind. Returns the holes that found room."""
        U, V = np.asarray(U, float), np.asarray(V, float)
        g, keep, done = f(U[:, None], V[None, :]), np.ones((len(U) - 1, len(V) - 1), bool), []
        for h in holes:
            u, v, r, wide = (*h, 1.)[:4]
            i0, i1 = np.searchsorted(U, u - 1.2 * r * wide) - 1, np.searchsorted(U, u + 1.2 * r * wide)
            j0, j1 = np.searchsorted(V, v - 1.2 * r) - 1, np.searchsorted(V, v + 1.2 * r)
            if min(i0, j0) < 0 or i1 >= len(U) or j1 >= len(V) or not keep[i0:i1, j0:j1].all():
                continue
            keep[i0:i1, j0:j1] = False
            self.shot(material, f, U[i0:i1 + 1], V[j0:j1 + 1], u, v, r, wide, flip)
            done.append((u, v, r, wide))
        w = (lambda a: a[::-1]) if flip else (lambda a: a)
        self.sheet_(material, w(g), both, w(keep) if done else None, plated, worn or (lambda p: 0 * p[:, 0]))
        return done

    def shot(self, material, f, U, V, u, v, r, wide, flip):
        R = self.rng
        edge = [(a, V[0]) for a in U[:-1]] + [(U[-1], b) for b in V[:-1]] + [(a, V[-1]) for a in U[:0:-1]] + [(U[0], b) for b in V[:0:-1]]
        many = max(2, math.ceil(16 / len(edge)))
        e = np.array(edge + edge[:1], float)
        P = f(e[:, 0], e[:, 1])
        t = np.linspace(0, len(edge), len(edge) * many + 1)
        rim = np.stack([np.interp(t, np.arange(len(e)), P[:, k]) for k in range(3)], 1)         # straight between the points of the grid: no gap
        uv = np.stack([np.interp(t, np.arange(len(e)), e[:, k]) for k in range(2)], 1)
        a = np.arctan2(uv[:, 1] - v, (uv[:, 0] - u) / wide)
        n = len(a) - 1
        k = 1 + .16 * np.sin(3 * a + R.uniform(0, 6)) + .10 * np.sin(5 * a + R.uniform(0, 6)) + np.append(j := R.normal(0, .07, n), j[0])
        curl = np.append(j := R.uniform(.3, 1, n), j[0])
        at = lambda q: np.stack([u + np.cos(a) * r * wide * k * q, v + np.sin(a) * r * k * q], 1)
        N = normal(f, *at(1.).T, flip)
        rows = [rim]
        for s, q, d in ((.5, 1.12, 0), (1., 1.12, 0), (1., 1., -.06), (1., .84, -.42)):
            p = uv + (at(q) - uv) * s
            rows.append(f(p[:, 0], p[:, 1]) + N * (d * r * (curl if q < 1 else 1 + 0 * curl))[:, None] if d else f(p[:, 0], p[:, 1]))
        g = np.stack(rows, 1)
        self.sheet_(material, g[::-1] if flip else g)
        c, M = f(np.float64(u), np.float64(v)), normal(f, np.float64(u), np.float64(v), flip)
        back = [f(*at(1.3).T) - N * (.05 + .10 * r), f(*at(1.25).T) - M * (.45 + 1.1 * r), np.repeat((c - M * (.5 + 1.2 * r))[None], n + 1, 0)]
        self.sheet_("hole", np.stack(back, 1), True)

    # --- hull -------------------------------------------------------------------------------------------------------------
    def side(self, sign):
        """The plates of a side as f(z, y)."""
        def f(z, y):
            s = self.s_of(z)
            return self.at_(s, np.clip(y / self.top(s), 0, 1), sign)
        return f

    def deck_(self, z, k, up=0.):
        """The upper deck as f(z, share of the half breadth), with its camber."""
        z, k = np.broadcast_arrays(np.asarray(z, float), np.asarray(k, float))
        s = self.s_of(z)
        w = self.half(s, 1.)
        return np.stack([k * w, self.top(s) + up + .018 * w * (1 - k * k), self.z(s, 1.) + 0 * k], -1)

    def y_deck(self, z):
        return float(self.top(self.s_of(z)))

    def seam(self, material, pts, r=.02, sides=4):
        self.line(material, np.asarray(pts, float), r, sides)

    # --- deckhouses ---------------------------------------------------------------------------------------------------------
    def block(self, zw, y0, y1, material="hullgrey", roof="iron", shots=0, side=0, size=(.12, .5), doors=5., ports=2.6, eave=.5, worn=.0, seed=1, foot=None, rail=.0):
        """A deckhouse over the outline zw = [(z, half width), ...] from its after end to its fore end: walls with round ports and doors, a roof that
        stands out by `eave`, `shots` holes, more of them to port when side > 0. foot(z): what to add to y0 where the deck below rises."""
        zw, R = np.asarray(zw, float), self.rng
        foot = foot or (lambda z: 0 * np.asarray(z, float))
        ring = np.concatenate([zw[:, ::-1] * [1, 1], (zw[:, ::-1] * [-1, 1])[::-1]])               # x, z around, port side forwards, then back along starboard
        ring = np.concatenate([ring, ring[:1]])
        gone = np.linalg.norm(np.diff(ring, axis=0), axis=1) > 1e-6
        ring = np.concatenate([ring[:1], ring[1:][gone]])
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ring, axis=0), axis=1))])

        def f(u, y):
            u, y = np.broadcast_arrays(np.asarray(u, float), np.asarray(y, float))
            x, z = np.interp(u, d, ring[:, 0]), np.interp(u, d, ring[:, 1])
            return np.stack([x, y + foot(z) * np.clip((y1 - y) / (y1 - y0), 0, 1), z], -1)
        U = np.unique(np.concatenate([d] + [steps(a, b, 1.25) for a, b in zip(d, d[1:])]).round(4))
        U = U[np.concatenate([[True], np.diff(U) > .02])]
        V = steps(y0, y1, .85)
        holes = []
        for _ in range(shots):
            u = R.uniform(1, d[-1] - 1)
            if side and np.sign(np.interp(u, d, ring[:, 0])) != np.sign(side) and R.random() < .75:
                continue
            r = R.uniform(*size) if R.random() < .7 else size[1] * R.uniform(.8, 1.5)
            holes.append((u, R.uniform(y0 + .5, y1 - .4), min(r, (y1 - y0) * .3), R.uniform(.8, 1.5)))
        t = 1.05 * worn
        done = self.skin(material, f, U, V, True, holes, plated=True, worn=self.eaten(seed, t, 4) if worn else None)
        clear = lambda u, y, r: all(math.hypot((u - h[0]) / h[3], y - h[1]) > h[2] * 1.5 + r for h in done)
        inside = lambda u, r: min(abs(u - d)) > r                                                       # not over a corner
        if ports:
            for u in np.arange(1.4, d[-1] - 1, ports):
                y = y0 + .62 * (y1 - y0)
                if R.random() < .8 and clear(u, y, .3) and inside(u, .3):
                    self.port(f, u, y, .17)
        if doors:
            for u in np.arange(2.7, d[-1] - 1, doors):
                if clear(u, y0 + 1.1, 1.) and inside(u, .5):
                    self.door(f, u, y0 + .25, open_=R.random() < .55)
        self.dress(f, d, y0, y1, material, lambda u, y, r: clear(u, y, r) and inside(u, r), eave)
        # the roof: a deck with an edge, sagging and holed
        z = steps(zw[0, 0] - eave * .6, zw[-1, 0] + eave * .6, 1.1)
        k = np.linspace(-1, 1, 13)
        half = np.interp(z, zw[:, 0], zw[:, 1]) + eave
        g = np.stack([k[None] * half[:, None], np.repeat(np.full((len(z), 1), y1 + .02), 13, 1), np.repeat(z[:, None], 13, 1)], -1)
        g[..., 1] += .05 * wob(g, 5, seed) - .16 * worn * (1 + wob(g, 3.6, seed + 4))
        w = self.eaten(seed + 9, .30 + .5 * worn, 5)
        self.sheet_(roof, g[:, ::-1], True, worn=w)
        self.sheet_("hole", (g - [0, .5, 0])[1:-1, 2:-2][:, ::-1], True)
        for q in (0, 12):
            e = g[:, q]
            self.sheet_(material, np.stack([e, e - [0, .14, 0]], 1), True)
            self.tufts(e - [0, .13, 0], int(len(z) * .9), .55, .022, (3, 8), .25)
            if self.beards:
                self.beard(e - [0, .13, 0], self.beards, 1.3)
            if rail:
                self.rail("iron", e, .95, 1.7, 3, 1 - rail)
        for q in (0, -1):
            self.sheet_(material, np.stack([g[q], g[q] - [0, .14, 0]], 1), True)
        return f, d

    def dress(self, f, d, y0, y1, material, clear, eave):
        """What is bolted to the wall of a deckhouse: the bar at its foot, cables on their clips, pipes, junction boxes, lamps, ladders, brackets under the roof."""
        R, L, h = self.rng, d[-1], y1 - y0
        near = np.unique(np.concatenate([d, steps(0, L, 2.)]))
        on = lambda u, y, out: (lambda c, a, b, n: c + n * out)(*self.frame_at(f, u, y))
        self.line(material, np.stack([on(min(max(u, .06), L - .06), y0 + .06, .03) for u in near]), .045, 4)
        for row in range(2):                                                                                      # cables, sagging where their clips have gone
            y, u = y1 - .28 - .13 * row, 0.3
            while u < L - 1:
                e = min(u + R.uniform(3, 9), L - .1)
                q = np.unique(np.concatenate([steps(u, e, .7), d[(d > u) & (d < e)]]))
                slack = np.clip(wob(np.stack([q, 0 * q + row, 0 * q], 1), 2.6, 5 + y0), 0, 1) * .35
                self.line("iron", np.stack([on(min(max(k, .06), L - .06), y - t, .05 + .2 * t) for k, t in zip(q, slack)]), R.choice([.014, .022, .03]), 4)
                u = e + R.uniform(.3, 3)
        for u in np.arange(R.uniform(.5, 1.5), L - .4, 1.45):
            if not clear(u, y1 - .3, .1):
                continue
            a, b = on(u, y1 - .06, .02), on(u, y1 - .06, max(eave - .08, .1))
            c = on(u, y1 - .10 - .7 * eave, .02)
            if eave > .3 and R.random() < .85:                                                                    # a bracket: web and flange
                self.sheet_(material, np.array([[a, b], [c, b]]), True)
                self.line(material, [c, b], .022, 4)
            k = R.random()
            if k < .16 and clear(u, y0 + h / 2, .25):                                                             # a pipe from deck to deck
                r, o = R.choice([.03, .045, .07]), R.uniform(.08, .14)
                self.line(R.choice(["iron", material]), [on(u, y0 + .05, o), on(u, y0 + h * .5, o), on(u, y1 - .05, o)], r, 7)
                for y in (y0 + .4, y1 - .5):
                    self.bar("iron", on(u, y - .03, o), on(u, y + .03, o), r * 1.6, 7)
            elif k < .34 and clear(u, y0 + 1.35, .3):                                                             # a box with its cable
                c, a, b, n = self.frame_at(f, u, y0 + R.uniform(1.1, 1.6))
                w, t = R.uniform(.09, .24), R.uniform(.12, .3)
                g = np.array([[c + a * x + b * y + n * z for y, z in ((-t, 0), (-t, .12), (t, .12), (t, 0))] for x in (-w, w)])
                self.sheet_("iron", g, True)
                for x in (-w, w):
                    self.sheet_("iron", np.array([[c + a * x + b * y + n * z for y in (-t, t)] for z in (0, .12)]), True)
                self.line("iron", [c + b * t + n * .05, on(u, y1 - .3, .05)], .012, 4)
            elif k < .42 and clear(u, y0 + h / 2, .35):                                                           # rungs
                for x in (-.2, .2):
                    self.line("iron", [on(u + x, y0 + .1, .16), on(u + x, y1 + .1, .16)], .022, 4)
                for y in np.arange(y0 + .3, y1, .32):
                    if R.random() < .9:
                        self.line("iron", [on(u - .2, y, .16), on(u + .2, y, .16)], .012, 4)
            elif k < .54 and clear(u, y1 - .75, .2):                                                              # a lamp in its cage
                c, a, b, n = self.frame_at(f, u, y1 - .75)
                t = np.linspace(0, TAU, 9)
                o = np.cos(t)[:, None] * a + np.sin(t)[:, None] * b
                self.sheet_("iron", np.stack([c + n * z + o * r for r, z in ((.13, 0), (.13, .05), (.09, .07), (.085, .16), (0, .2))], 1), True)

    def bulwark(self, line, h, material="hullgrey", every=1.1, seed=3, worn=.3, flare=0.):
        """The splinter shield of an open bridge or a gun tub: plate, rolled edge, stays inside. The line runs with the outside on its right."""
        p = np.asarray(line, float)
        d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        q = np.unique(np.concatenate([d, steps(0, d[-1], .8)]))
        p = np.stack([np.interp(q, d, p[:, k]) for k in range(3)], 1)
        t = np.gradient(p, axis=0)
        out = np.stack([-t[:, 2], 0 * q, t[:, 0]], 1)
        out /= np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-6)
        v = steps(0, h, .45)
        g = p[:, None] + v[None, :, None] * np.array([0, 1., 0]) + out[:, None] * (flare * v / h)[None, :, None]
        self.sheet_(material, g, True, worn=self.eaten(seed, worn, 3))
        self.line(material, g[:, -1], .035, 6)
        for k in range(1, len(q) - 1, max(1, round(every / .8))):
            self.sheet_(material, np.array([[p[k], p[k] - out[k] * .38], [g[k, -2], g[k, -2] - out[k] * .05]]), True)
        self.tufts(g[:, 0], len(q), .35, .02, (3, 7), .2)

    def frame_at(self, f, u, y, flip=True):
        """Origin and axes on a wall: along it, up, outwards."""
        c, n = f(np.float64(u), np.float64(y)), normal(f, np.float64(u), np.float64(y), flip)
        a = f(np.float64(u + .05), np.float64(y)) - f(np.float64(u - .05), np.float64(y))
        a /= np.linalg.norm(a)
        return c, a, np.cross(n, a) * (1 if np.cross(n, a)[1] > 0 else -1), n

    def port(self, f, u, y, r=.17, flip=True):
        """A round port: rim, sunken dark glass."""
        c, a, b, n = self.frame_at(f, u, y, flip)
        t = np.linspace(0, TAU, 12)
        o = np.cos(t)[:, None] * a + np.sin(t)[:, None] * b
        rows = [c + n * h + o * q * r for q, h in ((1.38, .0), (1.32, .045), (1.05, .05), (.98, -.0), (.96, .006))]
        g = np.stack(rows, 1)
        good = np.dot(np.cross(g[1, 2] - g[0, 2], g[0, 3] - g[0, 2]), n) > -1
        self.sheet_("iron", g if good else g[::-1])
        self.sheet_("hole", np.stack([c + n * .012 + o * .99 * r, c + n * .012 + 0 * o], 1), True)
        if self.rng.random() < .35:
            self.drips(c + n * .05 - b * r * 1.2 + a * self.rng.uniform(-.6, .6, (3, 1)) * r, .7, .02)

    def door(self, f, u, y, open_=True, w=.42, h=1.75, flip=True):
        c, a, b, n = self.frame_at(f, u, y + h / 2, flip)
        q = [(-w, -h / 2), (w, -h / 2), (w, h / 2), (-w, h / 2), (-w, -h / 2)]
        e = np.array([c + a * x + b * z + n * .03 for x, z in q])
        self.line("iron", e, .045, 5)
        flat = np.array([[c + a * x + b * z + n * .012 for z in (-h / 2, h / 2)] for x in (-w, w)])
        if open_:
            self.sheet_("hole", flat, True)
            s = self.rng.uniform(.5, 1.35)
            hinge = c - a * w + n * .05
            leaf = a * math.cos(s + .6) + n * math.sin(s + .6)
            g = np.array([[hinge + leaf * k * 2 * w + b * z * .97 for z in (-h / 2, 0, h / 2)] for k in (0, .5, 1)])
            self.sheet_("hullgrey", g, True)
        else:
            self.sheet_("hullgrey", flat + n * .02, True)
            for z in (-.6, .55):
                self.bar("iron", c - a * w * .8 + b * z + n * .06, c + a * w * .8 + b * z + n * .06, .02, 4)

    # --- fittings -------------------------------------------------------------------------------------------------------------
    def post(self, material, at, profile, n=14):
        """A turned body standing at a point; profile (radius, height) from below."""
        t, at, p = np.linspace(0, TAU, n + 1), np.asarray(at, float), np.asarray(profile, float)
        g = np.stack([p[None, :, 0] * np.cos(t)[:, None], np.repeat(p[None, :, 1], n + 1, 0), p[None, :, 0] * np.sin(t)[:, None]], -1) + at
        self.sheet_(material, g[::-1])

    def bollards(self, at, yaw=0., r=.21, h=.62, gap=.95):
        for s in (-1, 1):
            p = np.asarray(at, float) + [s * gap / 2 * math.sin(yaw), 0, s * gap / 2 * math.cos(yaw)]
            self.post("iron", p, [(r * 1.5, 0), (r * 1.4, .06), (r, .09), (r, h * .82), (r * 1.3, h * .88), (r * 1.25, h), (0, h + .03)], 12)

    def cowl(self, at, r=.32, h=.9):
        """A mushroom ventilator."""
        self.post("hullgrey", at, [(r * .62, 0), (r * .6, h * .7), (r * .62, h * .72), (r * 1.15, h * .74), (r * 1.12, h * .86), (r * .7, h), (0, h * 1.04)], 14)

    def hatch(self, at, w=.7, l=.9, h=.35, open_=False):
        x, y, z = at
        self.box_("hullgrey", (x, y + h / 2, z), (w, h / 2, l))
        self.box_("hole", (x, y + h + .005, z), (w * .86, .006, l * .88))
        if open_:
            self.box_("hullgrey", (x, y + h + l * .8, z - l), (w, l * .85, .04), kit.turn(-.35, "X"))
        else:
            self.box_("hullgrey", (x + .06, y + h + .05, z), (w, .035, l), kit.turn(self.rng.normal(0, .05), "Y"))

    def barrel(self, a, d, long, r0, r1, sleeve=.35):
        """A gun: jacket, tube, a slight swell and a true bore at the muzzle."""
        a, d = np.asarray(a, float), np.asarray(d, float) / np.linalg.norm(d)
        x = np.cross(d, [0, 1., 0]); x /= np.linalg.norm(x)
        y = np.cross(x, d)
        t = np.linspace(0, TAU, 17)
        o = np.cos(t)[:, None] * x + np.sin(t)[:, None] * y
        k = [(0, r0), (sleeve, r0 * .97), (sleeve + .004, r0 * .82), (.97, r1 * 1.02), (.975, r1 * 1.16), (1, r1 * 1.16), (1, r1 * .62), (.985, r1 * .6)]
        g = np.stack([a + d * long * q + o * r for q, r in k], 1)
        self.sheet_("iron", g[::-1])
        self.sheet_("hole", np.stack([a + d * long * .987 + o * r1 * .6, a + d * long * .987 + 0 * o], 1), True)
        return a + d * long

    def shell(self, material, rows, roof=None, holes=()):
        """Walls between outlines of the same number of corners, [(y, [(x, z) ...])], flat faces with sharp edges; the last one closed by a flat top."""
        P = [np.column_stack([np.array(q)[:, 0], np.full(len(q), y), np.array(q)[:, 1]]) for y, q in rows]
        mid = np.mean(np.concatenate(P), 0)
        for a, b in zip(P, P[1:]):
            for i in range(len(a)):
                j = (i + 1) % len(a)
                A, B, C, D = a[i], a[j], b[j], b[i]
                u, v = np.linspace(0, 1, 4), np.linspace(0, 1, 4)
                g = (1 - u)[:, None, None] * ((1 - v)[None, :, None] * A + v[None, :, None] * D) + u[:, None, None] * ((1 - v)[None, :, None] * B + v[None, :, None] * C)
                n = np.cross(g[-1, 0] - g[0, 0], g[0, -1] - g[0, 0])
                self.sheet_(material, g if n @ (g.mean((0, 1)) - mid) > 0 else g[::-1])
                e = np.stack([g[:, -1], g[:, 0]])
                self.seam(material, [D, C], .018)
                self.seam(material, [A, D], .018)
        if roof:
            top = P[-1]
            c = top.mean(0)
            k = np.linspace(0, 1, 4)
            loop = np.concatenate([top, top[:1]])
            g = c + (loop - c)[:, None] * k[None, :, None]
            n = np.cross(g[1, -1] - c, g[0, -1] - c)
            self.sheet_(roof, g if n[1] > 0 else g[::-1], True)
        return P
