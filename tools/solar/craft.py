#!/usr/bin/env python3
"""Spacecraft for the close view of examples/solar (needs `pip install bpy scipy pillow`), one model a run:

    python3 tools/solar/craft.py MODEL.glb ID OUT [--triangles N] [--size PIXELS]

MODEL.glb comes from NASA 3D Resources (https://github.com/nasa/NASA-3D-Resources, free of copyright); a Draco
file has to be unpacked first, Blender's wheel has no decoder. Blender joins the parts, thins the mesh, unwraps it
and bakes one picture: the colour of the materials with the shade of the corners. Writes OUT/ID/:
  model.bin   uint32 vertices, uint32 triangles, float32 metres a unit; 16 bytes a vertex: int16 x y z, uint8 metal,
              uint8 roughness, int8 normal x y z, 0, uint16 u v; then uint32 indices. +x flies ahead, +y looks away
              from the planet (or at the Sun), 1 unit = 1/32767 of the scale.
  color.webp  the picture
"""
import argparse, math, pathlib, struct, sys
import bpy, bmesh, numpy as np
from mathutils import Matrix, Vector
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

# metres along the longest side; which way of the model (Blender's axes) flies ahead and which looks up; colours for bare materials
MODELS = {
    "iss": dict(span=("y", 108.5), ahead=(-1, 0, 0), up=(0, 0, 1)),
    "hubble": dict(span=("z", 13.2), ahead=(1, 0, 0), up=(0, 0, -1)),
    "webb": dict(span=("y", 21.2), ahead=(1, 0, 0), up=(0, 0, -1)),
    "lro": dict(span=("x", 6.0), ahead=(0, 1, 0), up=(0, 0, 1)),
    "juno-probe": dict(span=("x", 20.1), ahead=(1, 0, 0), up=(0, 0, 1)),
}


def value(node, name, default):
    s = node.inputs.get(name) if node else None; return default if s is None or s.is_linked else s.default_value


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("model"); p.add_argument("id", choices=MODELS); p.add_argument("out", type=pathlib.Path); p.add_argument("--triangles", type=int, default=60000); p.add_argument("--size", type=int, default=2048); p.add_argument("--drop", type=float, default=.008, help="the smallest part kept, as a share of the whole"); o = p.parse_args(); m = MODELS[o.id]; out = o.out / o.id; out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=str(pathlib.Path(o.model).resolve())); scene = bpy.context.scene
    parts = [x for x in bpy.data.objects if x.type == "MESH" and len(x.data.polygons)]; bpy.ops.object.select_all(action="DESELECT")
    for x in parts:
        x.data = x.data.copy(); w = x.matrix_world.copy(); x.parent = None; x.matrix_world = w; x.select_set(True)
        while len(x.data.uv_layers) > 1: x.data.uv_layers.remove(x.data.uv_layers[-1])
        if x.data.uv_layers: x.data.uv_layers[0].name = "own"
        else: x.data.uv_layers.new(name="own")
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.join(); it = bpy.context.view_layer.objects.active; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for x in list(bpy.data.objects):
        if x is not it: bpy.data.objects.remove(x)
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.mesh.remove_doubles(threshold=max(it.dimensions) * 1e-5); bpy.ops.object.mode_set(mode="OBJECT")
    tris = left = sum(len(f.vertices) - 2 for f in it.data.polygons)
    if tris > 4 * o.triangles:                       # engineering models: bolts and handrails under a pixel go first, then flat faces melt together
        E = np.zeros(len(it.data.edges) * 2, np.int32); it.data.edges.foreach_get("vertices", E); V = np.zeros(len(it.data.vertices) * 3, np.float32); it.data.vertices.foreach_get("co", V); V = V.reshape(-1, 3); E = E.reshape(-1, 2); n, part = connected_components(coo_matrix((np.ones(len(E)), (E[:, 0], E[:, 1])), shape=(len(V),) * 2), directed=False)
        lo, hi = np.full((n, 3), 1e9), np.full((n, 3), -1e9); np.minimum.at(lo, part, V); np.maximum.at(hi, part, V); small = np.sqrt(((hi - lo) ** 2).sum(1)) < max(it.dimensions) * o.drop
        mesh = bmesh.new(); mesh.from_mesh(it.data); mesh.verts.ensure_lookup_table(); bmesh.ops.delete(mesh, geom=[mesh.verts[i] for i in np.flatnonzero(small[part])], context="VERTS"); mesh.to_mesh(it.data); mesh.free(); print("parts", n, "dropped", int(small.sum()), flush=True)
        d = it.modifiers.new("flat", "DECIMATE"); d.decimate_type = "DISSOLVE"; d.angle_limit = math.radians(1.5); d.delimit = {"MATERIAL", "UV"}; bpy.ops.object.modifier_apply(modifier="flat"); d = it.modifiers.new("tri", "TRIANGULATE"); bpy.ops.object.modifier_apply(modifier="tri"); left = len(it.data.polygons); print("left", left, flush=True)
    if left > o.triangles: d = it.modifiers.new("thin", "DECIMATE"); d.ratio = o.triangles / left; bpy.ops.object.modifier_apply(modifier="thin")
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(38))
    axis = "xyz".index(m["span"][0]); size = m["span"][1] / it.dimensions[axis]; a, u = Vector(m["ahead"]), Vector(m["up"]); turn = Matrix((a, u, a.cross(u))).to_4x4()
    P = np.array([v.co for v in it.data.vertices]); mid = (P.min(0) + P.max(0)) / 2; it.data.transform(Matrix.Diagonal((size,) * 3 + (1,)) @ turn @ Matrix.Translation(-Vector(mid)))
    # the new sheet and the two bakes: colour of the materials, shade of the corners
    if not it.material_slots: it.data.materials.append(None)
    for s in it.material_slots:
        if not s.material: s.material = bpy.data.materials.new("bare"); s.material.use_nodes = True
    kinds = []
    for s in it.material_slots:
        b = s.material and s.material.node_tree and next((n for n in s.material.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None); kinds.append((float(value(b, "Metallic", 0)), float(value(b, "Roughness", .5))))
    sheet = it.data.uv_layers.new(name="sheet"); it.data.uv_layers.active = sheet; bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=1.2 / o.size, area_weight=0, scale_to_bounds=False); bpy.ops.object.mode_set(mode="OBJECT"); it.data.uv_layers["own"].active_render = True
    scene.render.engine = "CYCLES"; scene.cycles.samples = 1; scene.render.bake.margin = 3; world = bpy.data.worlds.new("w"); scene.world = world; scene.render.bake.use_pass_direct = scene.render.bake.use_pass_indirect = False; pic = {}
    for name, kind, space in (("color", "EMIT", "sRGB"), ("shade", "AO", "Non-Color")):
        img = pic[name] = bpy.data.images.new(name, o.size, o.size, float_buffer=False); img.colorspace_settings.name = space
        for s in it.material_slots:
            t = s.material.node_tree; n = t.nodes.new("ShaderNodeTexImage"); n.image = img; n.select = True; t.nodes.active = n
            if kind == "EMIT":
                b = next((x for x in t.nodes if x.type == "BSDF_PRINCIPLED"), None); e = t.nodes.new("ShaderNodeEmission"); q = next(x for x in t.nodes if x.type == "OUTPUT_MATERIAL")
                if b:
                    c = b.inputs["Base Color"]
                    if c.is_linked: t.links.new(c.links[0].from_socket, e.inputs[0])
                    else: e.inputs[0].default_value = c.default_value
                t.links.new(e.outputs[0], q.inputs[0])
        if kind == "AO": scene.cycles.samples = 12; world.light_settings.distance = m["span"][1] * .06
        bpy.ops.object.bake(type=kind)
    N = o.size; read = lambda i: np.array(i.pixels[:], np.float32).reshape(N, N, 4)[::-1, :, :3]; lin = lambda c: np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    from PIL import Image
    c = read(pic["color"]); s = read(pic["shade"]); c = np.clip(c, 0, 1) * (.35 + .65 * np.clip(s, 0, 1)) ** .8; Image.fromarray((c * 255 + .5).astype(np.uint8)).save(out / "color.webp", quality=84, method=6)
    me = it.data; me.calc_loop_triangles(); L = len(me.loops); nor = np.zeros(L * 3, np.float32); me.corner_normals.foreach_get("vector", nor); uv = np.zeros(L * 2, np.float32); me.uv_layers["sheet"].data.foreach_get("uv", uv); vi = np.zeros(L, np.int32); me.loops.foreach_get("vertex_index", vi); P = np.array([v.co for v in me.vertices], np.float32); T = np.zeros(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get("loops", T); mi = np.zeros(len(me.polygons), np.int32); me.polygons.foreach_get("material_index", mi); total = np.zeros(len(me.polygons), np.int32); me.polygons.foreach_get("loop_total", total); of = np.repeat(mi, total)
    scale = float(np.abs(P).max()); k = np.array(kinds) if kinds else np.array([[0, .5]]); rec = np.zeros(L, np.dtype([("p", "<i2", 3), ("k", "u1", 2), ("n", "i1", 4), ("uv", "<u2", 2)])); rec["p"] = np.round(P[vi] / scale * 32767); rec["k"] = np.round(k[of] * 255); rec["n"][:, :3] = np.round(nor.reshape(-1, 3) * 127); w = uv.reshape(-1, 2).clip(0, 1); w[:, 1] = 1 - w[:, 1]; rec["uv"] = np.round(w * 65535)
    one, back = np.unique(rec, return_inverse=True); idx = back.reshape(-1)[T].reshape(-1, 3); idx = idx[(idx[:, 0] != idx[:, 1]) & (idx[:, 1] != idx[:, 2]) & (idx[:, 0] != idx[:, 2])]
    (out / "model.bin").write_bytes(struct.pack("<IIf", len(one), len(idx), scale) + one.tobytes() + idx.astype("<u4").tobytes()); print("DONE", o.id, tris, "->", len(idx), "vertices", len(one), "scale", round(scale, 2), "size", [round(float(x), 1) for x in np.ptp(P, axis=0)], flush=True)


if __name__ == "__main__": main()
