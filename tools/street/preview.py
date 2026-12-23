"""Street things in Blender's Cycles with the same pictures and corners as the engine: a look at a model before it is taken to a town."""
import numpy as np

from pack import *  # noqa: F401,F403
from pack import normals_of


def show(models, path, paint=((.30, .012, .010), (.02, .05, .12), (.55, .56, .57), (.03, .031, .034), (.10, .13, .12), (.62, .62, .60)), width=1500, height=560, views=((6.2, 4.4, 1.6), (-6.2, 4.6, 1.9)), detail=0, aim=.62, lens=62):
    import bpy
    from mathutils import Vector
    from PIL import Image
    s = bpy.context.scene
    s.render.engine, s.cycles.samples, s.cycles.use_denoising = 'CYCLES', 40, False
    s.render.resolution_x, s.render.resolution_y = width // len(views), height
    s.view_settings.view_transform = 'AgX'
    w = bpy.data.worlds.new('w')
    s.world = w
    w.use_nodes = True
    t = w.node_tree
    sky = t.nodes.new('ShaderNodeTexSky')
    sky.sun_elevation, sky.sun_rotation = .8, 2.2
    t.links.new(sky.outputs[0], t.nodes['Background'].inputs[0])
    t.nodes['Background'].inputs[1].default_value = .10
    bpy.ops.mesh.primitive_plane_add(size=300)
    g = bpy.data.materials.new('g')
    g.use_nodes = True
    g.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.09, .09, .09, 1)
    bpy.context.object.data.materials.append(g)
    for k in range(9):              # houses, so that the paint has something to mirror
        for side in (-1, 1):
            bpy.ops.mesh.primitive_cube_add(size=1, location=((k - 4) * 14, side * 17, 5 + k % 3))
            o = bpy.context.object
            o.scale = (13.4, 8, 10 + 2 * (k % 3))
            m = bpy.data.materials.new('h')
            m.use_nodes = True
            m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.45 + .05 * (k % 3), .42, .36, 1)
            o.data.materials.append(m)
    out = []
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
    cam.data.lens = lens
    bpy.context.collection.objects.link(cam)
    s.camera = cam
    cam.rotation_mode = 'QUATERNION'
    for i, (name, size, details, look, form) in enumerate(models):
        a = np.concatenate(details[detail].parts)
        o = body(name, a, look, form, paint[i % len(paint)])
        for view in views:
            cam.location = view
            cam.rotation_quaternion = (Vector((0, 0, aim)) - cam.location).to_track_quat('-Z', 'Y')
            s.render.filepath = f'/tmp/preview{__import__("os").getpid()}.png'
            bpy.ops.render.render(write_still=True)
            out.append(Image.open(f'/tmp/preview{__import__("os").getpid()}.png').convert('RGB'))
        o.hide_render = True
    n = len(views)
    sheet = Image.new('RGB', (out[0].width * n, out[0].height * (len(out) // n)))
    for i, im in enumerate(out):
        sheet.paste(im, (i % n * im.width, i // n * im.height))
    sheet.save(path, quality=90)


def body(name, a, look, form, paint):
    import bpy
    n = len(a)
    me = bpy.data.meshes.new(name)
    me.from_pydata((a['at'].reshape(-1, 3) / 1000.).tolist(), [], np.arange(n * 3).reshape(-1, 3).tolist())
    uv = me.uv_layers.new()
    q = a['uv'].reshape(-1, 2) / 65535.
    uv.data.foreach_set('uv', np.stack([q[:, 0], 1 - q[:, 1]], 1).ravel())
    c = me.color_attributes.new('c', 'FLOAT_COLOR', 'CORNER')
    k = a['color'].reshape(-1, 4) / 255.
    k[:, :3] **= 2
    c.data.foreach_set('color', k.astype(np.float32).ravel())
    me.normals_split_custom_set(normals_of(a['n'].reshape(-1, 2)).tolist())
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    made = a['made'][:, 0]
    mats = {}
    for kind in np.unique(made):
        m = bpy.data.materials.new(f'{name}{kind}')
        m.use_nodes = True
        t = m.node_tree
        b = t.nodes['Principled BSDF']
        if kind in (SIDE, TOP, END) and look is not None:
            def image(px, label):
                im = bpy.data.images.new(name + label, px.shape[1], px.shape[0], float_buffer=True, alpha=True)
                im.colorspace_settings.name = 'Non-Color'
                im.alpha_mode = 'CHANNEL_PACKED'
                im.pixels.foreach_set(px[::-1].astype(np.float32).ravel())
                e = t.nodes.new('ShaderNodeTexImage')
                e.image = im
                return e
            col = look.copy()
            col[..., :3] = look[..., :3] ** 2 * (1 - look[..., 3:]) + np.array(paint) * look[..., 3:]
            f = form.copy()
            f[..., 0] = np.where(form[..., 2] > .7, .06, form[..., 2] / .68)
            one, two = image(col, 'l'), image(f, 'f')
            t.links.new(one.outputs[0], b.inputs['Base Color'])
            sep = t.nodes.new('ShaderNodeSeparateColor')
            t.links.new(two.outputs[0], sep.inputs[0])
            t.links.new(sep.outputs[0], b.inputs['Roughness'])
            b.inputs['Coat Weight'].default_value, b.inputs['Coat Roughness'].default_value = .5, .03
            bump = t.nodes.new('ShaderNodeBump')
            hi = image(np.dstack([look[..., :3].mean(-1)] * 3 + [np.ones(look.shape[:2])]), 'h')
            bump.inputs['Strength'].default_value = 0
            t.links.new(hi.outputs[0], bump.inputs['Height'])
            clear, mix = t.nodes.new('ShaderNodeBsdfTransparent'), t.nodes.new('ShaderNodeMixShader')
            clear.inputs[0].default_value = (.55, .60, .58, 1)
            gl, mix2, fr = t.nodes.new('ShaderNodeBsdfGlossy'), t.nodes.new('ShaderNodeMixShader'), t.nodes.new('ShaderNodeFresnel')
            gl.inputs['Roughness'].default_value = .01
            t.links.new(fr.outputs[0], mix2.inputs[0])
            t.links.new(clear.outputs[0], mix2.inputs[1])
            t.links.new(gl.outputs[0], mix2.inputs[2])
            t.links.new(two.outputs[1], mix.inputs[0])
            t.links.new(mix2.outputs[0], mix.inputs[1])
            t.links.new(b.outputs[0], mix.inputs[2])
            t.links.new(mix.outputs[0], t.nodes['Material Output'].inputs[0])
        else:
            v = t.nodes.new('ShaderNodeVertexColor')
            v.layer_name = 'c'
            t.links.new(v.outputs[0], b.inputs['Base Color'])
            t.links.new(v.outputs[1], b.inputs['Roughness'])
            if kind == METAL:
                b.inputs['Base Color'].default_value = (*paint, 1)
                t.links.remove(b.inputs['Base Color'].links[0])
                b.inputs['Roughness'].default_value = .2
                t.links.remove(b.inputs['Roughness'].links[0])
        mats[kind] = len(me.materials)
        me.materials.append(m)
    me.polygons.foreach_set('material_index', np.array([mats[k] for k in made], np.int32))
    return o


def sheet(models, path, columns=8, step=(3.4, 4.2)):
    """All things of a list on one ground, seen from above their fronts."""
    import bpy
    from mathutils import Vector
    s = bpy.context.scene
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    s.render.engine, s.cycles.samples, s.cycles.use_denoising = 'CYCLES', 24, False
    s.render.resolution_x, s.render.resolution_y = 1900, 1100
    s.view_settings.view_transform = 'AgX'
    w = bpy.data.worlds.new('w')
    s.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .65, .8, 1)
    bpy.ops.object.light_add(type='SUN', rotation=(.7, .5, 0))
    bpy.context.object.data.energy = 3
    bpy.ops.mesh.primitive_plane_add(size=300)
    for i, (name, _, details) in enumerate(models):
        o = body(name, np.concatenate(details[0].parts), None, None, (.05, .12, .3))
        o.location = (-(i // columns) * step[1], (i % columns - (columns - 1) / 2) * step[0], 0)
        o.rotation_euler = (0, 0, -.5)
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
    cam.data.lens = 40
    bpy.context.collection.objects.link(cam)
    s.camera = cam
    cam.location, aim = (17, 0, 11), Vector((-6, 0, .5))
    cam.rotation_mode = 'QUATERNION'
    cam.rotation_quaternion = (aim - cam.location).to_track_quat('-Z', 'Y')
    s.render.filepath = path
    s.render.image_settings.file_format = 'JPEG'
    bpy.ops.render.render(write_still=True)
