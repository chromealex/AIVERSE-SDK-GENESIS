"""Bodies of beasts.py: plains zebra, Masai giraffe, African savanna elephant. Metres, side view, nose to +x.

Sizes: Kingdon, The Kingdon Field Guide to African Mammals (2015): zebra 1.27-1.40 m and 175-320 kg, giraffe
cow to 4.5 m tall, elephant cow 2.4-3.4 m at the shoulder.
"""
import numpy as np

from beasts import Tube, ball, ear, fbm, hair, mirrored, patches, sheet, spline, step, stripes, tube_mesh, unit

HEAD, NECK, SPINE = "head", ["neck1", "neck2", "neck3"], ["pelvis", "spine", "chest"]
FORE, HIND = ["scapula", "humerus", "radius", "cannon", "hoof"], ["femur", "tibia", "metatarsus", "toe"]


def zebra():
    t = [
        Tube("trunk", [[-.60, 0, 1.05, .10, .07], [-.545, 0, 1.045, .18, .145], [-.44, 0, 1.03, .235, .200], [-.28, 0, 1.00, .262, .238],
                       [-.08, 0, .965, .283, .275], [.12, 0, .945, .290, .272], [.30, 0, .955, .283, .225], [.44, 0, .98, .25, .17], [.55, 0, 1.0, .17, .12]],
             ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"], .04, egg=.12),
        ball("withers", [.27, 0, 1.195], [.22, .085, .05], "chest", .09, -4),
        ball("croup", [-.40, 0, 1.185], [.17, .10, .115], "pelvis", .07, 8),
        ball("breast", [.53, .058, .95], [.10, .09, .065], "chest", .04, 62),
        Tube("neck", [[.36, 0, 1.06, .24, .115], [.50, 0, 1.165, .200, .098], [.66, 0, 1.30, .155, .078], [.79, 0, 1.43, .122, .066], [.88, 0, 1.53, .102, .058]],
             ["chest", "neck1", "neck2", "neck3", "head"], .05, egg=.15),
        # head: poll to muzzle, 0.56 m
        Tube("head", [[.885, 0, 1.595, .062, .052], [.96, 0, 1.560, .100, .074], [1.055, 0, 1.470, .108, .080], [1.15, 0, 1.365, .086, .060], [1.245, 0, 1.262, .063, .046], [1.325, 0, 1.178, .058, .050], [1.36, 0, 1.142, .043, .043]],
             HEAD, .022, step=.02),
        ball("jowl", [.995, .042, 1.450], [.085, .080, .030], HEAD, .025, -52),
        ball("brow", [1.035, .064, 1.533], [.045, .020, .020], HEAD, .02, -46),
        ball("cheekbone", [1.105, .057, 1.425], [.095, .011, .010], HEAD, .018, -47),
        ball("chin", [1.285, 0, 1.146], [.028, .014, .022], HEAD, .02, -42),
        ball("nostril", [1.352, .034, 1.185], [.022, .015, .012], HEAD, .014, -62),
        ball("nose hole", [1.364, .040, 1.182], [.016, .007, .010], HEAD, .010, -72, cut=True),
        ball("mouth", [1.315, .045, 1.136], [.050, .0035, .02], HEAD, .008, -40, cut=True),
        # fore limb
        Tube("shoulder", [[.27, .085, 1.17, .07, .04], [.38, .125, 1.04, .13, .065], [.47, .145, .90, .105, .075], [.40, .145, .80, .11, .07], [.33, .135, .72, .09, .062]],
             ["scapula", "scapula", "humerus", "humerus", "radius"], .06),
        Tube("forearm", [[.335, .13, .76, .095, .062], [.355, .125, .62, .070, .053], [.365, .122, .52, .049, .042], [.372, .12, .44, .046, .041], [.375, .12, .405, .044, .039], [.365, .12, .35, .029, .028],
                         [.36, .12, .25, .026, .023], [.36, .12, .175, .030, .027], [.362, .12, .145, .036, .032], [.385, .12, .095, .029, .029], [.402, .12, .062, .037, .040]],
             ["humerus", "radius", "radius", "cannon", "cannon", "cannon", "cannon", "cannon", "hoof", "hoof", "hoof"], .035),
        Tube("fore hoof", [[.398, .12, .062, .043, .044], [.410, .12, .035, .052, .050], [.417, .12, .012, .058, .056]], "hoof", .012, step=.012),
        # hind limb
        Tube("thigh", [[-.44, .115, 1.06, .19, .10], [-.41, .150, .93, .185, .095], [-.35, .155, .80, .135, .078], [-.33, .145, .70, .105, .062]],
             ["femur", "femur", "femur", "tibia"], .07),
        ball("buttock", [-.525, .085, .94], [.17, .070, .068], "femur", .05, 80),
        ball("haunch", [-.37, .165, 1.02], [.14, .10, .06], "femur", .05, -50),
        ball("triceps", [.30, .150, .90], [.12, .075, .045], "humerus", .035, -35),
        Tube("gaskin", [[-.33, .145, .74, .105, .060], [-.41, .135, .63, .080, .050], [-.49, .128, .545, .052, .036], [-.53, .125, .49, .050, .036], [-.535, .125, .43, .044, .034], [-.52, .125, .36, .031, .027],
                        [-.505, .125, .26, .028, .025], [-.498, .125, .185, .031, .028], [-.495, .125, .150, .037, .032], [-.47, .125, .098, .029, .029], [-.452, .125, .064, .036, .038]],
             ["tibia", "tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "metatarsus", "metatarsus", "toe", "toe", "toe"], .035),
        ball("hock point", [-.572, .125, .525], [.050, .015, .018], "metatarsus", .025, 70),
        Tube("hind hoof", [[-.456, .125, .062, .041, .042], [-.445, .125, .035, .050, .047], [-.438, .125, .012, .055, .053]], "toe", .012, step=.012),
        Tube("tail", [[-.55, 0, 1.17, .045, .042], [-.625, 0, 1.12, .033, .033], [-.675, 0, .99, .024, .025], [-.690, 0, .85, .018, .019], [-.695, 0, .72, .013, .014]], ["pelvis", "tail1", "tail1", "tail2", "tail2"], .03),
    ]
    return t


def giraffe():
    return [
        Tube("trunk", [[-.78, 0, 2.06, .13, .10], [-.68, 0, 2.05, .27, .20], [-.50, 0, 2.06, .35, .26], [-.28, 0, 2.08, .39, .31], [-.04, 0, 2.12, .435, .345],
                       [.20, 0, 2.19, .47, .34], [.42, 0, 2.27, .48, .30], [.60, 0, 2.33, .43, .245], [.76, 0, 2.38, .30, .18]],
             ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"], .07, egg=.08),
        ball("withers", [.36, 0, 2.66], [.26, .13, .075], "chest", .16, 14),
        ball("croup", [-.55, 0, 2.28], [.20, .11, .13], "pelvis", .10, 14),
        ball("breast", [.74, .06, 2.20], [.17, .13, .09], "chest", .08, 66),
        Tube("neck", [[.46, 0, 2.48, .36, .18], [.66, 0, 2.74, .29, .155], [.86, 0, 3.08, .222, .125], [1.03, 0, 3.44, .180, .106], [1.17, 0, 3.79, .150, .092], [1.27, 0, 4.06, .128, .082], [1.33, 0, 4.24, .110, .075]],
             ["chest", "neck1", "neck1", "neck2", "neck2", "neck3", "head"], .10, egg=.10),
        Tube("head", [[1.29, 0, 4.37, .075, .070], [1.37, 0, 4.36, .118, .092], [1.48, 0, 4.29, .112, .090], [1.60, 0, 4.19, .080, .063], [1.72, 0, 4.09, .060, .049], [1.81, 0, 4.015, .054, .050], [1.85, 0, 3.985, .040, .042]],
             HEAD, .035, step=.02),
        ball("jowl", [1.41, .038, 4.27], [.10, .070, .035], HEAD, .05, -38),
        ball("brow", [1.475, .078, 4.345], [.050, .028, .026], HEAD, .03, -35),
        ball("forehead", [1.45, 0, 4.42], [.075, .035, .035], HEAD, .05, -35),
        Tube("ossicone", [[1.36, .045, 4.42, .032, .030], [1.335, .056, 4.49, .023, .022], [1.31, .062, 4.555, .021, .021], [1.30, .064, 4.585, .025, .025]], HEAD, .02),
        ball("nostril", [1.835, .030, 4.028], [.026, .012, .011], HEAD, .018, -45),
        ball("nose hole", [1.845, .036, 4.026], [.018, .005, .009], HEAD, .010, -45, cut=True),
        ball("mouth", [1.80, .042, 3.972], [.055, .0035, .02], HEAD, .010, -36, cut=True),
        Tube("shoulder", [[.36, .12, 2.60, .10, .05], [.50, .17, 2.36, .19, .085], [.62, .195, 2.12, .15, .10], [.52, .195, 1.96, .15, .092], [.46, .185, 1.82, .125, .08]],
             ["scapula", "scapula", "humerus", "humerus", "radius"], .09),
        Tube("forearm", [[.465, .18, 1.88, .13, .080], [.48, .175, 1.62, .098, .068], [.49, .17, 1.34, .068, .056], [.495, .17, 1.14, .062, .056], [.50, .17, 1.05, .066, .060], [.492, .17, .95, .046, .044],
                         [.488, .17, .65, .038, .035], [.488, .17, .34, .042, .038], [.49, .17, .27, .053, .046], [.525, .17, .17, .043, .044], [.545, .17, .12, .053, .056]],
             ["humerus", "radius", "radius", "radius", "cannon", "cannon", "cannon", "cannon", "hoof", "hoof", "hoof"], .05),
        Tube("fore hoof", [[.545, .17, .115, .063, .062], [.565, .17, .065, .078, .074], [.578, .17, .018, .090, .083]], "hoof", .015, step=.02),
        Tube("thigh", [[-.54, .14, 2.08, .24, .13], [-.50, .185, 1.90, .235, .118], [-.42, .19, 1.70, .165, .096], [-.39, .18, 1.56, .125, .078]],
             ["femur", "femur", "femur", "tibia"], .09),
        ball("buttock", [-.70, .105, 1.88], [.23, .10, .095], "femur", .10, 82),
        Tube("gaskin", [[-.39, .18, 1.62, .13, .078], [-.47, .175, 1.42, .098, .064], [-.56, .17, 1.22, .066, .050], [-.61, .17, 1.10, .066, .050], [-.615, .17, .99, .056, .046], [-.60, .17, .86, .042, .038],
                        [-.585, .17, .60, .037, .034], [-.578, .17, .34, .042, .038], [-.575, .17, .27, .053, .046], [-.54, .17, .17, .043, .044], [-.52, .17, .12, .052, .054]],
             ["tibia", "tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "metatarsus", "metatarsus", "toe", "toe", "toe"], .05),
        ball("hock point", [-.665, .17, 1.16], [.065, .025, .027], "metatarsus", .05, 72),
        Tube("hind hoof", [[-.52, .17, .115, .061, .060], [-.50, .17, .065, .075, .071], [-.488, .17, .018, .087, .080]], "toe", .015, step=.02),
        Tube("tail", [[-.72, 0, 2.22, .055, .05], [-.82, 0, 2.10, .038, .038], [-.86, 0, 1.88, .026, .028], [-.87, 0, 1.62, .019, .020], [-.875, 0, 1.38, .015, .015]], ["pelvis", "tail1", "tail1", "tail2", "tail2"], .04),
    ]


def elephant():
    return [
        Tube("trunk", [[-1.26, 0, 1.78, .22, .20], [-1.17, 0, 1.75, .46, .38], [-.98, 0, 1.71, .665, .54], [-.66, 0, 1.70, .775, .67], [-.25, 0, 1.68, .77, .72],
                       [.15, 0, 1.70, .765, .69], [.50, 0, 1.78, .72, .58], [.80, 0, 1.86, .60, .46], [1.0, 0, 1.92, .42, .34]],
             ["pelvis", "pelvis", "pelvis", "spine", "spine", "chest", "chest", "chest", "chest"], .12, egg=.06),
        ball("withers", [.48, 0, 2.42], [.40, .16, .16], "chest", .24, 4),
        ball("croup", [-1.0, 0, 2.27], [.34, .17, .22], "pelvis", .22, 14),
        ball("spine", [-.45, 0, 2.38], [.70, .10, .09], "spine", .20, 0),
        Tube("neck", [[.72, 0, 2.00, .58, .42], [.95, 0, 2.08, .50, .36], [1.16, 0, 2.16, .44, .31]], ["chest", "neck1", "neck3"], .16),
        Tube("head", [[1.12, 0, 2.38, .36, .30], [1.30, 0, 2.33, .43, .33], [1.47, 0, 2.19, .37, .28], [1.58, 0, 2.02, .29, .225], [1.655, 0, 1.85, .225, .185]], HEAD, .12),
        ball("dome", [1.21, .10, 2.62], [.20, .13, .13], HEAD, .16, -10),
        ball("temple", [1.32, .235, 2.33], [.17, .13, .09], HEAD, .10, 0),
        ball("cheek", [1.34, .20, 2.02], [.19, .15, .11], HEAD, .12, -50),
        ball("jaw", [1.42, .0, 1.72], [.25, .115, .13], HEAD, .10, -48),
        ball("brow", [1.545, .215, 2.235], [.085, .038, .05], HEAD, .06, -40),
        Tube("tusk root", [[1.50, .155, 2.00, .115, .085], [1.62, .165, 1.84, .095, .075], [1.70, .170, 1.71, .078, .064]], HEAD, .07),
        Tube("proboscis", [[1.62, 0, 1.93, .22, .18], [1.74, 0, 1.68, .172, .155], [1.80, 0, 1.40, .137, .130], [1.82, 0, 1.12, .112, .108], [1.81, 0, .84, .092, .090], [1.79, 0, .58, .076, .075], [1.80, 0, .38, .064, .064], [1.85, 0, .26, .055, .056], [1.92, 0, .20, .049, .052]],
             ["head", "nose1", "nose1", "nose2", "nose2", "nose3", "nose3", "nose4", "nose4"], .08),
        ball("nose hole", [1.962, .020, .185], [.03, .014, .013], "nose4", .012, -30, cut=True),
        Tube("shoulder", [[.42, .28, 2.22, .24, .11], [.58, .37, 1.92, .29, .15], [.66, .41, 1.60, .25, .175], [.58, .41, 1.34, .235, .175]], ["scapula", "scapula", "humerus", "humerus"], .15),
        Tube("forearm", [[.59, .41, 1.40, .235, .185], [.58, .40, 1.12, .195, .165], [.60, .39, .86, .163, .150], [.61, .385, .62, .148, .142], [.60, .385, .40, .140, .138], [.605, .385, .22, .155, .150], [.625, .385, .10, .180, .172], [.63, .385, .035, .183, .175]],
             ["humerus", "radius", "radius", "cannon", "cannon", "cannon", "hoof", "hoof"], .06),
        Tube("thigh", [[-1.02, .27, 1.78, .40, .24], [-.96, .37, 1.46, .345, .215], [-.88, .39, 1.16, .27, .185], [-.89, .385, .94, .215, .168]], ["femur", "femur", "femur", "tibia"], .15),
        Tube("gaskin", [[-.89, .385, .98, .22, .170], [-.94, .38, .74, .172, .148], [-1.00, .375, .55, .150, .135], [-1.00, .375, .38, .138, .130], [-.985, .375, .20, .147, .140], [-.955, .375, .095, .170, .152], [-.945, .375, .035, .172, .154]],
             ["tibia", "tibia", "metatarsus", "metatarsus", "metatarsus", "toe", "toe"], .06),
        Tube("tail", [[-1.22, 0, 2.08, .09, .09], [-1.37, 0, 1.92, .058, .058], [-1.44, 0, 1.60, .040, .042], [-1.46, 0, 1.24, .029, .032], [-1.465, 0, .92, .023, .023]], ["pelvis", "tail1", "tail1", "tail2", "tail2"], .06),
    ]



# ---- paint: linear colours per vertex -----------------------------------------------------------------

def _mix(a, b, t):
    return a + (b - a) * np.asarray(t)[..., None]


def zebra_paint(B, v, n, rng):
    """Stripes run across the trunk, turn back over the haunch, ring the legs and follow the face."""
    x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
    near = B.near(v)                                     # part name -> (share, place along it)
    turn = np.radians(68) * step(.02, .62, -x) * step(.55, .75, z) * step(-.02, .1, -x)
    across = np.stack([np.cos(turn), 0 * x, np.sin(turn)], 1)
    wave = .082 + .055 * step(.1, .5, -x) * step(.6, .85, z)
    leg = np.zeros(len(v))
    for name in ("forearm", "fore hoof", "gaskin", "hind hoof"):
        leg += near[name][0]
    leg = np.maximum(leg, step(.72, .60, z))
    across = _mix(across, np.array([.12, 0, 1.]), leg)
    wave = wave + (.050 - .012 * step(.5, .2, z) - wave) * leg
    neck = near["neck"][0]
    axis = np.array([.68, 0, .73])
    across, wave = _mix(across, axis, neck), wave + (.066 - wave) * neck
    face = sum(near[k][0] for k in ("head", "jowl", "brow", "cheekbone", "chin", "nostril", "nose hole", "mouth"))
    nose = np.array([.70, 0, -.714])
    deep = np.array([.714, 0, .70])
    along = (x - .9) * .70 - (z - 1.58) * .714                # metres from the poll towards the nose
    top = step(.25, .75, n @ deep)
    cheek = _mix(np.broadcast_to(deep, v.shape), nose, step(.27, .12, along) * .85)
    dirs = _mix(cheek, np.array([0, 1., 0]) * np.sign(v[:, 1:2]), top)
    across, wave = _mix(across, dirs, face), wave + (.027 - wave) * face
    f = stripes(v, n, across, wave, rng)
    return {"stripe": f, "face": face, "leg": leg, "along": along, "shadow": step(.05, .35, -x) * step(.72, .85, z) * (1 - face)}


def zebra_coat(a, v, n):
    x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
    white = _mix(np.array([.66, .59, .49]), np.array([.50, .39, .27]), .45 * step(-.2, .6, fbm(v * 5, 3)) + .35 * step(.55, .1, z))
    black = _mix(np.array([.022, .017, .014]), np.array([.05, .034, .023]), step(-.3, .6, fbm(v * 9, 5)))
    # The face is finer than the mesh the stripes grow on: bands across the cheek that turn along the nose.
    lie, side = (x - .9) * .714 + (z - 1.58) * .70, step(.30, .72, n @ np.array([.714, 0, .70]))
    soft = .006 * fbm(v * 26, 61, 3)
    cheek = np.sin(2 * np.pi * (a["along"] * .9 - .55 * lie + soft) / .032)
    bridge = np.sin(2 * np.pi * (y * (1 + 1.6 * a["along"]) + soft * .6) / .023 + 1.9)
    muzzle = np.sin(2 * np.pi * (lie + .30 * a["along"] + soft) / .024)
    lines = _mix(_mix(cheek[:, None], muzzle[:, None], step(.20, .30, a["along"])), bridge[:, None], side)[:, 0]
    a = {**a, "stripe": a["stripe"] + (lines - a["stripe"]) * step(.35, .65, a["face"])}
    f = a["stripe"] + .07 * fbm(v * 90, 11, 2) + .10 * fbm(v * 13, 12, 2)
    belly = step(-.55, -.9, n[:, 2]) * step(.45, .6, z) * (1 - a["face"])
    dark = step(-.10, .10, f - .10 + .1 * a["leg"] - .9 * belly)
    spine = step(.028, .012, y) * step(.9, 1.1, z) * step(.35, -.1, x) * step(.4, .8, n[:, 2])
    dark = np.maximum(dark, spine)
    c = _mix(white, black, dark)
    c = _mix(c, np.array([.30, .19, .10]), a["shadow"] * .55 * step(-.55, -.85, a["stripe"]) * (1 - dark))
    muzzle = step(.415, .475, a["along"] + .02 * fbm(v * 40, 2)) * step(.4, .7, a["face"])
    c = _mix(c, np.array([.10, .055, .035]), step(.375, .43, a["along"]) * step(.4, .7, a["face"]) * .75)
    c = _mix(c, np.array([.018, .014, .013]), muzzle)
    c = _mix(c, np.array([.02, .016, .014]), step(.036, .024, np.linalg.norm((np.c_[x, y, z] - [1.040, .072, 1.520]) * [.8, 1, 1.2], axis=1)))
    c = _mix(c, np.array([.030, .025, .021]), step(.066, .058, z))                                     # hooves
    return c, np.where(z < .06, .5, .82 - .25 * muzzle)


def giraffe_paint(B, v, n, rng):
    x, z = v[:, 0], v[:, 2]
    near = B.near(v)
    face = sum(near[k][0] for k in ("head", "jowl", "brow", "forehead", "ossicone", "nostril", "nose hole", "mouth"))
    size = .25 - .05 * step(2.4, 4., z) - .15 * step(1.7, 1.0, z) - .04 * step(1., .5, z)
    size = np.maximum(size - .13 * face, .055)
    warp = np.stack([fbm(v * 11 + s, s, 3) for s in (1, 7, 13)], 1)
    j, edge = patches(v + warp * (.42 * size)[:, None], n, size, rng)
    return {"cell": rng.uniform(0, 1, j.max() + 1)[j], "edge": edge, "face": face}


def giraffe_coat(a, v, n):
    z = v[:, 2]
    fine = fbm(v * 34, 4, 3)
    pale = _mix(np.array([.60, .45, .27]), np.array([.68, .56, .39]), step(1.6, .7, z))
    low = step(1.25, .55, z)
    dark = _mix(np.array([.105, .042, .016]), np.array([.21, .095, .036]), np.clip(a["cell"] * .7 + .3 * fine, 0, 1))
    dark = _mix(dark, np.array([.30, .16, .07]), step(.45, .12, a["edge"]) * .55)
    dark = _mix(dark, np.array([.34, .20, .10]), low * .75)
    belly = step(-.6, -.92, n[:, 2]) * step(1.4, 1.6, z)
    patch = step(.17, .205, a["edge"] + .07 * fine + .09 * fbm(v * 17, 9, 2)) * (1 - belly) * step(.14, .28, z)
    c = _mix(pale, dark, patch * (1 - .55 * low))
    along = (v[:, 0] - 1.33) * .79 - (z - 4.42) * .61
    face = a["face"]
    c = _mix(c, np.array([.42, .27, .145]), face * step(.05, .25, along) * .8)
    c = _mix(c, np.array([.16, .115, .08]), face * step(.46, .56, along))
    c = _mix(c, np.array([.035, .024, .018]), step(.046, .031, np.linalg.norm((np.c_[v[:, 0], np.abs(v[:, 1]), z] - [1.478, .09, 4.330]) * [.8, 1, 1.2], axis=1)))
    c = _mix(c, np.array([.03, .022, .018]), step(4.545, 4.575, z) * face)
    c = _mix(c, np.array([.045, .034, .026]), step(.125, .11, z))
    return c, np.where(z < .12, .5, .8)


def elephant_paint(B, v, n, rng):
    near = B.near(v)
    return {"nose": near["proboscis"][0], "at": near["proboscis"][1]}


def elephant_coat(a, v, n):
    """Grey skin under the pale volcanic dust of Amboseli: dust lies on what faces up and on the legs."""
    z = v[:, 2]
    big, fine = fbm(v * 1.6, 1), fbm(v * 14, 5)
    skin = _mix(np.array([.085, .072, .062]), np.array([.135, .115, .097]), step(-.6, .7, fine))
    dust = np.clip(.42 + .22 * n[:, 2] + .30 * big + .06 * fine, 0, 1) * step(.25, .9, z) + step(.9, .1, z) * .55
    c = _mix(skin, np.array([.36, .275, .205]), np.clip(dust, 0, .8))
    c = _mix(c, np.array([.055, .045, .038]), a["nose"] * step(6.3, 8., a["at"]) * .5)
    nails = np.zeros(len(v))
    for cx, cy, r in ((.63, .385, .185), (-.945, .375, .172)):
        ang = np.arctan2(np.abs(v[:, 1]) - cy, v[:, 0] - cx)
        for k in (-1.0, -.5, 0, .5, 1.0):
            nails = np.maximum(nails, step(.17, .13, np.abs(ang - k)) * step(.115, .095, z) * step(.012, .022, z) * step(r * .75, r * .85, np.hypot(v[:, 0] - cx, np.abs(v[:, 1]) - cy)) * step(.35, .30, np.hypot(v[:, 0] - cx, np.abs(v[:, 1]) - cy)))
    c = _mix(c, np.array([.42, .34, .26]), nails * .8)
    c = _mix(c, np.array([.03, .024, .02]), step(.055, .030, np.linalg.norm((np.c_[v[:, 0], np.abs(v[:, 1]), z] - [1.560, .262, 2.205]) * [.8, 1, 1.2], axis=1)) * .8)
    return c, np.full(len(v), .88)


# ---- ears, tusks, hair --------------------------------------------------------------------------------

def _both(v, f, colour, rough, tie):
    """A part of the left side and its mirror image. `tie`: bone -> share, limbs and ears without a side."""
    out = []
    for side, (a, b) in (("L", (v, f)), ("R", mirrored(v, f))):
        out.append((a, b, colour, rough, {(k + side if k == "ear" else k): s for k, s in tie.items()}))
    return out


def zebra_sheets(low):
    nu, nv = (12, 7) if low else (90, 60)
    v, f, uv = ear([.915, .052, 1.625], [-.10, .30, 1.], [.45, .85, .10], .185, .044, nu=nu, nv=nv)
    u, inner = uv[:, 0], uv[:, 2] > 0
    c = np.where(inner[:, None], [.42, .34, .27], [.60, .53, .44])
    c = _mix(c, np.array([.10, .07, .05]), inner * step(.75, .1, np.abs(uv[:, 1])) * step(.75, .3, u) * .8)
    c = _mix(c, np.array([.020, .016, .013]), np.maximum(step(.60, .66, u) * step(.90, .84, u), step(.30, .34, u) * step(.44, .40, u) * ~inner))
    return _both(v, f, c, np.full(len(v), .85), {"ear": np.ones(len(v))})


def giraffe_sheets(low):
    nu, nv = (12, 7) if low else (80, 50)
    v, f, uv = ear([1.325, .075, 4.40], [-.42, 1., .20], [.62, .20, .25], .235, .055, nu=nu, nv=nv, tip=.85)
    inner = uv[:, 2] > 0
    c = np.where(inner[:, None], [.60, .50, .36], [.44, .29, .16])
    c = _mix(c, np.array([.16, .10, .07]), inner * step(.6, 0., np.abs(uv[:, 1])) * .6)
    return _both(v, f, c, np.full(len(v), .85), {"ear": np.ones(len(v))})


def elephant_sheets(low):
    """The ear of the savanna elephant covers the shoulder; its map is a fan between the line on the skull and the rim."""
    nu, nv = (24, 40) if low else (170, 230)
    root, _ = spline(np.array([[1.16, .27, 2.66], [1.12, .33, 2.46], [1.13, .345, 2.24], [1.17, .33, 2.02]]), .002)
    rim, _ = spline(np.array([[1.06, .36, 2.79], [.80, .56, 2.86], [.50, .73, 2.76], [.30, .82, 2.52], [.27, .83, 2.24], [.38, .76, 1.96], [.56, .66, 1.70], [.74, .57, 1.50], [.90, .49, 1.47], [1.02, .42, 1.62], [1.11, .37, 1.84]]), .002)
    pick = lambda line, t: np.stack([np.interp(t, np.linspace(0, 1, len(line)), line[:, k]) for k in range(3)], -1)
    t = np.linspace(0, 1, nv)
    u = np.linspace(0, 1, nu)[:, None, None]
    P = pick(root, t)[None] * (1 - u) + pick(rim, t)[None] * u
    a, b = u[..., 0], t[None]
    q = np.stack(np.broadcast_arrays(a * 3, b * 4, 0 * a), -1).reshape(-1, 3)
    wave = .055 * fbm(q, 21, 2).reshape(nu, nv) * a + .035 * np.sin(b * 17 + 2 * a) * a ** 2 + .05 * np.sin(np.pi * a)
    fold = step(.72, 1., a) * step(.42, .12, b)                               # the upper rim is folded back
    P[..., 1] += wave + .05 * fold
    P[..., 2] -= .05 * fold
    v, f, uv = sheet(P, np.broadcast_to(.040 * (1 - a) + .012, (nu, nv)) * (1 - step(.94, 1., a) * .8))
    big, fine = fbm(v * 3, 5), fbm(v * 26, 8, 3)
    c = _mix(np.array([.16, .130, .104]), np.array([.36, .28, .21]), np.clip(.45 + .5 * big + .3 * fine, 0, 1))
    c = _mix(c, np.array([.30, .20, .155]), step(.6, 1., uv[:, 0]) * .35)
    ears = _both(v, f, c, np.full(len(v), .88), {"ear": step(0., .30, uv[:, 0]), "head": 1 - step(0., .30, uv[:, 0])})
    v, f, along = tube_mesh([[1.60, .150, 1.86, .044], [1.74, .185, 1.62, .044], [1.90, .215, 1.44, .039], [2.07, .225, 1.345, .031], [2.23, .215, 1.33, .020], [2.32, .205, 1.345, .006]], 10 if low else 40, .09 if low else .012)
    c = _mix(np.array([.44, .34, .22]), np.array([.62, .53, .39]), step(.1, .6, along))
    c = c * (1 + .12 * fbm(v * [12, 60, 60], 2, 3))[:, None]
    return ears + _both(v, f, c, np.full(len(v), .42), {"head": np.ones(len(v))})


def zebra_hairs(rng):
    crest, _ = spline(np.array([[.30, 0, 1.262], [.42, 0, 1.315], [.55, 0, 1.415], [.68, 0, 1.520], [.79, 0, 1.612], [.885, 0, 1.665], [.95, 0, 1.655]]), .002)
    at = rng.uniform(0, 1, 2600)
    i = (at * (len(crest) - 1)).astype(int)
    roots = crest[i] + np.c_[np.zeros(len(i)), rng.normal(0, .010, len(i)), np.full(len(i), -.022)]
    d = unit(np.gradient(crest, axis=0))[i]
    up = np.c_[-d[:, 2], 0 * d[:, 0], d[:, 0]]
    length = .125 * step(0, .12, at) * step(1.12, .95, at) + .02
    band = np.sin(at * len(crest) * .002 * 2 * np.pi / .062 + 1.0) > -.05
    c = np.where((band & (length > 0))[:, None], [.020, .015, .012], [.50, .42, .32]) * rng.uniform(.7, 1.15, (len(i), 1))
    mane = hair(roots, up, length, .0085, c, rng, spread=.10)
    foot = np.repeat(roots, 8, 0)
    r = np.c_[rng.normal(-.692, .007, 260), rng.normal(0, .009, 260), rng.uniform(.70, .92, 260)]
    tail = hair(r, np.tile([-.05, 0, -1.], (260, 1)), np.full(260, .30), .010, np.array([.022, .017, .014]) * rng.uniform(.7, 2.2, (260, 1)), rng, spread=.10)
    return [(*mane, foot), (*tail, {"tail2": 1.})]


def giraffe_hairs(rng):
    crest, _ = spline(np.array([[.44, 0, 2.83], [.60, 0, 3.02], [.78, 0, 3.33], [.94, 0, 3.66], [1.08, 0, 3.98], [1.20, 0, 4.24], [1.27, 0, 4.40]]), .002)
    at = rng.uniform(0, 1, 3000)
    i = (at * (len(crest) - 1)).astype(int)
    d = unit(np.gradient(crest, axis=0))[i]
    roots = crest[i] + np.c_[-d[:, 2], 0 * d[:, 0], d[:, 0]] * -.035 + np.c_[0 * at, rng.normal(0, .010, len(i)), 0 * at]
    c = np.array([.20, .085, .035]) * rng.uniform(.6, 1.35, (len(i), 1))
    mane = hair(roots, np.c_[-d[:, 2], 0 * at, d[:, 0]] + d * .25, np.full(len(i), .115), .012, c, rng, spread=.12)
    r = np.c_[rng.normal(-.873, .007, 240), rng.normal(0, .009, 240), rng.uniform(1.34, 1.52, 240)]
    tail = hair(r, np.tile([-.03, 0, -1.], (240, 1)), np.full(240, .52), .013, np.array([.022, .016, .013]) * rng.uniform(.7, 2., (240, 1)), rng, spread=.09)
    return [(*mane, np.repeat(roots, 8, 0)), (*tail, {"tail2": 1.})]


def elephant_hairs(rng):
    r = np.c_[rng.normal(-1.465, .010, 60), rng.normal(0, .012, 60), rng.uniform(.88, 1.05, 60)]
    return [(*hair(r, np.tile([-.05, 0, -1.], (60, 1)), np.full(60, .24), .007, np.array([.02, .016, .014]) * rng.uniform(.7, 2., (60, 1)), rng, spread=.2), {"tail2": 1.})]


# ---- relief: folds in the mesh, pores and hair in the bump ---------------------------------------------

def elephant_relief(a, v, n):
    """Folds of loose skin: rings on the proboscis, creases over the joints, long folds on the flank."""
    z = v[:, 2]
    warp = fbm(v * 3.1, 31, 3)
    ring = np.sin(a["at"] * 2 * np.pi * 5.2 + 3.5 * warp) * a["nose"]
    crease = np.abs(fbm(v * [3.2, 3.2, 13.] + warp[:, None], 7, 3))              # across the legs and the rump
    long = np.abs(fbm(v * [9., 9., 2.6] + 1.5 * warp[:, None], 17, 3))           # down the flank
    legs = step(1.35, .8, z) * (1 - a["nose"])
    skin = 1 - a["nose"]
    groove = lambda q: -step(.10, 0., q)
    return .0055 * ring + .0075 * groove(crease) * np.maximum(legs, .25) * skin + .0075 * groove(long) * (1 - legs) * skin + .0045 * fbm(v * 5, 41, 2)


def body_relief(a, v, n):
    """Muscles and ribs under short hair: shallow, long and uneven."""
    ribs = np.sin(v[:, 0] * 2 * np.pi / (.055 * a["big"]) + 2 * v[:, 2] / a["big"]) if "big" in a else 0
    return .0016 * ribs + .0035 * fbm(v * 7, 51, 3)


def _bump(scale, depth, cracks):
    def nodes(T, bsdf):
        geo = T.nodes.new("ShaderNodeNewGeometry")
        tex = T.nodes.new("ShaderNodeTexVoronoi" if cracks else "ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = scale
        T.links.new(geo.outputs["Position"], tex.inputs["Vector"])
        height = tex.outputs[0]
        if cracks:
            tex.feature = "DISTANCE_TO_EDGE"
            warp = T.nodes.new("ShaderNodeTexNoise"); warp.inputs["Scale"].default_value = scale * .6
            T.links.new(geo.outputs["Position"], warp.inputs["Vector"])
            add = T.nodes.new("ShaderNodeMixRGB"); add.inputs[0].default_value = .045
            T.links.new(geo.outputs["Position"], add.inputs[1]); T.links.new(warp.outputs[1], add.inputs[2]); T.links.new(add.outputs[0], tex.inputs["Vector"])
            ramp = T.nodes.new("ShaderNodeMapRange"); ramp.inputs[2].default_value = .16
            T.links.new(tex.outputs["Distance"], ramp.inputs[0])
            height = ramp.outputs[0]
        else:
            tex.inputs["Detail"].default_value = 4
        b = T.nodes.new("ShaderNodeBump")
        b.inputs["Strength"].default_value = 1
        b.inputs["Distance"].default_value = depth
        T.links.new(height, b.inputs["Height"]); T.links.new(b.outputs[0], bsdf.inputs["Normal"])
    return nodes


KINDS = {
    "zebra": {
        "parts": zebra, "paint": zebra_paint, "coat": zebra_coat, "relief": body_relief, "sheets": zebra_sheets, "hairs": zebra_hairs, "bump": _bump(260, .0022, False),
        "cell": .0085, "cage": .012, "eyes": [((1.040, .067, 1.520), .0200)],
        "joints": {"pelvis": (-.42, 0, 1.08), "spine": (-.10, 0, 1.10), "chest": (.20, 0, 1.08), "neck1": (.40, 0, 1.10), "neck2": (.58, 0, 1.24), "neck3": (.74, 0, 1.40), "head": (.885, 0, 1.55),
                   "tail1": (-.56, 0, 1.16), "tail2": (-.677, 0, .97), "ear": (.915, .052, 1.62),
                   "scapula": (.27, .10, 1.16), "humerus": (.465, .145, .90), "radius": (.33, .135, .74), "cannon": (.372, .12, .42), "hoof": (.362, .12, .155), "foreTip": (.415, .12, 0),
                   "femur": (-.42, .14, 1.0), "tibia": (-.32, .145, .72), "metatarsus": (-.545, .125, .49), "toe": (-.497, .125, .165), "hindTip": (-.442, .125, 0)},
        "gait": {"stride": 1.27, "period": 1.08, "duty": {"fore": .62, "hind": .62}, "phase": {"hind": 0., "fore": .23}, "lift": .085, "roll": 46, "flex": {"fore": 58, "hind": 34}, "blade": 11,
                 "sink": .030, "bob": .008, "nod": 2.6, "sway": {"tail1": (3, 7, 1, 0), "tail2": (4, 10, 1, -.9), "earL": (4, 5, 1, 0), "earR": (4, -5, 1, 1.)}},
        "facts": {"latin": "Equus quagga", "kg": 250}},
    "giraffe": {
        "parts": giraffe, "paint": giraffe_paint, "coat": giraffe_coat, "relief": body_relief, "sheets": giraffe_sheets, "hairs": giraffe_hairs, "bump": _bump(150, .003, False),
        "cell": .016, "cage": .022, "soft": .045, "eyes": [((1.478, .084, 4.330), .027)],
        "joints": {"pelvis": (-.50, 0, 2.18), "spine": (-.08, 0, 2.28), "chest": (.30, 0, 2.35), "neck1": (.55, 0, 2.62), "neck2": (.94, 0, 3.26), "neck3": (1.20, 0, 3.90), "head": (1.34, 0, 4.30),
                   "tail1": (-.74, 0, 2.20), "tail2": (-.86, 0, 1.86), "ear": (1.33, .075, 4.40),
                   "scapula": (.38, .14, 2.58), "humerus": (.61, .195, 2.12), "radius": (.45, .185, 1.86), "cannon": (.50, .17, 1.05), "hoof": (.489, .17, .29), "foreTip": (.575, .17, 0),
                   "femur": (-.52, .17, 1.98), "tibia": (-.38, .18, 1.60), "metatarsus": (-.625, .17, 1.12), "toe": (-.576, .17, .29), "hindTip": (-.49, .17, 0)},
        "gait": {"stride": 2.45, "period": 1.85, "duty": {"fore": .64, "hind": .64}, "phase": {"hind": 0., "fore": .17}, "lift": .15, "roll": 42, "flex": {"fore": 52, "hind": 34}, "blade": 10,
                 "sink": .085, "bob": .014, "nod": 2.4, "sway": {"tail1": (2, 6, 1, 0), "tail2": (4, 10, 1, -.9), "earL": (4, 8, 1, 0), "earR": (4, -8, 1, 1.)}},
        "facts": {"latin": "Giraffa tippelskirchi", "kg": 830}},
    "elephant": {
        "parts": elephant, "paint": elephant_paint, "coat": elephant_coat, "relief": elephant_relief, "sheets": elephant_sheets, "hairs": elephant_hairs, "bump": _bump(30, .0016, True),
        "cell": .018, "cage": .035, "soft": .06, "eyes": [((1.560, .262, 2.205), .027)],
        "joints": {"pelvis": (-.88, 0, 1.95), "spine": (-.25, 0, 2.05), "chest": (.35, 0, 2.02), "neck1": (.80, 0, 2.05), "neck2": (.92, 0, 2.08), "neck3": (1.04, 0, 2.12), "head": (1.14, 0, 2.20),
                   "nose1": (1.62, 0, 1.92), "nose2": (1.80, 0, 1.40), "nose3": (1.81, 0, .84), "nose4": (1.80, 0, .42), "tail1": (-1.27, 0, 2.02), "tail2": (-1.45, 0, 1.45), "ear": (1.14, .33, 2.35),
                   "scapula": (.44, .30, 2.24), "humerus": (.68, .41, 1.64), "radius": (.56, .41, 1.28), "cannon": (.605, .385, .50), "hoof": (.605, .385, .20), "foreTip": (.70, .385, 0),
                   "femur": (-.96, .33, 1.68), "tibia": (-.86, .385, 1.00), "metatarsus": (-1.00, .375, .46), "toe": (-.985, .375, .19), "hindTip": (-.87, .375, 0)},
        "gait": {"stride": 1.75, "period": 1.7, "duty": {"fore": .68, "hind": .68}, "phase": {"hind": 0., "fore": .20}, "lift": .10, "roll": 24, "flex": {"fore": 44, "hind": 30}, "blade": 9,
                 "sink": .095, "bob": .010, "nod": 1.8, "sway": {"nose1": (2.5, 3, 1, 0), "nose2": (4, 4, 1, -.6), "nose3": (6, 4, 1, -1.2), "nose4": (8, 4, 1, -1.8), "tail1": (2, 5, 1, 0), "tail2": (3, 9, 1, -.9), "earL": (0, 9, 1, .4), "earR": (0, -9, 1, .4)}},
        "facts": {"latin": "Loxodonta africana", "kg": 2800}},
}
