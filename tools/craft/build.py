"""Build the spacecraft of one body in Blender and store them as GLB files (docs/craft.md).

    pip install bpy numpy
    python3 tools/craft/build.py venus [model ...]
    python3 tools/craft/build.py --pictures [model ...]    # models/<model>.webp for the cards
    python3 tools/craft/build.py --index
"""
# GPU-TWIN: exempt — offline asset authoring only.
from pathlib import Path
import importlib
import json
import math
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
CRAFT = ROOT / "examples/craft"


def index():
    """Which craft belongs to which body, so that the page never asks for a file that is not there."""
    bodies = {}
    for path in sorted(CRAFT.glob("*.json")):
        if path.name != "index.json":
            data = json.loads(path.read_text("utf-8"))
            bodies[data["body"]] = [c["id"] for c in data["craft"]]
    sites()
    (CRAFT / "index.json").write_text(json.dumps(bodies, indent=1) + "\n", "utf-8")
    print("index:", {k: len(v) for k, v in bodies.items()})


# Worlds whose fine ground is grown from noise; the names are those of globe.json.
GROWN = {"mars": "Mars", "moon": "Moon"}


def places():
    """Where something stands: one place for all that stands closer than 40 m."""
    table = {}
    for body, name in GROWN.items():
        path, out = CRAFT / (body + ".json"), []
        spots = [q for c in json.loads(path.read_text("utf-8"))["craft"] for q in [c.get("at"), *(c.get("parts") or [])] if q and not q.get("altitudeKm")] if path.exists() else []
        for q in spots:
            if all(math.hypot(q["lat"] - a, (q["lon"] - b) * math.cos(math.radians(a))) * 59274 > 40 for a, b in out):
                out.append([round(q["lat"], 5), round(q["lon"], 5)])
        table[name] = out
    return table


def sites():
    path = ROOT / "examples/atlas/sites.js"
    text = path.read_text("utf-8")
    path.write_text(re.sub(r"/\*places\*/.*?/\*end\*/", lambda m: "/*places*/" + json.dumps(places()) + "/*end*/", text), "utf-8")


# Models that lie in their files with the best side down: turned about the axis X for the picture, degrees.
TURNED = {"webb": 180}


def pictures(names):
    """A picture of every model on a clear ground, three quarters from above. Models of the craft flying now are kept packed (.glb.gz)."""
    import bpy
    import gzip
    import tempfile
    from mathutils import Matrix, Vector
    from PIL import Image
    for name in names:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = "CYCLES"; scene.cycles.samples = 48; scene.cycles.use_denoising = False
        scene.render.resolution_x = scene.render.resolution_y = 640; scene.render.film_transparent = True
        scene.view_settings.view_transform = "AgX"; scene.view_settings.exposure = .6
        world = bpy.data.worlds.new("world"); scene.world = world; world.use_nodes = True
        world.node_tree.nodes["Background"].inputs[0].default_value = (.42, .47, .58, 1)
        with tempfile.TemporaryDirectory() as folder:
            file, packed = CRAFT / "models" / (name + ".glb"), CRAFT / "models" / (name + ".glb.gz")
            if not file.exists():
                file = Path(folder) / file.name; file.write_bytes(gzip.decompress(packed.read_bytes()))
            bpy.ops.import_scene.gltf(filepath=str(file)); bpy.context.view_layer.update()
        if name in TURNED:
            for o in [o for o in scene.objects if not o.parent]:
                o.matrix_world = Matrix.Rotation(math.radians(TURNED[name]), 4, "X") @ o.matrix_world
            bpy.context.view_layer.update()
        box = [o.matrix_world @ Vector(c) for o in scene.objects if o.type == "MESH" for c in o.bound_box]
        low, high = (Vector([f(p[i] for p in box) for i in range(3)]) for f in (min, max))
        way = Vector((.75, -1, .5)).normalized()
        eye = bpy.data.objects.new("eye", bpy.data.cameras.new("eye")); scene.collection.objects.link(eye); scene.camera = eye
        eye.data.angle = .5; eye.data.clip_end = 1000
        eye.location = (low + high) / 2 + way * (high - low).length / 2 / math.sin(.25) * .95
        eye.rotation_euler = (-way).to_track_quat("-Z", "Y").to_euler()
        sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN")); sun.data.energy = 4.5; sun.data.angle = .02
        sun.rotation_euler = (.75, .25, .95); scene.collection.objects.link(sun)
        with tempfile.TemporaryDirectory() as folder:
            scene.render.filepath = folder + "/picture.png"; bpy.ops.render.render(write_still=True)
            image = Image.open(scene.render.filepath).convert("RGBA")
        x0, y0, x1, y1 = image.getchannel("A").getbbox(); side = int(max(x1 - x0, y1 - y0) * 1.08); x, y = (x0 + x1 - side) // 2, (y0 + y1 - side) // 2
        image.crop((x, y, x + side, y + side)).resize((320, 320), Image.LANCZOS).save(CRAFT / "models" / (name + ".webp"), quality=84, method=6)
        print("picture:", name)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    if sys.argv[1] == "--pictures":
        pictures(sys.argv[2:] or [n for n in sorted(p.name.split(".")[0] for p in (CRAFT / "models").glob("*.glb*")) if not (CRAFT / "models" / (n + ".webp")).exists()])
    elif sys.argv[1] != "--index":
        sys.path[:0] = [str(ROOT / "tools/reproduce/lunar/hardware"), str(ROOT / "tools/craft")]
        from kit import write_glb
        models = importlib.import_module(sys.argv[1]).CRAFT
        if sys.argv[1] == "mars":
            sys.exit("the craft of Mars wear painted skins: python3 tools/craft/mars_skin.py (docs/craft-mars.md)")
        (CRAFT / "models").mkdir(parents=True, exist_ok=True)
        for name in sys.argv[2:] or models:
            path = CRAFT / "models" / (name + ".glb")
            triangles = write_glb(models[name](), path)
            print(f"{name:18s}{triangles:7d} triangles{path.stat().st_size // 1000:6d} KB")
    index()
