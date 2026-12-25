"""The picture of genesis_craft_check in Blender (Cycles): the same craft, ground, camera, sun and sky, to see what is still missing.

    python3 tools/world/craft_reference.py SCENE.json MODEL.glb OUT.png [SAMPLES]

SCENE.json comes from DUMP= of examples/world/craft_check.cpp, bpy from pip. OUT.png has the tone curve of the engine; OUT.agx.png
beside it the one of Blender. The ground is one colour, without the materials of the viewer. The sky is even: the light it gives on
level ground is the viewer's.
"""
import json, math, sys

import bpy
import numpy as np
from mathutils import Matrix, Vector
from PIL import Image

scene_file, model, out = sys.argv[1:4]
samples = int(sys.argv[4]) if len(sys.argv) > 4 else 96
S = json.load(open(scene_file))
turn = lambda v: Vector((v[0], -v[2], v[1]))        # y up to z up

bpy.ops.wm.read_factory_settings(use_empty=True)
s = bpy.context.scene
bpy.ops.import_scene.gltf(filepath=model)
own = Matrix([turn(S[k]) for k in "xyz"]).transposed()                        # columns: axes of the model in the scene
back = Matrix(((1, 0, 0), (0, 0, 1), (0, -1, 0)))                             # the importer has turned the model already
place = Matrix.Translation(turn(S["at"])) @ (own @ back).to_4x4()
for o in [o for o in s.objects if o.parent is None]:
    o.matrix_world = place @ o.matrix_world

n = int(math.sqrt(len(S["ground"]) // 3))
p = np.array(S["ground"], float).reshape(-1, 3)
faces = [(j * n + i, j * n + i + 1, (j + 1) * n + i + 1, (j + 1) * n + i) for j in range(n - 1) for i in range(n - 1)]
mesh = bpy.data.meshes.new("ground")
mesh.from_pydata(np.stack([p[:, 0], -p[:, 2], p[:, 1]], 1).tolist(), [], faces)
mesh.shade_smooth()
ground = bpy.data.objects.new("ground", mesh); s.collection.objects.link(ground)
soil = bpy.data.materials.new("soil"); soil.use_nodes = True
b = soil.node_tree.nodes["Principled BSDF"]
b.inputs["Base Color"].default_value = (*S["soil"], 1); b.inputs["Roughness"].default_value = 1; b.inputs["Specular IOR Level"].default_value = 0
mesh.materials.append(soil)

w = bpy.data.worlds.new("sky"); s.world = w; w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (*S["skyLight"], 1)
sun = bpy.data.lights.new("sun", "SUN"); k = max(S["sunLight"])
sun.energy = k * math.pi; sun.color = [c / k for c in S["sunLight"]]; sun.angle = .0061
o = bpy.data.objects.new("sun", sun); s.collection.objects.link(o); o.rotation_euler = turn(S["sun"]).to_track_quat("Z", "Y").to_euler()
eye = bpy.data.cameras.new("eye"); eye.sensor_fit = "VERTICAL"; eye.angle = S["fovY"]; eye.clip_start = .01
c = bpy.data.objects.new("eye", eye); s.collection.objects.link(c); s.camera = c; c.rotation_euler = turn(S["look"]).to_track_quat("-Z", "Y").to_euler()

s.render.engine = "CYCLES"; s.cycles.device = "CPU"; s.cycles.samples = samples; s.cycles.use_denoising = True
s.render.resolution_x, s.render.resolution_y = S["width"], S["height"]
s.view_settings.view_transform = "AgX"; s.render.filepath = out.replace(".png", ".agx.png")
s.render.image_settings.file_format = "PNG"
bpy.ops.render.render(write_still=True)
s.render.image_settings.file_format = "OPEN_EXR"; s.render.image_settings.color_depth = "32"
raw = out + ".exr"; bpy.data.images["Render Result"].save_render(raw)
im = bpy.data.images.load(raw); im.colorspace_settings.name = "Non-Color"
x = np.empty(len(im.pixels), np.float32); im.pixels.foreach_get(x)
x = x.reshape(S["height"], S["width"], -1)[::-1, :, :3]
np.save(out + ".npy", x.astype(np.float16))
x = np.clip(x * (2.51 * x + .03) / (x * (2.43 * x + .59) + .14), 0, 1)
x = np.where(x <= .0031308, x * 12.92, 1.055 * x ** (1 / 2.4) - .055)
Image.fromarray(np.uint8(x * 255 + .5)).save(out)
