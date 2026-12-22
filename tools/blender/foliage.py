"""Leaves, needles and grass modelled as geometry in Blender and photographed into one atlas.

    pip install bpy pillow scipy
    python3 tools/blender/foliage.py OUT [--size 2048] [--samples 24]

Writes OUT/bark.npz (a tile of .8 m: shade, normal) and OUT/foliage.npz with two square images, row 0 at the top:
  shade   uint8 (n, n, 3)  red: brightness of a leaf without its colour (mean of a leaf .62), blue: 1 where
          the pixel is wood, green: opacity
  normal  uint8 (n, n, 3)  tangent space, +x right, +y up the picture, +z to the viewer

The colour of a leaf belongs to the planet (src/Pigment.h), so the atlas holds none. CELLS names the
pictures: x, y, width, height in quarters of the atlas, and the width of the cell in metres.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import math
from pathlib import Path

import bpy
import numpy as np

# name: (column, row, columns, rows, metres across). A picture grows from the middle of its bottom edge;
# clumps are seen from outside and fill their cell from the centre.
CELLS = {
    "broad.a": (0, 0, 1, 1, .80), "broad.b": (1, 0, 1, 1, .80), "needle.a": (2, 0, 1, 1, .70), "needle.b": (3, 0, 1, 1, .70),
    "clump.broad.a": (0, 1, 1, 1, 2.8), "clump.broad.b": (1, 1, 1, 1, 2.8), "clump.needle": (2, 1, 1, 1, 2.6), "clump.small": (3, 1, 1, 1, 1.5),
    "grass.a": (0, 2, 1, 1, .55), "grass.b": (1, 2, 1, 1, .55), "grass.seed": (2, 2, 1, 1, .60), "herb": (3, 2, 1, 1, .40),
    "frond": (0, 3, 2, 1, 3.2), "small.a": (2, 3, 1, 1, .45), "small.b": (3, 3, 1, 1, .45),
}
UNIT = 2.0                               # Blender units across one quarter of the atlas


class Soup:
    """Triangles with a brightness and a wood mark per vertex."""

    def __init__(self):
        self.p, self.c, self.f, self.n = [], [], [], 0

    def add(self, p, c, f):
        self.p.append(np.asarray(p, float)); self.c.append(np.asarray(c, float)); self.f.append(np.asarray(f, int) + self.n)
        self.n += len(p)

    def done(self):
        return np.concatenate(self.p), np.concatenate(self.c), np.concatenate(self.f)

    def merge(self, other, m, at, gain=1.):
        p, c, f = other
        c = c.copy(); c[:, 0] *= gain
        self.add(p @ m.T + at, c, f)


def unit(v):
    v = np.asarray(v, float)
    return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


def frame(d, up=(0, 0, 1)):
    """Columns: across, along, out of the leaf."""
    y = unit(d)
    x = np.cross(y, up)
    x = unit(x) if np.linalg.norm(x) > 1e-4 else np.array([1., 0, 0])
    return np.stack([x, y, np.cross(x, y)], 1)


def grid(nu, nv):
    a = np.arange((nu - 1) * nv).reshape(nu - 1, nv)[:, :-1].ravel()
    return np.concatenate([np.stack([a, a + 1, a + nv + 1], 1), np.stack([a, a + nv + 1, a + nv], 1)])


def leaf(rng, length, width, droop=.25, fold=.22, teeth=.05, nu=26, nv=13):
    """A blade with a midrib, side veins, a toothed edge and a bend of its own."""
    t = np.linspace(0, 1, nu)[:, None]
    s = np.linspace(-1, 1, nv)[None]
    edge = np.sin(math.pi * np.clip(t, 0, 1) ** .78) ** .85 * (1 - .30 * t)
    edge = edge * (1 + teeth * (np.abs((t * 13) % 1 - .5) * 2 - .5)) + .012
    x = s * edge * width / 2
    bend, twist = droop * rng.uniform(.3, 1.6), rng.uniform(-.5, .5)
    wave = .05 * np.sin(t * 9 + rng.uniform(0, 6)) * np.abs(s) ** 2
    z = np.abs(s) * edge * width / 2 * fold * rng.uniform(.4, 1.6) - bend * length * t ** 2 + wave * width + x * twist * t
    y = t * length * (1 - .25 * bend * t) + 0 * s
    p = np.stack([x + 0 * t, y, z], -1).reshape(-1, 3)
    vein = np.exp(-(s * edge / .055) ** 2) * (1 - .5 * t)
    side = np.maximum(0, np.cos((t * 8.5 - np.abs(s) * 1.7) * 2 * math.pi)) ** 8 * (1 - np.abs(s)) ** .4
    tone = rng.uniform(.84, 1.16)
    c = (.60 + .20 * vein + .075 * side - .05 * np.abs(s) ** 3 + .05 * t) * tone
    blot = .03 * np.sin(s * 5 + rng.uniform(0, 6)) * np.sin(t * 11 + rng.uniform(0, 6))
    c = (c + blot).reshape(-1)
    return p, np.stack([c, np.zeros_like(c)], 1), grid(nu, nv)


def tube(path, radii, sides=7, shade=.5):
    path = np.asarray(path, float)
    radii = np.asarray(radii, float)
    d = unit(np.gradient(path, axis=0))
    x = unit(np.cross(d, [.13, .2, 1.]))
    y = np.cross(d, x)
    w = np.linspace(0, 2 * math.pi, sides)
    p = path[:, None] + radii[:, None, None] * (x[:, None] * np.cos(w)[None, :, None] + y[:, None] * np.sin(w)[None, :, None])
    c = np.full(len(path) * sides, shade)
    return p.reshape(-1, 3), np.stack([c, np.ones_like(c)], 1), grid(len(path), sides)


def curve(rng, a, d, length, n=10, wander=.12, pull=(0, 0, 0)):
    p, d, out = np.array(a, float), unit(d), []
    for _ in range(n):
        out.append(p.copy())
        d = unit(d + rng.normal(0, wander, 3) * (1, 1, .6) + np.asarray(pull) / n)
        p = p + d * length / n
    return np.array(out)


def broad(rng, size=.36, shoots=11, slim=.52, reach=1.62):
    """A spray of a broadleaf: alternate shoots, alternate leaves, one at every tip."""
    s = Soup()
    main = curve(rng, (0, 0, 0), (rng.uniform(-.1, .1), 1, .05), reach, 16, .10, (0, 0, -.35))
    s.add(*tube(main, np.linspace(.017, .005, 16)))

    def blade(at, d, k):
        n = unit(np.array([rng.normal(0, .38), rng.normal(0, .30), 1.]))
        L = size * k * rng.uniform(.78, 1.15)
        s.merge(leaf(rng, L, L * slim * rng.uniform(.88, 1.12)), frame(d, n), at)

    for i in range(shoots):
        t = .16 + .78 * i / shoots
        at = main[int(t * 15)]
        side = 1 if i % 2 else -1
        L = (.72 - .42 * abs(t - .38)) * rng.uniform(.85, 1.1) * (reach / 1.62)
        d = np.array([side * math.sin(.95), math.cos(.95), rng.uniform(-.35, .35)])
        sh = curve(rng, at, d, L, 9, .10, (0, .5, -.3))
        s.add(*tube(sh, np.linspace(.008, .003, 9), 5))
        n = max(3, int(L / (size * .32)))
        for j in range(n):
            q = sh[min(8, int((j + 1) / n * 8))]
            e = 1 if j % 2 else -1
            dd = unit(sh[-1] - sh[0])
            side2 = np.array([dd[1], -dd[0], 0]) * e
            blade(q, dd * .75 + side2 * .8 + (0, 0, rng.uniform(-.3, .3)), .78 + .22 * j / n)
        blade(sh[-1], sh[-1] - sh[-3], 1.)
    blade(main[-1], main[-1] - main[-3], 1.05)
    return s.done()


def needles(rng, dense=1.):
    """A spray of a conifer: flat side shoots, needles all around them, shorter to the tip."""
    s = Soup()
    main = curve(rng, (0, 0, 0), (rng.uniform(-.08, .08), 1, .05), 1.72, 16, .06, (0, 0, -.25))
    shoots = [(main, .016, 1.)]
    for i in range(15):
        t = .10 + .80 * i / 15
        side = 1 if i % 2 else -1
        L = (.78 * (1 - t) + .16) * rng.uniform(.85, 1.12)
        shoots.append((curve(rng, main[int(t * 15)], (side * .86, .62, rng.uniform(-.25, .2)), L, 10, .06, (0, .35, -.2)), .007, .85))
    for path, r, k in shoots:
        s.add(*tube(path, np.linspace(r, r * .3, len(path)), 5, .45))
        seg = np.linalg.norm(np.diff(path, axis=0), axis=1).sum()
        n = int(seg * 210 * dense)
        t = rng.uniform(0.03, 1, n) * (len(path) - 1.001)
        i = t.astype(int)
        at = path[i] + (path[i + 1] - path[i]) * (t - i)[:, None]
        d = unit(path[i + 1] - path[i])
        w = rng.uniform(0, 2 * math.pi, n)
        x = unit(np.cross(d, [0, 0, 1.]))
        y = np.cross(d, x)
        out = unit(d * .75 + (x * np.cos(w)[:, None] * 1.25 + y * np.sin(w)[:, None] * .7))
        L = (.115 * k * rng.uniform(.75, 1.15, n) * (1 - .35 * (t / len(path)) ** 3))[:, None]
        a = unit(np.cross(out, [0, 0, 1.])) * .0062
        p = np.stack([at - a, at + a, at + out * L * .6 + a * .9 + (0, 0, .004), at + out * L * .6 - a * .9 + (0, 0, .004), at + out * L], 1).reshape(-1, 3)
        c = np.repeat(rng.uniform(.46, .78, n), 5)
        k5 = np.arange(n)[:, None] * 5
        s.add(p, np.stack([c, np.zeros_like(c)], 1), np.concatenate([k5 + [0, 1, 2], k5 + [0, 2, 3], k5 + [3, 2, 4]]))
    return s.done()


def clump(rng, sprays, count, scale, flat=.72):
    """A piece of a crown from outside: sprays that lean out of a common heart, light ones in front."""
    s = Soup()
    for _ in range(count):
        z = 1 - 1.25 * rng.uniform() ** 1.5
        a = rng.uniform(0, 2 * math.pi)
        r = math.sqrt(max(0, 1 - z * z))
        o = np.array([math.cos(a) * r, math.sin(a) * r * .9, z])
        q = rng.uniform(.12, .56)
        start = -.8 * max(0, z) ** 2
        turn = rng.uniform(0, 2 * math.pi)                 # one that faces us lies across the heart, not end-on
        d = unit(o * (1, 1, .35) + (0, .12, 0) + np.array([math.cos(turn), math.sin(turn), 0]) * max(0, z) ** 2 * 1.2 + rng.normal(0, .2, 3))
        n = unit(np.array([0, .25, 1.]) + o * .6 + rng.normal(0, .25, 3))
        s.merge(sprays[rng.integers(len(sprays))], frame(d, n) * scale * rng.uniform(.8, 1.15), o * (q, q, q * flat) + d * start * scale, .80 + .20 * (z + .25) / 1.25)
    return s.done()


def strip(rng, path, width, shade, fold=.25, nv=5):
    """A blade of grass: a narrow folded strip."""
    n = len(path)
    t = np.linspace(0, 1, n)
    d = unit(np.gradient(path, axis=0))
    out = unit(np.array([rng.normal(0, .5), 0, 1.]))
    x = unit(np.cross(d, out))
    s = np.linspace(-1, 1, nv)
    w = width * np.minimum(1, (1 - t) * 2.6 + .03) * (.55 + .45 * np.minimum(1, t * 5))
    p = path[:, None] + x[:, None] * (s[None, :] * w[:, None] / 2)[..., None] + np.cross(x, d)[:, None] * (np.abs(s)[None] * w[:, None] * fold)[..., None]
    c = (shade * (.62 + .42 * t))[:, None] * (1 + .10 * np.cos(s * 7))[None] + .10 * np.exp(-(s / .2) ** 2)[None]
    return p.reshape(-1, 3), np.stack([c.ravel(), np.zeros(n * nv)], 1), grid(n, nv)


def grass(rng, blades=85, tall=1.62, seeds=0):
    s = Soup()
    for _ in range(blades):
        x = rng.normal(0, .30)
        L = tall * rng.uniform(.38, 1.) ** .8
        d = (x * .75 + rng.normal(0, .20), 1, rng.normal(0, .15))
        path = curve(rng, (x * .75, 0, rng.uniform(-.3, .3)), d, L, 14, .035, (np.sign(x + rng.normal(0, .2)) * rng.uniform(.1, 1.1), -.35, 0))
        path[:, 0] = np.tanh(path[:, 0]) * 1.22
        s.add(*strip(rng, path, rng.uniform(.022, .044), rng.uniform(.62, 1.02)))
    for _ in range(seeds):
        x = rng.normal(0, .22)
        path = curve(rng, (x * .7, 0, .1), (x * .4 + rng.normal(0, .1), 1, 0), tall * rng.uniform(.9, 1.12), 16, .02, (rng.normal(0, .5), -.2, 0))
        s.add(*tube(path, np.linspace(.007, .003, 16), 5, .85))
        for k in range(70):
            i = int(11 + rng.uniform(0, 4.9))
            d = unit(path[i] - path[i - 1]) + (rng.normal(0, .42), 0, rng.normal(0, .4))
            s.merge(leaf(rng, .072, .022, .1, .3, 0, 6, 3), frame(d, (0, 0, 1)), path[i], 1.45)
    return s.done()


def herb(rng):
    s = Soup()
    for _ in range(9):
        x = rng.normal(0, .28)
        path = curve(rng, (x * .5, 0, rng.uniform(-.2, .2)), (x * 1.1, 1, rng.normal(0, .2)), rng.uniform(.8, 1.55), 12, .07)
        s.add(*tube(path, np.linspace(.013, .005, 12), 5, .55))
        for i in range(1, 12):
            for e in (-1, 1):
                L = .30 * (1 - .045 * i) * rng.uniform(.8, 1.15)
                s.merge(leaf(rng, L, L * .46), frame((e * .9, .45, rng.normal(0, .3)), (rng.normal(0, .3), .2, 1)), path[i])
    return s.done()


def frond(rng):
    """A feather leaf along +x, three units long."""
    s = Soup()
    n = 40
    t = np.linspace(0, 1, n)
    rib = np.stack([-1.92 + 3.55 * t, .02 * np.sin(t * 5), -.25 * t ** 2], 1)
    s.add(*tube(rib, np.linspace(.035, .006, n), 7, .72))
    for i in range(3, 118):
        k = i / 118
        at = rib[int(k * (n - 1))]
        L = .86 * math.sin(math.pi * min(1, k * .86 + .13)) ** .6 * rng.uniform(.9, 1.05)
        for e in (-1, 1):
            lean = 1.15 - .75 * k
            path = curve(rng, at, (math.cos(lean), e * math.sin(lean), rng.uniform(-.1, .25)), L, 10, .02, (.25, 0, -.5))
            s.add(*strip(rng, path, .052, rng.uniform(.75, 1.0), .35))
    return s.done()


def models(seed=7):
    r = [np.random.default_rng(seed + i) for i in range(32)]
    A, B = broad(r[0]), broad(r[1], .33, 12)
    N, M = needles(r[2]), needles(r[3])
    P, Q = broad(r[4], .24, 13, .42), broad(r[5], .22, 14, .46)
    mid = lambda m: (m[0] - (0, .05, 0), m[1], m[2])
    return {
        "broad.a": A, "broad.b": B, "needle.a": N, "needle.b": M, "small.a": P, "small.b": Q,
        "clump.broad.a": mid(clump(r[6], [A, B], 60, .29)), "clump.broad.b": mid(clump(r[7], [A, B], 66, .28)),
        "clump.needle": mid(clump(r[8], [needles(r[9], .35), needles(r[10], .35)], 60, .30)), "clump.small": mid(clump(r[11], [P, Q], 64, .30)),
        "grass.a": grass(r[12]), "grass.b": grass(r[13], 95, 1.45), "grass.seed": grass(r[14], 60, 1.45, 14), "herb": herb(r[15]), "frond": frond(r[16]),
    }


def scene(parts):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for name, (p, c, f) in parts.items():
        x, y, w, h, _ = CELLS[name]
        p = p * .985 + ((x + w / 2) * UNIT, -(y + h) * UNIT + .012, 0)
        if name.startswith("clump") or name == "frond":
            p = p + (0, UNIT / 2, 0)
        me = bpy.data.meshes.new(name)
        me.from_pydata(p.tolist(), [], f.tolist())
        me.polygons.foreach_set("use_smooth", np.ones(len(f), bool))
        a = me.color_attributes.new("shade", "FLOAT_COLOR", "POINT")
        a.data.foreach_set("color", np.stack([c[:, 0], np.zeros(len(c)), c[:, 1], np.ones(len(c))], 1).astype(np.float32).ravel())
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(name, me))


def material(kind):
    m = bpy.data.materials.new(kind)
    m.use_nodes = True
    n, link = m.node_tree.nodes, m.node_tree.links
    n.clear()
    out, glow = n.new("ShaderNodeOutputMaterial"), n.new("ShaderNodeEmission")
    link.new(glow.outputs[0], out.inputs[0])
    if kind == "shade":
        at, ao, mul, floor = n.new("ShaderNodeVertexColor"), n.new("ShaderNodeAmbientOcclusion"), n.new("ShaderNodeMixRGB"), n.new("ShaderNodeMapRange")
        at.layer_name = "shade"
        ao.samples = 8
        ao.inputs["Distance"].default_value = .28
        floor.inputs["To Min"].default_value = .30
        link.new(ao.outputs["AO"], floor.inputs["Value"])
        keep = n.new("ShaderNodeCombineColor")
        keep.inputs[2].default_value = 1
        link.new(floor.outputs[0], keep.inputs[0])
        mul.blend_type = "MULTIPLY"
        mul.inputs[0].default_value = 1
        link.new(at.outputs[0], mul.inputs[1])
        link.new(keep.outputs[0], mul.inputs[2])
        link.new(mul.outputs[0], glow.inputs[0])
    else:                                    # the side that looks at the camera, packed into 0..1
        geo, flip, turn, half, off = (n.new(x) for x in ("ShaderNodeNewGeometry", "ShaderNodeMapRange", "ShaderNodeVectorMath", "ShaderNodeVectorMath", "ShaderNodeVectorMath"))
        dot, sign = n.new("ShaderNodeVectorMath"), n.new("ShaderNodeMath")
        dot.operation, sign.operation = "DOT_PRODUCT", "SIGN"
        n.remove(flip)
        link.new(geo.outputs["Normal"], dot.inputs[0])
        dot.inputs[1].default_value = (0, 0, 1)
        link.new(dot.outputs["Value"], sign.inputs[0])
        turn.operation, half.operation, off.operation = "SCALE", "SCALE", "ADD"
        link.new(geo.outputs["Normal"], turn.inputs[0])
        link.new(sign.outputs[0], turn.inputs["Scale"])
        link.new(turn.outputs[0], half.inputs[0])
        half.inputs["Scale"].default_value = .5
        link.new(half.outputs[0], off.inputs[0])
        off.inputs[1].default_value = (.5, .5, .5)
        link.new(off.outputs[0], glow.inputs[0])
    return m


def shoot(kind, size, samples, folder, across=4 * UNIT):
    s = bpy.context.scene
    m = material(kind)
    for o in s.objects:
        if o.type == "MESH":
            o.data.materials.clear()
            o.data.materials.append(m)
    if s.camera is None:
        cam = bpy.data.cameras.new("cam")
        cam.type, cam.ortho_scale, cam.clip_end = "ORTHO", across, 50
        o = bpy.data.objects.new("cam", cam)
        o.location = (across / 2, -across / 2, 20)
        s.collection.objects.link(o)
        s.camera = o
    s.render.engine = "CYCLES"
    s.cycles.samples, s.cycles.use_denoising, s.cycles.max_bounces, s.cycles.use_adaptive_sampling = samples, False, 0, False
    s.render.film_transparent = True
    s.render.resolution_x = s.render.resolution_y = size
    s.view_settings.view_transform = "Raw"
    s.render.image_settings.file_format, s.render.image_settings.color_depth = "OPEN_EXR", "32"
    s.render.image_settings.color_mode = "RGBA"
    s.render.filepath = str(folder / f"{kind}.exr")
    bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(s.render.filepath)
    px = np.empty(size * size * 4, np.float32)
    im.pixels.foreach_get(px)
    Path(s.render.filepath).unlink()
    return px.reshape(size, size, 4)[::-1]


def bark(n=512, seed=5):
    """Furrowed bark, one tile of .8 m: long plates that part along the trunk. Heights in units of the tile."""
    from scipy.spatial import cKDTree
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:n, 0:n] / n
    wave = lambda fx, fy: sum(a * np.sin(2 * math.pi * (rng.integers(-fx, fx + 1) * x + rng.integers(-fy, fy + 1) * y) + rng.uniform(0, 6.3)) for a in rng.uniform(.4, 1, 14)) / 4
    u, v = x + .016 * wave(5, 4) + .007 * wave(16, 9), y + .035 * wave(6, 5)
    def plates(nx, ny):                                # distance to the seam between two plates
        box = np.array([1., ny / nx])
        t = cKDTree(rng.uniform(0, 1, (nx * ny, 2)) * box, boxsize=box)
        d, _ = t.query(np.stack([(u % 1), (v % 1) * box[1]], -1).reshape(-1, 2) % box, k=2)
        return ((d[:, 1] - d[:, 0]) * nx).reshape(n, n)
    big, small = plates(9, 3), plates(26, 7)
    ridge = np.clip(big / .55, 0, 1) ** .55
    h = .030 * ridge + .0075 * np.clip(small / .5, 0, 1) ** .7 * (.3 + .7 * ridge) + .0022 * wave(60, 8) + .0012 * wave(90, 60)
    c = .30 + .26 * ridge + .10 * np.clip(small / .5, 0, 1) + .05 * wave(3, 3) + .03 * wave(70, 20)
    return h, c


def bake_bark(out, size, samples):
    h, c = bark()
    n, m = len(h), 40
    h, c = np.pad(h, m, "wrap"), np.pad(c, m, "wrap")
    y, x = np.mgrid[-m:n + m, -m:n + m] / n * UNIT
    CELLS["bark"] = (0, 0, 1, 1, .8)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    me = bpy.data.meshes.new("bark")
    p = np.stack([x, -y, h * UNIT], -1).reshape(-1, 3)
    f = grid(n + 2 * m, n + 2 * m)[:, ::-1]
    me.from_pydata(p.tolist(), [], f.tolist())
    me.polygons.foreach_set("use_smooth", np.ones(len(f), bool))
    a = me.color_attributes.new("shade", "FLOAT_COLOR", "POINT")
    a.data.foreach_set("color", np.stack([c, 0 * c, 0 * c + 1, 0 * c + 1], -1).astype(np.float32).ravel())
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("bark", me))
    a, b = shoot("shade", size, samples, out, UNIT), shoot("normal", size, samples, out, UNIT)
    pack = lambda x: (np.clip(x, 0, 1) * 255 + .5).astype(np.uint8)
    g = a[..., 0] * .5 / a[..., 0].mean()
    np.savez_compressed(out / "bark.npz", shade=pack(g), normal=pack(b[..., :3]))


def bake(out, size, samples):
    from scipy.ndimage import distance_transform_edt
    scene(models())
    a, b = shoot("shade", size, samples, out), shoot("normal", size, max(8, samples // 2), out)
    alpha = a[..., 3]
    keep = alpha > .02
    near = distance_transform_edt(~keep, return_distances=False, return_indices=True)       # colour runs on under the edge
    un = lambda im: (im[..., :3] / np.maximum(im[..., 3:], .02))[tuple(near)]
    shade, normal = un(a), un(b)
    n = normal * 2 - 1
    n = n / np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-4) * .5 + .5
    leafy = keep & (shade[..., 2] < .5)
    gain = .62 / shade[..., 0][leafy].mean()
    pack = lambda x: (np.clip(x, 0, 1) * 255 + .5).astype(np.uint8)
    np.savez_compressed(out / "foliage.npz", shade=pack(np.stack([shade[..., 0] * gain, alpha, shade[..., 2]], -1)), normal=pack(n))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--size", type=int, default=2048)
    ap.add_argument("--samples", type=int, default=24)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    bake(a.out, a.size, a.samples)
    bake_bark(a.out, 512, a.samples)
