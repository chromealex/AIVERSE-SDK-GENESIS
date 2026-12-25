"""Real animals of the other continents for the living planet (examples/herds.py), built on the zebra of beast_kinds.py.

    python3 tools/blender/herd_kinds.py OUT [--only bison] [--size 1024]

All of them walk on the toes of long legs like the zebra, so its limbs, skull and joints serve every one: they are made
thicker, thinner, longer. Trunk, neck, humps, horns, wool and paint are their own. Everything below is written in the
units of the zebra (its elbow at .74); `big` turns them into metres.

Sizes: Przewalski's horse 1.24-1.44 m at the withers, 200-300 kg; American bison bull 1.67-1.86 m, 460-990 kg; reindeer
.94-1.27 m, 55-180 kg; red deer stag 1.05-1.3 m, 160-240 kg; dromedary 1.8-2 m at the shoulder, 300-690 kg; guanaco 1.0-1.2 m, 90-140 kg (Wilson and
Mittermeier, Handbook of the Mammals of the World, vol. 2, 2011).
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import copy
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import Tube, ball, ear, fbm, field, hair, make, settle, spline, step, tube_mesh, unit  # noqa: E402
from beast_kinds import KINDS, _both, _bump, _mix, body_relief, zebra  # noqa: E402

FORE_PARTS, HIND_PARTS = {"shoulder", "forearm", "fore hoof", "triceps"}, {"thigh", "buttock", "haunch", "gaskin", "hock point", "hind hoof"}
SKULL = {"head", "jowl", "brow", "cheekbone", "chin", "nostril", "nose hole", "mouth"}
TRUNK = ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"]
POLL, NOSE, DEEP = np.array([.885, 0, 1.595]), np.array([.70, 0, -.714]), np.array([.714, 0, .70])
C = lambda *x: np.array(x)


class Kind:
    """One animal. trunk: nine nodes, neck: five, tail: five (x, y, z, half depth, half width)."""
    def __init__(self, big, trunk, neck, poll, pitch, skull, tail, extra=(), legs=(1., 1.), hoof=1., move=(0., 0.), wide=0.):
        self.big, self.trunk, self.neck, self.tail, self.extra = big, trunk, neck, tail, extra
        self.poll, self.skull, self.legs, self.hoof, self.move, self.wide = np.array([poll[0], 0, poll[1]]), skull, legs, hoof, move, wide
        a = np.radians(pitch)
        self.nose, self.deep = np.array([np.cos(a), 0, -np.sin(a)]), np.array([np.sin(a), 0, np.cos(a)])

    def face(self, p):
        """A point of the zebra's head on this head."""
        q, (length, depth, width) = np.asarray(p, float) - POLL, self.skull
        return self.poll + np.outer(q @ NOSE * length, self.nose) + np.outer(q @ DEEP * depth, self.deep) + np.outer(q[..., 1] * width, [0, 1, 0]) if q.ndim > 1 else self.face(q[None] + POLL)[0]

    def parts(self):
        own = [Tube("trunk", self.trunk, TRUNK, .05, egg=.10), *self.extra, Tube("neck", self.neck, ["chest", "neck1", "neck2", "neck3", "head"], .06, egg=.12),
               Tube("tail", self.tail, ["pelvis", "tail1", "tail1", "tail2", "tail2"], .03)]
        for t in zebra():
            s = t.s
            if t.name in SKULL:
                s[:, :3] = self.face(s[:, :3])
                s[:, 3] *= self.skull[1]
                s[:, 4] *= self.skull[2]
            elif t.name in FORE_PARTS | HIND_PARTS:
                hind = t.name in HIND_PARTS
                s[:, 3:] *= self.legs[hind] * (self.hoof / self.legs[hind] if "hoof" in t.name else 1)
                s[:, 0] += self.move[hind]
                s[:, 1] += self.wide
            else:
                continue
            own.append(t)
        for t in own:
            t = t if t.name in SKULL | FORE_PARTS | HIND_PARTS else copy.deepcopy(t)
            t.s = t.s * self.big
            t.k *= self.big
            yield t

    def joints(self):
        j = {k: np.array(v, float) for k, v in KINDS["zebra"]["joints"].items()}
        for k in j:
            if k in ("scapula", "humerus", "radius", "cannon", "hoof", "foreTip", "femur", "tibia", "metatarsus", "toe", "hindTip"):
                j[k] = j[k] + [self.move[k in ("femur", "tibia", "metatarsus", "toe", "hindTip")], self.wide, 0]
        n, t = np.array(self.neck, float)[:, :3], np.array(self.tail, float)[:, :3]
        j.update({f"neck{i}": (n[i - 1] + n[i]) / 2 for i in (1, 2, 3)}, head=self.face(j["head"]), ear=self.face(j["ear"]), tail1=t[0], tail2=t[2])
        return {k: tuple(v * self.big) for k, v in j.items()}

    def paint(self, B, v, n, rng):
        near = B.near(v)
        get = lambda names: sum(near[k][0] for k in names if k in near)
        return {"face": get(SKULL), "neck": get({"neck"}), "tail": get({"tail"}), "legs": get({"forearm", "fore hoof", "gaskin", "hind hoof", "hock point"})}

    def coat(self, colour):
        """colour(where, x, |y|, z, along the head from the poll to the nose 0-1, up of the skin) in the units of the zebra."""
        eye = self.face(KINDS["zebra"]["eyes"][0][0])

        def paint(a, v, n):
            u = v / self.big
            q = np.c_[u[:, 0], np.abs(u[:, 1]), u[:, 2]]
            along = (q - self.poll) @ self.nose / (.66 * self.skull[0])
            c = colour(a, q[:, 0], q[:, 1], q[:, 2], along, n)
            c = c * (1 + .16 * fbm(v * 30, 7, 3) + .10 * fbm(v * 6, 9))[:, None]
            c = _mix(c, C(.018, .014, .012), a["face"] * step(.90, .97, along) * step(.35, -.2, (q - self.poll) @ self.deep / self.skull[1] * 10) * .7)
            c = _mix(c, C(.02, .016, .014), step(.036, .022, np.linalg.norm((q - eye) * [.8, 1, 1.2], axis=1) / self.skull[2]))
            return _mix(np.clip(c, .004, .9), C(.030, .025, .021), step(.066, .056, q[:, 2])), np.where(q[:, 2] < .06, .5, .85)
        return paint

    def ears(self, length, width, colour, inner=(.40, .32, .25), along=(-.10, .30, 1.), front=(.45, .85, .10), at=(.915, .052, 1.625)):
        def sheets(low):
            nu, nv = (10, 7) if low else (70, 50)
            v, f, uv = ear(self.face(np.array(at)) * self.big, along, front, length * self.big, width * self.big, nu=nu, nv=nv)
            c = np.where(uv[:, 2:] > 0, inner, colour)
            return _both(v, f, _mix(c, c * .5, step(.8, 1., uv[:, 0])), np.full(len(v), .85), {"ear": np.ones(len(v))})
        return sheets

    def fur(self, rng, count, low, high, length, width, colour, lean, keep=None, spread=.22, droop=.25):
        """Tufts that grow from the skin inside a box: long wool, a beard, a tuft on a hump."""
        parts, big = list(self.parts()), self.big
        p = np.zeros((0, 3))
        for _ in range(200):
            if len(p) >= count:
                break
            q = rng.uniform(low, high, (40000, 3)) * big
            q = q[np.abs(field(parts, q)) < .012 * big]
            p = np.concatenate([p, q if keep is None else q[keep(q / big)]])
        else:
            raise SystemExit("fur: no skin in this box")
        p = settle(parts, p[:count])
        d = field(parts, p)
        g = unit(np.stack([field(parts, p + np.eye(3)[a] * .004) - d for a in range(3)], 1))
        way = unit(g * .45 + np.asarray(lean, float))
        long = length(p / big) if callable(length) else np.full(count, length)
        c = (colour(p / big) if callable(colour) else np.tile(colour, (count, 1))) * rng.uniform(.65, 1.3, (count, 1))
        return (*hair(p - g * .006 * big, way, long * big, width * big, c, rng, droop=droop, spread=spread), np.repeat(p, 8, 0))

    def brush(self, rng, count, length, colour, width=.010):
        """The hair at the end of the tail."""
        a, b = np.array(self.tail[3][:3]), np.array(self.tail[4][:3])
        t = rng.uniform(0, 1, count)[:, None]
        r = (a + (b - a) * t + rng.normal(0, .007, (count, 3))) * self.big
        way = unit(b - a) + [0, 0, -.4]
        return (*hair(r, np.tile(way, (count, 1)), np.full(count, length * self.big), width * self.big, np.array(colour) * rng.uniform(.7, 1.9, (count, 1)), rng, spread=.10), {"tail2": 1.})

    def entry(self, colour, sheets, hairs, facts, seed=3, fore=.23):
        z, b = KINDS["zebra"], self.big
        g = {**z["gait"], "stride": 1.27 * b, "period": 1.08 * b ** .5, "lift": .085 * b, "sink": .034 * b, "bob": .008 * b, "phase": {"hind": 0., "fore": fore}}
        eye, r = z["eyes"][0]
        return {"parts": lambda: list(self.parts()), "paint": self.paint, "coat": self.coat(colour), "relief": body_relief, "sheets": sheets, "hairs": hairs, "bump": _bump(220 / b, .003 * b, False),
                "cell": .0095 * b, "cage": .014 * b, "soft": .03 * b, "eyes": [(tuple(self.face(np.array(eye)) * b), r * self.skull[2] * b)], "joints": self.joints(), "gait": g, "facts": facts, "seed": seed}


def horns(lines, big, colour, tip, rough=.45):
    """Tubes on the head: lines of (x, y, z, radius)."""
    def make_(low):
        out = []
        for line in lines:
            v, f, along = tube_mesh(np.array(line, float) * big, 6 if low else 28, (.07 if low else .008) * big)
            out += _both(v, f, _mix(C(*colour), C(*tip), step(.35, 1., along)) * (1 + .15 * fbm(v * 40, 3))[:, None], np.full(len(v), rough), {"head": np.ones(len(v))})
        return out
    return make_


def upper(low, high, x):
    return step(low, high, x)


# ---- Przewalski's horse -------------------------------------------------------------------------------
HORSE = Kind(1.02, [[-.60, 0, 1.05, .10, .07], [-.545, 0, 1.045, .185, .15], [-.44, 0, 1.03, .24, .205], [-.28, 0, 1.00, .268, .245], [-.08, 0, .965, .292, .282], [.12, 0, .945, .295, .278], [.30, 0, .955, .288, .230], [.44, 0, .98, .255, .175], [.55, 0, 1.0, .175, .125]],
             [[.36, 0, 1.06, .255, .125], [.50, 0, 1.15, .215, .108], [.66, 0, 1.27, .172, .088], [.79, 0, 1.38, .137, .074], [.88, 0, 1.47, .112, .064]], (.89, 1.54), 48, (1.06, 1.08, 1.08),
             [[-.55, 0, 1.17, .045, .042], [-.62, 0, 1.12, .033, .033], [-.665, 0, 1.02, .025, .025], [-.680, 0, .92, .020, .020], [-.685, 0, .82, .014, .014]],
             [ball("withers", [.27, 0, 1.195], [.22, .085, .05], "chest", .09, -4), ball("croup", [-.40, 0, 1.185], [.17, .10, .115], "pelvis", .07, 8), ball("breast", [.53, .058, .95], [.10, .09, .065], "chest", .04, 62)], legs=(1.06, 1.05))


def horse_colour(a, x, y, z, along, n):
    c = _mix(C(.37, .205, .095), C(.60, .45, .29), np.maximum(step(-.1, -.8, n[:, 2]) * step(.55, .7, z), step(.95, .78, z) * step(.6, .7, z) * .7))
    c = _mix(c, C(.045, .030, .022), a["legs"] * step(.52, .38, z))
    c = _mix(c, C(.62, .53, .41), a["face"] * step(.62, .80, along))
    return _mix(c, C(.06, .038, .025), step(.022, .010, y) * step(1.1, 1.15, z) * step(.4, .8, n[:, 2]) * (1 - a["face"]))


def horse_hairs(rng):
    k = HORSE
    top = np.array([[p[0] - .5 * p[3] * .55, 0, p[2] + p[3] * .93] for p in k.neck] + [[*(k.poll + k.nose * .06 + k.deep * .07)]])
    crest, _ = spline(top, .002)
    at = rng.uniform(0, 1, 2600)
    i = (at * (len(crest) - 1)).astype(int)
    d = unit(np.gradient(crest, axis=0))[i]
    up = np.c_[-d[:, 2], 0 * at, d[:, 0]]
    roots = (crest[i] + np.c_[0 * at, rng.normal(0, .011, len(i)), 0 * at] - up * .035) * k.big
    mane = hair(roots, up, (.13 * step(0, .12, at) * step(1.15, .95, at) + .025) * k.big, .0095, C(.030, .020, .014) * rng.uniform(.6, 1.6, (len(i), 1)), rng, spread=.09)
    return [(*mane, np.repeat(roots, 8, 0)), k.brush(rng, 420, .42, (.022, .016, .013))]


# ---- American bison -----------------------------------------------------------------------------------
BISON = Kind(1.12, [[-.66, 0, 1.08, .10, .07], [-.60, 0, 1.05, .20, .15], [-.47, 0, 1.02, .275, .21], [-.28, 0, .99, .305, .25], [-.06, 0, .97, .34, .285], [.16, 0, .99, .39, .29], [.36, 0, 1.02, .42, .26], [.52, 0, 1.02, .37, .21], [.66, 0, 1.0, .24, .15]],
             [[.44, 0, 1.10, .36, .19], [.60, 0, 1.14, .30, .17], [.74, 0, 1.16, .26, .16], [.84, 0, 1.17, .22, .145], [.92, 0, 1.17, .19, .13]], (.93, 1.25), 62, (.92, 1.30, 1.55),
             [[-.62, 0, 1.17, .045, .04], [-.69, 0, 1.12, .030, .030], [-.725, 0, 1.00, .022, .022], [-.735, 0, .88, .018, .018], [-.74, 0, .78, .013, .013]],
             [ball("hump", [.25, 0, 1.38], [.38, .17, .12], "chest", .26, 7), ball("croup", [-.42, 0, 1.18], [.20, .12, .115], "pelvis", .10, 10), ball("brisket", [.58, 0, .74], [.17, .12, .09], "chest", .12, 25)], legs=(1.18, 1.12), hoof=1.15, wide=.02)


def bison_colour(a, x, y, z, along, n):
    front = np.clip(step(-.12, .14, x + .10 * fbm(np.c_[x, y, z] * 9, 3) - .12 * step(1.0, 1.3, z)) + a["neck"] + a["face"], 0, 1)
    c = _mix(C(.078, .048, .030), C(.036, .023, .015), front)
    c = _mix(c, C(.066, .041, .026), step(1.32, 1.5, z) * .6)
    c = _mix(c, C(.022, .015, .011), np.maximum(a["face"] * .85, step(.72, .5, z) * .7))
    return c


def bison_hairs(rng):
    wool = lambda p: _mix(C(.040, .025, .016), C(.072, .045, .028), step(1.2, 1.5, p[:, 2]) * step(.75, .4, p[:, 0]))
    dark = C(.024, .015, .010)
    k = BISON
    return [k.fur(rng, 2600, (-.06, -.4, .72), (.95, .4, 1.62), .075, .020, wool, (-.35, 0, -.9)),
            k.fur(rng, 700, (.86, -.3, 1.10), (1.10, .3, 1.42), .10, .018, dark, (.35, 0, -.6)),                               # the mop between the horns
            k.fur(rng, 420, (1.02, -.12, .60), (1.24, .12, .86), .125, .012, dark, (-.25, 0, -1.4), keep=lambda p: p[:, 2] < 1.72 - .80 * p[:, 0]),
            k.fur(rng, 700, (.20, -.3, .46), (.56, .3, .80), .13, .018, C(.032, .019, .012), (-.1, 0, -1.2)),                  # the breeches of the forelegs
            k.brush(rng, 160, .24, dark)]


def bison_sheets(low):
    k = BISON
    p = k.poll
    horn = [[p[0] + .03, .14, p[2] - .02, .042], [p[0] + .03, .215, p[2] - .01, .038], [p[0] + .035, .275, p[2] + .05, .030], [p[0] + .03, .285, p[2] + .13, .018], [p[0] + .02, .262, p[2] + .19, .004]]
    return horns([horn], k.big, (.060, .045, .035), (.018, .015, .013))(low) + k.ears(.13, .040, (.04, .025, .015), along=(-.25, 1., -.25), front=(.8, .2, .1), at=(.905, .070, 1.600))(low)


# ---- reindeer -----------------------------------------------------------------------------------------
DEER = Kind(.87, [[-.60, 0, 1.06, .09, .065], [-.545, 0, 1.055, .165, .13], [-.44, 0, 1.04, .215, .175], [-.28, 0, 1.01, .24, .21], [-.08, 0, .985, .26, .235], [.12, 0, .97, .265, .232], [.30, 0, .975, .26, .195], [.44, 0, .99, .23, .15], [.55, 0, 1.0, .16, .11]],
            [[.38, 0, 1.04, .235, .115], [.54, 0, 1.09, .195, .098], [.70, 0, 1.18, .165, .086], [.83, 0, 1.28, .132, .074], [.92, 0, 1.35, .105, .062]], (.93, 1.415), 34, (.80, .82, .95),
            [[-.57, 0, 1.17, .035, .035], [-.61, 0, 1.15, .032, .034], [-.64, 0, 1.12, .028, .030], [-.66, 0, 1.08, .020, .024], [-.67, 0, 1.04, .012, .014]],
            [ball("withers", [.27, 0, 1.18], [.22, .08, .045], "chest", .09, -4), ball("croup", [-.42, 0, 1.185], [.17, .09, .09], "pelvis", .07, 10)], legs=(.90, .90), hoof=1.22, move=(-.02, 0))


def deer_colour(a, x, y, z, along, n):
    c = _mix(C(.155, .100, .062), C(.105, .070, .046), step(.95, 1.2, z))
    c = _mix(c, C(.46, .39, .31), np.clip(a["neck"] * step(.42, .62, x) + step(.40, .56, x) * step(1.1, .85, z) * (1 - a["legs"]), 0, 1) * .85)
    c = _mix(c, C(.40, .33, .26), step(1.02, .90, z + .03 * fbm(np.c_[x, y, z] * 8, 5)) * step(.86, .92, z) * (1 - a["legs"]) * step(.4, .2, x) * .75)            # the pale line of the flank
    c = _mix(c, C(.62, .56, .48), np.maximum(step(-.3, -.8, n[:, 2]) * step(.6, .7, z), step(-.50, -.62, x + .03 * fbm(np.c_[x, y, z] * 10, 8)) * step(.85, .95, z)) * (1 - a["neck"]))
    c = _mix(c, C(.085, .058, .040), a["legs"] * step(.70, .55, z))
    c = _mix(c, C(.52, .46, .38), step(.115, .085, z) * .8)
    c = _mix(c, C(.115, .078, .054), a["face"])
    return _mix(c, C(.40, .34, .28), a["face"] * step(.80, .92, along))


def deer_sheets(low):
    k, p = DEER, DEER.poll
    q = lambda *pts: [[p[0] + x, y, p[2] + z, r] for x, y, z, r in pts]
    lines = [q((.01, .045, .03, .021), (-.09, .10, .17, .018), (-.15, .19, .38, .016), (-.09, .28, .60, .015), (.04, .31, .76, .013), (.16, .27, .86, .005)),
             q((.0, .055, .06, .014), (.12, .06, .10, .012), (.24, .05, .13, .010), (.31, .045, .19, .004)), q((-.07, .09, .14, .014), (.03, .13, .24, .012), (.13, .15, .32, .010), (.19, .15, .42, .004)),
             q((-.10, .275, .58, .012), (-.20, .30, .70, .009), (-.23, .30, .80, .003)), q((-.02, .305, .70, .011), (-.07, .32, .84, .008), (-.05, .31, .93, .003)), q((.06, .31, .78, .010), (.05, .30, .90, .007), (.08, .29, .99, .003)),
             q((.03, .13, .24, .010), (.04, .15, .33, .007), (.08, .16, .41, .003)), q((-.145, .20, .40, .010), (-.24, .22, .45, .006), (-.28, .22, .51, .002))]
    return horns(lines, k.big, (.20, .135, .085), (.42, .33, .24), .6)(low) + k.ears(.13, .036, (.15, .11, .08), along=(-.55, .75, .35), front=(.6, .5, -.1), at=(.895, .060, 1.61))(low)


def deer_hairs(rng):
    k = DEER
    return [k.fur(rng, 900, (.46, -.14, .72), (.90, .14, 1.22), .13, .013, C(.50, .44, .36), (-.15, 0, -1.2), keep=lambda p: p[:, 2] < .72 + .55 * p[:, 0]), k.brush(rng, 160, .07, (.62, .56, .48))]


# ---- red deer -----------------------------------------------------------------------------------------
STAG = Kind(.98, DEER.trunk, [[.38, 0, 1.05, .225, .115], [.52, 0, 1.17, .180, .098], [.66, 0, 1.31, .148, .084], [.78, 0, 1.44, .120, .072], [.86, 0, 1.54, .098, .060]], (.87, 1.61), 40, (.78, .80, .92),
            [[-.57, 0, 1.16, .035, .035], [-.61, 0, 1.13, .030, .032], [-.63, 0, 1.08, .026, .028], [-.645, 0, 1.03, .020, .022], [-.65, 0, .98, .012, .014]], DEER.extra, legs=(.88, .90), hoof=.95)


def stag_colour(a, x, y, z, along, n):
    c = _mix(C(.205, .112, .058), C(.150, .082, .044), step(1.0, 1.2, z))
    c = _mix(c, C(.095, .060, .040), a["neck"] * step(.45, .65, x) * .8)
    c = _mix(c, C(.36, .27, .18), step(-.3, -.8, n[:, 2]) * step(.6, .7, z) * (1 - a["neck"]) * .8)
    c = _mix(c, C(.50, .36, .21), step(-.52, -.60, x + .02 * fbm(np.c_[x, y, z] * 10, 8)) * step(.92, 1.0, z))
    c = _mix(c, C(.105, .068, .043), a["legs"] * step(.70, .5, z))
    return _mix(c, C(.135, .085, .055), a["face"] * .8)


def stag_sheets(low):
    k, p = STAG, STAG.poll
    q = lambda *pts: [[p[0] + x, y, p[2] + z, r] for x, y, z, r in pts]
    lines = [q((.0, .045, .03, .024), (-.06, .11, .15, .021), (-.13, .21, .35, .019), (-.13, .29, .55, .017), (-.07, .30, .72, .015), (-.02, .28, .86, .005)),
             q((.0, .055, .05, .016), (.09, .09, .10, .013), (.18, .10, .20, .004)), q((-.04, .09, .12, .014), (.05, .14, .20, .012), (.12, .15, .31, .004)), q((-.13, .22, .37, .014), (-.03, .25, .44, .011), (.05, .25, .54, .004)),
             q((-.08, .30, .70, .013), (-.14, .33, .80, .010), (-.15, .33, .90, .003)), q((-.09, .30, .68, .012), (-.02, .36, .77, .009), (.02, .38, .86, .003))]
    return horns(lines, k.big, (.125, .080, .050), (.46, .37, .27), .6)(low) + k.ears(.165, .042, (.17, .11, .07), along=(-.45, .85, .45), front=(.7, .5, -.1), at=(.900, .062, 1.61))(low)


def stag_hairs(rng):
    k = STAG
    return [k.fur(rng, 900, (.44, -.14, .84), (.84, .14, 1.36), .075, .011, C(.082, .050, .032), (-.15, 0, -1.2), keep=lambda p: p[:, 2] < .72 + .78 * p[:, 0]), k.brush(rng, 120, .05, (.28, .18, .10))]


# ---- dromedary ----------------------------------------------------------------------------------------
CAMEL = Kind(1.42, [[-.48, 0, 1.10, .09, .06], [-.44, 0, 1.08, .15, .11], [-.35, 0, 1.07, .19, .15], [-.22, 0, 1.06, .215, .185], [-.04, 0, 1.04, .25, .212], [.14, 0, 1.02, .28, .215], [.30, 0, 1.01, .28, .19], [.42, 0, 1.02, .24, .15], [.52, 0, 1.03, .16, .10]],
             [[.42, 0, 1.08, .165, .092], [.64, 0, 1.02, .118, .072], [.86, 0, 1.12, .097, .062], [.99, 0, 1.33, .082, .056], [1.05, 0, 1.50, .072, .052]], (1.05, 1.575), 16, (.62, .66, .80),
             [[-.45, 0, 1.18, .032, .032], [-.515, 0, 1.14, .022, .022], [-.54, 0, 1.03, .016, .016], [-.55, 0, .93, .013, .013], [-.555, 0, .84, .010, .010]],
             [ball("hump", [-.05, 0, 1.36], [.20, .125, .13], "spine", .15, 3), ball("hump top", [-.06, 0, 1.46], [.10, .07, .06], "spine", .10, 0), ball("croup", [-.33, 0, 1.20], [.15, .09, .07], "pelvis", .08, 18), ball("withers", [.27, 0, 1.24], [.16, .07, .05], "chest", .09, 0), ball("pad", [.40, 0, .745], [.06, .05, .035], "chest", .03, 0)],
             legs=(.84, .78), hoof=1.30, move=(0, .08))


def camel_colour(a, x, y, z, along, n):
    c = _mix(C(.40, .255, .135), C(.50, .36, .22), step(1.05, .6, z))
    c = _mix(c, C(.225, .125, .060), np.maximum(step(1.33, 1.47, z) * step(.35, .15, np.abs(x + .05)), a["neck"] * step(-.2, -.7, n[:, 2]) * .7))
    return _mix(c, C(.44, .30, .17), a["face"] * .8)


def camel_hairs(rng):
    brown, k = C(.20, .110, .052), CAMEL
    return [k.fur(rng, 700, (-.22, -.12, 1.40), (.12, .12, 1.62), .035, .012, brown, (-.6, 0, -.5), keep=lambda p: p[:, 2] > 1.41 + 4 * (p[:, 0] + .06) ** 2), k.fur(rng, 700, (.50, -.1, .84), (1.0, .1, 1.36), .075, .011, brown, (0, 0, -1.2), keep=lambda p: p[:, 2] < .92 + np.maximum(0, p[:, 0] - .80) * 1.5),
            k.brush(rng, 160, .16, (.05, .034, .022))]


# ---- guanaco ------------------------------------------------------------------------------------------
GUANACO = Kind(.88, [[-.52, 0, 1.05, .09, .07], [-.47, 0, 1.04, .165, .125], [-.37, 0, 1.02, .21, .17], [-.22, 0, 1.01, .232, .195], [-.04, 0, 1.0, .242, .205], [.14, 0, .99, .25, .20], [.30, 0, 1.0, .245, .175], [.42, 0, 1.02, .215, .14], [.51, 0, 1.04, .155, .105]],
               [[.38, 0, 1.10, .195, .115], [.52, 0, 1.25, .145, .090], [.63, 0, 1.42, .115, .075], [.70, 0, 1.58, .098, .066], [.75, 0, 1.70, .090, .060]], (.755, 1.785), 24, (.54, .66, .80),
               [[-.50, 0, 1.16, .045, .045], [-.56, 0, 1.13, .045, .048], [-.60, 0, 1.06, .042, .046], [-.62, 0, .98, .034, .038], [-.63, 0, .90, .020, .022]],
               [ball("withers", [.27, 0, 1.19], [.20, .08, .045], "chest", .09, 0), ball("croup", [-.36, 0, 1.18], [.15, .09, .08], "pelvis", .07, 14)], legs=(.88, .86), hoof=1.0, move=(0, .06))


def guanaco_colour(a, x, y, z, along, n):
    c = _mix(C(.345, .165, .070), C(.27, .125, .053), step(1.0, 1.2, z) * (1 - a["neck"]))
    pale = np.maximum(step(.0, -.7, n[:, 2]) * step(.6, .7, z), step(.90, .80, z + .02 * fbm(np.c_[x, y, z] * 9, 5)) * step(.70, .78, z) * .8)
    pale = np.maximum(pale, a["neck"] * step(.25, .75, n[:, 0] - .3 * n[:, 2]) * step(1.6, 1.3, z))
    c = _mix(c, C(.66, .59, .49), np.clip(pale, 0, 1))
    c = _mix(c, C(.56, .46, .34), a["legs"] * step(.62, .4, z) * .8)
    return _mix(c, C(.105, .092, .084), a["face"] * step(.05, .3, along))


def guanaco_hairs(rng):
    k = GUANACO
    return [k.fur(rng, 1500, (-.5, -.24, .72), (.5, .24, .96), .030, .009, lambda p: _mix(C(.62, .55, .45), C(.33, .16, .07), step(.80, .92, p[:, 2])), (-.4, 0, -.9)), k.brush(rng, 260, .12, (.24, .115, .050))]


HERDS = {
    "horse": HORSE.entry(horse_colour, HORSE.ears(.155, .036, (.30, .17, .085)), horse_hairs, {"latin": "Equus ferus przewalskii", "kg": 250}),
    "bison": BISON.entry(bison_colour, bison_sheets, bison_hairs, {"latin": "Bison bison", "kg": 700}),
    "reindeer": DEER.entry(deer_colour, deer_sheets, deer_hairs, {"latin": "Rangifer tarandus", "kg": 120}),
    "deer": STAG.entry(stag_colour, stag_sheets, stag_hairs, {"latin": "Cervus elaphus", "kg": 180}),
    "dromedary": CAMEL.entry(camel_colour, CAMEL.ears(.075, .026, (.30, .19, .10), along=(-.5, .35, .8), at=(.900, .056, 1.625)), camel_hairs, {"latin": "Camelus dromedarius", "kg": 480}, fore=.10),
    "guanaco": GUANACO.entry(guanaco_colour, GUANACO.ears(.155, .032, (.20, .15, .12), along=(-.15, .22, 1.)), guanaco_hairs, {"latin": "Lama guanicoe", "kg": 110}, fore=.16),
}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--only")
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--faces", type=int, default=18000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for name, kind in HERDS.items():
        if a.only in (None, name):
            make(name, kind, a.out, a.size, a.faces)


if __name__ == "__main__":
    main()
