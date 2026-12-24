"""The clinkers ("звяки"): small desert folk of our own who gather and trade scrap. Body, clothes.

    pip install bpy numpy scipy scikit-image pillow
    python3 tools/blender/scrappers.py OUT [--look 0..3] [--blend]      OUT/clinker.LOOK.glb, then tools/world/herd.mjs --apart

They come from nobody's film: a metre tall, the head wound in strips of pale cloth against the sand, with one narrow slit that
shines where the eyes are; a plain dark robe of sackcloth to the ground, a deep hood, a sash of the same cloth, hands in the sleeves.
The body is a distance field of tubes (beasts.py). The
clothes are cut as fields round it, opened at hem, cuffs and face, and fall on the body as cloth in Blender, a little too wide, so that the
folds are those of real cloth. Metres, x ahead, y left, z up. Guide: docs/film-planets.md.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import HIND, Tube, ball, contour, fbm, field, finer, normals, settle, skeleton, skin, step, walk, write_glb  # noqa: E402

C = lambda *x: np.array(x, float)
JOINTS = {"pelvis": (-.02, 0, .40), "spine": (-.015, 0, .52), "chest": (-.005, 0, .64), "neck1": (.0, 0, .77), "head": (.02, 0, .85), "ear": (.01, .062, 1.0),
          "arm1": (.0, .105, .725), "arm2": (-.005, .195, .565), "hand": (.040, .226, .45), "femur": (-.01, .070, .39), "tibia": (.055, .082, .25), "metatarsus": (-.045, .082, .085), "toe": (.075, .085, .02)}


def body():
    J = JOINTS
    out = [Tube("trunk", [[-.03, 0, .33, .075, .080], [-.03, 0, .42, .105, .112], [-.012, 0, .54, .108, .108], [-.004, 0, .66, .092, .104], [.0, 0, .745, .066, .078], [.006, 0, .80, .050, .052], [.018, 0, .86, .050, .052]],
                ["pelvis", "pelvis", "spine", "chest", "chest", "neck1", "head"], .05),
           ball("skull", (.028, 0, .925), (.098, .088, .086), "head", .04, 8),
           ball("face", (.066, 0, .912), (.080, .084, .074), "head", .04, 8),
           Tube("arm", [[*J["arm1"], .040, .038], [-.004, .160, .645, .034, .032], [*J["arm2"], .029, .029], [.018, .214, .505, .025, .024], [*J["hand"], .020, .020]], ["arm1", "arm1", "arm2", "arm2", "hand"], .035),
           Tube("thigh", [[-.02, .062, .40, .078, .058], [.02, .078, .33, .062, .048], [.052, .082, .25, .038, .034]], "femur", .05),
           Tube("shin", [[.055, .082, .25, .036, .032], [.01, .082, .17, .027, .025], [-.045, .082, .085, .019, .019]], ["tibia", "tibia", "metatarsus"], .025),
           Tube("foot", [[-.055, .082, .072, .021, .021], [-.03, .083, .042, .021, .022], [.02, .084, .027, .019, .024], [.075, .085, .020, .015, .027]], ["metatarsus", "metatarsus", "metatarsus", "toe"], .02)]
    for i, a in enumerate((-16, 3, 22)):                                    # toes, the middle one longest
        d, L = C(np.cos(np.radians(a)), np.sin(np.radians(a))), (.062, .078, .060)[i]
        out.append(Tube(f"toe{i}", [[.07 + d[0] * L * t, .085 + d[1] * L * t + (i - 1) * .012 * (1 - t), z, r, r * 1.1] for t, z, r in ((0, .020, .014), (.45, .021, .013), (.8, .013, .0115), (1, .010, .008))], "toe", .012, step=.008))
    return out


# ---- cut of the clothes: a field round the body, then an opening ----------------------------------------

ROBE = lambda: [Tube("robe", [[-.004, 0, -.03, .222, .214], [-.008, 0, .08, .208, .202], [-.014, 0, .20, .186, .188], [-.020, 0, .32, .160, .166], [-.018, 0, .43, .132, .137], [-.014, 0, .485, .121, .124], [-.010, 0, .545, .144, .140], [0, 0, .66, .122, .130], [0, 0, .745, .085, .098], [.004, 0, .80, .066, .070], [.010, 0, .86, .064, .068]], ["pelvis"] * 5 + ["spine", "chest", "chest", "neck1", "neck1"], .05),
                Tube("sleeve", [[-.004, .095, .725, .062, .058], [-.005, .160, .645, .058, .052], [-.004, .197, .565, .052, .045], [.018, .220, .490, .052, .042], [.040, .234, .420, .058, .045], [.050, .238, .370, .060, .047]], ["arm1", "arm1", "arm2", "arm2", "hand", "hand"], .025)]
HOOD = lambda: [Tube("cape", [[-.012, 0, .600, .190, .222], [-.010, 0, .66, .172, .205], [-.004, 0, .735, .128, .152], [.0, 0, .79, .096, .104], [.012, 0, .84, .096, .098], [.02, 0, .90, .118, .112], [.012, 0, .96, .118, .110], [.0, 0, 1.01, .085, .080]], ["chest", "chest", "chest", "neck1", "neck1", "head", "head", "head"], .05),
                Tube("brim", [[.03, 0, .93, .116, .108], [.085, 0, .938, .104, .098], [.150, 0, .952, .100, .092], [.200, 0, .962, .094, .084]], "head", .04),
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
        cuff = (side > .176) & (m[:, 2] > .30) & (m[:, 2] < .388 + .10 * (.234 - side))
        return (m[:, 2] > .012) & (m[:, 2] < .845) & ~cuff
    v, f = cut(ROBE(), cell, keep)
    arm = step(.160, .175, np.abs(v[:, 1])) * step(.355, .36, v[:, 2])
    skirt = pleats(v, 4, 11, .024, .47, .10)
    chest = pleats(v, 9, 15, .007, .72, .52)
    out = np.where(v[:, 2:] < .485, skirt, chest)
    return v + (out - v) * (1 - arm)[:, None], f


def hood(cell):
    def keep(m):
        face = (m[:, 0] > .182 - .13 * step(.90, .82, m[:, 2])) & (m[:, 2] > .81)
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
LOOKS = [  # robe, hood, one mend, the strips round the head. Plain sackcloth of one dark blue dye, each family's bath a little different
    dict(name="ink", robe=C(.016, .034, .088), hood=C(.013, .028, .075), patch=[C(.036, .054, .105)], wrap=C(.25, .21, .15), tall=1.),
    dict(name="slate", robe=C(.040, .062, .110), hood=C(.034, .053, .096), patch=[C(.065, .085, .130)], wrap=C(.25, .21, .15), tall=.92),
    dict(name="night", robe=C(.011, .022, .064), hood=C(.009, .018, .054), patch=[C(.028, .040, .080)], wrap=C(.25, .21, .15), tall=1.08),
    dict(name="dusk", robe=C(.026, .032, .092), hood=C(.022, .027, .080), patch=[C(.045, .050, .110)], wrap=C(.25, .21, .15), tall=.84)]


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
        tone = mix(tone, C(.30, .25, .18), stitch)
        colour = np.where(on[:, None] > .5, tone, colour)
        share = np.maximum(share * (1 - on), on)
        relief = np.where(on > 0, .0016 * on + .0011 * stitch - .0008 * step(.004, 0, np.abs(e - .0055)), relief)
    return share, colour, relief


def worn(c, v, n, rest, seed, dirt=1.):
    """Sun, sweat and sand: pale on the ridges, sand in from the hem and the folds."""
    big, mid, fine = fbm(rest * 5, seed, 3), fbm(rest * 22, seed + 1, 3), fbm(rest * 90, seed + 2, 2)
    c = c * (1 + .20 * big + .14 * mid + .10 * fine)[:, None]
    c = mix(c, c.mean(1, keepdims=True) * .55 + c * .45 + .03, .20 * np.clip(n[:, 2] * .8 + .35 * big, 0, 1))
    c = mix(c, SAND * .80, np.clip(dirt * (.70 * step(.20, .0, v[:, 2] + .06 * big + .03 * mid) + .16 * step(.1, .6, mid) + .20 * np.clip(n[:, 2], 0, 1) * step(-.2, .5, big)), 0, .8))
    return np.clip(c, .004, .9)


def cloth_paint(kind, look, v, n, rest, rim, rng):
    q = rounded(rest)
    c = np.tile(look[kind], (len(v), 1))
    places = [(.118, .235, .034, .030, -.2)] if kind == "robe" else [(-.115, .705, .026, .022, .25)]
    s, pc, relief = sewn(q, rest, look, rng, places)
    c = mix(c, pc, s)
    slub = fbm(np.c_[q[:, 0] * 14, q[:, 1] * 420, 0 * q[:, 0]], 71, 2) + fbm(np.c_[q[:, 0] * 420, q[:, 1] * 14, 0 * q[:, 0]], 72, 2)      # sackcloth: threads of uneven thickness
    c = c * (1 + .42 * slub)[:, None]
    hem = step(.0135, .0125, rim)
    c = c * (1 - .22 * hem)[:, None]
    relief = relief * s + .0012 * hem - .0012 * step(.0022, 0, np.abs(rim - .0135)) + .0005 * slub
    relief = relief + .0011 * fbm(rest * 60, 5, 2)
    return worn(c, v, n, rest, 11 if kind == "robe" else 23, 1. if kind == "robe" else .55), relief


SLIT = .938                                                                # height of the slit


def body_paint(look, v, n):
    """Strips of cloth wound round the head and the shins, one over the other; the slit is left open. Returns colour, roughness, relief."""
    x, y, z = v[:, 0], v[:, 1], v[:, 2]
    big, mid, fine = fbm(v * 9, 3, 3), fbm(v * 40, 4, 3), fbm(v * 220, 5, 2)
    c = np.tile(C(.12, .08, .05), (len(v), 1))
    relief = np.zeros(len(v))
    turn = np.arctan2(y, x - .02)
    for part, wide, lean, seed in ((step(.79, .80, z), .021, .30, 1), (step(.79, .80, z) * step(-.05, .05, SLIT - .030 - z + .012 * np.sin(turn + .6)), .024, -.26, 2), (step(.055, .062, z) * step(.225, .215, z), .017, .12, 3)):
        t = (z + lean * y + .0035 * fbm(v * 14, 20 + seed, 2)) / wide + .3 * seed
        u = t - np.floor(t)
        tone = look["wrap"] * (1 + .16 * np.sin(np.floor(t) * 2.4 + seed) + .15 * mid + .20 * fine)[:, None]
        tone = tone * (1 - .75 * step(.12, .0, u) - .15 * step(.86, 1., u))[:, None]
        c = mix(c, tone, part)
        relief = np.where(part > .5, .0010 + .0034 * step(.0, .16, u) * (1 - .35 * u) + (.0022 if seed == 2 else 0) + .0009 * np.sin((x + y) * 300 + 6 * mid) * step(.2, .6, mid), relief)
    d = slit_distance(v)
    c = c * (1 - .9 * step(1.35, 1.0, d))[:, None]
    relief = relief + .0030 * step(1.15, 1.35, d) * step(2.6, 1.6, d) - .016 * step(1.18, .95, d)
    c = mix(c, SAND * .8, .35 * np.clip(n[:, 2], 0, 1) * step(-.1, .5, big))
    return np.clip(c, .004, .9), np.full(len(v), .92), relief


def slit_distance(v):
    """1 at the edge of the slit: narrow, a little lower at its ends."""
    a = np.arctan2(v[:, 1], v[:, 0] - .02) / .80
    half = .0044 * np.sqrt(np.clip(1 - a * a, 1e-6, 1)) + .0004
    return np.where((v[:, 0] > .02) & (v[:, 2] > .85), np.maximum(np.abs(v[:, 2] - SLIT + .012 * a * a) / half, np.abs(a)), 9.)


def slit(studio, parts, glow):
    """What shines behind the strips. line: one even cold line; embers: a dim line with a row of small lights in it."""
    a, w = np.meshgrid(np.linspace(-.80, .80, 241), np.linspace(-1.25, 1.25, 25), indexing="ij")
    z = SLIT - .012 * (a / .8) ** 2 + w * .0050
    way = np.stack([np.cos(a), np.sin(a)], -1).reshape(-1, 2)
    lo, hi = np.full(a.size, .02), np.full(a.size, .20)
    for _ in range(24):
        m = (lo + hi) / 2
        inside = field(parts, np.c_[.02 + way[:, 0] * m, way[:, 1] * m, z.ravel()]) < 0
        lo, hi = np.where(inside, m, lo), np.where(inside, hi, m)
    r = lo - .0075
    v = np.c_[.02 + way[:, 0] * r, way[:, 1] * r, z.ravel()]
    i = np.arange(a.size).reshape(a.shape)
    f = np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 4)
    A, W = a.ravel() / .8, w.ravel()
    if glow == "line":
        shine = C(.16, .74, 1.) * (np.exp(-(W / .55) ** 2) * (1 - .75 * np.abs(A) ** 2) * 2.2)[:, None] + C(.5, .5, .4) * (np.exp(-(W / .22) ** 2) * step(.95, .3, np.abs(A)) * 1.6)[:, None]
    else:
        near = np.abs(A * 3.6 - np.clip(np.round(A * 3.6), -3, 3)) / 3.6 * .8 * .12 / .0050
        shine = C(.34, 1., .62) * (.30 * np.exp(-(W / .7) ** 2) + 6 * np.exp(-(near ** 2 + W ** 2) / .16) * (1 - .5 * np.abs(A)))[:, None]
    m = studio.bpy.data.materials.new("slit"); m.use_nodes = True
    T = m.node_tree; b = T.nodes["Principled BSDF"]
    c = T.nodes.new("ShaderNodeVertexColor"); c.layer_name = "Col"
    b.inputs["Base Color"].default_value = (.004, .004, .004, 1); b.inputs["Emission Strength"].default_value = 1
    T.links.new(c.outputs[0], b.inputs["Emission Color"])
    o = studio.mesh("slit", v, f)
    o.data.color_attributes.new("Col", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.c_[shine, np.ones(len(v))].astype(np.float32).ravel()); o.data.materials.append(m)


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


def sash(robe_v):
    """A soft strip of the robe's own cloth round the waist, close to the body, with a flat knot and two short ends at the side."""
    trunk = robe_v[np.abs(robe_v[:, 1]) < .158]
    turn, rows = np.linspace(-np.pi, np.pi, 145), np.linspace(-1, 1, 25)
    ring = outside(trunk, .487, turn, 0.)
    r = np.linalg.norm(ring[:, :2] - [-.012, 0], axis=1)[:-1]
    for _ in range(10):
        r = .5 * r + .25 * (np.roll(r, 1) + np.roll(r, -1))
    r = np.append(r, r[0])
    grid = lambda shape: (lambda i: np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 4))(np.arange(shape[0] * shape[1]).reshape(shape))
    A, W = np.meshgrid(turn, rows, indexing="ij")
    crease = fbm(np.stack([np.cos(A), np.sin(A), W * .5], -1).reshape(-1, 3) * [2.2, 2.2, 5.], 61, 3).reshape(A.shape)
    lap = W + .22 * np.sin(A + .8)
    out = r[:, None] + .0045 + .0035 * np.sqrt(np.clip(1 - W * W, 0, 1)) + .0032 * crease + .0030 * step(-.03, .05, lap) - .010 * np.abs(W) ** 8
    z = .487 + .021 * W * (1 + .16 * crease) + .004 * np.sin(A * 2 + 1)
    parts = [(np.stack([-.012 + np.cos(A) * out, np.sin(A) * out, z], -1).reshape(-1, 3), grid(A.shape))]
    a = .62
    o, s = C(np.cos(a), np.sin(a), 0), C(-np.sin(a), np.cos(a), 0)
    k = C(-.012, 0, .487) + o * (np.interp(a, turn, r) + .010)
    for shift, length, lean in ((-.010, .115, -.10), (.012, .085, .16)):   # the ends
        t, w = np.meshgrid(np.linspace(0, 1, 40), np.linspace(-1, 1, 13), indexing="ij")
        q = k + s * (shift + lean * length * t + w * (.008 + .008 * t))[..., None] + C(0, 0, -1) * (length * t)[..., None] + o * (.003 + .016 * t + .0035 * np.cos(w * 5 + 3 * t))[..., None]
        parts.append((q.reshape(-1, 3), grid(t.shape)))
    t, w = np.meshgrid(np.linspace(.02, np.pi - .02, 30), np.linspace(0, 2 * np.pi, 61), indexing="ij")
    q = k + s * (np.cos(t) * .017)[..., None] + o * (np.sin(t) * np.cos(w) * .010)[..., None] + C(0, 0, 1) * (np.sin(t) * np.sin(w) * .019 * (1 + .12 * np.cos(3 * t)))[..., None]
    return [*parts, (q.reshape(-1, 3), grid(t.shape))]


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


def dress(studio, look, body_mesh, robe_mesh, hood_mesh, rng, levels=3, glow="line"):
    """The finished figure at full detail, as painted objects."""
    bpy = studio.bpy
    skin_, linen, wool = paint_material(bpy, "skin"), paint_material(bpy, "linen", .0015, sheen=.06), paint_material(bpy, "wool", .0015, sheen=.06)
    v, f = body_mesh
    f, (v,) = finer(v, f, [v])
    n = normals(v, f)
    c, r, relief = body_paint(look, v, n)
    painted(studio, "body", v + n * relief[:, None], f, c, r, 0., skin_)
    slit(studio, body(), glow)
    for kind, (p, q, rest), m in (("robe", robe_mesh, linen), ("hood", hood_mesh, wool)):
        (x, home), g = rounder(studio, p, q, levels, rest)
        n = quads_normals(x, g)
        rim = rims(x, g)
        col, up = cloth_paint(kind, look, x, n, home, rim, rng)
        x = x + n * up[:, None]
        thread = rounded(home)
        painted(studio, kind, x + n * .0012, g, col, .88, 0., m, thread)
        inner = worn(np.tile(look[kind] * .7, (len(x), 1)), x, -n, home, 31, .3)
        painted(studio, kind + " inside", x - n * .0012, g[:, ::-1], inner, .92, 0., m, thread)
    for a, b in sash(robe_mesh[0]):
        n = quads_normals(a, b)
        painted(studio, "sash", a, b, worn(np.tile(look["robe"] * .80, (len(a), 1)), a, n, a, 51, .4), .92, 0., linen, rounded(a))


def clothes(studio):
    """Body, robe and hood: (points, faces) and for the cloth also where its points were cut."""
    parts = body()
    v, f = contour(parts, .0045)
    figure = settle(parts, v, 1), f
    out = [figure]
    for kind, under in ((robe, parts), (hood, parts + ROBE())):
        solid_ = studio.mesh("under", *contour(under, .010))
        v, f = kind(.0115 if kind is robe else .0105)
        x, y, z = v[:, 0], np.abs(v[:, 1]), v[:, 2]
        if kind is robe:                                                    # it hangs on the neck and on the belt
            pin = np.where(z > .80, 1., np.where((np.abs(z - .485) < .009) & (y <= .13), 1., 0.))
        else:                                                               # the brim is stiff, the head holds the top
            pin = np.where(z > .985, .12, np.where((x > .165) & (z > .86), .6, 0.))
        out.append((evened(studio.drape(kind.__name__, v, f, [(solid_, .004)], pin, 34, .014, stiff=5 if kind is robe else 6), f, 3), f, v))
        studio.bpy.data.objects.remove(solid_)
    return out


# ---- the light body for the scene --------------------------------------------------------------------------

GAIT = dict(period=.50, stride=.24, duty={"hind": .60}, phase={"hind": 0.}, lift=.024, roll=16, bob=.008, bobAt=1.2, sink=.006, nod=2.2, blade=0, flex={"hind": 7}, ahead={"hind": 0.})


def rigged():
    J = {k: v for k, v in JOINTS.items() if k != "ear"}
    J["hindTip"] = (.150, .085, .008)
    return skeleton(J, (("chest", ["arm1", "arm2", "hand"]), ("pelvis", HIND)))


def turns(rig, t, how):
    """Quaternions x y z w of every bone from its own turns about y (forward), x (to the side) and z (round), degrees."""
    out = {}
    for b in rig:
        q = np.tile([0., 0, 0, 1], (len(t), 1))
        for axis, a in zip((2, 0, 1), how.get(b, (0, 0, 0))[::-1]):         # round, to the side, forward
            a = np.radians(np.broadcast_to(a, len(t))) / 2
            p = np.zeros((len(t), 4)); p[:, axis] = np.sin(a); p[:, 3] = np.cos(a)
            x, y = q[:, :3], p[:, :3]
            q = np.c_[q[:, 3:] * y + p[:, 3:] * x + np.cross(x, y), q[:, 3] * p[:, 3] - np.sum(x * y, 1)]
        out[b] = q
    return out


def moves(rig):
    """Walk: quick short steps with a waddle. Idle: breathes, shifts from foot to foot. Work: bends over a thing before it and pulls at it, now and then looks up."""
    clips = {}
    w = walk(rig, GAIT, 36)
    print("leg short of the ground by", round(w["worst"], 4))
    f = 2 * np.pi * np.arange(36) / 36
    how = {b: (np.degrees(w["pitch"][b]), 0, 0) for b in rig}
    how["spine"] = (4 + 0 * f, 4.5 * np.sin(f + .5), 3 * np.sin(f)); how["chest"] = (2 + 1.2 * np.sin(2 * f), -1.5 * np.sin(f + .5), -5 * np.sin(f)); how["neck1"] = (-3 + 0 * f, -2.5 * np.sin(f + .3), 2 * np.sin(f))
    for s, k in (("L", 1), ("R", -1)):
        how["arm1" + s] = (-7 + k * 15 * np.sin(f + .2), 0, 0); how["arm2" + s] = (-13 + k * 8 * np.sin(f - .5), 0, 0)
    clips["Walk"] = {"t": w["t"], "root": w["root"], "quat": turns(rig, f, how)}

    def clip(seconds, make):
        n = int(seconds * 12)
        t = np.arange(n) / n
        how, root = make(2 * np.pi * t, t)
        return {"t": t * seconds, "root": root, "quat": turns(rig, t, how)}

    def idle(f, t):
        b = np.sin(3 * f)
        return {"spine": (1.0 * b, 2.2 * np.sin(f), 0), "chest": (1.2 * b, -1.4 * np.sin(f), 2 * np.sin(f + 1)), "neck1": (-1.2 * b, -.8 * np.sin(f), 0), "head": (1.5 * np.sin(2 * f + 1), 0, 6 * np.sin(f + 2)),
                "arm1L": (-3 + 1.5 * b, 0, 0), "arm1R": (-3 + 1.5 * np.sin(3 * f + .4), 0, 0), "arm2L": (-8 + 3 * np.sin(f), 0, 0), "arm2R": (-8 - 3 * np.sin(f), 0, 0)}, np.zeros((len(t), 2))

    def work(f, t):
        up = step(.70, .75, t) * step(.96, .90, t)                          # looks up and about
        pull = np.sin(9 * f) * (1 - up)
        slow = np.sin(2 * f)
        bend = 1 - .55 * up
        return {"spine": (17 * bend + 1.5 * pull, 1.5 * slow, 0), "chest": (15 * bend + 1.5 * pull, 0, 4 * slow), "neck1": (5 * bend, 0, 0), "head": (6 * bend - 10 * up, 4 * slow * bend, 34 * up * np.sin((t - .70) / .26 * 2 * np.pi)),
                "arm1L": (-46 * bend - 6 * pull, 0, 0), "arm1R": (-40 * bend + 9 * pull, 0, 0), "arm2L": (-38 + 5 * slow, 0, 0), "arm2R": (-34 - 10 * pull, 0, 0)}, np.zeros((len(t), 2))
    clips["Idle"], clips["Work"] = clip(8, idle), clip(7, work)
    return clips


def hung(kind, v, rig):
    """Bones of the points of a cloth or of the body: the skirt follows the thighs, less towards its middle; a cape rides a little on the arms."""
    parts = {"robe": ROBE, "hood": HOOD, "body": body}[kind]()
    w = skin(parts, list(rig), v, .022)
    names = list(rig)
    col = lambda b: names.index(b)
    z, side = v[:, 2], step(-.07, .07, v[:, 1])
    if kind == "robe":
        skirt = step(.47, .12, z) * w[:, col("pelvis")]
        for b, s in (("femurL", side), ("femurR", 1 - side)):
            w[:, col(b)] += .62 * skirt * s
        w[:, col("pelvis")] -= .62 * skirt
    if kind == "hood":
        ride = .40 * step(.09, .19, np.abs(v[:, 1])) * step(.78, .66, z) * w[:, col("chest")]
        for b, on in (("arm1L", v[:, 1] > 0), ("arm1R", v[:, 1] <= 0)):
            w[:, col(b)] += ride * on
        w[:, col("chest")] -= ride
    return w / w.sum(1, keepdims=True)


def bake(studio, groups, size):
    """Colour, roughness, normals and corner shade of the fine objects on their light copies, all in one picture. groups: (fine objects, points, faces)."""
    import io
    from PIL import Image
    from scipy.ndimage import distance_transform_edt
    bpy, S = studio.bpy, studio.scene
    lows = [studio.mesh(f"low{i}", v, f) for i, (_, v, f) in enumerate(groups)]

    def alone(objects, active):
        for o in S.objects:
            o.select_set(False)
        for o in objects:
            o.select_set(True)
        bpy.context.view_layer.objects.active = active
    alone(lows, lows[0])
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=np.radians(66), island_margin=.003, area_weight=.3)
    bpy.ops.object.mode_set(mode="OBJECT")
    m = bpy.data.materials.new("low"); m.use_nodes = True
    target = m.node_tree.nodes.new("ShaderNodeTexImage"); m.node_tree.nodes.active = target
    for o in lows:
        o.data.materials.append(m)
        o.visible_diffuse = o.visible_glossy = o.visible_shadow = o.visible_transmission = False
    S.render.engine = "CYCLES"
    b = S.render.bake
    b.use_selected_to_active, b.cage_extrusion, b.max_ray_distance, b.margin = True, .008, .020, 0
    S.world = bpy.data.worlds.new("w"); S.world.light_settings.distance = .25
    maps, hits = {}, []
    for what, samples in (("DIFFUSE", 6), ("ROUGHNESS", 2), ("NORMAL", 6), ("AO", 32)):
        S.cycles.samples = samples
        whole, seen = np.zeros((size, size, 3), np.float32), np.zeros((size, size), bool)
        for i, (high, _, _) in enumerate(groups):
            img = bpy.data.images.new(what, size, size, float_buffer=True, is_data=True, alpha=True)
            img.generated_color = (0, 0, 0, 0)
            target.image = img
            alone([*high, lows[i]], lows[i])
            bpy.ops.object.bake(type=what, **({"pass_filter": {"COLOR"}} if what == "DIFFUSE" else {}))
            a = np.empty(size * size * 4, np.float32); img.pixels.foreach_get(a)
            a = a.reshape(size, size, 4)[::-1]
            if what == "DIFFUSE":
                hits.append((a[..., 3] > .5) & (a[..., :3].sum(-1) > 0))
            whole[hits[i]] = a[..., :3][hits[i]]; seen |= hits[i]
            bpy.data.images.remove(img)
        if what == "DIFFUSE":
            hole = distance_transform_edt(~seen, return_distances=False, return_indices=True)
        maps[what] = whole[hole[0], hole[1]]

    def png(a):
        s = io.BytesIO(); Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(s, "PNG", compress_level=3); return s.getvalue()
    e = maps["DIFFUSE"]
    images = {"colour": png(np.where(e < .0031308, e * 12.92, 1.055 * np.clip(e, 1e-6, None) ** (1 / 2.4) - .055)), "normal": png(maps["NORMAL"]), "orm": png(np.stack([maps["AO"][..., 0], maps["ROUGHNESS"][..., 0], 0 * e[..., 0]], -1))}
    out = []
    for o, (_, v, f) in zip(lows, groups):
        uv = np.empty(len(o.data.loops) * 2, np.float32); o.data.uv_layers.active.data.foreach_get("uv", uv)
        out.append(uv.reshape(-1, 2) * [1, -1] + [0, 1])
        bpy.data.objects.remove(o)
    return images, out


def lighter(studio, v, f, faces):
    """Fewer triangles of the same shape."""
    f = np.concatenate([f[:, :3], f[:, [0, 2, 3]]]) if f.shape[1] == 4 else f
    if faces >= len(f):
        return v, f
    o = studio.mesh("cut", v, f)
    m = o.modifiers.new("d", "DECIMATE"); m.ratio = faces / len(f)
    d = o.evaluated_get(studio.bpy.context.evaluated_depsgraph_get()).to_mesh(); d.calc_loop_triangles()
    a = np.empty(len(d.vertices) * 3, np.float32); d.vertices.foreach_get("co", a)
    t = np.empty(len(d.loop_triangles) * 3, np.int32); d.loop_triangles.foreach_get("vertices", t)
    studio.bpy.data.objects.remove(o)
    return a.reshape(-1, 3).astype(float), t.reshape(-1, 3)


def light(studio, path, figure, linen, wool, size):
    """Bakes the dressed figure (dress() has made it) onto a light one with bones and moves and writes it."""
    import json
    rig = rigged(); names = list(rig)
    fine = lambda *k: [o for o in studio.scene.objects if o.name.split(".")[0] in k]
    away = lambda m, d: (m[0] + quads_normals(m[0], m[1]) * d, m[1])
    back = lambda m: (m[0], m[1][:, ::-1])
    v, f = figure
    seen = (v[f].mean(1)[:, 2] > .815) | (v[f].mean(1)[:, 2] < .055)          # the rest is never seen under the robe
    used = np.unique(f[seen]); at = np.full(len(v), -1); at[used] = np.arange(len(used))
    belt = sash(linen[0])
    knot = np.cumsum([0] + [len(p) for p, _ in belt[:-1]])
    belt = np.concatenate([p for p, _ in belt]), np.concatenate([q + k for (_, q), k in zip(belt, knot)])
    plan = [("body", fine("body"), lighter(studio, v[used], at[f[seen]], 3600)), ("robe", fine("robe"), lighter(studio, *away(linen, .0012), 8200)), ("hood", fine("hood"), lighter(studio, *away(wool, .0012), 5200)),
            ("robe", fine("robe inside"), back(lighter(studio, *away(linen, -.0012), 2200))), ("hood", fine("hood inside"), back(lighter(studio, *away(wool, -.0012), 2600))), ("sash", fine("sash"), lighter(studio, *belt, 1800))]
    images, uvs = bake(studio, [(o, *m) for _, o, m in plan], size)
    prims = []

    def four(w):
        j = np.argsort(-w, 1)[:, :4]; s = np.take_along_axis(w, j, 1); s[s < .02] = 0
        return np.where(s > 0, j, 0), s / s.sum(1, keepdims=True)
    tied = lambda n, bone: np.tile(np.eye(len(names))[names.index(bone)], (n, 1))
    P, N, U, F, J, W, k = [], [], [], [], [], [], 0
    for (kind, _, (v, f)), uv in zip(plan, uvs):
        w = tied(len(v), "pelvis") if kind == "sash" else hung(kind, v, rig)
        _, first, inv = np.unique(np.c_[f.ravel(), np.round(uv * 65535)], axis=0, return_index=True, return_inverse=True)
        i = f.ravel()[first]; j, s = four(w)
        P.append(v[i]); N.append(normals(v, f)[i]); U.append(uv[first]); F.append(inv.reshape(-1, 3) + k); J.append(j[i]); W.append(s[i]); k += len(i)
    prims.append(dict(v=np.concatenate(P), n=np.concatenate(N), uv=np.concatenate(U), f=np.concatenate(F), joints=np.concatenate(J), weights=np.concatenate(W), material=0))
    o = fine("slit")[0]
    v = studio.points(o).reshape(241, 25, 3)[::15, ::4].reshape(-1, 3)
    i = np.arange(17 * 7).reshape(17, 7)
    f = np.concatenate([np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:]], -1).reshape(-1, 3), np.stack([i[:-1, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 3)])
    a, h = np.meshgrid(np.linspace(-1, 1, 17), np.linspace(-1, 1, 7), indexing="ij")
    shine = ((1 - .8 * np.abs(a) ** 2) * np.exp(-(h / .42) ** 2)).ravel()
    j, w = four(tied(len(v), "head"))
    prims.append(dict(v=v + normals(v, f) * .0085, n=normals(v, f), f=f, colour=shine[:, None] * C(.05, .40, 1.), joints=j, weights=w, material=3))
    write_glb(path, rig, prims, images, moves(rig))
    top = max(p["v"][:, 2].max() for p in prims)
    facts = dict(speed=round(GAIT["stride"] / GAIT["period"], 3), top=round(float(top), 3), long=round(float(np.ptp(prims[0]["v"][:, 0])), 3))
    path.with_suffix(".json").write_text(json.dumps(facts))
    print(path.name, facts, "faces", sum(len(p["f"]) for p in prims))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--size", type=int, default=2048)
    ap.add_argument("--blend", action="store_true", help="also keep the figure at full detail")
    ap.add_argument("--glow", default="line", choices=("line", "embers"))
    ap.add_argument("--look", type=int, default=0, choices=range(len(LOOKS)))
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    studio = Studio()
    figure, linen, wool = clothes(studio)
    dress(studio, LOOKS[a.look], figure, linen, wool, np.random.default_rng(3 + a.look), glow=a.glow)
    name = f"clinker.{LOOKS[a.look]['name']}"
    if a.blend:
        studio.bpy.ops.wm.save_as_mainfile(filepath=str((a.out / f"{name}.blend").resolve()))
    light(studio, a.out / f"{name}.glb", figure, linen, wool, a.size)


if __name__ == "__main__":
    main()
