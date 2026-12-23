"""Bodies of beasts.py for animals nobody has seen: the walkers GENESIS computed for a planet, in scales or in fur.

The model gives the plan: mass, lengths of trunk, neck, head, tail, legs and horns, how many legs and whether they
stand under the body or out to the sides, scales, colour, gravity. What it leaves open (its `drawn` list: face,
pattern, toes) is filled in here after living reptiles and hoofed animals: grazers have a deep blunt head, a dewlap
and eyes at the sides, predators a long jaw; what the model gives fur gets ears, a mane or a ruff, and spots or bars that
keep to its two colours. Walking speed follows from leg length and gravity (Froude number).
"""
import json

import numpy as np

from beast_kinds import _both, _bump, _mix
from beasts import FORE, HIND, MID, Tube, ball, ear, fbm, field, hair, settle, step, tube_mesh, unit


def linear(c):
    c = np.asarray(c, float)
    return np.where(c < .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


class Plan:
    """Measures of the species in metres and the frame of its head."""
    def __init__(self, s, gravity):
        m = lambda k: s[k] / 1000
        self.s, self.g = s, gravity * 9.81
        self.T, self.W, self.D, self.leg, self.lw = m("lengthMm"), m("widthMm"), m("depthMm"), m("legMm"), m("legWidthMm")
        self.neck, self.head, self.tail, self.horn = m("neckMm"), m("headMm"), m("tailMm"), m("hornMm")
        self.hunter, self.low, self.six, self.fur = s["niche"] == "predator", s["sprawl"], s["legPairs"] == 3, s["cover"] == "fur"
        self.C = 1.02 * self.leg if not self.low else .92 * self.leg + .1 * self.D     # height of the trunk's axis
        self.hind, self.fore = -.33 * self.T, .31 * self.T
        rise = np.radians(16 if self.low else 26 if self.hunter else 44)
        self.root = np.array([.46 * self.T, self.C + .22 * self.D])
        self.poll = self.root + (self.neck + .06 * self.T) * np.array([np.cos(rise), np.sin(rise)])
        self.nod = np.radians(-10 if self.hunter else -30)

    def h(self, a, b, y=0.):
        """A point of the head: a from the poll to the nose, b up, in lengths of the head."""
        c, s, H = np.cos(self.nod), np.sin(self.nod), self.head
        return [self.poll[0] + H * (a * c - b * s), y * H, self.poll[1] + H * (a * s + b * c)]


def trunk(p):
    d, w, T = p.D / 2, p.W / 2, p.T
    if p.low:
        rows = [(-.50, .10, .52, .40), (-.42, .06, .74, .66), (-.30, .02, .88, .84), (-.10, -.06, 1.04, 1.10), (.10, -.06, 1.06, 1.10), (.27, .0, .98, .90), (.39, .06, .82, .70), (.48, .12, .66, .52)]
    else:
        rows = [(-.50, .20, .48, .40), (-.43, .12, .80, .70), (-.31, .04, .98, .88), (-.10, -.06, 1.08, 1.06), (.10, -.08, 1.12, 1.06), (.27, .0, 1.08, .88), (.39, .10, .90, .68), (.48, .22, .68, .50)]
    return Tube("trunk", [[x * T, 0, p.C + z * d, a * d, b * w] for x, z, a, b in rows], ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest"], .10 * p.D, egg=.12)


def front(p):
    """Neck, head and what sits on it."""
    H, d, w = p.head, p.D / 2, p.W / 2
    a, b = p.root, p.poll
    n = lambda t, sag, r, q: [a[0] + (b[0] - a[0]) * t, 0, a[1] + (b[1] - a[1]) * t + sag * p.neck, r, q]
    thick = .24 if p.hunter else .25
    out = [Tube("neck", [[.30 * p.T, 0, p.C + .10 * d, .92 * d, .70 * w], n(.05, -.03, .70 * d, .56 * w), n(.40, -.04, (.50 * d + thick * H) / 2 * 1.08, .42 * w), n(.75, .0, 1.12 * thick * H, .24 * H), [*p.h(.04, -.01), .235 * H, .205 * H]],
                ["chest", "neck1", "neck2", "neck3", "head"], .10 * p.D, egg=.1)]
    row = lambda q: [[*p.h(x, z), r * H, s * H] for x, z, r, s in q]
    if p.hunter:
        out += [Tube("head", row([(.02, .0, .19, .185), (.16, .03, .205, .225), (.34, .03, .175, .195), (.55, -.01, .118, .130), (.76, -.035, .092, .098), (.92, -.05, .078, .082), (.985, -.06, .050, .055)]), "head", .05 * H, step=.012),
                Tube("jaw", row([(.05, -.13, .10, .185), (.28, -.125, .085, .165), (.55, -.125, .062, .118), (.80, -.128, .050, .086), (.94, -.128, .038, .060)]), "head", .035 * H, step=.012),
                Tube("mouth", [[*p.h(x, z, y), .009 * H, .035 * H] for x, z, y in ((.26, -.070, .205), (.45, -.080, .165), (.65, -.092, .125), (.85, -.098, .095), (1.02, -.105, .03))], "head", .012 * H, step=.01, cut=True),
                ball("brow", p.h(.345, .165, .115), [.115 * H, .032 * H, .045 * H], "head", .045 * H, np.degrees(p.nod) - 8), ball("cheek", p.h(.14, -.05, .15), [.13 * H, .12 * H, .085 * H], "head", .07 * H),
                ball("ridge", p.h(.62, .085, .045), [.24 * H, .018 * H, .020 * H], "head", .045 * H, np.degrees(p.nod) - 8),
                ball("nostril", p.h(.90, .015, .052), [.035 * H, .022 * H, .022 * H], "head", .03 * H), ball("nose hole", p.h(.915, .012, .076), [.018 * H, .011 * H, .014 * H], "head", .012 * H, cut=True),
                ball("socket", p.h(.345, .085, .215), [.062 * H, .044 * H, .035 * H], "head", .03 * H, np.degrees(p.nod), cut=True)]
        eye = (p.h(.345, .085, .172), .047 * H)
    else:
        out += [Tube("head", row([(.02, .0, .23, .20), (.17, .035, .270, .245), (.36, .03, .250, .225), (.56, -.01, .195, .165), (.75, -.05, .160, .135), (.90, -.085, .135, .115), (.985, -.12, .085, .080)]), "head", .06 * H, step=.012),
                Tube("jaw", row([(.06, -.20, .13, .17), (.30, -.215, .105, .155), (.58, -.225, .080, .115), (.82, -.225, .060, .085), (.92, -.22, .040, .060)]), "head", .04 * H, step=.012),
                Tube("mouth", [[*p.h(x, z, y), .010 * H, .035 * H] for x, z, y in ((.46, -.135, .195), (.62, -.155, .160), (.80, -.170, .128), (1.02, -.185, .05))], "head", .014 * H, step=.01, cut=True),
                ball("brow", p.h(.345, .185, .150), [.105 * H, .036 * H, .045 * H], "head", .05 * H, np.degrees(p.nod) - 6), ball("cheek", p.h(.18, -.07, .175), [.14 * H, .16 * H, .075 * H], "head", .08 * H),
                ball("nostril", p.h(.89, -.005, .068), [.045 * H, .028 * H, .026 * H], "head", .04 * H), ball("nose hole", p.h(.905, -.008, .098), [.022 * H, .012 * H, .016 * H], "head", .012 * H, cut=True),
                ball("socket", p.h(.345, .095, .252), [.060 * H, .046 * H, .035 * H], "head", .03 * H, np.degrees(p.nod), cut=True),
                *([] if p.fur else [Tube("dewlap", [[*p.h(.42, -.26), .06 * H, .035 * H], [*p.h(.12, -.36), .15 * H, .040 * H], [*(.62 * np.array(p.h(-.05, -.42)) + .38 * np.array([a[0], 0, a[1] - .55 * d])), .17 * H, .045 * H], [a[0] + .02 * p.T, 0, a[1] - .62 * d, .12 * H, .06 * H]], ["head", "head", "neck2", "neck1"], .08 * H)])]
        eye = (p.h(.345, .095, .200), .050 * H)
    if p.horn:
        out.append(ball("horn base", p.h(.24, .235, .115), [.075 * H, .06 * H, .055 * H], "head", .06 * H))
    return out, eye


def tail(p):
    a, d = [-.44 * p.T, p.C + .12 * p.D], p.D / 2
    L = p.tail + .06 * p.T
    drop = .42 if p.low else (.30 if p.hunter else .75)
    base = .60 if p.tail > .4 * p.T else .56
    rows, joints = [], []
    for i, t in enumerate((0, .12, .30, .55, .80, 1.)):
        z = a[1] - drop * L * t ** 1.4 + (.16 * L * t ** 3 if p.tail > .4 * p.T else 0)
        z = max(z, .05 * p.D + .01)
        r = base * d * (1 - t) ** 1.05 + .03 * d
        rows.append([a[0] - L * t * (.98 if drop < .5 else .80), 0, z, r, r * .82])
        joints.append((rows[-1][0], 0, z))
    return Tube("tail", rows, ["pelvis", "tail1", "tail2", "tail3", "tail4", "tail4"], .09 * p.D, step=.02), dict(zip(("tail1", "tail2", "tail3", "tail4"), joints[1:]))


def toes(p, name, ankle, bone, size, splay=.0, claws=False):
    """A foot on the ground: a pad and three blunt toes with nails; toes point ahead, turned out by `splay`."""
    x, y, z = ankle
    r = size
    out = [Tube(f"{name} pad", [[x - .15 * r, y, z, .62 * r, .60 * r], [x + .30 * r, y + .3 * r * splay, .52 * r, .54 * r, .74 * r], [x + .75 * r, y + .75 * r * splay, .36 * r, .36 * r, .78 * r]], bone, .35 * r, step=.01)]
    for i, a in enumerate((-.50, 0., .50)):
        c, s = np.cos(a * .8 + splay * .8), np.sin(a * .8 + splay * .8)
        far = (2.15 if claws else 1.75) + (.22 if i == 1 else 0)
        at = lambda t, h, q: [x + .30 * r + t * r * c, y + .28 * r * splay + a * .75 * r + t * r * s, h * r, q * r, q * r * 1.08]
        out.append(Tube(f"{name} toe{i}", [at(.2, .36, .32), at(far * .5, .34, .27), at(far * .78, .27, .24), at(far, .20, .17)], bone, .10 * r, step=.01))
    return out


def upright(p):
    h, lw, d, w = p.C, p.lw / 2, p.D / 2, p.W / 2
    parts, J, y = [], {}, .58 * w
    xh, xf = p.hind, p.fore
    f = .80 * lw                                                            # thickness of the bare shank
    J.update(scapula=(xf - .10 * h, .5 * w, h + .55 * d), humerus=(xf + .085 * h, y, .80 * h), radius=(xf - .055 * h, y * 1.05, .575 * h), cannon=(xf + .01 * h, y, .235 * h), hoof=(xf + .005 * h, y, .075 * h), foreTip=(xf + .11 * h, y, 0),
             femur=(xh, .5 * w, .97 * h), tibia=(xh + .115 * h, y * 1.12, .66 * h), metatarsus=(xh - .095 * h, y, .315 * h), toe=(xh - .02 * h, y, .075 * h), hindTip=(xh + .09 * h, y, 0))
    j = {k: np.array(v) for k, v in J.items()}
    n = lambda q, r, s, dx=0., dy=0., dz=0.: [q[0] + dx * h, q[1] + dy * w, q[2] + dz * h, r, s]
    deep = min(.155 * h, .50 * p.D)
    parts += [Tube("shoulder", [n(j["scapula"], .55 * deep, .30 * w), n(j["humerus"], .78 * deep, .36 * w, -.05, .05, .05), n(j["humerus"], .62 * deep, .34 * w, -.02, .08, -.04), n(j["radius"], .60 * deep, .30 * w, .01, .02, .0)], ["scapula", "scapula", "humerus", "humerus"], .11 * p.D),
              Tube("forearm", [n(j["radius"], .56 * deep, 1.12 * lw, .012, 0, .02), n(j["radius"], .45 * deep, 1.05 * lw, .02, 0, -.08), n(j["cannon"], 1.05 * f, .98 * f, 0, 0, .10), n(j["cannon"], 1.02 * f, 1.02 * f), n(j["cannon"], .82 * f, .82 * f, 0, 0, -.06), n(j["hoof"], .92 * f, .95 * f, 0, 0, .0)],
                   ["humerus", "radius", "radius", "cannon", "cannon", "hoof"], .06 * p.D),
              Tube("thigh", [n(j["femur"], 1.0 * deep, .42 * w, .0, 0, .06), n(j["femur"], 1.12 * deep, .46 * w, .03, .06, -.10), n(j["tibia"], .84 * deep, .38 * w, -.03, .02, .09), n(j["tibia"], .60 * deep, 1.25 * lw, -.015, 0, .0)], ["femur", "femur", "femur", "tibia"], .12 * p.D),
              ball("buttock", [xh - .10 * h, .42 * w, .90 * h], [.15 * h, .55 * deep, .34 * w], "femur", .10 * p.D, 78),
              Tube("gaskin", [n(j["tibia"], .60 * deep, 1.2 * lw, -.012), n(j["tibia"], .52 * deep, 1.12 * lw, -.075, 0, -.10), n(j["metatarsus"], .98 * f, .95 * f, .03, 0, .08), n(j["metatarsus"], 1.12 * f, 1.0 * f, -.005), n(j["metatarsus"], .88 * f, .84 * f, .018, 0, -.10), n(j["toe"], .95 * f, .95 * f)],
                   ["tibia", "tibia", "tibia", "metatarsus", "metatarsus", "toe"], .06 * p.D),
              ball("hock", [xh - .125 * h, y, .335 * h], [.05 * h, .45 * f, .5 * f], "metatarsus", .05 * p.D, 74)]
    parts += toes(p, "fore foot", J["hoof"], "hoof", 1.02 * f) + toes(p, "hind foot", J["toe"], "toe", .98 * f)
    if p.six:
        mid = {"mfemur": "femur", "mtibia": "tibia", "mmetatarsus": "metatarsus", "mtoe": "toe", "midTip": "hindTip"}
        back = {v: k for k, v in mid.items()}
        J.update({k: (J[v][0] - xh, J[v][1] * 1.08, J[v][2]) for k, v in mid.items()})
        for t in [t for t in parts if t.name in ("thigh", "gaskin", "hock")]:
            q = Tube(f"mid {t.name}", [[0, 0, 0, .1, .1], [1, 0, 0, .1, .1]], "x", t.k)
            q.s, q.t, q.bones = t.s.copy() * [1, 1.08, 1, .86, .92], t.t, [back[b] for b in t.bones]
            q.s[:, 0] -= xh
            parts.append(q)
        parts += toes(p, "mid foot", J["mtoe"], "mtoe", .98 * f)
    return parts, J


def sprawled(p):
    s, lw, w, d = p.leg, p.lw / 2, p.W / 2, p.D / 2
    parts, J = [], {}
    places = [("fore", p.fore, FORE[1:3] + ["hoof"], -.10), ("hind", p.hind, ["femur", "tibia", "toe"], .13)] + ([("mid", -.01 * p.T, ["mfemur", "mtibia", "mtoe"], .02)] if p.six else [])
    out = 1.16 if p.six else 1.
    for name, x, bones, bend in places:
        wide = w * (1.0 if name != "mid" else 1.16)
        hip = np.array([x, .52 * w, p.C - .10 * d])
        knee = np.array([x + bend * s * 1.6, wide + .40 * s * out, p.C - .24 * s])
        ankle = np.array([x + bend * s * .1 - .02 * s, wide + .52 * s, .155 * s])
        J.update({bones[0]: tuple(hip), bones[1]: tuple(knee), bones[2]: tuple(ankle), name + "Tip": (ankle[0] + .30 * s, ankle[1] + .10 * s, 0.)})
        big = 1.25 if name == "hind" else 1.05
        mixed = lambda a, b, t: a + (b - a) * t
        parts += [Tube(f"{name} arm", [[*(hip * [1, .6, 1]), 1.45 * big * lw, 1.4 * big * lw], [*mixed(hip, knee, .45), 1.28 * big * lw, 1.22 * big * lw], [*mixed(hip, knee, .85), 1.0 * big * lw, .98 * big * lw], [*knee, .86 * big * lw, .86 * big * lw]], [bones[0], bones[0], bones[0], bones[1]], .10 * p.D),
                  Tube(f"{name} shin", [[*knee, .84 * big * lw, .84 * big * lw], [*(mixed(knee, ankle, .30) + [-.02 * s, .01 * s, 0]), .90 * big * lw, .86 * big * lw], [*mixed(knee, ankle, .75), .62 * lw, .62 * lw], [*ankle, .60 * lw, .62 * lw]], [bones[1], bones[1], bones[1], bones[2]], .06 * p.D)]
        parts += toes(p, f"{name} foot", tuple(ankle), bones[2], .72 * lw, .42, claws=True)
    return parts, J


def relief(p):
    def f(a, v, n):
        """Folds at the joints and the neck, and rows of raised scutes along the back."""
        L = p.T
        warp = fbm(v * 5 / L, 31, 3)
        fold = -step(.10, 0., np.abs(fbm(np.c_[v[:, 0] * 16, v[:, 1] * 5, v[:, 2] * 5] / L + 1.2 * warp[:, None], 7, 3)))
        up = step(.35, .85, n[:, 2]) * (1 - a["face"]) * (1 - a["leg"])
        u, r = v[:, 0] / (.030 * L), v[:, 1] / (.034 * L)
        k = np.round(r)
        q = (u + .5 * (k % 2)) % 1 - .5
        scute = np.clip(1 - (q / .5) ** 2, 0, 1) * np.clip(1 - ((r - k) / .5) ** 2, 0, 1)
        keel = np.exp(-((r - k) / .13) ** 2) * np.clip(1 - (q / .46) ** 2, 0, 1)
        return L * (.0034 * fold * (1 - a["face"]) + .0062 * up * (scute + .8 * keel) + .0016 * fbm(v * 9 / L, 41, 3))
    return f


def painter(p):
    def paint(B, v, n, rng):
        near = B.near(v, .012)
        share = lambda *names: sum((w for k, (w, _) in near.items() if any(s in k for s in names)), np.zeros(len(v)))
        face = share("head", "jaw", "mouth", "brow", "cheek", "ridge", "nostril", "nose hole", "socket", "horn base")
        return {"face": np.clip(face, 0, 1), "leg": np.clip(share("foot", "arm", "shin", "forearm", "gaskin", "hock"), 0, 1), "dewlap": share("dewlap"), "nail": sum(w * step(2.35, 2.6, t) for k, (w, t) in near.items() if " toe" in k)}
    return paint


def coat(p):
    base, accent = linear(p.s["color"]), linear(p.s["accent"])
    grey = base.mean()
    base = (base * .62 + grey * .38) * 1.45                                          # living skin is never a pure paint
    seed = 5 if p.hunter else 9
    eye = np.array(p.h(.345, .09, .19))

    def f(a, v, n):
        L = p.T
        z = v[:, 2]
        q = v / L
        warp = np.stack([fbm(q * 5 + 7, s, 3) for s in (1, 2, 3)], 1)
        up = np.clip(.5 + .5 * n[:, 2] + .12 * warp[:, 0], 0, 1)
        back, belly = step(.60, .98, up), step(.42, .10, up) * (1 - .6 * a["leg"])
        c = _mix(base * .92, base * .42, back * .85)
        if p.hunter:                                                       # broken bands across the body, to vanish in the grass
            band = np.sin(q[:, 0] * 2 * np.pi * 9.5 + 5.5 * warp[:, 1] + 1.6 * np.abs(q[:, 1]) * 9)
            c = _mix(c, base * .16 + .004, step(.18, .62, band + .35 * fbm(q * 34, seed, 3)) * step(.22, .55, up) * .85)
            c = _mix(c, accent * .30 + base * .45, step(.62, .95, -band + .3 * fbm(q * 40, seed + 1, 3)) * step(.25, .6, up) * .40)
        else:                                                              # dark saddle breaking up into blotches, pale flecks
            blot = fbm(q * 9 + .5 * warp, seed, 4)
            c = _mix(c, base * .22, step(.02, .22, blot) * step(.35, .75, up) * .75)
            c = _mix(c, accent * .26 + base * .60, step(.26, .40, fbm(q * 26 + warp, seed + 3, 3)) * step(.2, .5, up) * .45)
        pale = accent * .28 + np.array([.36, .31, .22]) * .55
        c = _mix(c, pale, belly * .80)
        c = _mix(c, accent * np.array([.62, .50, .42]), np.clip(a["dewlap"], 0, 1) * .55)
        c = _mix(c, base * .30, a["leg"] * step(.5, .12, z / p.C) * .6)
        c = _mix(c, np.array([.045, .036, .028]), a["nail"])
        c = _mix(c, base * .18, step(.13 * p.head, .07 * p.head, np.linalg.norm(np.c_[v[:, 0], np.abs(v[:, 1]), z] - eye, axis=1)) * .8)
        dirt = step(.35, .02, z / p.C) * np.clip(.55 + .6 * fbm(q * 7, 77, 3), 0, 1)
        c = _mix(c, p.soil, dirt * .55)
        c = c * (1 + .16 * fbm(q * 70, 21, 2) + .10 * fbm(q * 22, 23, 3))[:, None]
        return np.clip(c, .004, .9), np.clip(.62 + .14 * belly + .2 * dirt + .08 * fbm(q * 12, 5, 2), .4, 1)
    return f


def pelt(p):
    """Fur: bars and a dark back on a hunter, pale spots along the flank of a grazer, a light belly and dark stockings."""
    base, accent = linear(p.s["color"]), linear(p.s["accent"])
    grey = base.mean()
    base = (base * .72 + grey * .28) * .80
    pale = accent * .45 + np.array([.42, .38, .31]) * .55
    eye = np.array(p.h(.345, .09, .19))

    def f(a, v, n):
        q, z = v / p.T, v[:, 2]
        up = np.clip(.5 + .5 * n[:, 2] + .10 * fbm(q * 6, 3), 0, 1)
        back = step(.55, .95, up) * (1 - a["leg"])
        c = _mix(base, base * .45, back * (.75 if p.hunter else .5))
        if p.hunter:
            bar = np.sin(q[:, 0] * 2 * np.pi * 11 + 2.2 * fbm(q * 7, 8) + 1.5 * z / p.C)
            c = _mix(c, base * .14 + .004, step(.25, .60, bar + .3 * fbm(q * 40, 5)) * step(.30, .55, up) * (1 - a["face"]) * .85)
        else:
            cell = np.sin(q[:, 0] * 2 * np.pi * 9 + 1.2 * fbm(q * 5, 4)) * np.sin(z / p.T * 2 * np.pi * 9 + 1.2 * fbm(q * 5, 14))
            c = _mix(c, pale, step(.42, .62, cell) * step(.90, .70, up) * step(.38, .55, up) * (1 - a["leg"]) * (1 - a["face"]) * .8)
            c = _mix(c, base * .12 + .004, step(.022, .010, np.abs(q[:, 1])) * step(.75, .95, up) * (1 - a["face"]))
        c = _mix(c, pale, step(.40, .12, up) * (1 - a["leg"]) * .85)
        c = _mix(c, base * .22 + .004, a["leg"] * step(.42, .20, z / p.C) * .85)
        c = _mix(c, pale, a["face"] * step(-.02 * p.head, -.14 * p.head, (v - np.array(p.h(.5, 0))) @ np.array([-np.sin(p.nod), 0, np.cos(p.nod)])) * .8)
        nose = np.linalg.norm(np.c_[v[:, 0], np.abs(v[:, 1]), z] - np.array(p.h(1., -.05 if p.hunter else -.10, .02)), axis=1) / p.head
        c = _mix(c, np.array([.030, .024, .021]), step(.16, .10, nose))
        c = _mix(c, np.array([.040, .032, .026]), a["nail"])
        c = _mix(c, base * .12, step(.12 * p.head, .07 * p.head, np.linalg.norm(np.c_[v[:, 0], np.abs(v[:, 1]), z] - eye, axis=1)) * .8)
        c = c * (1 + .18 * fbm(q * np.array([40, 90, 90]), 21, 2) + .10 * fbm(q * 9, 23, 3))[:, None]
        return np.clip(c, .004, .9), np.clip(.84 + .05 * fbm(q * 12, 5, 2), .4, 1)
    return f


def down(p):
    return lambda a, v, n: p.T * (.0035 * fbm(v * 9 / p.T, 41, 3) + .0022 * fbm(v / p.T * [16, 34, 34], 31, 2)) * (1 - .7 * a["face"])


def tufts(p, parts):
    """The long hair of a furred body: a mane down the neck of a grazer, a ruff round the neck of a hunter, a brush at the end of the tail."""
    base = linear(p.s["color"]) * .8
    dark = base * .16 + .005

    def f(rng):
        body, L, out = parts(), p.T, []
        a, b = p.root, p.poll

        def grow(count, low, high, length, wide, colour, way, keep):
            q = np.zeros((0, 3))
            for _ in range(300):
                if len(q) >= count:
                    break
                t = rng.uniform(low, high, (30000, 3))
                t = t[np.abs(field(body, t)) < .012 * L]
                q = np.concatenate([q, t[keep(t)]])
            q = settle(body, q[:count])
            d = field(body, q)
            g = unit(np.stack([field(body, q + np.eye(3)[i] * .003 * L) - d for i in range(3)], 1))
            c = np.asarray(colour) * rng.uniform(.65, 1.35, (len(q), 1))
            out.append((*hair(q - g * .004 * L, unit(g * .5 + np.asarray(way)), np.full(len(q), length), wide, c, rng, droop=.35, spread=.2), np.repeat(q, 8, 0)))
        lo, hi = np.minimum(a, b), np.maximum(a, b)
        along = lambda q: ((q[:, 0] - a[0]) * (b[0] - a[0]) + (q[:, 2] - a[1]) * (b[1] - a[1])) / np.sum((b - a) ** 2)
        over = lambda q: ((q[:, 2] - a[1]) * (b[0] - a[0]) - (q[:, 0] - a[0]) * (b[1] - a[1])) / np.linalg.norm(b - a)
        box = ([lo[0] - .2 * L, -.3 * L, lo[1] - .35 * L], [hi[0] + .1 * L, .3 * L, hi[1] + .35 * L])
        if p.hunter:
            grow(900, *box, .085 * L, .010 * L, _mix(base, np.array([.40, .35, .28]), .35), (-.9, 0, -.5), lambda q: (along(q) > -.1) & (along(q) < .85))
        else:
            grow(700, *box, .10 * L, .010 * L, dark, (-.5, 0, .35), lambda q: (np.abs(q[:, 1]) < .030 * L) & (over(q) > 0) & (along(q) > -.15) & (along(q) < 1.05))
        end = np.array(tail(p)[1]["tail4"])
        r = end + rng.normal(0, .010 * L, (180, 3)) + np.outer(rng.uniform(-.05, .05, 180) * L, [-1, 0, 0])
        out.append((*hair(r, np.tile([-.9, 0, -.45], (180, 1)), np.full(180, .11 * L), .010 * L, dark * rng.uniform(.6, 1.8, (180, 1)), rng, spread=.2), {"tail4": 1.}))
        return out
    return f


def ears(p, low):
    H = p.head
    nu, nv = (10, 7) if low else (64, 46)
    root = np.array(p.h(.10, .20, .155))
    v, f, uv = ear(root, [-.35, .50, .85], [.75, .60, .05], (.30 if p.hunter else .46) * H, .115 * H, nu=nu, nv=nv, tip=.65 if p.hunter else .8)
    base = linear(p.s["color"]) * .75
    c = _mix(np.where(uv[:, 2:] > 0, np.array([.36, .26, .21]), base), base * .2, step(.70, .95, uv[:, 0]))
    return _both(v, f, c, np.full(len(v), .85), {"ear": np.ones(len(v))})


def sheets(p):
    def f(low):
        """Horns: curved cones with growth rings."""
        if p.fur and not p.horn:
            return ears(p, low)
        if not p.horn:
            return []
        H, L = p.head, p.horn
        a = np.array(p.h(.235, .24, .115))
        back = np.array([-.62, .30, .72]) if not p.low else np.array([-.70, .42, .58])
        rows = []
        for t in np.linspace(0, 1, 7):
            q = a + back / np.linalg.norm(back) * L * t + np.array([.30, .10, .16]) * L * t ** 2.4
            rows.append([*q, max(.075 * H * (1 - t) ** .8 + .006 * H, .002)])
        v, f, t = tube_mesh(rows, 9 if low else 44, L / 9 if low else L / 160)
        if not low:                                                        # rings, stronger near the base
            s = np.sin(t * 2 * np.pi * 13 + 1.5 * fbm(v * 20, 3)) * step(.85, .1, t)
            mid = np.stack([np.interp(t, np.linspace(0, 1, 7), np.array(rows)[:, k]) for k in range(3)], 1)
            v = v + (v - mid) * (.055 * s)[:, None]
        c = _mix(np.array([.13, .095, .065]), np.array([.40, .33, .23]), step(.15, .55, t) * step(1.15, .75, t))
        c = c * (1 + .25 * fbm(v * 60, 4, 2))[:, None]
        return _both(v, f, c, np.full(len(v), .5), {"head": np.ones(len(v))}) + (ears(p, low) if p.fur else [])
    return f


def kind(species, gravity, soil):
    p = Plan(species, gravity)
    p.soil = np.array(soil)
    fronts, eye = front(p)
    rump, tails = tail(p)
    limbs, joints = (sprawled if p.low else upright)(p)
    a, b = p.root, p.poll
    joints.update(tails)
    joints.update(pelvis=(p.hind, 0, p.C + .1 * p.D), spine=(-.08 * p.T, 0, p.C + .1 * p.D), chest=(.18 * p.T, 0, p.C + .1 * p.D), neck1=(a[0] - .04 * p.T, 0, a[1]),
                  neck2=(a[0] + (b[0] - a[0]) * .40, 0, a[1] + (b[1] - a[1]) * .40), neck3=(a[0] + (b[0] - a[0]) * .75, 0, a[1] + (b[1] - a[1]) * .75), head=(b[0], 0, b[1]))
    scale = p.T
    parts = lambda: [trunk(p), *fronts, rump, *limbs]
    if p.fur:
        joints["ear"] = tuple(p.h(.10, .20, .155))
    k = {"parts": parts, "paint": painter(p), "coat": pelt(p) if p.fur else coat(p), "relief": down(p) if p.fur else relief(p), "sheets": sheets(p), "hairs": tufts(p, parts) if p.fur else lambda rng: [],
         "bump": _bump(190 / scale, .0022 * scale, False) if p.fur else _bump(150 / scale, .0016 * scale, True),
         "cell": .0062 * scale, "cage": .0125 * scale, "soft": .022 * scale, "eyes": [eye], "eye": (.030, .012, .003), "joints": joints, "seed": 7, "tone": 1. if p.fur else .5,
         "facts": {"kg": round(species["massMg"] / 1e6, 1), "id": species["id"]}}
    if p.low:
        v = np.sqrt(.075 * p.g * p.C)
        stride = .98 * p.leg
        six = p.six
        k["limbs"] = [("chest", ["humerus", "radius", "hoof"]), ("pelvis", ["femur", "tibia", "toe"])] + ([("spine", ["mfemur", "mtibia", "mtoe"])] if six else [])
        k["gait"] = {"stride": stride, "period": stride / v, "duty": dict.fromkeys(("fore", "mid", "hind"), .60 if six else .66), "phase": {"hind": 0., "mid": .36, "fore": .70} if six else {"hind": 0., "fore": .40},
                     "lift": .16 * p.leg, "roll": 34, "sink": .02 * p.leg, "bob": .012 * p.leg,
                     "swing": {"pelvis": (5, 0, 0), "spine": (-5, .2, 0), "chest": (-5, .4, 0), "neck1": (3, .2, .8), "neck2": (2, .1, .6), "neck3": (1.5, 0, .5), "head": (1.5, 0, .8), "tail1": (-9, .1, 0), "tail2": (-9, -.7, 0), "tail3": (-10, -1.5, 0), "tail4": (-10, -2.3, 0)}}
        if six:
            k["gait"]["swing"].update(pelvis=(3, 0, 0), spine=(-3, .2, 0), chest=(-3, .4, 0))
    else:
        v = np.sqrt(.11 * p.g * p.C)
        stride = (.92 if p.six else 1.10) * p.C
        k["limbs"] = [("chest", FORE), ("pelvis", HIND)] + ([("spine", MID)] if p.six else [])
        k["gait"] = {"stride": stride, "period": stride / v, "duty": dict.fromkeys(("fore", "mid", "hind"), .62), "phase": {"hind": 0., "mid": .33, "fore": .66} if p.six else {"hind": 0., "fore": .24}, "lift": .085 * p.C, "roll": 34,
                     "flex": {"fore": 46, "hind": 26, "mid": 26}, "blade": 9, "sink": .035 * p.C, "bob": .008 * p.C, "nod": 2.2,
                     "sway": {"tail1": (1.5, 5, 1, 0), "tail2": (1.5, 6, 1, -.6), "tail3": (2, 7, 1, -1.2), "tail4": (2, 8, 1, -1.8)}}
    return k


SOIL = {"planet-of-an-f-star-hypothetical": (.20, .12, .07), "kepler-452b": (.17, .15, .09), "super-earth-of-a-k-star-hypothetical": (.16, .12, .08)}


# Beside the two largest of a planet: name -> species of its atlas. Every one has a land of its own there, so they stand apart in the scene too.
MORE = {
    "kepler-452b": {"horned": "a.grazer.endo-ectotherm-scales-2-0.savanna-tropical-s", "browser": "a.grazer.endo-endotherm-fur-2-0.broadleaf-forest-temperate-s", "prowler": "a.predator.endo-endotherm-fur-2-0.broadleaf-forest-temperate-s"},
    "planet-of-an-f-star-hypothetical": {"browser": "a.grazer.endo-endotherm-fur-2-0.broadleaf-forest-temperate-n", "woolly": "a.grazer.endo-endotherm-fur-2-0.tundra-polar-n", "prowler": "a.predator.endo-endotherm-fur-2-0.grassland-temperate-n"},
    "super-earth-of-a-k-star-hypothetical": {"horned": "a.grazer.endo-ectotherm-scales-2-0.savanna-tropical-s", "browser": "a.grazer.endo-endotherm-fur-2-0.broadleaf-forest-temperate-s", "prowler": "a.predator.endo-endotherm-fur-2-0.grassland-temperate-n"},
}


def kin(atlas):
    """The largest scaled grazer and predator of the planets of the walk and the kinds of MORE: {planet.name: kind}."""
    out = {}
    for slug, soil in SOIL.items():
        data = json.loads((atlas / slug / "atlas.json").read_text(encoding="utf-8"))
        gravity = data["environment"]["gravityMilliG"] / 1000
        for niche in ("grazer", "predator"):
            best = [s for s in data["species"] if s["group"] == niche and s["cover"] == "scales" and s["legPairs"] >= 2]
            if best:
                out[f"{slug}.{niche}"] = kind(max(best, key=lambda s: s["massMg"]), gravity, soil)
        of = {s["id"]: s for s in data["species"]}
        out.update({f"{slug}.{name}": kind(of[who], gravity, soil) for name, who in MORE.get(slug, {}).items()})
    return out

