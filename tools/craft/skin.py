"""Real surfaces for spacecraft: paint, metal, foil, cloth, markings, wear and dust, baked into one set of pictures.

    pip install bpy numpy scipy pillow
    python3 tools/craft/build.py mars [model ...]        # calls dress() for the models listed in SKIN of tools/craft/mars.py

Takes a kit.py Craft or a mesh of NASA 3D Resources, unwraps it once in Blender, bakes what the surface is (place, normal,
hollows, edges, NASA's own drawing) with Cycles and paints the rest over it: seams, rivets, creases, scratches, dust.
Writes plain glTF 2.0: one mesh, TEXCOORD_0, JPEG colour, normal and occlusion-roughness-metal (docs/craft.md).
The patterns are drawn, not measured; what is drawn is said in modelNote of the card.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import io
import json
import math
import struct
from pathlib import Path

import bpy
import bmesh
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from PIL import Image
from scipy import ndimage

import kit
from pack import pack

GRIME = [1.]                                        # how dirty paint is; a craft that never landed is nearly clean
DUST = np.array((.40, .205, .105), "f4")            # settled dust of Mars, linear; Pancam and Mastcam-Z give .3-.45 in red


# --- noise on points in metres ------------------------------------------------
def _hash(i, j, k, s):
    h = (i * 374761393 + j * 668265263 + k * 2147483647 + s * 1274126177) & 0xffffffff
    h = ((h ^ (h >> 13)) * 1274126177) & 0xffffffff
    h = ((h ^ (h >> 15)) * 2246822519) & 0xffffffff
    return h ^ (h >> 16)


def value(p, f, seed=0):
    """Smooth noise -1..1 with one feature every 1/f metres; f may differ by axis."""
    q = p * np.asarray(f, "f4") + 31.7
    c = np.floor(q)
    u = q - c
    u = u * u * u * (u * (u * 6 - 15) + 10)
    c = c.astype(np.int64)
    out = np.zeros(len(p), "f4")
    for dx in (0, 1):
        wx = u[:, 0] if dx else 1 - u[:, 0]
        for dy in (0, 1):
            wy = wx * (u[:, 1] if dy else 1 - u[:, 1])
            for dz in (0, 1):
                w = wy * (u[:, 2] if dz else 1 - u[:, 2])
                out += w * (_hash(c[:, 0] + dx, c[:, 1] + dy, c[:, 2] + dz, seed) * (2 / 4294967295) - 1).astype("f4")
    return out


def fbm(p, f, octaves=3, seed=0):
    out, a, total = np.zeros(len(p), "f4"), 1., 0.
    for k in range(octaves):
        out += a * value(p, np.asarray(f, "f4") * 2.03 ** k, seed + k * 7)
        total += a
        a *= .5
    return out / total * 1.6


def facets(p, f, seed=0):
    """Flat facets meeting in sharp creases, as in crumpled foil. Height in units of 1/f."""
    q = p * np.float32(f) + 13.1
    base = np.floor(q - .5).astype(np.int64)
    best = np.full(len(p), 9., "f4")
    second = np.full(len(p), 9., "f4")
    hb, hs = np.zeros(len(p), "f4"), np.zeros(len(p), "f4")
    for d in range(8):
        c = base + np.array((d & 1, d >> 1 & 1, d >> 2 & 1))
        r = [(_hash(c[:, 0], c[:, 1], c[:, 2], seed + k) / 4294967295).astype("f4") for k in range(6)]
        v = q - (c + .2 + .6 * np.stack(r[:3], 1)).astype("f4")
        dist = np.sqrt((v * v).sum(1))
        h = sum(v[:, k] * (r[3 + k] * 2 - 1) for k in range(3))
        near = dist < best
        mid = ~near & (dist < second)
        hs = np.where(near, hb, np.where(mid, h, hs))
        second = np.where(near, best, np.where(mid, dist, second))
        hb = np.where(near, h, hb)
        best = np.where(near, dist, best)
    w = .5 + .5 * np.clip((second - best) / .10, 0, 1)
    return hb * w + hs * (1 - w)


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, w):
    return a + (b - a) * (w[:, None] if np.ndim(a) > 1 and np.ndim(w) == 1 else w)


# --- what every material looks like -------------------------------------------
class Spots:
    """Texels of one material: place p, normal n (Y up), edge 0..1, hollow 0..1, rim: metres to the border of the plate."""

    def __init__(self, s, i):
        for k, v in s.items():
            setattr(self, k, v[i])
        a = np.abs(self.n)
        ax = a.argmax(1)
        self.a = np.where(ax == 0, self.p[:, 2], self.p[:, 0])            # two axes along the plate
        self.b = np.where(ax == 1, self.p[:, 2], self.p[:, 1])


def rivets(s, pitch=.042, at=.014, r=.0042):
    along = np.where(s.across, s.b, s.a)
    d = np.hypot((along / pitch + .5) % 1 * pitch - pitch / 2, s.rim - at)
    return np.where(s.plate > .02, np.clip(1 - (d / r) ** 2, 0, 1) ** .5, 0.).astype("f4")


def seams(s, size=.36, w=.0035):
    """Joints of sheets laid over a large plate."""
    d = np.minimum(np.abs((s.a / size + .37) % 1 - .5), np.abs((s.b / (size * .8) + .21) % 1 - .5)) * size
    return np.where((s.plate > .16) & (s.rim > .03), np.exp(-(d / w) ** 2), 0.).astype("f4")


def ring(s, pitch=.042, at=.014):
    """The shade round every rivet and along the border of a plate."""
    along = np.where(s.across, s.b, s.a)
    d = np.hypot((along / pitch + .5) % 1 * pitch - pitch / 2, s.rim - at)
    return np.where(s.plate > .02, np.exp(-((d - .0055) / .0022) ** 2) + .5 * np.exp(-(s.rim / .004) ** 2), 0.).astype("f4")


def scratches(s, seed=5):
    a = value(s.p, (9, 260, 9), seed) * value(s.p, (5, 5, 5), seed + 1)
    b = value(s.p, (240, 12, 12), seed + 2) * value(s.p, (6, 6, 6), seed + 3)
    return np.clip(np.maximum(a, b) - .42, 0, 1) * 2.2


def foil(s, tint, black=False):
    h = facets(s.p, 11, 1) * .011 + facets(s.p, 27, 2) * .0036 + facets(s.p, 70, 3) * .0011
    tape = np.where(s.plate > .05, np.exp(-((np.abs((s.a / .31 + .13) % 1 - .5) * .31) / .011) ** 4), 0)
    c = np.asarray(tint, "f4") * (1 + .10 * fbm(s.p, 5, 2, 11) + .07 * value(s.p, 40, 12))[:, None]
    c = mix(c, c * np.array((.93, .9, .88), "f4"), tape * .8)
    return c, .30 + .08 * value(s.p, 19, 13) + .10 * tape, np.full(len(h), .15 if black else .95, "f4"), h * (1 - .6 * tape)


def paint(s, tint, plates=True, metal=(.52, .53, .54), chips=.5):
    c = np.asarray(tint, "f4") * .74 * (1 + .05 * fbm(s.p, 3, 3, 21) + .035 * value(s.p, 60, 22))[:, None]
    speck = step(.55, .8, value(s.p, 95, 28)) * step(-.2, .5, value(s.p, 6, 29))
    grime = np.clip(step(.0, .9, fbm(s.p, (16, 1.6, 16), 3, 23)) * .34 + np.clip(1 - s.hollow, 0, 1) * .45 + speck * .30, 0, 1) * GRIME[0]
    c = mix(c, c * np.array((.58, .47, .35), "f4"), grime)
    j, r = (seams(s), rivets(s)) if plates else (np.zeros(len(c), "f4"),) * 2
    h = .00012 * value(s.p, 120, 24) - .0016 * j + .0011 * r
    rough = .50 + .07 * fbm(s.p, 11, 2, 25)
    wear = np.clip(step(.35, .85, s.edge + .45 * fbm(s.p, 34, 3, 26) * chips * 2 - .20) + scratches(s) * .5 * chips, 0, 1)
    c = mix(c * (1 - .70 * j - .22 * ring(s))[:, None], np.asarray(metal, "f4") * (1 + .1 * value(s.p, 90, 27))[:, None], wear)
    return c, mix(rough, .38, wear), wear * .9, h - .0002 * wear


def bare(s, tint, rough=.36, plates=True):
    grain = value(s.p, (420, 9, 420), 31) * .5 + value(s.p, (9, 300, 9), 32) * .3
    cloud = fbm(s.p, 4, 3, 33)
    j, r = (seams(s, .3), rivets(s)) if plates else (np.zeros(len(s.p), "f4"),) * 2
    c = np.asarray(tint, "f4") * .60 * (1 + .09 * cloud + .07 * grain - .55 * j - .20 * ring(s) + .10 * r)[:, None]
    c = mix(c, c * np.array((.70, .60, .50), "f4"), np.clip(1 - s.hollow, 0, 1) * .5)
    bright = np.clip(s.edge * .8 + scratches(s, 35) * .7, 0, 1)
    c = mix(c, np.clip(np.asarray(tint, "f4") * .86, 0, 1), bright)
    return c, np.clip(rough + .07 * cloud + .06 * grain - .08 * bright, .15, 1), np.full(len(c), .92, "f4"), .00008 * grain - .0014 * j + .0010 * r


def anodised(s, tint):
    c, _, _, h = paint(s, np.asarray(tint) * .44, True, chips=.35)
    return c, .52 + .06 * fbm(s.p, 13, 2, 41), .25 + .5 * step(.5, .9, s.edge), h


def composite(s, tint):
    """Black composite: a twill of 6 mm tows under resin."""
    t = ((np.floor(s.a / .006) + np.floor(s.b / .006)) % 4 < 2).astype("f4")
    c = np.asarray(tint, "f4") * (.030 + .016 * t + .010 * fbm(s.p, 7, 2, 51))[:, None]
    wear = step(.45, .9, s.edge + .3 * value(s.p, 50, 52)) * .5
    return mix(c, np.full(3, .20, "f4"), wear), .42 + .10 * t + .06 * value(s.p, 9, 53), np.full(len(c), .1, "f4"), .00016 * t


def cells(s, tint):
    """Solar cells: dark glass, fine threads, two wide ones."""
    threads = np.exp(-(((s.a / .0125 + .5) % 1 - .5) * .0125 / .0009) ** 2)
    bus = np.exp(-(((s.b / .034 + .5) % 1 - .5) * .034 / .0014) ** 2)
    tone = _hash(np.floor(s.a / .07).astype(np.int64), np.floor(s.b / .04).astype(np.int64), np.zeros(len(s.p), np.int64), 61) / 4294967295
    c = np.array((.012, .017, .046), "f4") * (.75 + .6 * tone.astype("f4"))[:, None]
    c = mix(c, np.array((.34, .34, .33), "f4"), np.clip(threads * .30 + bus * .75, 0, 1))
    return c, .16 + .05 * value(s.p, 30, 62) + .25 * bus, .5 * bus, -.0001 * threads


def lens(s, tint):
    return np.full((len(s.p), 3), .012, "f4") * np.asarray(tint, "f4"), np.full(len(s.p), .06, "f4"), np.zeros(len(s.p), "f4"), np.zeros(len(s.p), "f4")


def cloth(s, tint, tile=.004, stitch=.11, loose=.5):
    weave = np.sin(s.a / tile * math.pi) * np.sin(s.b / tile * math.pi)
    d = np.minimum(np.abs((s.a / stitch) % 1 - .5), np.abs((s.b / stitch) % 1 - .5)) * stitch
    line = np.exp(-(d / .003) ** 2)
    folds = fbm(s.p, 7, 4, 71)
    c = np.asarray(tint, "f4") * .72 * (1 + .10 * folds + .07 * weave - .22 * line)[:, None]
    c = mix(c, c * np.array((.62, .48, .36), "f4"), step(0, .9, fbm(s.p, 2.3, 3, 72)) * .5)
    return c, np.full(len(c), .88, "f4"), np.zeros(len(c), "f4"), .00025 * weave - .0015 * line + .004 * folds * loose


def ablator(s, tint):
    """Cork and silicone after entry: grains, cracks, streaks of soot along the flow."""
    grain = value(s.p, 160, 81) * .6 + value(s.p, 70, 82) * .4
    crack = 1 - step(0, .07, np.abs(fbm(s.p, 9, 3, 83)))
    soot = step(-.2, .8, fbm(s.p, (14, 1.8, 14), 3, 84) + .5 * value(s.p, 1.3, 85))
    c = np.asarray(tint, "f4") * (1 + .22 * grain - .30 * crack)[:, None]
    c = mix(c, c * .28, soot * .8)
    return c, np.full(len(c), .92, "f4"), np.zeros(len(c), "f4"), .0009 * grain - .0025 * crack


F = kit
KIND = {F.FOIL: foil, F.MYLAR: foil, F.SILVER: bare, F.WHITE: paint, F.DARK: composite, F.CELLS: cells, F.GREY: anodised, F.BLACK: lens}
SPECIAL = {"tan": ablator, "char": ablator, "chute": cloth, "chuteorange": cloth, "bag": cloth, "webbing": cloth, "glass": lens,
           "blackfoil": lambda s, t: foil(s, t, True), "black": composite, "blast": ablator}


# --- Blender: one mesh, one unwrap, the bakes ---------------------------------
def weld(craft):
    """The mesh of a kit.py Craft with its smooth normals; material names go along."""
    pos, nrm, mat, names = [], [], [], sorted(craft.parts)
    for i, name in enumerate(names):
        p, n = (np.array(a, "f4") for a in craft.parts[name])
        pos.append(p)
        nrm.append(n)
        mat.append(np.full(len(p) // 3, i))
    return solid(craft.name, np.concatenate(pos), np.concatenate(nrm), np.concatenate(mat), names)


def solid(name, pos, nrm, mat, names):
    # Points are one only inside one material: a cap and a tube keep their own borders.
    key = np.concatenate([np.round(pos * 20000).astype(np.int64), np.repeat(mat, 3)[:, None]], 1)
    _, first, index = np.unique(key, axis=0, return_index=True, return_inverse=True)
    tri = index.reshape(-1, 3)
    good = (tri[:, 0] != tri[:, 1]) & (tri[:, 1] != tri[:, 2]) & (tri[:, 0] != tri[:, 2])
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(pos[first].tolist(), [], tri[good].tolist())
    for m in names:
        mesh.materials.append(bpy.data.materials.new(m))
    mesh.polygons.foreach_set("material_index", mat[good].astype("i4"))
    mesh.polygons.foreach_set("use_smooth", np.ones(good.sum(), bool))
    if len(mesh.polygons) == good.sum():
        mesh.normals_split_custom_set(nrm.reshape(-1, 3, 3)[good].reshape(-1, 3).tolist())
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def hidden(obj, rays=26):
    """Take away the faces that no eye can see: closed boxes inside other boxes."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    tree = BVHTree.FromBMesh(bm)
    size = max(obj.dimensions) * 2
    ways = []
    for i in range(rays):                                   # an even ball of directions
        y = 1 - 2 * (i + .5) / rays
        a = i * 2.399963
        ways.append(Vector((math.sqrt(1 - y * y) * math.cos(a), y, math.sqrt(1 - y * y) * math.sin(a))))
    shut = []
    for f in bm.faces:                                      # a large plate may be covered in its middle and bare at a corner
        n, c, corners = f.normal, f.calc_center_median(), [v.co for v in f.verts]
        spots = [c]
        if f.calc_area() > 2e-5 * min(1, (size / 2) ** 2):
            spots += [c.lerp(v, t) for v in corners for t in (.45, .9)] + [c.lerp((v + w) / 2, .85) for v, w in zip(corners, corners[1:] + corners[:1])]
        if not any(tree.ray_cast(c + n * (2e-4 if w.dot(n) > 0 else -2e-4), w, size)[0] is None for c in spots for w in ways):
            shut.append(f.index)
    if shut:
        bm.faces.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[bm.faces[i] for i in shut], context="FACES")
        bm.to_mesh(obj.data)
    bm.free()
    return len(shut)


def plates(obj):
    """Area of the flat piece each face belongs to."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bm.faces.ensure_lookup_table()
    area, seen = np.zeros(len(bm.faces), "f4"), np.zeros(len(bm.faces), bool)
    for f in bm.faces:
        if seen[f.index]:
            continue
        seen[f.index], stack, group = True, [f], []
        while stack:
            g = stack.pop()
            group.append(g.index)
            for e in g.edges:
                for q in e.link_faces:
                    if not seen[q.index] and q.normal.dot(f.normal) > .985 and q.material_index == f.material_index:
                        seen[q.index] = True
                        stack.append(q)
        area[group] = sum(bm.faces[i].calc_area() for i in group)
    bm.free()
    return area


def unwrap(obj, size):
    layer = obj.data.uv_layers.new(name="atlas")
    obj.data.uv_layers.active = layer
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0, correct_aspect=False, scale_to_bounds=False)
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method="ADD", margin=1.5 / size, shape_method="CONCAVE")
    bpy.ops.object.mode_set(mode="OBJECT")


class Baker:
    def __init__(self, obj, size):
        self.obj, self.size = obj, size
        s = bpy.context.scene
        s.render.engine = "CYCLES"
        s.cycles.device = "CPU"
        s.cycles.use_denoising = False
        s.render.bake.margin = 0
        s.render.bake.use_selected_to_active = False
        if not s.world:
            s.world = bpy.data.worlds.new("world")
        s.world.light_settings.distance = max(obj.dimensions) * .35

    def emit(self, build, samples=1, kind="EMIT"):
        """`build(nodes, links, material)` gives the socket that shines."""
        image = bpy.data.images.new("bake", self.size, self.size, alpha=True, float_buffer=True, is_data=True)
        image.generated_color = (0, 0, 0, 0)
        added = []
        for m in self.obj.data.materials:
            m.use_nodes = True
            nodes, links = m.node_tree.nodes, m.node_tree.links
            old = [(l.from_socket, l.to_socket) for n in nodes if n.type == "OUTPUT_MATERIAL" for l in n.inputs[0].links]
            before = set(nodes)
            active = nodes.active
            target = nodes.new("ShaderNodeTexImage")
            target.image = image
            if kind == "EMIT":
                shine, out = nodes.new("ShaderNodeEmission"), nodes.new("ShaderNodeOutputMaterial")
                links.new(build(nodes, links, m), shine.inputs[0])
                links.new(shine.outputs[0], out.inputs[0])
                out.is_active_output = True
                for n in nodes:
                    n.select = False
            target.select = True
            nodes.active = target
            added.append((m, before, old, active))
        bpy.context.scene.cycles.samples = samples
        bpy.ops.object.select_all(action="DESELECT")
        self.obj.select_set(True)
        bpy.context.view_layer.objects.active = self.obj
        bpy.ops.object.bake(type=kind, margin=0, use_clear=True)
        out = np.empty(self.size * self.size * 4, "f4")
        image.pixels.foreach_get(out)
        for m, before, old, active in added:
            for n in [n for n in m.node_tree.nodes if n not in before]:
                m.node_tree.nodes.remove(n)
            m.node_tree.nodes.active = active
        bpy.data.images.remove(image)
        return out.reshape(self.size, self.size, 4)[:, :, :3]


def constant(nodes, v):
    n = nodes.new("ShaderNodeCombineXYZ")
    for k in range(3):
        n.inputs[k].default_value = v[k]
    return n.outputs[0]


def from_attribute(name):
    def build(nodes, links, m):
        n = nodes.new("ShaderNodeAttribute")
        n.attribute_name = name
        return n.outputs["Color"]
    return build


def geometry(which, scale=1., shift=0.):
    def build(nodes, links, m):
        g, a = nodes.new("ShaderNodeNewGeometry"), nodes.new("ShaderNodeVectorMath")
        a.operation = "MULTIPLY_ADD"
        links.new(g.outputs[which], a.inputs[0])
        a.inputs[1].default_value, a.inputs[2].default_value = (scale,) * 3, (shift,) * 3
        return a.outputs[0]
    return build


def rounded(radius):
    def build(nodes, links, m):
        b, g, d, one = nodes.new("ShaderNodeBevel"), nodes.new("ShaderNodeNewGeometry"), nodes.new("ShaderNodeVectorMath"), nodes.new("ShaderNodeMath")
        b.samples = 8
        b.inputs["Radius"].default_value = radius
        d.operation, one.operation = "DOT_PRODUCT", "SUBTRACT"
        links.new(b.outputs[0], d.inputs[0])
        links.new(g.outputs["Normal"], d.inputs[1])
        one.inputs[0].default_value = 1
        links.new(d.outputs["Value"], one.inputs[1])
        return one.outputs[0]
    return build


def drawn(channel, look):
    """NASA's own picture or number for a channel; `look[material]` = {color, rough, metal, normal} overrides."""
    key = {"Base Color": "color", "Roughness": "rough", "Metallic": "metal"}[channel]

    def build(nodes, links, m):
        own = look.get(m.name.split("|")[0], {})
        if key in own:
            v = own[key]
            return constant(nodes, v if key == "color" else (v, v, v))
        for n in nodes:
            if n.type == "BSDF_PRINCIPLED" or n.type == "BSDF_DIFFUSE" and key == "color":
                s = n.inputs["Color" if n.type == "BSDF_DIFFUSE" else channel]
                if s.is_linked:
                    return s.links[0].from_socket
                if n.type == "BSDF_PRINCIPLED" and len([q for q in nodes if q.type == "BSDF_DIFFUSE" and q.inputs[0].is_linked]) == 0:
                    v = s.default_value
                    return constant(nodes, v[:3] if key == "color" else (v, v, v))
        return constant(nodes, (.6, .6, .6) if key == "color" else (.55,) * 3 if key == "rough" else (0, 0, 0))
    return build


# --- putting it together ------------------------------------------------------
def dress(source, path, size=2048, dust=.5, tint=DUST, decals=(), seed=0, look=None, paint_over=None, preview=None):
    """`source`: a kit.py Craft, or an object made of NASA's mesh (then `look` tells its materials).
    `dust` 0..1; `decals`: [(centre, out, up, width m, PIL image)]; `paint_over(spots, colour, rough, metal, height)` adds the rest."""
    nasa = look is not None
    GRIME[0] = 1. if dust > 0 else .25
    obj = source if nasa else weld(source)
    gone = hidden(obj)
    area = plates(obj)
    unwrap(obj, size)
    mesh = obj.data
    at = mesh.attributes.new("plate", "FLOAT", "FACE")
    at.data.foreach_set("value", area)
    names = [m.name for m in mesh.materials]
    ident = mesh.attributes.new("ident", "FLOAT", "FACE")
    index = np.empty(len(mesh.polygons), "i4")
    mesh.polygons.foreach_get("material_index", index)
    ident.data.foreach_set("value", (index + 1).astype("f4"))
    span = max(obj.dimensions)
    b = Baker(obj, size)
    ids = np.round(b.emit(from_attribute("ident"))[:, :, 0]).astype(int)
    mask = ids > 0
    lift = 64.
    place = b.emit(geometry("Position", 1., lift)) - lift
    normal = b.emit(geometry("Normal", 1., 2.)) - 2.
    plate = b.emit(from_attribute("plate"))[:, :, 0]
    edge = np.clip(b.emit(rounded(min(.006, span * .004)), 12)[:, :, 0] * 5, 0, 1)
    hollow = np.clip(b.emit(None, 40, "AO")[:, :, 0], 0, 1)
    hollow = np.where(mask, ndimage.gaussian_filter(np.where(mask, hollow, 0), .7) / np.maximum(ndimage.gaussian_filter(mask.astype("f4"), .7), 1e-3), 1)
    # Metres in one texel: the unwrap keeps one scale everywhere.
    uv = np.empty(len(mesh.loops) * 2, "f4")
    mesh.uv_layers["atlas"].data.foreach_get("uv", uv)
    corners = np.empty(len(mesh.loops), "i4")
    mesh.loops.foreach_get("vertex_index", corners)
    co = np.empty(len(mesh.vertices) * 3, "f4")
    mesh.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    if len(mesh.loops) != 3 * len(mesh.polygons):
        raise SystemExit("dress() wants triangles")
    t, w = uv.reshape(-1, 3, 2), co[corners].reshape(-1, 3, 3)
    u, v = t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]
    flat = np.abs(u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0]).sum() * size * size
    texel = math.sqrt(np.linalg.norm(np.cross(w[:, 1] - w[:, 0], w[:, 2] - w[:, 0]), axis=1).sum() / flat)
    # Borders of the charts are borders of the plates.
    chart = mask.copy()
    for ax in (0, 1):
        jump = np.abs(np.diff(ids, axis=ax)) > 0
        far = np.linalg.norm(np.diff(place, axis=ax), axis=2) > texel * 6
        cut = np.zeros_like(mask)
        cut[tuple(slice(1, None) if k == ax else slice(None) for k in (0, 1))] = jump | far
        chart &= ~cut
    rim = ndimage.distance_transform_edt(chart).astype("f4")
    gy, gx = np.gradient(ndimage.gaussian_filter(rim, 1.5))
    # Along which of the two plate axes the border runs.
    du = np.gradient(place, axis=1)
    dv = np.gradient(place, axis=0)
    way = du * gx[:, :, None] + dv * gy[:, :, None]
    ax = np.abs(normal).argmax(2)
    wa, wb = np.where(ax == 0, way[:, :, 2], way[:, :, 0]), np.where(ax == 1, way[:, :, 2], way[:, :, 1])
    n = normal[mask]
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6)
    s = dict(p=place[mask], n=n, edge=edge[mask], hollow=hollow[mask], plate=plate[mask], rim=rim[mask] * texel, across=(np.abs(wa) > np.abs(wb))[mask])
    s["p"] = s["p"] + seed * 7.3
    which = ids[mask]
    count = len(which)
    colour, rough, metal, height = np.zeros((count, 3), "f4"), np.zeros(count, "f4"), np.zeros(count, "f4"), np.zeros(count, "f4")
    tangent = None
    if nasa:
        colour = np.clip(b.emit(drawn("Base Color", look))[mask], 0, 1)
        rough = b.emit(drawn("Roughness", look))[mask][:, 0]
        metal = b.emit(drawn("Metallic", look))[mask][:, 0]
        tangent = b.emit(None, 4, "NORMAL")[mask] * 2 - 1
        tangent = np.where((np.abs(tangent).sum(1) < 1e-3)[:, None] | ~np.isfinite(tangent).all(1)[:, None], (0, 0, 1), tangent)
        for i, name in enumerate(names):                    # materials without a drawing get ours
            own = look.get(name.split("|")[0], {})
            if "kit" in own:
                put(own["kit"], which == i + 1, s, colour, rough, metal, height)
            elif own.get("grain", 1):
                k = which == i + 1
                q = Spots(s, k)
                if k.any():
                    fine = own.get("grain", 1)
                    wear = np.clip(step(.45, .95, q.edge + .4 * fbm(q.p, 34, 3, 26)) * .55 + scratches(q) * .30, 0, 1) * fine
                    colour[k] = mix(colour[k] * (1 + fine * (.07 * fbm(q.p, 6, 3, 21) + .05 * value(q.p, 90, 22)))[:, None], np.full(3, .50, "f4"), wear * .6)
                    rough[k] = np.clip(rough[k] + fine * .07 * fbm(q.p, 13, 3, 25), .05, 1)
                    height[k] = fine * .00015 * value(q.p, 150, 24)
    else:
        for i, name in enumerate(names):
            put(name.split(".")[0], which == i + 1, s, colour, rough, metal, height)
    everything = Spots(s, slice(None))
    everything.p = everything.p - seed * 7.3
    everything.which, everything.names = which, names
    for centre, out, up, width, picture in decals:              # laid where a line from outside meets the craft
        eye = np.array(centre, "f4") + np.array(Vector(out).normalized(), "f4") * span
        d = everything.p - eye
        w = -d @ np.array(Vector(out).normalized(), "f4")
        off = np.linalg.norm(d + w[:, None] * np.array(Vector(out).normalized(), "f4"), axis=1)
        hit = np.where(off < max(texel * 2, .006))[0]
        if not len(hit):
            raise SystemExit("no surface under a marking at " + str(centre))
        centre = everything.p[hit[w[hit].argmin()]]
        stamp(everything, colour, rough, metal, centre, out, up, width, picture)
    if paint_over:
        paint_over(everything, colour, rough, metal, height)
    if dust > 0:
        soil(everything, colour, rough, metal, height, dust, tint)
    # Pictures: colour, normal, occlusion-roughness-metal; empty texels take the nearest one.
    near = ndimage.distance_transform_edt(~mask, return_distances=False, return_indices=True)

    def spread(v):
        a = np.zeros((size, size, *v.shape[1:]), "f4")
        a[mask] = v
        return a[near[0], near[1]]
    H = spread(height)
    gx = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) / (2 * texel)
    gy = (np.roll(H, -1, 0) - np.roll(H, 1, 0)) / (2 * texel)
    inside = ndimage.binary_erosion(mask, iterations=1)
    gx, gy = (np.clip(np.where(inside, g, 0), -1.2, 1.2) for g in (gx, gy))
    N = np.dstack([-gx, -gy, np.ones_like(gx)])
    if tangent is not None:
        T = spread(tangent.astype("f4"))
        N[:, :, :2] += T[:, :, :2] / np.maximum(T[:, :, 2:3], .25)
    N /= np.linalg.norm(N, axis=2, keepdims=True)
    C = spread(np.clip(colour, 0, 1))
    C = np.where(C <= .0031308, C * 12.92, 1.055 * np.maximum(C, 1e-6) ** (1 / 2.4) - .055)
    M = np.dstack([spread(np.clip(.12 + .88 * hollow[mask], 0, 1)), spread(np.clip(rough, .04, 1)), spread(np.clip(metal, 0, 1))])
    half = size // 2 if size > 1024 else size

    def jpeg(a, side, q, full=False):
        im = Image.fromarray((np.clip(a[::-1], 0, 1) * 255 + .5).astype("u1"))
        if side != size:
            im = im.resize((side, side), Image.BOX)
        out = io.BytesIO()
        im.save(out, "JPEG", quality=q, subsampling=0 if full else 2, optimize=True)
        return out.getvalue()
    pictures = [jpeg(C, size, 88), jpeg(M, half, 84, True), jpeg(N * .5 + .5, half, 88, True)]
    faces = write(obj, path, pictures)
    print(f"  {Path(path).stem}: {faces} triangles, {gone} hidden taken away, {texel * 1000:.1f} mm a texel, filled {mask.mean():.0%}, {Path(path).stat().st_size // 1000} KB", flush=True)
    return faces


def put(name, k, s, colour, rough, metal, height):
    if not k.any():
        return
    finish, tint = kit.MATERIALS[name]
    colour[k], rough[k], metal[k], height[k] = SPECIAL.get(name, KIND[finish])(Spots(s, k), tint)


def stamp(s, colour, rough, metal, centre, out, up, width, picture):
    """A marking laid on from outside, as film or stencil."""
    out, up = Vector(out).normalized(), Vector(up)
    up = (up - out * up.dot(out)).normalized()
    right = up.cross(out)
    d = s.p - np.array(centre, "f4")
    tall = width * picture.height / picture.width
    u, v, w = d @ np.array(right) / width + .5, .5 - d @ np.array(up) / tall, d @ np.array(out)
    k = (u > 0) & (u < 1) & (v > 0) & (v < 1) & (np.abs(w) < width * .35 + .02) & (s.n @ np.array(out) > .45)
    if not k.any():
        raise SystemExit("a marking fell past the craft at " + str(centre))
    a = np.asarray(picture.convert("RGBA"), "f4") / 255
    q = a[(v[k] * picture.height).astype(int), (u[k] * picture.width).astype(int)]
    fade = q[:, 3] * (1 - .35 * step(.2, .9, fbm(s.p[k], 60, 3, 91)))
    colour[k] = mix(colour[k], np.where(q[:, :3] <= .04045, q[:, :3] / 12.92, ((q[:, :3] + .055) / 1.055) ** 2.4) * .8, fade)
    rough[k], metal[k] = mix(rough[k], .5, fade), metal[k] * (1 - fade)


def soil(s, colour, rough, metal, height, amount, tint):
    """Dust: thick on what looks up, in the hollows and low down; streaks on the walls, a thin film everywhere."""
    spread = fbm(s.p, 5, 4, 101)
    up = step(.25, .98, s.n[:, 1] + .30 * spread)
    low = np.exp(-np.clip(s.p[:, 1], 0, None) / .22) * .55
    streak = step(.15, 1., fbm(s.p, (26, 2.2, 26), 3, 102)) * np.clip(1 - np.abs(s.n[:, 1]), 0, 1) * .38
    nook = np.clip(1 - s.hollow, 0, 1) ** 1.5 * .8
    clean = 1 - .45 * step(.3, .9, s.edge)
    w = np.clip(amount * (up * (.95 + .25 * value(s.p, 38, 103)) + low * (1 + .5 * spread) + streak + nook + .13 + .07 * spread) * clean, 0, .97)
    c = np.asarray(tint, "f4") * (1 + .10 * value(s.p, 21, 104) + .08 * value(s.p, 140, 105))[:, None]
    colour[:] = mix(colour, c, w)
    rough[:] = mix(rough, .95, np.clip(w * 1.35, 0, 1))
    metal[:] = metal * (1 - np.clip(w * 1.25, 0, 1))
    height += .0007 * w * fbm(s.p, 60, 3, 106)


def write(obj, path, pictures):
    mesh = obj.data
    loops = len(mesh.loops)
    corners, uv, nrm, co = np.empty(loops, "i4"), np.empty(loops * 2, "f4"), np.empty(loops * 3, "f4"), np.empty(len(mesh.vertices) * 3, "f4")
    mesh.loops.foreach_get("vertex_index", corners)
    mesh.uv_layers["atlas"].data.foreach_get("uv", uv)
    mesh.corner_normals.foreach_get("vector", nrm)
    mesh.vertices.foreach_get("co", co)
    uv = uv.reshape(-1, 2) * (1, -1) + (0, 1)
    table = np.concatenate([co.reshape(-1, 3)[corners], np.round(nrm.reshape(-1, 3) * 500) / 500, uv], 1).astype("<f4")
    table, index = np.unique(table, axis=0, return_inverse=True)
    index = index.reshape(-1)
    small = len(table) < 65536
    table[:, 3:6] /= np.maximum(np.linalg.norm(table[:, 3:6], axis=1, keepdims=True), 1e-6)
    parts = [(table[:, :3].tobytes(), "VEC3"), (table[:, 3:6].tobytes(), "VEC3"), (table[:, 6:8].tobytes(), "VEC2"), (index.astype("<u2" if small else "<u4").tobytes(), "SCALAR")]
    blob, views, accessors = bytearray(), [], []
    for i, (data, kind) in enumerate(parts):
        views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data), target=34963 if i == 3 else 34962))
        accessors.append(dict(bufferView=i, componentType=(5123 if small else 5125) if i == 3 else 5126, count=len(index) if i == 3 else len(table), type=kind))
        blob += data + bytes(-len(data) % 4)
    accessors[0].update(min=table[:, :3].min(0).tolist(), max=table[:, :3].max(0).tolist())
    images = []
    for name, data in zip(("colour", "occlusion-roughness-metal", "normal"), pictures):
        images.append(dict(name=name, mimeType="image/jpeg", bufferView=len(views)))
        views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data)))
        blob += data + bytes(-len(data) % 4)
    doc = dict(asset=dict(version="2.0", generator="GENESIS tools/craft/skin.py, Blender"), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=obj.name, mesh=0)],
               meshes=[dict(name=obj.name, primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2), indices=3, material=0)])],
               materials=[dict(name="skin", doubleSided=True, normalTexture=dict(index=2), occlusionTexture=dict(index=1),
                               pbrMetallicRoughness=dict(baseColorTexture=dict(index=0), metallicRoughnessTexture=dict(index=1), metallicFactor=1, roughnessFactor=1))],
               textures=[dict(source=i, sampler=0) for i in range(3)], samplers=[dict(magFilter=9729, minFilter=9987, wrapS=33071, wrapT=33071)],
               images=images, accessors=accessors, bufferViews=views, buffers=[dict(byteLength=len(blob))])
    head = json.dumps(doc, separators=(",", ":")).encode()
    head += b" " * (-len(head) % 4)
    Path(path).write_bytes(b"glTF" + struct.pack("<III", 2, 28 + len(head) + len(blob), len(head)) + b"JSON" + head + struct.pack("<I", len(blob)) + b"BIN\0" + blob)
    pack(path)
    return len(index) // 3
