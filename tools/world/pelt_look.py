#!/usr/bin/env python3
"""A quick look at the fur of an animal of the scene (examples/world/Pelt.h) without a browser: Cycles draws the same skin and the same locks.
   python3 pelt_look.py PELT_CHECK NAME OUT.jpg [--bare]     needs bpy, Pillow, numpy; PELT_CHECK: the program world_pelt"""
import gzip, json, struct, subprocess, sys, tempfile, pathlib
import numpy as np
from PIL import Image
import bpy
from mathutils import Vector

tool, name, out = sys.argv[1:4]; bare = '--bare' in sys.argv; folder = pathlib.Path(__file__).resolve().parents[2] / 'examples/world/animals'
raw = gzip.open(folder / f'{name}.glb.gz').read(); size = struct.unpack('<I', raw[12:16])[0]; G = json.loads(raw[20:20 + size]); data = raw[28 + size:]
KINDS = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}; WIDE = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}


def read(i, real=False):
    a = G['accessors'][i]; v = G['bufferViews'][a['bufferView']]; t = np.dtype(KINDS[a['componentType']]); w = WIDE[a['type']]; step = v.get('byteStride', t.itemsize * w)
    b = np.frombuffer(data, np.uint8, v['byteLength'], v.get('byteOffset', 0)); at = a.get('byteOffset', 0) + np.arange(a['count'])[:, None] * step + np.arange(t.itemsize * w); x = b[at].copy().view(t).reshape(a['count'], w)
    return x / np.iinfo(t).max if real and a.get('normalized') else x


parts = {G['materials'][p['material']]['name']: p for p in G['meshes'][0]['primitives']}; get = lambda part, what, real=True: read(parts[part]['attributes'][what], real)
P, N, T = get('skin', 'POSITION'), get('skin', 'NORMAL'), get('skin', 'TEXCOORD_0'); F = read(parts['skin']['indices']).reshape(-1, 3).astype(np.uint32); J = get('skin', 'JOINTS_0', False).astype(np.uint8); W = np.rint(get('skin', 'WEIGHTS_0') * 255).astype(np.uint8)
V = np.dtype([('pos', '<f4', 3), ('nrm', '<f4', 3), ('uv', '<f4', 2), ('color', '<u4'), ('side', '<u4'), ('joints', 'u1', 4), ('weights', 'u1', 4)]); skin = np.zeros(len(P), V)
for key, x in dict(pos=P, nrm=N, uv=T, joints=J, weights=W).items(): skin[key] = x
up = {c: i for i, n in enumerate(G['nodes']) for c in n.get('children', [])}; S = G['skins'][0]; inverse = read(S['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1); at = np.linalg.inv(inverse)[:, :3, 3]; bones = [G['nodes'][j]['name'] for j in S['joints']]
head = bones.index('head'); mine = (J[:, 0] == head) & (W[:, 0] > 200); muzzle = P[mine][np.argmax(P[mine][:, 2])]; E = get('eye', 'POSITION'); one = E[E[:, 0] > 0]; eye = (one.min(0) + one.max(0)) / 2
rough = np.asarray(Image.open(folder / f'{name}.m.webp').convert('RGB'))[..., 1]
with tempfile.TemporaryDirectory() as t:
    with open(t + '/in', 'wb') as f:
        f.write(np.uint32([len(P), F.size, len(bones), len(rough)]).tobytes() + skin.tobytes() + F.tobytes() + rough.tobytes() + np.float32([at[head], muzzle, eye, [np.ptp(one[:, 1]) / 2, 0, 0]]).tobytes())
        for n, a in zip(bones, at): f.write(n.encode().ljust(32, b'\0') + np.float32(a).tobytes())
    print(subprocess.run([tool, t + '/in', name, t + '/out'], check=True, capture_output=True, text=True).stdout.strip()); locks = np.fromfile(t + '/out', V)

bpy.ops.wm.read_factory_settings(use_empty=True); scene = bpy.context.scene; turn = lambda a: np.c_[a[:, 0], -a[:, 2], a[:, 1]]      # y up to z up


def add(pos, nrm, faces, uv, color, picture=None, rough=.8):
    m = bpy.data.meshes.new('m'); m.from_pydata(turn(pos).tolist(), [], faces.tolist()); u = m.uv_layers.new().data; idx = faces.ravel(); w = uv[idx].copy(); w[:, 1] = 1 - w[:, 1]; u.foreach_set('uv', w.astype(np.float32).ravel())
    m.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', np.c_[color, np.ones(len(color))].astype(np.float32).ravel()); m.shade_smooth(); m.normals_split_custom_set_from_vertices(turn(nrm).tolist())
    mat = bpy.data.materials.new('m'); mat.use_nodes = True; tree = mat.node_tree; b = tree.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = rough; b.inputs['Specular IOR Level'].default_value = .25; c = tree.nodes.new('ShaderNodeVertexColor'); c.layer_name = 'Col'
    if picture:
        i = tree.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(str(picture)); x = tree.nodes.new('ShaderNodeVectorMath'); x.operation = 'MULTIPLY'; tree.links.new(i.outputs[0], x.inputs[0]); tree.links.new(c.outputs[0], x.inputs[1]); tree.links.new(x.outputs[0], b.inputs['Base Color'])
    else: tree.links.new(c.outputs[0], b.inputs['Base Color'])
    m.materials.append(mat); scene.collection.objects.link(bpy.data.objects.new('m', m))


picture = folder / f'{name}.webp'; add(P, N, F, T, np.ones((len(P), 3)), picture)
if 'hair' in parts: q = lambda what: get('hair', what); add(q('POSITION'), q('NORMAL'), read(parts['hair']['indices']).reshape(-1, 3).astype(np.uint32), q('POSITION')[:, :2], q('COLOR_0')[:, :3])
add(E, get('eye', 'NORMAL'), read(parts['eye']['indices']).reshape(-1, 3).astype(np.uint32), E[:, :2], np.full((len(E), 3), .01), rough=.08)
if not bare and len(locks):
    lock = np.array([0, 1, 3, 0, 3, 2, 1, 4, 3, 1, 5, 4, 2, 3, 6, 3, 4, 7, 4, 5, 8]).reshape(-1, 3); add(locks['pos'], locks['nrm'], (np.arange(len(locks) // 9)[:, None, None] * 9 + lock).reshape(-1, 3), locks['uv'], np.repeat((locks['color'] & 255)[:, None] / 255, 3, 1), picture)
bpy.ops.mesh.primitive_plane_add(size=40); g = bpy.data.materials.new('g'); g.use_nodes = True; g.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.3, .24, .15, 1); bpy.context.object.data.materials.append(g)
w = bpy.data.worlds.new('w'); scene.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .68, .9, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .7
s = bpy.data.lights.new('s', 'SUN'); s.energy = 3.2; s.angle = .01; o = bpy.data.objects.new('s', s); o.rotation_euler = (.75, .25, .6); scene.collection.objects.link(o)
scene.render.engine = 'CYCLES'; scene.cycles.samples = 24; scene.cycles.use_denoising = False; scene.render.resolution_x = scene.render.resolution_y = 760; scene.view_settings.view_transform = 'AgX'
camera = bpy.data.cameras.new('c'); camera.type = 'ORTHO'; co = bpy.data.objects.new('c', camera); scene.collection.objects.link(co); scene.camera = co; Q = turn(P); mid = (Q.min(0) + Q.max(0)) / 2; long = max(np.ptp(Q[:, 1]), np.ptp(Q[:, 2])); face = turn(eye[None])[0]; side = turn(at[[bones.index('chest')]])[0]
W = Image.new('RGB', (760 * 3, 760))
for i, (d, t, wide) in enumerate([((1, -.55, .16), mid, long * 1.15), ((.8, -.75, .12), face, long * .36), ((1, .1, .2), side, long * .16)]):
    d = np.array(d) / np.linalg.norm(d); camera.ortho_scale = wide; co.location = t + d * 8; co.rotation_euler = Vector(-d).to_track_quat('-Z', 'Y').to_euler()
    with tempfile.TemporaryDirectory() as t: scene.render.filepath = t + '/a.png'; bpy.ops.render.render(write_still=True); W.paste(Image.open(t + '/a.png').convert('RGB'), (760 * i, 0))
W.save(out, quality=88)
