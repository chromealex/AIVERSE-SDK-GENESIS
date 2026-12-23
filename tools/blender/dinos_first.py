"""Animals before the dinosaurs, both nearer to us than to lizards: Dimetrodon with its sail and Lystrosaurus with its two tusks. Forms for dinos.py.

Sizes and builds after the works named in docs/bygone.md; metres, side view, nose to +x, the left side is +y.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import numpy as np

from beasts import Tube, ball, fbm, sheet, spline, step, unit
from beast_kinds import _mix
from dinos_kit import HEAD, QUAD, C, both, claw_sheets, claws, hide, horn, one, scales, tail_sway, toes
from dinos_early import bands, knots, patches, plain

IVORY = lambda t: _mix(C(.30, .21, .12), C(.56, .47, .33), step(.2, .7, t))

# ---- Dimetrodon limbatus ------------------------------------------------------------------------------
# To 3.3 m; limbs held out to the sides, the belly off the ground (tracks); the sail of the longest spines a good metre over the back.

DIM_EYE = (1.085, .080, .735)
DIM_MOUTH = [[1.00, .085, .570], [1.12, .068, .562], [1.24, .050, .560], [1.33, .036, .572], [1.385, 0, .580]]
DIM_FORE, DIM_HIND = (.565, .355, .045), (-.555, .340, .045)
DIM_FT, DIM_HT = ((48, .75), (22, .95), (-2, 1.), (-26, .95), (-52, .7)), ((40, .7), (16, .9), (-6, 1.), (-28, 1.), (-52, .8))


def dim():
    return [
        Tube("trunk", [[-.82, 0, .50, .150, .125], [-.50, 0, .49, .185, .170], [-.05, 0, .455, .215, .205], [.36, 0, .465, .210, .190], [.70, 0, .53, .165, .140]], ["pelvis", "pelvis", "spine", "chest", "neck1"], .05, egg=.08, step=.02),
        Tube("neck", [[.58, 0, .52, .170, .145], [.80, 0, .60, .145, .118], [.96, 0, .645, .130, .105]], ["chest", "neck1", HEAD], .05, step=.02),
        Tube("skull", [[.92, 0, .665, .105, .098], [1.03, 0, .680, .122, .092], [1.14, 0, .665, .112, .070], [1.26, 0, .632, .086, .054], [1.35, 0, .612, .058, .044], [1.385, 0, .605, .022, .026]], HEAD, .02, step=.012),
        Tube("jaw", [[.94, 0, .545, .050, .086], [1.09, 0, .525, .044, .064], [1.24, 0, .514, .037, .046], [1.335, 0, .520, .024, .034], [1.365, 0, .525, .010, .018]], HEAD, .010, step=.012),
        ball("brow", [1.085, .066, .765], [.040, .020, .018], HEAD, .02, -8),
        ball("nostril", [1.352, .030, .640], [.014, .010, .009], HEAD, .006, -20, cut=True),
        Tube("shoulder", [[.47, .12, .60, .105, .055], [.55, .21, .51, .110, .080], [.53, .31, .415, .078, .070], [.49, .350, .365, .062, .058]], ["scapula", "scapula", "humerus", "humerus"], .04, step=.015),
        Tube("forearm", [[.49, .350, .370, .062, .058], [.51, .355, .270, .050, .046], [.545, .355, .150, .038, .040], [.560, .355, .080, .042, .046], [.565, .355, .040, .040, .048]], ["humerus", "radius", "cannon", "hoof", "hoof"], .02, step=.012),
        *toes("finger", DIM_FORE, "hoof", DIM_FT, .150, .0150, .010),
        Tube("thigh", [[-.62, .10, .55, .125, .070], [-.54, .22, .470, .110, .080], [-.47, .310, .395, .084, .070], [-.46, .335, .335, .064, .058]], ["femur", "femur", "femur", "tibia"], .04, step=.015),
        Tube("shank", [[-.46, .335, .345, .064, .058], [-.52, .340, .245, .054, .048], [-.58, .338, .140, .040, .040], [-.568, .340, .070, .042, .046], [-.555, .340, .040, .040, .048]], ["tibia", "tibia", "metatarsus", "toe", "toe"], .02, step=.012),
        *toes("toe", DIM_HIND, "toe", DIM_HT, .175, .0155, .010),
        Tube("tail", [[-.66, 0, .505, .150, .115], [-1.02, 0, .475, .092, .078], [-1.42, 0, .415, .058, .050], [-1.82, 0, .350, .032, .028], [-2.15, 0, .300, .010, .010]], ["pelvis", "tail1", "tail2", "tail3", "tail4"], .05, step=.02),
    ]


def dim_sheets(low):
    s, _ = spline(np.array([[.84, 0, .68], [.62, 0, .66], [.30, 0, .645], [-.10, 0, .640], [-.50, 0, .650], [-.80, 0, .610], [-1.02, 0, .535]]), .01)
    m = (10, 27) if low else (110, 700)
    u, w = np.meshgrid(np.linspace(0, 1, m[0]), np.linspace(0, 1, m[1]), indexing="ij")
    at = np.stack([np.interp(w, np.linspace(0, 1, len(s)), s[:, k]) for k in (0, 2)], -1)
    tall = np.interp(w, [0, .06, .16, .30, .45, .60, .75, .88, .96, 1.], [.03, .24, .62, .96, 1.10, 1.08, .86, .48, .20, .02])
    lean = np.interp(w, [0, .4, .7, 1.], [.34, .06, -.16, -.62])                     # the spines fan out
    rib = np.abs(np.sin(w * np.pi * 26))                                            # 0 at a spine
    top = tall * (1 - .035 * rib ** 2 + .012 * fbm(np.stack([w * 14, w * 0, w * 0], -1).reshape(-1, 3), 402, 2).reshape(m))
    rise = u * (top + .05) - .05
    wave = .010 * fbm(np.stack([w * 3.2, u * 1.6, u * 0], -1).reshape(-1, 3), 400, 3).reshape(m) * u
    P = np.stack([at[..., 0] + lean * rise - .05 * rise ** 2, wave, at[..., 1] + rise * np.sqrt(1 - np.minimum(lean ** 2, .5))], -1)
    bone = step(.42, .05, rib) * (1 - .72 * u)
    v, f, uv = sheet(P, (.007 + .024 * bone + .030 * step(.12, 0., u)) * (1 - .9 * step(.965, 1., u)))
    t, z = uv[:, 0], np.tile(bone.ravel(), 2)
    c = _mix(C(.225, .098, .050), C(.120, .066, .042), step(-.35, .45, fbm(v * 4.5, 410, 3)))
    c = _mix(c, C(.36, .19, .075), step(.45, .95, t) * .55)                           # the warm rim is a guess
    c = _mix(c, C(.052, .040, .030), step(.25, .6, fbm(v * [5., 1, 1.6], 412, 3)) * .55)
    c = _mix(c, C(.150, .110, .070), z * .35)
    c = _mix(c, C(.100, .080, .050), step(.22, .02, t) * .85)
    veins = step(.09, 0., np.abs(fbm(v * [16, 1, 7], 414, 3))) * (1 - z)
    tie = knots([(.80, "neck1"), (.45, "chest"), (-.05, "spine"), (-.60, "pelvis"), (-1.05, "tail1")])(np.c_[np.tile(at[..., 0].ravel(), 2), v[:, 1:]])
    out = [(v, f, c * (1 - .22 * veins + .16 * fbm(v * 24, 416, 3))[:, None], np.full(len(v), .66), tie)]
    line, _ = spline(np.array(DIM_MOUTH), .004)
    for i, share in enumerate(np.linspace(.22, .96, 14)):
        p, L = line[int(share * (len(line) - 1))], (.046 if i in (8, 9) else .034 if i == 13 else (.016, .011)[i % 2])      # teeth of two sizes, as the name says
        a, b, q = horn([[p[0], p[1] * .92, p[2] + .016, .0062], [p[0], p[1] * .96, p[2] - L * .4, .0050], [p[0] - .006, p[1] * .92, p[2] - L, .0012]], low, 10, .004)
        out += both(a, b, IVORY(q), np.full(len(a), .35), one(a, HEAD))
    return out + claw_sheets(low, claws(DIM_FORE, "hoof", DIM_FT, .150, .0155, .030) + claws(DIM_HIND, "toe", DIM_HT, .175, .0160, .032))


# ---- Lystrosaurus murrayi -----------------------------------------------------------------------------
# About as long as a pig, barrel body, stub of a tail, a beak with two tusks; the skin after a mummy of the Karoo: bare, dimpled.

LYS_EYE = (.600, .078, .470)
LYS_MOUTH = [[.545, .080, .318], [.600, .066, .296], [.650, .048, .272], [.690, .028, .252], [.705, 0, .246]]
LYS_FORE, LYS_HIND = (.268, .165, .032), (-.262, .150, .032)
LYS_FT, LYS_HT = ((44, .8), (20, .95), (0, 1.), (-22, .95), (-46, .8)), ((38, .8), (16, .95), (-4, 1.), (-24, .95), (-46, .8))


def lys():
    return [
        Tube("trunk", [[-.38, 0, .345, .105, .095], [-.20, 0, .345, .158, .150], [.04, 0, .325, .172, .172], [.25, 0, .335, .152, .145], [.38, 0, .365, .125, .112]], ["pelvis", "pelvis", "spine", "chest", "neck1"], .03, egg=.10, step=.012),
        Tube("neck", [[.30, 0, .355, .140, .130], [.42, 0, .400, .120, .110], [.50, 0, .418, .108, .102]], ["chest", "neck1", HEAD], .03, step=.012),
        Tube("skull", [[.46, 0, .425, .098, .112], [.55, 0, .435, .104, .108], [.625, 0, .400, .100, .086], [.672, 0, .345, .080, .066], [.695, 0, .295, .055, .050], [.703, 0, .262, .020, .028]], HEAD, .014, step=.008),
        Tube("jaw", [[.50, 0, .318, .050, .078], [.58, 0, .282, .044, .062], [.645, 0, .252, .033, .046], [.680, 0, .240, .014, .026]], HEAD, .008, step=.008),
        ball("cheek", [.628, .058, .325], [.030, .022, .044], HEAD, .014, 12),
        ball("brow", [.600, .066, .498], [.034, .018, .014], HEAD, .014, -25),
        ball("nostril", [.672, .046, .395], [.012, .008, .009], HEAD, .005, -50, cut=True),
        Tube("shoulder", [[.21, .075, .430, .080, .040], [.262, .125, .345, .082, .056], [.255, .165, .275, .062, .050], [.232, .175, .225, .050, .044]], ["scapula", "scapula", "humerus", "humerus"], .025, step=.01),
        Tube("forearm", [[.232, .175, .228, .050, .044], [.245, .172, .165, .041, .037], [.260, .166, .095, .034, .035], [.266, .165, .050, .037, .040], [.268, .165, .028, .036, .041]], ["humerus", "radius", "cannon", "hoof", "hoof"], .014, step=.008),
        *toes("finger", LYS_FORE, "hoof", LYS_FT, .066, .0115, .007),
        Tube("thigh", [[-.285, .060, .385, .088, .045], [-.235, .120, .320, .082, .058], [-.200, .150, .262, .062, .050], [-.200, .155, .215, .049, .043]], ["femur", "femur", "femur", "tibia"], .025, step=.01),
        Tube("shank", [[-.200, .155, .220, .049, .043], [-.232, .154, .155, .041, .037], [-.270, .150, .088, .034, .034], [-.266, .150, .048, .037, .040], [-.262, .150, .028, .036, .041]], ["tibia", "tibia", "metatarsus", "toe", "toe"], .014, step=.008),
        *toes("toe", LYS_HIND, "toe", LYS_HT, .072, .0118, .007),
        Tube("tail", [[-.32, 0, .355, .092, .078], [-.42, 0, .335, .050, .044], [-.50, 0, .300, .027, .025], [-.56, 0, .265, .009, .009]], ["pelvis", "tail1", "tail2", "tail3"], .025, step=.01),
    ]


def lys_sheets(low):
    v, f, t = horn([[.640, .056, .315, .0155], [.650, .061, .270, .0145], [.654, .063, .225, .0105], [.650, .062, .188, .0015]], low, 26, .003)
    out = both(v, f, IVORY(t) * (1 + .16 * fbm(v * 60, 7, 3))[:, None], np.full(len(v), .38), one(v, HEAD))
    return out + claw_sheets(low, claws(LYS_FORE, "hoof", LYS_FT, .066, .0118, .022) + claws(LYS_HIND, "toe", LYS_HT, .072, .0120, .022), C(.085, .068, .050), C(.17, .14, .10))


CREEP = {"duty": {"fore": .70, "hind": .70}, "phase": {"hind": 0., "fore": .22}}
KINDS = {
    "dimetrodon": {
        "parts": dim, "sheets": dim_sheets, "bump": scales(120, 260, .0014), "limbs": QUAD, "cuts": .7, "cell": .0068, "cage": .015, "soft": .02, "eyes": [(DIM_EYE, .0125)], "eye": (.20, .12, .015),
        **plain(DIM_EYE, .0125, DIM_MOUTH, hide(C(.088, .062, .036), C(.205, .142, .076), C(.44, .35, .22), 301, .70, .26, bands(.17, C(.045, .032, .022), .55, 303)), 301, .0018, .35, (C(.13, .088, .052), .35)),
        "joints": {"pelvis": (-.55, 0, .53), "spine": (-.10, 0, .52), "chest": (.32, 0, .53), "neck1": (.62, 0, .55), "neck2": (.75, 0, .59), "neck3": (.86, 0, .625), "head": (.95, 0, .655),
                   "tail1": (-.78, 0, .495), "tail2": (-1.10, 0, .462), "tail3": (-1.42, 0, .415), "tail4": (-1.75, 0, .362),
                   "scapula": (.48, .12, .58), "humerus": (.565, .235, .485), "radius": (.485, .350, .358), "cannon": (.550, .355, .125), "hoof": (.565, .355, .045), "foreTip": (.70, .355, 0),
                   "femur": (-.585, .16, .51), "tibia": (-.455, .335, .345), "metatarsus": (-.585, .338, .125), "toe": (-.555, .340, .045), "hindTip": (-.40, .340, 0)},
        "gait": {"stride": .62, "period": 1.1, "ahead": {"fore": -.029}, **CREEP, "lift": .06, "roll": 28, "flex": {"fore": 36, "hind": 26}, "blade": 9, "sink": .012, "bob": .006, "nod": 1.4, "sway": {"spine": (.3, 3.0, 1, 0), "neck1": (.6, -3.0, 1, .3), **tail_sway((4, 6, 8, 9))}},
        "facts": {"latin": "Dimetrodon limbatus", "kg": 150}},
    "lystrosaurus": {
        "parts": lys, "sheets": lys_sheets, "bump": scales(150, 330, .0010), "limbs": QUAD, "cuts": .4, "cell": .0036, "cage": .0075, "soft": .010, "eyes": [(LYS_EYE, .0100)], "eye": (.075, .042, .015),
        **plain(LYS_EYE, .0100, LYS_MOUTH, hide(C(.110, .082, .058), C(.200, .150, .108), C(.36, .285, .21), 311, .50, .17, patches(.5, C(.070, .052, .038), .45, 313)), 311, .0016, .22, (C(.150, .112, .078), .4)),
        "joints": {"pelvis": (-.25, 0, .385), "spine": (-.02, 0, .385), "chest": (.17, 0, .385), "neck1": (.34, 0, .385), "neck2": (.40, 0, .400), "neck3": (.45, 0, .412), "head": (.50, 0, .420),
                   "tail1": (-.36, 0, .345), "tail2": (-.42, 0, .332), "tail3": (-.47, 0, .312), "tail4": (-.52, 0, .288),
                   "scapula": (.215, .075, .410), "humerus": (.272, .140, .325), "radius": (.230, .175, .222), "cannon": (.262, .166, .082), "hoof": (.268, .165, .032), "foreTip": (.330, .165, 0),
                   "femur": (-.265, .090, .358), "tibia": (-.198, .155, .224), "metatarsus": (-.274, .150, .080), "toe": (-.262, .150, .032), "hindTip": (-.195, .150, 0)},
        "gait": {"stride": .42, "period": .92, "ahead": {"fore": -.033}, **CREEP, "lift": .035, "roll": 26, "flex": {"fore": 36, "hind": 26}, "blade": 8, "sink": .008, "bob": .005, "nod": 1.8, "sway": {"spine": (.3, 2.0, 1, 0), **tail_sway((3, 4, 4, 4))}},
        "facts": {"latin": "Lystrosaurus murrayi", "kg": 45}},
}
