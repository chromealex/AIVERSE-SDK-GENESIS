"""Dinosaurs of the Triassic, the Jurassic and the first half of the Cretaceous, and Ankylosaurus: forms for dinos.py, which bakes them.

Sizes and builds after the works named in docs/bygone.md; metres, side view, nose to +x, the left side is +y.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import numpy as np

from beasts import Tube, ball, fbm, field, sheet, spline, step, unit
from beast_kinds import _mix
from dinos_kit import ARM, BIPED, HEAD, QUAD, C, both, claw_sheets, claws, eye_skin, folds, hide, horn, horn_look, lids, off, one, scales, studs, tail_sway, toes

SKULL = ("skull", "jaw", "cheek", "brow", "nasal", "nostril", "crest")


def plain(eye, r, mouth, skin, seed, fold, size=1., face=None, warts=None, dark=C(.045, .034, .026), names=SKULL):
    """paint, coat and relief of an animal without anything special; face: (colour, share) of the head; warts: arguments of studs()."""
    def paint(B, v, n, rng):
        near = B.near(v)
        return {"head": sum(near[k][0] for k in names if k in near), "mouth": off(v, mouth)[0]}

    def coat(a, v, n):
        c, h = skin(v, n), step(.35, .7, a["head"])
        if face:
            c = _mix(c, face[0], h * face[1])
        c, _ = eye_skin(v, c, eye, r, wide=2.3)
        return _mix(c, dark, step(r * .5, r * .14, a["mouth"]) * .85 * h), .74 + .05 * fbm(v * 9 / size, seed + 2, 2)

    def relief(a, v, n):
        h = step(.35, .7, a["head"])
        q = folds(v, n, seed, fold, size) * (1 - .75 * h) - .42 * r * step(r * .6, r * .1, a["mouth"]) * h + lids(v, eye, r)
        return q + (studs(v, seed + 9, *warts, where=(1 - h) * step(-.1, .5, n[:, 2]))[0] if warts else 0)
    return {"paint": paint, "coat": coat, "relief": relief}


def patches(freq, colour, share, seed, low=.10, high=.36, lit_=(.34, .60)):
    def marks(v, n, lit):
        return step(low, high, fbm(v * freq, seed, 3) + .3 * fbm(v * freq * 3.2, seed + 2, 2)) * step(*lit_, lit) * share, colour
    return marks


def bands(wave, colour, share, seed, to=1e9, lean=1.2, warp=2.6):
    def marks(v, n, lit):
        w = fbm(v * 1.5 / wave * .6, seed, 3)
        return step(.15, .80, np.sin(v[:, 0] * 2 * np.pi / wave + warp * w + lean * v[:, 2] / wave) + .3 * fbm(v * 3 / wave, seed + 2, 2)) * step(.42, .68, lit) * share * step(to, to - 1.2 * wave, v[:, 0]), colour
    return marks


def regrow(parts, k, deep=1., wide=1., skip=()):
    """The same body at another size and build."""
    out = []
    for t in parts:
        if t.name in skip or any(t.name.startswith(s) for s in skip if s.endswith("*") and t.name.startswith(s[:-1])):
            continue
        t.s = t.s * [k, k, k, k * deep, k * wide]
        t.k *= k
        out.append(t)
    return out


def knots(at):
    """Shares of bones along x, from (x, bone) in falling x."""
    x = -np.array([q for q, _ in at], float)
    return lambda v: {b: np.clip(np.interp(-v[:, 0], x, np.eye(len(at))[i]), 0, 1) for i, (_, b) in enumerate(at)}


def spikes(low, line, gap, tall, tie, seed, colour=(C(.12, .092, .066), C(.055, .044, .034)), wide=.30):
    """A row of cones along a line of the back, as Diplodocus had."""
    s, _ = spline(np.asarray(line, float), .02)
    far = np.r_[0, np.cumsum(np.linalg.norm(np.diff(s[:, :3], axis=0), axis=1))]
    way = unit(np.gradient(s[:, :3], axis=0))
    rng, out = np.random.default_rng(seed), []
    for at in np.arange(gap, far[-1] - gap, gap * (3 if low else 1)):
        i = int(np.searchsorted(far, at))
        up = np.array([way[i, 2], 0, -way[i, 0]])
        up *= np.sign(up[2]) or 1
        h = tall * rng.uniform(.75, 1.15) * np.sin(np.pi * np.clip(at / far[-1], .06, .94)) ** .6
        p, back = s[i, :3], -way[i] * np.sign(way[i, 0]) * h * .35
        v, f, t = horn([[*(p - up * .08), h * wide * 1.15], [*(p + up * h * .35 + back * .2), h * wide * .8], [*(p + up * h * .75 + back * .7), h * wide * .4], [*(p + up * h + back), .004]], low, 14, .02)
        out.append((v, f, _mix(colour[0], colour[1], step(.3, 1., t)) * (1 + .2 * fbm(v * 12, 5, 2))[:, None], np.full(len(v), .62), tie(v)))
    return out


def on(parts, x, y, top=4.):
    """Height of the skin over a point of the plan, and its slope as a normal."""
    def z_(x, y):
        z = np.linspace(top, 0, 700)
        f = field(parts, np.c_[np.full(700, x), np.full(700, y), z])
        i = np.flatnonzero(f < 0)
        return float(z[i[0]]) if len(i) else 0.
    z, d = z_(x, y), .04
    return np.array([x, y, z]), unit(np.array([[z_(x - d, y) - z_(x + d, y), z_(x, y - d) - z_(x, y + d), 2 * d]]))[0]


# ---- Allosaurus fragilis ------------------------------------------------------------------------------
# To 8.5 m, 1.5-2.5 t; long low skull with a horn before each eye, three claws on a strong hand.

ALLO_K = .66
ALLO_EYE, ALLO_MOUTH = (2.515, .115, 3.005), [[2.40, .145, 2.800], [2.56, .125, 2.788], [2.76, .088, 2.770], [2.94, .065, 2.760], [3.06, .035, 2.762], [3.095, 0, 2.765]]
ALLO_FINGERS = [[[1.60, .30, 1.27], [1.69, .28, 1.215], [1.745, .275, 1.15]], [[1.605, .33, 1.265], [1.71, .335, 1.20], [1.765, .34, 1.125]], [[1.595, .355, 1.265], [1.67, .375, 1.205], [1.705, .385, 1.145]]]


def allo():
    from dinos import rex
    body = regrow(rex(), ALLO_K, .90, .86, skip=("skull", "snout roof", "jaw", "jowl", "temple", "cheekbone", "brow", "lacrimal", "socket", "window", "nostril", "arm", "finger", "finger2"))
    out = body + [
        Tube("skull", [[2.24, 0, 2.925, .175, .155], [2.40, 0, 2.950, .185, .155], [2.56, 0, 2.935, .175, .120], [2.74, 0, 2.900, .148, .088], [2.92, 0, 2.862, .118, .068], [3.04, 0, 2.825, .078, .048], [3.09, 0, 2.805, .032, .028]], HEAD, .05, egg=.05, step=.025),
        Tube("jaw", [[2.26, 0, 2.745, .105, .140], [2.48, 0, 2.700, .088, .118], [2.72, 0, 2.682, .068, .082], [2.92, 0, 2.685, .056, .060], [3.03, 0, 2.705, .030, .030]], HEAD, .018, step=.025),
        Tube("nasal", [[2.62, .050, 3.075, .026, .024], [2.80, .046, 3.010, .024, .022], [2.96, .038, 2.945, .018, .018]], HEAD, .03, step=.02),
        ball("crest", [2.585, .080, 3.095], [.062, .034, .017], HEAD, .035, 38),
        ball("cheek", [2.44, .125, 2.86], [.10, .05, .035], HEAD, .05, -10),
        ball("socket", [2.605, .100, 2.955], [.055, .055, .016], HEAD, .03, -10, cut=True),
        ball("window", [2.75, .088, 2.905], [.095, .050, .014], HEAD, .03, -10, cut=True),
        ball("nostril", [2.985, .054, 2.865], [.030, .016, .014], HEAD, .012, -30, cut=True),
        Tube("arm", [[1.31, .27, 1.94, .19, .085], [1.33, .33, 1.68, .115, .080], [1.26, .345, 1.49, .076, .064], [1.40, .335, 1.37, .060, .052], [1.54, .33, 1.30, .046, .042], [1.61, .328, 1.265, .038, .046]], ["chest", "arm1", "arm1", "arm2", "arm2", "hand"], .06)]
    return out + [Tube(f"finger{i}", [[*a, .024, .021], [*b, .020, .018], [*c, .016, .014]], "hand", .02, step=.015) for i, (a, b, c) in enumerate(ALLO_FINGERS)]


def allo_sheets(low):
    from dinos import REX_BALL, REX_TOES
    k = ALLO_K
    sets = [(np.array(n) * k, b) for n, b in claws(REX_BALL, "toe", REX_TOES, .66, .118, .20)]
    sets += [([[*c, .017], [c[0] + .035, c[1], c[2] - .035, .017], [c[0] + .048, c[1], c[2] - .085, .010], [c[0] + .030, c[1], c[2] - .13, .002]], "hand") for _, _, c in ALLO_FINGERS]
    out = claw_sheets(low, sets)
    line, _ = spline(np.array(ALLO_MOUTH), .008)
    for i, at in enumerate(np.linspace(.34, .95, 13)):
        p, L = line[int(at * (len(line) - 1))], (.015, .006, .019, .010)[i % 4]
        v, f, t = horn([[p[0], p[1] * .92, p[2] + .022, .0075], [p[0], p[1] * .93, p[2] - L * .4, .006], [p[0] - .008, p[1] * .92, p[2] - L, .0015]], low, 10, .006)
        out += both(v, f, _mix(C(.30, .21, .12), C(.56, .47, .33), step(.2, .7, t)), np.full(len(v), .35), one(v, HEAD))
    return out


# ---- Sauropods ----------------------------------------------------------------------------------------
# Diplodocus: 24-26 m, a row of spines on the back (Czerkas 1992). Brachiosaurus: long forelegs, about 22 m, the head up to 9-13 m.

DIPLO_EYE = (8.87, .090, 5.335)
DIPLO_MOUTH = [[8.84, .115, 5.155], [8.98, .100, 5.095], [9.12, .088, 5.020], [9.26, .080, 4.945], [9.34, .045, 4.910], [9.36, 0, 4.905]]
DIPLO_HIND, DIPLO_HT = (-.48, .72, .26), ((26, .9), (2, 1.), (-22, .9))
DIPLO_BACK = [[8.55, 0, 5.46], [7.0, 0, 5.13], [5.8, 0, 4.76], [4.6, 0, 4.36], [3.4, 0, 3.98], [2.3, 0, 3.86], [.7, 0, 4.00], [-.6, 0, 4.06], [-1.8, 0, 4.06], [-3.2, 0, 3.93], [-5.0, 0, 3.67], [-7.5, 0, 3.26], [-10., 0, 2.89]]


def diplo():
    return [
        Tube("trunk", [[-2.0, 0, 3.25, .55, .45], [-1.2, 0, 3.12, .90, .75], [-.3, 0, 2.97, 1.08, .97], [.7, 0, 2.87, 1.14, 1.02], [1.6, 0, 2.87, 1.02, .88], [2.3, 0, 3.02, .78, .62], [2.9, 0, 3.24, .58, .44]], ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest", "neck1"], .2, egg=.10, step=.06),
        ball("ilium", [-.55, .32, 3.78], [.62, .26, .24], "pelvis", .3, 0),
        Tube("neck", [[2.4, 0, 3.08, .72, .52], [3.4, 0, 3.52, .48, .36], [4.6, 0, 3.98, .385, .28], [5.8, 0, 4.45, .315, .23], [7.0, 0, 4.88, .255, .19], [8.0, 0, 5.17, .200, .155], [8.66, 0, 5.30, .165, .130]],
             ["chest", "neck1", "neck1", "neck2", "neck3", "neck3", HEAD], .2, egg=.05, step=.05),
        Tube("skull", [[8.60, 0, 5.300, .155, .125], [8.78, 0, 5.300, .165, .130], [8.94, 0, 5.225, .145, .105], [9.10, 0, 5.125, .115, .092], [9.24, 0, 5.025, .080, .086], [9.33, 0, 4.965, .045, .070], [9.36, 0, 4.945, .02, .04]], HEAD, .05, step=.025),
        Tube("jaw", [[8.72, 0, 5.115, .075, .090], [8.92, 0, 5.045, .062, .078], [9.10, 0, 4.955, .046, .074], [9.24, 0, 4.885, .032, .070], [9.31, 0, 4.865, .016, .04]], HEAD, .02, step=.025),
        ball("nostril", [9.13, .070, 5.150], [.045, .018, .016], HEAD, .02, -35, cut=True),
        Tube("shoulder", [[1.55, .52, 3.05, .42, .16], [1.88, .72, 2.42, .46, .25], [2.02, .80, 1.95, .32, .235], [1.90, .82, 1.60, .25, .205]], ["scapula", "scapula", "humerus", "humerus"], .16),
        Tube("forearm", [[1.90, .82, 1.64, .245, .200], [1.93, .81, 1.30, .200, .170], [1.99, .79, .90, .165, .150], [2.03, .78, .60, .160, .150], [2.06, .78, .30, .180, .175], [2.07, .78, .12, .200, .200]], ["humerus", "radius", "radius", "cannon", "hoof", "hoof"], .08),
        Tube("thigh", [[-.66, .54, 3.25, .62, .33], [-.44, .72, 2.60, .54, .35], [-.22, .76, 2.00, .38, .285], [-.20, .76, 1.65, .31, .245]], ["femur", "femur", "femur", "tibia"], .14),
        Tube("shank", [[-.20, .76, 1.70, .305, .240], [-.34, .75, 1.30, .270, .215], [-.50, .73, .85, .215, .190], [-.54, .72, .55, .210, .200], [-.51, .72, .30, .250, .250], [-.47, .72, .12, .290, .285]], ["tibia", "tibia", "metatarsus", "metatarsus", "toe", "toe"], .10),
        *toes("toe", DIPLO_HIND, "toe", DIPLO_HT, .34, .105, .08),
        Tube("tail", [[-1.5, 0, 3.27, .82, .64], [-3.0, 0, 3.33, .62, .44], [-5.0, 0, 3.25, .425, .31], [-7.5, 0, 3.02, .260, .195], [-10., 0, 2.77, .140, .110], [-13., 0, 2.57, .060, .050], [-16., 0, 2.47, .026, .026]], ["pelvis", "tail1", "tail2", "tail3", "tail4", "tail4", "tail4"], .2, step=.08),
    ]


def diplo_sheets(low):
    tie = knots([(8.6, HEAD), (7.4, "neck3"), (5.7, "neck2"), (4.0, "neck1"), (2.0, "chest"), (.7, "spine"), (-.8, "pelvis"), (-2.8, "tail1"), (-5.0, "tail2"), (-7.5, "tail3"), (-10., "tail4")])
    sets = claws(DIPLO_HIND, "toe", DIPLO_HT, .34, .115, .15) + [([[2.14, .665, .16, .055], [2.21, .63, .11, .046], [2.27, .60, .065, .026], [2.31, .58, .04, .004]], "hoof")]
    return spikes(low, DIPLO_BACK, .34, .21, tie, 3) + claw_sheets(low, sets, C(.085, .068, .050), C(.16, .13, .10))


BRACH_EYE = (6.42, .128, 11.215)
BRACH_MOUTH = [[6.40, .135, 11.02], [6.54, .130, 10.965], [6.70, .128, 10.885], [6.84, .110, 10.830], [6.93, .055, 10.805], [6.955, 0, 10.80]]
BRACH_HIND, BRACH_HT = (-.50, .82, .28), ((26, .9), (2, 1.), (-22, .9))


def brach():
    return [
        Tube("trunk", [[-1.9, 0, 3.38, .50, .45], [-1.1, 0, 3.36, .90, .80], [-.2, 0, 3.42, 1.15, 1.06], [.8, 0, 3.60, 1.32, 1.18], [1.75, 0, 3.92, 1.22, 1.02], [2.45, 0, 4.42, .92, .72]], ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest"], .24, egg=.10, step=.06),
        ball("ilium", [-.60, .34, 4.10], [.66, .28, .26], "pelvis", .34, 8),
        Tube("neck", [[2.05, 0, 4.35, .98, .72], [2.95, 0, 5.40, .62, .47], [3.85, 0, 6.90, .47, .35], [4.70, 0, 8.40, .385, .285], [5.42, 0, 9.75, .310, .235], [5.92, 0, 10.65, .245, .190], [6.20, 0, 11.05, .200, .165]],
             ["chest", "neck1", "neck1", "neck2", "neck3", "neck3", HEAD], .24, step=.06),
        Tube("skull", [[6.14, 0, 11.14, .190, .160], [6.32, 0, 11.17, .205, .172], [6.50, 0, 11.09, .175, .145], [6.67, 0, 10.99, .135, .135], [6.82, 0, 10.905, .085, .125], [6.92, 0, 10.855, .040, .085], [6.95, 0, 10.84, .02, .04]], HEAD, .05, step=.03),
        ball("crest", [6.40, 0, 11.36], [.17, .085, .070], HEAD, .08, -38),
        ball("nostril", [6.72, .085, 11.045], [.050, .020, .018], HEAD, .02, -30, cut=True),
        Tube("jaw", [[6.24, 0, 10.98, .085, .115], [6.45, 0, 10.905, .075, .110], [6.66, 0, 10.815, .056, .110], [6.82, 0, 10.765, .038, .098], [6.90, 0, 10.755, .018, .05]], HEAD, .02, step=.03),
        Tube("shoulder", [[1.70, .55, 4.25, .50, .20], [2.03, .85, 3.50, .50, .28], [2.15, .92, 2.80, .36, .265], [2.02, .93, 2.20, .285, .235]], ["scapula", "scapula", "humerus", "humerus"], .20),
        Tube("forearm", [[2.02, .93, 2.24, .280, .230], [2.04, .92, 1.80, .230, .195], [2.10, .90, 1.25, .185, .170], [2.14, .88, .85, .178, .170], [2.17, .88, .45, .190, .190], [2.18, .88, .14, .215, .215]], ["humerus", "radius", "radius", "cannon", "hoof", "hoof"], .08),
        Tube("thigh", [[-.68, .60, 3.40, .66, .36], [-.46, .82, 2.74, .56, .37], [-.24, .86, 2.10, .40, .305], [-.22, .86, 1.74, .33, .260]], ["femur", "femur", "femur", "tibia"], .15),
        Tube("shank", [[-.22, .86, 1.79, .325, .255], [-.36, .85, 1.36, .285, .230], [-.52, .83, .88, .230, .205], [-.56, .82, .57, .225, .215], [-.53, .82, .30, .265, .265], [-.49, .82, .12, .305, .300]], ["tibia", "tibia", "metatarsus", "metatarsus", "toe", "toe"], .10),
        *toes("toe", BRACH_HIND, "toe", BRACH_HT, .36, .110, .08),
        Tube("tail", [[-1.3, 0, 3.45, .76, .62], [-2.8, 0, 3.42, .52, .42], [-4.4, 0, 3.22, .35, .28], [-6.2, 0, 2.92, .20, .16], [-7.8, 0, 2.66, .090, .075], [-8.9, 0, 2.52, .030, .030]], ["pelvis", "tail1", "tail2", "tail3", "tail4", "tail4"], .22, step=.06),
    ]


def brach_sheets(low):
    sets = claws(BRACH_HIND, "toe", BRACH_HT, .36, .120, .15) + [([[2.28, .76, .16, .050], [2.34, .73, .11, .042], [2.40, .70, .065, .024], [2.43, .68, .04, .004]], "hoof")]
    return claw_sheets(low, sets, C(.085, .068, .050), C(.16, .13, .10))


# ---- Stegosaurus stenops ------------------------------------------------------------------------------
# 17 plates in two rows that take turns, four spikes on the tail held off the ground, small bones under the throat.

STEG_EYE = (2.465, .079, 1.050)
STEG_MOUTH = [[2.44, .080, .955], [2.56, .068, .925], [2.70, .050, .885], [2.80, .034, .862], [2.86, 0, .855]]
STEG_FORE, STEG_HIND = (1.26, .49, .15), (-.44, .54, .17)
STEG_FT, STEG_HT = ((34, .8), (6, 1.), (-20, .9), (-44, .7)), ((22, .85), (0, 1.), (-22, .85))
STEG_BACK = [[2.28, 0, 1.19], [2.0, 0, 1.27], [1.65, 0, 1.42], [1.25, 0, 1.72], [.75, 0, 2.18], [.20, 0, 2.50], [-.40, 0, 2.66], [-1.0, 0, 2.56], [-1.7, 0, 2.36], [-2.5, 0, 2.12], [-3.3, 0, 1.91], [-4.0, 0, 1.76]]


def steg():
    return [
        Tube("trunk", [[-1.25, 0, 1.98, .36, .28], [-.85, 0, 1.95, .62, .47], [-.25, 0, 1.84, .80, .63], [.45, 0, 1.60, .80, .67], [1.05, 0, 1.36, .62, .54], [1.50, 0, 1.22, .44, .38]], ["pelvis", "pelvis", "pelvis", "spine", "chest", "neck1"], .13, egg=.14),
        ball("ilium", [-.60, .20, 2.36], [.42, .16, .20], "pelvis", .16, 4),
        Tube("neck", [[1.20, 0, 1.28, .46, .36], [1.65, 0, 1.16, .270, .210], [2.00, 0, 1.085, .195, .155], [2.32, 0, 1.040, .150, .120]], ["chest", "neck1", "neck2", HEAD], .12),
        Tube("skull", [[2.27, 0, 1.030, .130, .100], [2.43, 0, 1.025, .130, .098], [2.60, 0, .975, .098, .072], [2.75, 0, .925, .066, .052], [2.84, 0, .892, .038, .038], [2.87, 0, .880, .015, .02]], HEAD, .04, step=.02),
        Tube("jaw", [[2.34, 0, .905, .062, .076], [2.53, 0, .875, .052, .062], [2.70, 0, .848, .037, .046], [2.80, 0, .838, .020, .028]], HEAD, .012, step=.02),
        ball("nostril", [2.77, .036, .945], [.024, .012, .010], HEAD, .01, -25, cut=True),
        Tube("shoulder", [[.95, .32, 1.52, .26, .11], [1.14, .45, 1.22, .30, .165], [1.21, .52, .96, .22, .160], [1.10, .54, .73, .165, .135]], ["scapula", "scapula", "humerus", "humerus"], .11),
        Tube("forearm", [[1.10, .54, .75, .160, .130], [1.13, .53, .57, .132, .112], [1.19, .51, .39, .112, .102], [1.23, .50, .24, .115, .115], [1.25, .49, .11, .128, .132]], ["humerus", "radius", "cannon", "hoof", "hoof"], .05),
        *toes("finger", STEG_FORE, "hoof", STEG_FT, .18, .050, .035),
        Tube("thigh", [[-.68, .32, 1.96, .46, .21], [-.50, .49, 1.55, .42, .25], [-.30, .555, 1.15, .285, .205], [-.28, .555, .94, .22, .170]], ["femur", "femur", "femur", "tibia"], .09),
        Tube("shank", [[-.28, .555, .97, .218, .170], [-.38, .55, .72, .182, .150], [-.48, .54, .46, .142, .135], [-.50, .54, .32, .145, .145], [-.46, .54, .18, .170, .175], [-.44, .54, .10, .178, .182]], ["tibia", "tibia", "metatarsus", "metatarsus", "toe", "toe"], .06),
        *toes("toe", STEG_HIND, "toe", STEG_HT, .28, .072, .045),
        Tube("tail", [[-.95, 0, 2.04, .52, .39], [-1.7, 0, 1.99, .37, .285], [-2.5, 0, 1.865, .260, .200], [-3.3, 0, 1.745, .175, .138], [-4.0, 0, 1.660, .115, .092], [-4.5, 0, 1.620, .050, .045]], ["pelvis", "tail1", "tail2", "tail3", "tail4", "tail4"], .13),
    ]


def steg_sheets(low):
    s, _ = spline(np.array(STEG_BACK), .01)
    far = np.r_[0, np.cumsum(np.linalg.norm(np.diff(s[:, :3], axis=0), axis=1))]
    way = unit(np.gradient(s[:, :3], axis=0))
    tie = knots([(2.3, HEAD), (2.0, "neck2"), (1.6, "neck1"), (.95, "chest"), (.2, "spine"), (-.6, "pelvis"), (-1.6, "tail1"), (-2.4, "tail2"), (-3.2, "tail3"), (-4.0, "tail4")])
    out, m = [], (7, 5) if low else (90, 70)
    for i, at in enumerate(np.linspace(.03, .97, 17)):
        big = np.interp(at, [0, .12, .3, .5, .62, .8, 1.], [.12, .24, .46, .74, .80, .48, .20])      # height of the plate, tallest over the hips
        j, side = int(np.searchsorted(far, at * far[-1])), 1 if i % 2 else -1
        fwd = -way[j]
        up = unit(np.array([[-fwd[2], side * .20, fwd[0]]]))[0] * [1, 1, 1]
        up = up * np.sign(up[2])
        u, w = np.meshgrid(np.linspace(0, 1, m[0]), np.linspace(-1, 1, m[1]), indexing="ij")
        half = np.interp(u, [0, .18, .42, .70, .90, 1.], [.20, .30, .37, .27, .11, .0]) * big      # a kite with a broad foot
        P = s[j, :3] + np.array([0, side * .055 * min(1., big * 2), 0]) + (u * big * 1.03 - .10)[..., None] * up + (w * half - .10 * big * u ** 2)[..., None] * (-way[j] * np.sign(-way[j][0])) * -1
        q = P.reshape(-1, 3)
        P = P + (.010 * fbm(q * 7, 200 + i, 3)).reshape(m)[..., None] * np.array([0, 1., 0])
        v, f, uv = sheet(P, (.055 * big ** .5 * (1 - u) ** .8 + .014) * (1 - .86 * step(.80, 1., np.maximum(np.abs(w), u))))
        t, edge = uv[:, 0], np.abs(uv[:, 1])
        veins = step(.10, 0., np.abs(fbm(v * [9, 9, 5], 220, 3)))
        c = _mix(C(.175, .112, .060), C(.105, .070, .042), step(-.3, .5, fbm(v * 5, 230 + i, 3)))
        c = _mix(c, C(.255, .105, .045), step(.25, .75, t) * .55 * (1 - .4 * veins))                        # a warm bloom: a guess, the plates were full of blood vessels
        c = _mix(c, C(.055, .040, .030), np.maximum(step(.84, .97, edge), step(.86, .98, t)) * .7)
        out.append((v, f, c * (1 + .18 * fbm(v * 26, 9, 3))[:, None], np.full(len(v), .66), tie(v)))
    for x, z, k in ((-4.02, 1.70, 1.), (-4.28, 1.665, .88)):
        v, f, t = horn([[x, .03, z, .062], [x - .10, .14, z + .07, .055], [x - .27, .32, z + .19, .040], [x - .42 * k, .50 * k, z + .33 * k, .006]], low, 26)
        out += both(v, f, *horn_look(v, t), one(v, "tail4"))
    sets = claws(STEG_FORE, "hoof", STEG_FT, .18, .058, .05) + claws(STEG_HIND, "toe", STEG_HT, .28, .082, .07)
    return out + claw_sheets(low, sets, C(.10, .080, .060), C(.17, .14, .105))


# ---- Ankylosaurus magniventris ------------------------------------------------------------------------
# To 8 m; low and very wide, half rings of armour on the neck, flat keeled plates in rows, four horns at the corners of the skull, a club.

ANK_EYE = (2.665, .262, 1.255)
ANK_MOUTH = [[2.52, .27, 1.045], [2.68, .23, 1.020], [2.84, .16, .985], [2.96, .08, .965], [3.0, 0, .960]]
ANK_FORE, ANK_HIND = (1.34, .86, .14), (-.79, .84, .15)
ANK_FT, ANK_HT = ((36, .8), (10, 1.), (-14, 1.), (-40, .8)), ((26, .9), (0, 1.), (-26, .9))


def ank():
    return [
        Tube("trunk", [[-1.90, 0, 1.36, .34, .44], [-1.40, 0, 1.35, .56, .90], [-.60, 0, 1.28, .66, 1.16], [.30, 0, 1.22, .68, 1.22], [1.10, 0, 1.20, .60, 1.02], [1.70, 0, 1.22, .46, .70]], ["pelvis", "pelvis", "pelvis", "spine", "chest", "neck1"], .16, egg=.02),
        Tube("neck", [[1.40, 0, 1.25, .46, .66], [1.90, 0, 1.24, .35, .45], [2.32, 0, 1.22, .29, .38]], ["chest", "neck1", HEAD], .14),
        Tube("skull", [[2.24, 0, 1.235, .235, .340], [2.46, 0, 1.230, .245, .350], [2.68, 0, 1.165, .205, .280], [2.86, 0, 1.085, .145, .205], [2.97, 0, 1.030, .080, .130], [3.01, 0, 1.010, .03, .06]], HEAD, .05, step=.025),
        Tube("jaw", [[2.36, 0, 1.010, .095, .265], [2.58, 0, .965, .080, .220], [2.78, 0, .935, .058, .150], [2.92, 0, .930, .030, .080]], HEAD, .02, step=.025),
        ball("nostril", [2.93, .105, 1.055], [.030, .022, .016], HEAD, .015, -40, cut=True),
        Tube("shoulder", [[.95, .60, 1.42, .26, .14], [1.20, .82, 1.15, .28, .185], [1.28, .90, .92, .215, .172], [1.17, .92, .70, .168, .146]], ["scapula", "scapula", "humerus", "humerus"], .11),
        Tube("forearm", [[1.17, .92, .72, .162, .142], [1.20, .90, .54, .138, .122], [1.27, .88, .36, .122, .116], [1.31, .865, .20, .136, .140], [1.33, .86, .10, .142, .150]], ["humerus", "radius", "cannon", "hoof", "hoof"], .05),
        *toes("finger", ANK_FORE, "hoof", ANK_FT, .18, .054, .035),
        Tube("thigh", [[-1.02, .60, 1.36, .38, .24], [-.86, .82, 1.05, .33, .225], [-.68, .87, .82, .245, .192], [-.65, .87, .68, .205, .172]], ["femur", "femur", "femur", "tibia"], .09),
        Tube("shank", [[-.65, .87, .72, .202, .172], [-.74, .86, .52, .172, .152], [-.84, .84, .34, .148, .142], [-.82, .84, .18, .162, .166], [-.80, .84, .09, .168, .172]], ["tibia", "tibia", "metatarsus", "toe", "toe"], .06),
        *toes("toe", ANK_HIND, "toe", ANK_HT, .26, .066, .045),
        Tube("tail", [[-1.55, 0, 1.36, .46, .62], [-2.30, 0, 1.28, .300, .350], [-3.10, 0, 1.12, .185, .195], [-3.90, 0, .985, .118, .122], [-4.55, 0, .925, .105, .110]], ["pelvis", "tail1", "tail2", "tail3", "tail4"], .13),
        ball("club", [-4.74, .19, .925], [.33, .150, .20], "tail4", .10, 0),
        ball("clubtip", [-5.04, 0, .925], [.18, .120, .16], "tail4", .08, 0),
    ]


def ank_sheets(low):
    parts, out, rng = ank(), [], np.random.default_rng(12)
    tie = knots([(2.4, HEAD), (1.9, "neck1"), (1.1, "chest"), (.3, "spine"), (-.9, "pelvis"), (-2.0, "tail1"), (-2.8, "tail2"), (-3.5, "tail3"), (-4.4, "tail4")])
    rows = [(1.98, .13, .115), (1.98, .33, .11), (1.60, .17, .14), (1.60, .47, .14)]
    for x in np.arange(1.15, -1.75, -.37):
        w = np.interp(x, [-1.9, -1.4, -.6, .3, 1.1, 1.7], [.40, .80, 1.04, 1.10, .92, .62])
        rows += [(x + rng.uniform(-.03, .03), w * s, r * (1.1 if abs(x) < 1 else .9)) for s, r in ((.11, .125), (.36, .135), (.61, .13), (.84, .115))]
    for x in np.arange(-2.0, -3.5, -.33):
        w = np.interp(-x, [2.0, 3.5], [.36, .13])
        rows += [(x, w * .30, .085), (x, w * .80, .080)]
    for x, y, r in rows:
        p, n = on(parts, x, y, 2.4)
        if p[2] <= .3:
            continue
        h = r * rng.uniform(.55, .8)
        lean = unit((n + np.array([-.35, 0, 0]))[None])[0]
        v, f, t = horn([[*(p - n * .06), r * 1.02], [*(p + n * .012), r], [*(p + n * h * .35 + lean * h * .1), r * .74], [*(p + n * h * .5 + lean * h * .42), r * .34], [*(p + n * h * .55 + lean * h * .75), .006]], low, 20, .016)
        c = _mix(C(.115, .090, .062), C(.215, .172, .118), step(.25, .9, t)) * (1 + .26 * fbm(v * 16, 31, 3))[:, None]
        for side, (a, b) in ((1, (v, f)), (-1, ((v * [1, -1, 1]), f[:, ::-1]))):
            out.append((a, b, c, np.full(len(v), .68), tie(a)))
    for a, b in (((2.33, .27, 1.38), (2.10, .47, 1.50)), ((2.36, .31, 1.10), (2.18, .50, 1.02))):
        a, b = np.array(a), np.array(b)
        v, f, t = horn([[*a, .100], [*(a + (b - a) * .4), .075], [*(a + (b - a) * .8), .034], [*b, .005]], low, 24)
        out += both(v, f, *horn_look(v, t), one(v, HEAD))
    sets = claws(ANK_FORE, "hoof", ANK_FT, .18, .062, .05) + claws(ANK_HIND, "toe", ANK_HT, .26, .076, .06)
    return out + claw_sheets(low, sets, C(.10, .080, .060), C(.17, .14, .105))


# ---- Iguanodon bernissartensis ------------------------------------------------------------------------
# 9-11 m; the build of Edmontosaurus with a narrow bill, stronger arms and a spike instead of a thumb.

IGU_EYE = (4.060, .132, 3.235)
IGU_MOUTH = [[4.10, .13, 3.00], [4.30, .115, 2.925], [4.52, .092, 2.835], [4.72, .080, 2.755], [4.86, .050, 2.700], [4.91, 0, 2.690]]


def igu():
    from dinos import edm
    body = regrow(edm(), 1., 1.02, 1.04, skip=("skull", "jaw", "cheek", "brow", "nasal", "nostril", "forearm"))
    for t in body:
        if t.name == "tail":       # drawn out to a point
            t.s[:, 3:] *= np.interp(t.s[:, 0], [-6.05, -3.4], [.35, 1.])[:, None]
        if t.name == "shoulder":
            t.s[:, 3:] *= np.interp(t.s[:, 2], [1.4, 2.2], [1.25, 1.05])[:, None]
    return body + [
        Tube("skull", [[3.78, 0, 3.22, .200, .155], [4.00, 0, 3.225, .215, .160], [4.22, 0, 3.135, .205, .128], [4.45, 0, 3.025, .178, .102], [4.66, 0, 2.915, .145, .088], [4.82, 0, 2.825, .105, .076], [4.90, 0, 2.775, .060, .055], [4.92, 0, 2.760, .02, .03]], HEAD, .05, step=.03),
        Tube("jaw", [[3.90, 0, 3.00, .155, .124], [4.15, 0, 2.905, .130, .106], [4.45, 0, 2.795, .096, .084], [4.68, 0, 2.700, .066, .074], [4.82, 0, 2.655, .034, .050]], HEAD, .02, step=.03),
        ball("cheek", [4.15, .10, 2.96], [.17, .085, .048], HEAD, .06, -20),
        ball("brow", [4.04, .135, 3.325], [.080, .028, .034], HEAD, .04, -10),
        ball("nostril", [4.76, .070, 2.925], [.055, .024, .018], HEAD, .02, -28, cut=True),
        Tube("forearm", [[1.86, .47, 1.45, .190, .140], [1.94, .465, 1.22, .168, .128], [2.07, .45, .94, .134, .112], [2.18, .43, .70, .112, .098], [2.235, .42, .54, .102, .096], [2.275, .41, .38, .094, .096], [2.31, .40, .22, .088, .098], [2.33, .40, .11, .090, .104]],
             ["humerus", "radius", "radius", "cannon", "cannon", "cannon", "hoof", "hoof"], .05)]


def igu_sheets(low):
    from dinos import EDM_FORE, EDM_FT, EDM_HIND, EDM_HT
    v, f, t = horn([[2.245, .350, .54, .052], [2.262, .285, .585, .042], [2.280, .225, .640, .024], [2.292, .185, .690, .003]], low, 22, .008)
    out = both(v, f, *horn_look(v, t), one(v, "cannon"))
    sets = [([[*q[0][:3], q[0][3] * 1.3], [*q[1][:3], q[1][3] * 1.5], [*q[2][:3], q[2][3] * 2.], [*q[3][:3], q[3][3] * 7]], b) for q, b in claws(EDM_FORE, "hoof", EDM_FT, .15, .058, .06) + claws(EDM_HIND, "toe", EDM_HT, .42, .108, .12)]
    return out + claw_sheets(low, sets, C(.085, .068, .050), C(.15, .12, .09))


# ---- Plateosaurus trossingensis -----------------------------------------------------------------------
# To 8 m or so; walked on two legs (Mallison 2010), a small head on a long neck, a big claw on the thumb.

PLAT_EYE, PLAT_BALL, PLAT_TOES = (2.722, .064, 2.632), (.0, .30, .13), ((26, .85), (4, 1.), (-16, .95), (-36, .72))
PLAT_MOUTH = [[2.70, .062, 2.535], [2.80, .050, 2.520], [2.90, .036, 2.500], [2.98, .018, 2.488], [3.0, 0, 2.487]]
PLAT_FINGERS = [[[1.42, .30, .745], [1.475, .265, .705], [1.50, .245, .665]], [[1.44, .325, .735], [1.51, .32, .675], [1.54, .318, .62]], [[1.43, .35, .74], [1.48, .365, .68], [1.505, .372, .635]]]


def plat():
    return [
        Tube("trunk", [[-.75, 0, 1.72, .30, .21], [-.35, 0, 1.66, .42, .30], [.10, 0, 1.57, .50, .40], [.60, 0, 1.50, .52, .42], [1.05, 0, 1.52, .43, .34], [1.45, 0, 1.66, .31, .23], [1.70, 0, 1.80, .23, .17]], ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest", "neck1"], .09, egg=.10),
        Tube("neck", [[1.38, 0, 1.66, .31, .22], [1.75, 0, 1.88, .195, .145], [2.10, 0, 2.15, .145, .115], [2.40, 0, 2.42, .115, .095], [2.63, 0, 2.58, .098, .082]], ["chest", "neck1", "neck2", "neck3", HEAD], .09),
        Tube("skull", [[2.59, 0, 2.600, .088, .074], [2.70, 0, 2.612, .094, .076], [2.81, 0, 2.582, .078, .058], [2.91, 0, 2.548, .056, .042], [2.98, 0, 2.520, .030, .026], [3.0, 0, 2.512, .012, .014]], HEAD, .03, step=.015),
        Tube("jaw", [[2.63, 0, 2.515, .046, .060], [2.77, 0, 2.488, .038, .050], [2.89, 0, 2.468, .028, .036], [2.965, 0, 2.464, .013, .018]], HEAD, .008, step=.015),
        ball("nostril", [2.945, .027, 2.550], [.018, .010, .009], HEAD, .008, -30, cut=True),
        Tube("arm", [[1.18, .25, 1.45, .165, .085], [1.21, .33, 1.16, .115, .082], [1.16, .345, .985, .078, .062], [1.29, .335, .845, .060, .050], [1.40, .325, .760, .046, .044], [1.44, .325, .735, .034, .044]], ["chest", "arm1", "arm1", "arm2", "arm2", "hand"], .06),
        *[Tube(f"finger{i}", [[*a, .024, .021], [*b, .020, .018], [*c, .015, .014]], "hand", .02, step=.012) for i, (a, b, c) in enumerate(PLAT_FINGERS)],
        Tube("thigh", [[-.10, .20, 1.72, .36, .145], [.02, .29, 1.42, .325, .170], [.18, .33, 1.15, .235, .148], [.26, .325, .98, .170, .115]], ["femur", "femur", "femur", "tibia"], .07),
        Tube("shank", [[.26, .325, 1.00, .165, .112], [.12, .32, .78, .168, .110], [-.02, .31, .58, .118, .090], [-.12, .305, .42, .092, .080], [-.08, .30, .28, .080, .080], [-.01, .30, .14, .092, .098]], ["tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "toe"], .05),
        *toes("toe", PLAT_BALL, "toe", PLAT_TOES, .33, .056, .03),
        Tube("tail", [[-.45, 0, 1.70, .37, .28], [-1.20, 0, 1.72, .260, .195], [-2.10, 0, 1.68, .170, .125], [-3.00, 0, 1.63, .100, .072], [-4.05, 0, 1.56, .028, .026]], ["pelvis", "tail1", "tail2", "tail3", "tail4"], .09),
    ]


def plat_sheets(low):
    sets = claws(PLAT_BALL, "toe", PLAT_TOES, .33, .060, .085)
    for (_, _, c), k in zip(PLAT_FINGERS, (1.7, 1., .8)):
        sets.append(([[*c, .016 * k], [c[0] + .022 * k, c[1], c[2] - .024 * k, .015 * k], [c[0] + .030 * k, c[1], c[2] - .058 * k, .009 * k], [c[0] + .018 * k, c[1], c[2] - .085 * k, .002]], "hand"))
    return claw_sheets(low, sets)


# ---- Coelophysis bauri --------------------------------------------------------------------------------
# To 3 m and 25 kg, hollow-boned, a narrow head on a long neck; found by hundreds at Ghost Ranch.

COEL_EYE, COEL_BALL, COEL_TOES = (.893, .0220, 1.150), (.022, .10, .052), ((20, .85), (0, 1.1), (-20, .9))
COEL_MOUTH = [[.875, .026, 1.110], [.94, .020, 1.102], [1.00, .014, 1.096], [1.06, .008, 1.092], [1.08, 0, 1.092]]


def coel():
    return [
        Tube("trunk", [[-.32, 0, .800, .105, .066], [-.12, 0, .785, .140, .092], [.12, 0, .760, .152, .104], [.35, 0, .765, .130, .088], [.52, 0, .805, .092, .062]], ["pelvis", "pelvis", "spine", "chest", "neck1"], .035, egg=.08, step=.015),
        Tube("neck", [[.44, 0, .795, .100, .066], [.60, 0, .890, .062, .046], [.72, 0, 1.005, .046, .036], [.83, 0, 1.115, .038, .031]], ["chest", "neck1", "neck2", HEAD], .03, step=.012),
        Tube("skull", [[.815, 0, 1.132, .035, .030], [.88, 0, 1.140, .040, .031], [.95, 0, 1.127, .033, .022], [1.02, 0, 1.112, .023, .0145], [1.07, 0, 1.103, .013, .009], [1.082, 0, 1.100, .005, .005]], HEAD, .012, step=.006),
        Tube("jaw", [[.835, 0, 1.098, .018, .025], [.92, 0, 1.088, .015, .019], [1.00, 0, 1.082, .011, .0125], [1.06, 0, 1.082, .005, .006]], HEAD, .004, step=.006),
        ball("nostril", [1.052, .008, 1.112], [.007, .004, .0035], HEAD, .003, -20, cut=True),
        Tube("arm", [[.40, .075, .735, .052, .026], [.415, .092, .655, .032, .023], [.395, .096, .610, .021, .018], [.45, .094, .565, .016, .014], [.495, .092, .540, .012, .013], [.545, .090, .505, .007, .010]], ["chest", "arm1", "arm1", "arm2", "hand", "hand"], .018, step=.01),
        Tube("thigh", [[-.05, .062, .800, .130, .046], [.02, .095, .680, .118, .055], [.10, .110, .570, .080, .045], [.138, .110, .490, .052, .036]], ["femur", "femur", "femur", "tibia"], .022, step=.015),
        Tube("shank", [[.138, .110, .500, .052, .036], [.08, .108, .400, .056, .035], [.01, .105, .290, .034, .026], [-.035, .100, .218, .025, .022], [-.015, .100, .140, .021, .020], [.016, .100, .062, .024, .026]], ["tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "toe"], .016, step=.01),
        *toes("toe", COEL_BALL, "toe", COEL_TOES, .135, .0165, .010),
        Tube("tail", [[-.20, 0, .795, .118, .076], [-.52, 0, .815, .072, .050], [-.92, 0, .825, .042, .030], [-1.32, 0, .815, .022, .017], [-1.80, 0, .795, .007, .007]], ["pelvis", "tail1", "tail2", "tail3", "tail4"], .03, step=.02),
    ]


def coel_sheets(low):
    sets = claws(COEL_BALL, "toe", COEL_TOES, .135, .017, .030)
    sets += [([[.538, y, .512, .0045], [.556, y, .500, .0042], [.565, y, .484, .0025], [.562, y, .470, .0006]], "hand") for y in (.082, .091, .100)]
    return claw_sheets(low, sets)


COLUMNS = {"duty": {"fore": .70, "hind": .70}, "phase": {"hind": 0., "fore": .20}, "roll": 16, "blade": 7}
KINDS = {
    "allosaurus": {
        "parts": allo, "sheets": allo_sheets, "bump": scales(58, 120, .0032), "limbs": BIPED, "cuts": 1.7, "cell": .018, "cage": .035, "soft": .05, "eyes": [(ALLO_EYE, .027)], "eye": (.22, .12, .015),
        **plain(ALLO_EYE, .027, ALLO_MOUTH, hide(C(.105, .078, .046), C(.24, .175, .10), C(.46, .37, .245), 45, 2.8, 1.35, bands(.55, C(.050, .034, .024), .72, 141, to=2.7)), 45, .008, .8, (C(.13, .085, .055), .45), (.24, .026, .004), names=SKULL + ("window",)),
        "joints": {**{k: tuple(np.array(p) * ALLO_K) for k, p in {"pelvis": (0, 0, 3.25), "spine": (.75, 0, 3.25), "chest": (1.35, 0, 3.35), "neck1": (2.05, 0, 3.52), "neck2": (2.60, 0, 3.92), "neck3": (3.0, 0, 4.22), "head": (3.42, 0, 4.42),
                   "tail1": (-1.0, 0, 3.25), "tail2": (-2.6, 0, 3.36), "tail3": (-3.9, 0, 3.40), "tail4": (-5.2, 0, 3.40), "femur": (0, .42, 3.05), "tibia": (.52, .55, 1.92), "metatarsus": (-.215, .50, .93), "toe": (.08, .48, .24), "hindTip": (.80, .48, 0)}.items()},
                   "arm1": (1.32, .30, 1.84), "arm2": (1.26, .345, 1.47), "hand": (1.56, .33, 1.29)},
        "gait": {"stride": 2.7, "period": 2.1, "duty": {"hind": .63}, "phase": {"hind": 0.}, "lift": .24, "roll": 46, "flex": {"hind": 28}, "blade": 0, "sink": .05, "bob": .028, "nod": 1.8,
                 "sway": {"spine": (.4, 1.6, 2, 0), "neck1": (1.0, -1.6, 2, .4), **tail_sway((2.8, 3.6, 4.6, 5.5))}},
        "facts": {"latin": "Allosaurus fragilis", "kg": 2000}},
    "diplodocus": {
        "parts": diplo, "sheets": diplo_sheets, "bump": scales(20, 44, .0060), "limbs": QUAD, "cuts": 2.6, "cell": .034, "cage": .07, "soft": .09, "eyes": [(DIPLO_EYE, .032)], "eye": (.075, .042, .015),
        **plain(DIPLO_EYE, .032, DIPLO_MOUTH, hide(C(.105, .100, .078), C(.205, .180, .132), C(.42, .36, .26), 55, 3.9, 1.9, patches(.9, C(.066, .060, .046), .60, 151)), 55, .018, 1.6, (C(.15, .125, .09), .35), (.36, .070, .009)),
        "joints": {"pelvis": (-.45, 0, 3.35), "spine": (.60, 0, 3.35), "chest": (1.60, 0, 3.25), "neck1": (2.90, 0, 3.32), "neck2": (4.90, 0, 4.12), "neck3": (6.80, 0, 4.84), "head": (8.58, 0, 5.30),
                   "tail1": (-1.7, 0, 3.32), "tail2": (-4.2, 0, 3.32), "tail3": (-7.0, 0, 3.08), "tail4": (-10., 0, 2.78),
                   "scapula": (1.55, .50, 3.00), "humerus": (2.02, .78, 2.15), "radius": (1.88, .82, 1.58), "cannon": (2.03, .78, .66), "hoof": (2.06, .78, .28), "foreTip": (2.27, .78, 0),
                   "femur": (-.50, .60, 3.05), "tibia": (-.18, .76, 1.72), "metatarsus": (-.54, .72, .62), "toe": (-.50, .72, .27), "hindTip": (-.12, .72, 0)},
        "gait": {**COLUMNS, "stride": 2.26, "period": 2.56, "ahead": {"fore": -.26}, "lift": .20, "flex": {"fore": 30, "hind": 20}, "sink": .086, "bob": .015, "nod": .5, "sway": {"neck1": (.4, 1.2, 1, 0), "neck2": (.4, 1.4, 1, -.6), "neck3": (.4, 1.4, 1, -1.2), **tail_sway((1.6, 2.4, 3.2, 4.5), .3)}},
        "facts": {"latin": "Diplodocus carnegii", "kg": 14000}},
    "brachiosaurus": {
        "parts": brach, "sheets": brach_sheets, "bump": scales(18, 40, .0065), "limbs": QUAD, "cuts": 2.6, "cell": .036, "cage": .07, "soft": .09, "eyes": [(BRACH_EYE, .036)], "eye": (.075, .042, .015),
        **plain(BRACH_EYE, .036, BRACH_MOUTH, hide(C(.108, .090, .064), C(.200, .160, .108), C(.40, .325, .225), 65, 4.7, 2.2, patches(.7, C(.062, .050, .036), .55, 161)), 65, .020, 1.8, (C(.17, .125, .08), .35), (.40, .075, .010)),
        "joints": {"pelvis": (-.45, 0, 3.75), "spine": (.60, 0, 4.05), "chest": (1.55, 0, 4.35), "neck1": (2.55, 0, 4.85), "neck2": (3.80, 0, 6.80), "neck3": (4.95, 0, 8.85), "head": (6.10, 0, 10.95),
                   "tail1": (-1.6, 0, 3.52), "tail2": (-3.4, 0, 3.38), "tail3": (-5.2, 0, 3.10), "tail4": (-6.9, 0, 2.82),
                   "scapula": (1.60, .60, 4.10), "humerus": (2.15, .88, 3.05), "radius": (2.00, .93, 2.15), "cannon": (2.14, .88, .95), "hoof": (2.18, .88, .34), "foreTip": (2.40, .88, 0),
                   "femur": (-.52, .66, 3.18), "tibia": (-.20, .86, 1.82), "metatarsus": (-.56, .82, .65), "toe": (-.52, .82, .28), "hindTip": (-.12, .82, 0)},
        "gait": {**COLUMNS, "stride": 2.85, "period": 3.07, "ahead": {"fore": -.30}, "lift": .22, "flex": {"fore": 26, "hind": 20}, "sink": .122, "bob": .015, "nod": .4, "sway": {"neck1": (.6, .6, 1, 0), "neck2": (.6, .6, 1, -.6), "neck3": (.6, .6, 1, -1.2), **tail_sway((1.8, 2.4, 3.0, 3.6), .3)}},
        "facts": {"latin": "Brachiosaurus altithorax", "kg": 35000}},
    "stegosaurus": {
        "parts": steg, "sheets": steg_sheets, "bump": scales(46, 95, .0036), "limbs": QUAD, "cuts": 1.6, "cell": .017, "cage": .035, "soft": .05, "eyes": [(STEG_EYE, .019)], "eye": (.085, .045, .015),
        **plain(STEG_EYE, .019, STEG_MOUTH, hide(C(.085, .072, .038), C(.200, .152, .078), C(.42, .33, .205), 75, 2.45, .95, patches(2.2, C(.050, .040, .026), .62, 171)), 75, .009, .8, (C(.14, .105, .065), .4), (.17, .030, .007)),
        "joints": {"pelvis": (-.50, 0, 2.10), "spine": (.25, 0, 1.95), "chest": (.85, 0, 1.60), "neck1": (1.45, 0, 1.25), "neck2": (1.80, 0, 1.13), "neck3": (2.05, 0, 1.08), "head": (2.28, 0, 1.04),
                   "tail1": (-1.10, 0, 2.05), "tail2": (-2.0, 0, 1.94), "tail3": (-2.9, 0, 1.80), "tail4": (-3.65, 0, 1.70),
                   "scapula": (1.0, .32, 1.48), "humerus": (1.24, .50, 1.04), "radius": (1.09, .54, .73), "cannon": (1.21, .505, .30), "hoof": (1.25, .49, .14), "foreTip": (1.44, .49, 0),
                   "femur": (-.56, .40, 1.82), "tibia": (-.27, .555, .98), "metatarsus": (-.50, .54, .38), "toe": (-.46, .54, .17), "hindTip": (-.15, .54, 0)},
        "gait": {"stride": 1.61, "period": 1.82, "ahead": {"fore": -.166, "hind": -.042}, "duty": {"fore": .67, "hind": .68}, "phase": {"hind": 0., "fore": .22}, "lift": .11, "roll": 26, "flex": {"fore": 40, "hind": 24}, "blade": 9, "sink": .03, "bob": .015, "nod": 1.4, "sway": tail_sway((2.4, 3.0, 3.8, 4.6))},
        "facts": {"latin": "Stegosaurus stenops", "kg": 5000}},
    "ankylosaurus": {
        "parts": ank, "sheets": ank_sheets, "bump": scales(38, 80, .0042), "limbs": QUAD, "cuts": 1.6, "cell": .018, "cage": .035, "soft": .05, "eyes": [(ANK_EYE, .023)], "eye": (.085, .045, .015),
        **plain(ANK_EYE, .023, ANK_MOUTH, hide(C(.100, .076, .048), C(.190, .140, .084), C(.38, .29, .19), 85, 1.85, .75, patches(2.0, C(.060, .045, .031), .5, 181)), 85, .010, .8, (C(.165, .125, .082), .6), (.085, .034, .010)),
        "joints": {"pelvis": (-.90, 0, 1.50), "spine": (.05, 0, 1.45), "chest": (.95, 0, 1.40), "neck1": (1.65, 0, 1.26), "neck2": (1.90, 0, 1.25), "neck3": (2.10, 0, 1.24), "head": (2.28, 0, 1.23),
                   "tail1": (-1.75, 0, 1.36), "tail2": (-2.50, 0, 1.25), "tail3": (-3.25, 0, 1.10), "tail4": (-3.95, 0, .98),
                   "scapula": (1.0, .60, 1.38), "humerus": (1.32, .88, .98), "radius": (1.15, .92, .68), "cannon": (1.29, .87, .28), "hoof": (1.33, .86, .13), "foreTip": (1.52, .86, 0),
                   "femur": (-.92, .70, 1.28), "tibia": (-.64, .87, .74), "metatarsus": (-.86, .84, .32), "toe": (-.81, .84, .15), "hindTip": (-.52, .84, 0)},
        "gait": {"stride": 1.4, "period": 1.6, "ahead": {"fore": -.118, "hind": -.02}, "duty": {"fore": .67, "hind": .68}, "phase": {"hind": 0., "fore": .22}, "lift": .09, "roll": 26, "flex": {"fore": 40, "hind": 26}, "blade": 9, "sink": .02, "bob": .012, "nod": 1.2, "sway": tail_sway((2.6, 3.0, 3.6, 4.0))},
        "facts": {"latin": "Ankylosaurus magniventris", "kg": 7000}},
    "iguanodon": {
        "parts": igu, "sheets": igu_sheets, "bump": scales(44, 100, .0036), "limbs": QUAD, "cuts": 1.9, "cell": .021, "cage": .045, "soft": .06, "eyes": [(IGU_EYE, .032)], "eye": (.10, .060, .018),
        **plain(IGU_EYE, .032, IGU_MOUTH, hide(C(.082, .082, .052), C(.185, .172, .104), C(.42, .37, .25), 95, 3.3, 1.65, patches(1.5, C(.048, .048, .032), .6, 191)), 95, .012, 1., (C(.13, .11, .07), .35), (.26, .034, .005)),
        "joints": None, "gait": None,
        "facts": {"latin": "Iguanodon bernissartensis", "kg": 4500}},
    "plateosaurus": {
        "parts": plat, "sheets": plat_sheets, "bump": scales(75, 150, .0024), "limbs": BIPED, "cuts": 1.4, "cell": .012, "cage": .026, "soft": .035, "eyes": [(PLAT_EYE, .0165)], "eye": (.12, .070, .018),
        **plain(PLAT_EYE, .0165, PLAT_MOUTH, hide(C(.100, .068, .038), C(.215, .150, .080), C(.45, .35, .22), 105, 2.0, 1.0, bands(.34, C(.055, .036, .024), .6, 201, to=2.5)), 105, .006, .6, (C(.14, .095, .058), .35), (.15, .018, .0028)),
        "joints": {"pelvis": (0, 0, 1.74), "spine": (.45, 0, 1.72), "chest": (.90, 0, 1.70), "neck1": (1.52, 0, 1.74), "neck2": (1.92, 0, 2.00), "neck3": (2.26, 0, 2.29), "head": (2.60, 0, 2.58),
                   "tail1": (-.65, 0, 1.72), "tail2": (-1.45, 0, 1.71), "tail3": (-2.20, 0, 1.68), "tail4": (-2.95, 0, 1.63), "arm1": (1.20, .30, 1.34), "arm2": (1.16, .345, .97), "hand": (1.41, .325, .755),
                   "femur": (0, .24, 1.60), "tibia": (.27, .325, .97), "metatarsus": (-.12, .305, .42), "toe": (-.01, .30, .13), "hindTip": (.36, .30, 0)},
        "gait": {"stride": 1.95, "period": 1.75, "duty": {"hind": .64}, "phase": {"hind": 0.}, "lift": .16, "roll": 40, "flex": {"hind": 30}, "blade": 0, "sink": .035, "bob": .018, "nod": 1.8,
                 "sway": {"spine": (.4, 1.4, 2, 0), "neck1": (.8, -1.4, 2, .4), **tail_sway((2.8, 3.6, 4.6, 5.5))}},
        "facts": {"latin": "Plateosaurus trossingensis", "kg": 1500}},
    "coelophysis": {
        "parts": coel, "sheets": coel_sheets, "bump": scales(190, 380, .0009), "limbs": BIPED, "cuts": .6, "cell": .0052, "cage": .011, "soft": .014, "eyes": [(COEL_EYE, .0098)], "eye": (.24, .13, .015),
        **plain(COEL_EYE, .0098, COEL_MOUTH, hide(C(.085, .062, .034), C(.22, .16, .085), C(.50, .41, .27), 115, .92, .5, bands(.13, C(.040, .028, .020), .7, 211, to=1.0)), 115, .0009, .3, (C(.12, .085, .05), .35)),
        "joints": {"pelvis": (-.02, 0, .84), "spine": (.16, 0, .83), "chest": (.33, 0, .82), "neck1": (.50, 0, .82), "neck2": (.64, 0, .92), "neck3": (.75, 0, 1.03), "head": (.825, 0, 1.12),
                   "tail1": (-.28, 0, .80), "tail2": (-.62, 0, .82), "tail3": (-.96, 0, .825), "tail4": (-1.32, 0, .815), "arm1": (.41, .085, .70), "arm2": (.395, .096, .605), "hand": (.485, .092, .545),
                   "femur": (0, .075, .765), "tibia": (.14, .11, .488), "metatarsus": (-.036, .10, .218), "toe": (.018, .10, .052), "hindTip": (.17, .10, 0)},
        "gait": {"stride": 1.0, "period": .92, "duty": {"hind": .60}, "phase": {"hind": 0.}, "lift": .085, "roll": 52, "flex": {"hind": 34}, "blade": 0, "sink": .015, "bob": .010, "nod": 3.0,
                 "sway": {"spine": (.4, 1.4, 2, 0), "neck1": (1.6, -1.4, 2, .4), **tail_sway((3, 4, 5, 6))}},
        "facts": {"latin": "Coelophysis bauri", "kg": 20}},
}
