"""Stones and ground seen from a step away, for examples/atlas/ground.js.

    pip install bpy numpy pillow
    python3 tools/blender/ground.py OUT_DIR [--only NAME,NAME] [--size 1024]

Everything is modelled: a stone is a hull of random corners broken by planes, worn, chipped and pitted; a
patch of ground is a bed with hundreds or thousands of these stones lying on it, photographed from straight
above by an orthographic camera. Whatever crosses an edge of a patch is repeated on the other side.

Writes OUT_DIR/stones.bin (twelve stones, five levels), <patch>_shape.webp (slope east, slope up the
picture, height), <patch>_tone.webp (brightness, stone or fines, openness to the sky),
<patch>_deep.bin (heights at half the size: differences along a row in 1/4095, low bytes, then high ones, zlib)
and ground.json.
stones.bin, little endian, zlib:
  uint32 stones, levels; per stone and level uint32 vertices, indices; then per part the vertices (12 bytes:
  int16 x4 place in stone radii / 16384 with y up and the soil line at 0, openness; int8 x4 normal) and
  uint16 indices, padded to 4 bytes
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import json
import math
import random
import struct
import sys
import tempfile
import zlib
from pathlib import Path

import bpy
import bmesh
import numpy as np
from mathutils import Euler, Vector, noise
from mathutils.bvhtree import BVHTree
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from surfaces import cracks, fbm, smooth      # noqa: E402

KINDS = ("block", "pebble", "plate")          # four stones of each
EACH = 4
LEVELS = (16, 48, 160, 560, 2000)             # triangles
SHARP = (180, 80, 55, 50, 50)                 # degrees between the faces of a hard edge
BURIED = -.34                                 # open below this height


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def modify(ob, kind, **settings):
    m = ob.modifiers.new(kind, kind)
    for k, v in settings.items():
        setattr(m, k, v)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.modifier_apply(modifier=m.name)


def hull(rng, kind):
    mesh = bmesh.new()
    size = {"block": (1, rng.uniform(.62, .92), rng.uniform(.55, .85)), "pebble": (1, rng.uniform(.7, .95), rng.uniform(.5, .75)),
            "plate": (1, rng.uniform(.65, .95), rng.uniform(.17, .28))}[kind]
    for _ in range({"block": rng.randint(12, 19), "pebble": 46, "plate": rng.randint(16, 26)}[kind]):
        d = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1))).normalized()
        if kind == "plate":                    # corners of a slab: around its rim, on its two faces
            a = rng.uniform(0, 6.2832); d = Vector((math.cos(a), math.sin(a), rng.choice((-1, 1))))
        mesh.verts.new([d[i] * size[i] * rng.uniform(.84, 1.06) for i in range(3)])
    bmesh.ops.convex_hull(mesh, input=mesh.verts)
    for _ in range({"block": rng.randint(3, 5), "pebble": 0, "plate": rng.randint(1, 3)}[kind]):
        n = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.uniform(-.2, 1.2) if kind == "block" else rng.uniform(-.2, .2))).normalized()
        reach = max(v.co.dot(n) for v in mesh.verts)
        cut = bmesh.ops.bisect_plane(mesh, geom=mesh.verts[:] + mesh.edges[:] + mesh.faces[:], plane_co=n * reach * rng.uniform(.58, .84), plane_no=n, clear_outer=True)
        bmesh.ops.contextual_create(mesh, geom=[e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)])
    bmesh.ops.delete(mesh, geom=[v for v in mesh.verts if not v.link_faces], context="VERTS")
    bmesh.ops.recalc_face_normals(mesh, faces=mesh.faces)
    return mesh


def stone(index):
    kind, rng = KINDS[index // EACH], random.Random(5147 + index)
    mesh = bpy.data.meshes.new(f"stone{index}")
    source = hull(rng, kind)
    source.to_mesh(mesh); source.free()
    ob = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.scene.collection.objects.link(ob)
    if kind != "pebble":
        modify(ob, "BEVEL", width=rng.uniform(.02, .05) * (1 if kind == "block" else .7), segments=2, limit_method="ANGLE", angle_limit=math.radians(20))
    modify(ob, "REMESH", mode="VOXEL", voxel_size=.026 if kind != "plate" else .02)
    modify(ob, "SMOOTH", factor=.5, iterations={"block": 2, "pebble": 26, "plate": 1}[kind])
    seed = Vector([rng.uniform(-50, 50) for _ in range(3)])
    points = [v.co.copy() for v in ob.data.vertices]
    pits = [(rng.choice(points), rng.uniform(.05, .17)) for _ in range({"block": rng.randint(8, 14), "pebble": 3, "plate": 5}[kind])]
    normals = [v.normal.copy() for v in ob.data.vertices]
    for v, n in zip(ob.data.vertices, normals):
        p = v.co.copy()
        if kind == "pebble":
            lift = .05 * noise.noise(p * 1.5 + seed) + .008 * noise.fractal(p * 6 + seed, 1., 2.1, 3)
        else:
            lift = (.055 if kind == "block" else .02) * noise.noise(p * 1.9 + seed)
            ledge = noise.noise(p * 3.1 - seed)
            lift += (.036 if kind == "block" else .012) * (round(ledge * 3) / 3 - .3 * ledge) + .020 * noise.fractal(p * 7 + seed, 1., 2.1, 4) * (1 if kind == "block" else .5)
        if kind == "plate":                    # beds: the rim of a slab breaks back in thin steps
            bed = math.floor((p.z + .012 * noise.noise(p * 2 + seed)) / .055)
            lift += (noise.noise(Vector((bed * 7.3, p.x * 1.3, p.y * 1.3)) + seed) * .05 - .01) * (1 - abs(n.z)) ** .5
        for centre, r in pits:
            d = (p - centre).length / r
            if d < 1:
                lift -= .30 * r * (1 - d * d) * (1 if kind == "block" else .5)
        v.co = p + n * lift
    modify(ob, "SMOOTH", factor=.35, iterations=1)
    if kind != "plate":                        # stones come to rest on a broad side
        ob.data.transform(Euler((rng.uniform(-.25, .25), rng.uniform(-.25, .25), 0)).to_matrix().to_4x4())
    co = np.array([v.co for v in ob.data.vertices])
    lift = -(co[:, 2].min() + rng.uniform(*{"block": (.24, .38), "pebble": (.18, .34), "plate": (.42, .62)}[kind]) * np.ptp(co[:, 2]))
    co = (co + (0, 0, lift)) / np.hypot(co[:, 0], co[:, 1]).max()
    ob.data.vertices.foreach_set("co", co.astype(np.float32).ravel()); ob.data.update()
    ob.data.shade_smooth()
    return ob


def openness(tree, p, n):
    """Share of the sky seen from the point, with the soil in the way."""
    side = n.orthogonal().normalized(); other = n.cross(side); free = 0
    for i in range(48):
        z = math.sqrt((i + .5) / 48); a = i * 2.3999632
        d = (side * math.cos(a) + other * math.sin(a)) * math.sqrt(1 - z * z) + n * z
        free += d.z > -.05 and tree.ray_cast(p + n * .012, d, .8)[0] is None
    return free / 48


def reduced(ob, triangles, sharp, tree):
    copy = ob.copy(); copy.data = ob.data.copy(); bpy.context.scene.collection.objects.link(copy)
    mesh = bmesh.new(); mesh.from_mesh(copy.data)
    bmesh.ops.bisect_plane(mesh, geom=mesh.verts[:] + mesh.edges[:] + mesh.faces[:], plane_co=(0, 0, BURIED), plane_no=(0, 0, -1), clear_outer=True)
    bmesh.ops.triangulate(mesh, faces=mesh.faces); mesh.to_mesh(copy.data); mesh.free()
    modify(copy, "DECIMATE", ratio=min(1, triangles / len(copy.data.polygons)), use_collapse_triangulate=True)
    mesh = bmesh.new(); mesh.from_mesh(copy.data); bmesh.ops.triangulate(mesh, faces=mesh.faces)
    bmesh.ops.split_edges(mesh, edges=[e for e in mesh.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(sharp)])
    mesh.normal_update(); mesh.verts.index_update()
    rows = [(*v.co, *v.normal, openness(tree, v.co, v.normal)) for v in mesh.verts]
    faces = [tuple(v.index for v in f.verts) for f in mesh.faces]
    mesh.free(); bpy.data.objects.remove(copy)
    return np.array(rows), np.array(faces)


def write_stones(path, stones):
    head, body = struct.pack("<II", len(stones), len(LEVELS)), b""
    for ob in stones:
        tree = BVHTree.FromObject(ob, bpy.context.evaluated_depsgraph_get())
        for n, sharp in zip(LEVELS, SHARP):
            v, f = reduced(ob, n, sharp, tree)
            head += struct.pack("<II", len(v), f.size)
            # Blender is z up; here y is up and z looks south, which keeps the triangles' turn.
            place = np.stack([v[:, 0], v[:, 2], -v[:, 1], v[:, 6]], 1) * 16384
            normal = np.stack([v[:, 3], v[:, 5], -v[:, 4], v[:, 3] * 0], 1) * 127
            row = np.zeros(len(v), [("p", "<i2", 4), ("n", "i1", 4)]); row["p"] = np.clip(np.round(place), -32767, 32767); row["n"] = np.round(normal)
            index = f.astype("<u2").tobytes()
            body += row.tobytes() + index + bytes(-len(index) % 4)
    path.write_bytes(zlib.compress(head + body, 9))
    print("stones.bin", path.stat().st_size, "bytes", flush=True)


# ---- patches of ground: a bed of heights in metres and what lies on it
class Patch:
    """side: metres; scatter: (count, smallest, largest radius, power, kinds, sink, tone, stone or fines)"""
    def __init__(self, side, bed, scatter=(), seed=1, tone=None, mask=None):
        self.side, self.bed, self.scatter, self.seed, self.tone, self.mask = side, bed, scatter, seed, tone, mask


def ripple(x, y):
    """Wind ripples: long gentle backs, short steep faces, crests that wander, fork and end."""
    p = y * 15 + 1.5 * (fbm(x, y, 2, 3, 41, 3) - .5) * 2 + .5 * (fbm(x, y, 6, 6, 42, 3) - .5) * 2
    q = p - np.floor(p); wave = np.where(q < .72, smooth(0, .72, q), 1 - smooth(.72, 1, q))
    return .0085 * wave * (.45 + .9 * fbm(x, y, 4, 5, 43, 3)) + .010 * fbm(x, y, 3, 3, 44, 3) + .0008 * fbm(x, y, 90, 90, 45, 3)


def slab_bed(x, y):
    """Grit between lava plates, and the older bed under it that shows through in places."""
    old = smooth(.50, .62, fbm(x, y, 5, 5, 66, 5)); level = fbm(x, y, 7, 7, 67, 5) * 8; f = np.floor(level)
    return .030 * old * (.6 + .4 * (f + smooth(.85, 1., level - f)) / 8) + .020 * fbm(x, y, 4, 4, 68, 4) + .005 * fbm(x, y, 40, 40, 69, 4) - .010 * old * (1 - cracks(x, y, 9, 71, .008, .3))


def rock_bed(x, y):
    ridge = 1 - np.abs(fbm(x, y, 4, 4, 81, 6, .55) * 2 - 1); level = fbm(x, y, 6, 5, 82, 5) * 7; f = np.floor(level)
    pits = smooth(.60, .74, fbm(x, y, 34, 34, 85, 3))
    return .055 * ridge + .10 * (f + smooth(.72, 1., level - f)) / 7 + .020 * cracks(x, y, 5, 83, .012, .5) + .016 * fbm(x, y, 26, 26, 84, 5) - .008 * pits + .002 * fbm(x, y, 170, 170, 86, 2)


def bowls(x, y, count, seed, small, large):
    rng = np.random.default_rng(seed); h = np.zeros_like(x)
    for _ in range(count):
        cx, cy = rng.random(2); r = small * (large / small) ** (rng.random() ** 3); dx, dy = (x - cx + .5) % 1 - .5, (y - cy + .5) % 1 - .5
        t = np.hypot(dx, dy) / r; h += r * .22 * np.where(t < 1, t * t * 1.2 - 1, .2 / np.maximum(t, 1) ** 3) * (t < 3) * rng.uniform(.3, 1)
    return h


GRITTY = lambda x, y: .93 + .14 * fbm(x, y, 9, 9, 7, 4) + .20 * (fbm(x, y, 200, 200, 8, 2) - .5)
PATCHES = {
    "sand": Patch(1.6, ripple, [(170, .0022, .010, 2.6, (0, 1), .1, (.75, 1.1), 1)], 11, lambda x, y: 1.0 + 9 * (ripple(x, y) - .011) + .16 * (fbm(x, y, 220, 220, 9, 2) - .5)),
    "pebbles": Patch(1.6, lambda x, y: .018 * fbm(x, y, 3, 3, 21, 4) + .003 * fbm(x, y, 60, 60, 22, 4),
                     [(16, .022, .042, 1.5, (0, 0, 1, 2), 0, (.7, 1.25), 1), (330, .007, .022, 2.2, (0, 0, 1, 2), 0, (.65, 1.3), 1), (6500, .0018, .007, 2.4, (0, 1), .1, (.6, 1.35), 1)], 12, GRITTY),
    "soil": Patch(1.4, lambda x, y: .030 * fbm(x, y, 4, 4, 31, 5) + .010 * fbm(x, y, 24, 24, 32, 4, .65) + .003 * fbm(x, y, 110, 110, 33, 3) - .012 * (1 - cracks(x, y, 7, 34, .010, .62)),
                  [(600, .006, .020, 2.4, (0, 0, 1), -.05, (.82, 1.12), 0), (6000, .0018, .006, 2.2, (0, 1), .1, (.75, 1.15), 0), (90, .004, .022, 2., (0, 1, 1), 0, (.9, 1.6), 1)], 13, GRITTY),
    "slabs": Patch(2.6, slab_bed, [(34, .16, .42, 1.4, (2,), -.01, (.85, 1.12), 1), (110, .030, .10, 1.5, (0, 2, 2, 2), 0, (.8, 1.15), 1), (900, .008, .030, 1.9, (0, 0, 2), 0, (.75, 1.2), 1), (5200, .003, .008, 2.2, (0, 2), .1, (.7, 1.25), 1)], 14, None, lambda x, y: .9 * smooth(.50, .62, fbm(x, y, 5, 5, 66, 5))),
    "rock": Patch(2., rock_bed, [(150, .006, .030, 2., (0, 0, 2), 0, (.8, 1.2), 1)], 15, lambda x, y: .86 + .28 * fbm(x, y, 7, 7, 87, 5) + .25 * (fbm(x, y, 120, 120, 88, 3) - .5), lambda x, y: np.ones_like(x)),
    "regolith": Patch(1.6, lambda x, y: .020 * fbm(x, y, 4, 4, 51, 4) + 1.0 * bowls(x, y, 200, 52, .005, .07) + .006 * fbm(x, y, 40, 40, 53, 4, .65),
                      [(900, .003, .012, 2.6, (0, 0, 1), -.05, (.9, 1.1), 0), (240, .004, .030, 2.1, (0, 0, 2), 0, (.8, 1.35), 1)], 16, GRITTY),
    # Under a magnifying glass.
    "grains": Patch(.036, lambda x, y: .0004 * fbm(x, y, 5, 5, 91, 3), [(9000, .00020, .00042, 1.1, (1, 1, 0), 0, (.55, 1.5), .5), (260, .0004, .0009, 1.5, (1, 0), 0, (.5, 1.7), 1)], 17, lambda x, y: .6 + 0 * x),
    "dust": Patch(.040, lambda x, y: .0022 * fbm(x, y, 6, 6, 95, 5, .62) + .0006 * fbm(x, y, 70, 70, 96, 3, .7), [(2600, .00012, .0007, 2.3, (0, 0, 1), -.1, (.75, 1.2), 0), (300, .0002, .0011, 1.8, (0, 1), 0, (.7, 1.6), 1)], 18, lambda x, y: .85 + .25 * fbm(x, y, 60, 60, 97, 4)),
    "crystal": Patch(.040, lambda x, y: .0016 * fbm(x, y, 7, 7, 101, 6, .6) + .00028 * cracks(x, y, 26, 102, .006, .2) + .00016 * cracks(x, y, 60, 104, .004, .2) + .0004 * fbm(x, y, 90, 90, 106, 3), (), 19,
                     lambda x, y: .72 + .5 * smooth(.45, .6, fbm(x, y, 44, 44, 103, 3)) + .3 * (fbm(x, y, 150, 150, 105, 2) - .5), lambda x, y: np.ones_like(x)),
}


def shader(name, tone, mask):
    """Gives off the height in red, the brightness in green, stone or fines in blue."""
    m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; t.nodes.clear()
    geo, sep, com, out, em = (t.nodes.new(k) for k in ("ShaderNodeNewGeometry", "ShaderNodeSeparateXYZ", "ShaderNodeCombineXYZ", "ShaderNodeOutputMaterial", "ShaderNodeEmission"))
    t.links.new(geo.outputs["Position"], sep.inputs[0]); t.links.new(sep.outputs[2], com.inputs[0])
    if tone:                                   # the bed carries its own numbers
        at = t.nodes.new("ShaderNodeAttribute"); at.attribute_name = "look"; s2 = t.nodes.new("ShaderNodeSeparateXYZ")
        t.links.new(at.outputs["Vector"], s2.inputs[0]); t.links.new(s2.outputs[0], com.inputs[1]); t.links.new(s2.outputs[1], com.inputs[2])
    else:
        info = t.nodes.new("ShaderNodeObjectInfo"); s2 = t.nodes.new("ShaderNodeSeparateColor"); tc = t.nodes.new("ShaderNodeTexCoord"); no = t.nodes.new("ShaderNodeTexNoise"); mr = t.nodes.new("ShaderNodeMapRange"); mu = t.nodes.new("ShaderNodeMath")
        no.inputs["Scale"].default_value = 5; no.inputs["Detail"].default_value = 5; mr.inputs["From Min"].default_value = .3; mr.inputs["From Max"].default_value = .7; mr.inputs["To Min"].default_value = .78; mr.inputs["To Max"].default_value = 1.22; mu.operation = "MULTIPLY"
        t.links.new(tc.outputs["Object"], no.inputs["Vector"]); t.links.new(no.outputs[0], mr.inputs[0]); t.links.new(info.outputs["Color"], s2.inputs[0]); t.links.new(mr.outputs[0], mu.inputs[0]); t.links.new(s2.outputs[0], mu.inputs[1])
        t.links.new(mu.outputs[0], com.inputs[1]); t.links.new(s2.outputs[1], com.inputs[2])
    t.links.new(com.outputs[0], em.inputs[0]); t.links.new(em.outputs[0], out.inputs[0])
    return m


def photograph(side, size, samples, ao=0):
    s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.device = "CPU"; s.cycles.use_denoising = False; s.cycles.max_bounces = 0; s.cycles.samples = samples; s.cycles.pixel_filter_type = "BOX" if not ao else "BLACKMAN_HARRIS"
    s.render.resolution_x = s.render.resolution_y = size; s.view_settings.view_transform = "Raw"; s.render.image_settings.file_format = "OPEN_EXR"; s.render.image_settings.color_depth = "32"
    if not s.camera:
        ob = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); s.collection.objects.link(ob); s.camera = ob
    cam = s.camera.data; cam.type = "ORTHO"; cam.ortho_scale = side; cam.clip_start = side * .01; cam.clip_end = side * 20; s.camera.location = (side / 2, side / 2, side * 5)
    with tempfile.TemporaryDirectory() as d:
        s.render.filepath = d + "/a.exr"; bpy.ops.render.render(write_still=True); im = bpy.data.images.load(s.render.filepath); im.colorspace_settings.name = "Non-Color"
        px = np.empty(size * size * 4, np.float32); im.pixels.foreach_get(px); bpy.data.images.remove(im)
    return px.reshape(size, size, 4)[..., :3]          # rows from the bottom up


def strewn(name):
    """Where every stone of a patch lies: x, y and radius in metres, kind, sink, tone, mask, turn, which of its kind. tools/macro/lay.py asks the same."""
    p = PATCHES[name]; L = p.side; rng = np.random.default_rng(p.seed)
    placed = []                                # stones do not stand in each other: big ones first
    grid = {}; cell = L / 24
    for count, small, large, power, kinds, sink, tone, mask in p.scatter:
        for _ in range(count):
            r = min(small * (1 - rng.random() * (1 - (small / large) ** power)) ** (-1 / power), large)
            for _ in range(12):
                cx, cy = rng.random(2) * L; a, b = int(cx / cell), int(cy / cell); reach = int(math.ceil((r + large) / cell)) if r > cell * .2 else 1
                near = [q for i in range(-reach, reach + 1) for j in range(-reach, reach + 1) for q in grid.get(((a + i) % 24, (b + j) % 24), ())]
                if name in ("grains", "dust") and r < .0004 or all(math.hypot((cx - q[0] + L / 2) % L - L / 2, (cy - q[1] + L / 2) % L - L / 2) > (r + q[2]) * .8 for q in near):
                    break
            else:
                continue
            grid.setdefault((a, b), []).append((cx, cy, r)); placed.append((cx, cy, r, KINDS[kinds[rng.integers(len(kinds))]], sink, rng.uniform(*tone), mask, rng.uniform(0, 6.2832), rng.integers(EACH)))
    return placed


def patch(name, meshes, out, size):
    p = PATCHES[name]; L = p.side; scene = bpy.context.scene; made = []
    cells, border = 900, .06; span = np.linspace(-border, 1 + border, cells + 1); x, y = np.meshgrid(span, span); h = p.bed(x, y)
    i = np.arange(cells * (cells + 1)).reshape(cells, cells + 1)[:, :-1].ravel(); quads = np.stack([i, i + 1, i + cells + 2, i + cells + 1], 1)
    mesh = bpy.data.meshes.new("bed"); mesh.vertices.add(x.size); mesh.vertices.foreach_set("co", np.stack([x * L, y * L, h], -1).astype(np.float32).ravel())
    mesh.loops.add(quads.size); mesh.loops.foreach_set("vertex_index", quads.astype(np.int32).ravel()); mesh.polygons.add(len(quads)); mesh.polygons.foreach_set("loop_start", np.arange(0, quads.size, 4, dtype=np.int32)); mesh.update(calc_edges=True); mesh.shade_smooth()
    look = mesh.attributes.new("look", "FLOAT_VECTOR", "POINT"); look.data.foreach_set("vector", np.stack([p.tone(x, y) if p.tone else GRITTY(x, y), p.mask(x, y) if p.mask else 0 * x, 0 * x], -1).astype(np.float32).ravel())
    bed = bpy.data.objects.new("bed", mesh); scene.collection.objects.link(bed); mesh.materials.append(shader("bed", True, True)); made.append(bed)
    lying = shader("stone", False, False)
    placed = strewn(name)
    copies = {}
    for cx, cy, r, kind, sink, tone, mask, turn, which in placed:
        base = float(p.bed(np.array([[cx / L]]), np.array([[cy / L]]))[0, 0]) - sink * r
        for dx in (-L, 0, L):
            for dy in (-L, 0, L):
                if -r * 1.2 < cx + dx < L + r * 1.2 and -r * 1.2 < cy + dy < L + r * 1.2:
                    ob = bpy.data.objects.new("s", meshes[KINDS.index(kind) * EACH + which][4 if r > L * .05 else 3 if r > L * .012 else 2 if r > L * .004 else 1]); ob.location = (cx + dx, cy + dy, base); ob.scale = (r, r, r if r < .15 else r * .55); ob.rotation_euler = (0, 0, turn); ob.color = (tone, mask, 0, 1)
                    scene.collection.objects.link(ob); made.append(ob)
    for ms in meshes:
        for m in ms: m.materials.clear(); m.materials.append(lying)
    row = finish(name, L, out, size)
    for ob in made: bpy.data.objects.remove(ob)
    return row


def finish(name, L, out, size):
    """Photographs what stands in the scene and writes the files of a patch; its row of ground.json."""
    look = photograph(L, size, 9); white = bpy.data.materials.new("ao"); white.use_nodes = True; t = white.node_tree; t.nodes.clear(); ao = t.nodes.new("ShaderNodeAmbientOcclusion"); em = t.nodes.new("ShaderNodeEmission"); o = t.nodes.new("ShaderNodeOutputMaterial"); ao.inputs["Distance"].default_value = L * .05; ao.samples = 8; t.links.new(ao.outputs["AO"], em.inputs[0]); t.links.new(em.outputs[0], o.inputs[0])
    bpy.context.view_layer.material_override = white; sky = photograph(L, size, 5, 1)[..., 0]; bpy.context.view_layer.material_override = None
    h, tone, mask = look[..., 0], look[..., 1], look[..., 2]; texel = L / size
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (2 * texel), (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / (2 * texel)
    lo, hi = np.percentile(h, .1), np.percentile(h, 99.95); tone = tone / tone.mean(); n = np.sqrt(gx * gx + gy * gy + 1)
    save = lambda kind, chans, q: Image.fromarray((np.clip(np.stack(chans, -1), 0, 1) * 255 + .5).astype(np.uint8)[::-1]).save(out / f"{name}_{kind}.webp", quality=q, method=6, exact=True)
    save("shape", [gx / n * .5 + .5, gy / n * .5 + .5, (h - lo) / (hi - lo)], 90); save("tone", [tone * .5, mask, sky], 86)
    # Heights again, exact and at half the size: they become the relief of the ground, which needs finer steps than a picture holds.
    half = np.clip((h - lo) / (hi - lo), 0, 1)[::-1].reshape(size // 2, 2, size // 2, 2).mean((1, 3)); half = slope(half, (hi - lo) / (L / (size // 2)), 1.5); q = np.round(half * 4095).astype(np.int32); d = np.diff(q, axis=1, prepend=0).astype(np.int16).view(np.uint16)
    if L > .1: (out / f"{name}_deep.bin").write_bytes(zlib.compress((d & 255).astype(np.uint8).tobytes() + (d >> 8).astype(np.uint8).tobytes(), 9))
    print(name, [(out / f"{name}_{k}.webp").stat().st_size for k in ("shape", "tone")], flush=True)
    return {"side": L, "deep": round(float(hi - lo), 6), "middle": round(float((h.mean() - lo) / (hi - lo)), 4), "stone": round(float(mask.mean()), 4), "sky": round(float(sky.mean()), 4)}

def slope(h, m, s):
    """No face steeper than s: halfway between the ground filled up to that slope and cut down to it. An upright side has
    no room on a map of heights, whatever lies on it is drawn out into stripes. m: heights to texels."""
    for axis in (0, 1): h = (np.roll(h, 1, axis) + 2 * h + np.roll(h, -1, axis)) / 4
    n = int(np.ceil((h.max() - h.min()) * m / s)); up, down = h.copy(), h.copy()
    for y in range(-n, n + 1):
        for x in range(-n, n + 1):
            f = math.hypot(x, y) * s / m
            if 0 < f < 1: r = np.roll(h, (y, x), (0, 1)); np.maximum(up, r - f, out=up); np.minimum(down, r + f, out=down)
    return (up + down) / 2


def as_mesh(rows, faces):
    m = bpy.data.meshes.new("part"); m.from_pydata(rows[:, :3].tolist(), [], faces.tolist()); m.shade_smooth(); return m


def main():
    a = argparse.ArgumentParser(); a.add_argument("out", type=Path); a.add_argument("--only", default=""); a.add_argument("--size", type=int, default=1024); a = a.parse_args()
    a.out.mkdir(parents=True, exist_ok=True); clear(); bpy.context.scene.render.threads_mode = "AUTO"
    stones = [stone(i) for i in range(EACH * len(KINDS))]; names = a.only.split(",") if a.only else ["stones", *PATCHES]
    if "stones" in names:
        write_stones(a.out / "stones.bin", stones); names.remove("stones")
    meshes = []
    for ob in stones:                          # the beds use lighter copies
        ms = []
        for n in (*LEVELS[:4], 9000):
            c = ob.copy(); c.data = ob.data.copy(); bpy.context.scene.collection.objects.link(c); modify(c, "DECIMATE", ratio=min(1, n * 1.4 / len(c.data.polygons))); ms.append(c.data); bpy.data.objects.remove(c)
        meshes.append(ms)
    for ob in stones: bpy.data.objects.remove(ob)
    sheet = a.out / "ground.json"; table = json.loads(sheet.read_text()) if sheet.exists() else {}
    for name in names:
        table[name] = patch(name, meshes, a.out, a.size)
        sheet.write_text(json.dumps({k: table[k] for k in PATCHES if k in table}, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
