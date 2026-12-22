"""The stern of the Titanic, the boilers beside it and the field of debris (docs/places.md).

    pip install bpy numpy
    python3 tools/places/titanic_stern.py [stern boilers debris]      # examples/places/models/titanic-<part>.glb

Surfaces, rusticles and the lines of the hull come from wrecks.py. Metres, +X port, +Y up, +Z to the bow, y = 0 is the mud.

What the expeditions describe (Mengot's survey of the stern, NOAA, WHOI, the mosaics of 2010) and what is built from it: about 105 m of hull
that stands on its keel, bent ten degrees to starboard under the second class entrance; decks A and B flat on D; the poop deck torn up, folded
back over the counter and hanging out behind it with its joists of 27 inches on top; the shell of the port side standing and leaning out, that
of the starboard side blown off and lying on the mud with its frames up; both reciprocating engines upright in the break without their forward
low pressure cylinders; wing propellers lifted by some twenty degrees, the middle one and the foot of the rudder buried. Engines: cylinders of 54, 84 and 97 inches,
75 inches of stroke, 30 feet high. Its look was compared by eye with the mosaics of 2010 and views of the scan of 2022; where a single plate or pipe lies is drawn, not surveyed.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math
import sys
from pathlib import Path

import numpy as np

sys.path[:0] = [str(Path(__file__).resolve().parent)]
import wrecks  # noqa: E402
from wrecks import kit, sm, wob  # noqa: E402

kit.MATERIALS["china"] = (14, (1., .98, .88))        # glazed ware does not rust: its own colour, nothing painted over it
H = 134.55                       # half the length of the ship
AFT, BREAK = -52., 53.           # the ends of the piece along z once it lies on the bed
clip, lerp = np.clip, lambda a, b, t: a + (b - a) * t
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
crease = lambda p, wave, seed: 1 - 2.4 * np.abs(wob(p, wave, seed))       # like bent plate: flat fields that meet in sharp folds
sink = lambda z: 5.0 - .030 * (np.asarray(z, float) - AFT)                # how deep the keel stands in the mud


def whole(worn, start=None):
    """Lets go of what the holes have cut off from the rest: nothing floats beside a plate. The largest piece stays, or the pieces `start` touches."""
    on = worn < .5
    seen, best = np.zeros_like(on), np.zeros_like(on)
    for i, j in np.argwhere(on if start is None else on & start):
        if seen[i, j]:
            continue
        piece, edge = np.zeros_like(on), [(i, j)]
        piece[i, j] = True
        while edge:
            a, b = edge.pop()
            for c, d in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                if 0 <= c < on.shape[0] and 0 <= d < on.shape[1] and on[c, d] and not piece[c, d]:
                    piece[c, d] = True
                    edge.append((c, d))
        seen |= piece
        best = best | piece if start is not None else (piece if piece.sum() > best.sum() else best)
    near = best.copy()
    for a in (0, 1):
        for d in (-1, 1):
            q = np.roll(best, d, a)
            near |= q
    return np.where(best, worn, np.where(near, np.maximum(worn, .8), 1.))


class Stern(wrecks.Ship):
    """Batches of the things a broken ship is full of. A back face is drawn too, so a plate needs one sheet."""

    clean = .45                  # how much less mud lies here than on a quiet deck: goes below zero in the place of the height over the keel

    def tris(self, material, pos, nrm, rise=None, worn=None):
        if rise is None and material not in ("mud", "hole", "drip", "fresh"):
            rise = np.full(len(pos), -self.clean)
        for part in self.parts.get(material, ()):                          # one array instead of thousands of single points
            if len(part) > 64:
                part[:] = [self.flat(part)]
        super().tris(material, pos, nrm, rise, worn)

    def grow(self, kind, at, size, out=None, m="drip"):
        """Rust hangs straight down whichever way the thing it grew on lies."""
        f, self.frame = np.array(self.frame), kit.Matrix.Identity(4)
        at = np.asarray(at, float).reshape(-1, 3) @ f[:3, :3].T + f[:3, 3]
        size, out = np.broadcast_to(np.asarray(size, float), (len(at), 3)), None if out is None else np.broadcast_to(np.asarray(out, float) @ f[:3, :3].T, (len(at), 3))
        # The mosaics show ochre and orange side by side, in patches some metres wide, with pale silted ones between.
        hue = wob(at, 6, 88) + .5 * wob(at, 1.7, 89) + self.rng.normal(0, .25, len(at)) if m == "drip" else np.zeros(len(at))
        for name, k in (("fresh", hue > .18), ("pale", hue < -.75), ("drip", (hue <= .18) & (hue >= -.75))) if m == "drip" else ((m, hue == 0),):
            if k.any():
                super().grow(kind, at[k], size[k], None if out is None else out[k], name)
        self.frame = kit.Matrix(f.tolist())

    def grid(self, material, g, worn=None, rise=None, flip=False):
        """A smooth sheet (a, b, 3); worn (a, b): 0 sound, 1 gone, the shader tears the edge between; rise (a, b): metres above the keel."""
        n = unit(np.cross(np.gradient(g, axis=0), np.gradient(g, axis=1))) * (-1 if flip else 1)
        q = lambda a: np.stack([a[:-1, :-1], a[1:, :-1], a[1:, 1:], a[:-1, :-1], a[1:, 1:], a[:-1, 1:]], 2)
        P, N = q(g), q(n)
        w = None if worn is None else q(worn[..., None])[..., 0]
        r = None if rise is None else q(rise[..., None])[..., 0]
        if w is not None:
            k = w.min(-1) < .93
            P, N, w, r = P[k], N[k], w[k], None if r is None else r[k]
        if flip:
            P, N = P[..., ::-1, :], N[..., ::-1, :]
            w, r = None if w is None else w[..., ::-1], None if r is None else r[..., ::-1]
        self.tris(material, P.reshape(-1, 3), N.reshape(-1, 3), None if r is None else r.reshape(-1), None if w is None else w.reshape(-1))

    def beams(self, material, P, up, h=.25, b=.09, keep=None):
        """Channel bars along polylines P (k, n, 3), their webs along `up`: every deck and side of the ship hung on them."""
        P = np.asarray(P, float)
        k, n = P.shape[:2]
        T = unit(np.gradient(P, axis=1))
        S = unit(np.cross(T, np.broadcast_to(np.asarray(up, float), P.shape)))
        U = np.cross(S, T)
        h, b = (np.broadcast_to(a[:, None] if a.ndim == 1 else a, (k, n))[..., None] for a in (np.asarray(h, float), np.asarray(b, float)))
        e = [P + S * b + U * h / 2, P + U * h / 2, P - U * h / 2, P + S * b - U * h / 2]
        keep = np.ones((k, n - 1), bool) if keep is None else keep
        for (a, c), nn in zip(((0, 1), (1, 2), (2, 3)), (U, -S, -U)):
            q = np.stack([e[a][:, :-1], e[c][:, :-1], e[c][:, 1:], e[a][:, :-1], e[c][:, 1:], e[a][:, 1:]], 2)[keep]
            m = np.stack([nn[:, :-1], nn[:, :-1], nn[:, 1:], nn[:, :-1], nn[:, 1:], nn[:, 1:]], 2)[keep]
            f = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
            bad = (f * m[:, 0]).sum(-1) < 0
            q[bad] = q[bad][:, ::-1]
            self.tris(material, q.reshape(-1, 3), m.reshape(-1, 3))

    def pipes(self, material, P, r, sides=6):
        """Round bars along polylines P (k, n, 3) of radius r (k,) or (k, n)."""
        P = np.asarray(P, float)
        T = unit(np.gradient(P, axis=1))
        a = unit(np.cross(T, np.where(np.abs(T[..., 1:2]) < .85, [[[0, 1., 0]]], [[[1., 0, 0]]])))
        b = np.cross(T, a)
        t = np.arange(sides + 1) / sides * math.tau
        o = a[:, :, None] * np.cos(t)[:, None] + b[:, :, None] * np.sin(t)[:, None]
        r = np.asarray(r, float)
        r = np.broadcast_to(r[..., None] if r.ndim == 1 else r, P.shape[:2])
        g = P[:, :, None] + r[:, :, None, None] * o
        q = lambda a: np.stack([a[:, :-1, :-1], a[:, 1:, 1:], a[:, 1:, :-1], a[:, :-1, :-1], a[:, :-1, 1:], a[:, 1:, 1:]], 3).reshape(-1, 3)
        self.tris(material, q(g), q(o))

    def prism(self, material, a, b, wa, wb, up=(0, 0, 1)):
        """A four sided bar from a to b with the half widths wa and wb: castings of the engines."""
        a, b, up = (np.asarray(v, float) for v in (a, b, up))
        t = unit(b - a)
        s = unit(np.cross(t, up))
        u = np.cross(s, t)
        c = [[p + s * i * w[0] + u * j * w[1] for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for p, w in ((a, wa), (b, wb))]
        P, N = [], []
        for i in range(4):
            j = (i + 1) % 4
            P += [c[0][i], c[0][j], c[1][j], c[0][i], c[1][j], c[1][i]]
            N += [unit(np.cross(c[0][j] - c[0][i], c[1][i] - c[0][i]))] * 6
        for f, n in ((c[0], -t), (c[1][::-1], t)):
            P += [f[0], f[1], f[2], f[0], f[2], f[3]]
            N += [n] * 6
        self.tris(material, np.array(P), np.array(N))

    def scraps(self, C, size, lean=.35, seed=0, materials=("rust", "rust", "rustpale", "iron")):
        """Torn, crumpled plates at the points C."""
        r = self.rng
        for c, s in zip(np.asarray(C, float), np.broadcast_to(size, len(C))):
            t = r.uniform(0, math.tau)
            d = np.array([math.cos(t), r.normal(0, lean), math.sin(t)])
            e = unit(np.cross(d, unit(np.array([r.normal(0, lean), 1, r.normal(0, lean)])))) * r.uniform(.35, .9)
            k = 6 if s < 1.2 else 10
            u, v = np.meshgrid(np.linspace(-1, 1, k), np.linspace(-1, 1, k), indexing="ij")
            g = (u[..., None] * d + v[..., None] * e) * s
            roll = r.normal(0, .55)
            g += c + np.array([0, 1, 0]) * (s * (roll * u ** 2 + .22 * crease(g, 1.5 * s, r.uniform(0, 90)) + .10 * wob(g, .8 * s, r.uniform(0, 90))))[..., None]
            self.grid(materials[r.integers(len(materials))], g, worn=clip(.10 + .62 * np.maximum(np.abs(u), np.abs(v)) ** 3, 0, 1))

    def litter(self, C, long, kinds=(.45, .8), lean=.25):
        """Bent bars and pipes lying at the points C: channels, pipes, wires in the given shares."""
        r, C = self.rng, np.asarray(C, float)
        n = len(C)
        d = unit(np.stack([r.normal(size=n), r.normal(0, lean, n), r.normal(size=n)], 1)) * (np.broadcast_to(long, n) * r.uniform(.25, 1, n))[:, None]
        t = np.linspace(-1, 1, 7)
        bow = np.cumsum(np.cumsum(r.normal(0, .05, (n, 7, 3)) * r.gamma(.8, 1., (n, 1, 1)), 1), 1)
        bow -= bow.mean(1, keepdims=True)
        P = C[:, None] + d[:, None] * t[None, :, None] + bow * np.linalg.norm(d, axis=1)[:, None, None]
        k = r.random(n)
        a, b = k < kinds[0], (k >= kinds[0]) & (k < kinds[1])
        if a.any():
            j = a.sum()
            torn = np.ones((j, 7))                                     # the ends are torn, not sawn
            torn[:, 0], torn[:, -1], torn[:, 1] = r.uniform(.3, 1, j), r.uniform(.3, 1, j), r.uniform(.8, 1, j)
            for q in P[a][r.random(j) < .3]:
                if q[3, 1] > 1.5:
                    self.hang(q, 2, .8)
            self.beams("rust", P[a], unit(np.stack([r.normal(0, .7, j), np.ones(j), r.normal(0, .7, j)], 1))[:, None], r.uniform(.09, .24, j)[:, None] * torn, r.uniform(.05, .1, j)[:, None] * torn)
        if b.any():
            self.pipes("iron", P[b], r.uniform(.03, .11, b.sum()))
        if (~a & ~b).any():
            q = P[~a & ~b]
            self.pipes("rustpale", q + r.normal(0, .06, q.shape), r.uniform(.010, .022, len(q)), 4)

    def lumps_at(self, C, a, n=6):
        """Rivet heads of radius a at the points C, round whichever way they look."""
        v = np.array([[1, 0, 0], [0, 1, 0], [0, 0, 1], [-1, 0, 0], [0, -1, 0], [0, 0, -1.]])
        f = np.array([(0, 1, 2), (1, 3, 2), (3, 4, 2), (4, 0, 2), (1, 0, 5), (3, 1, 5), (4, 3, 5), (0, 4, 5)]).reshape(-1)
        C = np.asarray(C, float)
        self.tris("rust", (C[:, None] + v[f][None] * a).reshape(-1, 3), np.tile(v[f], (len(C), 1)))

    def scale(self, C, out=None, big=.16, few=1.):
        """Scale on a casting: most of it finger-thick crumbs, few pieces large, in patches, never one size."""
        r, C = self.rng, np.asarray(C, float).reshape(-1, 3)
        k = r.random(len(C)) < few * clip(.35 + 1.2 * wob(C, .9, 61) + .6 * wob(C, .3, 62), 0, 1)
        out = None if out is None else np.broadcast_to(np.asarray(out, float), C.shape)[k]
        C, n = C[k], int(k.sum())
        a = (.018 + (big - .018) * r.random(n) ** 4)[:, None] * np.stack([r.uniform(.7, 2.2, n), r.uniform(.6, 1.8, n), r.uniform(.25, .7, n)], 1)
        o = out
        kind = r.random(n)
        for name, q in (("crust", kind < .72), ("clump", (kind >= .72) & (kind < .84)), ("lump", kind >= .84)):
            if q.any():
                self.grow("crust" if name == "lump" else name, C[q], a[q] * ([1.3, 1.2, .5] if name == "lump" else [1, 1, 1]), None if o is None else o[q], "drip")

    def clay(self, g, flip=False):
        """A bank of clay (a, b, 3). Where it runs out on the bed it frays into tongues and crumbs, so no line shows where it ends."""
        thin = .085 + .075 * wob(g, 1.7, 63) + .055 * wob(g, .6, 64)
        w = clip(.5 + (thin - g[..., 1]) * 5.5, 0, 1)
        self.grid("mud", g, np.where(w > .62, 1, w), flip=flip)                  # what is torn away whole would still throw a shadow
        r, (a, b) = self.rng, g.shape[:2]
        n = a * b // 2
        i, j = r.integers(0, a, n), r.integers(0, b, n)
        q = g[i, j] + np.stack([r.normal(0, .25, n), 0 * i, r.normal(0, .25, n)], 1)
        k = np.abs(g[i, j, 1] - .06) < r.uniform(.02, .22, n)
        q, n = q[k], int(k.sum())
        size = .012 + .10 * r.random(n) ** 7
        q[:, 1] = np.maximum(q[:, 1], .0)
        self.grow("lump", q, np.stack([size * r.uniform(.8, 1.6, n), size * r.uniform(.45, .9, n), size * r.uniform(.8, 1.6, n)], 1), None, "mud")

    def hang(self, line, count, long, thick=.04):
        self.tufts(np.asarray(line, float), count, long, thick, (3, 8))


# ---------------------------------------------------------------- the lie of the wreck
def top_of(z):
    """Height of the uppermost deck over the mud: the counter keeps its shape, the middle is flat on D-deck, the engine room is open."""
    return np.interp(z, [-54, -44, -37, -31, -25, -16, -8, 2, 10, 18, 25, 30, 35, 41], [16.4, 15.6, 14.6, 12.4, 9.8, 8.8, 9.6, 10.8, 11.6, 10.9, 9.9, 8.6, 5.8, 2.8])


def counter(v, t):
    """How far the after end lies forward of the taffrail: v is the share of the depth, t the share of the way to the break."""
    return (13.45 * (1 - clip(v / .62, 0, 1)) ** 1.6 + 4.6 * sm(1.02, .50, v)) * np.maximum(1 - t, 0) ** 1.5


def half_at(m, z, y=9.):
    """Half the width of the hull at the height y over the mud."""
    z = np.asarray(z, float)
    v = clip((y + sink(z)) / m.top(clip(m.s_of(z - H - AFT), -1, 1)), .02, 1.)
    t = np.broadcast_to((z - AFT) / 105, np.broadcast(z, v).shape)
    for _ in range(12):
        t = clip(lerp(t, (z - AFT - counter(v, t)) / 105, .7), 0, 1)
    return m.half(clip(m.s_of(AFT + t * 105 - H - AFT), -.9995, 1), v) * (t > 0)


def shell(m):
    """The two sides. Port stands and leans out towards the break, starboard is a stub forward of the second class entrance."""
    z = np.arange(AFT, BREAK + .1, .62)
    y0 = np.linspace(-1.2, 19.5, 40)
    for side in (1, -1):
        s = clip(m.s_of(z - H - AFT), -.9995, 1)
        Y = y0[None] + 0 * z[:, None]
        v = clip((Y + sink(z)[:, None]) / m.top(s)[:, None], .01, 1.)
        a = np.linspace(-1, float(m.s_of(BREAK - H - AFT)), len(z))
        p = m.at_(a[:, None], v, 1)
        X, Zz = p[..., 0], z[:, None] + counter(v, (z[:, None] - AFT) / 105)
        q = np.stack([X * side, Y, Zz], -1)
        # What is left of it: a ragged upper edge, holes, and the starboard side gone in the middle.
        edge = np.interp(Zz, [-52, -36, -30, -22, -5, 10, 25, 40, 53], [18.6, 17.4, 14.5, 10.8, 10.2, 12.6, 12.2, 10.6, 7.5] if side > 0 else [18.6, 17.0, 12.8, 9.4, 7.4, 4.8, 3.4, 2.6, 1.2])
        over = Y - edge - 2.2 * wob(q * [0, .25, 1], 13, 21 + side) - 1.3 * wob(q, 4.6, 24 + side)
        worn = clip(.5 + over * .6, 0, 1)
        hole = wob(q, 9.5, 41 + side) + .7 * wob(q, 3.4, 44 + side) - lerp(1.32, .92, sm(-30, 40, Zz))
        worn = np.maximum(worn, clip(.5 + hole * 1.6, 0, 1))
        worn = np.maximum(worn, clip(.5 + .24 * (Zz - BREAK + 5.5 + 3.4 * wob(q * [0, 1, .3], 7, 31 + side) + 1.2 * wob(q, 2.6, 33 + side)), 0, 1) * (Zz > 30))
        worn = whole(worn, Y < .3)
        # The lean: columns turn outwards from a hinge above the mud.
        lean = np.interp(Zz[:, :1], [-52, -34, -24, 0, 20, 53], [0, .02, .16, .22, .34, .62] if side > 0 else [0, .02, .24, .42, .8, 1.1]) + .16 * wob(np.stack([0 * z, 0 * z, z], -1), 19, 5 + side)[:, None] * sm(-34, -20, Zz[:, :1])
        phi = lean * sm(.5, 9, Y) + .10 * sm(2, 9, Y) * wob(q, 7, 9) * sm(-38, -22, Zz)
        dy = np.gradient(Y, axis=1)
        dx = np.gradient(X, axis=1)
        X2 = X[:, :1] + np.cumsum(dx * np.cos(phi) + dy * np.sin(phi), 1) - dx[:, :1]
        Y2 = Y[:, :1] + np.cumsum(dy * np.cos(phi) - np.clip(dx, -.2, .3) * np.sin(phi), 1) - dy[:, :1]
        # Dents: the water pressed the plates in between the frames, deep bowls on the after half of starboard.
        bowl = np.maximum(wob(q, 11, 61 + side) - .15, 0) * (1.9 if side < 0 else 1.1) * sm(-50, -40, Zz) + .16 * np.maximum(crease(q, 5.2, 63 + side), -.4) + .05 * wob(q, 1.9, 66)
        X2 = X2 - bowl * np.minimum(1, X / 3)
        g = np.stack([X2 * side, Y2, Zz + .25 * wob(q, 6, 67)], -1)
        up = Y + sink(z)[:, None]
        m.grid("rust", g, worn, rise=up, flip=side < 0)
        m.shells[side] = (g, worn, Zz[:, 0])
        # Frames, .91 m apart, stand on where the plates are torn away from them.
        k = np.arange(1, len(z) - 1, 1.47).astype(int)
        end = np.array([np.argmax(w > .62) if (w > .62).any() else len(w) - 1 for w in worn[k]])
        n = 10
        t = np.stack([np.linspace(max(e - 9, 0), min(e + m.rng.integers(0, 2 if z[q] < -31 else 6), 39), n) for q, e in zip(k, end)])
        i = np.floor(t).astype(int).clip(0, 38)
        f = (t - i)[..., None]
        F = g[k[:, None], i] * (1 - f) + g[k[:, None], i + 1] * f - np.array([side * .14, 0, 0])
        F[..., 2] += np.cumsum(m.rng.normal(0, .05, (len(k), n)), 1) * np.linspace(0, 1.6, n)
        F[..., 0] += np.cumsum(m.rng.normal(0, .05, (len(k), n)), 1) * np.linspace(0, 1.8, n)
        m.beams("rust", F, [side, 0, 0], .24, .10)
        for row in range(5, 34, 4):                                    # rust hangs under the laps of the strakes
            line, ok = g[:, row] + [side * .04, 0, 0], worn[:, row] < .35
            for a in np.split(np.arange(len(z)), np.nonzero(np.diff(ok.astype(int)))[0] + 1):
                if ok[a[0]] and len(a) > 4:
                    m.hang(line[a], max(1, int(len(a) * .22)), 1.4)
                    m.aprons(line[a], side, max(1, int(len(a) * .30)), (.5, 1.7))
        # Round the counter the rust is no tuft here and there but a curtain, under the sheer and again under a lap lower down.
        for row, count, size in ((33, 210, (1.0, 2.9)), (31, 90, (.6, 1.8)), (25, 120, (.5, 1.7))):
            line, ok = g[:78, row] + [side * .06, 0, 0], worn[:78, row] < .4
            for a in np.split(np.arange(78), np.nonzero(np.diff(ok.astype(int)))[0] + 1):
                if ok[a[0]] and len(a) > 4:
                    m.aprons(line[a], side, int(len(a) / 78 * count), size)
                    m.hang(line[a], int(len(a) / 78 * count * .5), size[1] * .8, .05)
        rim = np.array([g[i_, max(np.argmax(w > .5) - 1, 0)] for i_, w in enumerate(worn)])
        m.hang(rim, 150, 1.5)
        # Portholes in the rows of D, E and F that still have plates round them.
        for y_ in (3.6, 6.3, 9.1, 11.9, 14.6):
            r_ = int(np.interp(y_, y0, np.arange(40)))
            for i_ in range(3, len(z) - 3, 4):
                if worn[i_, r_] < .2 and m.rng.random() < .85:
                    port(m, g, i_, r_, side)


def port(m, g, i, j, side, r=.17):
    c = g[i, j]
    u, w = unit(g[i + 1, j] - g[i - 1, j]), unit(g[i, j + 1] - g[i, j - 1])
    n = np.cross(u, w)
    n = n if n[0] * side > 0 else -n
    t = np.arange(13) / 12 * math.tau
    o = np.cos(t)[:, None] * u + np.sin(t)[:, None] * w
    ring = c + n * .03 + r * o
    m.tris("hole", np.stack([np.repeat((c + n * .03)[None], 12, 0), ring[:-1], ring[1:]], 1).reshape(-1, 3), np.repeat(n[None], 36, 0))
    q = np.array([[.95, .02], [1.02, .08], [1.25, .08], [1.38, 0]])
    m.sheet_("iron", c + r * q[None, :, :1] * o[:, None] + q[None, :, 1:] * n)


DECKS = ((0., 0., 12, 30.), (.85, .3, 10, 33.), (1.9, .0, 8, 36.), (3.1, .2, 6, 38.), (4.6, .5, 5, 40.), (6.4, .8, 4, 41.))


def deck_at(m, k, u, z):
    """The surface of the deck k: u from -1 (starboard) to 1 (port), z along the wreck; the uppermost is 0."""
    drop, out, _, end = DECKS[k]
    p = np.stack([u * 13, 0 * u + k * 7., z], -1)
    rough = .12 + .88 * sm(-40, -22, z)
    y = top_of(z) - drop * (1 + .25 * wob(p, 21, 90 + k))
    y = y + rough * (1.05 * wob(p, 15, 11 + k) + .62 * crease(p, 9.5, 21 + k) + .24 * crease(p, 4.1, 31 + k)) + .10 * wob(p, 3.1, 41 + k)
    w = half_at(m, z, np.minimum(y, 13.)) * .97 + rough * (out + .9 * wob(p, 12, 51 + k))
    x = u * np.maximum(w, .3)
    # Edges droop, more to starboard where nothing holds them; the forward end hangs into the engine room.
    side = sm(.55, 1.08, np.abs(u)) * rough
    y = y - side * np.where(u < 0, 2.6, 1.0) * (1 + .8 * wob(p, 8, 61 + k))
    y = y - 2.8 * sm(end - 7, end + 2, z) * (1 + .5 * wob(p, 6, 71 + k))
    x = x - 3.2 * rough * sm(-8, 6, z) * sm(30, 18, z) * (1 if k < 3 else .3) * -1        # A and B went over to port by some four metres
    return np.stack([x, np.maximum(y, .15 + .1 * k), z + rough * 1.1 * wob(p, 7, 81 + k)], -1)


def deck_worn(k, u, z):
    p = np.stack([u * 13, 0 * u + k * 7., z], -1)
    end = DECKS[k][3]
    a = .75 * wob(p, 10, 101 + k) + .55 * wob(p, 3.7, 111 + k)
    a = a + 1.0 * sm(end - 13, end, z) - lerp(.95, (.62, .8, 1., 1.1, 1.2, 1.3)[k], sm(-40, -24, z)) + .55 * sm(.8, 1.05, np.abs(u)) * sm(-40, -26, z)
    for hz, hx, rz, rx in ((-22., .0, 3.2, .22), (-10., .0, 3.0, .22), (26.5, .0, 4.2, .28)):               # hatches 5 and 6, the turbine uptake
        a = np.maximum(a, 1.6 * (1.15 - np.hypot((z - hz) / rz, (u - hx) / rx)) if k < 4 else -9)
    return clip(.5 + .8 * a, 0, 1)


def decks(m):
    r = m.rng
    for k, (drop, out, _, end) in enumerate(DECKS):
        a = (-40. if k else -51.5) if k < 4 else -34.
        step = (.55, .75, 1., 1.3, 1.5, 1.5)[k]
        z = np.arange(a, end + 1.5, step)
        for u in ((np.linspace(-1, 1, (49, 37)[k]),) if k < 2 else (np.linspace(-1, -.42, 9), np.linspace(.42, 1, 9))):
            U, Z = np.meshgrid(u, z, indexing="xy")
            m.grid("rust" if k else "rustpale", deck_at(m, k, U, Z), whole(deck_worn(k, U, Z)), flip=True)
        # Joists, 27 inches apart, under the plates; they reach on past the tear and bend there.
        zb = np.arange(a, end + 2.5, .69 if k < 3 else 1.38)
        zb = zb + r.normal(0, .05, len(zb))
        n = 25 if k < 1 else 17
        U, Z = np.meshgrid(np.linspace(-1.02, 1.02, n), zb, indexing="xy")
        P, W = deck_at(m, k, U, Z), deck_worn(k, U, Z)
        gone = clip((W - .5) * 2, 0, 1)
        P[..., 1] -= .16 + gone * r.uniform(0, 1.3, (len(zb), 1))
        P[..., 2] += gone * np.cumsum(r.normal(0, .16, P.shape[:2]), 1)
        keep = (W[:, 1:] + W[:, :-1]) / 2 < r.uniform(.55, .95, (len(zb), 1))
        if k > 1:
            keep &= np.abs(U[:, 1:] + U[:, :-1]) / 2 > .40
        m.beams("rust", P, [0, 1, 0], .25, .09, keep)
        for side in (-1, 1) if k < 4 else ():
            e = deck_at(m, k, np.full(140, side * .97), np.linspace(a + 2, end - 2, 140))
            m.hang(e, 70 if k < 2 else 50, 1.2)
        i = r.choice(np.argwhere((W > .45) & (W < .6) & (np.abs(U) > (.6 if k > 1 else 0))), 150 if k < 2 else 60)
        for q in P[i[:, 0], i[:, 1]]:                                 # tufts on the torn ends
            m.hang(np.stack([q - [.4, 0, 0], q + [.4, 0, 0]]), 1, 1.3, .034)
    # The dark between the decks.
    z, q = np.linspace(-47, 31, 60), np.linspace(-1, 1, 25)
    Q, Z = np.meshgrid(q, z, indexing="xy")
    roof = np.maximum(top_of(Z) - 5.4, .2)
    y = -.6 + (roof + .6) * clip((1 - np.abs(Q)) / .55, 0, 1)
    inner = np.maximum(half_at(m, Z, np.maximum(y, -.6)) * .88 - .25, 0) * clip(np.abs(Q) / .45, 0, 1)
    m.grid("hole", np.stack([np.sign(Q) * inner, y, Z], -1), flip=True)
    # What shows through the torn decks: the next deck down, crumpled and silted, with everything that fell on it.
    U, Z = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(-45, 30, 131), indexing="xy")
    roof = np.maximum(top_of(Z) - 5.4, .2)
    c = np.stack([U * 12, 0 * U, Z], -1)
    g = np.stack([U * np.maximum(half_at(m, Z, roof) * .88 - .3, 0), roof + .35 + .45 * np.maximum(crease(c, 6, 241), -.4) + .25 * wob(c, 2.4, 242), Z], -1)
    m.grid("rust", g, clip(.12 + .5 * wob(c, 5, 243), 0, .75), flip=True)
    i = r.integers(0, len(g), 330), r.integers(3, 38, 330)
    m.scraps(g[i][:90] + [0, .35, 0], .3 + 1.3 * r.random(90) ** 2, .6)
    m.litter(g[i][90:] + [0, .3, 0], r.uniform(.6, 3.6, 240), lean=.45)


def poop(m):
    """The poop deck, torn up from its forward edge and folded back over the counter, its underside with the joists to the light."""
    path = np.array([[-34.5, 13.4], [-36.3, 15.3], [-38.8, 16.7], [-43., 17.4], [-47.5, 17.6], [-51., 17.4], [-53.6, 16.5], [-55.4, 14.4]])
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
    def at(t, u, lift=0.):
        p = np.stack([np.interp(t * d[-1], d, path[:, i]) for i in (0, 1)], -1)
        q = np.stack([np.interp(np.minimum(t + .02, 1.04) * d[-1], d, path[:, i], right=path[-1, i] + (-.4, -.5)[i]) for i in (0, 1)], -1) - p
        n = unit(np.stack([q[..., 1], -q[..., 0]], -1))
        w = np.interp(t, [0, .3, .7, 1], [12.2, 11.9, 10.8, 8.4])
        c = np.stack([u * 12, 0 * u, t * 28], -1)
        wave = .35 * wob(c, 13, 3) + .22 * crease(c, 11, 5) + .10 * wob(c, 5, 6) - 1.5 * np.abs(u) ** 3 * sm(.35, .8, t) + .9 * np.abs(u) ** 2.5 * sm(.5, .1, t)
        return np.stack([u * w + .5 * wob(c, 9, 8), p[..., 1] + wave + n[..., 1] * lift, p[..., 0] + n[..., 0] * lift + .5 * wob(c, 7, 9)], -1)
    def worn(t, u):
        c = np.stack([u * 12, 0 * u, t * 28], -1)
        return clip(.5 + .8 * (.8 * wob(c, 9, 13) + .6 * wob(c, 3.1, 14) - 1.35 + 1.0 * sm(.8, 1.02, np.abs(u)) + 1.1 * sm(.82, 1., t)), 0, 1)
    T, U = np.meshgrid(np.linspace(0, 1, 60), np.linspace(-1, 1, 45), indexing="ij")
    m.grid("rustpale", at(T, U), worn(T, U))
    T, U = np.meshgrid(np.arange(.01, 1.03, .69 / d[-1]), np.linspace(-1.03, 1.03, 31), indexing="ij")
    P, W = at(T, U, .15), worn(T, U)
    gone = clip((W - .5) * 2, 0, 1)
    P[..., 1] += np.cumsum(m.rng.normal(0, .10, W.shape), 1) * gone
    P[..., 2] += np.cumsum(m.rng.normal(0, .14, W.shape), 1) * gone
    m.beams("rust", P, [0, 1, 0], .25, .09, (W[:, 1:] + W[:, :-1]) / 2 < m.rng.uniform(.6, .99, (len(T), 1)))
    for u in (-.62, -.2, .2, .62):                                     # the girders across them
        t = np.linspace(.02, .95, 40)
        m.beams("rust", at(t, 0 * t + u, .34)[None], [0, 1, 0], .36, .13)
    for u in (-.98, .98):
        t = np.linspace(.1, .97, 60)
        m.hang(at(t, 0 * t + u), 60, 1.8, .036)
    u = np.linspace(-.95, .95, 40)
    m.hang(at(0 * u + .96, u), 70, 2.3, .038)
    rail = at(np.linspace(.35, .9, 24), np.full(24, .99))
    m.old_rail(rail - [0, 1.1, 0], gone=.35, lumps=1)


def after_end(m):
    """Rudder, its post, and the wing propellers on shafts that the fall bent upwards."""
    z, y = np.meshgrid(np.linspace(-4.4, 0, 9), np.linspace(-1, 5.4, 10), indexing="ij")
    with m.at(kit.move(0, 0, -45.2) @ kit.turn(.62, "Y")):              # put over by 35 degrees, most of it deep in the clay
        for s in (-1, 1):
            g = np.stack([s * .26 * np.sqrt(clip(1 - ((z + 1.4) / 3.1) ** 2, .02, 1)) + .05 * wob(np.stack([0 * z, y, z], -1), 3, 2), y, z], -1)
            m.grid("rust", g, clip(.1 + .75 * wob(g, 4.5, 77) + .5 * sm(4.4, 5.4, y), 0, .9), flip=s > 0)
        m.hang(np.stack([0 * z[:, 0], 0 * z[:, 0] + 5.0, z[:, 0]], 1), 14, .9)
    for q in np.arange(.4, 7, 1.7):
        m.box_("rust", (0, q, -45.3), (.34, .20, .62))
    m.prism("rust", (0, -1, -44.4), (0, 9.5, -44.0), (.32, .55), (.30, .5))
    r = 3.58                                                            # 23 feet 6 inches
    for s in (-1, 1):
        a, b = np.array([s * 4.8, -.6, -21.]), np.array([s * 8.2, 2.4, -36.4])
        t = np.linspace(0, 1, 9)[:, None]
        m.pipes("rust", (a + (b - a) * t - np.array([0, .35, 0]) * np.sin(t * math.pi))[None], np.linspace(1.5, .72, 9)[None], 18)
        ax = unit(b - a)
        with m.at(kit.move(*b) @ kit.aim(ax)):
            m.lathe("bronze", [(0, -.5), (.72, -.45), (.80, .0), (.74, .8), (.52, 1.25), (.22, 1.55), (0, 1.62)], 48)
            m.ring("iron", (0, -.42, 0), .74, .06, n=24, m=6)
            for k in range(3):
                q = math.tau * k / 3 + (.5 if s > 0 else 1.1)
                blade(m, q, r, s)
                for j in range(7):                                      # the blades are bolted to the boss
                    w = q + (j - 3) * .13
                    m.lathe("bronze", [(0, 0), (.055, 0), (.055, .07), (0, .08)], 6, (math.sin(w) * (.70 - .05 * (j % 2)), .12 + .5 * (j % 2), math.cos(w) * (.70 - .05 * (j % 2))), (math.sin(w), 0, math.cos(w)))


def blade(m, angle, r, hand):
    """One blade in the frame of its shaft (y along it): broad and round, thick at the root, twisted by its pitch."""
    k, c = np.linspace(.17, 1, 15), np.linspace(-1, 1, 13)
    wide = .27 * r * np.sin(clip((k - .05) / .95, 0, 1) ** .85 * math.pi * .985) ** .55 + .02
    pitch = np.arctan(10.7 / (math.tau * np.maximum(k * r, .5)))       # 35 feet
    for face in (-1, 1):
        thick = (.17 * (1 - k) + .018)[:, None] * np.sqrt(clip(1 - c[None] ** 2, 0, 1)) * face
        s, n = wide[:, None] * c[None], thick
        p, q = pitch[:, None] * hand, k[:, None] * r
        tang, ax = s * np.cos(p) - n * np.sin(p), .35 + s * np.sin(p) + n * np.cos(p) - .06 * q
        a = angle + tang / np.maximum(q, .7)
        g = np.stack([np.sin(a) * q, ax, np.cos(a) * q], -1)
        m.grid("bronze", g, flip=face > 0)


# ---------------------------------------------------------------- the engines
def cylinder(m, r, z, y0, high, lag=True):
    """A cylinder with flanges, studs, a domed cover and what is left of its lagging."""
    m.lathe("iron", [(0, y0 - .35), (r * .38, y0 - .35), (r * .42, y0 - .05), (r * 1.10, y0), (r * 1.10, y0 + .13), (r, y0 + .17), (r, y0 + high * .48), (r * 1.035, y0 + high * .49), (r * 1.035, y0 + high * .54), (r, y0 + high * .55),
                     (r, y0 + high - .17), (r * 1.10, y0 + high - .13), (r * 1.10, y0 + high)], 40, (0, 0, z))
    m.lathe("iron", [(r * 1.10, y0 + high + .01), (r * 1.09, y0 + high + .12), (r * .92, y0 + high + .13), (r * .84, y0 + high + .30), (r * .52, y0 + high + .36), (r * .50, y0 + high + .58), (r * .40, y0 + high + .66), (r * .18, y0 + high + .68), (r * .17, y0 + high + .60), (0, y0 + high + .60)], 40, (0, 0, z))
    n = int(r * 26)
    for i in range(n):
        a = math.tau * i / n
        m.box_("rust", (math.sin(a) * r * 1.02, y0 + high + .16, z + math.cos(a) * r * 1.02), (.065, .065, .055), kit.turn(a, "Y"))
    for i in range(10):
        a = math.tau * (i + .3) / 10
        o = np.array([math.sin(a), 0, math.cos(a)])
        m.prism("iron", o * r * .98 + [0, y0 + .16, z], o * r * .98 + [0, y0 + high - .16, z], (.03, .09), (.03, .09), o)
    if lag:                                                             # the jacket of planking and sheet, half of it gone
        a, y = np.meshgrid(np.linspace(0, math.tau, 37), np.linspace(y0 + .2, y0 + high * .97, 9), indexing="ij")
        g = np.stack([np.sin(a) * (r + .15), y, z + np.cos(a) * (r + .15)], -1) + .035 * wob(np.stack([a * 3, y, 0 * a], -1), 2, 5)[..., None]
        w = clip(.5 + .75 * (wob(g, 3.4, int(z * 3) % 60) + .5 * wob(g, 1.3, 7) - .12), 0, 1)
        w[-1] = w[0]
        m.grid("rustpale", g, w)
    t = np.linspace(0, math.tau, 40)
    for y, c, l in ((y0 - .02, 40, 2.0), (y0 + high - .1, 26, 1.2), (y0 + high * .49, 12, .9)):
        m.hang(np.stack([np.sin(t) * r * 1.09, 0 * t + y, z + np.cos(t) * r * 1.09], 1), c, l, .045)


def engine(m, side, tilt=0.):
    """One four crank engine in its own axes: y = 0 the bed, z to the bow. The forward low pressure cylinder tore off with the bow."""
    # Aft to fore: low pressure, intermediate, high pressure; the fourth is missing.
    works = ((-8.2, 1.52, 2.95, .4), (-3.6, 1.33, 2.85, 2.0), (.5, .93, 2.75, 3.6), (4.7, 0, 0, 5.2))
    for s in (-1, 1):                                                   # the bed: two girders and a cross one at every bearing
        m.box("iron", (s * 1.95, .55, -2.5), (.38, .55, 8.5), .05)
        m.box("iron", (s * 1.95, 1.12, -2.5), (.50, .05, 8.6), .02)
        for q in np.arange(-10.6, 5.9, .9):
            m.box_("rust", (s * 2.38, .55, q), (.05, .5, .05))
    for z, r, high, crank in works:
        for d in (-1.55, 1.55):
            m.box("iron", (0, .55, z + d), (1.7, .5, .36), .05)
            m.lathe("iron", [(.33, -.42), (.62, -.42), (.62, .42), (.33, .42)], 20, (0, 1.35, z + d), (0, 0, 1))
            m.lathe("iron", [(0, -.72), (.33, -.72), (.33, .72), (0, .72)], 18, (0, 1.35, z + d), (0, 0, 1))
        c = np.array([math.sin(crank), math.cos(crank), 0]) * .95       # throws of half the stroke of 75 inches
        for d in (-.62, .62) if r else (-.62,):
            m.prism("iron", np.array([0, 1.35, z + d]) - c * .45, np.array([0, 1.35, z + d]) + c * 1.42, (.46, .19), (.40, .19))
        pin = np.array([0, 1.35, z]) + c
        if r:
            m.lathe("iron", [(0, -.5), (.31, -.5), (.31, .5), (0, .5)], 16, pin, (0, 0, 1))
        else:                                                           # the open bay: every edge is thick with scale, rubbish and clay between
            q = m.rng.uniform(0, math.tau, 420)
            at = np.stack([np.sin(q) * .36, 1.35 + np.cos(q) * .36, z + m.rng.uniform(-3.4, 2.2, 420)], 1)
            m.scale(at, np.stack([np.sin(q), 0 * q, 0 * q + .1], 1), .26, 1.6)
            at = np.stack([m.rng.choice([-1.95, 1.95], 380) + m.rng.uniform(-.5, .5, 380), m.rng.uniform(1.05, 1.22, 380), z + m.rng.uniform(-3.4, 2.4, 380)], 1)
            m.scale(at, None, .24, 1.5)
            m.lumps(np.stack([m.rng.uniform(-1.6, 1.6, 90), m.rng.uniform(.5, 1.0, 90), z + m.rng.uniform(-3., 2.6, 90)], 1), m.rng.uniform(.2, .7, 90), "mud", .4)
            for s in (-1, 1):
                m.hang(np.stack([np.full(12, s * 2.46), np.full(12, 1.1), z + np.linspace(-3.2, 2.2, 12)], 1), 26, .8, .045)
            m.hang(np.stack([np.zeros(12), np.full(12, 1.1), z + np.linspace(-3.2, 2., 12)], 1), 16, .7, .045)
            C = np.stack([m.rng.uniform(-2.3, 2.3, 34), m.rng.uniform(1., 1.7, 34), z + m.rng.uniform(-2.8, 2.8, 34)], 1)
            m.scraps(C, m.rng.uniform(.3, 1.3, 34), .6)
            m.litter(np.stack([m.rng.uniform(-2.3, 2.3, 46), m.rng.uniform(1.1, 1.6, 46), z + m.rng.uniform(-2.8, 2.8, 46)], 1), 1.7)
        for s in (-1, 1):                                               # split columns: two feet on the bed, one head under the cylinder
            whole = r > 0
            top = np.array([s * 1.12, 5.35, z]) if whole else np.array([s * 1.8 + m.rng.normal(0, .3), 1.9 + .9 * m.rng.random(), z + m.rng.uniform(.2, 1.)])
            for d in (-1.05, 1.05):
                foot, mid = np.array([s * 1.98, 1.15, z + d]), lerp(np.array([s * 1.98, 1.15, z + d]), top, .55)
                mid[2] = z + d * .62
                m.prism("iron", foot, mid, (.40, .27), (.33, .24))
                if whole or d > 0:
                    m.prism("iron", mid, top + [0, 0, d * .42], (.33, .24), (.36, .28))
                m.box("iron", foot + [0, .04, 0], (.50, .07, .38), .02)
                for a in (-.4, .4):
                    for b in (-.28, .28):
                        m.lathe("rust", [(.05, 0), (.05, .12), (0, .13)], 6, foot + [a, .1, b])
            if whole:
                m.box("iron", top + [0, .12, 0], (.46, .16, .95), .03)
                m.box("iron", (s * 1.42, 3.4, z), (.10, .22, .72), .03)
                m.box("iron", (s * .62, 3.75, z), (.09, 1.45, .36), .02)      # the guide of the crosshead
        if not r:
            continue
        head = np.array([0, 1.35 + c[1] + math.sqrt(3.45 ** 2 - c[0] ** 2), z])
        head[1] = min(head[1], 5.2)
        m.pipes("iron", np.stack([pin, lerp(pin, head, .3), lerp(pin, head, .7), head])[None], np.array([[.21, .19, .16, .15]]), 14)
        m.lathe("iron", [(0, -.55), (.42, -.55), (.42, .55), (0, .55)], 16, pin, (0, 0, 1))
        m.box("iron", head, (.52, .28, .30), .04)
        m.lathe("iron", [(0, 0), (.13, 0), (.13, 1), (0, 1)], 12, head)
        cylinder(m, r, z, 5.75, high, r < 1)                             # only the forward one lies open
        # Valves stand fore and aft of the cylinders, their gear beside the shaft.
        for q, a in (((.36 if r < 1.4 else .55, r + .62),) if r > 1 else ()) + (((.44, -r - .62),) if 1.2 < r < 1.4 else ()):
            for x in ((0,) if r < 1.4 else (-.65, .65)):
                m.lathe("iron", [(0, 5.5), (q * 1.2, 5.5), (q * 1.2, 5.62), (q, 5.66), (q, 8.35), (q * 1.22, 8.4), (q * 1.22, 8.52), (q * .8, 8.66), (0, 8.7)], 20, (x, 0, z + a))
                m.pipes("iron", np.array([[[x, 5.5, z + a], [x, 4.2, z + a], [x * .8 + .3, 2.9, z + a], [.34, 1.4, z + a * .9]]]), [.07], 8)
        for d in (-1, 1):
            m.lathe("iron", [(.45, -.09), (.86, -.09), (.86, .09), (.45, .09)], 26, (0, 1.35, z + (r + .5) * d * .8), (0, 0, 1))      # eccentrics
        m.box("iron", (0, 5.62, z), (1.45, .11, r * 1.05 + .15), .03)
    # What the mosaic of the forward pair shows; the gallery round the cylinders with its rail; ladders and a tangle of small pipes.
    z = .5
    m.box("iron", (0, 5.05, z), (1.62, .62, 1.25), .06)
    m.box("iron", (0, 5.70, z), (1.75, .07, 1.38), .03)
    r = m.rng
    at = np.stack([r.uniform(-1.7, 1.7, 420), np.full(420, 5.77), z + r.uniform(-1.3, 1.35, 420)], 1)
    m.scale(at[np.hypot(at[:, 0], at[:, 2] - z) > .9], None, .22, 1.6)
    a = np.linspace(-1, 1, 30)
    for y, c, l in ((5.62, 34, 1.5), (4.42, 40, 2.1)):
        m.hang(np.stack([a * 1.72, 0 * a + y, 0 * a + z + 1.36], 1), c, l, .05)
        for d in (-1, 1):
            m.hang(np.stack([0 * a + d * 1.74, 0 * a + y, z + a * 1.3], 1), c // 2, l, .05)
    y, k = np.meshgrid(np.linspace(.9, 4.9, 12), np.linspace(-1, 1, 7), indexing="ij")
    for s in (-1, 1):                                                   # the sheet and scale that hide the forward columns
        g = np.stack([s * (1.50 + .42 * sm(4.4, 1, y)) + k * lerp(.42, .62, sm(4.4, 1, y)), y, z + 1.28 + .10 * wob(np.stack([k + s * 4, y, 0 * y], -1), 1.6, 5) - .22 * k ** 2], -1)
        m.grid("rust", g, clip(.35 + .7 * wob(g, 2.6, 21 + s + side) + .45 * np.abs(k) ** 4, 0, 1))
        m.hang(g[8, :], 6, 1.6, .05)
    x = -side * 1.95
    m.pipes("rustpale", np.array([[[x, 5.3, z + .9], [x, 4.6, z + 1.15], [x + .05, 3.4, z + 1.2], [x + .1, 2.2, z + 1.3]]]), [.17], 14)
    m.lathe("rustpale", [(0, 0), (.30, 0), (.30, .12), (.18, .13), (.18, .3), (0, .3)], 16, (x + .1, 2.0, z + 1.31))
    m.lumps(np.array([x + .1, 1.85, z + 1.3]) + .16 * m.rng.normal(size=(9, 3)), m.rng.uniform(.12, .3, 9), "rustpale", 1.)
    for s in (-1, 1):
        for y, x0, x1, end in ((5.35, 1.75, 2.75, -1.6), (3.1, 2.1, 2.95, -2.4)):
            z = np.arange(-10.2, end, .20)
            sag = lambda q: -.5 * np.maximum(wob(np.stack([0 * q, 0 * q + s * 5 + y, q], -1), 5, 3), 0) - 1.3 * sm(end - 2.4, end, q)
            keep = wob(np.stack([0 * z, 0 * z + s * 9, z], -1), 4, 15 + s) < .55
            P = np.stack([np.stack([s * x0 + 0 * z, y + .4 * sag(z), z], 1), np.stack([s * x1 + 0 * z, y + sag(z), z], 1)], 1)[keep]
            m.beams("rustpale", P, [0, 1, 0], .035, .012)              # the bars of a grating
            for x in (x0, (x0 + x1) / 2, x1):
                q = np.linspace(-10.2, end, 24)
                m.beams("rust", np.stack([s * x + 0 * q, y - .06 + sag(q) * (x - x0 * .4) / x1, q], 1)[None], [0, 1, 0], .13, .05)
            q = np.linspace(-10.2, end - .6, 14)
            m.old_rail(np.stack([s * x1 + 0 * q, y + sag(q), q], 1), 1.05, 1.6, 2, .35, .5)
            m.hang(np.stack([s * x1 + 0 * q, y - .1 + sag(q), q], 1), 34, 1.2)
        a, b = np.array([s * 2.9, .3, -6.]), np.array([s * 2.7, 5.4, -7.6])
        rung = np.linspace(0, 1, 18)[:, None]
        for d in (-.2, .2):
            m.pipes("iron", np.stack([a + [0, 0, d], b + [0, 0, d]])[None], [.03], 6)
        m.pipes("iron", np.stack([a + (b - a) * rung - [0, 0, .2], a + (b - a) * rung + [0, 0, .2]], 1), np.full(18, .014), 5)
    r = m.rng
    n = 46
    A = np.stack([r.choice([-1, 1], n) * r.uniform(1.3, 2.8, n), r.uniform(1.2, 8.6, n), r.uniform(-10, 1.6, n)], 1)
    D = r.normal(size=(n, 3)) * [.5, .9, 1.5]
    k = np.linspace(0, 1, 7)[None, :, None]
    m.pipes("iron", A[:, None] + D[:, None] * k + np.cumsum(r.normal(0, .10, (n, 7, 3)), 1), r.uniform(.018, .07, n), 6)


def engines(m):
    y = 1.9 - float(sink(44.))                                         # they stand on the tank top
    for s, tilt in ((-1, .02), (1, -.045)):
        with m.at(kit.move(s * 4.65, y, 45.5) @ kit.turn(tilt, "X") @ kit.turn(-s * .012, "Z")):
            engine(m, s, tilt)
    r = m.rng
    # The bulkhead behind them, bulged and torn along its upper edge, with its stiffeners.
    U, Y = np.meshgrid(np.linspace(-1, 1, 45), np.linspace(-.5, 9.5, 20), indexing="ij")
    p = np.stack([U * 13, Y, 0 * U], -1)
    w = half_at(m, np.full(U.shape, 33.), np.maximum(Y, .2)) * .98
    B = np.stack([U * w, Y, 33.4 + .8 * wob(p, 9, 2) + .30 * crease(p, 4.5, 3)], -1)
    m.grid("rust", B, clip(.5 + .5 * (Y - 7.2 - 1.8 * wob(p, 7, 5) - 1.1 * wob(p, 2.6, 6)), 0, 1))
    i = np.arange(1, 44)
    m.beams("rust", B[i][:, :17] + [0, 0, .13], [0, 0, 1], .22, .09)
    m.hang(B[:, 13] + [0, 0, .1], 60, 1.6, .036)
    U, Z = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(47, 54.5, 12), indexing="ij")            # the tank top reaches on, rust hanging from its lip
    p = np.stack([U * 9, 0 * U, Z], -1)
    lip = np.stack([U * 9.4, .95 + .16 * wob(p, 5, 41) - .25 * sm(51, 54.5, Z), Z + 1.3 * wob(p * [1, 0, 0], 6, 42) * sm(48, 54, Z)], -1)
    m.grid("rust", lip, clip(.05 + .8 * wob(p, 4, 43) - .15 + .6 * sm(52.5, 54.5, Z) * (.6 + wob(p, 2.2, 44)), 0, .95), flip=True)
    m.beams("rust", np.stack([lip[::2, -3], lip[::2, -3] - [0, 1.1, .2]], 1), [0, 0, 1], .3, .06)
    m.hang(lip[:, -3], 110, .9, .045)
    # The floor of the room: plates, pipes, wreckage up to the knees of the engines.
    n = 380
    C = np.stack([r.uniform(-13, 13, n), 0 * np.zeros(n), r.uniform(33.5, 57, n)], 1)
    C[:, 1] = .15 + r.uniform(0, 1.2, n) * sm(57, 40, C[:, 2])
    m.litter(C, 2.6)
    n = 90
    C = np.stack([r.uniform(-13, 13, n), r.uniform(.1, .9, n), r.uniform(34, 58, n)], 1)
    m.scraps(C, r.uniform(.4, 1.9, n))


# ---------------------------------------------------------------- what stands and lies on it
def cloak(m):
    """The decks over the engines: they lie on the after cylinders, sag between the two engines and hang down outside them like cloth."""
    for k, (z1, lift, reach) in enumerate(((43.9, 0., 12.6), (42.6, -.45, 11.6))):
        U, Z = np.meshgrid(np.linspace(-1, 1, 97 if k == 0 else 73), np.arange(27., z1 + 1.6, .42 + .12 * k), indexing="ij")
        def at(u, z):
            x = u * reach
            p = np.stack([x, 0 * x + 9. * k, z], -1)
            a = np.abs(x) + .7 * wob(p * [0, 0, 1], 9, 201 + k)
            on = sm(28, 36, z)
            y = 9.75 + .25 * sm(30, 40, z)
            y = y - on * 2.6 * sm(2.9, .4, a) * (1 + .3 * wob(p, 7, 203))                               # the hollow between them
            y = y - on * (6.8 + .8 * wob(p, 8, 204)) * sm(6.3, 11.6, a) - 1.6 * (1 - on) * sm(6, 12, a)
            steep = on * sm(6.2, 8.5, a)
            pleat = crease(np.stack([0 * x, 0 * x, z + .12 * x], -1), 3.4, 205 + k)
            y = y + .30 * crease(p, 7.5, 206 + k) + .16 * wob(p, 2.8, 207 + k) - .9 * sm(z1 - 2.4, z1 + 1.2, z) * (1 + wob(p, 4, 208)) + lift
            return np.stack([x + np.sign(x) * (steep * (.55 * pleat - .9) - .5 * steep), np.maximum(y, .5), z + .5 * wob(p, 5, 209 + k)], -1)
        def worn(u, z):
            p = np.stack([u * reach, 0 * u + 9. * k, z], -1)
            a = .75 * wob(p, 7, 211 + k) + .5 * wob(p, 2.6, 212 + k) - 1.0 + 1.25 * sm(z1 - 2.6, z1 + 1.3, z) + .75 * sm(.86, 1., np.abs(u))
            a = np.maximum(a, 1.5 * (1.1 - np.hypot(u * reach / 2.0, (z - 41.5) / 3.)))                 # a black hole over the gangway
            return clip(.5 + .8 * a, 0, 1)
        G, W = at(U, Z), whole(worn(U, Z))
        m.grid("rustpale" if k == 0 else "rust", G, W, flip=False)
        zb = np.arange(27.4, z1 + 1.4, .69)
        Ub, Zb = np.meshgrid(np.linspace(-1, 1, 41), zb, indexing="xy")
        P, w = at(Ub, Zb), worn(Ub, Zb)
        P[..., 1] -= .16 + clip((w - .5) * 2, 0, 1) * m.rng.uniform(0, .9, (len(zb), 1))
        m.beams("rust", P, [0, 1, 0], .25, .09, (w[:, 1:] + w[:, :-1]) / 2 < m.rng.uniform(.5, .8, (len(zb), 1)))
        rim = np.array([g[max(np.argmax(w_ > .5) - 1, 0)] for g, w_ in zip(G, W) if w_[0] < .5])
        m.hang(rim, 230 - 80 * k, 2.2, .055)
        for q in (8, 16, 80, 88) if k == 0 else ():
            m.hang(G[q, 4:-6], 26, 1.3, .045)
        r = m.rng
        i = r.choice(np.argwhere(W < .4), 60)
        m.scraps(G[i[:, 0], i[:, 1]] + [0, .2, 0], .3 + 1.2 * r.random(60) ** 2, .4)


def drapes(m):
    """Pieces of deck and side that hang down from the edge of the pile to the clay, joists outwards."""
    for i, (side, z, wide, foot) in enumerate(((-1, -27., 7.5, 3.4), (-1, -19.5, 6.0, 5.2), (-1, 3.5, 4.2, 2.2), (-1, 16., 8.5, 6.5), (-1, 26.5, 7., 5.), (1, 12., 6., 3.6), (1, 24., 5., 3.))):
        def at(t, q, lift=0.):
            p = np.stack([t * 9 + 31. * i, 0 * t, q * wide / 2], -1)
            zz = z + q * wide / 2 * (1 + (.35, -.25, .2, -.35)[i % 4] * t) + (1.6, -1.1, -2., 1.3)[i % 4] * t
            top = float(top_of(z)) - .5
            x0 = half_at(m, zz, np.minimum(top, 12.)) - .6
            y = lerp(top, .35, t ** 1.15)
            x = x0 + 1.0 * sm(0, .15, t) + foot * t ** 1.7 + (.75 * crease(p, 5, 221 + i) + .8 * wob(p, 11, 228 + i)) * sm(0, .3, t) + .16 * wob(p, 2.6, 222 + i) + lift
            return np.stack([side * x, y + .3 * wob(p, 7, 223 + i) * t, zz + .7 * t * wob(p, 8, 224 + i)], -1)
        def worn(t, q):
            p = np.stack([t * 9 + 31. * i, 0 * t, q * wide / 2], -1)
            return clip(.5 + .8 * (.7 * wob(p, 6, 225 + i) + .5 * wob(p, 2.2, 226 + i) - .95 + 1.15 * sm(.55, 1.02, np.abs(q)) + .9 * sm(.70, 1., t)), 0, 1)
        T, Q = np.meshgrid(np.linspace(0, 1, 24), np.linspace(-1, 1, int(wide / .4)), indexing="ij")
        G = at(T, Q)
        W = whole(worn(T, Q))
        m.grid("rustpale" if i % 2 else "rust", G, W, flip=side > 0)
        q = np.linspace(-.97, .97, int(wide / .69))
        t = np.linspace(0, 1.05, 16)
        Q2, T2 = np.meshgrid(q, t, indexing="ij")
        w = worn(T2, Q2)
        m.beams("rust", at(T2, Q2, .13) + np.cumsum(m.rng.normal(0, .035, (*w.shape, 3)), 1) * (w > .5)[..., None], [side, 0, 0], .25, .09, (w[:, 1:] + w[:, :-1]) / 2 < m.rng.uniform(.5, .95, (len(q), 1)))
        m.hang(G[8], int(wide * 3), 1.1, .04)
        m.hang(G[15], int(wide * 2), 1.0, .04)


def uptake(m):
    """The ragged casing of the turbine's uptake, once the fourth funnel."""
    a, k = np.meshgrid(np.linspace(0, math.tau, 61), np.linspace(0, 1, 14), indexing="ij")
    p = np.stack([np.cos(a) * 3.2, k * 4, np.sin(a) * 4], -1)
    y = float(top_of(26.)) - 3.2 + 5.6 * k
    flare = 1 + .16 * k ** 2 * wob(p, 5, 3) + .10 * k * crease(p, 3, 4)
    g = np.stack([3.3 * np.cos(a) * flare + 1.2, y, 26.3 + 4.0 * np.sin(a) * flare], -1)
    w = clip(.5 + 1.5 * (k - .72 - .30 * wob(p, 4.4, 8) - .2 * wob(p, 1.9, 9)), 0, 1)
    w[-1] = w[0]
    m.grid("rust", g, w)
    m.grid("hole", np.stack([2.6 * np.cos(a) * k + 1.2, 0 * a + float(top_of(26.)) - 2.4, 26.3 + 3.2 * np.sin(a) * k], -1))
    i = np.arange(0, 60, 3)
    m.beams("rust", g[i][:, :12] * [1, 1, 1], [0, 0, 1], .16, .07)
    m.hang(g[:, 8], 46, 1.9, .036)
    for _ in range(9):                                                 # long strips of plate that hang down over it
        q, t = m.rng.uniform(0, math.tau), np.linspace(0, 1, 9)
        o = np.array([math.cos(q), 0, math.sin(q) * 1.2])
        c = np.array([1.2, y[0, -1] - 1.6, 26.3]) + o * 3.5 + t[:, None] * o * 1.8 - np.array([0, 1, 0]) * (3.4 * t ** 1.6)[:, None] + .12 * m.rng.normal(size=(9, 3))
        s = np.array([-math.sin(q), .1, math.cos(q)]) * m.rng.uniform(.15, .5)
        g2 = c[:, None] + np.linspace(-1, 1, 4)[None, :, None] * s
        m.grid("rust", g2, clip(.1 + .5 * t[:, None] ** 3 + 0 * g2[..., 0], 0, 1))


def entrance(m):
    """The house of the second class entrance, caved in; the lift casing on its side; the piece with two windows."""
    for base, yaw, roll, pitch, line, tall, win in (
            ((2.5, 10.6, 12.5), .12, -.22, .16, [(-5, 0, 0), (0, 0, .15), (5, 0, 0)], 2.7, (1.9, .85, 1.15)),
            ((7.6, 9.6, 8.6), 1.45, .55, .1, [(-4, 0, 0), (0, 0, .2), (4, 0, 0)], 2.6, (2.0, .85, 1.1)),
            ((-2.6, 10.8, 4.4), 3.3, .75, -.2, [(-2.1, 0, 0), (2.1, 0, 0)], 2.5, (1.7, .9, 1.2)),
            ((-6.0, 9.2, 17.), -1.3, -.9, .1, [(-3.4, 0, 0), (3.4, 0, 0)], 2.5, (1.9, .6, 1.1))):
        with m.at(kit.move(*base) @ kit.turn(yaw, "Y") @ kit.turn(roll, "X") @ kit.turn(pitch, "Z")):
            dark = [len(x) for x in m.parts["hole"]]
            m.wall("rustpale", line, 0, tall, win, m.eaten(int(base[2] * 3), .5, 3.))
            for x, n in zip(m.parts["hole"], dark):                  # no room is left behind these walls
                del x[n:]
    with m.at(kit.move(1.0, float(top_of(7.)) + .9, 7.2) @ kit.turn(.7, "Y") @ kit.turn(1.35, "X") @ kit.turn(.1, "Z")):       # the lift casing
        for s in (-1, 1):
            m.sheet_("rust", np.array([[(s * .95, y, z) for y in np.linspace(0, 5, 9)] for z in np.linspace(-.95, .95, 5)]), worn=m.eaten(5 + s, .35, 2.))
            m.sheet_("rust", np.array([[(x, y, s * .95) for y in np.linspace(0, 5, 9)] for x in np.linspace(-.95, .95, 5)]), worn=m.eaten(9 + s, .4, 2.))
        c = np.array([(a, b) for a in (-1, 1) for b in (-1, 1)])
        m.beams("rust", np.stack([np.stack([c[:, 0], np.full(4, y), c[:, 1]], 1) for y in np.linspace(-.3, 5.6, 6)], 1), [1, 0, 0], .12, .1)


def crane(m, at, yaw, fall, long=9.):
    """An electric cargo crane: pillar, machinery house, lattice jib."""
    with m.at(kit.move(*at) @ kit.turn(yaw, "Y") @ kit.turn(fall, "X")):
        m.lathe("iron", [(.75, 0), (.75, .12), (.48, .2), (.42, 2.3), (.60, 2.4), (.60, 2.6), (0, 2.62)], 20)
        m.box("rust", (0, 3.2, -.35), (.62, .62, .85), .04)
        m.lathe("iron", [(0, -.5), (.42, -.5), (.42, -.44), (.30, -.42), (.30, .42), (.42, .44), (.42, .5), (0, .5)], 18, (0, 3.3, .75), (1, 0, 0))
        n = 13
        t = np.linspace(0, 1, n)
        rails = np.stack([np.stack([s * lerp(.55, .12, t), 3.0 + long * .96 * t + d * lerp(.34, .10, t), .5 + long * .24 * t], 1) for s in (-1, 1) for d in (-1, 1)])
        m.beams("rust", rails, [0, 1, 0], .10, .07)
        lace = [(rails[a, i], rails[b, i + 1]) for a, b in ((0, 1), (1, 0), (2, 3), (3, 2), (0, 2), (1, 3)) for i in range(n - 1)]
        m.pipes("rust", np.array(lace), np.full(len(lace), .022), 5)
        m.lathe("iron", [(0, -.06), (.26, -.06), (.22, 0), (.26, .06), (0, .06)], 16, rails[:, -1].mean(0), (1, 0, 0))
        m.hang(rails[0], 16, .9, .03)
        m.hang(rails[2], 16, .9, .03)


def on_deck(m):
    r = m.rng
    y = lambda x, z: float(deck_at(m, 0, np.array(clip(x / max(float(half_at(m, z)), 1), -1, 1)), np.array(float(z)))[1])
    crane(m, (4.6, y(4.6, -27) + .5, -27.), 2.2, 1.42)
    crane(m, (-5.2, y(-5.2, -15) + .5, -15.), -.5, 1.5)
    crane(m, (-4.0, y(-4., 20.) + .6, 20.), -2.2, 1.38, 7.5)
    t = np.linspace(0, 1, 24)                                          # the mainmast fell to port
    a, b = np.array([1.5, y(1.5, 3) + .3, 3.]), np.array([26., .5, -9.])
    P = a + (b - a) * t[:, None]
    P[:, 1] = np.maximum(np.interp(t, [0, .42, .6, 1], [y(1.5, 3) + .4, 10.6, 8.6, .35]), .35)
    m.pipes("rust", P[None], np.linspace(.42, .20, 24)[None], 16)
    m.hang(P[:16] - [0, .3, 0], 34, 1.4, .036)
    # Wreckage over everything: 0 to 1 how thick.
    n = 470
    u, z = r.uniform(-.98, .98, n), r.uniform(-30, 33, n)
    k = r.random(n) < .55 + .45 * wob(np.stack([u * 13, 0 * u, z], 1), 9, 7)
    C = deck_at(m, 0, u[k], z[k]) + np.stack([0 * u[k], r.uniform(.0, .45, k.sum()), 0 * u[k]], 1)
    m.litter(C, 2.8)
    n = 140
    C = deck_at(m, 0, r.uniform(-.95, .95, n), r.uniform(-31, 32, n)) + [0, .35, 0]
    m.scraps(C, .35 + 2.0 * r.random(n) ** 2.2, .5)
    n = 48                                                             # wires that sag from edge to edge
    u, z = r.uniform(-1, 1, n), r.uniform(-30, 33, n)
    A, B = deck_at(m, 0, u, z) + [0, .5, 0], deck_at(m, 0, clip(u + r.normal(0, .4, n), -1.1, 1.1), z + r.normal(0, 4, n)) + [0, .4, 0]
    t = np.linspace(0, 1, 14)[None, :, None]
    m.pipes("rustpale", A[:, None] * (1 - t) + B[:, None] * t - np.array([0, 1, 0]) * 1.1 * r.random((n, 1, 1)) * np.sin(t * math.pi) + np.cumsum(r.normal(0, .05, (n, 14, 3)), 1), r.uniform(.012, .03, n), 4)
    for side in (-1, 1):                                               # bollards and fairleads on what is left of the poop
        for z in (-49., -40.):
            x = side * float(half_at(m, z, 13.)) * .82
            for d in (-.45, .45):
                m.lathe("iron", [(0, 0), (.33, 0), (.24, .08), (.22, .6), (.31, .68), (0, .72)], 14, (x, float(top_of(z)) + .05, z + d))
    q = np.linspace(-51, -41, 14)
    for side in (-1, 1):
        m.old_rail(np.stack([side * half_at(m, q, 14.) * .97, top_of(q) + .1, q], 1), gone=.25, lumps=1.5)


def panel(m, at, yaw, L, W, tip=0., curl=.5, seed=0):
    """A torn piece of the ship's side on the mud: riveted plates below, frames and stringers up."""
    U, V = np.meshgrid(np.linspace(-1, 1, max(8, int(L / .55))), np.linspace(-1, 1, max(6, int(W / .5))), indexing="ij")
    c, s = math.cos(yaw), math.sin(yaw)
    def lie(u, v, lift=0.):
        p = np.stack([u * L / 2, 0 * u + seed * 3., v * W / 2], -1)
        h = curl * (.06 * W * v ** 2 + .035 * L * np.maximum(u, 0) ** 2) + .20 * crease(p, 9, seed) + .14 * wob(p, 5, seed + 1) + tip * (v + 1) / 2 * W * .5 + .30 * crease(p, 4.2, seed + 7) + .62 * wob(p, 9, seed + 8) + .12 + lift
        x, z = u * L / 2, v * W / 2 * math.sqrt(max(1 - tip ** 2 * .25, .3))
        return np.stack([at[0] + x * s + z * c, h - .15, at[1] + x * c - z * s], -1)
    p = np.stack([U * L / 2, 0 * U + seed * 3., V * W / 2], -1)
    worn = lambda u, v: clip(.5 + .8 * (.7 * wob(np.stack([u * L / 2, 0 * u + seed * 3., v * W / 2], -1), 6, seed + 5) + .5 * wob(np.stack([u * L / 2, 0 * u, v * W / 2], -1), 2.2, seed + 6) - .98 + 1.35 * sm(.55, 1., np.maximum(np.abs(u), np.abs(v)))), 0, 1)
    m.grid("rust", lie(U, V), worn(U, V), rise=6 + (V + 1) * W / 2, flip=True)
    q, w = np.meshgrid(np.arange(-L / 2 + .3, L / 2, .91) * 2 / L, np.linspace(-1, 1, 11), indexing="ij")
    w2 = worn(q, w)
    m.beams("rust", lie(clip(q + m.rng.normal(0, .035, (len(q), 1)) + m.rng.normal(0, .06, (len(q), 1)) * w, -1, 1), w, .13) + np.cumsum(m.rng.normal(0, .045, (*q.shape, 3)), 1) * [1, 1.2, 1] + m.rng.normal(0, .10, (len(q), 1, 1)) * [0, 1, 0] * w[..., None] + (w2 > .5)[..., None] * np.cumsum(m.rng.normal(0, .09, (*q.shape, 3)), 1), [0, 1, 0], .23, .09, (w2[:, 1:] + w2[:, :-1]) / 2 < m.rng.choice([-1, 0, .3, .5, .7, 1.], (len(q), 1)) + .3 * wob(np.stack([q * L, 0 * q, w * 5], -1), 4, seed)[:, 1:])
    r = m.rng
    n = int(L * W * 1.6)                                                 # clay in the bays, flakes over it
    u, v = r.uniform(-.9, .9, (2, n))
    m.lumps(lie(u, v, .02), r.uniform(.12, .5, n), "mud", .28)
    m.lumps(lie(u[::-1], v, .05), r.uniform(.04, .15, n), "fresh", .6)
    for v in (-.4, .35):
        t = np.linspace(-.93, .93, 20)
        m.beams("rust", lie(t, 0 * t + v, .24)[None], [0, 1, 0], .16, .10, worn(t, 0 * t + v)[None, 1:] < .5)


def beside(m):
    """The starboard side blown off, plates and pipes on the mud on both sides."""
    for i, (x, z, yaw, L, W, tip, curl) in enumerate((
            (-21.5, 30, .10, 15, 8.5, .12, .7), (-20, 12, -.12, 13, 7.5, .22, .9), (-29.5, 20, .5, 9, 6, 0, .5), (-19, -6, .05, 11, 6, .35, .8), (-27, 40, -.6, 10, 6.5, 0, .4), (-25, -20, 1.0, 8, 5, 0, .8),
            (22.5, 42, .3, 11, 6, .0, .7), (24, 16, -.35, 9, 5.5, 0, .5), (21, -14, .1, 8, 4.5, .2, .9), (-9, 63, 1.2, 11, 6.5, 0, .5), (8, 65, 1.9, 9, 6, .1, .6))):
        panel(m, (x, z), yaw, L, W, tip, curl, i + 1)
    r = m.rng
    for side in (-1, 1):
        n = 150
        z = r.uniform(-48, 60, n)
        C = np.stack([side * (half_at(m, np.minimum(z, 52), 1.) + 1.2 + r.exponential(6., n)), r.uniform(.02, .22, n), z], 1)
        m.litter(C, 2.2, lean=.10)
        n = 90
        z = r.uniform(-46, 60, n)
        C = np.stack([side * (half_at(m, np.minimum(z, 52), 1.) + 2. + r.exponential(7., n)), np.full(n, .15), z], 1)
        m.scraps(C, .3 + 1.7 * r.random(n) ** 2, .10)
    n = 130
    m.litter(np.stack([r.uniform(-24, 24, n), r.uniform(.02, .2, n), 54 + r.exponential(7., n)], 1), 2.4, lean=.10)


def mud(m):
    """The clay pushed up all round the hull, and the rust that fell on it."""
    z = np.linspace(AFT + 1.5, BREAK - 1, 170)
    w = half_at(m, z, .3)
    ring = np.concatenate([np.stack([w, z], 1), [[w[-1] * k, BREAK + 1.5] for k in (.6, .2, -.2, -.6)], np.stack([-w, z], 1)[::-1], [[0, AFT + .6]]])
    d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ring, axis=0), axis=1))])
    t = np.linspace(0, d[-1], 420)
    c = np.stack([np.interp(t, d, ring[:, i]) for i in (0, 1)], 1)
    c[-1] = c[0]
    e = np.gradient(c, axis=0)
    soft = np.stack([np.convolve(np.concatenate([e[-10:, i], e[:, i], e[:10, i]]), np.ones(21) / 21, "valid") for i in (0, 1)], 1)
    n = unit(np.stack([-soft[:, 1], soft[:, 0]], 1))
    n = np.where((n * (c - [0, 0])).sum(1, keepdims=True) < 0, -n, n) if n[60, 0] * c[60, 0] < 0 else n
    s = np.where(t < d[-1] / 2, t, t - d[-1])[:, None] / 9                  # the bank turns evenly round the sternpost, else it splits there
    turn = clip(s, -1, 1) * math.pi / 2
    n = unit(lerp(np.concatenate([np.sin(turn), -np.cos(turn)], 1), n, sm(.6, 1, np.abs(s))))
    k = np.linspace(0, 1, 17)
    wide = 9.
    x = c[:, None] + n[:, None] * (wide * k[None, :, None] ** 1.35 - .8)
    q = np.stack([x[..., 0], 0 * x[..., 0], x[..., 1]], -1)
    fore = sm(30, 50, q[..., 2])
    y = (1.35 - .9 * fore) * (1 - sm(0, 1, k)) * (1 + .5 * wob(q, 15, 4) + .30 * wob(q, 5, 6)) + (.20 * wob(q, 2.4, 2) + .10 * wob(q, 1.1, 3)) * (1 - k) - .22 * k ** 3
    q[..., 1] = y
    q[-1] = q[0]
    m.clay(q, True)
    r = m.rng
    for count, spread, size, stuff in ((5200, .13, (.03, .12), "drip"), (1500, .3, (.15, .55), "mud"), (700, .12, (.03, .12), "fresh")):
        i, j = r.integers(0, 419, count), np.minimum(r.exponential(spread, count), .95)
        f = j * 16
        a = np.floor(f).astype(int).clip(0, 15)
        p = q[i, a] * (1 - (f - a))[:, None] + q[i, a + 1] * (f - a)[:, None]
        heap = r.random(count) < .3 + clip(wob(p, 5, 71) + .45, 0, 1.4)
        m.lumps(p[heap], r.uniform(*size, heap.sum()), stuff, .16 if stuff == "mud" else .6)


def bent(p):
    """Ten degrees to starboard under the second class entrance."""
    a = math.radians(10)
    k = sm(-6, 22, p[:, 2])
    q = p.copy()
    s = np.maximum(p[:, 2] - 8, 0)
    q[:, 0] = p[:, 0] - k * s * math.sin(a)
    q[:, 2] = p[:, 2] + k * p[:, 0] * math.sin(a)
    return q


def stern():
    m = Stern("titanic-stern").lines(269.1, 28.2, 19.7, sheer=(2.2, 3.4), counter=.05, fore=(.80, .40), aft=(.80, .26))
    m.shells = {}
    for part in (shell, decks, poop, after_end, engines, cloak, uptake, drapes, entrance, on_deck, beside, mud):
        had = sum(np.size(x) // 9 for p, _ in m.parts.values() for x in p)
        part(m)
        print(f"  {part.__name__:10s}{sum(np.size(x) // 9 for p, _ in m.parts.values() for x in p) - had:8d}")
    m.bend(bent)
    return m.done(-1.2)


# ---------------------------------------------------------------- between the bow and the stern
def ground(m, reach, bars, plates, coal, long=1.7, big=1.4):
    """What lies on the mud round a find, thinner outwards: coal most of all, bars, torn plates."""
    r = m.rng
    def spots(n, tight=1.):
        a, d = r.uniform(0, math.tau, n), reach * r.random(n) ** (.5 * tight)
        p = np.stack([np.cos(a) * d, 0 * a, np.sin(a) * d], 1)
        return p[r.random(n) < clip(.55 + .8 * wob(p, 17, 3) + .4 * wob(p, 6, 4), .05, 1)]
    P = spots(bars, 1.3)
    m.litter(P + [0, .06, 0], long, lean=.08)
    P = spots(plates, 1.3)
    m.scraps(P + [0, .10, 0], .2 + big * r.random(len(P)) ** 2, .08)
    P = spots(coal)
    m.lumps(P, .035 + .11 * r.random(len(P)) ** 3, "iron", 1.3)
    P = spots(coal * 2)
    m.lumps(P, .015 + .04 * r.random(len(P)) ** 2, "drip")


def drift(m, c, a, high=.5, wide=2.2, yaw=0., b=None):
    """Clay heaped against a heavy thing that lies at c (x, z), an oval of half axes a and b."""
    b = b or a
    t, k = np.meshgrid(np.linspace(0, math.tau, 97), np.linspace(0, 1, 22), indexing="ij")
    w = k ** 1.3 * wide * (1 + .45 * wob(np.stack([np.cos(t) * 3, 0 * t, np.sin(t) * 3], -1), 2.4, 65 + c[0])) - .35
    x, z = np.cos(t) * (a + w), np.sin(t) * (b + w)
    g = np.stack([c[0] + x * math.cos(yaw) + z * math.sin(yaw), 0 * x, c[1] - x * math.sin(yaw) + z * math.cos(yaw)], -1)
    g[..., 1] = high * (1 - sm(0, 1, k)) * (1 + .7 * wob(g, 5, 2) + .3 * wob(g, 1.8, 3)) + .05 * wob(g, .9, 4) * (1 - k) - .16 * k ** 3
    m.clay(g)


def boiler(m, c, yaw, roll, lie):
    """A single-ended boiler: 15 feet 9 inches across, 11 feet 9 inches long, three furnaces, the tubes above them."""
    r, L = 2.4, 3.58
    with m.at(kit.move(c[0], r - lie, c[1]) @ kit.turn(yaw, "Y") @ kit.turn(math.pi / 2, "X") @ kit.turn(roll, "Y")):
        a, y = np.meshgrid(np.linspace(0, math.tau, 61), np.linspace(-L / 2 + .1, L / 2 - .1, 13), indexing="ij")
        p = np.stack([np.sin(a) * r, y, np.cos(a) * r], -1)
        g = p * (1 - (.045 * np.maximum(wob(p, 2.6, int(yaw * 9)), 0) + .012 * wob(p, .9, 5) + .05 * np.maximum(wob(p, 4., 11 + int(yaw * 7)) - .3, 0))[..., None] * [1, 0, 1])
        g[-1] = g[0]
        m.grid("rust", g)
        m.lathe("rust", [(0, 0), (r * .80, 0), (r * .955, -.03), (r, -.11), (r, -.16)], 60, (0, -L / 2, 0), (0, -1, 0), 50.)
        q, k = np.meshgrid(np.linspace(0, math.tau, 97), np.concatenate([np.linspace(0, .93, 30), [.965, .985, 1.]]), indexing="ij")
        front = np.stack([np.sin(q) * k * r, L / 2 - .11 * np.maximum((k - .93) / .07, 0) ** 2, np.cos(q) * k * r], -1)
        mid = (front[:-1, :-1] + front[1:, 1:]) / 2
        m.sheet_("rust", front, keep=np.min([np.hypot(mid[..., 0] - math.sin(a) * r * .62, mid[..., 2] + math.cos(a) * r * .62) for a in (-.80, 0, .80)], 0) > .56, worn=lambda P: np.full(len(P), .01))
        for y in (-L * .47, -L * .16, L * .16, L * .47):               # laps of the shell with their rivets
            m.lathe("rust", [(r, -.17), (r + .035, -.165), (r + .035, .165), (r, .17)], 60, (0, y, 0))
            for d in (-.09, .09):
                q = (np.arange(84) + m.rng.normal(0, .08, 84)) / 84 * math.tau          # rivets: some are gone, some swollen with rust
                q = q[m.rng.random(84) > .14 + .5 * (wob(np.stack([np.sin(q) * r, 0 * q + y, np.cos(q) * r], 1), 1.6, 66) > .55)]
                for part in np.array_split(m.rng.permutation(q), 3):
                    m.lumps_at(np.stack([np.sin(part) * (r + .035), 0 * part + y + d + m.rng.normal(0, .004, len(part)), np.cos(part) * (r + .035)], 1), m.rng.uniform(.017, .034))
        for q in (.4, 3.3):
            m.box_("rust", (math.sin(q) * (r + .03), 0, math.cos(q) * (r + .03)), (.18, L * .46, .03), kit.turn(q, "Y"))
        for a in (-.80, 0, .80):                                       # corrugated furnaces, their doors gone from two of them
            q = np.array([math.sin(a) * r * .62, L / 2, -math.cos(a) * r * .62])
            m.lathe("iron", [(.50, -1.5), (.55, -1.35), (.50, -1.2), (.55, -1.05), (.50, -.9), (.55, -.75), (.50, -.6), (.55, -.45), (.50, -.3), (.55, -.15), (.51, 0), (.53, .20), (.60, .23), (.70, .22), (.71, .17), (.63, .15), (.62, .0)], 36, q)
            m.lathe("hole", [(0, -1.4), (.52, -1.4)], 20, q)
            m.lumps_at(np.stack([q[0] + .84 * np.sin(np.arange(18) * .349), np.full(18, L / 2 + .02), q[2] + .84 * np.cos(np.arange(18) * .349)], 1), .024)
            if abs(a) < .1 or roll > 2:                                 # half of the front plate with the square of its door, bars fallen across
                u, v = np.meshgrid(np.linspace(-1, 1, 25), np.linspace(-.1, 1, 15), indexing="ij")
                g2 = q + np.stack([u * .52, .10 + .03 * wob(np.stack([u, v, 0 * u], -1), .7, 3), v * .52], -1)
                m.grid("rust", g2, clip(.5 + 6 * np.maximum(np.hypot(u, v) - .97, np.minimum(.30 - np.abs(u), .24 - np.abs(v - .48))), 0, 1))
            for d in (-.16, .12) if roll < 3.5 else (.05,):
                m.prism("iron", q + [-.5, .08, d - .25], q + [.5, .05, d - .1], (.03, .035), (.03, .035))
            e = math.tau * np.arange(20) / 20
            m.hang(q + np.stack([.68 * np.sin(e), 0 * e + .19, .68 * np.cos(e)], 1), 18, .32, .03)
        t = np.arange(13) / 12 * math.tau
        for i in range(-9, 10):                                        # the ends of the fire tubes, no two eaten alike, some choked
            for j in range(8):
                x, z = i * .18 + m.rng.normal(0, .007), .12 + j * .18 + m.rng.normal(0, .007)
                choked = m.rng.random() < .10 + .5 * (wob(np.array([[x, 0., z]]), 1.1, 67)[0] > .5)
                if math.hypot(x, z) < r * .80 and abs(abs(i) - 3) > .5 and not choked:
                    R_ = .042 * m.rng.uniform(.82, 1.35)
                    o = np.stack([np.sin(t), 0 * t, np.cos(t)], 1)
                    c0 = np.array([x, L / 2 + .012, z])
                    ring = R_ * o * (1 + .16 * np.sin(t * 2 + i) * m.rng.random() + .10 * np.sin(t * 3 + j))[:, None]
                    m.tris("hole", np.stack([np.repeat(c0[None], 12, 0), (c0 + ring)[:-1], (c0 + ring)[1:]], 1).reshape(-1, 3), np.repeat([[0, 1., 0]], 36, 0))
                    if m.rng.random() < .62:                            # the lip of the tube still stands
                        m.sheet_("iron", np.stack([c0 + ring + [0, .003, 0], c0 + ring * 1.18 + [0, m.rng.uniform(.012, .035), 0], c0 + ring * 1.45 + [0, .002, 0]], 1))
        e, d = m.rng.uniform(0, math.tau, 1100), r * .95 * m.rng.random(1100) ** .5       # silt and scale over the whole front
        ok = np.min([np.hypot(np.sin(e) * d - math.sin(a) * r * .62, np.cos(e) * d + math.cos(a) * r * .62) for a in (-.80, 0, .80)], 0) > .7
        m.scale(np.stack([np.sin(e) * d, 0 * e + L / 2, np.cos(e) * d], 1)[ok], [0, 1, 0])
        for a in (-.80, 0, .80):                                       # thick under the rims and round the edge, where nothing brushed it off
            t2 = m.rng.uniform(0, math.tau, 130)
            m.scale(np.stack([math.sin(a) * r * .62 + np.sin(t2) * .74, 0 * t2 + L / 2 + .02, -math.cos(a) * r * .62 + np.cos(t2) * .74], 1), [0, 1, 0], .12)
        t2, y2 = m.rng.uniform(0, math.tau, 900), m.rng.uniform(-L / 2, L / 2, 900)
        m.scale(np.stack([np.sin(t2) * r, y2, np.cos(t2) * r], 1), np.stack([np.sin(t2), 0 * t2, np.cos(t2)], 1), .2)
        for x, z in ((-.55, 1.55), (.55, 1.55), (-1.5, .0), (1.5, .0), (0, -1.1), (-.9, -1.9), (.9, -1.9)):     # stays
            m.lathe("rust", [(.13, -.03), (.12, .02), (.09, .045), (.055, .05), (.045, .10), (.02, .12), (0, .12)], 18, (x, L / 2, z))
        m.lathe("iron", [(.16, 0), (.16, .5), (.27, .5), (.27, .58), (.13, .58), (.13, .1)], 16, (0, .6, r - .02), (0, 0, 1))      # the stop valve's stub
    w = np.linspace(-L / 2, L / 2, 14)
    for q in np.linspace(-1.2, 1.2, 9):
        x, y = math.sin(q) * (r + .04), math.cos(q) * r
        line = np.stack([c[0] + x * math.cos(yaw) + w * math.sin(yaw), np.full(14, r - lie + y * .55), c[1] - x * math.sin(yaw) + w * math.cos(yaw)], 1)
        if abs(q) > .8:
            m.hang(line, 9, 1.1, .036)
    drift(m, c, r * .95, .55, 2.6, yaw, L * .5)


def boilers():
    """The five single-ended boilers of boiler room 1: what Argo's camera saw first, on 1 September 1985."""
    m = Stern("titanic-boilers").lines(269.1, 28.2, 19.7)
    for c, yaw, roll, lie in zip(((0, 0), (13, 9), (-15, 6), (8, -17), (-9, -22)), (.3, 1.9, 4.0, 2.7, 5.4), (.2, 1.4, 2.8, .7, 4.1), (.7, .5, 1.0, .6, .8)):
        boiler(m, c, yaw, roll, lie)
    ground(m, 36, 190, 110, 1500)
    return m.done(-.6)


def bottom(m, at, yaw, L, W, seed):
    """A piece of the double bottom, keel up: red plates over the cells, floors and girders showing where they are gone, a bilge keel."""
    def lie(u, v, lift=0.):
        p = np.stack([u * W / 2, 0 * u + seed * 9., v * L / 2], -1)
        return np.stack([u * W / 2 + .3 * wob(p, 8, seed), 1.95 + lift - .55 * np.abs(u) ** 3 + .30 * wob(p, 13, seed + 1) + .12 * crease(p, 7, seed + 2), v * L / 2 + .3 * wob(p, 7, seed + 3)], -1)
    def worn(u, v):
        p = np.stack([u * W / 2, 0 * u + seed * 9., v * L / 2], -1)
        return clip(.5 + .85 * (.8 * wob(p, 7, seed + 4) + .5 * wob(p, 2.6, seed + 5) - .95 + 1.4 * sm(.66, 1., np.maximum(np.abs(u), np.abs(v)))), 0, 1)
    with m.at(kit.move(at[0], -.25, at[1]) @ kit.turn(yaw, "Y") @ kit.turn(.05 * (-1) ** seed, "Z") @ kit.turn(.03, "X")):
        U, V = np.meshgrid(np.linspace(-1, 1, int(W / .4)), np.linspace(-1, 1, int(L / .4)), indexing="ij")
        g = lie(U, V)
        m.grid("hullred", g, worn(U, V), rise=0 * U - .42)
        for k, n in ((0, int(L / .91)), (1, int(W / 1.75))):           # plate floors with manholes, girders between them
            for q in np.linspace(-.97, .97, n):
                t = np.linspace(-1, 1, int((W, L)[k] / .45))
                u, v = (t, 0 * t + q) if k == 0 else (0 * t + q, t)
                top = lie(u, v, -.03)
                low = lie(u, v, -1.6)
                f = np.stack([low * (1 - a) + top * a for a in np.linspace(0, 1, 4)], 1)
                w = np.repeat(worn(u, v)[:, None], 4, 1) * [.80, .74, .74, .86] + .30 * (np.sin(t * (W, L)[k] / 1.75 * math.tau)[:, None] > .5) * np.array([0, .9, .9, 0])
                m.grid("rust", f, clip(w, 0, 1))
        m.grid("rust", lie(U[::2, ::2], V[::2, ::2], -1.62), worn(U, V)[::2, ::2] * .8)
        t = np.linspace(-.9, .9, 40)                                        # rust hangs where the plates still are, not where the edge was
        reach = np.linspace(.99, .4, 24)
        for side in (-1, 1):
            for across, count in ((True, 26), (False, 20)):
                q = np.broadcast_to(t[:, None], (40, 24))
                u, v = (side * reach + 0 * q, q) if across else (q, side * reach + 0 * q)
                sound = worn(u, v) < .42
                k = sound.argmax(1)
                on = sound.any(1)
                i = np.arange(40)
                line = lie(u[i, k], v[i, k])
                for run in np.split(i, np.flatnonzero((np.abs(np.diff(k)) > 2) | ~on[1:] | ~on[:-1]) + 1):
                    if len(run) > 2 and on[run].all():
                        m.hang(line[run], max(2, count * len(run) // 40), .7, .034)
    drift(m, at, W * .47, .40, 2.6, yaw, L * .47)


def dish(m, c, tilt, r=.13, k=22):
    m.lathe("china", [(0, .004), (r * .62, .004), (r * .70, .0), (r * .72, .010), (r, .026), (r * .97, .031), (r * .64, .016), (0, .014)], k, c, tilt)


def debris():
    """Finds of the field between the halves: two pieces of the double bottom, a low pressure cylinder that tore off the engines, a flattened
    funnel, a cargo crane, and small things: dishes in the rows they were packed in (as on the pictures of 1987), pots, bottles, a bath, tiles, coal."""
    m = Stern("titanic-debris").lines(269.1, 28.2, 19.7)
    r = m.rng
    bottom(m, (0, 0), .15, 21, 15, 1)
    bottom(m, (-27, 21), 1.1, 13, 10, 2)
    with m.at(kit.move(23, 1.15, -15) @ kit.turn(.8, "Y") @ kit.turn(1.45, "X") @ kit.turn(.5, "Y")):         # the cylinder on its side
        cylinder(m, 1.52, 0, -1.5, 2.95)
        for a in (-.7, .7):
            m.prism("iron", (a * 1.6, -1.6, .3), (a * 2.3, -3.9, .5), (.30, .24), (.36, .22))
    drift(m, (23, -15), 1.6, .5, 2.4, .8, 2.2)
    a, k = np.meshgrid(np.linspace(0, math.tau, 65), np.linspace(-1, 1, 44), indexing="ij")                      # a funnel, trodden flat
    p = np.stack([np.cos(a) * 3.7, 0 * a, k * 8.5], -1)
    g = np.stack([33 + 4.6 * np.cos(a) + .5 * wob(p, 9, 4), .55 + .62 * np.sin(a) + .28 * crease(p, 5, 1) + .12 * wob(p, 2.4, 2) + .25 * k ** 2, 12 + k * 8.5 + .7 * wob(p, 6, 3)], -1)
    w = clip(.42 + .8 * (wob(p, 6, 6) + .5 * wob(p, 2.2, 7) - 1.0 + 1.3 * sm(.75, 1, np.abs(k))), 0, 1)
    w[-1], g[-1] = w[0], g[0]
    m.grid("rustpale", g, w)
    crane(m, (-16, .45, -24), 1.9, 1.55)
    for i in range(4):                                                 # dishes stand as they stood in a case that rotted away
        with m.at(kit.move(-14 + 6 * i, .02, 14 + 3 * (i % 2)) @ kit.turn(i * 1.1, "Y")):
            for row in range((7, 2, 4, 3)[i]):
                n, lean, bow = int(r.integers(14, 34)), r.normal(.30, .10), r.normal(0, .10)
                for j in range(n):
                    if r.random() < .06:
                        continue
                    f = max(j - n + 5, 0) / 5                          # towards the open end they lie down
                    dish(m, (j * .036 + r.normal(0, .005) + .10 * f, .105 - .05 * f + r.normal(0, .006), row * .31 + bow * (j / n) ** 2 + r.normal(0, .012)), (1, lean + 1.3 * f ** 2 + r.normal(0, .05), r.normal(0, .07)))
                for _ in range(2):
                    dish(m, (n * .036 + r.uniform(.15, .6), .03, row * .31 + r.normal(0, .15)), (r.normal(0, .3), 1, r.normal(0, .3)))
    for _ in range(110):
        q = r.uniform(0, 1) ** .7 * 40
        t = r.uniform(0, math.tau)
        x, z = math.cos(t) * q, math.sin(t) * q
        kind = r.random()
        if kind < .55:
            dish(m, (x, .012, z), (r.normal(0, .25), 1, r.normal(0, .25)), r.uniform(.07, .14), 26)
        elif kind < .72:                                               # bottles
            d = (r.normal(), r.normal(0, .12), r.normal())
            m.lathe("bronze", [(0, 0), (.036, 0), (.038, .02), (.038, .18), (.016, .235), (.014, .29), (.017, .295), (0, .295)], 18, (x, .035, z), d)
        elif kind < .84:                                               # copper pots of the galleys
            R = r.uniform(.12, .24)
            m.lathe("bronze", [(0, .012), (R, .012), (R, R * 1.1), (R * 1.05, R * 1.12), (R * 1.04, .0), (0, 0)], 30, (x, .03, z), (r.normal(0, .5), 1, r.normal(0, .5)))
        else:                                                          # floor tiles, some still side by side
            for i in range(3):
                for j in range(3):
                    if r.random() < .6:
                        m.box_("hullwhite" if (i + j) % 2 else "hullred", (x + i * .155, .02 + r.uniform(0, .012), z + j * .155), (.075, .006, .075), kit.turn(r.normal(0, .04), "Y") @ kit.turn(r.normal(0, .06), "X"))
    s, t = np.meshgrid(np.linspace(0, math.tau, 41), np.linspace(0, 1, 9), indexing="ij")                        # a bath from the officers' cabins
    e = np.stack([.36 * np.sign(np.cos(s)) * np.abs(np.cos(s)) ** .7 * (.62 + .38 * t ** .5), .03 + .5 * t ** 1.6, .84 * np.sign(np.sin(s)) * np.abs(np.sin(s)) ** .7 * (.72 + .28 * t ** .5)], -1)
    with m.at(kit.move(8.5, .02, 17.5) @ kit.turn(.6, "Y") @ kit.turn(.16, "Z")):
        m.grid("hullwhite", e)
        m.pipes("hullwhite", e[None, :, -1] + [0, .01, 0], [.026], 8)
    for i in range(5):                                                 # cast ends of deck benches, the slats are eaten
        x, z, q = r.uniform(-22, 26), r.uniform(-22, 24), r.uniform(0, 6)
        with m.at(kit.move(x, .05, z) @ kit.turn(q, "Y") @ kit.turn(1.45, "X")):
            t = np.linspace(0, 1, 13)
            m.pipes("iron", np.stack([np.stack([-.05 - .22 * t ** 2, .42 + .46 * t, 0 * t], 1), np.stack([-.05 + .50 * t, .42 - .03 * np.sin(t * 6), 0 * t], 1), np.stack([.42 + .06 * np.sin(t * 3), .42 * (1 - t), 0 * t], 1), np.stack([-.04 - .1 * np.sin(t * 3), .42 * (1 - t), 0 * t], 1), np.stack([-.18 + .62 * t, .62 + .10 * np.sin(t * 3.1), 0 * t], 1)]), np.full(5, .018), 7)
    ground(m, 46, 330, 230, 2100)
    return m.done(-.6)


PARTS = {"stern": stern, "boilers": boilers, "debris": debris}

if __name__ == "__main__":
    for name in sys.argv[1:] or PARTS:
        out = wrecks.OUT / f"titanic-{name}.glb"
        model = PARTS[name]()
        triangles = kit.write_glb(model, out)
        wrecks.append_grown(model, out)
        print(f"titanic-{name:12s}{triangles:8d} triangles{out.stat().st_size // 1000:7d} KB", flush=True)
