"""Birds over the herds of the living planet (examples/herds.py): two real ones and the flyers GENESIS computed.

    python3 tools/blender/herd_birds.py OUT --atlas ATLAS [--only kite] [--size 1024]

All of them soar: a spread wing with a hand of separate long feathers, a fan of a tail, a beak. The body is built from the
measures of a species; ATLAS is a finished atlas folder (examples/atlas.py), its flyers of open grassland are used. The
wing beats are made by herds.py from the bones.

Sizes: black kite .47-.60 m long, span 1.35-1.55 m, .63-.94 kg; turkey vulture .62-.81 m, 1.60-1.83 m, .85-2 kg
(Ferguson-Lees and Christie, Raptors of the World, 2001).
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import json
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import Tube, fbm, make, mirrored, sheet, step  # noqa: E402
from beast_kinds import _bump, _mix  # noqa: E402

C = lambda *x: np.array(x)
FLYERS = {"planet-of-an-f-star-hypothetical": "a.flyer.endo-endotherm-feathers-1-1.grassland-temperate-n", "super-earth-of-a-k-star-hypothetical": "a.flyer.endo-endotherm-feathers-1-1.grassland-temperate-n",
          "kepler-452b": "a.flyer.endo-endotherm-feathers-1-1.grassland-temperate-n"}

SKIN = "a.flyer.endo-ectotherm-skin-1-1.savanna-tropical-n"


def linear(c):
    c = np.asarray(c, float)
    return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


class Bird:
    """Measures in metres; `wing` is one wing from the shoulder to the tip, `chord` its width at the body."""
    def __init__(self, trunk, width, depth, neck, head, tail, wing, chord, colours, facts, speed, fork=0., hook=1.):
        self.L, self.W, self.D, self.neck, self.head, self.tail, self.wing, self.chord = trunk, width, depth, neck, head, tail, wing, chord
        self.c, self.facts, self.speed, self.fork, self.hook = colours, facts, speed, fork, hook
        self.z = .62 * wing                                                # high enough for the wings to beat above zero
        self.at = np.array([.24 * trunk, .30 * width, self.z + .22 * depth])      # the shoulder

    def parts(self):
        L, w, d, z = self.L, self.W / 2, self.D / 2, self.z
        s, n, h = L / 24, .5 * L + self.neck * .9, self.head
        self.poll = np.array([n, 0, z + .28 * d])
        x, up = self.poll[0], self.poll[2]
        return [Tube("trunk", [[-.62 * L, 0, z + .10 * d, .22 * d, .30 * w], [-.42 * L, 0, z + .04 * d, .55 * d, .62 * w], [-.12 * L, 0, z, .92 * d, .95 * w], [.16 * L, 0, z, d, w], [.38 * L, 0, z + .06 * d, .80 * d, .78 * w], [.52 * L, 0, z + .14 * d, .55 * d, .54 * w]],
                     ["tail1", "pelvis", "spine", "chest", "chest", "neck1"], .12 * L, step=s),
                Tube("neck", [[.40 * L, 0, z + .12 * d, .62 * d, .60 * w], [.5 * L + .5 * self.neck, 0, z + .22 * d, .46 * d, .44 * w], [x, 0, up, .26 * h, .25 * h]], ["chest", "neck2", "head"], .10 * L, step=s),
                Tube("head", [[x - .05 * h, 0, up, .22 * h, .22 * h], [x + .22 * h, 0, up + .02 * h, .27 * h, .25 * h], [x + .48 * h, 0, up - .02 * h, .18 * h, .16 * h]], "head", .12 * h, step=s / 2),
                Tube("beak", [[x + .42 * h, 0, up - .02 * h, .13 * h, .10 * h], [x + .66 * h, 0, up - .05 * h, .095 * h, .06 * h], [x + .82 * h, 0, up - .10 * h * self.hook, .05 * h, .032 * h], [x + .86 * h, 0, up - .19 * h * self.hook, .02 * h, .015 * h]], "head", .04 * h, step=s / 3)]

    def joints(self):
        L, z, a = self.L, self.z, self.at
        x = .5 * L + self.neck * .9
        wing = lambda u: tuple(a + [self.edge(u) * .5 - .15 * self.chord, self.wing * u, .10 * self.wing * u])
        return {"pelvis": (-.30 * L, 0, z), "spine": (-.05 * L, 0, z), "chest": (.18 * L, 0, z), "neck1": (.42 * L, 0, z + .04 * L), "neck2": (.42 * L + .35 * self.neck, 0, z + .05 * L), "neck3": (.42 * L + .7 * self.neck, 0, z + .05 * L), "head": (x, 0, z + .14 * self.D),
                "tail1": (-.52 * L, 0, z + .05 * self.D), "wing1": wing(0), "wing2": wing(.34), "wing3": wing(.62)}

    def edge(self, u):
        """The leading edge: forward to the wrist, then back."""
        u = np.asarray(u, float)
        return self.wing * (.085 * np.sin(np.pi * np.clip(u / .84, 0, 1)) - .10 * np.clip(u - .45, 0, 1) ** 1.3)

    def grid(self, line, back, nu, nv, thick):
        """A feathered surface between two lines of points, arched like a wing."""
        t = np.linspace(0, 1, nv)[None, :, None]
        P = line[:, None] * (1 - t) + back[:, None] * t
        width = np.linalg.norm(back - line, axis=1)[:, None]
        P[..., 2] += (.32 * width * t[..., 0] ** .6 * (1 - t[..., 0]))
        return sheet(P, thick * width * (.10 * (1 - t[..., 0]) ** 1.5 * (.3 + .7 * np.minimum(1, t[..., 0] * 9)) + .012))

    def sheets(self, low):
        out, W, c = [], self.wing, self.chord
        tie = lambda y: {b: s for b, s in zip(("wing1", "wing2", "wing3", "chest"), self.share(np.clip((np.abs(y) - self.at[1]) / W, 0, 1)))}

        def add(v, f, look):
            rough = np.full(len(v), .8)
            for side, (a, b) in (("L", (v, f)), ("R", mirrored(v, f))):
                out.append((a, b, look, rough, {k + side if k != "chest" else k: s for k, s in tie(v[:, 1]).items()}))
        nu, nv = (13, 5) if low else (150, 60)
        u = np.linspace(-.04, .74, nu)
        lead = self.at + np.stack([self.edge(u), W * u, .10 * W * u + .02 * W * np.sin(np.pi * np.clip(u, 0, 1))], 1)
        wide = c * (1 - .10 * step(.1, .5, u)) * (1 - .10 * step(.55, .76, u))
        if not low:
            wide = wide * (1 + .018 * np.sin(u * W / (.045 * c / .19) * np.pi))      # the ends of the feathers
        back = lead - np.stack([wide, 0 * u, .05 * wide], 1)
        v, f, uv = self.grid(lead, back, nu, nv, 1.)
        add(v, f, self.c["wing"](uv[:, 0] * .74, (uv[:, 1] + 1) / 2, uv[:, 2] > 0, v))
        root = lead[-1]
        for i, (a, long) in enumerate(((4, .23), (13, .272), (23, .285), (34, .27), (46, .235), (60, .195), (75, .16))):
            d = np.array([-np.sin(np.radians(a)), np.cos(np.radians(a)), .16 + .02 * i])
            d /= np.linalg.norm(d)
            start = root + (back[-1] - root) * (i + .35) / 7 - d * .05 * W
            s = np.linspace(0, 1, 5 if low else 40)
            w = .125 * c * (1 - .35 * step(.35, .7, s)) * (1 - step(.86, 1.02, s) * .85)
            mid = start + d * (s * (long + .05) * W)[:, None]
            across = np.array([d[1], -d[0], 0])
            v, f, uv = self.grid(mid + across * w[:, None], mid - across * w[:, None], len(s), 3 if low else 12, .35)
            add(v, f, self.c["wing"](.76 + .24 * uv[:, 0], .5 + .5 * uv[:, 1] * .4, uv[:, 2] > 0, v))
        # the tail: a fan on both sides of the middle
        nu, nv = (9, 5) if low else (90, 50)
        a = np.linspace(-1, 1, nu)
        z = self.z + .10 * self.D
        front = np.stack([np.full(nu, -.50 * self.L), a * .28 * self.W, np.full(nu, z)], 1)
        long = self.tail * (1 - self.fork * (1 - np.abs(a)) - (.10 if not self.fork else 0) * a ** 2)
        if not low:
            long = long * (1 - .02 * np.abs(np.sin(a * np.pi * 6)))
        end = front + np.stack([-long * np.cos(a * .36), long * np.sin(a * .36), -.03 * self.tail * np.abs(a)], 1)
        v, f, uv = self.grid(front[::-1], end[::-1], nu, nv, .3)
        out.append((v, f, self.c["tail"]((uv[:, 1] + 1) / 2, np.abs(uv[:, 0] * 2 - 1), v), np.full(len(v), .8), {"tail1": np.ones(len(v))}))
        return out

    @staticmethod
    def share(u):
        one, two, three = step(-.02, .06, u), step(.28, .40, u), step(.56, .68, u)
        return one * (1 - two), two * (1 - three), three, 1 - one

    def coat(self, a, v, n):
        q = v - self.poll
        along = q[:, 0] / self.head
        c = self.c["body"](along, (v[:, 2] - self.z) / self.D, n, v)
        c = _mix(c, self.c["beak"], step(.44, .52, along))
        return np.clip(c * (1 + .16 * fbm(v * [90, 160, 160], 5, 2))[:, None], .003, .9), np.where(along > .5, .4, .85)

    def entry(self):
        k, h = self.L / 24 / 3, self.head
        self.parts()
        eye = tuple(self.poll + [.30 * h, .205 * h, .07 * h])
        return {"parts": self.parts, "paint": lambda *_: {}, "coat": self.coat, "sheets": self.sheets, "hairs": lambda rng: [], "bump": _bump(400, .0008, False), "cell": k, "cage": .02 * self.chord / .19, "soft": .10 * self.D,
                "eyes": [(eye, .062 * h)], "joints": self.joints(), "limbs": (("chest", ["wing1", "wing2", "wing3"]),),
                "gait": {"stride": self.speed, "period": 1., "phase": {}, "duty": {}, "bob": 0, "sink": 0, "nod": 0}, "facts": {**self.facts, "wide": round(2 * (self.at[1] + self.wing), 3)}}


class Leather(Bird):
    """A flyer the model gives bare skin: no feathers, one sheet of skin from the flank to the tips of three long fingers.

    The skin hangs between the fingers in arcs, thick at the arm and thin behind it; the head is blunt, the tail ends in a small vane.
    """
    FINGERS = (.40, .66, .88)                                              # where each leaves the hand's edge, in shares of the wing

    def finger(self, u, t):
        """How near a point of the wing (along it, from front to back) is to a finger bone: 0 on it."""
        fan = [np.abs(u - (.34 + (f - .34) * step(0, .9, t))) for f in self.FINGERS]
        return np.min(fan, axis=0)

    def sheets(self, low):
        out, W, c = [], self.wing, self.chord
        nu, nv = (15, 6) if low else (260, 90)
        u = np.linspace(-.04, 1., nu)
        lead = self.at + np.stack([self.edge(u) * 1.15, W * u, .10 * W * u + .03 * W * np.sin(np.pi * np.clip(u, 0, 1))], 1)
        wide = 1.22 * c * np.clip(1 - np.clip(u, 0, 1) ** 2.6, .02, 1) ** .75
        ends = (-.04, *self.FINGERS, 1.)
        sag = sum(np.where((u >= a) & (u <= b), np.sin(np.pi * np.clip((u - a) / (b - a), 0, 1)), 0) for a, b in zip(ends, ends[1:]))
        wide = wide * (1 - .20 * np.clip(sag, 0, 1))
        back = lead - np.stack([wide, 0 * u, .06 * wide], 1)
        t = np.linspace(0, 1, nv)[None, :]
        P = lead[:, None] * (1 - t[..., None]) + back[:, None] * t[..., None]
        P[..., 2] += .30 * wide[:, None] * t ** .6 * (1 - t)
        bone = np.exp(-(self.finger(u[:, None], t) * W / .006) ** 2) * step(.32, .40, u)[:, None]
        arm = np.exp(-(t / .07) ** 2) * (1 - .55 * step(.0, 1., u))[:, None]
        v, f, uv = sheet(P, .0012 + .010 * arm * (W / .3) + .0032 * bone * (1 - .6 * t) * (W / .3))
        su, sv = uv[:, 0] * 1.04 - .04, (uv[:, 1] + 1) / 2
        hard = np.clip(np.exp(-(self.finger(su, sv) * W / .008) ** 2) * step(.32, .40, su) + np.exp(-(sv / .09) ** 2), 0, 1)
        vein = step(.10, .0, np.abs(fbm(np.c_[su * 26, sv * 9, 0 * su], 12, 4)))
        skin = _mix(self.c["skin"], self.c["thin"], step(.05, .45, sv) * (1 - hard))
        skin = _mix(skin, self.c["skin"] * .55, vein * .35 * (1 - hard)) * (1 + .12 * fbm(np.c_[su * 60, sv * 40, 0 * su], 5, 3))[:, None]
        skin = _mix(skin, self.c["dark"], step(.80, 1., su) * .5 + step(.90, 1., sv) * .4)
        skin = np.clip(np.where(uv[:, 2:] > 0, skin, skin * 1.12), .003, .9)
        tie = {b: s for b, s in zip(("wing1", "wing2", "wing3", "chest"), self.share(np.clip((v[:, 1] - self.at[1]) / W, 0, 1)))}
        for side, (a, b) in (("L", (v, f)), ("R", mirrored(v, f))):
            out.append((a, b, skin, np.full(len(v), .55), {k + side if k != "chest" else k: s for k, s in tie.items()}))
        n, z = (7, 5) if low else (60, 30), self.z + .10 * self.D            # the vane at the end of the tail
        a = np.linspace(0, 1, n[0])
        half = .30 * self.tail * np.sin(np.pi * a ** .7) + .002
        mid = np.stack([-.55 * self.L - self.tail * (.45 + .62 * a), 0 * a, np.full(n[0], z)], 1)
        v, f, uv = self.grid(mid + np.outer(half, [0, -1, 0]), mid + np.outer(half, [0, 1, 0]), *n, .25)
        out.append((v, f, np.clip(np.tile(_mix(self.c["thin"], self.c["dark"], np.array([.4])), (len(v), 1)) * (1 + .2 * fbm(v * 90, 4, 3))[:, None], .003, .9), np.full(len(v), .55), {"tail1": np.ones(len(v))}))
        return out

    def parts(self):
        L, d, w, h, z = self.L, self.D / 2, self.W / 2, self.head, self.z
        body = [q for q in super().parts() if q.name != "beak"]
        x, up = self.poll[0], self.poll[2]
        return [*body, Tube("snout", [[x + .30 * h, 0, up - .01 * h, .20 * h, .20 * h], [x + .60 * h, 0, up - .05 * h, .13 * h, .13 * h], [x + .84 * h, 0, up - .07 * h, .085 * h, .09 * h], [x + .95 * h, 0, up - .08 * h, .05 * h, .055 * h]], "head", .08 * h, step=L / 60),
                Tube("mouth", [[x + .42 * h, .17 * h, up - .11 * h, .010 * h, .03 * h], [x + .70 * h, .115 * h, up - .125 * h, .010 * h, .03 * h], [x + .97 * h, .03 * h, up - .13 * h, .010 * h, .03 * h]], "head", .012 * h, step=L / 90, cut=True),
                Tube("rod", [[-.52 * L, 0, z + .10 * d, .26 * d, .28 * w], [-.55 * L - .5 * self.tail, 0, z + .2 * d, .12 * d, .12 * w], [-.55 * L - 1.02 * self.tail, 0, z + .2 * d, .05 * d, .05 * w]], ["tail1"] * 3, .1 * d, step=L / 30)]

    def coat(self, a, v, n):
        z = (v[:, 2] - self.z) / self.D
        c = _mix(self.c["skin"], self.c["dark"], step(.15, .6, z + .25 * fbm(v * 45, 8, 3)) * .75)
        c = _mix(c, self.c["pale"], step(-.05, -.45, z) * .8)
        return np.clip(c * (1 + .14 * fbm(v * 160, 5, 2))[:, None], .003, .9), np.full(len(v), .6)


def feathers(cover, flight, below, tip=None, patch=None):
    """The wing: small feathers in front, long ones behind them, another colour underneath."""
    def wing(u, chord, above, v):
        long = step(.42, .52, chord + .03 * np.sin(u * 160)) + step(.60, .70, u)
        bars = 1 + .10 * np.sin(u * 230) * np.clip(long, 0, 1) + .12 * fbm(v * [120, 60, 60], 3, 3)
        c = _mix(C(*cover), C(*flight), np.clip(long, 0, 1))
        low = _mix(C(*cover) * 1.15, C(*below), np.clip(long, 0, 1))
        if patch:
            low = _mix(low, C(*patch), step(.58, .66, u) * step(.84, .74, u) * step(.2, .4, chord))
        c = np.where(above[:, None], c, low)
        return np.clip(_mix(c, C(*(flight if tip is None else tip)), step(.86, .94, u)) * bars[:, None], .003, .9)
    return wing


def fan(colour, end):
    return lambda along, side, v: np.clip(_mix(C(*colour), C(*end), step(.86, .93, along)) * (1 + .10 * np.sin(along * 60) + .08 * np.sin(side * 40))[:, None], .003, .9)


KITE = {"body": lambda along, z, n, v: _mix(_mix(C(.115, .062, .033), C(.165, .088, .045), step(.1, -.4, z)), C(.21, .175, .135), step(-.5, .1, along) * .8),
        "wing": feathers((.13, .075, .042), (.035, .024, .018), (.075, .052, .038), (.018, .014, .012), (.26, .22, .18)), "tail": fan((.12, .070, .040), (.09, .055, .032)), "beak": C(.030, .027, .025)}
VULTURE = {"body": lambda along, z, n, v: _mix(_mix(C(.028, .021, .017), C(.040, .029, .022), step(-.2, .5, z)), C(.36, .060, .045), step(-.22, -.05, along)),
           "wing": feathers((.026, .019, .016), (.040, .032, .027), (.20, .185, .17), (.07, .062, .056)), "tail": fan((.085, .076, .068), (.075, .068, .06)), "beak": C(.62, .55, .44)}


def flyer(s, sky=1.):
    """A species of the atlas. The model gives sizes and two colours; which feathers carry which is drawn here."""
    m = lambda k: s[k] / 1000
    a, b = linear(s["color"]), linear(s["accent"])
    coat = {"body": lambda along, z, n, v: _mix(_mix(a * .75, b * .7, step(.05, -.45, z)), b * .8, step(-.1, .1, along) * .5), "wing": feathers(a * .8, a * .38, b * .55, a * .2), "tail": fan(a * .7, a * .3), "beak": C(.16, .11, .06)}
    wing = m("wingMm")
    speed = float(np.sqrt(2 * s["massMg"] / 1e6 * sky / (2 * wing * .27 * wing * .9 * .8)))
    return Bird(m("lengthMm"), m("widthMm"), m("depthMm"), m("neckMm"), m("headMm"), m("tailMm"), wing, .34 * wing, coat, {"kg": round(s["massMg"] / 1e6, 2), "id": s["id"]}, speed, hook=.6)


def leather(s, sky):
    """A bare-skinned species of the atlas: its two colours, darkened as living skin is."""
    bird = flyer(s, sky)
    a, b = linear(s["color"]), linear(s["accent"])
    a = a * .55 + a.mean() * .25
    out = Leather(bird.L, bird.W, bird.D, bird.neck, bird.head, bird.tail, bird.wing, bird.chord, {"skin": a * .42, "dark": a * .13 + .004, "thin": a * .55, "pale": b * .30 + a * .2}, bird.facts, bird.speed)
    return out


def birds(atlas):
    out = {"kite": Bird(.235, .098, .10, .045, .070, .25, .69, .195, KITE, {"latin": "Milvus migrans", "kg": .8}, 8.5, fork=.20).entry(),
           "vulture": Bird(.30, .125, .125, .05, .072, .27, .80, .26, VULTURE, {"latin": "Cathartes aura", "kg": 1.5}, 9.5).entry()}
    for slug, who in FLYERS.items() if atlas else ():
        d = json.loads((atlas / slug / "atlas.json").read_text(encoding="utf-8"))
        air = d["environment"]
        of = {x["id"]: x for x in d["species"]}
        sky = air["gravityMilliG"] / 1000 * 9.81 / (air["pressurePa"] * air["molarMg"] / 1e6 / 8.314 / (air["temperatureC"] + 273.15))
        out[slug + ".flyer"], out[slug + ".glider"] = flyer(of[who], sky).entry(), leather(of[SKIN], sky).entry()
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--atlas", type=Path)
    ap.add_argument("--only")
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--faces", type=int, default=5000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for name, kind in birds(a.atlas).items():
        if a.only in (None, name):
            make(name, kind, a.out, a.size, a.faces)


if __name__ == "__main__":
    main()
