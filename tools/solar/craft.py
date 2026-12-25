#!/usr/bin/env python3
"""Spacecraft for the close view of examples/solar (needs `pip install bpy scipy pillow meshoptimizer`), one a run:

    python3 tools/solar/craft.py MODEL.glb ID OUT [--triangles N] [--error METRES]

MODEL.glb comes from NASA 3D Resources (https://github.com/nasa/NASA-3D-Resources, free of copyright); a Draco
file has to be unpacked first, Blender's wheel has no decoder. The pictures of the model stay as NASA painted them,
with their own places on the mesh: one baked sheet for a station of 109 m would leave 10 cm a pixel. Blender joins the
parts, smooths the normals and bakes the shade of the corners; meshoptimizer thins the mesh and keeps the pictures
straight. Materials without a picture get a surface drawn here (foil, film, solar cells, paint): SURFACE.
Writes OUT/ID/:
  model.bin   gzip of: uint32 vertices, two-sided triangles, one-sided triangles; float32 half of the span in metres;
              then the vertices byte plane by byte plane, each a difference from the vertex before (32 bytes a vertex:
              float32 x y z in metres; uint8 layer, metal, roughness, skin; int8 normal, 0; int16 u v / 4096;
              uint16 u v on the shade; uint8 r g b, 0), then the indices the same way as differences of uint32.
              +x flies ahead, +y looks away from the planet (or at the Sun).
  color-N.webp   sheets of 4 x 4 pictures of 1024 (the wide layers), then of 8 x 8 of 512; alpha: 0 a hole, or roughness
  normal-N.webp  the same places: x of the normal on the left half, y on the right one
  shade.webp  the shade of the corners
  look.json   {wide, small}: how many layers of each kind
"""
import argparse, ctypes, gzip, io, json, math, pathlib, re, struct
import bpy, bmesh, meshoptimizer, numpy as np
from PIL import Image
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from scipy.ndimage import gaussian_filter
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

_f, _u, _n = ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_uint), ctypes.c_size_t; from meshoptimizer._loader import lib  # noqa: E402
lib.meshopt_simplifyWithAttributes.argtypes = [_u, _u, _n, _f, _n, _n, _f, _n, _f, _n, ctypes.POINTER(ctypes.c_ubyte), _n, ctypes.c_float, ctypes.c_uint, _f]; lib.meshopt_simplifyWithAttributes.restype = _n   # the wheel forgot to

# metres along the longest side; which way of the model (Blender's axes) flies ahead and which looks up
MODELS = {
    "iss": dict(span=("y", 108.5), ahead=(-1, 0, 0), up=(0, 0, 1), mirror=True),       # the root of NASA's file has a negative scale: Kibo stood to starboard, the words on the hull read backwards
    "hubble": dict(span=("z", 13.2), ahead=(1, 0, 0), up=(0, 0, -1)),
    "webb": dict(span=("y", 21.2), ahead=(1, 0, 0), up=(0, 0, -1)),
    "lro": dict(span=("x", 6.0), ahead=(0, 0, 1), up=(0, 1, 0)),      # instruments and the radar look down at the Moon, the engine backwards
    "juno-probe": dict(span=("x", 20.1), ahead=(1, 0, 0), up=(0, 0, 1)),
}
# name of a material: surface, metres a tile, metal, roughness, colour (None: the model's own)
SURFACE = {
    "iss": [("MLI", "foil", 1.6, .15, .5, (.78, .77, .74)), (".", "paint", 1.5, .2, .55, None)],
    "webb": [("TopReflector|gold", "mirror", 1.4, 1, .09, (1., .72, .30)), ("mirror", "mirror", 1.4, 1, .1, None), ("FoilLayer5|BasePanel", "film", 2.6, .85, .36, (.80, .62, .74)), ("FoilLayer", "film", 2.6, .95, .33, (.86, .87, .89)), ("PURPLEY", "foil", .9, .8, .34, (.74, .56, .68)), ("silverfoil", "foil", .7, .9, .32, (.80, .81, .83)), ("SolarPanel", "cells", .62, .1, .25, (.012, .018, .055)), ("black", "foil", .8, .1, .55, None), ("bracket|silver|Default", "paint", .8, .5, .45, None), ("mli", "foil", .7, .5, .4, None), (".", "paint", .8, .2, .5, None)],
    "juno-probe": [("SolarFaces|solar-face", "cells", .72, .1, .24, (.012, .017, .050)), ("gold|bronze", "foil", .8, .85, .36, None), ("silver", "foil", .7, .85, .34, None), ("Dish|white", "paint", 1., .0, .6, None), ("dkgrey", "paint", .7, .4, .5, None), (".", "foil", .8, .1, .55, None)],
    "lro": [(".", "foil", .6, .8, .36, None)],
    "hubble": [("OTA-black", "paint", .8, .1, .7, (.022, .022, .024)), ("OTA-mirror", "mirror", 4., 1, .05, (.90, .91, .92)), ("SA3-cells", "cells", .64, .1, .25, (.012, .016, .042)), ("SA3", "paint", .8, .3, .5, (.42, .42, .43)), (".", "paint", .8, .2, .5, None)],
}
# pictures that lie on metal or foil, though the file calls them plain: metal, roughness
METAL = {"lro": [("foil", .85, .34)], "hubble": [("hbltel_1|hbltel_2", .55, .42), ("hbltel_4|hbltel_3", .1, .35)]}
# what the skin is made of close up, for the fine relief of probe.js: 0 sheet metal with rivets, 1 crumpled foil, 2 cells under glass, 3 quilted cloth, 4 polished, 5 stretched film
SKIN = {"iss": [("IROSA", 2), ("Cupola", 4), ("Zvezda|Zarya|MLM|MRM|MLI|PMM|BEAM|Docking", 3), ("Payload|STP|AMS|GEDI|EMIT|NLP|AWE|iSEEP", 1), (".", 0)], "hubble": [("OTA-mirror", 4), ("SA3-cells", 2), ("hbltel_1|hbltel_2", 1), ("hbltel_3|hbltel_4", 2), (".", 0)], "lro": [("foil", 1), ("tex_02|shiny", 2), (".", 0)], "webb": [("SolarPanel", 2), ("FoilLayer|BasePanel", 5), ("Reflector|gold|mirror", 4), ("Foil|foil|mli|PURPLEY", 1), (".", 0)], "juno-probe": [("Solar", 2), ("gold|bronze|silver|black", 1), (".", 0)]}
# small boxes on the outside of the station: half the picture is enough
SMALL = re.compile("Payload|GITAI|Bishop|ColKa|NLP|STP|EMIT|AWE|iSEEP|AMS|Letter|GEDI|ELC[34]")


def noise(n, cell, seed):                      # smooth noise that repeats with the tile
    r = np.random.default_rng(seed).random((cell, cell)); i = np.arange(n) * cell / n; a = i.astype(int); f = i - a; f = f * f * (3 - 2 * f); b = (a + 1) % cell; x = lambda g: g[:, a] * (1 - f) + g[:, b] * f; return x(r[a]) * (1 - f)[:, None] + x(r[b]) * f[:, None]


def surface(kind, n=1024):                     # colour (linear shares), roughness, height in shares of the tile
    c = np.ones((n, n, 3)); r = np.ones((n, n)); h = np.zeros((n, n)); y, x = np.mgrid[0:n, 0:n] / n
    if kind == "foil":                         # crumpled foil: flat facets between sharp creases, two sizes
        rng = np.random.default_rng(7); tile = lambda p: np.concatenate([p + [i, j] for i in (-1, 0, 1) for j in (-1, 0, 1)])
        for count, deep in ((26, .0065), (150, .0030), (700, .0011)):
            p = rng.random((count, 2)); g = rng.normal(size=(count, 2)) * deep * math.sqrt(count); q = tile(p); d, i = cKDTree(q).query(np.stack([y, x], -1).reshape(-1, 2), k=3); w = np.exp(-(d - d[:, :1]) * math.sqrt(count) * 9); w /= w.sum(1, keepdims=True); at = np.stack([y, x], -1).reshape(-1, 1, 2) - q[i]; h += ((at * g[i % count]).sum(-1) * w).sum(1).reshape(n, n)
        r += (noise(n, 24, 3) - .5) * .5; c *= (.93 + .1 * noise(n, 9, 4))[..., None]
    if kind == "film":                         # a stretched membrane with seams
        # only the seams: slow waves are drawn by probe.js, 8 bits would show them as steps
        s = np.minimum(np.abs(y - .5), 1); h += .0016 * np.exp(-(s * 260) ** 2); c *= (1 - .10 * np.exp(-(s * 300) ** 2))[..., None]
    if kind == "cells":                        # 8 x 4 cells a tile: dark blue glass, silver threads, clipped corners
        u, v = (x * 8) % 1, (y * 4) % 1; edge = np.minimum(np.minimum(u, 1 - u) / 8, np.minimum(v, 1 - v) / 4); gap = edge < .0022; clip = np.minimum(u, 1 - u) + 2 * np.minimum(v, 1 - v) < .16; thread = (np.abs((v * 30) % 1 - .5) > .455) & ~gap; bus = np.abs(u - .5) < .012; tone = .86 + .28 * np.random.default_rng(5).random((4, 8))[(y * 4).astype(int), (x * 8).astype(int)]
        c *= tone[..., None]; c[thread] *= 1.25; c[bus] = 3.; c[gap | clip] = 4.2; r[gap | clip] = 2.2; r[bus] = 1.6; h += .0006 * (~(gap | clip))
    if kind == "paint": h += .0005 * noise(n, 60, 21) + .0004 * noise(n, 170, 22); c *= (.94 + .08 * noise(n, 7, 23) + .03 * noise(n, 90, 24))[..., None]; r += (noise(n, 12, 25) - .5) * .4
    if kind == "mirror": pass                 # even: a stepped roughness would show as spots
    return c, r, h


def bend(h, k=1.):                             # the normals of a height that repeats
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * h.shape[0] / 2 * k; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * h.shape[0] / 2 * k; l = np.sqrt(gx * gx + gy * gy + 1); d = np.random.default_rng(9).random((2,) + h.shape) / 127; return -gx / l + d[0], gy / l + d[1]   # green looks up the picture, as in glTF; the grain hides the steps of 8 bits


def charts(P, I, N, side, gap=3):              # places on the sheet of shades: neighbours that face one way lie together, rows of boxes
    ax = np.abs(N).argmax(1); face = ax * 2 + (np.take_along_axis(N, ax[:, None], 1)[:, 0] > 0); e = np.sort(np.concatenate([I[:, [0, 1]], I[:, [1, 2]], I[:, [2, 0]]]), axis=1); t = np.tile(np.arange(len(I)), 3); key = (e[:, 0].astype(np.int64) << 24 | e[:, 1]) * 6 + face[t]; o = np.argsort(key, kind="stable"); same = np.flatnonzero(key[o][1:] == key[o][:-1]); a, b = t[o][same], t[o][same + 1]
    n, part = connected_components(coo_matrix((np.ones(len(a)), (a, b)), shape=(len(I),) * 2), directed=False); Q = np.take_along_axis(P[I], np.repeat(np.array([[2, 1], [0, 2], [0, 1]])[ax][:, None], 3, 1), 2); lo = np.full((n, 2), 1e9); hi = -lo; np.minimum.at(lo, np.repeat(part, 3), Q.reshape(-1, 2)); np.maximum.at(hi, np.repeat(part, 3), Q.reshape(-1, 2)); size = hi - lo; order = np.argsort(-size[:, 1])
    def pack(k):
        w = np.ceil(size[order] * k).astype(int) + gap; at = np.zeros((n, 2), int); x = y = row = 0
        for i, (a, b) in enumerate(w.tolist()):
            if a > side: return None
            if x + a > side: x, y, row = 0, y + row, 0
            if y + b > side: return None
            at[i] = x, y; x += a; row = max(row, b)
        return at
    good, bad = 0., side / size.max() * 1.01; best = pack(0.)
    for _ in range(18):
        k = (good + bad) / 2; q = pack(k)
        if q is None: bad = k
        else: good, best = k, q
    if best is None: raise SystemExit("the sheet of shades is too small for so many charts: raise --shade")
    at = np.zeros((n, 2)); at[order] = best; print("charts", n, "cm a pixel", round(100 / max(good, 1e-9), 1), flush=True); return ((Q - lo[part][:, None]) * good + at[part][:, None] + gap / 2) / side


def part_ways(P, I, mi, step=.004, close=.0015):   # two skins on one place flicker: the smaller one steps out of the other
    N = np.cross(P[I[:, 1]] - P[I[:, 0]], P[I[:, 2]] - P[I[:, 0]]); A = np.linalg.norm(N, axis=1); N = N / np.maximum(A, 1e-12)[:, None]; ids = I.astype(np.int64) * 256 + mi[:, None]; u, J = np.unique(ids, return_inverse=True); J = J.reshape(-1, 3); n, comp = connected_components(coo_matrix((np.ones(len(J) * 2), (np.r_[J[:, 0], J[:, 1]], np.r_[J[:, 1], J[:, 2]])), shape=(len(u),) * 2), directed=False); part = comp[J[:, 0]]; area = np.bincount(part, A, n)
    tree = BVHTree.FromPolygons(P.tolist(), I.tolist()); move = np.zeros((n, 3)); hits = np.zeros(n, int)
    for f in np.flatnonzero(A > 2e-4):
        a, b, c = P[I[f]]
        for w in ((.34, .33, .33), (.8, .1, .1), (.1, .8, .1), (.1, .1, .8)):
            for _, m, g, _ in tree.find_nearest_range(Vector(a * w[0] + b * w[1] + c * w[2]), close):
                if part[g] != part[f] and abs(float(N[f] @ N[g])) > .995 and (area[part[f]], part[f]) < (area[part[g]], part[g]): move[part[f]] += N[f] * A[f]; hits[part[f]] += 1; break
            else: continue
            break
    # closed boxes have skins on both sides: each corner steps along its own normal instead
    out = P[(u // 256)].copy(); nv = np.zeros((len(u), 3)); np.add.at(nv, J.reshape(-1), np.repeat(N * A[:, None], 3, 0)); nv /= np.maximum(np.linalg.norm(nv, axis=1), 1e-12)[:, None]; go = hits[comp] > 0; out[go] += nv[go] * step; print("parts", n, "stepped out", int((hits > 0).sum()), flush=True); return out.astype(np.float32), J


def wings(ob):                                 # NASA's small model of Hubble wears the wings of 1993; since 2002 it flies with stiff ones of 7.1 x 2.6 m
    me = ob.data; b = bmesh.new(); b.from_mesh(me); k = 525.5 / 13.2; bmesh.ops.delete(b, geom=[f for f in b.faces if all(abs(v.co.x) > 109 for v in f.verts)], context="FACES"); at = {}
    for n in ("SA3-cells", "SA3-back"): m = bpy.data.materials.new(n); m.use_nodes = True; me.materials.append(m); at[n] = len(me.materials) - 1
    def box(lo, hi, kind=None):
        v = [b.verts.new((x, y, z)) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
        if isinstance(kind, str):
            for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)): b.faces.new([v[i] for i in q]).material_index = at[kind]
            return
        for q, sun in (((0, 1, 3, 2), 0), ((4, 6, 7, 5), 0), ((0, 4, 5, 1), 0), ((2, 3, 7, 6), 0), ((0, 2, 6, 4), 1), ((1, 5, 7, 3), 0)): b.faces.new([v[i] for i in q]).material_index = at["SA3-cells" if kind and sun else "SA3-back"]
    for side in (-1, 1):
        c = side * 171; w = 1.3 * k; box((c - w, -.11 * k, -30.5), (c + w, .11 * k, -24.5)); box((min(side * 84, c), -1.6, -29.1), (max(side * 84, c), 1.6, -25.9))
        for half in (-1, 1):
            for i in range(4): y0, y1 = sorted(half * (.13 + .855 * j) * k for j in (i, i + 1)); box((c - w, y0 + .4, -28.4), (c + w, y1 - .4, -26.8), True)
            for x in (c - w - 1.2, c + w - .3): y0, y1 = sorted((0, half * 3.55 * k)); box((x, y0, -28.9), (x + 1.5, y1, -26.3))
    lid = [v for v in b.verts if v.co.z > 258.55 and v.co.y > -57.2]; bmesh.ops.rotate(b, verts=lid, cent=(0, 57.75, 258.6), matrix=Matrix.Rotation(math.radians(105), 3, "X"))   # the door of the tube stands open in flight
    # NASA's tube is closed with a flat lid: take it off and put in what is there, a black tube with rings, the 2.4 m mirror 8.7 m down and the small mirror 4.9 m ahead of it
    bmesh.ops.delete(b, geom=[f for f in b.faces if all(abs(v.co.z - 258.3) < .05 for v in f.verts)], context="FACES")
    for n in ("OTA-black", "OTA-mirror"): m = bpy.data.materials.new(n); m.use_nodes = True; me.materials.append(m); at[n] = len(me.materials) - 1
    def turn(line, kind, n=64):                # (radius, z) turned about the tube; the side to the left of the way is seen
        ring = [[b.verts.new((q * math.cos(6.283185 * i / n), q * math.sin(6.283185 * i / n), z)) for i in range(n)] for q, z in line]
        for lo, hi in zip(ring, ring[1:]):
            for i in range(n): b.faces.new((lo[i], lo[(i + 1) % n], hi[(i + 1) % n], hi[i])).material_index = at[kind]
    rib = [(56.6, 258.3)]
    for i in range(11): z = 240 - i * 28; rib += [(56.6, z), (50.5, z - .3), (50.5, z - 1.2), (56.6, z - 1.5)]
    turn(rib + [(56.6, -87.5), (48, -87.5)], "OTA-black"); turn([(48 * q, -90 + 2.2 * q * q) for q in (1, .85, .7, .55, .4, .26)], "OTA-mirror")
    turn([(12.5, -90), (7, 20), (6.4, 20), (11.5, -90)], "OTA-black", 40); turn([(11.4, -89), (.1, -89)], "OTA-black", 40)
    turn([(.1, 112), (6.5, 112), (6.5, 96), (6.1, 96)][::-1], "OTA-black", 40); turn([(6.1, 97), (.1, 97.4)][::-1], "OTA-mirror", 40)
    for x, y in ((1, 0), (-1, 0), (0, 1), (0, -1)): spider = [(min(6 * x, 56 * x) - .5 * abs(y), min(6 * y, 56 * y) - .5 * abs(x), 103), (max(6 * x, 56 * x) + .5 * abs(y), max(6 * y, 56 * y) + .5 * abs(x), 109)]; box(*spider, "OTA-black")
    b.to_mesh(me); b.free()


class Glb:
    def __init__(self, path):
        b = pathlib.Path(path).read_bytes(); n, = struct.unpack_from("<I", b, 12); self.j = json.loads(b[20:20 + n]); self.b = b[28 + n:]; self.mat = {m.get("name", ""): m for m in self.j.get("materials", [])}
    def picture(self, ref):                    # the original beside the squeezed copy, where the file has both
        if not ref: return None
        t = self.j["textures"][ref["index"]]; i = t.get("source", t.get("extensions", {}).get("EXT_texture_webp", {}).get("source")); ims = self.j["images"]
        near = [k for k in (i, i + 1) if k < len(ims) and ims[k].get("name") == ims[i].get("name")]; i = max(near, key=lambda k: self.j["bufferViews"][ims[k]["bufferView"]]["byteLength"]); v = self.j["bufferViews"][ims[i]["bufferView"]]; o = v.get("byteOffset", 0); return Image.open(io.BytesIO(self.b[o:o + v["byteLength"]]))


def value(node, name, default):
    s = node.inputs.get(name) if node else None; return default if s is None or s.is_linked else s.default_value


def grab(me):                                  # corners of the triangles: place, picture, material
    me.calc_loop_triangles(); n = len(me.loop_triangles); T = np.zeros(n * 3, np.int32); me.loop_triangles.foreach_get("loops", T); vi = np.zeros(len(me.loops), np.int32); me.loops.foreach_get("vertex_index", vi); P = np.zeros(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", P); uv = np.zeros(len(me.loops) * 2, np.float32); me.uv_layers["own"].data.foreach_get("uv", uv); mi = np.zeros(n, np.int32); me.loop_triangles.foreach_get("material_index", mi); return P.reshape(-1, 3), vi[T].reshape(-1, 3), uv.reshape(-1, 2)[T].reshape(-1, 3, 2), mi


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("model"); p.add_argument("id", choices=MODELS); p.add_argument("out", type=pathlib.Path); p.add_argument("--triangles", type=int, default=200000); p.add_argument("--error", type=float, default=.01); p.add_argument("--drop", type=float, default=0, help="the smallest part kept, metres"); p.add_argument("--shade", type=int, default=2048); o = p.parse_args(); m = MODELS[o.id]; out = o.out / o.id; out.mkdir(parents=True, exist_ok=True); glb = Glb(o.model)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=str(pathlib.Path(o.model).resolve())); scene = bpy.context.scene
    parts = [x for x in bpy.data.objects if x.type == "MESH" and len(x.data.polygons)]; bpy.ops.object.select_all(action="DESELECT")
    for x in parts:
        x.data = x.data.copy(); w = x.matrix_world.copy(); x.parent = None; x.matrix_world = w; x.select_set(True)
        while len(x.data.uv_layers) > 1: x.data.uv_layers.remove(x.data.uv_layers[-1])
        if x.data.uv_layers: x.data.uv_layers[0].name = "own"
        else: x.data.uv_layers.new(name="own")
        if not x.material_slots: x.data.materials.append(None)
        for s in x.material_slots:
            if not s.material: s.material = bpy.data.materials.get("bare") or bpy.data.materials.new("bare"); s.material.use_nodes = True
    if o.id == "hubble": bpy.context.view_layer.update(); x = parts[0]; x.data.transform(x.matrix_world); x.matrix_world = Matrix(); wings(x)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.join(); it = bpy.context.view_layer.objects.active; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for x in list(bpy.data.objects):
        if x is not it: bpy.data.objects.remove(x)
    axis = "xyz".index(m["span"][0]); size = m["span"][1] / it.dimensions[axis]; a, u = Vector(m["ahead"]), Vector(m["up"]); turn = Matrix((a, u, a.cross(u))).to_4x4(); P = np.zeros(len(it.data.vertices) * 3, np.float32); it.data.vertices.foreach_get("co", P); P = P.reshape(-1, 3); mid = (P.min(0) + P.max(0)) / 2; it.data.transform(Matrix.Diagonal((size,) * 3 + (1,)) @ turn @ Matrix.Translation(-Vector(mid))); it.data.update()
    P, I, UV, mi = grab(it.data)
    if m.get("mirror"): P[:, 2] *= -1; I = I[:, [0, 2, 1]]; UV = UV[:, [0, 2, 1]]
    if o.id == "lro":                          # the wing of the model stands edge on to the Sun: a quarter turn on its own hinge, cells away from the Moon
        w = P[:, 2] < .17; x0, y0 = (P[w].min(0) + P[w].max(0))[:2] / 2; print("wing", int(w.sum()), P[w].min(0), P[w].max(0)); P[w, 0], P[w, 1] = x0 + P[w, 1] - y0, y0 - (P[w, 0] - x0)
    names = [re.sub(r"\.\d{3}$", "", s.material.name) if re.sub(r"\.\d{3}$", "", s.material.name) in glb.mat else s.material.name for s in it.material_slots]; bare = [s.material for s in it.material_slots]; print("triangles", len(I), flush=True)

    # one point for places closer than a fifth of a millimetre; triangles without area and copies of triangles go
    key = np.round(P * 5000).astype(np.int64); _, first, same = np.unique(key, axis=0, return_index=True, return_inverse=True); P = P[first]; I = same.reshape(-1)[I]; ok = (I[:, 0] != I[:, 1]) & (I[:, 1] != I[:, 2]) & (I[:, 0] != I[:, 2]); I, UV, mi = I[ok], UV[ok], mi[ok]
    if o.drop:
        n, part = connected_components(coo_matrix((np.ones(len(I) * 2), (np.r_[I[:, 0], I[:, 1]], np.r_[I[:, 1], I[:, 2]])), shape=(len(P),) * 2), directed=False); lo, hi = np.full((n, 3), 1e9), np.full((n, 3), -1e9); np.minimum.at(lo, part, P); np.maximum.at(hi, part, P); keep = (np.sqrt(((hi - lo) ** 2).sum(1)) >= o.drop)[part[I[:, 0]]]; I, UV, mi = I[keep], UV[keep], mi[keep]; print("without small parts", len(I), flush=True)

    # the layers: a picture of NASA or a surface drawn here
    rules = SURFACE[o.id]; look = []; skin = []; wide, small = [], []; made = {}
    for k, name in enumerate(names):
        g = glb.mat.get(name, {}); pbr = g.get("pbrMetallicRoughness", {}); pic = glb.picture(pbr.get("baseColorTexture")); b = next((x for x in bare[k].node_tree.nodes if x.type == "BSDF_PRINCIPLED"), None) if bare[k].node_tree else None
        if pic is not None:
            tag = ("pic", pbr["baseColorTexture"]["index"]); f = [1., 1., 1.]; metal, rough = 0., .5; mr = glb.picture(pbr.get("metallicRoughnessTexture")); rmap = None
            if mr is not None: q = np.asarray(mr.convert("RGB"), np.float32) / 255; metal, rmap = float(q[..., 2].mean()), Image.fromarray((q[..., 1] * 255).astype(np.uint8))
            for rx, me_, ro in METAL.get(o.id, []):
                if re.search(rx, name): metal, rough = me_, ro
            if tag not in made:
                to = small if SMALL.search(name) or max(pic.size) <= 256 else wide; n = 512 if to is small else 1024; im = pic.convert("RGBA").resize((n, n), Image.LANCZOS); alpha = np.asarray(im)[..., 3]; r = np.asarray(rmap.resize((n, n), Image.BILINEAR), np.float32) if rmap else np.full((n, n), rough * 255, np.float32); hole = (alpha < 128) & (g.get("alphaMode") in ("BLEND", "MASK"))
                nr = glb.picture(g.get("normalTexture")); q = np.asarray(nr.convert("RGB").resize((n, n), Image.LANCZOS)) if nr is not None else np.full((n, n, 3), 128, np.uint8); rgb = np.asarray(im)[..., :3]; to.append((rgb, np.where(hole, 0, np.clip(r, 48, 255)).astype(np.uint8), q[..., 0], q[..., 1], hole.any())); made[tag] = (to, len(to) - 1)
            look.append((made[tag], None, f, metal, rough))
        else:
            _, kind, tile, metal, rough, colour = next(r for r in rules if re.search(r[0], name, re.I)); f = colour or tuple(pbr.get("baseColorFactor", value(b, "Base Color", (.6, .6, .6, 1)))[:3])
            if ("own", kind) not in made: c, r, h = surface(kind); nx, ny = bend(h); wide.append(((np.clip(c / 4.4 if kind == "cells" else c / 1.05, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8), np.clip(r * 110, 48, 255).astype(np.uint8), (nx * 127 + 128).astype(np.uint8), (ny * 127 + 128).astype(np.uint8), False)); made["own", kind] = (wide, len(wide) - 1)
            look.append((made["own", kind], tile, [min(1, x * (4.4 if kind == "cells" else 1.05)) for x in f], metal, rough * 255 / 110 / 2.0))
        skin.append(next(q for rx, q in SKIN[o.id] if re.search(rx, name)))
        print(f"  {name}: {'picture' if pic is not None else kind} {np.sum(mi == k)} triangles, metal {metal:.2f}", flush=True)
    box = np.array([l[1] or 0 for l in look])[mi]; e1, e2 = P[I[:, 1]] - P[I[:, 0]], P[I[:, 2]] - P[I[:, 0]]; N = np.cross(e1, e2); L = np.linalg.norm(N, axis=1); ax = np.abs(N).argmax(1); pick = np.array([[2, 1], [0, 2], [0, 1]])[ax]; Q = P[I]; own = np.take_along_axis(Q, np.repeat(pick[:, None], 3, 1), 2); UV = np.where(box[:, None, None] > 0, own / np.maximum(box, 1e-6)[:, None, None], UV); UV = np.clip(np.nan_to_num(UV), -200, 200)

    # thinner: the picture's place counts as much as the shape, seams of pictures and materials stay
    def weld(P, I, UV, mi):
        rec = np.zeros((len(I), 3), np.dtype([("v", "<i4"), ("m", "<i4"), ("u", "<i4", 2)])); rec["v"] = I; rec["m"] = mi[:, None]; rec["u"] = np.round(UV * 2048); one, back = np.unique(rec, return_inverse=True); return one, back.reshape(-1, 3)
    span = float((P.max(0) - P.min(0)).max())
    for go in range(4):
        if len(I) <= (o.triangles if go else o.triangles // 2): break
        one, J = weld(P, I, UV, mi); pos = np.ascontiguousarray(P[one["v"]], np.float32); att = np.ascontiguousarray(one["u"] / 2048, np.float32); dst = np.zeros(J.size, np.uint32)
        n = meshoptimizer.simplify_with_attributes(dst, np.ascontiguousarray(J.reshape(-1), np.uint32), pos, att, np.array([.5 / span, .5 / span], np.float32), target_index_count=min(o.triangles * 3, J.size), target_error=float(o.error * 1.6 ** go / span), options=int(meshoptimizer.SIMPLIFY_PRUNE))
        J = dst[:n].reshape(-1, 3); I, UV, mi = one["v"][J], one["u"][J] / 2048., one["m"][J[:, 0]]; print("thinned", len(I), flush=True)
    UV = np.clip(UV - np.floor(UV.min(1, keepdims=True) + 1e-4), 0, 7.99)                                       # only now: a shift by a whole picture tears the mesh for the thinner
    s = np.sort(I, axis=1); r0 = I.argmin(1); turned = np.take_along_axis(I, (r0[:, None] + np.arange(3)) % 3, 1); _, f = np.unique(turned, axis=0, return_index=True); f.sort(); I, UV, mi, s = I[f], UV[f], mi[f], s[f]; _, back, count = np.unique(s, axis=0, return_inverse=True, return_counts=True); single = count[back.reshape(-1)] > 1; order = np.argsort(single, kind="stable"); I, UV, mi, single = I[order], UV[order], mi[order], single[order]; print("back to back", int(single.sum()), flush=True)

    P, I = part_ways(P, I, mi)
    # back in Blender: normals and the shade of the corners
    me = bpy.data.meshes.new("thin"); used, J = np.unique(I, return_inverse=True); J = J.reshape(-1, 3); V = P[used]
    copy = np.flatnonzero(single); n0 = len(V); extra = V[J[copy]].reshape(-1, 3); J = J.copy(); J[copy] = n0 + np.arange(len(copy) * 3).reshape(-1, 3); V = np.concatenate([V, extra])                   # Blender keeps no two faces on the same points
    me.from_pydata(V.tolist(), [], J.tolist()); me.update(); assert len(me.polygons) == len(J); ob = bpy.data.objects.new("thin", me); scene.collection.objects.link(ob); bpy.data.objects.remove(it); bpy.context.view_layer.objects.active = ob; ob.select_set(True); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(35)); me = ob.data
    for q in range(1): me.materials.append(bpy.data.materials.new("m")); me.materials[0].use_nodes = True
    F = V[J]; at = charts(V, J, np.cross(F[:, 1] - F[:, 0], F[:, 2] - F[:, 0]), o.shade); me.uv_layers.new(name="sheet").data.foreach_set("uv", at.astype(np.float32).reshape(-1)); me.uv_layers.active = me.uv_layers["sheet"]
    scene.render.engine = "CYCLES"; scene.cycles.samples = 64; scene.render.bake.margin = 4; scene.world = bpy.data.worlds.new("w"); scene.world.light_settings.distance = max(.6, m["span"][1] * .05); img = bpy.data.images.new("shade", o.shade, o.shade); img.colorspace_settings.name = "Non-Color"; t = me.materials[0].node_tree; n = t.nodes.new("ShaderNodeTexImage"); n.image = img; t.nodes.active = n; bpy.ops.object.bake(type="AO")
    s = np.array(img.pixels[:], np.float32).reshape(o.shade, o.shade, 4)[::-1, :, 0]; Image.fromarray((np.clip(s, 0, 1) * 255 + .5).astype(np.uint8)).save(out / "shade.webp", quality=80, method=6)
    Lc = len(me.loops); nor = np.zeros(Lc * 3, np.float32); me.corner_normals.foreach_get("vector", nor); uv = np.zeros(Lc * 2, np.float32); me.uv_layers["sheet"].data.foreach_get("uv", uv); vi = np.zeros(Lc, np.int32); me.loops.foreach_get("vertex_index", vi); assert Lc == len(J) * 3 and (vi.reshape(-1, 3) == J).all()

    # the sheets
    W = len(wide); base = {id(wide): 0, id(small): W}
    def sheets(layers, n, start):
        k = 4096 // n; q = 0
        for i in range(0, len(layers), k * k):
            part = layers[i:i + k * k]; rows = -(-len(part) // k); c = np.zeros((rows * n, 4096, 4), np.uint8); x = np.full((rows * n, 8192), 128, np.uint8)
            for j, (rgb, al, nx, ny, _) in enumerate(part): yy, xx = j // k * n, j % k * n; c[yy:yy + n, xx:xx + n, :3] = rgb; c[yy:yy + n, xx:xx + n, 3] = al // 12 * 12; x[yy:yy + n, xx:xx + n] = nx; x[yy:yy + n, 4096 + xx:4096 + xx + n] = ny
            Image.fromarray(c).save(out / f"color-{start + q}.webp", quality=88, method=6, exact=True); Image.fromarray(x).save(out / f"normal-{start + q}.webp", quality=84, method=6); q += 1
        return start + q
    for old in out.glob("*.webp"):
        if old.name.startswith(("color", "normal")): old.unlink()
    sheets(small, 512, sheets(wide, 1024, 0)); (out / "look.json").write_text(json.dumps({"wide": W, "small": len(small)}) + "\n")

    rec = np.zeros(Lc, np.dtype([("p", "<f4", 3), ("l", "u1", 4), ("n", "i1", 4), ("t", "<i2", 2), ("s", "<u2", 2), ("c", "u1", 4)])); of = np.repeat(mi, 3); layer = np.array([base[id(l[0][0])] + l[0][1] for l in look]); rec["p"] = np.round(V[vi] * 5000) / 5000; rec["l"][:, 0] = layer[of]; rec["l"][:, 1] = np.array([round(l[3] * 255) for l in look])[of]; rec["l"][:, 2] = np.array([255 if l[1] is None else round(min(1, l[4]) * 255) for l in look])[of]; rec["l"][:, 3] = np.array(skin)[of]; rec["n"][:, :3] = np.round(nor.reshape(-1, 3) * 127); t = UV.reshape(-1, 2).copy(); rec["t"] = np.round(np.stack([t[:, 0], 8 - t[:, 1] - 0], 1) * 4096).clip(-32767, 32767); w = uv.reshape(-1, 2).clip(0, 1); w[:, 1] = 1 - w[:, 1]; rec["s"] = np.round(w * 65535); rec["c"][:, :3] = np.array([[round(min(1, x) ** (1 / 2.2) * 255) for x in l[2]] for l in look])[of]
    one, back = np.unique(rec, return_inverse=True); idx = back.reshape(-1, 3).astype(np.uint32); cut = int(len(idx) - single.sum()); parts = []
    for q in (idx[:cut], idx[cut:]):
        if len(q): d = np.zeros(q.size, np.uint32); meshoptimizer.optimize_vertex_cache(d, np.ascontiguousarray(q.reshape(-1))); q = d.reshape(-1, 3)
        parts.append(q)
    idx = np.concatenate(parts).reshape(-1).astype(np.uint32); u_, f = np.unique(idx, return_index=True); order = u_[np.argsort(f)]; new = np.zeros(len(one), np.uint32); new[order] = np.arange(len(order)); idx = new[idx]; one = one[order]
    plane = lambda b: np.diff(b, axis=0, prepend=np.zeros((1, b.shape[1]), np.uint8)).T.tobytes(); d = np.diff(idx.astype(np.int64), prepend=0); d = np.where(d < 0, -2 * d - 1, 2 * d).astype("<u4"); half = float(np.abs(V).max()); raw = struct.pack("<3If", len(one), cut, len(idx) // 3 - cut, half) + plane(np.frombuffer(one.tobytes(), np.uint8).reshape(-1, 32)) + np.frombuffer(d.tobytes(), np.uint8).reshape(-1, 4).T.tobytes()
    (out / "model.bin").write_bytes(gzip.compress(raw, 9, mtime=0)); print("DONE", o.id, "triangles", len(idx) // 3, "vertices", len(one), "MB", round((out / "model.bin").stat().st_size / 1e6, 2), "layers", W, len(small), "half", round(half, 2), "size", [round(float(x), 1) for x in np.ptp(V, axis=0)], flush=True)


if __name__ == "__main__": main()
