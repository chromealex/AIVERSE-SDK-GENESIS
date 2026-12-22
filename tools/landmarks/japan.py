"""What the temples of Japan are put together from (docs/landmarks.md): tiled roofs that sink between ridge and eaves and rise at the corners, rafters, brackets, railings.
A roof stands round 0,0 with its ridge along x; every height is a number of the caller."""
import math

import numpy as np

from kit import Frame, srgb, wall

TILE, RIDGE = srgb('#3a3d40'), srgb('#46494b')


def cap(B, k, at, w, h, color):
    """The end of a rafter that looks out of side k."""
    x = np.array(((1, 0, 0), (0, 1, 0), (-1, 0, 0), (0, -1, 0))[k], float) * w / 2; z = np.array([0, 0, h / 2]); B.quad(at - x - z, at + x - z, at + x + z, at - x + z, 'wood', color)


class Roof:
    """Half sizes of the eaves, height of the eaves in their middle, height of the ridge; `gable`: how far from the eaves the gables stand, `lift`: how much the corners rise."""

    def __init__(self, hx, hy, eaves, ridge, gable, lift=.9, sag=1.28):
        self.hx, self.hy, self.eaves, self.ridge, self.gable, self.lift, self.sag = hx, hy, eaves, ridge, gable, lift, sag

    def z(self, along, d, side=False):
        """At `d` metres in from the eaves, `along` them from the middle."""
        full = self.hy if side else self.hx; a = np.clip(np.abs(along) / np.maximum(full - d, .01), 0, 1); rise = (self.ridge - self.eaves) * (np.asarray(d) / self.hy) ** self.sag
        return self.eaves + rise + self.lift * a ** 5 * np.clip(1 - np.asarray(d) / max(self.gable, .01), 0, 1) ** 1.5

    def at(self, k, along, d, up=0.):
        """k: 0 front (-y), 1 right, 2 back, 3 left."""
        side = k % 2; q = (self.hx if side else self.hy) - d; h = self.z(along, d, side) + up; along, q, h = np.broadcast_arrays(along, q, h)
        x, y = ((along, -q), (q, along), (-along, q), (-q, -along))[k]; return np.stack([x, y, h], -1)

    def build(self, B, stop=None, tile=TILE, ridge=RIDGE, wood=srgb('#4f3029'), board=srgb('#5f4236'), wide=.36, end=None, inner=None, edge=.22, fill=None):
        """stop: a skirt that ends this far in, at the wall of the storey above; inner: half sizes of the wall below, where the rafters begin."""
        deep = self.gable if stop is None else stop
        for k in range(4):
            side = k % 2; full = self.hy if side else self.hx; top = deep if side or stop is not None else self.hy; flat = full - (deep if stop is not None or side else self.gable)
            ribs = B.fine(.3); n = max(2, int(round(2 * full / wide))); step = 2 * full / n
            if ribs:
                u = np.concatenate([[-full + (i + v) * step for v in ((0, .28, .5, .72) if B.fine(.12) else (0, .5))] for i in range(n)] + [[full]]); h = np.concatenate([[(0, .075, .1, .075), (0, .1)][0 if B.fine(.12) else 1]] * n + [[0.]])
            else:
                u = np.linspace(-full, full, max(5, B.round(24)) * 2 + 1); h = np.zeros(len(u))
            limit = np.where(np.abs(u) <= flat, top, full - np.abs(u)); rows = max(3, B.round(14 if top > 5 else 9)); t = np.linspace(0, 1, rows + 1); d = t[:, None] * limit[None]
            B.grid(self.at(k, np.broadcast_to(u, d.shape), d, h[None]), np.stack([np.broadcast_to(u, d.shape), d], -1), 'concrete', tile, gloss=.2)      # dull tiles, else a low sun turns them white
            # The edge: ends of tiles, a board under them, the boards of the eaves with two rows of rafters.
            v = u if B.fine(.16) else np.linspace(-full, full, 25 if B.fine(1.) else 9); low = np.zeros_like(v); e = h if len(v) == len(u) else low
            B.grid(np.stack([self.at(k, v, low, -edge), self.at(k, v, low, e)]), np.stack([np.stack([v, low], -1), np.stack([v, low + edge], -1)]), 'concrete', tile, False)
            v = np.linspace(-full, full, 49 if B.fine(.3) else 13); reach = (deep if inner is None else full - inner[1 if side else 0]); s = np.linspace(0, 1, 4); m = np.clip(v, -(full - reach), full - reach)
            P = np.stack([self.at(k, v + (m - v) * q, np.full_like(v, reach * q), -edge - .02 - .16 * q) for q in s]); f = np.clip(s, 0, 1)[:, None]
            eave = self.at(k, v, np.zeros_like(v), -edge)[..., 2]; P[..., 2] = eave[None] * (1 - f) + (self.eaves - edge + .38 * (reach) * .35) * f; B.grid(P[::-1], np.stack(np.broadcast_arrays(v[None], s[::-1, None] * reach), -1), 'wood', board)
            if B.fine(.16):
                gap = .42; n = int(full * 2 / gap)
                for x in (np.arange(n) + .5) * 2 * full / n - full:
                    if abs(x) > full - .3:
                        continue
                    r = min(reach, max(full - abs(x), .4)); z0 = self.at(k, x, 0., -edge)[2]; z1 = z0 + (self.eaves - edge + .38 * reach * .35 - z0) * r / reach
                    a, b = self.at(k, x, .14), self.at(k, x, r); a[2], b[2] = z0 - .07, z1 - .07; B.beam(a, b, .11, .13, 'wood', wood); cap(B, k, a, .11, .13, wood)
                    a, b = self.at(k, x, min(1.1, r * .5)), b.copy(); a[2] = z0 + (z1 - z0) * min(1.1, r * .5) / r - .24; b[2] -= .17; B.beam(a, b, .13, .16, 'wood', wood); cap(B, k, a, .13, .16, wood)
        if inner is not None:      # the wall goes on up to the boards
            h = self.eaves - edge + .133 * max(self.hx - inner[0], self.hy - inner[1]) + .05; a, b = inner[0] - .24, inner[1] - .24; B.prism([(-a, -b), (a, -b), (a, b), (-a, b)], self.eaves - 1.2, h, 'lime' if fill is not None else 'wood', wood if fill is None else fill, False)
        # Ridges down the corners, each with a turned-up end.
        for sx in (-1, 1):
            for sy in (-1, 1):
                d = np.linspace(-.05, deep if stop is not None else self.gable, 9); p = np.stack([sx * (self.hx - d), sy * (self.hy - d), self.z(self.hx - d, np.maximum(d, 0)) + .16], -1); p[0, 2] += .12
                for a, b in zip(p, p[1:]):
                    B.beam(a, b, .42, .42, 'concrete', ridge); B.fine(.16) and B.beam(a + (0, 0, .25), b + (0, 0, .25), .22, .16, 'concrete', tile)
                a = p[0]; B.beam(a + (sx * -.1, sy * -.1, -.12), a + (sx * .12, sy * .12, .62), .46, .3, 'concrete', ridge, up=(sx, sy, 0))
        if stop is not None:
            return
        gx = self.hx - self.gable; ys = np.linspace(self.gable, self.hy, 9); hh = self.z(0., ys)
        for sx in (-1, 1):
            # The gable: boards, a field of dark lattice, the ornament that hangs under the point; its ridges run down to the corners.
            out = [(-(self.hy - d), h) for d, h in zip(ys, hh)] + [((self.hy - d), h) for d, h in zip(ys[::-1][1:], hh[::-1][1:])]; F = Frame((sx * (gx - .9), 0, 0), (0, sx, 0), (0, 0, 1)); low = float(hh[0]) - .1
            q = [(a, b - .25) for a, b in out]; B.face(F, [(q[0][0], low)] + [(a, max(b, low + .01)) for a, b in q][1:-1] + [(q[-1][0], low)], (), 0, 'wood', wood)
            if B.fine(.2):
                w = self.hy - self.gable
                for a in np.arange(-w + .5, w - .4, .34):
                    top = np.interp(abs(a), (self.hy - ys)[::-1], hh[::-1]) - .7; top > low + .2 and B.box(F, a - .05, a + .05, low, top, 0, .12, 'wood', board)
            for (a, b), (c, e) in zip(out, out[1:]):
                q = [(sx * (gx - .95), a * sx, b - .02), (sx * gx, a * sx, b - .02), (sx * gx, c * sx, e - .02), (sx * (gx - .95), c * sx, e - .02)]; B.quad(*(q[::-1]), 'wood', board)
                l = np.array([sx * gx, a * sx, b]), np.array([sx * gx, c * sx, e]); B.beam(l[0] + (-sx * .04, 0, -.26), l[1] + (-sx * .04, 0, -.26), .14, .52, 'wood', wood)
                for o, w, h, c_ in ((-.35, .42, .38, ridge), (-.02, .3, .16, tile)):
                    B.beam(l[0] + (sx * o, 0, .14), l[1] + (sx * o, 0, .14), w, h, 'concrete', c_)
            if B.fine(.3) and end is not None:
                B.slab(F.move(0, self.ridge - .75, .95), [(-.55, -.5), (-.3, -1.), (0, -1.35), (.3, -1.), (.55, -.5), (.35, 0), (-.35, 0)], -.08, .06, 'wood', wood); B.box(F.move(0, self.ridge - 1.3, 1.02), -.16, .16, -.16, .16, 0, .05, 'gold', end)
        # The ridge itself, in courses.
        for w, h0, h1, c in ((.62, -.15, .34, ridge), (.5, .34, .62, tile), (.58, .62, .72, ridge), (.34, .72, .92, tile)):
            B.box(Frame((0, 0, self.ridge), (1, 0, 0), (0, 0, 1), (0, -1, 0)), -gx - .1, gx + .1, h0, h1, -w / 2, w / 2, 'concrete', c, True)


def dolphin(B, x, z, sx, size, stuff, color):
    """The end of a ridge: a fin that curls inwards (shibi)."""
    o = [(-.42, 0), (.5, 0), (.62, .5), (.52, 1.05), (.18, 1.5), (-.35, 1.62), (-.6, 1.45), (-.2, 1.3), (.02, 1.02), (-.02, .7), (-.3, .45)]; F = Frame((x, 0, z), (sx * size, 0, 0), (0, 0, size), (0, -sx * size, 0))
    o = [(a, b) for a, b in o]; B.slab(F, o, -.2, .2, stuff, color); B.face(Frame(F.at, -F.x, F.y, -F.z), [(-a, b) for a, b in o][::-1], (), .2, stuff, color)
    if B.fine(.16):
        for k in range(5):
            t = k / 4; B.box(F, .1 + .1 * t, .56 - .1 * t, .2 + .24 * k, .26 + .24 * k, -.24, .24, stuff, color, True)


def bracket(B, f, x, y, color, reach=1.6, steps=3, wide=1.5):
    """Blocks and arms on a pillar that carry the eaves out; f: a frame of the wall."""
    B.box(f, x - .3, x + .3, y, y + .32, -.1, .42, 'wood', color)
    for i in range(steps):
        z = .3 + reach * (i + 1) / steps; h = y + .32 + i * .42; w = wide * (.55 + .45 * i / max(steps - 1, 1)); B.box(f, x - .1, x + .1, h, h + .24, -.1, z + .18, 'wood', color); B.box(f, x - w / 2, x + w / 2, h + .06, h + .26, z - reach / steps - .1, z - reach / steps + .1, 'wood', color, True)
        if B.fine(.25):
            for a in (-1, 0, 1):
                B.box(f, x + a * (w / 2 - .12) - .13, x + a * (w / 2 - .12) + .13, h + .26, h + .42, z - reach / steps - .13, z - reach / steps + .13, 'wood', color, True)


def balcony(B, hx, hy, z, color, wide=1.1, high=1., gaps=(), stuff='wood', cap=None):
    """A gallery round a storey with its railing; gaps: (side, from, to) left open for stairs."""
    for k in range(4):
        c = [(-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)]; f, l = wall(c[k], c[(k + 1) % 4], z); free = [(a, b) for s, a, b in gaps if s == k]
        parts = [(-l / 2, l / 2)] if not free else [(-l / 2, free[0][0]), (free[0][1], l / 2)]
        for a, b in parts:
            for y, w in ((high, .13), (high * .66, .08), (high * .2, .1)):
                (B.fine(.1) or w > .1) and B.box(f, a - .15, b + .15, y - w / 2, y + w / 2, -.12 - w / 2, -.12 + w / 2, stuff, color, True)
            if B.fine(.16):
                n = max(1, int(round((b - a) / 1.7)))
                for x in np.linspace(a, b, n + 1):
                    B.box(f, x - .07, x + .07, 0, high + .02, -.19, -.05, stuff, color, True)
