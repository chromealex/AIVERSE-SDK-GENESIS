"""Import genesis_export GLBs into Blender (bpy module) and check what a Blender user gets.

Run with a Python that has bpy (pip install bpy):

    python blender_import.py <asset.glb> [...] [--render out.png] [--fbx DIR]

Per file, after bpy.ops.import_scene.gltf:
  * one mesh object named after the asset, with materials that use image textures;
  * animals: one armature with as many bones as the GLB skin, named bones, every vertex weighted,
    every GLB clip as an action; playing the first clip moves the evaluated mesh;
  * plants: no armature, no actions;
  * the rest pose stands on the ground: lowest vertex at z = 0 within 1 mm (Blender is Z up);
  * --fbx: exports the scene as FBX (what Unity and Unreal import natively) and re-imports it.
--render draws every asset side by side with Cycles (CPU), for a visual check.
Prints one JSON line per asset; exit 1 on the first failure.
"""
import json
import math
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Vector


def require(ok, message):
    if not ok:
        raise SystemExit("FAIL: " + message)


def gltf_json(path):
    blob = Path(path).read_bytes()
    n = struct.unpack_from("<I", blob, 12)[0]
    return json.loads(blob[20:20 + n])


def world_lowest(obj):
    deps = bpy.context.evaluated_depsgraph_get()
    ev = obj.evaluated_get(deps)
    mesh = ev.to_mesh()
    z = min((ev.matrix_world @ v.co).z for v in mesh.vertices)
    co = [tuple(ev.matrix_world @ v.co) for v in mesh.vertices]
    ev.to_mesh_clear()
    return z, co


def check(path, fbx_dir=None):
    doc = gltf_json(path)
    name = doc["meshes"][0].get("name")
    require(name, f"{path}: GLB mesh has no name (not a genesis_export file?)")
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(path))
    new = [o for o in bpy.data.objects if o not in before and o.users_scene]
    # Blender 4.2+ also adds an "Icosphere" bone display shape; only the asset mesh counts.
    meshes = [o for o in new if o.type == "MESH" and o.name.startswith(name)]
    arms = [o for o in new if o.type == "ARMATURE"]
    require(len(meshes) == 1 and meshes[0].name.startswith(name), f"{path}: mesh objects {[o.name for o in meshes]}")
    mesh = meshes[0]
    mats = [m for m in mesh.data.materials if m]
    require(len(mats) == len(doc["materials"]), f"{path}: {len(mats)} materials, GLB has {len(doc['materials'])}")
    for m in mats:
        require(m.name.split(".")[0] in {x["name"] for x in doc["materials"]}, f"{path}: material {m.name}")
        images = [n for n in m.node_tree.nodes if n.type == "TEX_IMAGE" and n.image]
        require(len(images) >= 2, f"{path}: material {m.name} has {len(images)} textures")
    skinned = "skins" in doc
    report = {"file": Path(path).name, "mesh": mesh.name, "vertices": len(mesh.data.vertices),
              "materials": [m.name for m in mats]}
    for a in arms:
        a.data.pose_position = "REST"   # the importer leaves the first clip active
    lowest, rest = world_lowest(mesh)
    for a in arms:
        a.data.pose_position = "POSE"
    require(abs(lowest) < 1e-3, f"{path}: lowest vertex at z={lowest:.4f}, expected the ground (0)")
    report["lowest"] = round(lowest, 6)
    dims = mesh.dimensions
    report["size"] = [round(x, 3) for x in dims]
    if skinned:
        require(len(arms) == 1, f"{path}: {len(arms)} armatures")
        arm = arms[0]
        bones = [b.name for b in arm.data.bones]
        require(len(bones) == len(doc["skins"][0]["joints"]), f"{path}: {len(bones)} bones")
        require(len(set(bones)) == len(bones) and "root" in bones, f"{path}: bone names")
        groups = {g.index for g in mesh.vertex_groups}
        unweighted = sum(1 for v in mesh.data.vertices if not any(g.group in groups and g.weight > 0 for g in v.groups))
        require(unweighted == 0, f"{path}: {unweighted} vertices without weights")
        clips = [a["name"] for a in doc.get("animations", [])]
        actions = {a.name.split("_")[0] if a.name not in clips else a.name for a in bpy.data.actions}
        missing = [c for c in clips if not any(a.name == c or a.name.startswith(c + "_") for a in bpy.data.actions)]
        require(not missing, f"{path}: clips without actions {missing}")
        report.update(bones=len(bones), actions=clips)
        if clips:
            act = next(a for a in bpy.data.actions if a.name == clips[0] or a.name.startswith(clips[0] + "_"))
            arm.animation_data_create()
            arm.animation_data.action = act
            if hasattr(arm.animation_data, "action_slot") and act.slots:
                arm.animation_data.action_slot = act.slots[0]
            start, end = act.frame_range
            f = start + (end - start)*.37   # an insect's walk cycle can be shorter than a frame
            bpy.context.scene.frame_set(int(f), subframe=f - int(f))
            _, posed = world_lowest(mesh)
            moved = max((Vector(a) - Vector(b)).length for a, b in zip(rest, posed))
            require(moved > 1e-3*max(dims), f"{path}: clip {clips[0]} does not move the mesh")
            report["moved"] = round(moved, 4)
            bpy.context.scene.frame_set(0)
    else:
        require(not arms and not doc.get("animations"), f"{path}: static asset with a skeleton")
    if fbx_dir:
        out = Path(fbx_dir)/(Path(path).stem + ".fbx")
        out.parent.mkdir(parents=True, exist_ok=True)
        bpy.ops.object.select_all(action="DESELECT")
        for o in [mesh, *arms]:
            o.select_set(True)
        bpy.ops.export_scene.fbx(filepath=str(out), use_selection=True, add_leaf_bones=False,
                                 bake_anim=skinned, path_mode="COPY", embed_textures=True)
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(out))
        back = [o for o in bpy.data.objects if o not in before]
        require(any(o.type == "MESH" for o in back), f"{out}: FBX re-import has no mesh")
        for o in back:
            bpy.data.objects.remove(o, do_unlink=True)
        report["fbx"] = out.name
    return report, [mesh, *arms]


def render(groups, out):
    scene = bpy.context.scene
    x = 0.
    lo, hi = Vector((1e9, 1e9, 1e9)), Vector((-1e9, -1e9, -1e9))
    for objs in groups:
        mesh = objs[0]
        w = max(mesh.dimensions.x, .2)
        root = objs[-1] if len(objs) > 1 else mesh
        root.location.x += x + w/2
        if len(objs) > 1:
            pass
        bpy.context.view_layer.update()
        for c in mesh.bound_box:
            p = mesh.matrix_world @ Vector(c)
            lo = Vector(map(min, lo, p))
            hi = Vector(map(max, hi, p))
        x += w*1.25
    centre = (lo + hi)/2
    span = max(hi.x - lo.x, hi.z - lo.z, 1.)
    bpy.ops.mesh.primitive_plane_add(size=span*4, location=(centre.x, centre.y, 0))
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    cam.data.lens = 50
    d = span*1.9
    cam.location = (centre.x + d*.25, centre.y - d, centre.z + d*.35)
    direction = Vector(centre) - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    sun.data.energy = 3.5
    sun.rotation_euler = (math.radians(50), 0, math.radians(30))
    scene.collection.objects.link(sun)
    world = bpy.data.worlds.new("w")
    world.color = (.55, .62, .72)
    scene.world = world
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.device = "CPU"
    scene.render.resolution_x, scene.render.resolution_y = 1600, 700
    scene.render.filepath = str(out)
    bpy.ops.render.render(write_still=True)


def main(argv):
    files, render_to, fbx = [], None, None
    it = iter(argv)
    for a in it:
        if a == "--render":
            render_to = next(it)
        elif a == "--fbx":
            fbx = next(it)
        else:
            files.append(a)
    require(files, "usage: blender_import.py <asset.glb> [...] [--render out.png] [--fbx DIR]")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    groups = []
    for f in files:
        report, objs = check(f, fbx)
        print(json.dumps(report))
        groups.append(objs)
    if render_to:
        render(groups, render_to)
    print(f"blender {bpy.app.version_string}: {len(files)} assets import cleanly")


if __name__ == "__main__":
    main(sys.argv[1:])
