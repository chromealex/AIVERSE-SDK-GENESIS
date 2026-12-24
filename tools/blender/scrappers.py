"""The clinkers ("звяки"): small desert folk of our own who gather and trade scrap. Body, clothes, gear, skin weights and moves.

    pip install bpy numpy scipy scikit-image pillow
    python3 tools/blender/scrappers.py OUT [--look 0..3]      the figure at full detail as OUT/clinker-LOOK.blend

They come from nobody's film: a jumping rodent that stands upright, a metre tall, with a long nose, dark wet eyes, large ears laid back
under a hood, long feet, a tufted tail; indigo and undyed cloth with patches. The body is a distance field of tubes (beasts.py). The
clothes are cut as fields round it, opened at hem, cuffs and face, and fall on the body as cloth in Blender, a little too wide, so that the
folds are those of real cloth. Metres, x ahead, y left, z up. Guide: docs/film-planets.md.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import Tube, ball, contour, ear, fbm, field, hair, mirrored, normals, settle, smin, spline, step, tube_mesh, unit  # noqa: E402

C = lambda *x: np.array(x, float)
EYE, EYE_R = C(.114, .0545, .944), .0190
JOINTS = {"pelvis": (-.02, 0, .40), "spine": (-.015, 0, .52), "chest": (-.005, 0, .64), "neck1": (.0, 0, .77), "head": (.02, 0, .85), "ear": (.01, .062, 1.0),
          "arm1": (.0, .105, .725), "arm2": (.0, .175, .585), "hand": (.125, .165, .545), "femur": (-.01, .070, .39), "tibia": (.055, .082, .25), "metatarsus": (-.045, .082, .085), "toe": (.075, .085, .02),
          "tail1": (-.09, 0, .36), "tail2": (-.21, 0, .22), "tail3": (-.35, 0, .16), "tail4": (-.47, 0, .24)}


def body():
    J = JOINTS
    out = [Tube("trunk", [[-.03, 0, .33, .075, .080], [-.03, 0, .42, .105, .112], [-.012, 0, .54, .108, .108], [-.004, 0, .66, .092, .104], [.0, 0, .745, .066, .078], [.006, 0, .80, .050, .052], [.018, 0, .86, .050, .052]],
                ["pelvis", "pelvis", "spine", "chest", "chest", "neck1", "head"], .05),
           ball("skull", (.028, 0, .925), (.098, .088, .086), "head", .04, 8),
           Tube("snout", [[.07, 0, .925, .066, .062], [.125, 0, .908, .047, .043], [.175, 0, .893, .031, .029], [.215, 0, .884, .021, .020], [.236, 0, .882, .015, .015]], "head", .035, egg=.12),
           ball("jaw", (.105, 0, .868), (.075, .017, .024), "head", .025, 10),
           ball("cheek", (.085, .047, .898), (.040, .034, .026), "head", .035),
           ball("brow", (.092, .050, .964), (.040, .012, .020), "head", .035, 12),
           ball("nose pad", (.243, 0, .886), (.013, .012, .0145), "head", .006),
           Tube("arm", [[*J["arm1"], .040, .038], [-.004, .148, .655, .034, .032], [*J["arm2"], .029, .029], [.065, .175, .562, .026, .025], [*J["hand"], .019, .020]], ["arm1", "arm1", "arm2", "arm2", "hand"], .035),
           Tube("palm", [[.12, .165, .545, .017, .021], [.155, .160, .537, .014, .024], [.175, .157, .530, .011, .022]], "hand", .012),
           Tube("thigh", [[-.02, .062, .40, .078, .058], [.02, .078, .33, .062, .048], [.052, .082, .25, .038, .034]], "femur", .05),
           Tube("shin", [[.055, .082, .25, .036, .032], [.01, .082, .17, .027, .025], [-.045, .082, .085, .019, .019]], ["tibia", "tibia", "metatarsus"], .025),
           Tube("foot", [[-.055, .082, .072, .021, .021], [-.03, .083, .042, .021, .022], [.02, .084, .027, .019, .024], [.075, .085, .020, .015, .027]], ["metatarsus", "metatarsus", "metatarsus", "toe"], .02),
           Tube("tail", [[-.07, 0, .385, .042, .040], [-.13, 0, .30, .026, .025], [-.21, 0, .22, .018, .018], [-.29, 0, .172, .015, .015], [-.36, 0, .165, .013, .013], [-.43, 0, .20, .012, .012], [-.47, 0, .25, .010, .010]],
                ["tail1", "tail1", "tail2", "tail2", "tail3", "tail3", "tail4"], .03)]
    for i, a in enumerate((-16, 3, 22)):                                    # toes, the middle one longest
        d, L = C(np.cos(np.radians(a)), np.sin(np.radians(a))), (.062, .078, .060)[i]
        out.append(Tube(f"toe{i}", [[.07 + d[0] * L * t, .085 + d[1] * L * t + (i - 1) * .012 * (1 - t), z, r, r * 1.1] for t, z, r in ((0, .020, .014), (.45, .021, .013), (.8, .013, .0115), (1, .010, .008))], "toe", .012, step=.008))
    for i, (y, L, a) in enumerate(((.142, .045, -6), (.153, .058, -2), (.165, .055, 4))):      # three fingers and a thumb, half closed
        out.append(Tube(f"finger{i}", [[.170, y, .531, .0098, .0098], [.170 + L * .5, y + L * a * .01, .524, .0090, .0090], [.170 + L * .85, y + L * a * .017, .502, .0082, .0082], [.170 + L * .92, y + L * a * .017, .484, .006, .006]], "hand", .008, step=.006))
    out.append(Tube("thumb", [[.135, .147, .538, .010, .010], [.152, .130, .535, .009, .009], [.176, .124, .528, .007, .007]], "hand", .010, step=.006))
    out.append(Tube("mouth", [[.232, 0, .8665, .0022, .012], [.19, .012, .866, .0022, .012], [.145, .030, .872, .0022, .010], [.115, .046, .884, .0018, .006]], "head", .006, cut=True, step=.008))
    out.append(ball("nostril", (.2545, .0065, .885), (.0032, .0030, .0024), "head", .003, cut=True))
    out.append(ball("socket", tuple(EYE + C(.004, .008, .001)), (.021, .0165, .019), "head", .010, cut=True))
    return out


# ---- cut of the clothes: a field round the body, then an opening ----------------------------------------

ROBE = lambda: [Tube("robe", [[-.022, 0, .10, .205, .215], [-.022, 0, .20, .185, .195], [-.022, 0, .32, .160, .168], [-.018, 0, .43, .132, .137], [-.014, 0, .485, .121, .124], [-.010, 0, .54, .132, .134], [0, 0, .66, .122, .130], [0, 0, .745, .085, .098], [.004, 0, .80, .066, .070], [.010, 0, .86, .064, .068]], "chest", .05),
                Tube("sleeve", [[-.004, .095, .725, .062, .058], [-.004, .148, .655, .060, .056], [.004, .180, .585, .062, .056], [.065, .180, .555, .066, .058], [.125, .170, .535, .074, .062], [.160, .165, .528, .076, .064]], "arm1", .04)]
HOOD = lambda: [Tube("cape", [[-.012, 0, .600, .190, .222], [-.010, 0, .66, .172, .205], [-.004, 0, .735, .128, .152], [.0, 0, .79, .096, .104], [.012, 0, .84, .096, .098], [.02, 0, .90, .118, .112], [.012, 0, .96, .118, .110], [.0, 0, 1.01, .085, .080]], "head", .05),
                Tube("brim", [[.03, 0, .93, .116, .108], [.085, 0, .938, .104, .098], [.150, 0, .948, .098, .092]], "head", .04),
                Tube("ears", [[.045, .052, .985, .040, .030], [-.010, .068, 1.000, .050, .034], [-.075, .076, .965, .044, .030], [-.115, .072, .900, .030, .024]], "head", .06)]      # they lie back under the cloth


def evened(v, f, rounds, back=-.52):
    """Smooths without shrinking; the rim of an opening stays."""
    k = f.shape[1]
    e = np.sort(np.concatenate([f[:, [i, (i + 1) % k]] for i in range(k)]), 1)
    e, n = np.unique(e, axis=0, return_counts=True)
    rim = np.zeros(len(v), bool); rim[e[n == 1].ravel()] = True
    deg = np.bincount(e.ravel(), minlength=len(v)).astype(float)
    for i in range(2 * rounds):
        s = np.stack([np.bincount(e[:, 0], v[e[:, 1], a], len(v)) + np.bincount(e[:, 1], v[e[:, 0], a], len(v)) for a in range(3)], 1) / np.maximum(deg, 1)[:, None]
        v = v + np.where(rim, 0, .5 if i % 2 == 0 else back)[:, None] * (s - v)
    return v


def cut(parts, cell, keep):
    """The skin of a field as even squares, without the faces outside `keep`: cloth of uneven triangles crumples like paper."""
    import bpy
    v, f = contour(parts, cell * .8)
    m = bpy.data.meshes.new("cut")
    m.from_pydata(v.tolist(), [], f.tolist())
    o = bpy.data.objects.new("cut", m)
    bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o
    m.remesh_voxel_size = cell
    m.use_remesh_fix_poles = True
    bpy.ops.object.voxel_remesh()
    m = o.data
    v = np.empty(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("co", v)
    f = np.empty(len(m.loops), np.int32); m.loops.foreach_get("vertex_index", f)
    v, f = v.reshape(-1, 3).astype(float), f.reshape(-1, 4)
    bpy.data.objects.remove(o)
    v = settle(parts, evened(v, f, 6), 1)
    if len(f) and np.mean(np.sum(np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]) * (v[f].mean(1) - v.mean(0)), 1)) < 0:
        f = f[:, ::-1]
    f = f[keep(v[f].mean(1))]
    used = np.unique(f)
    at = np.full(len(v), -1); at[used] = np.arange(len(used))
    v, f = v[used], at[f]
    # The scissors go straight: the rim of an opening is evened out along itself.
    e = np.sort(np.concatenate([f[:, [i, (i + 1) % 4]] for i in range(4)]), 1)
    e, n = np.unique(e, axis=0, return_counts=True)
    e = e[n == 1]
    for _ in range(40):
        s, k = np.zeros_like(v), np.zeros(len(v))
        for a, b in ((0, 1), (1, 0)):
            np.add.at(s, e[:, a], v[e[:, b]]); np.add.at(k, e[:, a], 1)
        r = k > 0
        v[r] = .5 * v[r] + .5 * s[r] / k[r][:, None]
    return v, f


def pleats(v, seed, n, depth, top, low, middle=(-.02, 0)):
    """Folds a wide cloth is laid in below `top` before it falls; they deepen towards `low`."""
    d = v[:, :2] - middle
    a = np.arctan2(d[:, 1], d[:, 0])
    ring = np.c_[np.cos(a), np.sin(a)]
    w = fbm(np.c_[ring * 1.3, v[:, 2] * 1.5], seed, 2)
    q = np.sin(a * n + 5 * w) + .45 * np.sin(a * n * 1.7 + 9 * w + seed)
    out = v.copy()
    out[:, :2] += ring * (depth * step(top, low, v[:, 2]) ** .8 * q)[:, None]
    return out


def robe(cell):
    def keep(m):
        side = np.abs(m[:, 1])
        cuff = (m[:, 0] > .158) & (side > .06) & (m[:, 2] > .42) & (m[:, 2] < .62)
        return (m[:, 2] > .135) & (m[:, 2] < .845) & ~cuff
    v, f = cut(ROBE(), cell, keep)
    arm = step(.12, .16, np.abs(v[:, 1])) * step(.40, .46, v[:, 2])
    skirt = pleats(v, 4, 13, .026, .47, .16)
    chest = pleats(v, 9, 15, .007, .72, .52)
    out = np.where(v[:, 2:] < .485, skirt, chest)
    return v + (out - v) * (1 - arm)[:, None], f


def hood(cell):
    def keep(m):
        face = (m[:, 0] > .150 - .10 * step(.90, .82, m[:, 2])) & (m[:, 2] > .81)
        return (m[:, 2] > .615 + .05 * step(.05, .20, np.abs(m[:, 1])) - .05 * step(.0, .16, m[:, 0])) & ~face
    v, f = cut(HOOD(), cell, keep)
    return pleats(v, 7, 9, .016, .79, .64), f


class Studio:
    def __init__(self):
        import bpy
        self.bpy = bpy
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.scene = bpy.context.scene

    def mesh(self, name, v, f, smooth=True):
        m = self.bpy.data.meshes.new(name)
        f = np.asarray(f)
        k = f.shape[1]
        m.vertices.add(len(v)); m.vertices.foreach_set("co", np.asarray(v, np.float32).ravel())
        m.loops.add(f.size); m.loops.foreach_set("vertex_index", f.astype(np.int32).ravel())
        m.polygons.add(len(f)); m.polygons.foreach_set("loop_start", np.arange(len(f), dtype=np.int32) * k)
        m.update(); m.validate()
        if smooth:
            m.shade_smooth()
        o = self.bpy.data.objects.new(name, m)
        self.scene.collection.objects.link(o)
        return o

    def points(self, o):
        v = np.empty(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get("co", v)
        return v.reshape(-1, 3).astype(float)

    def drape(self, name, v, f, solids, pin, frames, more, mass=.25, stiff=.6, thick=.004):
        """Lets cloth fall on the solids. pin: share 0..1 of holding on per point; more: how much too wide the cloth is cut."""
        bpy = self.bpy
        o = self.mesh(name, v, f)
        g = o.vertex_groups.new(name="pin")
        for i in np.flatnonzero(pin > .01):
            g.add([int(i)], float(pin[i]), "REPLACE")
        for s, d in solids:
            if "Collision" not in s.modifiers:
                s.modifiers.new("Collision", "COLLISION")
            s.collision.thickness_outer = d; s.collision.cloth_friction = 12; s.collision.damping = .6
        m = o.modifiers.new("Cloth", "CLOTH")
        q = m.settings
        q.quality = 6; q.mass = mass; q.air_damping = 2.5
        q.tension_stiffness = q.compression_stiffness = 18; q.shear_stiffness = 6; q.bending_stiffness = stiff
        q.tension_damping = q.compression_damping = 12; q.bending_damping = .8
        q.vertex_group_mass = "pin"; q.pin_stiffness = 1; q.shrink_min = -more; q.shrink_max = -more
        c = m.collision_settings
        c.use_collision = True; c.distance_min = thick; c.collision_quality = 3; c.use_self_collision = True; c.self_distance_min = thick * .8; c.self_friction = 6
        S = self.scene
        S.frame_start, S.frame_end = 1, frames
        m.point_cache.frame_end = frames
        for i in range(1, frames + 1):
            S.frame_set(i)
        done = o.evaluated_get(bpy.context.evaluated_depsgraph_get())
        a = np.empty(len(v) * 3, np.float32); done.data.vertices.foreach_get("co", a)
        bpy.data.objects.remove(o)
        S.frame_set(1)
        return a.reshape(-1, 3).astype(float)

# ---- paint, gear, fur -------------------------------------------------------------------------------------

mix = lambda a, b, t: np.asarray(a) + (np.asarray(b) - np.asarray(a)) * np.asarray(t)[..., None]
SAND = C(.46, .31, .17)
LOOKS = [  # robe, stripe, hood, lining and cord, patches, fur of the back, belly
    dict(name="indigo", robe=C(.50, .43, .32), stripe=C(.055, .085, .17), hood=C(.030, .060, .150), cord=C(.55, .27, .055), patch=[C(.30, .065, .035), C(.06, .13, .16), C(.46, .27, .07)], back=C(.40, .235, .105), belly=C(.72, .61, .46), tall=1.),
    dict(name="madder", robe=C(.33, .30, .24), stripe=C(.26, .05, .03), hood=C(.27, .052, .032), cord=C(.05, .15, .17), patch=[C(.05, .09, .18), C(.50, .36, .14), C(.12, .16, .09)], back=C(.25, .17, .105), belly=C(.60, .52, .42), tall=.92),
    dict(name="saffron", robe=C(.10, .15, .17), stripe=C(.52, .44, .30), hood=C(.50, .25, .045), cord=C(.04, .07, .15), patch=[C(.28, .06, .04), C(.48, .42, .32), C(.05, .10, .19)], back=C(.52, .36, .20), belly=C(.80, .72, .58), tall=1.08),
    dict(name="verdigris", robe=C(.44, .33, .20), stripe=C(.05, .15, .14), hood=C(.055, .17, .155), cord=C(.48, .40, .28), patch=[C(.42, .18, .05), C(.30, .06, .05), C(.06, .08, .17)], back=C(.30, .27, .235), belly=C(.70, .66, .60), tall=.84)]


def rounded(v, middle=(-.015, 0)):
    """Metres round the body and up: how the threads of a cloth run."""
    d = v[:, :2] - middle
    return np.c_[np.arctan2(d[:, 1], d[:, 0]) * .17, v[:, 2]]


def sewn(q, rest, look, rng, places):
    """Patches with stitches. Returns share, colour, relief."""
    share, colour, relief = np.zeros(len(q)), np.zeros((len(q), 3)), np.zeros(len(q))
    for i, (u, z, w, h, a) in enumerate(places):
        c, s = np.cos(a), np.sin(a)
        d = q - [u, z]
        x, y = d[:, 0] * c + d[:, 1] * s, -d[:, 0] * s + d[:, 1] * c
        x, y = x + .003 * fbm(rest * 30, 40 + i, 2), y + .003 * fbm(rest * 30, 60 + i, 2)
        e = np.minimum(w - np.abs(x), h - np.abs(y))
        on = step(-.0008, .0008, e)
        along = np.where(w - np.abs(x) < h - np.abs(y), y, x)
        stitch = step(.0022, .0010, np.abs(e - .0055)) * step(-.1, .35, np.sin(along * 2 * np.pi / .0105))
        tone = look["patch"][i % len(look["patch"])] * (1 + .25 * fbm(rest * 18, 80 + i, 3))[:, None]
        tone = mix(tone, C(.62, .54, .40), stitch)
        colour = np.where(on[:, None] > .5, tone, colour)
        share = np.maximum(share * (1 - on), on)
        relief = np.where(on > 0, .0016 * on + .0011 * stitch - .0008 * step(.004, 0, np.abs(e - .0055)), relief)
    return share, colour, relief


def worn(c, v, n, rest, seed, dirt=1.):
    """Sun, sweat and sand: pale on the ridges, sand in from the hem and the folds."""
    big, mid, fine = fbm(rest * 5, seed, 3), fbm(rest * 22, seed + 1, 3), fbm(rest * 90, seed + 2, 2)
    c = c * (1 + .20 * big + .14 * mid + .10 * fine)[:, None]
    c = mix(c, c.mean(1, keepdims=True) * .55 + c * .45 + .055, .34 * np.clip(n[:, 2] * .8 + .35 * big, 0, 1))
    c = mix(c, SAND * .80, np.clip(dirt * (.62 * step(.34, .13, v[:, 2] + .07 * big + .03 * mid) + .16 * step(.1, .6, mid) + .20 * np.clip(n[:, 2], 0, 1) * step(-.2, .5, big)), 0, .8))
    return np.clip(c, .004, .9)


def cloth_paint(kind, look, v, n, rest, rim, rng):
    q = rounded(rest)
    a = q[:, 0] / .17
    if kind == "robe":
        arm = (np.abs(rest[:, 1]) > .135) & (rest[:, 2] > .42)
        line = lambda x, at, w: step(w, w * .7, np.abs(x - at))
        band = lambda x: np.maximum.reduce([line(x, .012, .0045), line(x, .030, .0085), line(x, .047, .0025), line(x, .056, .0025)])
        c = np.tile(look["robe"], (len(v), 1))
        c = mix(c, look["stripe"], np.where(arm, band(.158 - rest[:, 0]), band(rest[:, 2] - .135)) * .92)
        up = np.maximum(line(np.abs(a), .30, .035), line(np.abs(a), .42, .014)) * ~arm * step(.19, .195, rest[:, 2])
        c = mix(c, look["stripe"], up * .85)
        s, pc, relief = sewn(q, rest, look, rng, [(-.095, .30, .036, .043, .12), (.118, .235, .030, .026, -.2), (.31, .33, .05, .04, .1), (-.36, .24, .04, .05, -.1), (.02, .60, .02, .02, .2)])
        s = s * ~arm
    else:
        c = np.tile(look["hood"], (len(v), 1))
        s, pc, relief = sewn(q, rest, look, rng, [(-.115, .705, .028, .023, .25), (.20, .69, .034, .030, -.15), (.40, .90, .034, .042, .1), (.215, .955, .021, .027, .35)])
    c = mix(c, pc, s)
    hem = step(.0095, .0085, rim)
    c = mix(c, look["cord"] if kind == "hood" else c * .8, hem * (.9 if kind == "hood" else .5))
    relief = relief * s + .0012 * hem - .0012 * step(.0022, 0, np.abs(rim - .0095))
    relief = relief + .0011 * fbm(rest * 60, 5, 2)
    return worn(c, v, n, rest, 11 if kind == "robe" else 23, 1. if kind == "robe" else .55), relief


def body_paint(look, v, n, parts):
    """Fur seen from afar, bare nose, lips, fingers; strips of cloth wound round the shins."""
    x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
    big, mid, fine = fbm(v * 9, 3, 3), fbm(v * 40, 4, 3), fbm(v * 160, 5, 2)
    head = z > .80
    low = np.where(head, step(.905, .868, z + .012 * big), step(-.03, .05, x) * step(.2, .3, z))
    c = mix(np.tile(look["back"], (len(v), 1)), look["belly"], np.clip(low, 0, 1))
    c = mix(c, look["belly"] * 1.05, head * step(.019, .010, np.abs(np.hypot((x - .125) * .9, z - .985) - 0)) * .75)
    dark = look["back"] * .22
    c = mix(c, dark, head * .85 * step(.030, .017, np.hypot(x - EYE[0], (z - EYE[2]) * 1.1)) * step(.03, .045, y))      # rings of the eyes
    c = mix(c, dark, head * .80 * step(.013, .004, np.abs(z - (.925 - (x - .13) * .30))) * step(.12, .15, x) * step(.225, .20, x) * step(.008, .018, y))      # a stripe to the nose
    c = c * (1 + .18 * mid + .16 * fine)[:, None]
    nose = step(.2325, .2365, x) * head
    c = mix(c, C(.045, .026, .024), nose)
    lip = head * step(.0050, .0018, np.abs(z - (.866 + .012 * step(.17, .11, x)))) * step(.105, .13, x)
    c = mix(c, C(.10, .045, .035), lip * .8)
    skin = C(.30, .165, .11) * (1 + .22 * mid + .2 * fine)[:, None]
    hand = step(.105, .135, x) * (z > .45) * (z < .58)
    foot = step(.030, .022, z) * .7 + step(.12, .14, x) * (z < .05) * .5
    c = mix(c, skin, np.clip(hand + foot, 0, 1))
    t = (v[:, 2] - .10) / .017 + .15 * np.arctan2(v[:, 1] - np.sign(v[:, 1]) * .082, v[:, 0]) + .3 * big
    wrap = step(.055, .062, z) * step(.225, .215, z) * (x > -.1) * (x < .09)
    edge = np.abs(t - np.round(t))
    c = mix(c, mix(np.tile(C(.40, .33, .23), (len(v), 1)) * (1 + .2 * mid + .2 * fine)[:, None], C(.12, .08, .05), step(.10, .02, edge) * .7), wrap)
    c = mix(c, SAND * .8, .5 * step(.10, .0, z + .03 * mid))
    rough = mix(mix(np.full((len(v), 1), .82), [.28], nose), [.62], np.clip(hand, 0, 1) * .9)[:, 0]
    d = np.linalg.norm(np.c_[x - EYE[0], (y - EYE[1]) * .55, (z - EYE[2]) * 1.2], axis=1) / EYE_R
    relief = head * .0052 * np.exp(-((d - 1.02) / .20) ** 2) - head * .0018 * np.exp(-((d - 1.42) / .14) ** 2)
    pads = np.abs(np.sin(x * 2 * np.pi / .011 + 2 * big))
    relief = relief + wrap * (.0040 + .0016 * step(0, .35, edge)) - hand * .0009 * step(.25, 0., pads) + nose * .0004 * fbm(v * 500, 6, 2) - .0008 * lip
    fluff = np.clip(1 - np.clip(hand + foot, 0, 1) - wrap - nose - lip - head * step(1.35, 1.12, d), 0, 1)
    return np.clip(c, .004, .9), rough, relief, fluff


def solid(parts, cell):
    v, f = contour(parts, cell)
    return settle(parts, v, 1), f


def lathe(axis_at, axis, profile, sides=40):
    """profile: (radius, along). Closed at both ends if the radii go to nothing."""
    axis = unit(axis)
    a = unit(np.cross(axis, [.3, 1, .2])); b = np.cross(axis, a)
    t = np.arange(sides) / sides * 2 * np.pi
    P = np.asarray(profile, float)
    v = np.asarray(axis_at) + P[:, None, 1:2] * axis + P[:, None, :1] * (np.cos(t)[None, :, None] * a + np.sin(t)[None, :, None] * b)
    i = np.arange(len(P) * sides).reshape(len(P), sides); j = np.roll(i, -1, 1)
    return v.reshape(-1, 3), np.concatenate([np.stack([i[:-1], j[:-1], j[1:]], -1).reshape(-1, 3), np.stack([i[:-1], j[1:], i[1:]], -1).reshape(-1, 3)])


def cog(at, axis, r, teeth, thick):
    axis = unit(axis); a = unit(np.cross(axis, [.2, 1, .1])); b = np.cross(axis, a)
    n = teeth * 8
    t = np.arange(n) / n * 2 * np.pi
    rim = r * (1 + .11 * np.tanh(4 * np.sin(t * teeth)))
    rows = [(rim * 0 + r * .28, -thick), (rim * 0 + r * .30, -thick * 1.2), (rim * 0 + r * .48, -thick * 1.2), (rim * 0 + r * .52, -thick * .55), (rim * 0 + r * .78, -thick * .55), (rim * 0 + r * .82, -thick), (rim * .985, -thick), (rim, -thick * .85)]
    rows = rows + [(q, -h) for q, h in rows[::-1]] + [rows[0]]
    v = np.concatenate([np.asarray(at) + axis * h + (q * np.cos(t))[:, None] * a + (q * np.sin(t))[:, None] * b for q, h in rows])
    i = np.arange(len(rows) * n).reshape(len(rows), n); j = np.roll(i, -1, 1)
    return v, np.concatenate([np.stack([i[:-1], j[:-1], j[1:]], -1).reshape(-1, 3), np.stack([i[:-1], j[1:], i[1:]], -1).reshape(-1, 3)])


def outside(mesh, z, angles, off, middle=(-.012, 0)):
    """Points just outside a draped cloth at the height z (a number or one per angle), as seen from its axis."""
    out = []
    for a, h in zip(angles, np.broadcast_to(z, len(angles))):
        d = C(np.cos(a), np.sin(a))
        q = mesh[(np.abs(mesh[:, 2] - h) < .014)]
        e = q[:, :2] - middle
        near = np.abs(e @ C(-d[1], d[0])) < .018
        r = (e @ d)[near & (e @ d > 0)]
        out.append([*(np.asarray(middle) + d * (np.percentile(r, 92) + off)), h])
    return np.array(out)


LEATHER, BRASS, IRON, COPPER, WOOD = C(.105, .045, .020), C(.62, .40, .13), C(.23, .215, .20), C(.60, .26, .12), C(.24, .13, .06)


def gear(look, robe_v):
    """What a clinker carries: (vertices, faces, colour, roughness, metal, bone). Metal rings on the belt gave them their name."""
    out = []
    add = lambda m, c, r, k, bone: out.append((m[0], m[1], c, r, k, bone))
    body_only = robe_v[~((np.abs(robe_v[:, 1]) > .130) & (robe_v[:, 2] > .43))]
    turn = np.linspace(-np.pi, np.pi, 49)
    P = outside(body_only, .487, turn, .004); P[-1] = P[0]
    for k in range(3):
        P[1:-1] = .5 * P[1:-1] + .25 * (P[:-2] + P[2:])
    d = unit(np.gradient(P, axis=0)); o = np.cross(d, C(0, 0, 1))
    sec = [(.000, -.017), (.0045, -.015), (.0055, 0), (.0045, .015), (.000, .017), (-.004, 0)]
    v = np.concatenate([P + o * a + C(0, 0, 1) * b for a, b in sec]); n = len(P)
    i = np.arange(len(sec) * n).reshape(len(sec), n); j = np.roll(i, -1, 0)
    add((v, np.concatenate([np.stack([i[:, :-1], i[:, 1:], j[:, 1:]], -1).reshape(-1, 3), np.stack([i[:, :-1], j[:, 1:], j[:, :-1]], -1).reshape(-1, 3)])), LEATHER, .55, 0, "pelvis")
    at = lambda a, z, off=.008: outside(body_only, z, [a], off)[0]
    facing = lambda a: C(np.cos(a), np.sin(a), 0)
    add(lathe(at(0, .487, .006), facing(0), [(.0, -.002), (.027, -.002), (.028, .002), (.024, .004), (.019, .0025), (.010, .003), (.007, .006), (.0, .007)]), BRASS, .30, 1, "pelvis")
    for i, a in enumerate((-.42, -.56, -.68, .40, .52)):                  # washers and nuts on thongs: they clink at every step
        p, L = at(a, .478, .010), (.055, .075, .050, .060, .082)[i]
        add(tube_mesh([[*p, .0016], [*(p + C(.002, 0, -L * .6)), .0016], [*(p + C(.003, 0, -L)), .0016]], 8, .01)[:2], LEATHER * .7, .8, 0, "pelvis")
        r = (.016, .012, .019, .013, .015)[i]
        add(lathe(p + C(.004, 0, -L - r * .8), unit(facing(a) + C(0, (-1) ** i * .5, .1)), [(r * .5, -.0018), (r, -.0018), (r * 1.02, 0), (r, .0018), (r * .5, .0018), (r * .48, 0), (r * .5, -.0018)], 28), (BRASS, IRON, COPPER, IRON, BRASS)[i], .38, 1, "pelvis")
    for a, z, size in ((1.12, .432, (.036, .044, .030)), (-1.10, .437, (.030, .036, .025))):      # pouches with flaps
        c = at(a, z, size[2] * .75); f, s = facing(a), C(-np.sin(a), np.cos(a), 0)
        g = np.stack(np.meshgrid(np.linspace(-1, 1, 25), np.linspace(-1, 1, 25), indexing="ij"), -1).reshape(-1, 2)
        for part, (k, up, thick) in enumerate(((1., 0., 1.), (1.06, .42, 1.10))):
            t, w = np.meshgrid(np.linspace(0, np.pi, 26), np.linspace(-np.pi, np.pi, 53), indexing="ij")
            e = .45 if part == 0 else .5
            sp = lambda q, m: np.sign(q) * np.abs(q) ** m
            X, Y, Z = sp(np.sin(t), e) * sp(np.cos(w), e), sp(np.sin(t), e) * sp(np.sin(w), e), sp(np.cos(t), .7)
            Z = Z * (1 if part == 0 else .56) + up
            q = c + (X * size[0] * k * (1 - .10 * Z))[..., None] * s + (Y * size[2] * thick)[..., None] * f + (Z * size[1])[..., None] * C(0, 0, 1)
            i = np.arange(t.size).reshape(t.shape)
            fs = np.concatenate([np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:]], -1).reshape(-1, 3), np.stack([i[:-1, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 3)])
            q = q.reshape(-1, 3)
            add((q, fs), (C(.17, .080, .036), LEATHER)[part], .6, 0, "pelvis")
        add(lathe(c + f * size[2] * 1.08 + C(0, 0, -.001), f, [(0, 0), (.0065, 0), (.006, .003), (0, .005)], 20), BRASS, .33, 1, "pelvis")
    # A sack on the back, a rolled mat over it, a kettle, a pipe and a big cog tied to it.
    sack = [Tube("sack", [[-.185, 0, .47, .052, .080], [-.205, 0, .54, .068, .102], [-.200, 0, .63, .062, .094], [-.180, 0, .70, .036, .056]], "chest", .04)]
    sv, sf = solid(sack, .006)
    sn = normals(sv, sf); sv = sv + sn * (.0045 * fbm(sv * 14, 3, 3) + .003 * fbm(sv * 45, 4, 2))[:, None]
    add((sv, sf), C(.24, .185, .115), .9, 0, "chest")
    t = np.linspace(0, 1, 150); s_ = .012 + .024 * t; w = t * 2 * np.pi * 3.6
    spiral = np.c_[s_ * np.cos(w), s_ * np.sin(w)]; spiral = np.r_[spiral, (spiral * (1 - .0032 / np.hypot(*spiral.T))[:, None])[::-1]]
    m = len(spiral); ys = np.linspace(-.165, .165, 34)
    v = np.concatenate([np.c_[spiral[:, 0] * (1 + .03 * np.sin(40 * y)) - .185, np.full(m, y), spiral[:, 1] + .742 - .10 * y * y * 6 * .2] for y in ys])
    i = np.arange(len(ys) * m).reshape(len(ys), m); j = np.roll(i, -1, 1)
    f = np.concatenate([np.stack([i[:-1], j[1:], j[:-1]], -1).reshape(-1, 3), np.stack([i[:-1], i[1:], j[1:]], -1).reshape(-1, 3)])
    h = m // 2
    for row, flip in ((i[0], 1), (i[-1], 0)):
        a, b, c_, d_ = row[:h - 1], row[1:h], row[::-1][1:h], row[::-1][:h - 1]
        q = np.concatenate([np.stack([a, b, c_], 1), np.stack([a, c_, d_], 1)]); f = np.concatenate([f, q[:, ::-1] if flip else q])
    band = np.isin(np.round((v[:, 1] + .165) / .01).astype(int) % 9, (0, 1, 2))[:, None]
    out.append((v, f, np.where(band, look["cord"] * .8, look["patch"][1] * 1.2 + .03), .92, 0, "chest"))
    for y in (-.10, .10):
        r = np.linspace(0, 2 * np.pi, 40); add(tube_mesh(np.c_[-.185 + .041 * np.cos(r), y + 0 * r, .738 + .041 * np.sin(r), 0 * r + .0032], 8, .01)[:2], LEATHER, .6, 0, "chest")
    K = C(-.235, .122, .545)
    add(lathe(K, C(-.12, .15, 1), [(0, -.045), (.030, -.045), (.043, -.036), (.050, -.012), (.048, .010), (.034, .030), (.026, .034), (.027, .038), (.020, .043), (.007, .047), (.005, .052), (.009, .057), (.006, .063), (0, .064)], 44), COPPER, .34, 1, "chest")
    add(tube_mesh([[*(K + C(-.03, .025, -.01)), .012], [*(K + C(-.055, .045, .005)), .009], [*(K + C(-.066, .055, .035)), .006]], 16, .004)[:2], COPPER, .36, 1, "chest")
    r = np.linspace(-.1, np.pi + .1, 24); add(tube_mesh(np.c_[K[0] + .040 * np.cos(r), K[1] + 0 * r, K[2] + .030 + .042 * np.sin(r), 0 * r + .0026], 8, .006)[:2], IRON, .5, 1, "chest")
    add(cog((-.285, -.035, .575), (-1, -.12, .15), .062, 14, .008), IRON, .48, 1, "chest")
    A, B = C(-.225, -.125, .42), C(-.200, -.105, .86)
    pipe = tube_mesh([[*A, .0125], [*mix(A, B, C(.5))[0], .0125], [*B, .0125]], 24, .02)[:2]; add(pipe, C(.30, .17, .10), .62, .7, "chest")
    for e, k in ((A, 0), (B, 1), (mix(A, B, C(.72))[0], 1)):
        add(lathe(e, B - A, [(.0100, -.012), (.0165, -.012), (.0175, -.009), (.0175, .009), (.0165, .012), (.0100, .012), (.0095, -.012)], 26), BRASS * .8, .42, 1, "chest")
    for side in (1, -1):      # straps over the shoulders, under the cape in front
        q = np.array([[-.150, .075 * side, .70], [-.10, .080 * side, .775], [-.02, .082 * side, .785], [.055, .078 * side, .735], [.098, .066 * side, .64], [.112, .062 * side, .55]])
        add(tube_mesh(np.c_[q, np.full(len(q), .008)], 10, .01)[:2], LEATHER, .6, 0, "chest")
    # In the hands: a small cog just found, and the tool that took it out.
    add(cog((.188, .118, .505), (.25, -.75, .6), .034, 11, .0055), BRASS, .36, 1, "handL")
    a, b = C(.160, -.128, .470), C(.200, -.165, .640)
    add(tube_mesh([[*a, .0085], [*mix(a, b, C(.2))[0], .0105], [*mix(a, b, C(.42))[0], .0085], [*mix(a, b, C(.46))[0], .0040], [*mix(a, b, C(.98))[0], .0036], [*b, .0015]], 20, .004)[:2], WOOD, .55, 0, "handR")
    c = mix(a, b, C(.47))[0]
    add(tube_mesh([[*c, .0044], [*mix(a, b, C(.97))[0], .0040], [*b, .0060]], 14, .01)[:2], IRON, .32, 1, "handR")
    return out


def coat_locks(look, v, f, n, fluff, colour, rng, count):
    """Blades of fur that lie back from the nose, down the neck, along the tail; long at the cheeks; a brush at the end of the tail; whiskers."""
    c = v[f]
    area = np.linalg.norm(np.cross(c[:, 1] - c[:, 0], c[:, 2] - c[:, 0]), axis=1) * fluff[f].mean(1)
    mid = c.mean(1)
    seen = np.where(mid[:, 2] > .81, 1.6, np.where(mid[:, 2] < .30, 1., .25)) * np.where((mid[:, 2] > .81) & (mid[:, 0] > .02), 2., 1)
    area = area * seen * ((mid[:, 2] > .81) | (mid[:, 2] < .30) | (mid[:, 0] < -.12))      # none under the clothes, it would stick out
    k = rng.choice(len(f), count, p=area / area.sum())
    b = rng.dirichlet((1, 1, 1), count)
    p, m, q = (c[k] * b[..., None]).sum(1), unit((n[f][k] * b[..., None]).sum(1)), (colour[f][k] * b[..., None]).sum(1)
    x, z = p[:, 0], p[:, 2]
    head, tail = z > .81, (x < -.10) & (z < .36)
    lie = np.where(head[:, None], unit(np.c_[-(x * 0 + 1), np.sign(p[:, 1]) * .35 * step(.2, .08, x), -.35 - .5 * step(.93, .87, z)]), np.where(tail[:, None], unit(np.c_[-1 + 0 * x, 0 * x, np.where(x < -.36, 1.2, -.5)]), C(0, 0, -1)))
    d = lie - m * np.sum(lie * m, 1, keepdims=True)
    eye = np.linalg.norm(np.c_[x - EYE[0], np.abs(p[:, 1]) - EYE[1], z - EYE[2]], axis=1)
    long = np.where(head, .0045 + .0125 * step(.20, .07, x) * step(.022, .055, eye) + .008 * step(.90, .86, z) * step(.13, .06, x), .010)
    long = np.where(tail, .010 + .060 * step(-.34, -.45, x), long)
    tint = q * rng.uniform(.62, 1.40, (count, 1))
    fur = hair(p - m * .0008, unit(d) + m * (.30 + .10 * tail[:, None]), long, np.where(tail, .0013, .0010).mean(), tint, rng, droop=.12, spread=.13)
    r, w, L = [], [], []
    for side in (1, -1):
        for i in range(13):
            r.append([.185 + .008 * (i % 5), side * .022, .893 + .0045 * (i // 5)]); w.append([.35 - .12 * (i % 5), side, .30 - .16 * (i % 4)]); L.append(rng.uniform(.06, .12))
    whisk = hair(np.array(r), unit(np.array(w)), np.array(L), .0007, np.tile(C(.10, .07, .05), (len(r), 1)), rng, droop=.25, spread=.05, seg=8)
    return fur, whisk


def rims(v, f):
    """Distance of every point to the nearest rim of an open cloth."""
    from scipy.spatial import cKDTree
    k = f.shape[1]
    e = np.sort(np.concatenate([f[:, [i, (i + 1) % k]] for i in range(k)]), 1)
    e, n = np.unique(e, axis=0, return_counts=True)
    e = e[n == 1]
    t = np.linspace(0, 1, 6)[:, None, None]
    return cKDTree((v[e[:, 0]] * (1 - t) + v[e[:, 1]] * t).reshape(-1, 3)).query(v)[0]


def quads_normals(v, f):
    return normals(v, np.concatenate([f[:, :3], f[:, [0, 2, 3]]]) if f.shape[1] == 4 else f)


def rounder(studio, v, f, levels, also=None):
    """Catmull-Clark: the smooth cloth between the points; `also`: a second place of the same points."""
    bpy = studio.bpy
    out = []
    for p in (v, also):
        if p is None:
            continue
        o = studio.mesh("fine", p, f)
        m = o.modifiers.new("s", "SUBSURF"); m.levels = levels; m.quality = 4
        d = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        a = np.empty(len(d.vertices) * 3, np.float32); d.vertices.foreach_get("co", a)
        q = np.empty(len(d.loops), np.int32); d.loops.foreach_get("vertex_index", q)
        out.append(a.reshape(-1, 3).astype(float))
        bpy.data.objects.remove(o)
    return out, q.reshape(-1, 4)


def paint_material(bpy, name, weave=0., hairy=False, sheen=0.):
    """Colour, roughness and metal from the points of the mesh; cloth gets its threads, metal its scratches."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    T = m.node_tree; new, link = T.nodes.new, T.links.new
    b = T.nodes["Principled BSDF"]
    c = new("ShaderNodeVertexColor"); c.layer_name = "Col"
    k = new("ShaderNodeVertexColor"); k.layer_name = "Met"
    link(c.outputs[0], b.inputs["Base Color"]); link(c.outputs[1], b.inputs["Roughness"]); link(k.outputs[0], b.inputs["Metallic"])
    b.inputs["Specular IOR Level"].default_value = .35
    if hairy:
        b.inputs["Specular IOR Level"].default_value = .25
        return m
    bump = new("ShaderNodeBump")
    link(bump.outputs[0], b.inputs["Normal"])
    if weave:
        b.inputs["Sheen Weight"].default_value = sheen; b.inputs["Sheen Roughness"].default_value = .5
        uv = new("ShaderNodeUVMap"); uv.uv_map = "thread"
        warp = new("ShaderNodeTexNoise"); warp.inputs["Scale"].default_value = 60
        link(uv.outputs[0], warp.inputs["Vector"])
        add = new("ShaderNodeMixRGB"); add.inputs[0].default_value = .0035; link(uv.outputs[0], add.inputs[1]); link(warp.outputs[1], add.inputs[2])
        waves = []
        for axis in "XY":
            w = new("ShaderNodeTexWave"); w.bands_direction = axis; w.inputs["Scale"].default_value = 1 / weave / 3.18; w.inputs["Distortion"].default_value = .6
            link(add.outputs[0], w.inputs["Vector"]); waves.append(w)
        mul = new("ShaderNodeMath"); mul.operation = "ADD"; link(waves[0].outputs[1], mul.inputs[0]); link(waves[1].outputs[1], mul.inputs[1])
        bump.inputs["Distance"].default_value = weave * .30; bump.inputs["Strength"].default_value = .8
        link(mul.outputs[0], bump.inputs["Height"])
        dark = new("ShaderNodeMapRange"); dark.inputs[1].default_value, dark.inputs[2].default_value, dark.inputs[3].default_value, dark.inputs[4].default_value = .2, 1.5, .62, 1.12
        link(mul.outputs[0], dark.inputs[0])
        tone = new("ShaderNodeVectorMath"); tone.operation = "SCALE"; link(c.outputs[0], tone.inputs[0]); link(dark.outputs[0], tone.inputs["Scale"]); link(tone.outputs[0], b.inputs["Base Color"])
    else:
        g = new("ShaderNodeNewGeometry")
        n = new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = 260; n.inputs["Detail"].default_value = 6; link(g.outputs["Position"], n.inputs["Vector"])
        bump.inputs["Distance"].default_value = .0006; bump.inputs["Strength"].default_value = .7
        link(n.outputs[0], bump.inputs["Height"])
        spot = new("ShaderNodeTexNoise"); spot.inputs["Scale"].default_value = 55; spot.inputs["Detail"].default_value = 8; link(g.outputs["Position"], spot.inputs["Vector"])
        r = new("ShaderNodeMapRange"); r.inputs[1].default_value, r.inputs[2].default_value, r.inputs[3].default_value, r.inputs[4].default_value = .35, .65, .72, 1.45; link(spot.outputs[0], r.inputs[0])
        x = new("ShaderNodeMath"); x.operation = "MULTIPLY"; link(c.outputs[1], x.inputs[0]); link(r.outputs[0], x.inputs[1]); link(x.outputs[0], b.inputs["Roughness"])
        q = new("ShaderNodeMapRange"); q.inputs[1].default_value, q.inputs[2].default_value, q.inputs[3].default_value, q.inputs[4].default_value = .3, .7, 1.2, .62; link(spot.outputs[0], q.inputs[0])
        tone = new("ShaderNodeVectorMath"); tone.operation = "SCALE"; link(c.outputs[0], tone.inputs[0]); link(q.outputs[0], tone.inputs["Scale"]); link(tone.outputs[0], b.inputs["Base Color"])
    return m


def painted(studio, name, v, f, colour, rough, metal, material, thread=None):
    o = studio.mesh(name, v, f)
    one = lambda a: np.broadcast_to(np.asarray(a, float).reshape(-1, 1) if np.ndim(a) else np.full((1, 1), a), (len(v), 1))
    d = o.data
    d.color_attributes.new("Col", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.c_[np.broadcast_to(colour, (len(v), 3)), one(rough)].astype(np.float32).ravel())
    d.color_attributes.new("Met", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.c_[np.repeat(one(metal), 3, 1), np.ones(len(v))].astype(np.float32).ravel())
    if thread is not None:
        q = thread[f]
        turn = .17 * 2 * np.pi
        q[..., 0] -= turn * np.round((q[..., 0] - q[:, :1, 0]) / turn)      # the seam at the back
        d.uv_layers.new(name="thread").data.foreach_set("uv", q.reshape(-1, 2).astype(np.float32).ravel())
    d.materials.append(material)
    return o


def eyes(studio):
    m = studio.bpy.data.materials.new("eye")
    m.use_nodes = True
    T = m.node_tree; b = T.nodes["Principled BSDF"]
    c = T.nodes.new("ShaderNodeVertexColor"); c.layer_name = "Col"; T.links.new(c.outputs[0], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = .35; b.inputs["Coat Weight"].default_value = .45; b.inputs["Coat Roughness"].default_value = .02
    out = []
    for k in (1, -1):
        gaze = unit(C(.86, k * .50, .02))
        t, a = np.meshgrid(np.linspace(0, np.pi, 60), np.linspace(0, 2 * np.pi, 97)[:-1], indexing="ij")
        s, u = unit(np.cross(gaze, [0, 0, 1])), None
        u = np.cross(s, gaze)
        v = (EYE * [1, k, 1] + EYE_R * (np.cos(t)[..., None] * gaze + np.sin(t)[..., None] * (np.cos(a)[..., None] * s + np.sin(a)[..., None] * u))).reshape(-1, 3)
        i = np.arange(t.size).reshape(t.shape); j = np.roll(i, -1, 1)
        f = np.stack([i[:-1], i[1:], j[1:], j[:-1]], -1).reshape(-1, 4)
        d, w = np.degrees(t).ravel(), a.ravel()
        ray = .5 + .5 * fbm(np.c_[np.cos(w) * 9, np.sin(w) * 9, d * .02], 3, 3)
        iris = mix(C(.050, .018, .006), C(.17, .062, .014), np.clip(ray * step(26, 50, d), 0, 1))
        c_ = mix(mix(iris, C(.012, .007, .005), step(48, 56, d)), C(.003, .002, .002), step(35, 31, d))
        c_ = mix(c_, C(.20, .13, .10), step(70, 78, d))
        o = studio.mesh("eye", v, f); o.data.color_attributes.new("Col", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.c_[c_, np.ones(len(v))].astype(np.float32).ravel()); o.data.materials.append(m)
        out.append(o)
    return out


def lids(side):
    """Upper and lower lid of one eye: shells just over the ball, thick at the edge."""
    gaze = unit(C(.86, side * .50, .02)); s = unit(np.cross(gaze, [0, 0, 1])); u = np.cross(s, gaze)
    out = []
    for way, open_ in ((1, 30), (-1, 40)):
        a, b = np.meshgrid(np.radians(np.linspace(-88, 88, 60)), np.linspace(0, 1, 26), indexing="ij")      # along the slit, away from it
        rise = np.radians(open_) * np.cos(a) ** .7
        t = np.concatenate([rise[:, :1], rise + b * (np.radians(100) - rise)], 1)
        r = EYE_R * (1.045 + .035 * np.concatenate([np.full((60, 1), -1.), np.sin(np.pi * np.clip(b * 3.2, 0, 1)) ** .6], 1))
        w = np.concatenate([a[:, :1], a], 1)
        P = EYE * [1, side, 1] + r[..., None] * (np.cos(t)[..., None] * np.cos(w)[..., None] * gaze + np.sin(w)[..., None] * s + (np.sin(t) * np.cos(w))[..., None] * u * way)
        i = np.arange(t.size).reshape(t.shape)
        f = np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 4)
        v = P.reshape(-1, 3)
        if np.mean(np.sum(quads_normals(v, f) * (v - EYE * [1, side, 1]), 1)) < 0:
            f = f[:, ::-1]
        out.append((v, f))
    return out


def dress(studio, look, body_mesh, robe_mesh, hood_mesh, rng, locks=90000, levels=3):
    """The finished figure at full detail, as painted objects."""
    bpy = studio.bpy
    skin_, linen, wool, plain, fluffy = paint_material(bpy, "skin"), paint_material(bpy, "linen", .0008, sheen=.15), paint_material(bpy, "wool", .0009, sheen=.25), paint_material(bpy, "gear"), paint_material(bpy, "fur", hairy=True)
    v, f = body_mesh
    n = normals(v, f)
    c, r, relief, fluff = body_paint(look, v, n, None)
    painted(studio, "body", v + n * relief[:, None], f, c, r, 0., skin_)
    for i, (a, b, d, e) in enumerate(coat_locks(look, v, f, n, fluff, c, rng, locks)):
        painted(studio, "fur", a, e, d, .6, 0., fluffy).data.normals_split_custom_set_from_vertices(b.astype(np.float32).tolist())
    for kind, (p, q, rest), m in (("robe", robe_mesh, linen), ("hood", hood_mesh, wool)):
        (x, home), g = rounder(studio, p, q, levels, rest)
        n = quads_normals(x, g)
        rim = rims(x, g)
        col, up = cloth_paint(kind, look, x, n, home, rim, rng)
        x = x + n * up[:, None]
        thread = rounded(home)
        painted(studio, kind, x + n * .0012, g, col, .88, 0., m, thread)
        inner = worn(np.tile(look["cord"] * .55 if kind == "hood" else look["robe"] * .8, (len(x), 1)), x, -n, home, 31, .3)
        painted(studio, kind + " inside", x - n * .0012, g[:, ::-1], inner, .92, 0., m, thread)
    for a, b, d, r, k, bone in gear(look, robe_mesh[0]):
        painted(studio, "gear", a, b, d, r, float(k), plain)
    eyes(studio)
    for side in (1, -1):
        for a, b in lids(side):
            painted(studio, "lid", a, b, look["back"] * .20 * (1 + .3 * fbm(a * 300, 2, 2))[:, None], .5, 0., skin_)


def clothes(studio):
    """Body, robe and hood: (points, faces) and for the cloth also where its points were cut."""
    parts = body()
    v, f = contour(parts, .0045)
    figure = settle(parts, v, 1), f
    whole = [p for p in parts if p.name not in ("mouth", "nostril", "socket")]
    out = [figure]
    for kind, under in ((robe, whole), (hood, whole + ROBE())):
        solid_ = studio.mesh("under", *contour(under, .010))
        v, f = kind(.0115 if kind is robe else .0105)
        x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
        if kind is robe:                                                    # it hangs on the neck and on the belt
            pin = np.where(z > .80, 1., np.where((np.abs(z - .485) < .009) & (y <= .13), 1., 0.))
        else:                                                               # the brim is stiff, the head holds the top
            pin = np.where(z > .985, .12, np.where((x > .135) & (z > .86), .6, 0.))
        out.append((evened(studio.drape(kind.__name__, v, f, [(solid_, .004)], pin, 34, .014, stiff=5 if kind is robe else 6), f, 3), f, v))
        studio.bpy.data.objects.remove(solid_)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--look", type=int, default=0, choices=range(len(LOOKS)))
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    studio = Studio()
    figure, linen, wool = clothes(studio)
    dress(studio, LOOKS[a.look], figure, linen, wool, np.random.default_rng(3 + a.look))
    studio.bpy.ops.wm.save_as_mainfile(filepath=str((a.out / f"clinker-{LOOKS[a.look]['name']}.blend").resolve()))


if __name__ == "__main__":
    main()
