"""The plates of the Earth for the time slider: where every continent stood, how high it was and what lay on it.
examples/evolution.py calls it for a planet that has <name>-plates.json beside its other data (docs/planet-time.md).

It writes into <planet>/evolution/:

    drift.json   turns of the plates by age and the ages of the cells below
    drift.jpg    one cell of 3 x 512 x 256 per age: woods, grass, land ice in the places of today; thick and thin
                 clouds, sand where they were then; heights in the places of today, ice of the seas where it was
    plates.png   the plate of every place of today, 255: none

What stands on what:

    0-540 Myr ago      turns: Cao et al. 2024; heights: Scotese & Wright 2018
    540-1800 Myr ago   turns: Cao et al. 2024; heights are drawn, higher far from the coast
    before             assumed: nuclei of continents drift apart, fewer and lower with age
    future             assumed: Australia and Africa go on north, the Atlantic closes again; then the plates stop

Climate, clouds, woods and sand are `genesis_globe` on the world put together for that age. Rocks know better than
the model when the poles had ice (Scotese et al. 2021) and since when plants grow on the land.
"""
import concurrent.futures as cf
import json
import math
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

W, H = 512, 256
EVERY = 20                                    # Myr between the cells of the last 540 Myr, three times more before
BED, DEEP = -4300.0, -2600.0                  # the ball under the plates; where the viewer cuts a plate (Epoch.h)
KNOWN, DATED = 1800, 540                      # Myr: turns and heights are published up to these
MARGIN, SEAM = 260.0, 260.0                   # km: the strip of sea a plate carries, half the widest seam that is closed
FOREST_AGO, PLANTS_AGO = 385, 470             # Stein et al. 2020; Rubinstein et al. 2010
# Share of the model's ice by age, Myr ago: poles had none for most of the past (Scotese et al. 2021).
ICE = [(0, 1), (3, .85), (14, .7), (33, .6), (35, .03), (255, .03), (285, .8), (330, .8), (355, .03), (435, .03), (440, .5), (445, .8), (450, .03), (KNOWN, 0)]


def smooth(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def code(m):
    return np.clip(np.round(128 + 127.5 * np.sign(m) * np.sqrt(np.abs(m) / 7000)), 1, 255).astype(np.uint8)


def decode(b):
    a = (np.asarray(b, np.float32) - 128) / 127.5
    return np.sign(a) * a * a * 7000


# ---- turns: quaternions x, y, z, w in the axes of the viewer ----------------------------------------
def spin(q, v):
    u = q[..., :3]
    c = np.cross(u, v) + q[..., 3:] * v
    return v + 2 * np.cross(u, c)


def after(a, b):
    """The turn b and then a."""
    x, y = a[..., :3], b[..., :3]
    return np.concatenate([a[..., 3:] * y + b[..., 3:] * x + np.cross(x, y), a[..., 3:] * b[..., 3:] - (x * y).sum(-1, keepdims=True)], -1)


def back(q):
    return q * np.array([-1, -1, -1, 1])


def about(axis, degrees):
    a = math.radians(degrees) / 2
    return np.array([*(np.asarray(axis) / np.linalg.norm(axis) * math.sin(a)), math.cos(a)])


def between(a, b, k):
    b = np.where((a * b).sum(-1, keepdims=True) < 0, -b, b)
    o = np.arccos(np.clip((a * b).sum(-1, keepdims=True), -1, 1))
    f = np.maximum(np.sin(o), 1e-9)
    q = np.where(o < 1e-5, a + (b - a) * k, (np.sin((1 - k) * o) * a + np.sin(k * o) * b) / f)
    return q / np.linalg.norm(q, axis=-1, keepdims=True)


def soften(rgb, radius):
    """The viewer draws the small pattern of clouds itself; the grain of the map would only weigh."""
    n = 16
    wide = np.concatenate([rgb[:, -n:], rgb, rgb[:, :n]], 1)
    return np.asarray(Image.fromarray(wide).filter(ImageFilter.GaussianBlur(radius)))[:, n:-n]


def point(lat, lon):
    la, lo = np.radians(lat), np.radians(lon)
    return np.stack([np.cos(la) * np.cos(lo), np.sin(la) * np.ones_like(lo), -np.cos(la) * np.sin(lo)], -1)


def places(w, h):
    return point((90 - (np.arange(h) + .5) * 180 / h)[:, None], ((np.arange(w) + .5) * 360 / w - 180)[None])


def pixel(v, w, h):
    y = (np.arccos(np.clip(v[..., 1], -1, 1)) / np.pi * h).astype(int)
    x = ((np.arctan2(-v[..., 2], v[..., 0]) / (2 * np.pi) + .5) * w).astype(int)
    return np.minimum(y, h - 1), x % w


def noise(v, size, seed):
    """Smooth noise on the ball, 0..1 about .5: waves in random directions."""
    r = np.random.default_rng(seed)
    out, total = np.zeros(v.shape[:-1]), 0
    for octave in range(5):
        k = size * 1.9 ** octave
        for _ in range(7):
            d = r.normal(size=3)
            out += np.sin(v @ (d / np.linalg.norm(d)) * k + r.uniform(0, 2 * np.pi)) * .6 ** octave
            total += .6 ** octave
    return np.clip(.5 + out / total * 1.6, 0, 1)


def reach(v, of, to, most):
    """From the places `of` to the nearest of `to`: km (`most` and more: not looked for) and its index."""
    far, which = np.full(of.size, 1e5, np.float32), np.zeros(of.size, int)
    edge = to & ~(np.roll(to, 1, 0) & np.roll(to, -1, 0) & np.roll(to, 1, 1) & np.roll(to, -1, 1))
    at, goal, flat = np.flatnonzero(of), np.flatnonzero(edge), v.reshape(-1, 3).astype(np.float32)
    step = max(1, 40_000_000 // max(goal.size, 1))
    # Only what lies in the same belt of latitude can be near.
    height = np.degrees(np.arcsin(np.clip(flat[:, 1], -1, 1)))
    slack = most / 111 + 1
    for lat in range(-90, 90, 10):
        some = at[(height[at] >= lat) & (height[at] < lat + 10)]
        there = goal[(height[goal] >= lat - slack) & (height[goal] <= lat + 10 + slack)]
        if there.size:
            for i in range(0, some.size, step):
                dots = flat[some[i:i + step]] @ flat[there].T
                best = dots.argmax(1)
                far[some[i:i + step]] = np.arccos(np.clip(dots[np.arange(best.size), best], -1, 1)) * 6371
                which[some[i:i + step]] = there[best]
    return far.reshape(of.shape), which.reshape(of.shape)


class Plates:
    def __init__(self, path):
        d = json.loads(path.read_text(encoding="utf-8"))
        full = np.asarray(Image.open(path.with_suffix(".png")))
        self.rows, self.source = d["plates"], d["source"]
        self.n = len(d["plates"])
        s = full.shape[1] // W
        self.id, self.born = full[s // 2::s, s // 2::s, 0].astype(int), full[s // 2::s, s // 2::s, 1] * 10.0
        self.v = places(W, H)
        self._margins(full[..., 0])
        # Places of today without a plate take what the nearest plate has, a few cells wide: colours do not bleed in from nowhere.
        self.near, rows, cols = self.id.copy(), *np.indices((H, W))
        self.row, self.col = rows.copy(), cols.copy()
        for _ in range(5):
            for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                y, x = np.clip(rows + dy, 0, H - 1), (cols + dx) % W
                take = (self.near >= self.n) & (self.near[y, x] < self.n)
                self.near, self.row, self.col = (np.where(take, m[y, x], m) for m in (self.near, self.row, self.col))
        self.near = np.minimum(self.near, self.n - 1)
        self.far = (self.id >= self.n) & (self.row == rows) & (self.col == cols)
        self.ages = [float(a) for a in d["ages"]]                                      # Myr ago
        self.turn = [np.array(t, float).reshape(-1, 4) for t in d["turns"]]
        past = np.asarray(Image.open(path.with_name(path.stem.replace("plates", "past") + ".png"))).reshape(-1, H, W)
        self.dated = [(float(a), past[i]) for i, a in enumerate(d["heights"])]
        self.rough = noise(self.v, 9, 5)
        self.nuclei = noise(self.v, 14, 11)
        area = np.sin((np.arange(H) + .5) / H * np.pi)[:, None] * np.ones((1, W))
        self.area = area
        self.middle = np.stack([(self.v * ((self.id == p) * area)[..., None]).sum((0, 1)) for p in range(self.n)])
        self.middle /= np.maximum(np.linalg.norm(self.middle, axis=1, keepdims=True), 1e-9)
        self.size = np.array([((self.id == p) * area).sum() for p in range(self.n)]) / area.sum()
        self._older()
        self._future()

    def _margins(self, names):
        """A strip of sea round every plate goes with it: there the seams between plates that stand together are closed."""
        self.core = self.id < self.n
        s = names.shape[1] // W
        v, held = places(W * 2, H * 2), names[s // 4::s // 2, s // 4::s // 2]
        near, which = reach(v, held >= self.n, held < self.n, MARGIN)
        strip = np.where(near < MARGIN, held.ravel()[which], 255).astype(np.uint8)
        wide = np.repeat(np.repeat(strip, s // 2, 0), s // 2, 1)
        self.names = np.where(names < self.n, names, wide)
        self.id = np.where(self.core, self.id, self.names[s // 2::s, s // 2::s])

    def close(self, on, z, wide):
        """Seams narrower than about twice `wide` km between plates that stand together: which places, and how high."""
        if wide < 20 or not on.any():
            return np.zeros_like(on), z
        far, _ = reach(self.v, ~on, on, wide)
        grown = on | (far < wide)
        back_, _ = reach(self.v, grown, ~grown, wide)
        seam = grown & ~on & (back_ >= wide)
        def blur(m):
            m = m.astype(np.float32)
            for axis in (0, 1, 0, 1):
                m = sum(np.roll(m, k, axis) for k in range(-4, 5)) / 9
            return m
        return seam, blur(np.where(on, np.maximum(z, -400), 0)) / np.maximum(blur(on), 1e-3)

    def _older(self):
        """Before the published turns: the pieces that already existed push each other apart."""
        old = [p for p in range(self.n) if ((self.id == p) & (self.born >= 1900)).any()]
        q, c = self.turn[self.ages.index(KNOWN)].copy(), None
        weight = np.sqrt(self.size)
        for age in range(KNOWN + 50, 4551, 50):
            c = spin(q, self.middle)
            for p in old:
                away = np.zeros(3)
                for o in old:
                    if o != p:
                        gap = c[p] - c[o]
                        r = np.linalg.norm(gap) + .05
                        away += gap / r * weight[o] * math.exp(-r / .7) / r
                axis = np.cross(c[p], away + .06 * np.cross(c[p], [.3, 1, .2]))         # and all of them go round slowly
                far = min(4.0, 14 * np.linalg.norm(axis))
                if far > .01:
                    q[p] = after(about(axis, far), q[p])
            if age % 100 == 0:
                self.ages.append(float(age))
                self.turn.append(q.copy())

    def group(self, p):
        lon, lat = math.degrees(math.atan2(-self.middle[p][2], self.middle[p][0])), math.degrees(math.asin(self.middle[p][1]))
        if lat < -60:
            return "antarctica"
        if lon < -30 and not (lat > 55 and lon < -168):
            return "north" if lat > 13 else "south"
        if lon > 110 and lat < -1 or lon > 165 and lat < 20:
            return "australia"
        if lat < 36 and -30 <= lon < 36 or lat < 30 and 36 <= lon < 60 or lat < 0 and lon < 60:
            return "africa"
        return "asia"

    def _future(self):
        """Assumed: the Atlantic closes the way it opened, Australia and Antarctica come to Asia (after the idea of Scotese)."""
        at = lambda a: self.turn[self.ages.index(a)]
        big = {"africa": 701, "north": 101, "south": 201}
        row = {k: next(i for i, r in enumerate(self.rows) if r["id"] == v) for k, v in big.items()}
        still = np.array([0, 0, 0, 1.0])
        shut = {k: after(back(at(200.0)[row["africa"]]), at(200.0)[row[k]]) for k in ("north", "south")}      # against Africa, before the ocean
        def move(lat, lon, lat1, lon1, twist=0):
            a, b = point(np.float64(lat), np.float64(lon)), point(np.float64(lat1), np.float64(lon1))
            return after(about(b, twist), about(np.cross(a, b), math.degrees(math.acos(np.clip(a @ b, -1, 1)))))
        africa = {50: move(5, 20, 11, 21, 3), 150: move(5, 20, 15, 20, 8), 250: move(5, 20, 16, 18, 10)}
        steps = {
            "africa": africa,
            "asia": {50: move(55, 90, 56, 92, -3), 150: move(55, 90, 56, 88, -8), 250: move(55, 90, 55, 82, -10)},
            "north": {50: move(45, -100, 43, -108, 4), 100: move(45, -100, 41, -104, 4), 250: after(africa[250], shut["north"])},
            "south": {50: move(-15, -58, -13, -66, -3), 100: move(-15, -58, -12, -63, -3), 250: after(africa[250], shut["south"])},
            "australia": {50: move(-25, 134, -6, 136, 6), 150: move(-25, 134, 4, 128, 14), 250: move(-25, 134, 6, 118, 20)},
            "antarctica": {50: move(-80, 80, -76, 95), 150: move(-80, 80, -50, 104, 20), 250: move(-80, 80, -27, 98, 35)},
        }
        which = [self.group(p) for p in range(self.n)]
        self.groups = which
        for ahead in range(25, 251, 25):
            q = np.zeros((self.n, 4))
            for p in range(self.n):
                keys = [(0, still), *sorted(steps[which[p]].items())]
                i = max(i for i in range(len(keys) - 1) if keys[i][0] <= ahead)
                (a, x), (b, y) = keys[i], keys[i + 1]
                q[p] = between(x[None], y[None], (ahead - a) / (b - a))[0]
            self.ages.insert(0, float(-ahead))
            self.turn.insert(0, q)

    def at(self, ago):
        ages = self.ages
        ago = min(max(ago, ages[0]), ages[-1])
        i = min(int(np.searchsorted(ages, ago, "right")) - 1, len(ages) - 2)
        return between(self.turn[i], self.turn[i + 1], (ago - ages[i]) / (ages[i + 1] - ages[i]))

    def lookup(self, q):
        """For every place of the world of then: the plate on it (the later one lies on top, as in the viewer), row and column of today."""
        plate = np.full((H, W), -1)
        row, col = np.zeros((H, W), int), np.zeros((H, W), int)
        for p in range(self.n):
            far = np.arccos(np.clip((self.v[self.id == p] @ self.middle[p]).min(initial=1), -1, 1)) + .02
            near = self.v @ spin(q[p], self.middle[p]) >= math.cos(min(far, math.pi))
            y, x = pixel(spin(back(q[p]), self.v[near]), W, H)
            on = self.id[y, x] == p
            plate[near] = np.where(on, p, plate[near])
            row[near], col[near] = np.where(on, y, row[near]), np.where(on, x, col[near])
        return plate, row, col

    def heights(self, ago, q, today):
        """Heights over the sea of then in the places of today, m; deeper than the cut where there was no crust."""
        if ago <= 0:
            return today
        def dated(a):
            i = min(max(j for j, (x, _) in enumerate(self.dated) if x <= a), len(self.dated) - 2)
            (a0, x), (a1, y) = self.dated[i], self.dated[i + 1]
            k = (a - a0) / (a1 - a0)
            m = [today if s == 0 else np.where(c > 0, decode(c), -7000) for s, c in ((a0, x), (a1, y))]
            return m[0] * (1 - k) + m[1] * k
        if ago <= DATED:
            return dated(ago)
        there = self.core & (self.born >= min(ago, 2000))
        if ago > 2000:                                         # the older, the smaller the nuclei
            there &= self.nuclei > .30 + .32 * smooth(2000, 4300, ago)
        if ago > 4400:
            there &= False
        plate, row, col = self.lookup(q)
        world = (plate >= 0) & there[row, col]
        inland = self.inland(world | self.close(world, np.zeros((H, W)), SEAM)[0])
        y, x = pixel(spin(q[np.minimum(self.id, self.n - 1)], self.v), W, H)
        drawn = -150 + 850 * (1 - np.exp(-inland[y, x] / 600)) + 1300 * (self.rough - .5) - 500 * smooth(1800, 3300, ago)
        out = np.where(there, drawn, -7000)
        if ago < 620:
            k = smooth(DATED, 620, ago)
            out = dated(DATED) * (1 - k) + out * k
        return out

    def world(self, ago, q, today, bed):
        """Heights in the places of today and in those of then, and the plate, row and column of today at every place of then."""
        z = self.heights(ago, q, today)
        if ago > 0:
            z = np.where(self.core, z, -7000)
        plate, row, col = self.lookup(q)
        on = (plate >= 0) & (z[row, col] > DEEP)
        seam, fill = self.close(on, z[row, col], SEAM * float(smooth(10, 60, abs(ago))))
        world = np.where(seam, fill, np.where(on, z[row, col], bed))
        y, x = pixel(spin(q[self.near], self.v), W, H)                               # where a place of today was then
        # Under a neighbour the strip has the neighbour's ground, so no crack opens between the two.
        strip = ~self.core & ~self.far & (seam | on if abs(ago) > 30 else seam)[y, x]
        z = np.where(strip, world[y, x], z)
        # Drowned edges of today leave a chain of pools where two plates stood together: inside the land they were land.
        joint = np.zeros((H, W), bool)
        for axis in (0, 1):
            joint |= plate != np.roll(plate, 1, axis)
        for _ in range(4):
            joint = joint | np.roll(joint, 1, 0) | np.roll(joint, -1, 0) | np.roll(joint, 1, 1) | np.roll(joint, -1, 1)
        pool = self.close(world > 0, world, 220 * float(smooth(10, 60, abs(ago))))[0] & joint & (world > -900)
        world = np.where(pool, 90, world)
        z = np.where(pool[y, x] & ~self.far & (z > -900), np.maximum(z, 90), z)
        if abs(ago) > 30:
            z = np.where((world[y, x] > 0) & ~self.far, np.maximum(z, np.minimum(world[y, x], 150)), z)
        return z, world, on | seam, plate, row, col, y, x

    def inland(self, land):
        """Kilometres from every piece of land to the nearest sea."""
        v, m = self.v[::2, ::2].reshape(-1, 3).astype(np.float32), land[::2, ::2]
        edge = m & ~(np.roll(m, 1, 0) & np.roll(m, -1, 0) & np.roll(m, 1, 1) & np.roll(m, -1, 1))
        out = np.zeros(m.size, np.float32)
        if edge.any():
            shore = v[edge.ravel()]
            on = np.flatnonzero(m)
            out[on] = np.concatenate([np.arccos(np.clip((v[i] @ shore.T).max(1), -1, 1)) for i in np.array_split(on, 16)]) * 6371
        return np.repeat(np.repeat(out.reshape(m.shape), 2, 0), 2, 1) * land


def build(path, dst, now, today, seen, plain, level, paint, after_that, snowballs, log):
    """now: Gyr after birth. today: heights over the sea, 512 x 256. seen, plain: measured cover of today and the model's.
    level(t): the sea against today's, m. paint(t, heights): life map, clouds and sand of genesis_globe. after_that: ages of the model still to
    come, Gyr after birth. snowballs: (from, to) in Gyr ago. Returns the shares of sea, ice and woods by age."""
    p = Plates(path)
    ago = [*range(0, DATED + 1, EVERY), 445, *range(DATED + 3 * EVERY, KNOWN + 1, 3 * EVERY), 2000, 2300, 2600, 3000, 3500, 4000, 4400, -25, -50, -75, -100, -150, -200, -250]
    ago += [-(t - now) * 1000 for t in after_that if t > now + .26]
    soft = 3.0
    white = {}
    for a, b in snowballs:
        ago += [a * 1000 + soft, a * 1000, b * 1000, b * 1000 - soft]
        white.update({a * 1000: 1, b * 1000: 1})
    ago = sorted({round(float(a), 3) for a in ago})
    bed = BED + 900 * (noise(p.v, 5, 3) - .5)

    def one(a):
        t = now - a / 1000
        q = p.at(a)
        z, world, on, plate, row, col, y, x = p.world(a, q, today, bed)
        sea = level(t) if a < 0 else 0.0
        life, clouds = paint(None if a == 0 else t, world - sea)
        ice = life[..., 2].astype(np.float32)
        cover = life[y, x].astype(np.float32)
        if seen is not None:
            cover += (seen - plain) * (1 - smooth(0, 40, abs(a)))
        if a > 0:
            cold = float(np.interp(a, *zip(*ICE)))
            ice *= cold if a > 40 else max(cold, .55)
            # The great ice of the north is 3 Myr old, that of Antarctica 34 (Scotese et al. 2021).
            lat = np.degrees(np.arcsin(p.v[y, x][..., 1]))
            cover[..., 2] *= np.where(lat > 0, cold * (1 - .97 * smooth(3, 12, a)) if a < 40 else cold, cold)
            cover[..., 0] *= 1 - smooth(FOREST_AGO - 20, FOREST_AGO + 5, a)
            cover[..., 1] = np.maximum(cover[..., 1], .6 * life[y, x][..., 0] * smooth(FOREST_AGO - 20, FOREST_AGO + 5, a)) * (1 - smooth(PLANTS_AGO - 50, PLANTS_AGO, a))
            if a >= PLANTS_AGO:
                cover[..., :2] = 0
        # The model's poles are too dry for ice sheets; in the cold ages the land near them lay under ice.
        lat = np.abs(np.degrees(np.arcsin(p.v[y, x][..., 1]))) + 9 * (p.rough - .5)
        sheet = 255 * smooth(62, 67, lat) * (0 if a > DATED else smooth(.2, .5, cold) if a > 0 else 1 - smooth(150, 400, -a) if a < 0 else 0)
        if 0 < a < 40:                              # one pole only
            sheet = np.where((p.v[y, x][..., 1] < 0) & (a <= 34), 255 * smooth(62, 67, lat), 0)
        sheet = np.where(z > 0, sheet, 0) * smooth(0, 15, abs(a))
        cover[..., 2] = np.maximum(cover[..., 2], sheet)
        cover[..., :2] *= 1 - sheet[..., None] / 255
        cover[p.far] = 0
        if a in white:
            cover[...] = [0, 0, 255]
            ice[...] = 255
            clouds = clouds // np.array([3, 3, 1], np.uint8)
        cover, ice = np.clip(np.round(cover), 0, 255).astype(np.uint8), np.clip(np.round(ice), 0, 255).astype(np.uint8)
        clouds = soften(clouds, 2.2)
        flat = np.where(p.far, today if a == 0 else BED, z) if a else today
        heights = np.stack([code(flat), soften(np.repeat(ice[..., None], 3, 2), .8)[..., 0], np.zeros_like(ice)], -1)
        wet = world - sea < 0
        mean = lambda m: float(np.average(m, weights=p.area))
        lies = np.where(wet, ice, np.where(on, cover[row, col][..., 2], 0))
        numbers = mean(wet), mean(lies > 127), mean(np.where(on & ~wet, cover[row, col][..., 0], 0)) / 255
        return np.concatenate([cover, clouds, heights], 1), numbers

    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        made = list(pool.map(one, ago))
    made, times = made[::-1], [round(now - a / 1000, 5) for a in ago[::-1]]
    dst.mkdir(parents=True, exist_ok=True)
    Image.fromarray(np.concatenate([m[0] for m in made])).save(dst / "drift.jpg", quality=82, subsampling=0)
    Image.fromarray(p.names).save(dst / "plates.png", optimize=True)
    rows = [(round(now - a / 1000, 5), q) for a, q in zip(p.ages[::-1], p.turn[::-1]) if a / 1000 <= now]
    out = {"schema": 1, "now": now, "cell": [W, H], "plates": p.n, "known": round(now - KNOWN / 1000, 5), "dated": round(now - DATED / 1000, 5), "source": p.source,
           "ages": [t for t, _ in rows], "turns": [[round(float(x), 4) for x in q.ravel()] for _, q in rows], "cells": times}
    (dst / "drift.json").write_text(json.dumps(out, separators=(",", ":")), encoding="utf-8")
    log(f"  drift: {p.n} plates, {len(rows)} turns, {len(made)} cells, {(dst / 'drift.jpg').stat().st_size // 1024} + {(dst / 'drift.json').stat().st_size // 1024} KB")
    return times, [m[1] for m in made]
