"""Portraits of the animals of the past for the page: every model of dinos.py in the light of a studio, on nothing.
    python tools/blender/faces.py OUT MODEL.glb ..."""
import sys, math, os
import bpy
from mathutils import Vector
out = sys.argv[1]
for path in sys.argv[2:]:
    name = os.path.splitext(os.path.basename(path))[0]
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene
    bpy.ops.import_scene.gltf(filepath=path)
    for o in list(s.objects):
        if o.animation_data: o.animation_data_clear()
        if o.type == "ARMATURE": o.data.pose_position = "REST"
    for o in [o for o in s.objects if o.name.startswith("Icosphere")]: bpy.data.objects.remove(o)      # the sign of a bone the importer brings along
    meshes = [o for o in s.objects if o.type == "MESH"]; print(name, [o.name for o in meshes], [m.name for m in bpy.data.materials])
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get(); pts = []
    for o in meshes:
        e = o.evaluated_get(dg); m = e.to_mesh(); pts += [e.matrix_world @ v.co for v in m.vertices]; e.to_mesh_clear()
    lo = Vector(min(p[i] for p in pts) for i in range(3)); hi = Vector(max(p[i] for p in pts) for i in range(3)); L = max(hi - lo); print(name, lo, hi)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); s.collection.objects.link(cam); s.camera = cam
    a = math.radians(float(os.environ.get("TURN", 28 if max((hi-lo)) > 12 else 46))); d = Vector((math.sin(a), -math.cos(a), .20)).normalized()      # the head comes towards the eye
    cam.data.lens = 85; cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler(); s.render.resolution_x, s.render.resolution_y = 360, 270
    q = (-d).to_track_quat("-Z", "Y"); R, U = q @ Vector((1, 0, 0)), q @ Vector((0, 1, 0)); c = (lo + hi) / 2; far = L * 4
    tx, ty = 18 / 85 * .94, 18 / 85 * .75 * .92
    for _ in range(12):       # the closest place from which all of it is in the picture
        e = c + d * far; xs = [(((p - e).dot(R)) / (e - p).dot(d), ((p - e).dot(U)) / (e - p).dot(d)) for p in pts[::7]]
        x0, x1, y0, y1 = min(x for x, _ in xs), max(x for x, _ in xs), min(y for _, y in xs), max(y for _, y in xs)
        c = c + R * (x0 + x1) / 2 * far + U * (y0 + y1) / 2 * far; far *= max((x1 - x0) / 2 / tx, (y1 - y0) / 2 / ty)
    cam.location = c + d * far; cam.data.clip_end = far * 4
    w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.62, .72, .9, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 1.5
    for turn, up, power, size, col in ((-55, 48, 9, .15, (1, .95, .86)), (150, 30, 5.0, .3, (.8, .9, 1))):
        l = bpy.data.lights.new("l", "SUN"); l.energy = power; l.angle = size; l.color = col; o = bpy.data.objects.new("l", l); s.collection.objects.link(o)
        b = a + math.radians(turn); v = Vector((math.sin(b) * math.cos(math.radians(up)), -math.cos(b) * math.cos(math.radians(up)), math.sin(math.radians(up)))); o.rotation_euler = v.to_track_quat("Z", "Y").to_euler()
    s.render.engine = "CYCLES"; s.cycles.samples = 48; s.cycles.use_denoising = True; s.cycles.max_bounces = 4; s.render.film_transparent = True; s.view_settings.view_transform = "Standard"
    s.render.image_settings.file_format = "WEBP"; s.render.image_settings.color_mode = "RGBA"; s.render.image_settings.quality = 82; s.render.filepath = os.path.join(out, name + ".webp"); bpy.ops.render.render(write_still=True)
