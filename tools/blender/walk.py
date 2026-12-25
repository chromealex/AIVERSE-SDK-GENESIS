"""The place of the walk on the home page: photographed in Cycles as layers the animals walk between.

    python3 tools/blender/walk.py OUT --world earth --plants terra-plants/walk [--dem DEM] [--draft]

The visitor stands at the origin, eyes 1.65 m above the ground, looks along +y and steps sideways. Everything
that grows stands in upright layers at fixed distances; each layer is a picture taken from the origin that
covers its own plane, so in the browser it hangs at its true place and the parallax is right. The ground is one
picture laid on the ground, and what is far (mountains, sky) is a picture at infinity. All of it is lit together:
layers that are not photographed still cast their shadows. Light is kept linear and gets its haze by distance and
one tone curve here, the same curve three.js applies to the animals (ACES filmic).

Writes <layer>.webp, half/<layer>.webp for phones, light.png (the surroundings as light, RGBE) and walk.json.
--dem: heights of Kilimanjaro, 1 x 1 degree SRTM tiles S03E037.hgt.gz and S04E037.hgt.gz of the public Terrain
Tiles set (https://registry.opendata.aws/terrain-tiles/).
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import gzip
import json
import math
import sys
import time
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import fbm, step, unit  # noqa: E402

EYE, STEP, WIDE, END = 1.65, 3.2, .74, 120.   # eye height; how far the visitor steps aside; tangent of the half view; where the ground's picture ends
SLABS = [4.6, 6.6, 8.6, 12., 16., 21., 28., 38., 54.]
SHARP = 1900                              # pixels per unit of tangent: 1080 lines over 32 degrees


def new_mesh(name, v, f, colour=None, smooth=False):
    m = bpy.data.meshes.new(name)
    f = np.asarray(f)
    m.vertices.add(len(v)); m.vertices.foreach_set("co", np.asarray(v, np.float32).ravel())
    m.loops.add(f.size); m.loops.foreach_set("vertex_index", f.astype(np.int32).ravel())
    m.polygons.add(len(f)); m.polygons.foreach_set("loop_start", np.arange(len(f), dtype=np.int32) * f.shape[1])
    m.update()
    if colour is not None:
        m.color_attributes.new("Col", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.c_[colour, np.ones(len(v))].astype(np.float32).ravel())
    if smooth:
        m.shade_smooth()
    return m


def put(name, mesh):
    o = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(o)
    return o


def leafy(name, tint=(1, 1, 1), through=.45, rough=.55):
    """A plant: colour of the vertices times the tint, light passes through thin leaves."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    T = m.node_tree
    T.nodes.clear()
    out, add = T.nodes.new("ShaderNodeOutputMaterial"), T.nodes.new("ShaderNodeMixShader")
    col, mul = T.nodes.new("ShaderNodeVertexColor"), T.nodes.new("ShaderNodeMixRGB")
    a, b = T.nodes.new("ShaderNodeBsdfPrincipled"), T.nodes.new("ShaderNodeBsdfTranslucent")
    info, tone = T.nodes.new("ShaderNodeObjectInfo"), T.nodes.new("ShaderNodeHueSaturation")
    vary = T.nodes.new("ShaderNodeMapRange")
    vary.inputs[3].default_value, vary.inputs[4].default_value = .72, 1.28
    col.layer_name = "Col"
    mul.blend_type, mul.inputs[0].default_value, mul.inputs[2].default_value = "MULTIPLY", 1, (*tint, 1)
    a.inputs["Roughness"].default_value = rough
    a.inputs["Specular IOR Level"].default_value = .3
    add.inputs[0].default_value = through
    for s, d in ((col.outputs[0], mul.inputs[1]), (mul.outputs[0], tone.inputs["Color"]), (info.outputs["Random"], vary.inputs[0]), (vary.outputs[0], tone.inputs["Value"]),
                 (tone.outputs[0], a.inputs["Base Color"]), (tone.outputs[0], b.inputs["Color"]),
                 (a.outputs[0], add.inputs[1]), (b.outputs[0], add.inputs[2]), (add.outputs[0], out.inputs["Surface"])):
        T.links.new(s, d)
    return m


class Place:
    def __init__(self, spec, samples, scale):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.spec, self.samples, self.scale, self.layers = spec, samples, scale, {}
        S = self.S = bpy.context.scene
        S.render.engine = "CYCLES"
        S.cycles.samples, S.cycles.use_denoising = samples, True
        S.cycles.max_bounces, S.cycles.transparent_max_bounces = 6, 64
        S.cycles.use_adaptive_sampling, S.cycles.adaptive_threshold = True, .03
        S.render.use_persistent_data = True
        S.render.image_settings.file_format, S.render.image_settings.color_depth = "OPEN_EXR", "16"
        S.render.image_settings.color_mode = "RGBA"
        S.view_settings.view_transform = "Raw"
        # the star: a disc in the physical sky, both in the colour of the star
        self.towards = Vector((math.sin(math.radians(spec["azimuth"])) * math.cos(math.radians(spec["height"])), math.cos(math.radians(spec["azimuth"])) * math.cos(math.radians(spec["height"])), math.sin(math.radians(spec["height"]))))
        W = S.world = bpy.data.worlds.new("sky")
        W.use_nodes = True
        T = W.node_tree
        back = T.nodes["Background"]
        sky = T.nodes.new("ShaderNodeTexSky")
        sky.sky_type, sky.sun_disc = "MULTIPLE_SCATTERING", False
        sky.sun_elevation, sky.sun_rotation = math.radians(spec["height"]), math.radians(spec["azimuth"])
        sky.air_density, sky.aerosol_density, sky.ozone_density = spec["air"], spec["dust"], spec["ozone"]
        sky.altitude = spec.get("altitude", 0)
        mul = T.nodes.new("ShaderNodeMixRGB")
        mul.blend_type, mul.inputs[0].default_value, mul.inputs[2].default_value = "MULTIPLY", 1, (*spec["star"], 1)
        T.links.new(sky.outputs[0], mul.inputs[1]); T.links.new(mul.outputs[0], back.inputs[0])
        back.inputs[1].default_value = spec["sky"]
        sun = bpy.data.lights.new("star", "SUN")
        sun.energy, sun.angle, sun.color = spec["sun"], math.radians(spec.get("disc", .53)), spec["warm"]
        o = put("star", sun)
        o.rotation_euler = self.towards.to_track_quat("Z", "Y").to_euler()

    def look(self, width, low, high, d, ppm):
        """A camera at the eye whose picture covers `width` x (low..high) metres of the upright plane at distance d."""
        c = bpy.data.cameras.new("eye")
        c.sensor_fit, c.sensor_width, c.lens = "HORIZONTAL", 36, 36 * d / width
        c.clip_start, c.clip_end = .05, 2e5
        w, h = max(8, round(width * ppm)), max(8, round((high - low) * ppm))
        c.shift_y = ((low + high) / 2 - EYE) / width
        o = put("eye", c)
        o.location, o.rotation_euler = (0, 0, EYE), (math.pi / 2, 0, 0)
        self.S.camera = o
        self.S.render.resolution_x, self.S.render.resolution_y, self.S.render.resolution_percentage = w, h, 100

    def shoot(self, name, seen, sky=False):
        """Photographs only the objects of the layers `seen`; the rest only casts shadows. Linear RGBA, top row first."""
        for o in bpy.data.objects:
            if o.type == "MESH":
                o.visible_camera = o.get("layer") in seen
        self.S.render.film_transparent = not sky
        path = str(Path(bpy.app.tempdir) / f"{name}.exr")
        self.S.render.filepath = path
        t = time.time()
        bpy.ops.render.render(write_still=True)
        i = bpy.data.images.load(path)
        a = np.empty(i.size[0] * i.size[1] * 4, np.float32)
        i.pixels.foreach_get(a)
        a = a.reshape(i.size[1], i.size[0], 4)[::-1].copy()
        bpy.data.images.remove(i)
        print(f"{name}: {a.shape[1]}x{a.shape[0]}, {time.time() - t:.0f} s", flush=True)
        return a

    def distance(self, name, seen):
        """How far the thing in every pixel is, metres: the same picture with every surface shining as bright as it is far."""
        m = bpy.data.materials.new("far")
        m.use_nodes = True
        T = m.node_tree
        T.nodes.clear()
        cam, glow, out = T.nodes.new("ShaderNodeCameraData"), T.nodes.new("ShaderNodeEmission"), T.nodes.new("ShaderNodeOutputMaterial")
        T.links.new(cam.outputs["View Distance"], glow.inputs["Strength"]); T.links.new(glow.outputs[0], out.inputs["Surface"])
        layer, keep = bpy.context.view_layer, (self.S.cycles.samples, self.S.cycles.use_denoising)
        layer.material_override, self.S.cycles.samples, self.S.cycles.use_denoising = m, 8, False
        a = self.shoot(name, seen)
        layer.material_override = None
        self.S.cycles.samples, self.S.cycles.use_denoising = keep
        return np.where(a[..., 3] > .02, a[..., 0] / np.maximum(a[..., 3], 1e-3), 6e4)

    def haze(self, rgb, d):
        """Air between the eye and the thing: `d` metres, a number or an array."""
        far = np.asarray(self.spec["hazeKm"]) * 1000
        t = np.exp(-np.asarray(d, float)[..., None] / far)
        return rgb * t + np.asarray(self.spec["hazeColour"]) * (1 - t)

    def scatter(self, layer, plant, spots, rng, sink=0.):
        """spots: (x, y, scale). Copies of one mesh, turned at random, standing on the ground."""
        if not len(spots):
            return
        spots = np.asarray(spots, float)
        a = rng.uniform(0, 2 * np.pi, len(spots))
        r = spots[:, 2] / math.sqrt(2)                          # a face of area scale^2 gives the copy its size
        z = self.ground(spots[:, 0], spots[:, 1]) - sink * spots[:, 2]
        q = np.stack([np.stack([spots[:, 0] + r * np.cos(a + k * np.pi / 2), spots[:, 1] + r * np.sin(a + k * np.pi / 2), z], 1) for k in range(4)], 1)
        host = put(f"{layer}-{plant.name}", new_mesh("spots", q.reshape(-1, 3), np.arange(len(spots) * 4).reshape(-1, 4)))
        host.instance_type, host.use_instance_faces_scale = "FACES", True
        host.show_instancer_for_render = False
        one = put(f"{layer}-{plant.name}-one", plant)
        one.parent, one["layer"], host["layer"] = host, layer, layer

    def ground(self, x, y):
        s = self.spec["roll"]
        x, y = np.broadcast_arrays(np.asarray(x, float), np.asarray(y, float))
        p = np.stack([x.ravel(), y.ravel(), 0 * x.ravel()], 1)
        return (s * (fbm(p / 14, 3, 3) * step(4, 14, y.ravel()) + .12 * fbm(p / 2.2, 8, 2))).reshape(x.shape)


def filmic(c, exposure):
    """three.js ACESFilmicToneMapping and sRGB, so the animals and the place share one film."""
    a = np.array([[.59719, .35458, .04823], [.07600, .90834, .01566], [.02840, .13383, .83777]])
    b = np.array([[1.60475, -.53108, -.07367], [-.10208, 1.10813, -.00605], [-.00327, -.07276, 1.07602]])
    v = np.clip(c, 0, None) * exposure / .6 @ a.T
    v = (v * (v + .0245786) - .000090537) / (v * (.983729 * v + .4329510) + .238081)
    v = np.clip(v @ b.T, 0, 1)
    return np.where(v < .0031308, v * 12.92, 1.055 * np.maximum(v, 1e-6) ** (1 / 2.4) - .055)


def save(rgb, alpha, path, quality):
    from PIL import Image
    v = np.clip(rgb, 0, 1)
    a = (v * 255 + .5).astype(np.uint8)
    im = Image.fromarray(a if alpha is None else np.dstack([a, (np.clip(alpha, 0, 1) * 255 + .5).astype(np.uint8)]))
    im.save(path, "WEBP", quality=quality, method=5, alpha_quality=85)
    half = path.parent / "half" / path.name
    half.parent.mkdir(exist_ok=True)
    im.resize((max(1, im.width // 2), max(1, im.height // 2)), Image.LANCZOS).save(half, "WEBP", quality=quality, method=5, alpha_quality=80)


def spread(rgb, alpha):
    """Colour of clear pixels next to a leaf comes from the leaf, so no dark rim appears when the picture is filtered."""
    from scipy.ndimage import distance_transform_edt
    k = distance_transform_edt(alpha < .02, return_distances=False, return_indices=True)
    return rgb[k[0], k[1]]


def soft(a, r):
    from scipy.ndimage import gaussian_filter
    return np.dstack([gaussian_filter(a[..., k], r) for k in range(a.shape[2])]) if r > .3 else a


def kilimanjaro(dem, lat=-2.665, lon=37.255, bearing=167.):
    """The real mountain as seen from Ol Tukai in Amboseli, 46 km away: metres right, metres away, metres above the eye's ground."""
    D = np.vstack([np.frombuffer(gzip.open(Path(dem) / f"{t}.hgt.gz").read(), ">i2").reshape(3601, 3601)[: 3600 + k].astype(np.float32) for k, t in ((0, "S03E037"), (1, "S04E037"))])
    here = D[round((-2 - lat) * 3600), round((lon - 37) * 3600)]
    r = np.geomspace(1500, 75000, 520)[:, None]
    a = np.radians(np.linspace(-40, 40, 1500))[None]
    b = a + math.radians(bearing)
    la, lo = lat + r * np.cos(b) / 110574, lon + r * np.sin(b) / (111320 * math.cos(math.radians(lat)))
    u, v = np.clip((-2 - la) * 3600, 0, D.shape[0] - 2), np.clip((lo - 37) * 3600, 0, D.shape[1] - 2)
    i, j = u.astype(int), v.astype(int)
    fu, fv = u - i, v - j
    z = D[i, j] * (1 - fu) * (1 - fv) + D[i + 1, j] * fu * (1 - fv) + D[i, j + 1] * (1 - fu) * fv + D[i + 1, j + 1] * fu * fv
    height = z.copy()
    z = z - here - r ** 2 * .87 / (2 * 6.371e6)
    return np.stack([r * np.sin(a), r * np.cos(a), z], -1), height


def hills(spec):
    """Drawn country for the planets nobody has seen: ridges of noise worn by gravity (lower where it is stronger)."""
    r = np.geomspace(260, 30000, 420)[:, None]
    a = np.radians(np.linspace(-40, 40, 1300))[None]
    x, y = r * np.sin(a), r * np.cos(a)
    p = np.stack([x.ravel(), y.ravel(), 0 * x.ravel()], 1)
    n = 1 - np.abs(fbm(p / 5200, spec["seed"], 6))
    z = (n.reshape(x.shape) ** 3 - .35) * step(900, 9000, y) * spec["mountains"]
    z += 18 * fbm(p / 700, 5, 3).reshape(x.shape) * step(300, 1500, y)
    return np.stack([x, y, z - 2], -1), z


def grid_faces(n, m):
    i = np.arange(n * m).reshape(n, m)
    return np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4)


def clouds(shape, tx, ty, spec, light):
    """Thin high cloud on a plane above the place: density, and how bright it is. tx, ty: tangents of the view."""
    h = np.maximum(ty, .012)
    u, v = tx / h, 1 / h
    flat = np.stack([u.ravel(), v.ravel() * 1.0, 0 * u.ravel()], 1)
    warp = np.stack([fbm(flat * .5 + 9, 2, 3), fbm(flat * .5 + 31, 3, 3), 0 * flat[:, 0]], 1)
    big = fbm(flat * .32 + warp * .35, 11, 6).reshape(shape)
    wisp = fbm((flat + warp * .9) * [.55, 2.6, 1], 17, 6).reshape(shape)
    d = step(.02, .55, big + .32 * wisp + spec["cloud"]) * step(.012, .06, ty)
    return d * .85, light


def star(kelvin):
    """Colour of a star against the Sun: Planck's law at the middle of red, green and blue."""
    f = lambda t: np.array([1 / (np.exp(14387770 / nm / t) - 1) for nm in (611, 549, 465)])
    c = f(kelvin) / f(5772)
    return tuple(float(x) for x in c / c[1])


def sunlit(kelvin, height, column):
    """Colour of the direct light under `column` atmospheres of the Earth: blue is scattered out first."""
    path = column / max(math.sin(math.radians(height)), .05)
    c = np.array(star(kelvin)) * np.exp(-path * np.array([.052, .098, .19]))
    return tuple(float(x) for x in c / c.max())


# Air of the three computed planets: `air` is the column of gas against the Earth's (pressure over gravity).
WORLDS = {
    # The sun of late June, half past four in the afternoon, over the visitor's right shoulder; dry season.
    "earth": {"star": (1, 1, 1), "warm": (1., .80, .58), "sun": 5.2, "sky": .11, "azimuth": 122, "height": 24, "air": 1., "dust": 1.6, "ozone": 1., "altitude": 1130, "exposure": 1.0,
              "hazeKm": (78, 60, 42), "hazeColour": (.42, .47, .55), "roll": .10, "pitch": .12, "wade": .24, "root": .16, "cloud": -.10, "seed": 3,
              "soil": ((.30, .225, .145), (.215, .155, .095)), "far": (.20, .155, .085)},
}


def leaves(m, rgb, straw, root=0.):
    """A Terra plant in Cycles: its grey pictures in the colour of the leaf, light through the blades. Second picture:
    r how much light passes, g roughness, b wood. Grass is cut from geometry and has the share of dry blade in _DRY.
    root: metres above the soil over which a tuft fades into the lawn it stands in, for the lawn is on another picture."""
    T = m.node_tree
    N, L = T.nodes, T.links
    b = next(n for n in N if n.type == "BSDF_PRINCIPLED")
    blades = m.name.startswith(("grass", "petal"))
    if not (blades or m.name.startswith("foliage")):
        b.inputs["Specular IOR Level"].default_value = .2
        return

    def picture(socket):
        n = socket.links[0].from_node
        while n.type != "TEX_IMAGE":
            n = next(k.from_node for k in L if k.to_node == n)
        return n

    def node(kind, *links, **values):
        n = N.new(kind)
        for i, v in values.items():
            n.inputs[int(i[1:])].default_value = v
        for i, s in links:
            L.new(s, n.inputs[i])
        return n
    base, surface = picture(b.inputs["Base Color"]), picture(b.inputs["Roughness"])
    part = node("ShaderNodeSeparateColor", (0, surface.outputs[0]))
    if blades:
        dry = N.new("ShaderNodeAttribute"); dry.attribute_name = "_DRY"
        tone = node("ShaderNodeMixRGB", (0, dry.outputs["Fac"]), _1=(*rgb, 1), _2=(*straw, 1))
    else:
        tone = node("ShaderNodeMixRGB", (0, part.outputs[2]), _1=(*rgb, 1), _2=(.10, .075, .05, 1))
    grey = N.new("ShaderNodeVectorMath"); grey.operation = "SCALE"; grey.inputs[3].default_value = 2.9; L.new(base.outputs[0], grey.inputs[0])
    vary = node("ShaderNodeMapRange", (0, N.new("ShaderNodeObjectInfo").outputs["Random"]), _3=.78, _4=1.22)
    col = node("ShaderNodeMixRGB", (1, grey.outputs[0]), (2, tone.outputs[0]), _0=1.); col.blend_type = "MULTIPLY"
    col = node("ShaderNodeHueSaturation", (2, vary.outputs[0]), (4, col.outputs[0]))
    thin = node("ShaderNodeBsdfTranslucent", (0, node("ShaderNodeHueSaturation", (4, col.outputs[0]), _1=1.25, _2=1.15).outputs[0]))
    share = N.new("ShaderNodeMath"); share.operation = "MULTIPLY"; share.inputs[1].default_value = .6; L.new(part.outputs[0], share.inputs[0])
    for k in list(b.inputs["Alpha"].links):
        L.remove(k)
    b.inputs["Alpha"].default_value, b.inputs["Specular IOR Level"].default_value = 1, .35
    L.new(col.outputs[0], b.inputs["Base Color"])
    blade = node("ShaderNodeMixShader", (0, share.outputs[0]), (1, b.outputs[0]), (2, thin.outputs[0]))
    if blades:
        whole = blade
        if root:
            split = node("ShaderNodeSeparateXYZ", (0, N.new("ShaderNodeTexCoord").outputs["Object"]))
            rise = node("ShaderNodeMapRange", (0, split.outputs[2]), _1=.15 * root, _2=root)
            whole = node("ShaderNodeMixShader", (0, rise.outputs[0]), (1, N.new("ShaderNodeBsdfTransparent").outputs[0]), (2, blade.outputs[0]))
    else:
        cut = N.new("ShaderNodeMath"); cut.operation = "GREATER_THAN"; cut.inputs[1].default_value = .4; L.new(base.outputs[1], cut.inputs[0])
        whole = node("ShaderNodeMixShader", (0, cut.outputs[0]), (1, N.new("ShaderNodeBsdfTransparent").outputs[0]), (2, blade.outputs[0]))
    L.new(whole.outputs[0], next(n for n in N if n.type == "OUTPUT_MATERIAL").inputs["Surface"])


def plants(folder, spec):
    """{kind: [mesh]} from the plants of Terra: <file>.glb with nodes <species>.<variant>.<level>, level 0 is the finest.
    In spec["plants"]: "file" or "file:species", joined with +; colour of the leaf and of its dry end."""
    out = {}
    for kind, (names, rgb, *straw) in spec["plants"].items():
        for name in names.split("+"):
            file, _, only = name.partition(":")
            before = set(bpy.data.objects)
            bpy.ops.import_scene.gltf(filepath=str(folder / f"{file}.glb"))
            for o in sorted(set(bpy.data.objects) - before, key=lambda o: o.name):
                if o.type == "MESH" and o.name.split(".")[2:3] in ([], ["0"]) and o.name.startswith(only):
                    for slot in o.data.materials:
                        if not slot.get("done"):
                            leaves(slot, rgb, *(straw or [rgb]), spec["root"] * o.dimensions.z if kind == "grass" else 0.)
                            slot["done"] = True
                    out.setdefault(kind, []).append(o.data)
                bpy.data.objects.remove(o)
    return out


def soil(spec):
    """Dry ground: the soil tile of the living world (made in Blender), broken up by slow noise, with paler dust."""
    kit = Path(__file__).resolve().parents[2] / "examples" / "scene" / "kit"
    m = bpy.data.materials.new("soil")
    m.use_nodes = True
    T = m.node_tree
    N, L = T.nodes, T.links
    b = N["Principled BSDF"]
    b.inputs["Roughness"].default_value, b.inputs["Specular IOR Level"].default_value = .95, .15
    geo = N.new("ShaderNodeNewGeometry")

    def tile(name, scale, turn, data=False):
        at = N.new("ShaderNodeMapping"); at.inputs["Scale"].default_value = (scale,) * 3; at.inputs["Rotation"].default_value = (0, 0, turn)
        t = N.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(str(kit / name), check_existing=True)
        t.image.colorspace_settings.name = "Non-Color" if data else "sRGB"
        L.new(geo.outputs["Position"], at.inputs[0]); L.new(at.outputs[0], t.inputs[0])
        return t.outputs[0]

    def mix(a, c, f, how="MIX"):
        x = N.new("ShaderNodeMixRGB"); x.blend_type = how
        for v, i in ((f, 0), (a, 1), (c, 2)):
            if hasattr(v, "links"):
                L.new(v, x.inputs[i])
            else:
                x.inputs[i].default_value = v if i == 0 else (*v, 1)
        return x.outputs[0]

    def slow(scale, lo, hi):
        t = N.new("ShaderNodeTexNoise"); t.inputs["Scale"].default_value = scale; t.inputs["Detail"].default_value = 5
        L.new(geo.outputs["Position"], t.inputs["Vector"])
        r = N.new("ShaderNodeMapRange"); r.inputs[1].default_value, r.inputs[2].default_value = lo, hi
        L.new(t.outputs[0], r.inputs[0])
        return r.outputs[0]
    grain = N.new("ShaderNodeRGBToBW"); L.new(mix(tile("earth_colour.jpg", .42, 0), tile("earth_colour.jpg", .17, .7), slow(.8, .42, .58)), grain.inputs[0])
    light, dark = spec["soil"]
    r = N.new("ShaderNodeMapRange"); r.inputs[1].default_value, r.inputs[2].default_value, r.inputs[3].default_value, r.inputs[4].default_value = .05, .42, .55, 1.35
    L.new(grain.outputs[0], r.inputs[0])
    tone = mix(dark, light, slow(.35, .38, .62))
    L.new(mix(tone, r.outputs[0], 1, "MULTIPLY"), b.inputs["Base Color"])
    bump = N.new("ShaderNodeBump"); bump.inputs["Distance"].default_value = .02
    L.new(grain.outputs[0], bump.inputs["Height"]); L.new(bump.outputs[0], b.inputs["Normal"])
    return m


def reach(d):
    """Half width a layer needs at the distance d."""
    return WIDE * d + STEP + .4


def build(world, out, plant_file, dem, draft):
    """--draft: small and grainy, a minute or two per picture less."""
    spec = WORLDS[world]
    out.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(spec["seed"])
    P = Place(spec, 12 if draft else 14, 1)
    k = .34 if draft else 1.
    kinds = plants(plant_file, spec)
    # ground to 130 m, its picture is taken with the small plants that lie flat on it
    x, y = np.meshgrid(np.linspace(-120, 120, 500), np.geomspace(2.2, 150, 420))
    x = x * (y / 150 * .9 + .1)
    g = put("ground", new_mesh("ground", np.stack([x, y, P.ground(x, y)], -1).reshape(-1, 3), grid_faces(*x.shape), smooth=True))
    g["layer"] = "ground"
    g.data.materials.append(soil(spec))
    patchy = lambda p, s, w=6.: fbm(np.c_[p / w, 0 * p[:, 0]], s, 3)

    def field(n, near, far, power=1.):
        """Random places seen from the eye, denser near by."""
        d = near + (far - near) * rng.uniform(0, 1, n) ** power
        return np.stack([rng.uniform(-1, 1, n) * (WIDE * d + STEP + 1), d], 1)
    for i, m in enumerate(kinds["short"]):
        p = field(spec.get("shorts", 26000) // (3 if draft else 1), 3.6, 62, 1.5)
        p = p[patchy(p, 5) > -.35 + .1 * i]
        P.scatter("ground", m, np.c_[p, rng.uniform(.7, 1.6, len(p)) * (1 + p[:, 1] / 60)], rng)
    edges = [SLABS[0] - 1.] + [(a + b) / 2 for a, b in zip(SLABS, SLABS[1:])] + [SLABS[-1] + 12]
    lanes = spec["lanes"]
    for s, (d, lo, hi) in enumerate(zip(SLABS, edges, edges[1:])):
        for i, m in enumerate(kinds["grass"]):
            area = 2 * reach(d) * (hi - lo)
            n = int(area * spec["grass"] * (1. if d < 20 else .6) / len(kinds["grass"]))
            p = np.stack([rng.uniform(-1, 1, n) * (reach(d) + .5), rng.uniform(lo, hi, n)], 1)
            keep = patchy(p, 21) + .5 * patchy(p, 22, 1.7) > spec["bare"]
            for lane, half in lanes:                              # the animals' paths are trodden
                keep &= np.abs(p[:, 1] - lane) > half
            p = p[keep]
            P.scatter(f"s{s}", m, np.c_[p, rng.uniform(.65, 1.25, len(p)) * (1.35 if d > 20 else spec.get("front", 1) if d < lanes[-1][0] else 1)], rng, .02)
    for kind, i, px, d, size in spec["stand"]:
        s = int(np.argmin([abs(d - q) for q in SLABS]))
        P.scatter(f"s{s}", kinds[kind][i % len(kinds[kind])], [[px, d, size]], np.random.default_rng(int(abs(px * 100 + d))), .01)
    # trees between the last layer and the hills
    for i, m in enumerate(kinds["tree"]):
        n = spec["belt"]
        d = np.random.default_rng(40 + i).uniform(0, 1, n) ** .6 * 2100 + 95
        p = np.stack([np.random.default_rng(50 + i).uniform(-1, 1, n) * .85 * d, d], 1)
        p = p[patchy(p, 33, 260.) > spec["open"]]
        P.scatter("far", m, np.c_[p, np.random.default_rng(60 + i).uniform(.6, 1.3, len(p))], rng, .01)
    plain = put("plain", new_mesh("plain", [[-9e3, 90, -.25], [9e3, 90, -.25], [9e4, 9e4, -.25], [-9e4, 9e4, -.25]], [[0, 1, 2, 3]]))
    plain["layer"] = "far"
    earth = bpy.data.materials.new("plain"); earth.use_nodes = True
    earth.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*spec["far"], 1); earth.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1
    earth.node_tree.nodes["Principled BSDF"].inputs["Specular IOR Level"].default_value = 0          # or the plain mirrors the sky at a grazing angle
    plain.data.materials.append(earth)
    if dem:
        V, height = kilimanjaro(dem)
        near = unit(np.gradient(V, axis=1)), unit(np.gradient(V, axis=0))
        up = np.abs(unit(np.cross(near[0], near[1]))[..., 2])
        rough = fbm(V.reshape(-1, 3) / 900, 4, 4).reshape(height.shape)
        c = np.array([.155, .135, .075]) + (np.array([.040, .055, .024]) - [.155, .135, .075]) * step(1500, 1950, height + 150 * rough)[..., None]      # farms, then forest
        c = c + (np.array([.105, .095, .055]) - c) * step(2850, 3300, height + 220 * rough)[..., None]                                                    # heath
        c = c + (np.array([.165, .130, .105]) - c) * step(3900, 4400, height + 200 * rough)[..., None]                                                    # stone desert
        ice = step(5350, 5600, height + 260 * rough) * step(.55, .8, up) * step(-.15, .15, rough)
        c = c + (np.array([.80, .84, .90]) - c) * ice[..., None]
    else:
        V, height = hills(spec)
        c = np.array(spec["far"]) * (1 + .35 * fbm(V.reshape(-1, 3) / 900, 4, 4).reshape(height.shape))[..., None]
    land = put("land", new_mesh("land", V.reshape(-1, 3), grid_faces(*height.shape), c.reshape(-1, 3), smooth=True))
    land["layer"] = "far"
    land.data.materials.append(leafy("land", through=0., rough=1.))

    info = {"eye": EYE, "wide": WIDE, "layers": [], "towards": [P.towards.x, P.towards.z, -P.towards.y], "warm": spec["warm"], "sun": spec["sun"], "exposure": spec["exposure"], "step": STEP, "pitch": spec["pitch"], "grass": spec["wade"], "lanes": [lane for lane, _ in spec["lanes"]]}
    film = lambda rgb: filmic(rgb, spec["exposure"])

    def store(name, a, blur=0., d=None, q=80):
        rgb, alpha = a[..., :3], a[..., 3]
        rgb = rgb / np.maximum(alpha, 1e-3)[..., None]
        if d is not None:
            rgb = P.haze(rgb, np.full(alpha.shape, d))
        if blur > .3:
            pre = soft(np.dstack([rgb * alpha[..., None], alpha]), blur)
            alpha = pre[..., 3]
            rgb = pre[..., :3] / np.maximum(alpha, 1e-3)[..., None]
        save(film(spread(rgb, alpha)), alpha, out / f"{name}.webp", q)

    # the light of the place, for the animals: the whole sphere of sky over a plain ground
    cam = bpy.data.cameras.new("ball"); cam.type = "PANO"; cam.panorama_type = "EQUIRECTANGULAR"
    o = put("ball", cam); o.location, o.rotation_euler = (0, 11, 1.4), (math.pi / 2, 0, 0)
    P.S.camera = o
    P.S.render.resolution_x, P.S.render.resolution_y = 256, 128
    a = P.shoot("light", {"ground", "far"}, sky=True)
    from PIL import Image
    top = np.maximum(a[..., :3].max(-1), 1e-6)
    e = np.ceil(np.log2(top))
    Image.fromarray(np.dstack([np.clip(a[..., :3] / 2. ** e[..., None] * 255, 0, 255), e + 128]).astype(np.uint8)).save(out / "light.png")

    # far away: sky, mountain, plain
    w, low, high, ppm = 2 * (WIDE + .03), -.03, .60, SHARP * k * .9
    P.look(w, EYE + low, EYE + high, 1., ppm)
    g.hide_render = True                                                   # it lies above the plain and would keep the light from it
    far = P.shoot("far", {"far"})
    dist = P.distance("distance", {"far"})
    g.hide_render = False
    ty = high - (np.arange(far.shape[0]) + .5) / far.shape[0] * (high - low)
    tx = ((np.arange(far.shape[1]) + .5) / far.shape[1] - .5) * w
    TX, TY = np.meshgrid(tx, ty)
    P.S.cycles.samples = 16
    P.look(w, EYE + low, EYE + high, 1., ppm * .25)
    sky = P.shoot("sky", set(), sky=True)[..., :3]
    from scipy.ndimage import zoom
    sky = np.dstack([zoom(sky[..., i], (far.shape[0] / sky.shape[0], far.shape[1] / sky.shape[1]), order=1) for i in range(3)])
    P.S.cycles.samples = P.samples
    dens, _ = clouds(TX.shape, TX, TY, spec, None)
    dens = dens * step(.0, .05, TY)
    lit = np.asarray(spec["warm"]) * spec["sun"] * .22 + np.asarray(spec["hazeColour"]) * .55
    sky = sky + (lit - sky) * (dens * .8)[..., None]
    alpha = far[..., 3:]
    body = far[..., :3] / np.maximum(alpha, 1e-3)
    whole = P.haze(body, dist) * alpha + sky * (1 - alpha)
    save(film(whole), None, out / "far.webp", 86)
    info["far"] = {"w": w, "low": low, "high": high}
    low_far, high_far = low, high

    # the ground: everything below the horizon as seen from the eye
    w, low, top = 2 * (WIDE + STEP / 4.4), -EYE / 4., -EYE / END
    P.look(w, EYE + low, EYE + top, 1., SHARP * k * .62)
    a = P.shoot("ground", {"ground"})
    ty = top - (np.arange(a.shape[0]) + .5) / a.shape[0] * (top - low)
    d = np.repeat((EYE / -ty)[:, None], a.shape[1], 1)
    rgb = spread(P.haze(a[..., :3] / np.maximum(a[..., 3:], 1e-3), d), a[..., 3])
    # at its far edge the ground takes the tone of the plain that goes on behind it
    row = whole[np.clip(int((high_far + EYE / 118) / (high_far - low_far) * whole.shape[0]), 0, whole.shape[0] - 1)]
    row = np.median(row, 0)
    edge = np.median(rgb[d[:, 0] > 95], (0, 1))
    rgb = rgb * (1 + (row / edge - 1) * step(35, 110, d)[..., None])
    save(film(rgb), None, out / "ground.webp", 82)
    info["ground"] = {"w": w, "low": low, "high": top, "end": END}

    tall = {}
    for kind, i, px, d, size in spec["stand"]:
        s = int(np.argmin([abs(d - q) for q in SLABS]))
        m = put("size", kinds[kind][i % len(kinds[kind])])
        box = np.array(m.bound_box) * size                                   # its near side stands closer than the layer and looks taller
        tall[s] = max(tall.get(s, 0), EYE + (box[:, 2].max() - EYE) * SLABS[s] / (d - np.abs(box[:, :2]).max()) + .3)
        bpy.data.objects.remove(m)
    for s, d in enumerate(SLABS):
        high = max(tall.get(s, 0), 1.15 if d < 20 else 1.5)
        high = min(high, EYE + d * .62)
        ppm = SHARP / d * k * (.6 if d < 6 else 1)
        half = reach(d)
        P.look(2 * half, -.25, high, d, ppm)
        a = P.shoot(f"s{s}", {f"s{s}"})
        blur = {0: 3.2, 1: 1.0}.get(s, 0) * k
        store(f"s{s}", a, blur, d)
        info["layers"].append({"file": f"s{s}", "d": d, "half": half, "low": -.25, "high": round(high, 3)})
    (out / "walk.json").write_text(json.dumps(info), encoding="utf-8")


WORLDS["earth"].update(
    plants={"tree": ("umbrella-acacia", (.225, .275, .085)), "fever": ("fever-tree", (.25, .31, .08)), "bush": ("thorn-bush", (.225, .26, .095)), "grass": ("savanna-tussock+savanna-plume", (.150, .175, .050), (.47, .345, .150)), "short": ("savanna-lawn", (.16, .18, .055), (.42, .315, .145))},
    grass=7., bare=-.10, belt=420, open=-.10, lanes=[(10.4, .55), (14., .9), (18.6, .8)], stand=[
        ("tree", 0, 13.5, 28, 1.0), ("tree", 1, -21., 38, 1.05), ("tree", 2, 27., 54, 1.05), ("tree", 0, -8.5, 54, .85), ("fever", 0, -33., 54, 1.),
        ("bush", 0, -8.2, 12, .8), ("bush", 1, 9.6, 16, .9), ("bush", 2, 3.8, 21, .75), ("bush", 1, -13., 21, 1.0), ("bush", 0, 16.5, 21, 1.), ("bush", 2, -3., 38, 1.1), ("bush", 0, 9., 38, 1.)])
WOOD = [("tree", 0, 12.5, 28, .55), ("tree", 1, -15., 28, .5), ("tree", 2, 24., 38, .7), ("tree", 0, -25., 38, .75), ("tree", 1, 3., 54, .62), ("tree", 2, -14., 54, .8), ("tree", 0, 36., 54, .8), ("tree", 1, -38., 54, .85),
        ("bush", 0, -7.2, 12, .9), ("bush", 1, 8.4, 12, .8), ("bush", 2, 5.2, 16, 1.), ("bush", 1, -12., 16, 1.1), ("bush", 0, 14.5, 21, 1.3), ("bush", 2, -4., 21, .9), ("bush", 0, -18., 28, 1.4), ("bush", 1, 6., 28, 1.3), ("bush", 2, 17., 38, 1.5), ("bush", 0, -6., 38, 1.4)]
for _name, _spec in {
    "f": {"kelvin": 6900, "air": 1.01, "sun": 5.6, "azimuth": 115, "height": 40, "hazeKm": (46, 36, 27), "hazeColour": (.40, .47, .60), "cloud": .10, "seed": 11, "pitch": .10, "mountains": 1500,
          "soil": ((.17, .10, .055), (.095, .055, .032)), "far": (.115, .055, .024), "leaf": {"tree": (.150, .042, .013), "bush": (.170, .070, .022), "grass": (.215, .123, .051)}, "lanes": [(10.4, .55), (14., .6), (18.6, .8)], "front": .8, "belt": 700, "grass": 11.},
    "kepler": {"kelvin": 5757, "air": 2.36, "sun": 4.8, "azimuth": 128, "height": 34, "hazeKm": (15, 12, 9), "hazeColour": (.52, .56, .60), "cloud": .04, "seed": 23, "pitch": -.35, "mountains": 520,
               "soil": ((.21, .17, .105), (.12, .095, .058)), "far": (.060, .085, .030), "leaf": {"tree": (.040, .105, .016), "bush": (.060, .130, .030), "grass": (.080, .140, .030)}, "lanes": [(5.6, .32), (7.6, .32), (14., .4)], "front": .52, "belt": 500, "grass": 15., "stand": [(kind, i + 1, -x + 1.5, d, .72 * size) for kind, i, x, d, size in WOOD]},
    "k": {"kelvin": 4600, "air": 1.79, "sun": 4.6, "azimuth": 132, "height": 19, "hazeKm": (24, 18, 13), "hazeColour": (.56, .50, .44), "cloud": -.02, "seed": 37, "pitch": -.05, "mountains": 800,
          "soil": ((.18, .13, .080), (.10, .070, .045)), "far": (.050, .068, .022), "leaf": {"tree": (.040, .080, .012), "bush": (.055, .095, .018), "grass": (.075, .105, .022)}, "lanes": [(7.6, .4), (10.4, .4), (14., .5)], "front": .6, "belt": 650, "grass": 12., "stand": [(kind, i + 2, x + (5.5 if x < 0 else -4.), d, .92 * size) for kind, i, x, d, size in WOOD]},
}.items():
    _leaf = _spec.pop("leaf")
    _dry = tuple(.72 * a + .28 * b for a, b in zip(_leaf["grass"], (.36, .28, .14)))
    WORLDS[_name] = {"star": star(_spec["kelvin"]), "warm": sunlit(_spec["kelvin"], _spec["height"], _spec["air"]), "sky": .11, "dust": 1.2, "ozone": 1., "exposure": 1.0, "roll": .14, "wade": .05, "root": .5, "grass": 9., "bare": -.45, "open": -.35, "stand": WOOD,
                     "plants": {"tree": ("oak", _leaf["tree"]), "bush": ("shrub", _leaf["bush"]), "grass": ("meadow-grass:fescue+meadow-grass:timothy", _leaf["grass"], _dry), "short": ("savanna-lawn", _leaf["grass"], _dry)}, **_spec}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--world", choices=list(WORLDS), required=True)
    ap.add_argument("--plants", type=Path, required=True, help="folder with the plants of Terra")
    ap.add_argument("--dem", type=Path)
    ap.add_argument("--draft", action="store_true")
    a = ap.parse_args()
    build(a.world, a.out, a.plants, a.dem, a.draft)


if __name__ == "__main__":
    main()
