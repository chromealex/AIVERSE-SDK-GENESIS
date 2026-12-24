"""Animals of the Amazon for the living planet: jaguar, lowland tapir, capybara, two macaws.

    python3 tools/blender/amazon_kinds.py OUT [--only jaguar] [--size 1024]

The limbs, joints and gait are those of the cat in savanna_kinds.py, moved, shortened and made thicker; trunks, heads, feet and
coats are their own. Macaws are birds of herd_birds.py, so tools/world/wings.py gives them their flight.

Sizes in metres, height at the shoulder: jaguar .63-.76, 56-96 kg; lowland tapir .77-1.08, 150-250 kg; capybara .50-.62, 35-66 kg;
scarlet macaw .81-.96 long with the tail, about 1 kg; blue-and-yellow macaw .76-.91.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beast_kin import toes  # noqa: E402
from beast_kinds import _both, _bump, _mix, body_relief  # noqa: E402
from beasts import Tube, ball, ear, fbm, make, step  # noqa: E402
from herd_birds import Bird  # noqa: E402
from savanna_kinds import CAT_HEAD, cat, cat_coat, cat_entry, cat_paint, cat_sheets, fur  # noqa: E402

C = lambda *x: np.array(x)
FORE, HIND = {"shoulder", "forearm", "elbow"}, {"thigh", "buttock", "gaskin", "hock point"}
FORE_JOINTS, HIND_JOINTS = ("scapula", "humerus", "radius", "cannon", "hoof", "foreTip"), ("femur", "tibia", "metatarsus", "toe", "hindTip")


# ---- jaguar ---------------------------------------------------------------------------------------------
class Jaguar:
    """The lioness made small, low and broad: `out` turns a point of hers into one of the jaguar, `back` the other way."""
    big, wide, cut, short = .69, 1.10, .56, .84

    @classmethod
    def out(cls, p):
        p = np.array(p, float)
        z = p[..., 2]
        p[..., 2] = np.where(z < cls.cut, z * cls.short, z - cls.cut * (1 - cls.short))
        p[..., 1] *= cls.wide
        return p * cls.big

    @classmethod
    def back(cls, p):
        p = np.array(p, float) / cls.big
        z = p[..., 2]
        p[..., 2] = np.where(z < cls.cut * cls.short, z / cls.short, z + cls.cut * (1 - cls.short))
        p[..., 1] /= cls.wide
        return p

    @classmethod
    def parts(cls):
        out = []
        for t in cat(False)():
            if t.name == "tail":
                t = Tube("tail", [[-.62, 0, .965, .056, .052], [-.74, 0, .90, .043, .043], [-.85, 0, .74, .038, .038], [-.95, 0, .575, .035, .035], [-1.06, 0, .50, .030, .030]], ["pelvis", "tail1", "tail1", "tail2", "tail2"], .04)
            t.s[:, :3] = cls.out(t.s[:, :3])
            thick = 1. if t.name in CAT_HEAD else 1.10
            t.s[:, 3] *= cls.big * thick
            t.s[:, 4] *= cls.big * max(thick, cls.wide)
            t.k *= cls.big
            out.append(t)
        return out


def scatter(v, rng, gap):
    """Points of the skin no nearer to one another than `gap` says there."""
    pick = rng.permutation(len(v))[:30000]
    kept, g = np.zeros((0, 3)), np.zeros(0)
    for i in pick:
        r = gap(v[i])
        if not len(kept) or np.all(((kept - v[i]) ** 2).sum(1) > ((g + r) / 2) ** 2):
            kept, g = np.vstack([kept, v[i]]), np.append(g, r)
    return kept, g


def jaguar_coat():
    seat = {}

    def gap(p):
        """Broad rosettes on the flank, small spots on the legs, the head and the neck's end."""
        x, _, z = Jaguar.back(p)
        body = float(step(.52, .66, z) * step(.86, .70, x) * step(-.66, -.58, x))
        return (.034 + .050 * body) if x < .9 else .024

    def paint(B, v, n, rng):
        seat["at"], seat["gap"] = scatter(v, np.random.default_rng(11), gap)
        near = np.random.default_rng(12)
        seat["seed"] = near.uniform(0, 1, len(seat["at"]))
        return cat_paint(B, v, n, rng)

    def coat(a, v, n):
        from scipy.spatial import cKDTree
        u = Jaguar.back(v)
        x, y, z = u[:, 0], np.abs(u[:, 1]), u[:, 2]
        base = cat_coat(1., False)
        face, rough = base(a, u, n)
        gold, white = C(.50, .285, .105), C(.70, .62, .50)
        c = _mix(gold, C(.40, .20, .066), step(.82, 1.0, z))
        under = np.maximum(step(-.15, -.75, n[:, 2]) * step(.42, .52, z), step(.085, .045, y) * step(.62, .44, z))
        c = _mix(c, white, np.clip(under, 0, 1) * .95)
        c = _mix(c, face * C(1.12, 1.04, .82), a["face"])
        wobble = v + .0085 * np.c_[fbm(v * 38, 3), fbm(v * 38, 4), fbm(v * 38, 5)]
        d, i = cKDTree(seat["at"]).query(wobble, k=2)
        r, luck = seat["gap"][i[:, 0]], seat["seed"][i[:, 0]]
        t = d[:, 0] / r
        big = step(.050, .066, r)
        edge = (d[:, 1] - d[:, 0]) / r                                      # how far to the border with the next one
        broken = step(-.34, -.14, fbm(v * 48, 8, 2))                       # the ring is made of several blots
        inside = np.minimum(edge, 1.25 * (.62 - t))                         # a rosette is a cornered patch, for its neighbours press on it
        ring = step(.05, .09, inside) * step(.32, .27, inside) * step(.17, .21, t) * broken
        off = seat["at"][i[:, 0]] + .010 * np.c_[np.sin(luck * 40), 0 * luck, np.cos(luck * 40)]
        dot = step(.0085, .0062, np.linalg.norm(wobble - off, axis=1)) * (luck > .30)
        solid = step(.36, .28, t + .08 * fbm(v * 70, 6))
        dark = big * np.maximum(ring, dot) + (1 - big) * solid
        inner = big * step(.20, .28, inside)
        c = _mix(c, c * C(.80, .70, .60), inner * .7)
        muzzle = a["face"] * step(1.00, 1.06, x)
        c = _mix(c, C(.018, .013, .011), np.clip(dark, 0, 1) * (1 - muzzle) * (1 - .9 * a["face"] * step(.05, .035, np.linalg.norm((np.c_[x, y, z] - [1.053, .080, 1.10]), axis=1))) * .96)
        bands = step(.1, .5, np.sin(a["at"] * 2 * np.pi * 2.1)) * step(2.3, 2.9, a["at"]) + step(3.75, 3.9, a["at"])
        c = _mix(c, C(.018, .013, .011), a["tail"] * np.clip(bands, 0, 1))
        return np.clip(c * (1 + .10 * fbm(v * 60, 7, 2))[:, None], .003, .9), rough
    return paint, coat


def jaguar_entry():
    e, b = cat_entry(False), Jaguar.big
    paint, coat = jaguar_coat()
    ears = cat_sheets(1., False)

    def sheets(low):
        out = []
        for v, f, c, r, tie in ears(low):
            out.append((Jaguar.out(v), f, c * C(1.05, .95, .75), r, tie))
        return out
    J = {k: tuple(Jaguar.out(v)) for k, v in e["joints"].items()}
    J["tail2"] = tuple(Jaguar.out((-.85, 0, .74)))
    (eye, r), = e["eyes"]
    g = {**e["gait"], "stride": .82, "period": .96, "lift": .050, "sink": .024, "bob": .006}
    return {**e, "parts": Jaguar.parts, "paint": paint, "coat": coat, "sheets": sheets, "hairs": lambda rng: [], "relief": lambda a, v, n: .6 * body_relief(a, v / b, n), "bump": _bump(300, .0015, False),
            "cell": .0056, "cage": .009, "soft": .020, "eyes": [(tuple(Jaguar.out(eye)), r * b)], "eye": (.30, .19, .035), "joints": J, "gait": g, "facts": {"latin": "Panthera onca", "kg": 80}, "seed": 6}


# ---- limbs of the cat for a heavy body ------------------------------------------------------------------
class Limbs:
    """Legs of the cat: `fore` and `hind` move the shoulder and the hip along the body, `along`, `side` and `up` scale, `thick` the radii."""
    def __init__(self, fore, hind, along, side, up, thick, foot, claws=False):
        self.fore, self.hind, self.along, self.side, self.up, self.thick, self.foot, self.claws = fore, hind, along, side, up, thick, foot, claws

    def put(self, p, hind):
        p = np.array(p, float)
        old, new = (-.48, self.hind) if hind else (.40, self.fore)
        p[..., 0] = new + (p[..., 0] - old) * self.along
        p[..., 1] *= self.side
        p[..., 2] *= self.up
        return p

    def parts(self):
        out = []
        for t in cat(False)():
            if t.name not in FORE | HIND:
                continue
            t.s[:, :3] = self.put(t.s[:, :3], t.name in HIND)
            t.s[:, 3:] *= self.thick
            t.k *= self.thick
            out.append(t)
        j = self.joints()
        for name, bone in (("fore foot", "hoof"), ("hind foot", "toe")):
            x, y, z = j[bone]
            out += toes(None, name, (x, y, z), bone, self.foot, claws=self.claws)
        return out

    def joints(self):
        J = cat_entry(False)["joints"]
        out = {k: self.put(J[k], k in HIND_JOINTS) for k in FORE_JOINTS + HIND_JOINTS}
        for tip, at in (("foreTip", "hoof"), ("hindTip", "toe")):
            out[tip] = out[at] * [1, 1, 0] + [1.9 * self.foot, 0, 0]
        for k in ("hoof", "toe"):
            out[k][2] = .95 * self.foot
        return {k: tuple(v) for k, v in out.items()}


def shares(names):
    def paint(B, v, n, rng):
        near = B.near(v)
        out = {k: sum((near[p][0] for p in near if p in who or p.split(" toe")[0] in who), np.zeros(len(v))) for k, who in names.items()}
        return out
    return paint


SKULL = {"head", "jaw", "cheek", "brow", "nostril", "nose hole", "socket", "mouth", "lip"}
PARTS = {"face": SKULL, "neck": {"neck", "crest"}, "feet": {"fore foot", "hind foot", "fore foot pad", "hind foot pad"}, "legs": {"forearm", "gaskin", "hock point", "elbow"}, "tail": {"tail"}}


# ---- lowland tapir ----------------------------------------------------------------------------------------
TAPIR = Limbs(.36, -.52, .80, .96, .775, 1.10, .054)


def tapir():
    return [Tube("trunk", [[-.74, 0, .66, .09, .07], [-.67, 0, .675, .175, .135], [-.50, 0, .685, .245, .190], [-.24, 0, .655, .285, .250], [.04, 0, .640, .290, .255], [.27, 0, .650, .280, .230], [.45, 0, .69, .245, .185], [.57, 0, .73, .20, .145], [.65, 0, .76, .15, .11]],
                 ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"], .06, egg=.10),
            ball("rump", [-.50, .095, .69], [.21, .135, .105], "femur", .09, 62),
            Tube("neck", [[.40, 0, .74, .235, .160], [.54, 0, .80, .205, .142], [.68, 0, .85, .180, .128], [.80, 0, .88, .162, .118], [.90, 0, .89, .145, .112]], ["chest", "neck1", "neck2", "neck3", "head"], .06),
            Tube("crest", [[.30, 0, .90, .05, .035], [.48, 0, .985, .055, .026], [.66, 0, 1.035, .055, .022], [.84, 0, 1.050, .050, .022], [.96, 0, 1.020, .040, .022], [1.03, 0, .98, .025, .02]], ["chest", "neck1", "neck2", "neck3", "head", "head"], .035),
            Tube("head", [[.88, 0, .895, .132, .108], [.98, 0, .882, .134, .110], [1.08, 0, .846, .112, .090], [1.18, 0, .802, .088, .070], [1.27, 0, .756, .068, .056], [1.335, 0, .712, .050, .044], [1.372, 0, .665, .036, .036], [1.385, 0, .622, .024, .029]], "head", .035, step=.012),
            Tube("jaw", [[.93, 0, .800, .080, .084], [1.04, 0, .756, .060, .066], [1.15, 0, .712, .044, .050], [1.225, 0, .684, .032, .038]], "head", .03, step=.012),
            ball("cheek", [1.00, .066, .82], [.085, .080, .040], "head", .04, -25), ball("brow", [1.065, .070, .925], [.045, .016, .020], "head", .025, -25),
            ball("socket", [1.075, .100, .888], [.022, .015, .016], "head", .014, -24, cut=True),
            ball("nose hole", [1.392, .014, .616], [.010, .007, .008], "head", .006, 80, cut=True),
            Tube("mouth", [[1.13, .070, .728, .004, .02], [1.20, .054, .700, .004, .02], [1.27, .034, .678, .004, .02], [1.31, .008, .668, .004, .02]], "head", .008, step=.01, cut=True),
            *TAPIR.parts(),
            Tube("tail", [[-.72, 0, .76, .035, .035], [-.775, 0, .72, .025, .026], [-.80, 0, .67, .016, .018]], ["pelvis", "tail1", "tail2"], .03)]


def tapir_coat(a, v, n):
    x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
    c = _mix(C(.088, .062, .044), C(.060, .042, .031), step(.75, .95, z))
    c = _mix(c, C(.130, .098, .072), step(-.1, -.8, n[:, 2]) * step(.30, .42, z) * .7)
    low = a["face"] * step(.02, -.05, z - (.80 - .55 * (x - 1.0)) + .0 * y)
    c = _mix(c, C(.215, .170, .130), np.clip(low + a["neck"] * step(-.0, -.6, n[:, 2]), 0, 1) * .75)      # the pale throat and cheeks
    c = _mix(c, C(.050, .036, .028), a["legs"] * step(.42, .22, z) * .6)
    c = _mix(c, C(.028, .022, .018), step(.6, .9, a["neck"]) * step(.035, .022, y) * step(.55, .8, n[:, 2] + .5) * step(.95, 1.0, z))
    c = _mix(c, C(.095, .070, .060), a["face"] * step(1.34, 1.37, x))
    eye = np.linalg.norm((np.c_[x, y, z] - [1.075, .092, .888]) * [.9, .8, 1.2], axis=1)
    c = _mix(c, C(.030, .022, .018), a["face"] * step(.030, .020, eye))
    c = _mix(c, C(.030, .024, .020), a["feet"] * step(.05, .035, z) * step(.02, .05, n[:, 0] + .4))
    return np.clip(c * (1 + .16 * fbm(v * [26, 40, 40], 7, 3) + .12 * fbm(v * 5, 9))[:, None], .004, .9), np.full(len(v), .78)


def tapir_ears(low):
    nu, nv = (9, 7) if low else (70, 60)
    v, f, uv = ear(C(.915, .074, .985), [-.22, .42, .88], [.80, .50, .0], .130, .042, cup=1.3, nu=nu, nv=nv, tip=.9)
    c = np.where(uv[:, 2:] > 0, C(.12, .085, .066), C(.055, .040, .030))
    c = _mix(c, C(.72, .68, .60), np.maximum(step(.80, .90, uv[:, 0]), step(.82, .93, np.abs(uv[:, 1])) * step(.35, .5, uv[:, 0])))        # the white rim
    return _both(v, f, c, np.full(len(v), .85), {"ear": np.ones(len(v))})


def tapir_hairs(rng):
    body = tapir()
    line = lambda p: np.abs(p[:, 1]) < .022
    return [fur(body, rng, 700, (.34, -.03, .92), (1.0, .03, 1.12), .060, .012, C(.030, .023, .018), (-.45, 0, .9), keep=line, spread=.18, droop=.15)]


def tapir_entry():
    J = {"pelvis": (-.50, 0, .74), "spine": (-.12, 0, .73), "chest": (.24, 0, .74), "neck1": (.46, 0, .77), "neck2": (.60, 0, .82), "neck3": (.74, 0, .86), "head": (.88, 0, .92), "ear": (.915, .074, .98), "tail1": (-.72, 0, .76), "tail2": (-.78, 0, .71), **TAPIR.joints()}
    g = {"stride": 1.02, "period": 1.14, "duty": {"fore": .66, "hind": .66}, "phase": {"hind": 0., "fore": .22}, "lift": .065, "roll": 34, "flex": {"fore": 48, "hind": 24}, "blade": 12, "sink": .028, "bob": .008, "nod": 2.6, "sway": {"earL": (3, 5, 1, 0), "earR": (3, -5, 1, 1.)}}
    return {"parts": tapir, "paint": shares(PARTS), "coat": tapir_coat, "relief": lambda a, v, n: .8 * body_relief(a, v, n), "sheets": tapir_ears, "hairs": tapir_hairs, "bump": _bump(240, .0020, False), "cell": .0080, "cage": .012, "soft": .028,
            "eyes": [((1.068, .0830, .889), .0150)], "eye": (.030, .017, .010), "joints": J, "gait": g, "facts": {"latin": "Tapirus terrestris", "kg": 200}, "seed": 7}


# ---- capybara ---------------------------------------------------------------------------------------------
CAPY = Limbs(.205, -.285, .52, .70, .455, .56, .030)


def capybara():
    return [Tube("trunk", [[-.475, 0, .335, .06, .06], [-.435, 0, .345, .130, .110], [-.33, 0, .350, .172, .150], [-.15, 0, .342, .185, .172], [.03, 0, .340, .186, .176], [.17, 0, .355, .180, .158], [.28, 0, .382, .158, .130], [.35, 0, .405, .132, .110], [.40, 0, .42, .100, .088]],
                 ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"], .04, egg=.10),
            Tube("neck", [[.24, 0, .405, .155, .122], [.31, 0, .435, .140, .112], [.38, 0, .462, .126, .103], [.43, 0, .480, .114, .096], [.47, 0, .490, .106, .091]], ["chest", "neck1", "neck2", "neck3", "head"], .04),
            Tube("head", [[.455, 0, .500, .100, .086], [.52, 0, .498, .100, .088], [.59, 0, .486, .093, .077], [.655, 0, .472, .087, .068], [.705, 0, .462, .082, .064], [.728, 0, .458, .070, .055]], "head", .022, step=.010),
            Tube("jaw", [[.49, 0, .425, .050, .066], [.57, 0, .402, .042, .054], [.645, 0, .388, .034, .044], [.69, 0, .386, .028, .036]], "head", .018, step=.010),
            ball("cheek", [.53, .054, .455], [.055, .050, .034], "head", .03, -15), ball("brow", [.565, .058, .568], [.030, .015, .014], "head", .016, -10),
            ball("lip", [.725, .022, .425], [.030, .030, .026], "head", .014, -10), ball("nostril", [.748, .030, .518], [.018, .012, .012], "head", .012, -10),
            ball("socket", [.578, .080, .545], [.015, .011, .011], "head", .009, -12, cut=True), ball("nose hole", [.763, .036, .516], [.008, .006, .006], "head", .004, 0, cut=True),
            Tube("mouth", [[.655, .062, .408, .003, .02], [.70, .050, .402, .003, .02], [.74, .032, .400, .003, .02], [.765, .006, .402, .003, .02]], "head", .006, step=.008, cut=True),
            *CAPY.parts(),
            Tube("tail", [[-.46, 0, .39, .022, .024], [-.485, 0, .375, .016, .018], [-.50, 0, .36, .010, .012]], ["pelvis", "tail1", "tail2"], .02)]


def capybara_tone(v):
    x, z = v[:, 0], v[:, 2]
    c = _mix(C(.235, .125, .058), C(.170, .088, .042), step(.36, .50, z))
    return _mix(c, C(.290, .180, .095), step(.30, .18, z) * step(.45, .2, np.abs(x)) * .8)


def capybara_coat(a, v, n):
    x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
    c = capybara_tone(v)
    c = _mix(c, C(.150, .082, .044), a["face"] * .8)
    c = _mix(c, C(.040, .028, .021), a["face"] * step(.715, .745, x + .2 * (z - .46)) * step(.42, .46, z))                    # the bare dark muzzle
    c = _mix(c, C(.250, .170, .105), a["face"] * step(.43, .40, z))
    eye = np.linalg.norm((np.c_[x, y, z] - [.576, .072, .545]) * [.9, .8, 1.2], axis=1)
    c = _mix(c, C(.040, .026, .018), a["face"] * step(.021, .014, eye))
    c = _mix(c, C(.050, .034, .026), np.clip(a["feet"] * step(.055, .035, z), 0, 1))
    streaks = .22 * fbm(v * [30, 90, 90], 7, 3) + .12 * fbm(v * 8, 9)
    return np.clip(c * (1 + streaks)[:, None], .004, .9), np.full(len(v), .82)


def capybara_ears(low):
    nu, nv = (8, 6) if low else (60, 50)
    v, f, uv = ear(C(.487, .068, .578), [-.35, .52, .78], [.55, .80, .0], .052, .026, cup=1.1, nu=nu, nv=nv, tip=1.)
    c = np.where(uv[:, 2:] > 0, C(.085, .055, .042), C(.075, .046, .032))
    return _both(v, f, c, np.full(len(v), .85), {"ear": np.ones(len(v))})


def capybara_hairs(rng):
    """Coarse long hair that lies back over the body, so sparse that the skin shows."""
    body = [t for t in capybara() if t.name in ("trunk", "neck", "thigh", "buttock", "shoulder")]
    lie = lambda p: np.stack([-1. + 0 * p[:, 0], .10 * np.sign(p[:, 1]), -.30 - .5 * step(.42, .25, p[:, 2])], 1)
    keep = lambda p: p[:, 2] > .19
    return [fur(body, rng, 3400, (-.50, -.20, .18), (.45, .20, .60), .046, .0065, lambda p: capybara_tone(p) * 1.02, lie, keep=keep, spread=.10, droop=.30, off=.10)]


def capybara_entry():
    J = {"pelvis": (-.30, 0, .40), "spine": (-.05, 0, .40), "chest": (.16, 0, .41), "neck1": (.27, 0, .42), "neck2": (.345, 0, .45), "neck3": (.41, 0, .472), "head": (.465, 0, .50), "ear": (.487, .068, .576), "tail1": (-.46, 0, .39), "tail2": (-.49, 0, .37), **CAPY.joints()}
    g = {"stride": .56, "period": .82, "duty": {"fore": .66, "hind": .66}, "phase": {"hind": 0., "fore": .22}, "lift": .036, "roll": 30, "flex": {"fore": 44, "hind": 22}, "blade": 10, "sink": .015, "bob": .005, "nod": 2.2, "sway": {"earL": (3, 6, 1, 0), "earR": (3, -6, 1, 1.)}}
    return {"parts": capybara, "paint": shares(PARTS), "coat": capybara_coat, "relief": lambda a, v, n: .35 * body_relief(a, v, n), "sheets": capybara_ears, "hairs": capybara_hairs, "bump": _bump(380, .0014, False), "cell": .0050, "cage": .008, "soft": .017,
            "eyes": [((.574, .0665, .546), .0105)], "eye": (.035, .019, .010), "joints": J, "gait": g, "facts": {"latin": "Hydrochoerus hydrochaeris", "kg": 50}, "seed": 8}


# ---- macaws -----------------------------------------------------------------------------------------------
def macaw_wing(cover, band, flight, below, rows):
    """Small feathers, a band of another colour, long flight feathers; one colour underneath."""
    def wing(u, chord, above, v):
        edge = chord + .03 * np.sin(u * 150)
        c = _mix(C(*cover), C(*band), step(rows[0], rows[0] + .06, edge) * step(.76, .70, u))
        c = _mix(c, C(*flight), np.clip(step(rows[1], rows[1] + .06, edge) + step(.60, .70, u), 0, 1))
        low = _mix(C(*below) * 1.1, C(*below) * .75, step(.45, .6, edge))
        bars = 1 + .10 * np.sin(u * 230) * step(.5, .6, edge) + .12 * fbm(v * [120, 60, 60], 3, 3)
        return np.clip(np.where(above[:, None], c, low) * bars[:, None], .003, .9)
    return wing


def macaw_tail(mid, side_, tip):
    """Long pointed feathers, the middle ones longest."""
    def tail(along, side, v):
        c = _mix(C(*mid), C(*side_), step(.35, .75, side))
        c = _mix(c, C(*tip), step(.80, .97, along) * .7)
        return np.clip(c * (1 + .12 * np.sin(side * 34) + .06 * np.sin(along * 70))[:, None], .003, .9)
    return tail


RED, BLUE, GOLD, BARE = C(.52, .022, .014), C(.012, .105, .40), C(.80, .42, .018), C(.80, .74, .66)


def macaw_body(back, breast, crown, throat):
    def body(along, z, n, v):
        c = _mix(back, breast, step(.10, -.10, z) * step(.35, -.05, along))
        c = _mix(c, crown, step(-.15, .0, along) * step(.05, .2, along * 0 + n[:, 2] + .35))
        c = _mix(c, throat, step(.0, .12, along) * step(-.35, -.7, n[:, 2]))
        side = step(.35, .7, np.abs(n[:, 1]))
        return _mix(c, BARE, side * step(.10, .16, along) * step(.50, .44, along) * step(.75, .55, n[:, 2]))                                                   # the bare white cheek
    return body


SCARLET = {"body": macaw_body(RED, RED, RED, RED), "wing": macaw_wing(RED, GOLD, BLUE, (.42, .035, .020), (.34, .56)), "tail": macaw_tail(RED, C(.05, .10, .30), RED), "beak": C(.62, .54, .42)}
AZURE = {"body": macaw_body(BLUE, GOLD, C(.05, .20, .10), C(.020, .022, .022)), "wing": macaw_wing(BLUE, BLUE * 1.2, BLUE * .8, (.62, .36, .030), (.34, .56)), "tail": macaw_tail(BLUE, BLUE * .8, BLUE * .6), "beak": C(.026, .024, .024)}


class Macaw(Bird):
    """A parrot: a large round head, a deep hooked beak, a long tail held straight."""
    def parts(self):
        out = [t for t in super().parts() if t.name not in ("head", "beak")]
        x, up, h, s = self.poll[0], self.poll[2], self.head, self.L / 48
        row = lambda q: [[x + a * h, 0, up + b * h, c * h, d * h] for a, b, c, d in q]
        return out + [Tube("head", row([(-.12, .0, .27, .25), (.08, .06, .33, .29), (.28, .06, .32, .27), (.44, .02, .25, .20)]), "head", .10 * h, step=s),
                      Tube("beak", row([(.42, .04, .25, .17), (.56, .05, .235, .145), (.70, -.02, .185, .110), (.79, -.14, .115, .070), (.815, -.27, .060, .038), (.805, -.37, .018, .014)]), "head", .03 * h, step=s / 2),
                      Tube("lower beak", row([(.38, -.17, .12, .14), (.52, -.22, .10, .105), (.61, -.25, .055, .06)]), "head", .02 * h, step=s / 2)]

    def grid(self, line, back, nu, nv, thick):
        v, f, uv = super().grid(line, back, nu, nv, thick)
        if thick == .3:                                                    # the tail: a wing's arch would bend it upwards
            t = np.clip((uv[:, 1] + 1) / 2, 0, 1)
            wide = np.interp(uv[:, 0], np.linspace(0, 1, len(line)), np.linalg.norm(back - line, axis=1))
            v[:, 2] -= .29 * wide * t ** .6 * (1 - t)
        return v, f, uv

    def coat(self, a, v, n):
        c, rough = super().coat(a, v, n)
        q = (v - self.poll) / self.head
        dark = step(.40, .46, q[:, 0]) * np.maximum(step(-.17, -.20, q[:, 2] + .6 * np.maximum(q[:, 0] - .62, 0)), step(-.20, -.30, q[:, 2]))
        return _mix(c, C(.026, .024, .024), dark), rough

    def entry(self):
        e, h = super().entry(), self.head
        return {**e, "eyes": [(tuple(self.poll + [.24 * h, .262 * h, .10 * h]), .055 * h)], "eye": (.50, .42, .22)}


def macaw(look, latin, kg):
    return Macaw(.285, .112, .112, .030, .098, .27, .47, .185, look, {"latin": latin, "kg": kg}, 14., fork=-.85).entry()


AMAZON = {
    "jaguar": jaguar_entry(),
    "tapir": tapir_entry(),
    "capybara": capybara_entry(),
    "macaw": macaw(SCARLET, "Ara macao", 1.0),
    "macaw.blue": macaw(AZURE, "Ara ararauna", 1.0),
}
BIRDS = {"macaw", "macaw.blue"}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--only")
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--faces", type=int, default=18000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for name, kind in AMAZON.items():
        if a.only in (None, name):
            make(name, kind, a.out, a.size, 5000 if name in BIRDS else a.faces)


if __name__ == "__main__":
    main()
