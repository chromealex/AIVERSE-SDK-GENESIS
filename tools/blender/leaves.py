#!/usr/bin/env python3
"""Four single leaves for close-ups, modelled in Blender: broad blade, fern frond, conifer sprig, fleshy leaf.

    python3 tools/blender/leaves.py OUT [--preview PNG] [--size 1024]

Writes OUT/leaf-{broad,frond,needle,fleshy}.glb: y along the leaf, z out of its upper face, one unit long, real
thickness. The base colour is grey (mean .62) and waits for the planet's leaf colour; its alpha holds how much
light comes through (three.js ignores it while the material is opaque). Normals and roughness are textures.
Needs `pip install bpy` (Blender 5), numpy, scipy and pillow.
"""
import argparse
import math
import tempfile
from pathlib import Path

import bpy
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def cells(rng, u, v, n, stretch=1.):
    """Distance to the nearest wall of uneven cells: the net of the finest veins."""
    p = np.concatenate([rng.uniform(-.05, 1.05, (n, 1)) * stretch, rng.uniform(-.05, 1.05, (n, 1))], 1)
    d, _ = cKDTree(p).query(np.stack([u.ravel() * stretch, v.ravel()], 1), k=2, workers=-1)
    return (d[:, 1] - d[:, 0]).reshape(u.shape) * math.sqrt(n / stretch)


def outline(t, wide=.42, tip=1.25):
    """Half the width of a blade at t = 0 (stalk) … 1 (tip)."""
    return wide * np.sin(math.pi * np.clip(t, 0, 1) ** .74) ** .9 * (1 - t ** 4 * .25) ** tip


def ribs(s, t, pairs, lean, width):
    """Side veins: they leave the midrib, bend towards the tip and thin out. 0 between them, 1 on the line."""
    a = np.abs(s)
    phase = t * pairs - a ** 1.25 * lean * pairs * (1 - .35 * t) + np.where(s > 0, .5, 0)
    away = np.abs(phase - np.round(phase)) / pairs
    return np.exp(-(away / (width * (1.05 - .7 * a))) ** 2) * smooth(1.0, .8, a) * smooth(.02, .06, t) * smooth(1., .93, t)


def blade_maps(rng, size, pairs=11, lean=.24, fine=5200, fat=1.):
    """Height, shade, light through the leaf and roughness over the blade: u across, v from the stalk to the tip."""
    v, u = np.mgrid[0:size, 0:size] / (size - 1.)
    v = 1 - v
    s = u * 2 - 1
    half = outline(v) / .42 + .02
    mid = np.exp(-((s * half) / (.030 * (1.15 - .8 * v) * fat)) ** 2)
    side = ribs(s, v, pairs, lean, .0052 * fat)
    ladder = ribs(s + .02 * np.sin(v * 160), v, pairs * 4, -lean * .25, .0011) * .5
    net, small = cells(rng, u, v, fine // 5), cells(rng, u, v, fine * 2)
    web = np.maximum(np.exp(-(net / .11) ** 2) * .55, np.exp(-(small / .17) ** 2) * .28)
    web = np.maximum(web, ladder)
    puff = gaussian_filter(np.minimum(net, .8), size / 700) * .5
    height = mid * 1.5 + side * .75 - web * .30 + puff * .55
    patch = sum(gaussian_filter(rng.normal(size=(size, size)), size / k, mode="reflect") * size / k * w for k, w in ((7, .5), (22, .3), (70, .2)))
    rim = smooth(.90, 1., np.abs(s))
    spots = np.zeros((size, size))
    for _ in range(26):
        x, y, r = rng.uniform(.08, .92), rng.uniform(.05, .95), rng.uniform(.002, .010) * rng.uniform(.4, 1.)
        spots = np.maximum(spots, smooth(1.2, .7, np.hypot(u - x, (v - y) * 2) / r) * rng.uniform(.3, .9))
    shade = .60 + .15 * mid + .085 * side + .045 * web - .035 * (1 - puff) + .055 * patch - .06 * rim - .22 * spots
    through = .62 - .52 * mid - .30 * side - .16 * web + .06 * patch - .25 * spots
    rough = .44 + .10 * web + .10 * patch + .12 * rim + .16 * spots - .05 * puff
    return height, shade, through, rough


def flesh_maps(rng, size):
    """A succulent skin: wax bloom rubbed off in places, pores in rows, a dark keel."""
    v, u = np.mgrid[0:size, 0:size] / (size - 1.)
    v = 1 - v
    pores = cells(rng, u, v, 9000, 1.)
    pit = np.exp(-(pores / .25) ** 2)
    wax = sum(gaussian_filter(rng.normal(size=(size, size)), (size / k * 1.6, size / k), mode="wrap") * size / k * w for k, w in ((5, .5), (17, .35), (60, .25)))
    lines = sum(gaussian_filter(rng.normal(size=(1, size)), (0, w), mode="wrap") * math.sqrt(w) for w in (2, 6)) * smooth(0, .1, v)
    scars = np.zeros((size, size))
    for _ in range(14):
        x, y, a, r = rng.uniform(0, 1), rng.uniform(.1, .95), rng.uniform(0, math.pi), rng.uniform(.01, .05)
        p, q = (u - x) * math.cos(a) + (v - y) * math.sin(a), (v - y) * math.cos(a) - (u - x) * math.sin(a)
        scars = np.maximum(scars, smooth(1, .6, np.abs(p) / r) * smooth(1, .3, np.abs(q) / .0016))
    height = -.25 * pit + .22 * lines + .10 * wax + .5 * scars
    shade = .62 + .10 * wax - .05 * pit + .03 * lines - .10 * smooth(.80, 1., v) + .10 * scars
    return height, shade, .30 + .05 * wax + .35 * smooth(.75, 1., v), .52 + .16 * wax + .1 * pit


def images(folder, name, maps, bump, size):
    height, shade, through, rough = maps
    dy, dx = np.gradient(gaussian_filter(height, .8 * size / 1024))
    n = np.stack([-dx * bump * size / 100, dy * bump * size / 100, np.ones_like(dx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    shade = shade * .62 / shade.mean()
    out = {"base": np.dstack([shade] * 3 + [through]), "normal": n * .5 + .5, "rough": np.dstack([np.ones_like(rough), rough, np.zeros_like(rough)])}
    paths = {}
    for k, a in out.items():
        im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))
        im = im if k != "rough" else im.resize((size // 2, size // 2), Image.LANCZOS)
        paths[k] = folder / f"{name}-{k}.webp"
        im.save(paths[k], quality=86, method=6, exact=True)
    return paths


def material(name, paths):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    t, b = m.node_tree, next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")

    def load(kind, colour):
        n = t.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(str(paths[kind]))
        n.image.colorspace_settings.name = colour
        n.image.alpha_mode = "CHANNEL_PACKED"
        return n

    t.links.new(load("base", "sRGB").outputs["Color"], b.inputs["Base Color"])
    split = t.nodes.new("ShaderNodeSeparateColor")
    t.links.new(load("rough", "Non-Color").outputs["Color"], split.inputs[0])
    t.links.new(split.outputs[1], b.inputs["Roughness"])
    t.links.new(split.outputs[2], b.inputs["Metallic"])
    nm = t.nodes.new("ShaderNodeNormalMap")
    t.links.new(load("normal", "Non-Color").outputs["Color"], nm.inputs["Color"])
    t.links.new(nm.outputs["Normal"], b.inputs["Normal"])
    return m


class Parts:
    def __init__(self):
        self.p, self.uv, self.f, self.n = [], [], [], 0

    def add(self, p, uv, nu, nv):
        a = (np.arange((nu - 1) * nv).reshape(nu - 1, nv)[:, :-1]).ravel() + self.n
        self.p.append(p.reshape(-1, 3))
        self.uv.append(uv.reshape(-1, 2))
        self.f.append(np.stack([a, a + 1, a + nv + 1, a + nv], 1))
        self.n += nu * nv

    def build(self, name, mat, thick=0., smooth_levels=0):
        p, uv, f = map(np.concatenate, (self.p, self.uv, self.f))
        me = bpy.data.meshes.new(name)
        me.from_pydata(p.tolist(), [], f.tolist())
        lay = me.uv_layers.new(name="UVMap")
        lay.data.foreach_set("uv", uv[f.ravel()].astype(np.float32).ravel())
        me.shade_smooth()
        o = bpy.data.objects.new(name, me)
        bpy.context.collection.objects.link(o)
        me.materials.append(mat)
        if smooth_levels:
            s = o.modifiers.new("round", "SUBSURF")
            s.levels = s.render_levels = smooth_levels
        if thick:
            s = o.modifiers.new("thickness", "SOLIDIFY")
            s.thickness, s.offset, s.use_rim = thick, -1, True
        return o


def surface(rng, nu, nv, length, wide, droop=.3, cup=.25, ripple=.03, teeth=0., twist=.25):
    """One blade as a sheet of points: folded along the midrib, bent by its weight, rippled at the edge."""
    t = np.linspace(0, 1, nu)[:, None]
    s = np.linspace(-1, 1, nv)[None]
    e = outline(t) / .42 * wide
    if teeth:
        e = e * (1 + teeth * ((t * 24) % 1 - .5) * smooth(0, .1, t) * smooth(1, .9, t))
    e = np.maximum(e, wide * .02)
    a, b, c = rng.uniform(0, 6, 3)
    x = s * e
    z = np.abs(x) * cup - .5 * droop * t ** 2 * length + ripple * wide * np.abs(s) ** 3 * (np.sin(t * 17 + a + s) + .6 * np.sin(t * 31 + b)) * 2
    z = z + x * twist * (t - .3) + .012 * length * np.sin(t * 6 + c)
    y = t * length * (1 - .16 * droop * t)
    p = np.stack([x, y + 0 * s, z], -1)
    return p, np.stack([(s + 1) / 2 + 0 * t, t + 0 * s], -1)


def stalk(parts, path, r0, r1, sides=9, uv=(.5, .02)):
    path = np.asarray(path, float)
    n = len(path)
    d = np.gradient(path, axis=0)
    d /= np.linalg.norm(d, axis=1, keepdims=True)
    x = np.cross(d, [0, 0, 1.])
    x /= np.linalg.norm(x, axis=1, keepdims=True) + 1e-9
    y = np.cross(d, x)
    w = np.linspace(0, 2 * math.pi, sides)
    r = np.linspace(r0, r1, n)[:, None, None]
    p = path[:, None] + r * (x[:, None] * np.cos(w)[None, :, None] + y[:, None] * np.sin(w)[None, :, None])
    u = np.stack(np.broadcast_arrays(uv[0] + .012 * np.cos(w)[None], np.linspace(uv[1], uv[1] + .30, n)[:, None]), -1)
    parts.add(p, u, n, sides)


def broad(rng, mat):
    q = Parts()
    p, uv = surface(rng, 90, 41, .82, .235, droop=.34, cup=.26, ripple=.022, teeth=.06)
    p[..., 1] += .18
    q.add(p, uv, 90, 41)
    leaf = q.build("blade", mat, .0032)
    q = Parts()
    t = np.linspace(0, 1, 26)
    base = p[:, 20]
    y = np.interp(t * .86, np.linspace(.18, 1., 90), base[:, 1])
    y[:6] = np.linspace(0, y[6], 7)[:6]
    z = np.interp(y, base[:, 1], base[:, 2], left=None) - .0045
    z[y < .18] = z[y >= .18][0] - (.18 - y[y < .18]) * .22
    stalk(q, np.stack([0 * y, y, z], 1), .0105, .0016)
    return [leaf, q.build("stalk", mat)]


def frond(rng, mat):
    q, r = Parts(), Parts()
    t = np.linspace(0, 1, 60)
    rachis = np.stack([.015 * np.sin(t * 3), t, .10 * np.sin(t * 2.2) - .22 * t ** 2.4], 1)
    stalk(r, rachis, .0085, .0012)
    for i in range(21):
        k = .14 + .84 * (i / 21) ** .90
        at = np.array([np.interp(k, t, rachis[:, a]) for a in range(3)])
        L = .33 * smooth(.02, .30, k) * (1 - k) ** .72 + .012
        for side in (-1, 1):
            a = math.radians(72 - 22 * k + rng.normal(0, 2.5))
            d = np.array([side * math.sin(a), math.cos(a), .10 + rng.normal(0, .04)])
            d /= np.linalg.norm(d)
            up = np.array([0, .12, 1.]) + rng.normal(0, .05, 3)
            x = np.cross(d, up)
            x /= np.linalg.norm(x)
            m = np.stack([x, d, np.cross(x, d)], 1)
            n = max(4, int(L / .0165))
            mid = np.linspace(0, 1, n + 3)
            bend = -.16 * L * mid ** 2
            rib = at + (np.stack([0 * mid, mid * L, bend], 1) @ m.T)
            stalk(r, rib, .0030 * (.5 + L), .0006, 5)
            for j in range(n):                                  # leaflets of the leaflet
                h = (j + .6) / n
                for e in (-1, 1):
                    l = .050 * (1 - h) ** .62 * (L / .30) ** .5 + .006
                    p, uv = surface(rng, 6, 3, l, l * .23, droop=.35, cup=.35, ripple=.02)
                    b = math.radians(58 - 14 * h) * e
                    c, s = math.cos(b), math.sin(b)
                    p = p @ np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
                    p = p + [0, h * L, np.interp(h, mid, bend)]
                    q.add(at + p @ m.T, uv, 6, 3)
    return [q.build("leaflets", mat), r.build("ribs", mat)]


def needle(rng, mat):
    q, r = Parts(), Parts()
    t = np.linspace(0, 1, 40)
    twig = np.stack([.05 * np.sin(t * 2.4), t * .93, -.12 * t ** 2 + .02 * np.sin(t * 7)], 1)
    shoots = [(twig, .0125, 1.)]
    for i, k in enumerate((.20, .31, .45, .57, .70)):
        at = np.array([np.interp(k, t, twig[:, a]) for a in range(3)])
        s = 1 if i % 2 else -1
        L = .46 * (1 - k) + .10
        h = np.linspace(0, 1, 18)
        shoots.append((at + np.stack([s * h * L * .74, h * L * .74, .05 * h - .12 * h ** 2], 1), .0062, .86))
    for path, rad, size in shoots:
        stalk(r, path, rad, rad * .45, 9)
        L = np.linalg.norm(np.diff(path, axis=0), axis=1).sum()
        n = int(L * 250)
        for j in range(n):                                      # needles sit in a spiral
            k = (j + .5) / n
            f = k * (len(path) - 1.001)
            i = int(f)
            at, d = path[i] + (path[i + 1] - path[i]) * (f - i), path[i + 1] - path[i]
            d = d / np.linalg.norm(d)
            x = np.cross(d, [0, 0, 1.])
            x /= np.linalg.norm(x)
            y = np.cross(x, d)
            w = j * 2.39996 + rng.normal(0, .12)
            o = x * math.cos(w) + y * (math.sin(w) * .8 + .15)
            lean = .62 + .9 * smooth(.86, 1., k)
            l = .122 * size * rng.uniform(.82, 1.1) * (1 - .3 * k ** 4)
            h = np.linspace(0, 1, 5)
            c = at + o * rad * .7 + np.outer(h, (o + d * lean) / math.hypot(1, lean)) * l + np.outer(h ** 2, d) * l * .13
            u = rng.uniform(.1, .9)
            stalk(q, c, .0036, .0011, 6, (u, rng.uniform(.05, .6)))
    return [q.build("needles", mat), r.build("twig", mat)]


def fleshy(rng, mat):
    nu, nv = 70, 40
    q = Parts()
    t = np.linspace(0, 1, nu)[:, None]
    w = np.linspace(0, 2 * math.pi, nv)[None]
    half = .135 * (np.clip(t * 9, 0, 1) ** .5 * .30 + .70 * smooth(0, .55, t)) * (1 - smooth(.62, 1.0, t) ** 1.35) + .0015
    thick = half * (.52 - .16 * t) + .012 * (1 - t) ** 2
    c, s = np.cos(w), np.sin(w)
    x = half * np.sign(c) * np.abs(c) ** .86
    z = thick * np.where(s > 0, s * .42 - .16 * (1 - c ** 2), s * 1.05)
    y = t * 1.0 * np.ones_like(w)
    bend = .34 * t ** 2.1 - .10 * t
    x = x + .012 * np.sin(t * 5)
    q.add(np.stack([x, y - .12 * t ** 3, z + bend], -1), np.stack([w / (2 * math.pi) + 0 * t, t + 0 * w], -1), nu, nv)
    for i in range(17):                                         # soft teeth on both edges
        k = .12 + .80 * i / 17
        a = int(k * (nu - 1))
        for e in (0, nv // 2):
            b = np.array([x[a, e], y[a, 0] - .12 * k ** 3, z[a, e] + bend[a, 0]])
            d = np.array([np.sign(b[0]) * .8, .55, .12])
            h = np.linspace(0, 1, 5)[:, None]
            stalk(q, b - d * .006 + h * d * .024 * (1 - .4 * k) + h ** 2 * np.array([0, .006, .002]), .0062, .0004, 8, (.0, .72))
    return [q.build("flesh", mat, smooth_levels=1)]


def preview(objects, path):
    s = bpy.context.scene
    s.render.engine, s.cycles.samples, s.cycles.use_denoising = "CYCLES", 48, True
    s.render.resolution_x, s.render.resolution_y = 1800, 700
    s.world = s.world or bpy.data.worlds.new("w")
    s.world.use_nodes = True
    s.world.node_tree.nodes["Background"].inputs[0].default_value = (.75, .82, .95, 1)
    s.world.node_tree.nodes["Background"].inputs[1].default_value = .55
    for i, group in enumerate(objects):
        for o in group:
            o.location, o.rotation_euler = ((i - 1.5) * .72, 0, 0), (math.radians(62), 0, math.radians(-14))
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    sun.data.energy, sun.data.angle, sun.rotation_euler = 3.6, .02, (math.radians(40), math.radians(-35), 0)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.data.type, cam.data.ortho_scale, cam.location, cam.rotation_euler = "ORTHO", 2.95, (0, -4, .46), (math.radians(90), 0, 0)
    for o in (sun, cam):
        bpy.context.collection.objects.link(o)
    s.camera, s.render.filepath = cam, str(path)
    s.view_settings.view_transform = "Standard"
    bpy.ops.render.render(write_still=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--preview", type=Path)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng, built = np.random.default_rng(4), []
    with tempfile.TemporaryDirectory(prefix="leaves-") as tmp:
        kinds = (("broad", broad, blade_maps(rng, a.size), .055, a.size),
                 ("frond", frond, blade_maps(rng, a.size // 2, 7, .30, 900, 1.6), .045, a.size // 2),
                 ("needle", needle, blade_maps(rng, a.size // 2, 1, .1, 1500, .8), .02, a.size // 2),
                 ("fleshy", fleshy, flesh_maps(rng, a.size), .045, a.size))
        for name, make, maps, bump, size in kinds:
            objects = make(rng, material("leaf " + name, images(Path(tmp), name, maps, bump, size)))
            built.append(objects)
            bpy.ops.object.select_all(action="DESELECT")
            for o in objects:
                o.select_set(True)
            path = a.out / f"leaf-{name}.glb"
            bpy.ops.export_scene.gltf(filepath=str(path), use_selection=True, export_apply=True, export_image_format="AUTO", export_yup=False)
            print(path.name, round(path.stat().st_size / 1024), "KB")
        if a.preview:
            preview(built, a.preview.resolve())


if __name__ == "__main__":
    main()
