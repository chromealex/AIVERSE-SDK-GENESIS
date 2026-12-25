"""Animals of the Earth's past for the world viewer (examples/world/bygone.json), sculpted and rigged by beasts.py.

    python3 tools/blender/dinos.py OUT [--only tyrannosaurus] [--size 2048]
    node tools/world/herd.mjs --apart examples/world/bygone OUT/*.glb

What bones and skin say is followed: proportions, posture, feet, horns, the kind of scales. What nobody knows is drawn and must be
called so by the page: colours, folds, most of the soft parts, behaviour. Sources by species: docs/bygone.md.
Metres, side view, nose to +x, the left side is +y.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import Tube, ball, fbm, make, sheet, spline, step, unit  # noqa: E402
from beast_kinds import _mix  # noqa: E402
from dinos_kit import BIPED, HEAD, QUAD, C, both, claw_sheets, claws, eye_skin, folds, hide, horn, horn_look, lids, off, one, pupils, scales, seat, studs, tail_sway, toes  # noqa: E402
import dinos_early  # noqa: E402
import dinos_first  # noqa: E402

# ---- Tyrannosaurus rex --------------------------------------------------------------------------------
# 12 m, hip 3.1 m (van Bijlert et al. 2021); lips over the teeth (Cullen et al. 2023); small scales (Bell et al. 2017).

REX_EYE, REX_TOES, REX_BALL = (3.965, .262, 4.525), ((20, .92), (0, 1.08), (-20, .88)), (.10, .48, .26)
REX_MOUTH = [[3.72, .34, 4.13], [3.95, .315, 4.09], [4.20, .225, 4.065], [4.46, .180, 4.04], [4.70, .145, 4.02], [4.84, .10, 4.02], [4.91, .04, 4.03], [4.92, 0, 4.03]]


def rex():
    return [
        Tube("trunk", [[-1.25, 0, 3.22, .56, .40], [-.70, 0, 3.16, .76, .54], [0, 0, 3.10, .88, .66], [.70, 0, 3.00, 1.00, .78], [1.35, 0, 3.02, .97, .78], [1.95, 0, 3.20, .80, .62], [2.40, 0, 3.45, .60, .45]],
             ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest", "neck1"], .14, egg=.10),
        ball("ilium", [.02, .20, 3.72], [.72, .24, .17], "pelvis", .22, 2),
        ball("belly", [.55, 0, 2.42], [.62, .22, .34], "spine", .30, 8),
        ball("keel", [1.55, 0, 2.52], [.42, .20, .30], "chest", .26, 22),
        Tube("neck", [[1.85, 0, 3.36, .74, .52], [2.40, 0, 3.74, .58, .42], [2.80, 0, 4.06, .50, .37], [3.16, 0, 4.30, .44, .35], [3.50, 0, 4.42, .36, .33]], ["chest", "neck1", "neck2", "neck3", HEAD], .16, egg=.08),
        Tube("skull", [[3.44, 0, 4.42, .32, .36], [3.66, 0, 4.45, .37, .415], [3.90, 0, 4.42, .345, .345], [4.16, 0, 4.345, .305, .225], [4.46, 0, 4.29, .275, .185], [4.72, 0, 4.235, .225, .160], [4.88, 0, 4.185, .145, .115], [4.94, 0, 4.16, .06, .07]], HEAD, .07, egg=.05, step=.04),
        Tube("snout roof", [[4.05, 0, 4.585, .055, .10], [4.35, 0, 4.535, .065, .085], [4.62, 0, 4.465, .055, .075]], HEAD, .06, step=.04),
        Tube("jaw", [[3.50, 0, 4.07, .24, .335], [3.85, 0, 3.965, .205, .285], [4.22, 0, 3.915, .165, .195], [4.54, 0, 3.90, .140, .150], [4.76, 0, 3.93, .105, .115], [4.86, 0, 3.96, .055, .06]], HEAD, .025, step=.04),
        ball("jowl", [3.64, .30, 4.24], [.21, .24, .10], HEAD, .08, -24),
        ball("temple", [3.70, .20, 4.70], [.17, .10, .13], HEAD, .08, 4),
        ball("cheekbone", [3.93, .305, 4.27], [.15, .055, .04], HEAD, .05, -14),
        ball("brow", [3.93, .235, 4.665], [.115, .060, .065], HEAD, .035, -8),
        ball("lacrimal", [4.10, .165, 4.625], [.085, .055, .050], HEAD, .035, -14),
        ball("socket", [4.09, .245, 4.46], [.10, .085, .030], HEAD, .05, -12, cut=True),
        ball("window", [4.34, .215, 4.36], [.19, .095, .022], HEAD, .05, -10, cut=True),
        ball("nostril", [4.79, .115, 4.30], [.036, .020, .028], HEAD, .02, -35, cut=True),
        Tube("arm", [[1.98, .44, 2.92, .24, .12], [1.98, .52, 2.62, .15, .11], [1.93, .54, 2.42, .10, .085], [2.08, .53, 2.32, .078, .068], [2.24, .51, 2.24, .055, .050], [2.31, .50, 2.20, .050, .045]], ["chest", "arm1", "arm1", "arm2", "arm2", "hand"], .08),
        Tube("finger", [[2.29, .485, 2.20, .032, .028], [2.38, .475, 2.15, .026, .024], [2.44, .47, 2.09, .020, .018]], "hand", .02, step=.02),
        Tube("finger2", [[2.29, .525, 2.19, .030, .027], [2.36, .53, 2.12, .025, .023], [2.40, .53, 2.06, .018, .017]], "hand", .02, step=.02),
        Tube("thigh", [[-.10, .36, 3.24, .74, .27], [.10, .52, 2.76, .68, .33], [.36, .57, 2.28, .49, .29], [.50, .55, 1.96, .345, .225]], ["femur", "femur", "femur", "tibia"], .10),
        Tube("shank", [[.50, .55, 2.00, .32, .215], [.30, .55, 1.72, .345, .220], [.06, .53, 1.38, .25, .175], [-.14, .51, 1.10, .165, .135], [-.215, .50, .92, .155, .135], [-.13, .495, .72, .125, .125], [-.01, .485, .50, .125, .135], [.09, .48, .30, .145, .175]],
             ["tibia", "tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "metatarsus", "toe"], .08),
        ball("pad", [.02, .48, .13], [.20, .115, .17], "toe", .08, 0),
        *toes("toe", REX_BALL, "toe", REX_TOES, .66, .118, .05),
        Tube("tail", [[-.80, 0, 3.16, .74, .52], [-1.50, 0, 3.24, .60, .47], [-2.40, 0, 3.32, .455, .36], [-3.50, 0, 3.38, .31, .235], [-4.80, 0, 3.40, .185, .135], [-6.0, 0, 3.36, .095, .070], [-7.05, 0, 3.30, .030, .026]],
             ["pelvis", "tail1", "tail1", "tail2", "tail3", "tail4", "tail4"], .16),
    ]


def rex_paint(B, v, n, rng):
    near = B.near(v)
    return {"head": sum(near[k][0] for k in ("skull", "jaw", "snout roof", "brow", "lacrimal", "temple", "jowl", "cheekbone", "socket", "window", "nostril")), "neck": near["neck"][0], "mouth": off(v, REX_MOUTH)[0]}


def _rex_marks(v, n, lit):
    x = v[:, 0]
    w = fbm(v * [1.1, 1.1, .8], 41, 3)
    band = np.sin(x * 2 * np.pi / .92 + 3.2 * w + 1.1 * (v[:, 2] - 3.2)) + .35 * fbm(v * 3.4, 47)
    return step(.35, .95, band) * step(.40, .62, lit) * .72 * step(4.0, 3.1, x), C(.034, .026, .020)


REX_HIDE = hide(C(.085, .052, .028), C(.205, .125, .062), C(.42, .31, .19), 5, 4.1, 2.0, _rex_marks)


def rex_coat(a, v, n):
    c = REX_HIDE(v, n)
    y, z = np.abs(v[:, 1]), v[:, 2]
    face = step(.3, .7, a["head"])
    c = _mix(c, C(.105, .070, .045), face * step(4.15, 4.40, z) * .65)
    c = _mix(c, C(.33, .25, .175), face * step(4.12, 3.95, z) * .6)
    c = _mix(c, C(.25, .060, .030), step(.13, .03, np.linalg.norm(np.c_[v[:, 0], y, z] - C(3.97, .23, 4.63), axis=1)) * .55)      # the brow, for its own kind to look at: a guess
    c = _mix(c, C(.055, .022, .018), np.maximum(step(.030, .010, a["mouth"]), step(.11, .07, a["mouth"]) * step(.55, .85, np.abs(n[:, 2]))) * .92)
    c, _ = eye_skin(v, c, REX_EYE, .046)
    d = np.linalg.norm(np.c_[v[:, 0], y, z] - C(4.79, .115, 4.30), axis=1)
    c = _mix(c, C(.02, .016, .014), step(.034, .018, d))
    return c, .72 - .10 * face + .08 * fbm(v * 9, 12, 2)


def rex_relief(a, v, n):
    face = step(.3, .7, a["head"])
    body = folds(v, n, 71, .012, 1.1) * (1 - .75 * face)
    ribs = .007 * np.sin(v[:, 0] * 2 * np.pi / .21 + 1.2 * v[:, 2]) * step(.5, .8, v[:, 0]) * step(2.1, 1.6, v[:, 0]) * step(3.7, 3.4, v[:, 2]) * step(2.4, 2.7, v[:, 2])
    rough = studs(v, 9, .055, .024, .0060, face * step(4.18, 4.32, v[:, 2]))[0]
    lip = -.018 * step(.028, .004, a["mouth"]) + .008 * step(.02, .05, a["mouth"]) * step(.10, .06, a["mouth"]) * face
    back = studs(v, 21, .34, .040, .006, step(.55, .9, n[:, 2]) * (1 - face) * step(2.6, 3.0, v[:, 2]))[0]
    rings = .008 * np.sin(v[:, 0] * 2 * np.pi / .16 + 2.5 * fbm(v * 2, 33)) * step(.4, .8, a["neck"])
    return body + ribs + rough + lip + back + rings + lids(v, REX_EYE, .043)


def rex_sheets(low):
    sets = claws(REX_BALL, "toe", REX_TOES, .66, .118, .20)
    sets += [([[2.425, .47, 2.105, .019], [2.47, .465, 2.06, .016], [2.485, .463, 2.01, .009], [2.475, .462, 1.975, .002]], "hand"), ([[2.385, .53, 2.075, .018], [2.42, .53, 2.03, .014], [2.43, .53, 1.985, .008], [2.42, .53, 1.955, .002]], "hand"),
             ([[-.06, .36, .30, .035], [-.02, .33, .20, .030], [.02, .32, .13, .018], [.05, .32, .08, .003]], "toe")]
    out = claw_sheets(low, sets)
    # tips of the upper teeth under the lip
    line, _ = spline(np.array(REX_MOUTH), .01)
    for i, at in enumerate(np.linspace(.38, .96, 13)):
        p = line[int(at * (len(line) - 1))]
        L = (.055 + .045 * np.sin(np.pi * np.clip((at - .30) / .70, 0, 1))) * (.80, .52, .88, .66)[i % 4]
        w = .013 + .10 * L
        for up in (1, -1):
            if up < 0:
                if at < .7 or i % 2:
                    continue
                L, w, p = L * .55, w * .8, line[int(min(at + .018, .985) * (len(line) - 1))]
            z0 = p[2] + up * (.030 + .035 * at)
            v, f, t = horn([[p[0], p[1] * .93, z0 + up * .02, w], [p[0], p[1] * .94, z0 - up * L * .5, w * .8], [p[0] - .012, p[1] * .93, z0 - up * L, .002]], low, 12, .008)
            out += both(v, f, _mix(C(.30, .21, .12), C(.56, .47, .33), step(.2, .7, t)), np.full(len(v), .35), one(v, HEAD))
    return out


# ---- Triceratops horridus -----------------------------------------------------------------------------
# 8-9 m, about 3 m tall, skull to 2.5 m, large polygonal scales with low cones among them; forelegs slightly bent outwards.

TRI_EYE, TRI_FORE, TRI_HIND = (3.17, .325, 2.075), (1.60, .74, .24), (-.47, .66, .26)
TRI_FT, TRI_HT = ((42, .72), (12, .95), (-16, .95), (-46, .70)), ((30, .86), (8, 1.), (-14, 1.), (-36, .84))
TRI_MOUTH = [[3.05, .30, 1.68], [3.30, .265, 1.60], [3.60, .195, 1.47], [3.85, .125, 1.335], [4.05, .06, 1.235], [4.15, 0, 1.19]]


def tri():
    return [
        Tube("trunk", [[-1.40, 0, 2.12, .40, .34], [-1.02, 0, 2.10, .68, .58], [-.42, 0, 2.04, .84, .84], [.30, 0, 1.96, .91, 1.0], [1.00, 0, 1.90, .90, .96], [1.60, 0, 1.88, .82, .78], [2.05, 0, 1.92, .64, .58]],
             ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest", "chest"], .16, egg=.10),
        ball("hips", [-.62, .24, 2.72], [.60, .15, .28], "pelvis", .22, 4),
        ball("withers", [1.10, 0, 2.66], [.60, .16, .24], "chest", .26, -10),
        Tube("neck", [[1.70, 0, 1.96, .72, .66], [2.05, 0, 2.02, .66, .60], [2.35, 0, 2.06, .58, .54], [2.60, 0, 2.08, .52, .50], [2.80, 0, 2.08, .46, .46]], ["chest", "neck1", "neck2", "neck3", HEAD], .16),
        Tube("skull", [[2.62, 0, 2.14, .40, .44], [2.90, 0, 2.10, .42, .43], [3.20, 0, 1.96, .375, .325], [3.50, 0, 1.79, .33, .235], [3.78, 0, 1.62, .275, .165], [3.98, 0, 1.48, .215, .105], [4.12, 0, 1.33, .145, .068], [4.17, 0, 1.22, .07, .040]], HEAD, .08, step=.04),
        Tube("jaw", [[2.72, 0, 1.70, .26, .30], [3.05, 0, 1.55, .215, .255], [3.40, 0, 1.40, .175, .185], [3.70, 0, 1.27, .135, .125], [3.92, 0, 1.19, .09, .075], [4.02, 0, 1.20, .04, .035]], HEAD, .04, step=.04),
        ball("cheek", [3.02, .32, 1.77], [.24, .15, .11], HEAD, .12, -26),
        ball("jugal", [2.90, .44, 1.70], [.17, .09, .055], HEAD, .08, -78),
        ball("brow", [3.12, .285, 2.20], [.13, .07, .085], HEAD, .07, 18),
        ball("nose", [3.72, 0, 1.88], [.15, .07, .065], HEAD, .10, -36),
        ball("nostril", [3.86, .125, 1.66], [.085, .060, .035], HEAD, .035, -40, cut=True),
        Tube("shoulder", [[1.20, .52, 2.36, .30, .13], [1.45, .70, 1.96, .40, .20], [1.55, .82, 1.62, .33, .225], [1.36, .87, 1.28, .245, .195]], ["scapula", "scapula", "humerus", "humerus"], .16),
        Tube("forearm", [[1.35, .87, 1.32, .235, .185], [1.36, .86, 1.10, .195, .160], [1.45, .81, .84, .155, .135], [1.52, .77, .58, .135, .125], [1.555, .75, .40, .140, .140], [1.59, .74, .24, .165, .175], [1.60, .74, .13, .175, .195]],
             ["humerus", "radius", "radius", "cannon", "cannon", "hoof", "hoof"], .07),
        *toes("finger", TRI_FORE, "hoof", TRI_FT, .30, .078, .05),
        Tube("thigh", [[-.72, .46, 2.20, .56, .30], [-.55, .64, 1.78, .52, .30], [-.32, .69, 1.42, .39, .245], [-.26, .70, 1.18, .30, .205]], ["femur", "femur", "femur", "tibia"], .11),
        Tube("shank", [[-.25, .70, 1.22, .285, .205], [-.38, .69, .96, .255, .195], [-.52, .67, .70, .185, .160], [-.565, .66, .52, .165, .155], [-.53, .66, .36, .165, .165], [-.48, .66, .22, .195, .205], [-.46, .66, .12, .205, .220]],
             ["tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "toe", "toe"], .08),
        *toes("toe", TRI_HIND, "toe", TRI_HT, .36, .092, .06),
        Tube("tail", [[-1.05, 0, 2.18, .58, .48], [-1.65, 0, 2.06, .42, .36], [-2.25, 0, 1.84, .30, .25], [-2.85, 0, 1.58, .20, .165], [-3.40, 0, 1.36, .115, .10], [-3.95, 0, 1.22, .035, .035]], ["pelvis", "tail1", "tail2", "tail3", "tail4", "tail4"], .14),
    ]


def tri_paint(B, v, n, rng):
    near = B.near(v)
    return {"head": sum(near[k][0] for k in ("skull", "jaw", "cheek", "jugal", "brow", "nose", "nostril")), "mouth": off(v, TRI_MOUTH)[0]}


def _tri_marks(v, n, lit):
    q = fbm(v * [1.5, 1.5, 1.0], 61, 3) + .35 * fbm(v * 4.5, 63, 2)
    return step(.10, .34, q) * step(.30, .55, lit) * .55, C(.055, .046, .034)


TRI_HIDE = hide(C(.098, .082, .046), C(.200, .150, .080), C(.40, .31, .195), 15, 2.9, 1.15, _tri_marks)


def tri_beak(v):
    """Share of the horny beak: its edge runs up from the corner of the bill."""
    x, z = v[:, 0], v[:, 2]
    return step(3.86, 3.90, x - .35 * (z - 1.4) + .012 * fbm(v * 14, 6, 2))


def tri_coat(a, v, n):
    c = TRI_HIDE(v, n)
    face = step(.35, .7, a["head"])
    c = _mix(c, C(.155, .112, .072), face * .5)
    c, _ = eye_skin(v, c, TRI_EYE, .042, wide=2.4)
    c = _mix(c, C(.045, .034, .028), step(.022, .006, a["mouth"]) * .85 * step(4.0, 3.8, v[:, 0]))
    beak = tri_beak(v) * face
    c = _mix(c, _mix(C(.075, .058, .042), C(.19, .15, .10), step(-.5, .6, fbm(v * [22, 22, 5], 8, 3))), beak)
    return c, .74 - .26 * beak


def tri_relief(a, v, n):
    face = step(.35, .7, a["head"])
    r = folds(v, n, 81, .016, 1.2) * (1 - .7 * face)
    r = r + studs(v, 5, .24, .058, .020, (1 - face) * step(.8, 1.25, v[:, 2]) * (.35 + .65 * step(-.2, .5, n[:, 2])))[0]
    r = r + studs(v, 6, .085, .040, .0075, face * (1 - tri_beak(v)))[0]
    return r - .018 * step(.026, .004, a["mouth"]) + .012 * tri_beak(v) * face + lids(v, TRI_EYE, .040)


def tri_frill(low):
    nu, nv = (13, 40) if low else (230, 560)
    u, v = np.meshgrid(np.linspace(0, 1, nu), np.linspace(-1, 1, nv), indexing="ij")
    a = v * np.radians(101)
    scallop = np.abs(np.sin(v * np.pi * 9.5)) ** .7                                      # the bones that edge the frill
    R = .30 + (1.04 + .13 * np.cos(a * .8)) * u + (.045 * scallop - .02) * step(.90, .99, u)
    # the plane of the frill leans back; its middle is a saddle, its sides come forward
    up, side = C(-.70, 0, .714), C(0, 1., 0)
    front = C(.714, 0, .70)
    P = C(2.86, 0, 2.10) + (R * np.cos(a))[..., None] * up + (R * np.sin(a) * .93)[..., None] * side
    P = P + (.20 * (1 - np.cos(a)) * u + .10 * u ** 2 * np.cos(a) - .12 * np.sin(np.pi * u) * np.cos(a) ** 2)[..., None] * front
    q = P.reshape(-1, 3)
    lump = (.010 * fbm(q * 5, 91, 3) + (0 if low else 1) * studs(q, 17, .105, .046, .010)[0]).reshape(nu, nv)
    veins = -.005 * step(.07, 0., np.abs(fbm(np.c_[(a * 4).ravel(), (u * 1.6).ravel(), 0 * u.ravel()], 97, 3))).reshape(nu, nv)
    P = P + (lump + veins)[..., None] * front
    w, f, uv = sheet(P, np.broadcast_to(.15 * (1 - u) ** 1.6 + .042 + .030 * step(.86, .95, u) * (.4 + .6 * scallop), (nu, nv)) * (1 - .82 * step(.975, 1., u)))
    x, y = uv[:, 0], np.abs(uv[:, 1])
    front_ = uv[:, 2] > 0
    if np.mean((np.cross(P[1:, 1:] - P[:-1, :-1], P[1:, :-1] - P[:-1, 1:]) @ front)) > 0:
        front_ = ~front_
    base = _mix(C(.150, .112, .074), C(.205, .160, .110), step(-.5, .6, fbm(w * 6, 23, 3)))
    # The pattern of the frill is a guess: horns and frills were for show and for fights.
    ring = step(.50, .58, x + .05 * fbm(w * 4, 25)) * step(.82, .74, x + .04 * fbm(w * 5, 26)) * step(.06, .16, np.abs(((y * 3.1 + .2) % 1) - .5) + .1)
    c = _mix(base, C(.055, .036, .026), ring * .75 * front_)
    c = _mix(c, C(.27, .115, .050), step(-.1, .5, fbm(w * 5, 29, 3)) * step(.45, .62, x) * step(.92, .80, x) * .55 * front_)
    c = _mix(c, C(.26, .215, .155), step(.90, .96, x) * .7)
    return w, f, np.clip(c * (1 + .18 * fbm(w * 24, 27, 3))[:, None], .004, .9), np.full(len(w), .72), one(w, HEAD)


def tri_sheets(low):
    out = [tri_frill(low)]
    v, f, t = horn([[3.05, .25, 2.12, .135], [3.16, .29, 2.33, .118], [3.33, .345, 2.56, .098], [3.56, .40, 2.75, .074], [3.82, .425, 2.88, .045], [4.05, .42, 2.95, .007]], low)
    out += both(v, f, *horn_look(v, t), one(v, HEAD))
    v, f, t = horn([[3.70, 0, 1.84, .100], [3.80, 0, 1.98, .078], [3.90, 0, 2.10, .050], [3.97, 0, 2.21, .007]], low)
    out.append((v, f, *horn_look(v, t), one(v, HEAD)))
    v, f, t = horn([[2.89, .455, 1.60, .055], [2.88, .485, 1.52, .040], [2.87, .505, 1.46, .006]], low)
    out += both(v, f, *horn_look(v, t), one(v, HEAD))
    sets = [([[*n[0][:3], n[0][3] * 1.25], [*n[1][:3], n[1][3] * 1.35], [*n[2][:3], n[2][3] * 1.5], [*n[3][:3], n[3][3] * 5]], b) for n, b in claws(TRI_FORE, "hoof", TRI_FT, .30, .078, .085) + claws(TRI_HIND, "toe", TRI_HT, .36, .092, .10)]
    return out + claw_sheets(low, sets, C(.10, .080, .060), C(.17, .14, .105))


# ---- Edmontosaurus annectens --------------------------------------------------------------------------
# To 12 m; a fleshy crest on neck and trunk, one row of spikes over hips and tail, hooves on three toes and on the hand,
# scales of 1-4 mm, larger below (Sereno et al. 2025). A head comb is known from its close kin E. regalis only, so none is drawn.

EDM_EYE, EDM_FORE, EDM_HIND = (4.055, .150, 3.235), (2.31, .40, .24), (-.40, .46, .27)
EDM_FT, EDM_HT = ((16, .8), (0, 1.), (-16, .8)), ((26, .85), (0, 1.), (-26, .85))
EDM_MOUTH = [[4.10, .14, 3.00], [4.30, .125, 2.93], [4.55, .115, 2.835], [4.75, .135, 2.745], [4.87, .145, 2.690], [4.96, .10, 2.655], [4.99, 0, 2.65]]
EDM_BACK = [[3.74, 0, 3.40], [3.52, 0, 3.10], [3.25, 0, 2.78], [2.90, 0, 2.62], [2.45, 0, 2.68], [1.90, 0, 2.87], [1.20, 0, 3.07], [.40, 0, 3.25], [-.40, 0, 3.36], [-1.20, 0, 3.32], [-2.20, 0, 3.15], [-3.50, 0, 2.92], [-4.90, 0, 2.70], [-6.0, 0, 2.52]]


def edm():
    return [
        Tube("trunk", [[-1.20, 0, 2.62, .56, .36], [-.60, 0, 2.55, .76, .53], [0, 0, 2.43, .87, .66], [.80, 0, 2.27, .88, .70], [1.55, 0, 2.13, .80, .60], [2.15, 0, 2.08, .62, .44], [2.55, 0, 2.11, .47, .32]],
             ["pelvis", "pelvis", "pelvis", "spine", "chest", "chest", "neck1"], .14, egg=.10),
        ball("ilium", [-.55, .20, 3.10], [.55, .18, .18], "pelvis", .20, 6),
        Tube("neck", [[2.25, 0, 2.12, .54, .36], [2.80, 0, 2.20, .385, .245], [3.22, 0, 2.47, .295, .195], [3.55, 0, 2.86, .250, .170], [3.82, 0, 3.17, .205, .160]], ["chest", "neck1", "neck2", "neck3", HEAD], .12, egg=.05),
        Tube("skull", [[3.78, 0, 3.22, .205, .155], [4.00, 0, 3.225, .220, .165], [4.22, 0, 3.135, .205, .135], [4.45, 0, 3.02, .165, .108], [4.66, 0, 2.905, .130, .118], [4.84, 0, 2.805, .100, .150], [4.95, 0, 2.735, .070, .150], [5.0, 0, 2.695, .035, .11]], HEAD, .05, step=.03),
        Tube("jaw", [[3.90, 0, 3.02, .160, .122], [4.15, 0, 2.925, .135, .108], [4.45, 0, 2.825, .100, .088], [4.70, 0, 2.725, .070, .105], [4.86, 0, 2.665, .045, .120]], HEAD, .03, step=.03),
        ball("cheek", [4.15, .10, 2.97], [.17, .085, .045], HEAD, .06, -20),
        ball("brow", [4.04, .135, 3.325], [.075, .026, .030], HEAD, .04, -10),
        Tube("nasal", [[4.18, 0, 3.27, .06, .05], [4.42, 0, 3.15, .06, .05], [4.66, 0, 3.00, .045, .06]], HEAD, .08),
        ball("nostril", [4.60, .085, 2.965], [.11, .034, .024], HEAD, .025, -26, cut=True),
        Tube("shoulder", [[1.62, .32, 2.40, .26, .09], [1.90, .42, 2.04, .29, .13], [1.98, .46, 1.70, .20, .125], [1.86, .47, 1.42, .145, .105]], ["scapula", "scapula", "humerus", "humerus"], .10),
        Tube("forearm", [[1.86, .47, 1.45, .140, .102], [1.94, .465, 1.22, .110, .085], [2.07, .45, .94, .078, .066], [2.18, .43, .70, .066, .058], [2.235, .42, .54, .062, .058], [2.275, .41, .38, .060, .062], [2.31, .40, .22, .070, .076], [2.33, .40, .11, .075, .085]],
             ["humerus", "radius", "radius", "cannon", "cannon", "cannon", "hoof", "hoof"], .05),
        *toes("finger", EDM_FORE, "hoof", EDM_FT, .15, .052, .03),
        Tube("thigh", [[-.62, .32, 2.62, .56, .22], [-.42, .47, 2.18, .53, .27], [-.14, .51, 1.76, .38, .225], [-.06, .51, 1.50, .27, .180]], ["femur", "femur", "femur", "tibia"], .09),
        Tube("shank", [[-.05, .51, 1.54, .26, .180], [-.24, .50, 1.27, .265, .180], [-.46, .49, .98, .180, .140], [-.575, .475, .76, .145, .125], [-.555, .47, .60, .130, .120], [-.47, .465, .42, .130, .135], [-.41, .46, .26, .155, .175]],
             ["tibia", "tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "toe"], .07),
        ball("heel", [-.46, .46, .12], [.18, .11, .15], "toe", .08, 0),
        *toes("toe", EDM_HIND, "toe", EDM_HT, .42, .108, .06),
        Tube("tail", [[-.95, 0, 2.62, .68, .44], [-1.70, 0, 2.62, .54, .33], [-2.70, 0, 2.60, .42, .215], [-3.80, 0, 2.55, .30, .135], [-5.00, 0, 2.48, .185, .075], [-6.05, 0, 2.42, .060, .030]], ["pelvis", "tail1", "tail2", "tail3", "tail4", "tail4"], .14),
    ]


def edm_paint(B, v, n, rng):
    near = B.near(v)
    return {"head": sum(near[k][0] for k in ("skull", "jaw", "cheek", "brow", "nasal", "nostril")), "neck": near["neck"][0], "mouth": off(v, EDM_MOUTH)[0]}


def _edm_marks(v, n, lit):
    x, z = v[:, 0], v[:, 2]
    w = fbm(v * [1.6, 1.6, .9], 101, 3)
    band = np.sin(x * 2 * np.pi / .62 + 2.6 * w + 1.6 * (z - 2.6)) + .3 * fbm(v * 5, 103, 2)
    return step(.05, .75, band) * step(.42, .70, lit) * .70 * step(4.0, 3.4, x), C(.052, .044, .028)


EDM_HIDE = hide(C(.092, .088, .036), C(.215, .180, .080), C(.48, .39, .24), 25, 3.3, 1.65, _edm_marks)


def edm_coat(a, v, n):
    c = EDM_HIDE(v, n)
    face = step(.35, .7, a["head"])
    c, _ = eye_skin(v, c, EDM_EYE, .032, wide=2.3)
    bill = step(4.62, 4.70, v[:, 0] + .02 * fbm(v * 9, 3)) * face
    c = _mix(c, _mix(C(.11, .088, .060), C(.060, .048, .036), step(-.4, .5, fbm(v * [40, 40, 9], 8, 3))), bill)
    c = _mix(c, C(.045, .034, .026), step(.016, .005, a["mouth"]) * .85 * face)
    return c, .74 - .22 * bill


def edm_relief(a, v, n):
    face = step(.35, .7, a["head"])
    ribs = .008 * np.sin(v[:, 0] * 2 * np.pi / .19 + 1.5 * v[:, 2]) * step(0, .4, v[:, 0]) * step(2.0, 1.5, v[:, 0]) * step(2.9, 2.6, v[:, 2]) * step(1.6, 1.9, v[:, 2])
    return folds(v, n, 111, .011, .9) * (1 - .7 * face) + ribs * (.6 + .4 * fbm(v * 3, 5)) - .013 * step(.020, .003, a["mouth"]) * face + lids(v, EDM_EYE, .032)


def edm_sheets(low):
    # the crest: a soft ridge over neck and trunk that turns into one spike over every vertebra
    line, t = spline(np.array(EDM_BACK), .01)
    n = 90 if low else 1500
    pick = np.linspace(0, len(line) - 1, n)
    L = np.stack([np.interp(pick, np.arange(len(line)), line[:, k]) for k in range(3)], 1)
    far = np.r_[0, np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))]
    s = far / far[-1]
    way = unit(np.gradient(L, axis=0))
    up = np.c_[way[:, 2], 0 * s, -way[:, 0]]
    up = up * np.sign(up[:, 2:])
    saw = np.abs(((far / .175) % 1) - .45) / .55
    spike = step(.50, .56, s)
    tall = (.115 * step(0, .08, s) * (1 + .05 * np.sin(far * 7) + .04 * np.sin(far * 17)) * (1 - spike) + (.03 + .115 * (1 - saw) ** .8) * spike) * step(1., .90, s) + .012
    m = 4 if low else 14
    u = np.linspace(0, 1, m)
    P = (L - up * .12)[:, None] + (up * (tall + .12)[:, None])[:, None] * u[None, :, None]
    if not low:
        P[..., 1] += .010 * u[None] * fbm(np.c_[far * 6, 0 * s, 0 * s], 5)[:, None]
    v, f, uv = sheet(P, (.050 * (1 - u) ** 1.2 + .010)[None] * np.ones((n, 1)))
    c = _mix(C(.090, .076, .044), C(.175, .118, .060), step(-.2, .8, uv[:, 1])) * (1 + .22 * fbm(v * 14, 13, 3))[:, None]
    x = v[:, 0]
    knots = [(3.80, HEAD), (3.45, "neck3"), (3.02, "neck2"), (2.55, "neck1"), (1.6, "chest"), (.7, "spine"), (-.5, "pelvis"), (-1.9, "tail1"), (-3.0, "tail2"), (-4.2, "tail3"), (-5.6, "tail4")]
    at = np.array([k for k, _ in knots])
    tie = {b: np.clip(np.interp(-x, -at, np.eye(len(knots))[i]), 0, 1) for i, (_, b) in enumerate(knots)}
    out = [(v, f, c, np.full(len(v), .78), tie)]
    sets = [([[*q[0][:3], q[0][3] * 1.3], [*q[1][:3], q[1][3] * 1.5], [*q[2][:3], q[2][3] * 2.], [*q[3][:3], q[3][3] * 7]], b) for q, b in claws(EDM_FORE, "hoof", EDM_FT, .15, .052, .055) + claws(EDM_HIND, "toe", EDM_HT, .42, .108, .12)]
    return out + claw_sheets(low, sets, C(.085, .068, .050), C(.15, .12, .09))


KINDS = {
    "tyrannosaurus": {
        "parts": rex, "paint": rex_paint, "coat": rex_coat, "relief": rex_relief, "sheets": rex_sheets, "hairs": lambda rng: [], "bump": scales(42, 85, .0045), "limbs": BIPED, "cuts": 2.3,
        "cell": .026, "cage": .05, "soft": .07, "eyes": [(REX_EYE, .043)], "eye": (.20, .085, .012),
        "joints": {"pelvis": (0, 0, 3.25), "spine": (.75, 0, 3.25), "chest": (1.35, 0, 3.35), "neck1": (2.05, 0, 3.52), "neck2": (2.60, 0, 3.92), "neck3": (3.0, 0, 4.22), "head": (3.42, 0, 4.42),
                   "tail1": (-1.0, 0, 3.25), "tail2": (-2.6, 0, 3.36), "tail3": (-3.9, 0, 3.40), "tail4": (-5.2, 0, 3.40), "arm1": (1.98, .48, 2.78), "arm2": (1.93, .54, 2.40), "hand": (2.29, .50, 2.21),
                   "femur": (0, .42, 3.05), "tibia": (.52, .55, 1.92), "metatarsus": (-.215, .50, .93), "toe": (.08, .48, .24), "hindTip": (.80, .48, 0)},
        "gait": {"stride": 3.6, "period": 2.75, "duty": {"hind": .64}, "phase": {"hind": 0.}, "lift": .34, "roll": 44, "flex": {"hind": 26}, "blade": 0, "sink": .07, "bob": .035, "nod": 1.6,
                 "sway": {"spine": (.4, 1.5, 2, 0), "neck1": (1.0, -1.4, 2, .4), **tail_sway((2.6, 3.4, 4.2, 5.0))}},
        "facts": {"latin": "Tyrannosaurus rex", "kg": 8000}},
    "triceratops": {
        "parts": tri, "paint": tri_paint, "coat": tri_coat, "relief": tri_relief, "sheets": tri_sheets, "hairs": lambda rng: [], "bump": scales(17, 36, .0070), "limbs": QUAD, "cuts": 1.9,
        "cell": .021, "cage": .05, "soft": .07, "eyes": [(TRI_EYE, .040)], "eye": (.085, .045, .015),
        "joints": {"pelvis": (-.55, 0, 2.25), "spine": (.30, 0, 2.30), "chest": (1.10, 0, 2.25), "neck1": (1.90, 0, 2.05), "neck2": (2.20, 0, 2.08), "neck3": (2.48, 0, 2.10), "head": (2.72, 0, 2.12),
                   "tail1": (-1.25, 0, 2.15), "tail2": (-1.95, 0, 1.95), "tail3": (-2.55, 0, 1.70), "tail4": (-3.15, 0, 1.45),
                   "scapula": (1.15, .50, 2.35), "humerus": (1.58, .78, 1.72), "radius": (1.33, .87, 1.24), "cannon": (1.54, .76, .46), "hoof": (1.58, .74, .20), "foreTip": (1.92, .74, 0),
                   "femur": (-.60, .45, 2.02), "tibia": (-.24, .70, 1.20), "metatarsus": (-.565, .66, .52), "toe": (-.50, .66, .21), "hindTip": (-.10, .66, 0)},
        "gait": {"stride": 2.1, "period": 1.95, "ahead": {"fore": -.07}, "duty": {"fore": .67, "hind": .67}, "phase": {"hind": 0., "fore": .22}, "lift": .15, "roll": 30, "flex": {"fore": 40, "hind": 26}, "blade": 8, "sink": .06, "bob": .014, "nod": 1.5,
                 "sway": tail_sway((3, 3.5, 4, 5))},
        "facts": {"latin": "Triceratops horridus", "kg": 6500}},
    "edmontosaurus": {
        "parts": edm, "paint": edm_paint, "coat": edm_coat, "relief": edm_relief, "sheets": edm_sheets, "hairs": lambda rng: [], "bump": scales(48, 120, .0032), "limbs": QUAD, "cuts": 1.9,
        "cell": .021, "cage": .045, "soft": .06, "eyes": [(EDM_EYE, .032)], "eye": (.11, .065, .02),
        "joints": {"pelvis": (-.40, 0, 2.75), "spine": (.50, 0, 2.62), "chest": (1.45, 0, 2.42), "neck1": (2.40, 0, 2.18), "neck2": (2.98, 0, 2.32), "neck3": (3.38, 0, 2.66), "head": (3.80, 0, 3.15),
                   "tail1": (-1.20, 0, 2.66), "tail2": (-2.4, 0, 2.62), "tail3": (-3.6, 0, 2.57), "tail4": (-4.8, 0, 2.50),
                   "scapula": (1.62, .32, 2.42), "humerus": (2.02, .45, 1.86), "radius": (1.85, .47, 1.40), "cannon": (2.215, .425, .62), "hoof": (2.29, .405, .22), "foreTip": (2.48, .40, 0),
                   "femur": (-.45, .35, 2.46), "tibia": (-.03, .51, 1.52), "metatarsus": (-.575, .475, .74), "toe": (-.42, .46, .25), "hindTip": (.08, .46, 0)},
        "gait": {"stride": 2.5, "period": 2.05, "ahead": {"fore": -.37}, "duty": {"fore": .64, "hind": .66}, "phase": {"hind": 0., "fore": .24}, "lift": .20, "roll": 38, "flex": {"fore": 40, "hind": 28}, "blade": 9, "sink": .055, "bob": .018, "nod": 2.2,
                 "sway": tail_sway((2.4, 3, 3.6, 4))},
        "facts": {"latin": "Edmontosaurus annectens", "kg": 5600}},
}


KINDS.update(dinos_early.KINDS)
KINDS.update(dinos_first.KINDS)
for _q in ("joints", "gait"):
    KINDS["iguanodon"][_q] = KINDS["edmontosaurus"][_q]
for _k, _e in (("tyrannosaurus", "REX_EYE"), ("triceratops", "TRI_EYE"), ("edmontosaurus", "EDM_EYE")) + tuple((k, None) for k in (*dinos_early.KINDS, *dinos_first.KINDS)):      # the eyes find the skin by themselves
    _at, _r = KINDS[_k]["eyes"][0]
    _at = seat(KINDS[_k]["parts"](), _at, _r)
    if _e:
        globals()[_e] = _at
    KINDS[_k]["eyes"] = [(_at, _r)]
    KINDS[_k]["hairs"] = pupils(_at, _r, .8 if _k in ("tyrannosaurus", "allosaurus", "coelophysis") else 1.)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--only")
    ap.add_argument("--size", type=int, default=2048)
    ap.add_argument("--faces", type=int, default=20000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for name, kind in KINDS.items():
        if a.only in (None, name):
            make(name, kind, a.out, a.size, a.faces)


if __name__ == "__main__":
    main()
