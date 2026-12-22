"""Surfaces of the craft of Mars: NASA's own textured models where they exist, ours for the rest (docs/craft-mars.md).

    git clone --depth 1 https://github.com/nasa/nasa-3d-resources NASA      (free of copyright)
    cd DIR; npm i @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions draco3dgltf
    python3 tools/craft/mars_skin.py NASA DIR [model ...]                   # writes examples/craft/models/<model>.glb

GPU-TWIN: exempt — offline asset authoring only.
"""
import math
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/reproduce/lunar/hardware"), str(ROOT / "tools/craft")]

import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector, noise  # noqa: E402
from PIL import Image, ImageDraw  # noqa: E402

import kit  # noqa: E402
import mars  # noqa: E402
import skin  # noqa: E402

UNPACK = """import {NodeIO} from '@gltf-transform/core';import {ALL_EXTENSIONS} from '@gltf-transform/extensions';import {dequantize} from '@gltf-transform/functions';import draco3d from 'draco3dgltf';
const io=new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({'draco3d.decoder':await draco3d.createDecoderModule()});
const d=await io.read(process.argv[2]);for(const e of d.getRoot().listExtensionsUsed())if(/draco/.test(e.extensionName))e.dispose();await d.transform(dequantize());await io.write(process.argv[3],d);"""


# --- markings -----------------------------------------------------------------
def star(d, x, y, r, fill, turn=0.):
    d.polygon([(x + (r if k % 2 == 0 else r * .382) * math.sin(math.pi * k / 5 + turn), y - (r if k % 2 == 0 else r * .382) * math.cos(math.pi * k / 5 + turn)) for k in range(10)], fill=fill)


def usa(h=390):
    w = int(h * 1.9)
    im = Image.new("RGBA", (w, h), "#ffffff")
    d = ImageDraw.Draw(im)
    for i in range(0, 13, 2):
        d.rectangle((0, h * i / 13, w, h * (i + 1) / 13), fill="#b22234")
    a, b = h * .76, h * 7 / 13
    d.rectangle((0, 0, a, b), fill="#3c3b6e")
    for j in range(9):
        for i in range(6 if j % 2 == 0 else 5):
            star(d, a * (i + (.5 if j % 2 == 0 else 1)) / 6, b * (j + .8) / 9.6, h * .030, "#ffffff")
    return im


def china(h=320):
    w = h * 3 // 2
    im = Image.new("RGBA", (w, h), "#de2910")
    d = ImageDraw.Draw(im)
    u = h / 20
    star(d, 5 * u, 5 * u, 3 * u, "#ffde00")
    for x, y in ((10, 2), (12, 4), (12, 7), (10, 9)):
        star(d, x * u, y * u, u, "#ffde00", math.atan2(5 - x, y - 5))
    return im


# --- NASA's models as one mesh ------------------------------------------------
class Nasa:
    def __init__(self, folder, tools):
        self.folder, self.tools = Path(folder) / "3D Models", Path(tools)

    def open(self, file):
        path = self.folder / file
        if path.suffix == ".blend":
            bpy.ops.wm.open_mainfile(filepath=str(path))
            return
        bpy.ops.wm.read_factory_settings(use_empty=True)
        (self.tools / "unpack.mjs").write_text(UNPACK)
        with tempfile.TemporaryDirectory() as tmp:
            out = tmp + "/model.glb"
            subprocess.run(["node", "unpack.mjs", str(path), out], cwd=self.tools, check=True)
            bpy.ops.import_scene.gltf(filepath=out)

    def mesh(self, name, file, scale=1., shift=None, drop=(), lose=(), turn=0., frame=None, before=None, after=None, thin=None, ground=0.):
        """All of it in metres, +Y up, +Z ahead, standing on y = ground. `drop`: objects, `lose`: materials."""
        self.open(file)
        if before:
            before()
        scene = bpy.context.scene
        if frame is not None:
            scene.frame_set(frame)
        if after:
            after()
            bpy.context.view_layer.update()
        view = bpy.context.evaluated_depsgraph_get()
        parts = []
        for o in [o for o in scene.objects if o.type == "MESH" and o.name not in drop and not o.hide_render and any(o.data.materials)]:
            m = bpy.data.meshes.new_from_object(o.evaluated_get(view), preserve_all_data_layers=True, depsgraph=view)
            if not len(m.polygons):
                continue
            keep = m.uv_layers.active and next((u.name for u in m.uv_layers if u.active_render), None)
            for u in [u.name for u in m.uv_layers if u.name != keep]:
                m.uv_layers.remove(m.uv_layers[u])
            if m.uv_layers:
                m.uv_layers[0].name = "map"
            else:
                m.uv_layers.new(name="map")
            m.transform(o.matrix_world)
            if shift and o.name in shift:
                m.transform(shift[o.name])
            q = bpy.data.objects.new("part", m)
            if o.matrix_world.determinant() < 0:
                m.flip_normals()
            ratio = (thin or {}).get(o.name)
            scene.collection.objects.link(q)
            if ratio:
                d = q.modifiers.new("thin", "DECIMATE")
                d.ratio = ratio
            parts.append(q)
        for o in list(bpy.data.objects):
            if o not in parts:
                bpy.data.objects.remove(o)
        bpy.context.view_layer.update()
        for o in parts:
            o.hide_set(False)
            o.hide_viewport = False
            o.select_set(True)
        bpy.context.view_layer.objects.active = parts[0]
        for o in parts:
            if o.modifiers:
                with bpy.context.temp_override(object=o, active_object=o):
                    bpy.ops.object.modifier_apply(modifier="thin")
        bpy.ops.object.join()
        obj = parts[0]
        obj.name = name
        m = obj.data
        bm = bmesh.new()
        bm.from_mesh(m)
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        gone = {i for i, q in enumerate(m.materials) if q is None or q.name in lose}
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index in gone or f.calc_area() < 1e-12], context="FACES")
        bm.to_mesh(m)
        bm.free()
        for i, q in enumerate(m.materials):
            if q is None:
                m.materials[i] = bpy.data.materials.new("none")
        m.transform(Matrix.Rotation(turn, 4, "Y") @ Matrix.Rotation(-math.pi / 2, 4, "X") @ Matrix.Scale(scale, 4))
        low = min(v.co.y for v in m.vertices)
        m.transform(Matrix.Translation((0, ground - low, 0)))
        m.uv_layers["map"].active_render = True
        return obj


def cut(keep):
    """Drop the faces whose middle does not pass `keep(point)`; the models stand in place by then."""
    def work(obj):
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if not keep(f.calc_center_median())], context="FACES")
        bm.to_mesh(obj.data)
        bm.free()
    return work


def perseverance(n):
    obj = n.mesh("perseverance", "Mars 2020 Perseverance Rover/Mars 2020 Perseverance Rover.glb", lose=("transparent",), frame=150, thin={"Wheels_objs": .5, "suspension": .6})
    look = {"glass_trans": dict(kit="glass"), "glass lens": dict(kit="glass"), "aluminum_black": dict(color=(.13, .125, .12), rough=.45, metal=.75),
            "aluminum": dict(color=(.62, .62, .61), rough=.36), "gunmetal_dark": dict(color=(.045, .045, .047), metal=.3, rough=.6), "black_krinkle": dict(grain=1)}
    return obj, dict(look=look, size=4096, dust=.42)


def curiosity(n):
    obj = n.mesh("curiosity", "Curiosity Rover (MSL)/Curiosity Rover (MSL) (Dirty).blend", lose=("pivot",))
    look = {"wheels": dict(rough=.45, metal=.7), "tex_03a": dict(rough=.5, metal=.5), "tex_05": dict(rough=.45), "base_gray": dict(color=(.3, .29, .28))}
    return obj, dict(look=look, size=4096, dust=.40)


def mer(n):
    def relief():                                           # the file has the relief maps but does not use them
        for m in bpy.data.materials:
            image = bpy.data.images.get(m.name + ".png")
            if image and m.name.endswith("_n"):
                nodes, links = m.node_tree.nodes, m.node_tree.links
                t, k = nodes.new("ShaderNodeTexImage"), nodes.new("ShaderNodeNormalMap")
                t.image = image
                image.colorspace_settings.name = "Non-Color"
                links.new(t.outputs[0], k.inputs["Color"])
                links.new(k.outputs[0], next(q for q in nodes if q.type == "BSDF_PRINCIPLED").inputs["Normal"])
    obj = n.mesh("mer", "Mars Exploration Rover - Spirit and Opportunity/Mars Exploration Rover - Spirit and Opportunity.blend", frame=1700, before=relief)
    look = {"foil_silver": dict(kit="amber"), "Silver": dict(kit="alloy"), "tex_panels_n": dict(rough=.22), "tex_panels2_n": dict(rough=.22), "tex_suspension_n": dict(rough=.45, metal=.35)}
    return obj, dict(look=look, size=2048, dust=.45)


def insight(n):
    # The file keeps the instruments on the deck; on Mars the arm set them down: the shield over the seismometer
    # and the stand of the mole, 1.5 to 2 m ahead of the lander (docs/craft-mars.md).
    down = lambda x, y, z, turn=0.: Matrix.Translation((x, y, z)) @ Matrix.Rotation(turn, 4, "Z")
    shield, stand = down(-.55, -2.05, -.41 - .634), down(1.0, -1.85, -.46 - .634)
    names = ("WTS", "WTS_boot", "WTS_leg_left", "WTS_leg_right", "WTS_leg_front")
    obj = n.mesh("insight", "InSight Cruise Lander/InSight Cruise Lander (arm deployed).glb", drop=("SEIS", "cable_01", "cable_02"),
                 shift={**{k: shield for k in names}, "HP3_v3d_baked": stand}, after=tethers)
    look = {"InSIGHT_foil_silver": dict(kit="silverfoil"), "tether": dict(kit="beige"), "strap": dict(kit="orange")}
    return obj, dict(look=look, size=2048, dust=.62)


def tethers():
    """The flat cables from the deck to the instruments, laid on the ground."""
    for name, points, w in (("tether", [(-.12, -.82, .52), (-.14, -1.0, .30), (-.20, -1.25, -.615), (-.30, -1.45, -.627), (-.37, -1.72, -.627)], .022),
                            ("strap", [(.22, -.82, .52), (.24, -1.0, .30), (.32, -1.25, -.615), (.48, -1.45, -.627), (.62, -1.70, -.627)], .014)):
        c = kit.Craft(name)
        c.pipe("beige", points, .008, 6, bend=.12, flat=(w, .003))
        pos = np.array(c.parts["beige"][0])
        m = bpy.data.meshes.new(name)
        m.from_pydata(pos.tolist(), [], np.arange(len(pos)).reshape(-1, 3).tolist())
        m.materials.append(bpy.data.materials.new(name))
        m.materials[0].use_nodes = True
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(name, m))


def ingenuity(n):
    obj = n.mesh("ingenuity", "Ingenuity Mars Helicopter/Ingenuity Mars Helicopter.glb")
    # After the last landing: every blade lost its tip, one blade of the upper rotor came off (flight 72, 18 January 2024).
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    carbon = {i for i, m in enumerate(obj.data.materials) if m.name.startswith("blades")}
    far = [f for f in bm.faces if f.material_index in carbon]
    levels = sorted({round(f.calc_center_median().y, 2) for f in far})
    middle = (levels[0] + levels[-1]) / 2
    top = [f for f in far if f.calc_center_median().y > middle]
    way = max((f.calc_center_median() for f in top), key=lambda c: math.hypot(c.x, c.z)).copy()
    way.y = 0
    bad = []
    for f in far:
        c = f.calc_center_median()
        r = math.hypot(c.x, c.z)
        if c.y > middle and c.dot(way) > 0 and r > .07 or r > .50 + .035 * noise.noise(c * 40):
            bad.append(f)
    bmesh.ops.delete(bm, geom=bad, context="FACES")
    bm.to_mesh(obj.data)
    bm.free()
    look = {"foil_silver": dict(kit="silverfoil")}
    return obj, dict(look=look, size=2048, dust=.30)


def viking(n):
    obj = n.mesh("viking", "Viking Lander/Viking Lander.glb", scale=.2035)
    look = {"blinn4SG": dict(kit="vikinggrey"), "blinn11SG": dict(kit="vikingwhite"), "blinn6SG": dict(kit="dark"), "blinn2SG": dict(kit="beige"), "blinn8SG": dict(kit="alloy"),
            "initialShadingGr": dict(kit="grey"), "blinn9SG": dict(kit="darkgrey"), "blinn10SG": dict(color=(.42, .29, .10), rough=.4, metal=.8), "blinn12SG": dict(color=(.42, .12, .05), rough=.5)}
    flag = usa()
    return obj, dict(look=look, size=2048, dust=.50, decals=[((-.20, .93, .3), (.507, 0, .862), (0, 1, 0), .20, flag)])


def odyssey(n):
    obj = n.mesh("odyssey_model", "Mars Odyssey/Mars Odyssey.glb")
    return obj, dict(look={"foil_gold": dict(kit="gold"), "foil_silver": dict(kit="silverfoil")}, size=1024, dust=0)


def mgs(n):
    obj = n.mesh("mgs", "Mars Global Surveyor/Mars Global Surveyor.glb")
    return obj, dict(look={"foil_gold": dict(kit="gold"), "foil_silver": dict(kit="silverfoil"), "krinkle": dict(kit="blackfoil")}, size=1024, dust=0)


def maven(n):
    obj = n.mesh("maven_model", "Mars Atmosphere and Volatile EvolutioN (MAVEN) (B)/Mars Atmosphere and Volatile EvolutioN (MAVEN) (B).glb")
    return obj, dict(look={"foil_gold": dict(kit="gold"), "foil_silver": dict(kit="silverfoil")}, size=1024, dust=0)


kit.MATERIALS.update({"vikinggrey": (kit.WHITE, (.66, .65, .61)), "vikingwhite": (kit.WHITE, (.95, .94, .90))})
MODELS = {"perseverance": perseverance, "curiosity": curiosity, "mer": mer, "insight": insight, "ingenuity": ingenuity, "viking": viking,
          "odyssey_model": odyssey, "mgs": mgs, "maven_model": maven}
# Ours, from mars.py: size of the pictures, dust, markings.
OURS = {"mars3": (2048, .62), "prop_m": (1024, .55), "mars2_wreck": (1024, .62), "pathfinder": (2048, .52), "sojourner": (2048, .45), "mpl_wreck": (1024, .60), "ds2": (1024, .55),
        "beagle2": (2048, .50), "mer_lander": (2048, .50), "phoenix": (2048, .58), "schiaparelli": (1024, .60), "zhurong": (2048, .55), "tianwen_lander": (2048, .45),
        "skycrane_wreck": (2048, .45), "aeroshell_m20": (2048, .40), "aeroshell_phoenix": (1024, .55), "aeroshell_tianwen": (1024, .45), "chute_m20": (2048, .42),
        "chute_phoenix": (1024, .60), "chute_tianwen": (1024, .45), "heatshield_mer": (2048, .50), "mariner4": (1024, 0), "mariner67": (1024, 0), "mariner9": (1024, 0),
        "viking_orbiter": (1024, 0), "mars_orbiter_71": (1024, 0), "mars_orbiter_73": (1024, 0), "phobos2": (1024, 0), "mco": (1024, 0), "mangalyaan": (1024, 0), "tianwen_orbiter": (1024, 0)}
# Flags that were there: on the lander of Tianwen 1 and on its rover (their own photographs of June 2021), on Phoenix by the disc.
DECALS = {"tianwen_lander": lambda: [((-1.21, .98, .34), (-1, 0, 0), (0, 1, 0), .46, china())],
          "zhurong": lambda: [((.285, .715, .683), (0, 0, 1), (0, 1, 0), .16, china())],
          "phoenix": lambda: [((-.24, .89, .56), (0, 1, 0), (0, 0, -1), .11, usa())]}


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    source, small = Nasa(*sys.argv[1:3]), "--draft" in sys.argv
    for name in [a for a in sys.argv[3:] if a[0] != "-"] or [*MODELS, *OURS]:
        if name in MODELS:
            obj, how = MODELS[name](source)
        else:
            bpy.ops.wm.read_factory_settings(use_empty=True)
            obj, how = mars.CRAFT[name](), dict(size=OURS[name][0], dust=OURS[name][1], decals=DECALS.get(name, lambda: [])())
        if small:
            how["size"] = 1024
        skin.dress(obj, ROOT / "examples/craft/models" / (name + ".glb"), **how)
