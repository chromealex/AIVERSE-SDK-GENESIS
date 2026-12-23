"""Animals of the African savanna beside the zebra, elephant and giraffe of beast_kinds.py: lion and lioness, blue wildebeest,
Thomson's gazelle (buck and doe), ostrich (cock and hen), and the hind of the red deer.

    python3 tools/blender/savanna_kinds.py OUT [--only lion] [--size 1024]

Wildebeest and gazelles stand on the long legs of the zebra like the herds of herd_kinds.py. The cats walk on paws and the
ostrich on two toes a foot, so their bodies are laid out here in metres.

Sizes: lion 1.07-1.23 m at the shoulder, 150-225 kg, lioness .91-1.1 m, 110-150 kg; blue wildebeest 1.15-1.45 m, 140-290 kg; Thomson's
gazelle .55-.70 m, 15-30 kg, horns of the buck 25-43 cm, of the doe 7-15 cm (Kingdon, The Kingdon Field Guide to African Mammals,
2015); ostrich 2.1-2.75 m tall, 90-150 kg (del Hoyo et al., Handbook of the Birds of the World, vol. 1, 1992).
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import HIND, Tube, ball, ear, fbm, field, hair, make, settle, spline, step, unit  # noqa: E402
from beast_kinds import _both, _bump, _mix, body_relief  # noqa: E402
from herd_kinds import DEER, STAG, C, Kind, horns, stag_colour, stag_hairs  # noqa: E402


def fur(parts, rng, count, low, high, length, width, colour, way, keep=None, spread=.22, droop=.25, off=.45):
    """Tufts from the skin inside a box, in metres. way: a direction or a function of the roots; off: how far they stand off the skin."""
    p = np.zeros((0, 3))
    for _ in range(300):
        if len(p) >= count:
            break
        q = rng.uniform(low, high, (30000, 3))
        q = q[np.abs(field(parts, q)) < .012]
        p = np.concatenate([p, q if keep is None else q[keep(q)]])
    else:
        raise SystemExit("fur: no skin in this box")
    p = settle(parts, p[:count])
    d = field(parts, p)
    g = unit(np.stack([field(parts, p + np.eye(3)[a] * .004) - d for a in range(3)], 1))
    lie = way(p) if callable(way) else np.asarray(way, float)
    long = length(p) if callable(length) else np.full(count, length)
    c = (colour(p) if callable(colour) else np.tile(colour, (count, 1))) * rng.uniform(.68, 1.28, (count, 1))
    return (*hair(p - g * .006, unit(g * off + lie), long, width, c, rng, droop=droop, spread=spread), np.repeat(p, 8, 0))


def tuft(rng, a, b, count, length, colour, width):
    """The brush at the end of a tail that runs from a to b."""
    a, b = np.array(a), np.array(b)
    r = a + (b - a) * rng.uniform(.3, 1, count)[:, None] + rng.normal(0, .007, (count, 3))
    return (*hair(r, np.tile(unit(b - a) + [0, 0, -.35], (count, 1)), np.full(count, length), width, np.array(colour) * rng.uniform(.6, 1.8, (count, 1)), rng, spread=.14), {"tail2": 1.})


class Slim(Kind):
    """A leaner rump and hock than the zebra's: on thin legs the zebra's own would stand out as knobs."""
    def parts(self):
        for t in super().parts():
            if t.name in ("buttock", "hock point"):
                m = t.s[:, :3].mean(0)
                t.s[:, :3] = m + (t.s[:, :3] - m) * (.55 if t.name == "buttock" else .5) + np.array([.035, 0, .05] if t.name == "buttock" else [.012, 0, 0]) * self.big
            yield t


# ---- blue wildebeest ----------------------------------------------------------------------------------
GNU = Slim(1.06, [[-.58, 0, 1.04, .08, .06], [-.53, 0, 1.03, .155, .12], [-.43, 0, 1.02, .20, .165], [-.27, 0, .995, .235, .195], [-.07, 0, .97, .275, .215], [.13, 0, .965, .315, .215], [.31, 0, .985, .325, .190], [.45, 0, 1.0, .285, .15], [.56, 0, 1.01, .19, .11]],
           [[.38, 0, 1.08, .28, .125], [.52, 0, 1.15, .225, .105], [.66, 0, 1.23, .18, .092], [.78, 0, 1.31, .15, .084], [.86, 0, 1.36, .125, .076]], (.86, 1.415), 64, (.98, .90, .92),
           [[-.54, 0, 1.14, .036, .036], [-.60, 0, 1.10, .028, .028], [-.635, 0, 1.00, .021, .021], [-.65, 0, .88, .017, .017], [-.655, 0, .76, .013, .013]],
           [ball("withers", [.30, 0, 1.275], [.24, .09, .055], "chest", .11, 6), ball("croup", [-.42, 0, 1.165], [.16, .08, .10], "pelvis", .08, 12)], legs=(.82, .78), hoof=.92)
GNU.extra.append(ball("broad muzzle", GNU.face(C(1.325, 0, 1.18)), [.060, .046, .062], "head", .07, -64))


def gnu_colour(a, x, y, z, along, n):
    c = _mix(C(.125, .106, .090), C(.092, .078, .068), step(.95, 1.2, z))
    front = np.clip(step(.02, .30, x + .05 * fbm(np.c_[x, y, z] * 7, 3)) + a["neck"], 0, 1) * (1 - a["face"]) * (1 - a["legs"])
    q = np.c_[x, y, z]
    band = np.sin((x * 1.0 - .30 * (z - 1.) + .012 * fbm(q * 6, 4)) * 2 * np.pi / .072 + 1.4 * fbm(q * 2.6, 9))
    c = _mix(c, C(.026, .022, .020), front * step(-.05, .45, band + .25 * fbm(q * 30, 5)) * step(.70, .85, z) * .85)
    c = _mix(c, C(.095, .072, .054), a["legs"] * step(.72, .5, z))
    c = _mix(c, C(.014, .012, .011), a["face"] * step(.10, .28, along) * .95)
    return _mix(c, C(.085, .062, .046), a["face"] * step(.20, .02, along) * .7)


def gnu_sheets(low):
    k = GNU
    f = lambda *pts: [[*k.face(C(x, y, z)), r] for x, y, z, r in pts]
    p = k.face(C(.955, .0, 1.655))
    horn = [[p[0], -.004, p[2] + .012, .036], [p[0] + .004, .050, p[2] + .012, .048], [p[0] + .02, .120, p[2] - .005, .040], [p[0] + .05, .215, p[2] - .050, .032], [p[0] + .06, .290, p[2] - .035, .025], [p[0] + .045, .315, p[2] + .055, .018], [p[0] + .02, .285, p[2] + .150, .010], [p[0] + .01, .262, p[2] + .185, .003]]
    return horns([horn], k.big, (.085, .066, .052), (.020, .017, .015))(low) + k.ears(.165, .036, (.13, .105, .085), along=(-.35, 1., -.12), front=(.7, .25, -.2), at=(.900, .066, 1.605))(low)


def gnu_hairs(rng):
    k, dark = GNU, C(.018, .015, .013)
    top = np.array([[p[0] - .45 * p[3] * .5, 0, p[2] + p[3] * .92] for p in k.neck] + [[*(k.poll + k.nose * .05 + k.deep * .07)]])
    crest, _ = spline(np.vstack([[.18, 0, 1.325], top]), .002)
    at = rng.uniform(0, 1, 1500)
    i = (at * (len(crest) - 1)).astype(int)
    d = unit(np.gradient(crest, axis=0))[i]
    up = np.c_[-d[:, 2], 0 * at, d[:, 0]]
    roots = (crest[i] + np.c_[0 * at, rng.normal(0, .012, len(i)), 0 * at] - up * .03) * k.big
    fall = np.c_[0 * at, np.sign(rng.normal(0, 1, len(i))) * .75, 0 * at]
    mane = hair(roots, up * .8 + fall - d * .25, (.17 * step(0, .15, at) + .03) * k.big, .011, dark * rng.uniform(.7, 2., (len(i), 1)), rng, spread=.16, droop=.75)
    beard = lambda p: p[:, 2] < np.interp(p[:, 0], [.5, .7, .86, 1.05], [.99, 1.10, 1.20, .95])
    return [(*mane, np.repeat(roots, 8, 0)),
            k.fur(rng, 800, (.50, -.10, .78), (1.02, .10, 1.25), .17, .012, C(.33, .29, .23), (-.12, 0, -1.3), keep=beard),      # the pale beard of the Serengeti's wildebeest
            k.fur(rng, 260, (.90, -.05, .80), (1.12, .05, 1.36), .05, .010, dark, (.25, 0, -.8), keep=lambda p: (p - k.poll) @ k.deep > .02),
            k.brush(rng, 420, .40, (.016, .013, .012), .011)]


# ---- Thomson's gazelle --------------------------------------------------------------------------------
TOMMY = Slim(.52, [[-.55, 0, 1.07, .08, .06], [-.505, 0, 1.065, .15, .12], [-.41, 0, 1.05, .195, .155], [-.26, 0, 1.03, .205, .175], [-.07, 0, 1.01, .215, .185], [.12, 0, 1.0, .225, .180], [.29, 0, 1.01, .22, .155], [.42, 0, 1.03, .19, .12], [.51, 0, 1.05, .13, .09]],
             [[.37, 0, 1.10, .175, .092], [.50, 0, 1.24, .125, .070], [.61, 0, 1.40, .096, .058], [.69, 0, 1.55, .084, .054], [.74, 0, 1.64, .076, .050]], (.75, 1.70), 32, (.66, .72, .80),
             [[-.52, 0, 1.17, .028, .034], [-.565, 0, 1.13, .024, .030], [-.59, 0, 1.06, .020, .024], [-.605, 0, .98, .016, .018], [-.61, 0, .90, .010, .012]],
             [ball("withers", [.27, 0, 1.19], [.19, .06, .04], "chest", .09, 0), ball("croup", [-.38, 0, 1.19], [.15, .08, .085], "pelvis", .07, 12)], legs=(.68, .70), hoof=.72, move=(0, .03))


def tommy_colour(a, x, y, z, along, n):
    q = np.c_[x, y, z]
    c = _mix(C(.42, .225, .098), C(.35, .175, .072), step(1.08, 1.22, z))
    body = (1 - a["face"]) * (1 - a["legs"] * step(.86, .76, z))
    c = _mix(c, C(.52, .33, .17), body * step(1.09, 1.05, z + .008 * fbm(q * 14, 3)) * step(.55, .45, np.abs(x)) * (1 - a["neck"]))       # the paler side over the band
    white = C(.80, .76, .69)
    slope = z - (.935 + .055 * step(.1, -.35, x) - .02 * step(.2, .45, x)) + .010 * fbm(q * 12, 5)
    belly = step(.0, -.02, slope) * step(.70, .78, z) * step(.50, .42, x) * step(-.62, -.44, x) + step(-.45, -.8, n[:, 2]) * step(.7, .8, z) * (1 - a["neck"])
    c = _mix(c, white, np.clip(belly, 0, 1) * body)
    c = _mix(c, C(.022, .016, .013), step(.0, .016, slope) * step(.112, .092, slope) * step(.47, .40, x) * step(-.50, -.38, x) * (1 - a["neck"]) * body)
    rump = step(-.455, -.50, x + .22 * step(1.18, 1.05, z) * 0 + .012 * fbm(q * 14, 8)) * step(.74, .82, z)
    c = _mix(c, white, rump * step(1.20, 1.16, z) * (1 - a["tail"]))
    c = _mix(c, C(.030, .020, .015), step(-.425, -.445, x) * step(-.480, -.462, x) * step(.96, 1.02, z) * step(1.17, 1.12, z) * step(.06, .09, y) * .85)
    c = _mix(c, C(.020, .015, .013), a["tail"] * step(1.13, 1.08, z))
    c = _mix(c, white, a["neck"] * step(.35, .7, n[:, 0] - .2 * n[:, 2]) * step(1.52, 1.42, z) * step(.1, .5, x) * .75)
    c = _mix(c, C(.56, .37, .20), a["legs"] * step(.80, .60, z) * .8)
    c = _mix(c, white, a["legs"] * step(.80, .72, z) * step(.13, .09, y) * .7)
    head = np.c_[x, y, z] - TOMMY.poll
    deep = head @ TOMMY.deep / TOMMY.skull[1]
    face = a["face"]
    c = _mix(c, C(.38, .17, .070), face * step(.045, .075, deep) * step(.045, .025, y) * .9)
    c = _mix(c, white, face * step(.022, .034, y) * step(.062, .050, y + .25 * np.abs(along - .45) * .1) * step(.030, .045, deep) * step(.85, .7, along) * step(.10, .2, along) * .9)
    line = np.abs(deep - (.040 - .075 * (along - .42)))
    c = _mix(c, C(.030, .020, .015), face * step(.017, .009, line) * step(.40, .46, along) * step(.90, .82, along) * step(.018, .03, y))
    c = _mix(c, white, face * step(-.015, -.035, deep) * step(.95, .85, along) * .8)
    return _mix(c, C(.025, .018, .015), face * step(.030, .014, np.abs(along - .80)) * step(.05, .075, deep) * step(.028, .014, y) * .8)


def tommy_horns(high, thick):
    def sheets(low):
        k, p = TOMMY, TOMMY.poll
        line = [[p[0] + .065 + dx * high, .028 + dy * high, p[2] + .055 + dz * high, r * thick] for dx, dy, dz, r in
                ((0, 0, 0, .034), (-.04, .02, .14, .031), (-.13, .06, .34, .027), (-.24, .10, .56, .022), (-.30, .115, .76, .015), (-.29, .11, .92, .008), (-.26, .105, 1., .002))]
        out = horns([line], k.big, (.060, .046, .036), (.018, .015, .013), .5)(low)
        if not low:                                                        # rings, all but the smooth tip
            rings = []
            for v, f, c, r, tie in out:
                t = (v[:, 2] / k.big - p[2] - .055) / high
                s = np.sin(t * 2 * np.pi * 17) * step(.80, .6, t)
                mid = np.stack([np.interp(t, np.array([q[2] for q in line]) / high - (p[2] + .055) / high, np.array(line)[:, i]) for i in range(2)], 1) * k.big
                w = v.copy()
                w[:, :2] += (np.c_[v[:, 0], np.abs(v[:, 1])] - mid) * (.10 * s)[:, None] * np.c_[np.ones(len(v)), np.sign(v[:, 1])]
                rings.append((w, f, c * (1 + .35 * s)[:, None], r, tie))
            out = rings
        return out + k.ears(.205, .038, (.36, .20, .10), (.55, .47, .38), along=(-.42, .55, .72), front=(.7, .55, -.1), at=(.905, .060, 1.61))(low)
    return sheets


def tommy_hairs(rng):
    return [TOMMY.brush(rng, 200, .10, (.018, .014, .012), .012)]


# ---- lion ---------------------------------------------------------------------------------------------
def paw(name, x, y, bone, r):
    """A round foot with four toes, on the ground, pointing ahead."""
    out = [Tube(name, [[x - .055 * r, y, .070 * r, .042 * r, .046 * r], [x + .005 * r, y, .060 * r, .052 * r, .060 * r], [x + .06 * r, y, .046 * r, .042 * r, .064 * r]], bone, .03, step=.015)]
    for i, (dx, dy) in enumerate(((.070, -.047), (.092, -.017), (.092, .017), (.070, .047))):
        out.append(ball(f"{name} toe{i}", [x + dx * r, y + dy * r, .030 * r], [.036 * r, .029 * r, .0185 * r], bone, .012, -12))
    return out


def skull(p, male, back=False):
    """The head of a lioness is large for her thin neck: it grows from the bridge of the nose backwards."""
    k, at = 1. if male else 1.14, C(1.10, 0, 1.05)
    return at + (np.asarray(p, float) - at) * (1 / k if back else k)


def cat(male):
    def parts():
        thick = 1.08 if male else .98
        t = [Tube("trunk", [[-.66, 0, .885, .10, .075], [-.58, 0, .870, .170, .130], [-.42, 0, .845, .205, .155], [-.20, 0, .820, .218, .160], [.02, 0, .800, .242, .178], [.24, 0, .785, .262, .190], [.42, 0, .805, .262, .175], [.56, 0, .84, .215, .150], [.64, 0, .87, .15, .110]],
                  ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"], .05, egg=.08),
             ball("withers", [.30, 0, 1.005], [.26, .070, .055], "chest", .12, -3), ball("croup", [-.46, 0, .985], [.22, .075, .075], "pelvis", .10, 5),
             Tube("neck", [[.42, 0, .885, .215, .145], [.55, 0, .940, .188, .135], [.67, 0, .99, .168, .130], [.76, 0, 1.03, .155, .128], [.83, 0, 1.055, .142, .126]], ["chest", "neck1", "neck2", "neck3", "head"], .06),
             Tube("head", [[.80, 0, 1.070, .115, .118], [.90, 0, 1.085, .122, .140], [.98, 0, 1.076, .111, .132], [1.055, 0, 1.058, .094, .104], [1.115, 0, 1.038, .082, .080], [1.160, 0, 1.026, .070, .066], [1.176, 0, 1.024, .056, .052]], "head", .025, step=.012),
             Tube("jaw", [[.88, 0, .985, .085, .108], [1.00, 0, .945, .070, .090], [1.10, 0, .914, .056, .068], [1.142, 0, .910, .050, .054]], "head", .022, step=.012),
             ball("cheek", [.945, .088, 1.015], [.085, .085, .042], "head", .035, -20), ball("cheekbone", [1.000, .100, 1.062], [.060, .022, .020], "head", .028, -18),
             ball("brow", [1.030, .062, 1.136], [.048, .020, .021], "head", .024, -20), ball("bridge", [1.120, 0, 1.098], [.110, .032, .022], "head", .026, -15),
             ball("lip", [1.152, .040, .984], [.060, .048, .044], "head", .016, -6), ball("nose", [1.214, 0, 1.060], [.026, .020, .038], "head", .010, -66),
             ball("nose hole", [1.232, .022, 1.047], [.013, .006, .010], "head", .006, -48, cut=True), ball("socket", [1.062, .082, 1.106], [.022, .015, .015], "head", .014, -24, cut=True),
             Tube("mouth", [[1.040, .105, .938, .004, .02], [1.10, .090, .934, .004, .02], [1.165, .072, .936, .005, .03], [1.228, .014, .946, .005, .03]], "head", .007, step=.01, cut=True),
             Tube("shoulder", [[.33, .085, .99, .085, .050], [.42, .120, .89, .130, .072], [.485, .138, .77, .115, .084], [.42, .140, .67, .112, .080], [.375, .138, .59, .092, .070]], ["scapula", "scapula", "humerus", "humerus", "radius"], .07),
             Tube("forearm", [[.378, .138, .62, .094, .070], [.395, .136, .50, .079, .066], [.415, .132, .36, .064, .058], [.425, .130, .25, .057, .055], [.425, .130, .19, .058, .057], [.432, .130, .125, .056, .060], [.440, .130, .080, .058, .064]],
                  ["humerus", "radius", "radius", "radius", "cannon", "cannon", "hoof"], .035),
             ball("elbow", [.330, .136, .60], [.050, .034, .036], "radius", .04, 40),
             Tube("thigh", [[-.50, .090, .90, .160, .088], [-.460, .124, .77, .172, .092], [-.40, .134, .66, .140, .082], [-.360, .134, .57, .100, .070]], ["femur", "femur", "femur", "tibia"], .07),
             ball("buttock", [-.580, .074, .79], [.14, .070, .066], "femur", .06, 78),
             Tube("gaskin", [[-.365, .134, .60, .098, .068], [-.435, .130, .50, .082, .060], [-.525, .126, .385, .060, .048], [-.582, .124, .305, .054, .045], [-.585, .124, .22, .045, .045], [-.572, .124, .135, .046, .050], [-.555, .124, .080, .053, .060]],
                  ["tibia", "tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "toe"], .035),
             ball("hock point", [-.622, .124, .318], [.034, .020, .022], "metatarsus", .030, 68), *paw("fore paw", .452, .130, "hoof", 1.28), *paw("hind paw", -.542, .124, "toe", 1.14),
             Tube("tail", [[-.63, 0, .975, .050, .050], [-.745, 0, .91, .034, .034], [-.845, 0, .72, .025, .025], [-.895, 0, .50, .021, .021], [-.965, 0, .33, .019, .019]], ["pelvis", "tail1", "tail1", "tail2", "tail2"], .04)]
        if male:                                                           # the body of the mane: what is left of it far away, where no hair is drawn
            t.append(Tube("ruff", [[.40, 0, .87, .235, .185], [.50, 0, .875, .315, .235], [.62, 0, .925, .325, .250], [.74, 0, .985, .285, .240], [.84, 0, 1.030, .225, .205], [.90, 0, 1.050, .165, .165]], ["chest", "chest", "neck1", "neck3", "head", "head"], .06))
        big = 1.12 if male else 1.
        for q in t:
            if q.name in CAT_HEAD:
                q.s[:, :3] = skull(q.s[:, :3], male)
                q.s[:, 3:] *= 1. if male else 1.14
            if q.name in ("forearm", "gaskin", "neck", "jaw", "lip") or "paw" in q.name and q.name.count(" ") == 1:
                q.s[:, 3:] *= thick
            q.s, q.k = q.s * big, q.k * big
        return t
    return parts


CAT_HEAD = {"head", "jaw", "cheek", "cheekbone", "brow", "bridge", "lip", "nose", "nose hole", "socket", "mouth"}


def cat_paint(B, v, n, rng):
    near = B.near(v)
    get = lambda names: sum((near[k][0] for k in names if k in near), np.zeros(len(v)))
    return {"face": get(CAT_HEAD), "nose": get({"nose", "nose hole"}), "ruff": get({"ruff"}), "tail": near["tail"][0], "at": near["tail"][1]}


def mane_tone(p):
    """Tawny round the face, dark over the shoulders and the chest."""
    back = step(.88, .58, p[:, 0] / 1.12)
    return _mix(C(.27, .140, .058), C(.060, .034, .020), np.clip(back * .85 + .35 * fbm(p * 9, 4), 0, 1))


def cat_coat(big, male):
    def f(a, v, n):
        u = v / big
        x, y, z = u[:, 0], np.abs(u[:, 1]), u[:, 2]
        c = _mix(C(.44, .275, .135), C(.36, .205, .092), step(.86, 1.04, z) * step(.1, .8, n[:, 2]))
        pale = C(.60, .47, .32)
        c = _mix(c, pale, np.maximum(step(-.25, -.8, n[:, 2]) * step(.50, .62, z), step(.10, .06, y) * step(.58, .40, z) * .6) * .9)
        c = _mix(c, C(.30, .165, .070), step(.24, .55, fbm(u * 34, 12, 2)) * step(.66, .30, z) * (0 if male else .35))                   # faint spots a lioness keeps on her legs
        face = a["face"]
        x, y, z = skull(np.c_[x, y, z], male, True).T
        eye = np.linalg.norm((np.c_[x, y, z] - [1.060, .078, 1.106]) * [.9, 1, 1.25], axis=1)
        c = _mix(c, pale, face * np.maximum(step(.955, .925, z) * step(1.02, 1.12, x) * .85, step(.060, .036, eye) * step(1.110, 1.095, z)) * .85)
        c = _mix(c, C(.052, .032, .022), face * step(.030, .022, eye))
        c = _mix(c, C(.052, .032, .022), face * step(.007, .003, np.abs((x - 1.088) * .75 + (y - .058))) * step(1.097, 1.085, z) * step(1.040, 1.055, z) * step(1.060, 1.075, x) * .6)       # the tear line
        for i in range(4):                                                 # rows of whiskers
            row = np.abs(z - (1.004 - .012 * i + .10 * (1.170 - x)))
            c = _mix(c, C(.05, .032, .024), face * step(.0028, .0012, row) * step(.2, .7, np.sin((x + .004 * i) * 2 * np.pi / .017)) * step(1.115, 1.130, x) * step(1.190, 1.180, x) * step(.04, .05, y) * .8)
        c = _mix(c, C(.040, .026, .021), face * step(1.205, 1.211, x + .35 * np.maximum(z - 1.066, 0)) * step(1.020, 1.026, z - .55 * np.maximum(y - .012, 0)) * step(.047, .041, y))
        c = _mix(c, C(.035, .022, .018), face * step(.0085, .0045, np.abs(z - (.936 + .16 * np.clip(x - 1.165, 0, 1)))) * step(1.05, 1.08, x) * .9)
        if male:
            c = _mix(c, mane_tone(v) * .55, step(.15, .60, a["ruff"]) * step(.9, .6, face))                        # darker than the hair: far away, where no hair is drawn, this is the mane
        c = _mix(c, C(.040, .027, .020), a["tail"] * step(3.5, 3.9, a["at"]))
        c = c * (1 + .14 * fbm(v * [26, 40, 40], 7, 3) + .10 * fbm(v * 5, 9))[:, None]
        return _mix(np.clip(c, .004, .9), C(.05, .036, .028), step(.012, .006, u[:, 2])), np.where(a["nose"] > .6, .4, .85)
    return f


def cat_sheets(big, male):
    def sheets(low):
        nu, nv = (9, 7) if low else (70, 60)
        v, f, uv = ear(skull(C(.900, .098, 1.148), male) * big, [-.10, .62, .70], [.90, .40, .05], .088 * big, .062 * big, cup=1.15, nu=nu, nv=nv, tip=1.0)
        inside = uv[:, 2] > 0
        c = np.where(inside[:, None], C(.50, .39, .27), C(.36, .21, .10))
        c = _mix(c, C(.045, .030, .022), ~inside * step(.25, .5, uv[:, 0]) * step(.98, .86, uv[:, 0]) * .9)                             # the black mark behind the ear
        c = _mix(c, C(.16, .10, .07), inside * step(.6, .1, np.abs(uv[:, 1])) * step(.7, .3, uv[:, 0]) * .7)
        return _both(v, f, c, np.full(len(v), .85), {"ear": np.ones(len(v))})
    return sheets


def lion_hairs(rng):
    """The mane: tawny round the face, darker over the neck and the chest."""
    body = cat(True)()
    b = 1.12
    at = lambda p: p / b
    back = lambda p: step(.90, .60, at(p)[:, 0])
    long = lambda p: (.09 + .10 * back(p) + .05 * step(.95, .75, at(p)[:, 2])) * b
    lie = lambda p: np.stack([-.85 + .35 * step(.95, .75, at(p)[:, 2]), .15 * np.sign(p[:, 1]), -.75 - .5 * step(1.1, .85, at(p)[:, 2])], 1)
    ring = lambda p: (at(p)[:, 0] < .945 - .35 * np.clip(at(p)[:, 2] - 1.12, 0, 1)) & (at(p)[:, 0] > .33 + .12 * step(.95, .70, at(p)[:, 2]))
    mane = fur(body, rng, 3300, (.33 * b, -.36, .52 * b), (.96 * b, .36, 1.30 * b), long, .021, mane_tone, lie, keep=ring, spread=.20, droop=.35, off=.55)
    crown = fur(body, rng, 420, (.80 * b, -.12, 1.12 * b), (.915 * b, .12, 1.28 * b), .09 * b, .015, C(.27, .145, .065), (-.8, 0, .10), spread=.25, droop=.5, off=.6)
    chin = fur(body, rng, 300, (.92 * b, -.09, .86 * b), (1.165 * b, .09, .915 * b), .036 * b, .010, C(.40, .29, .17), (-.7, 0, -.8), spread=.18, droop=.2)
    belly = fur(body, rng, 260, (.0, -.06, .54 * b), (.42 * b, .06, .64 * b), .07 * b, .012, C(.13, .075, .040), (-.7, 0, -.8), spread=.2)
    return [mane, crown, chin, belly, tuft(rng, C(-.93, 0, .42) * b, C(-.965, 0, .32) * b, 260, .13, (.030, .020, .015), .012)]


def lioness_hairs(rng):
    return [tuft(rng, (-.93, 0, .42), (-.965, 0, .32), 200, .10, (.034, .022, .016), .011)]


def cat_entry(male):
    b = 1.12 if male else 1.
    J = {"pelvis": (-.48, 0, .93), "spine": (-.10, 0, .92), "chest": (.24, 0, .93), "neck1": (.48, 0, .94), "neck2": (.61, 0, .985), "neck3": (.72, 0, 1.03), "head": (.83, 0, 1.08), "ear": tuple(skull((.895, .096, 1.145), male)),
         "tail1": (-.64, 0, .98), "tail2": (-.86, 0, .68), "scapula": (.33, .085, 1.0), "humerus": (.50, .125, .78), "radius": (.36, .130, .60), "cannon": (.425, .127, .205), "hoof": (.437, .127, .085), "foreTip": (.545, .127, 0),
         "femur": (-.48, .09, .88), "tibia": (-.335, .130, .595), "metatarsus": (-.602, .122, .305), "toe": (-.560, .122, .080), "hindTip": (-.455, .122, 0)}
    g = {"stride": 1.22 * b, "period": 1.16 * b ** .5, "duty": {"fore": .64, "hind": .64}, "phase": {"hind": 0., "fore": .22}, "lift": .070 * b, "roll": 40, "flex": {"fore": 52, "hind": 26}, "blade": 14, "sink": .035 * b, "bob": .009 * b, "nod": 2.0,
         "sway": {"tail1": (3, 9, 1, 0), "tail2": (4, 14, 1, -.9), "earL": (2, 3, 1, 0), "earR": (2, -3, 1, 1.)}}
    return {"parts": cat(male), "paint": cat_paint, "coat": cat_coat(b, male), "relief": body_relief, "sheets": cat_sheets(b, male), "hairs": lion_hairs if male else lioness_hairs, "bump": _bump(230 / b, .0024 * b, False),
            "cell": .0078 * b, "cage": .012 * b, "soft": .028 * b, "eyes": [(tuple(skull(C(1.057, .0760 if male else .0715, 1.107), male) * b), .0190 * b)], "eye": (.21, .10, .020), "joints": {k: tuple(C(*v) * b) for k, v in J.items()}, "gait": g,
            "facts": {"latin": "Panthera leo", "kg": 190 if male else 125}, "seed": 5}


# ---- ostrich ------------------------------------------------------------------------------------------
def ostrich():
    return [Tube("trunk", [[-.52, 0, 1.30, .06, .06], [-.42, 0, 1.27, .15, .14], [-.22, 0, 1.235, .225, .205], [.0, 0, 1.22, .255, .230], [.20, 0, 1.235, .235, .195], [.36, 0, 1.28, .165, .135], [.45, 0, 1.32, .095, .080]],
                 ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest", "neck1"], .06),
            ball("wing", [-.05, .205, 1.265], [.30, .135, .050], "spine", .06, 6), ball("rump", [-.36, 0, 1.33], [.18, .09, .12], "pelvis", .08, -12),
            Tube("neck", [[.35, 0, 1.33, .105, .085], [.455, 0, 1.45, .060, .053], [.505, 0, 1.68, .041, .038], [.515, 0, 1.93, .035, .032], [.525, 0, 2.14, .032, .030], [.545, 0, 2.25, .034, .032]], ["chest", "neck1", "neck2", "neck3", "head", "head"], .05, step=.02),
            Tube("head", [[.535, 0, 2.275, .040, .037], [.585, 0, 2.290, .047, .043], [.635, 0, 2.275, .034, .034]], "head", .018, step=.008), ball("brow", [.600, .030, 2.313], [.030, .010, .014], "head", .012, -8),
            Tube("bill", [[.630, 0, 2.270, .024, .031], [.690, 0, 2.258, .0165, .027], [.735, 0, 2.249, .010, .018], [.750, 0, 2.245, .005, .009]], "head", .010, step=.006),
            Tube("mouth", [[.600, .050, 2.252, .0022, .02], [.680, .036, 2.250, .0022, .02], [.755, .008, 2.242, .0022, .02]], "head", .004, step=.008, cut=True), ball("nostril", [.678, .013, 2.273], [.012, .003, .004], "head", .004, -10, cut=True),
            Tube("thigh", [[-.10, .105, 1.12, .155, .090], [.05, .135, 1.02, .150, .092], [.105, .140, .90, .125, .080], [.040, .132, .75, .082, .060], [-.035, .124, .62, .052, .043], [-.078, .120, .53, .044, .040]], ["femur", "femur", "tibia", "tibia", "tibia", "metatarsus"], .06),
            Tube("shank", [[-.080, .120, .53, .045, .041], [-.058, .120, .43, .031, .029], [-.022, .120, .26, .026, .025], [.008, .120, .125, .031, .031], [.028, .120, .070, .036, .036]], ["metatarsus", "metatarsus", "metatarsus", "metatarsus", "toe"], .025, step=.015),
            Tube("big toe", [[.020, .112, .058, .036, .036], [.095, .105, .046, .033, .035], [.165, .100, .032, .028, .031], [.215, .098, .018, .012, .013], [.235, .098, .012, .006, .006]], "toe", .02, step=.01),
            Tube("small toe", [[.020, .138, .052, .028, .025], [.085, .172, .034, .023, .022], [.130, .192, .021, .015, .015]], "toe", .02, step=.01),
            Tube("tail", [[-.46, 0, 1.33, .085, .10], [-.56, 0, 1.33, .060, .085], [-.64, 0, 1.30, .030, .055]], ["pelvis", "tail1", "tail1"], .05)]


def ostrich_paint(B, v, n, rng):
    near = B.near(v)
    get = lambda *names: sum(near[k][0] for k in names if k in near)
    return {"legs": get("thigh", "shank", "big toe", "small toe"), "neck": near["neck"][0], "at": near["neck"][1], "head": get("head", "brow", "mouth", "nostril"), "bill": get("bill")}


COCK = {"skin": C(.44, .255, .205), "body": C(.020, .017, .016), "plume": C(.74, .70, .63), "tail": C(.56, .48, .38), "down": C(.20, .165, .14), "bill": C(.42, .24, .17)}
HEN = {"skin": C(.30, .245, .20), "body": C(.150, .115, .087), "plume": C(.36, .30, .24), "tail": C(.30, .245, .19), "down": C(.21, .175, .14), "bill": C(.24, .19, .15)}


def ostrich_coat(look):
    def f(a, v, n):
        bare = np.clip(a["legs"] + a["head"] + a["bill"] + a["neck"] * step(.55, 1.05, a["at"]), 0, 1)
        q = v * [20, 30, 30]
        c = look["body"] * (1 + .5 * fbm(q, 3, 3))[:, None]
        skin = look["skin"] * (1 + .20 * fbm(v * 40, 5, 3))[:, None]
        skin = _mix(skin, look["down"], np.clip(a["neck"] + a["head"], 0, 1) * np.clip(.62 + .5 * fbm(v * 60, 6, 2), 0, 1) * step(2.33, 2.28, v[:, 2]))
        scale = step(.25, .75, np.sin(v[:, 2] * 2 * np.pi / .021)) * step(.60, .48, v[:, 2]) * step(.0, .5, n[:, 0])                       # the scutes on the front of the shank
        skin = _mix(skin, look["skin"] * 1.35, scale * a["legs"] * .6)
        c = _mix(c, skin, bare)
        c = _mix(c, look["bill"], a["bill"])
        c = _mix(c, C(.040, .030, .024), step(.198, .212, v[:, 0]) * step(.05, .04, v[:, 2]))                                             # the nail
        return np.clip(c, .003, .9), np.where(bare > .5, .62, .9)
    return f


def ostrich_relief(a, v, n):
    shag = (1 - a["legs"]) * (1 - a["head"]) * (1 - a["bill"]) * (1 - a["neck"])
    return .010 * fbm(v * [9, 16, 16], 31, 3) * shag + .0022 * fbm(v * 22, 41, 3) * a["legs"] * step(.5, .9, v[:, 2])


def ostrich_hairs(look):
    def f(rng):
        """Loose soft feathers over the trunk, long ones at the end of the wing and in the tail."""
        body = [t for t in ostrich() if t.name in ("trunk", "wing", "rump", "tail")]
        lie = lambda p: np.stack([-1. + 0 * p[:, 0], .35 * np.sign(p[:, 1]) * step(.05, .2, np.abs(p[:, 1])), -.35 - .9 * step(1.40, 1.15, p[:, 2])], 1)
        cover = fur(body, rng, 2300, (-.60, -.32, .95), (.42, .32, 1.55), lambda p: .115 + .05 * step(.2, -.3, p[:, 0]), .030, look["body"] * 1.35, lie, spread=.20, droop=.45, off=.35)
        wing = lambda p: (np.abs(p[:, 1]) > .16)
        flight = fur(body, rng, 300, (-.38, -.32, 1.12), (-.17, .32, 1.31), .27, .036, look["plume"], lambda p: np.stack([-.75 + 0 * p[:, 0], .10 * np.sign(p[:, 1]), -.75 + 0 * p[:, 0]], 1), keep=wing, spread=.16, droop=.5, off=.25)
        tail = fur(body, rng, 260, (-.68, -.14, 1.24), (-.52, .14, 1.42), .24, .034, look["tail"], (-1., 0, -.15), spread=.24, droop=.9, off=.3)
        parts = ostrich()
        down = fur([t for t in parts if t.name in ("trunk", "neck")], rng, 260, (.36, -.10, 1.30), (.52, .10, 1.55), .05, .014, look["body"] * 1.2, (.1, 0, -1.), spread=.2, off=.4)
        return [cover, flight, tail, down]
    return f


def ostrich_entry(look, kg, big=1.):
    J = {"pelvis": (-.22, 0, 1.24), "spine": (.0, 0, 1.24), "chest": (.20, 0, 1.26), "neck1": (.38, 0, 1.36), "neck2": (.49, 0, 1.58), "neck3": (.513, 0, 1.86), "head": (.535, 0, 2.20), "tail1": (-.48, 0, 1.33),
         "femur": (-.10, .11, 1.12), "tibia": (.115, .140, .90), "metatarsus": (-.080, .120, .53), "toe": (.020, .120, .075), "hindTip": (.17, .110, 0)}
    g = {"stride": 1.52, "period": 1.20, "duty": {"hind": .61}, "phase": {"hind": 0.}, "lift": .14, "roll": 44, "flex": {"hind": 40}, "blade": 0, "sink": .040, "bob": .016, "nod": 2.2, "sway": {"tail1": (2, 4, 1, 0)}}
    return {"parts": ostrich, "paint": ostrich_paint, "coat": ostrich_coat(look), "relief": ostrich_relief, "sheets": lambda low: [], "hairs": ostrich_hairs(look), "bump": _bump(170, .0026, False),
            "cell": .0085, "cage": .016, "soft": .025, "eyes": [((.603, .034, 2.297), .0195)], "eye": (.030, .016, .008), "joints": J, "limbs": (("pelvis", HIND),), "gait": g, "facts": {"latin": "Struthio camelus", "kg": kg}, "seed": 9}


SAVANNA = {
    "wildebeest": GNU.entry(gnu_colour, gnu_sheets, gnu_hairs, {"latin": "Connochaetes taurinus", "kg": 200}),
    "gazelle": TOMMY.entry(tommy_colour, tommy_horns(.60, .84), tommy_hairs, {"latin": "Eudorcas thomsonii", "kg": 25}),
    "gazelle.doe": TOMMY.entry(tommy_colour, tommy_horns(.21, .55), tommy_hairs, {"latin": "Eudorcas thomsonii", "kg": 19}),
    "lion": cat_entry(True),
    "lion.lioness": cat_entry(False),
    "ostrich": ostrich_entry(COCK, 120),
    "ostrich.hen": ostrich_entry(HEN, 100),
    "deer.hind": STAG.entry(stag_colour, STAG.ears(.185, .046, (.17, .11, .07), along=(-.30, .80, .62), front=(.7, .5, -.1), at=(.900, .062, 1.61)), lambda rng: stag_hairs(rng)[1:], {"latin": "Cervus elaphus", "kg": 110}),
}
for name_ in ("gazelle", "gazelle.doe"):                                  # their eyes are large and dark
    (at_, r_), = SAVANNA[name_]["eyes"]
    SAVANNA[name_]["eyes"] = [(at_, r_ * 1.25)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--only")
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--faces", type=int, default=18000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for name, kind in SAVANNA.items():
        if a.only in (None, name):
            make(name, kind, a.out, a.size, a.faces)


if __name__ == "__main__":
    main()
