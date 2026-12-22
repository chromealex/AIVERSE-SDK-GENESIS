"""Painted surfaces (skin.py) for the craft of venus.py, moon.py, more.py, near.py and far.py and for the models of nasa.mjs.

    pip install bpy numpy scipy pillow
    python3 tools/craft/skins.py [--draft] [model ...]

A model of nasa.mjs is painted over the GLB that nasa.mjs wrote, so run that first to make it anew. A craft that never landed has
no dust. The landers of Venus carry a little of its dark soil: the pictures of Venera 13 and 14 show grains and lumps on the
landing ring. How much of it lies there today nobody knows.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import json
import math
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/reproduce/lunar/hardware"), str(ROOT / "tools/craft")]

import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix  # noqa: E402

import far  # noqa: E402
import kit  # noqa: E402
import moon  # noqa: E402
import more  # noqa: E402
import near  # noqa: E402
import skin  # noqa: E402
import venus  # noqa: E402

MODELS = ROOT / "examples/craft/models"
SOIL = np.array((.115, .085, .060), "f4")           # basalt grains, linear; Venera 13 without the orange of the air
LANDED = {"venera_7": .30, "venera_9": .28, "venera_11": .28, "venera_13": .28, "vega_lander": .28, "pioneer_small": .30, "pioneer_large": .30}
REGOLITH = np.array((.105, .098, .088), "f4")       # dust of the Moon, linear; it stuck to all that drove or crashed there
MOON = {n: .34 if n in moon.rovers.CRAFT else .55 if n in ("rashid", "tenacious") or n.startswith("wreck") else .20 for n in moon.CRAFT}
FINE = {*LANDED, *moon.OLD, "wreck_stage", "wreck_lander", "luna_9", "luna_13", "tiangong"} - {"pioneer_small"}    # pictures of 2048; seen only as a whole, a craft has enough of 1024
CRAFT = {**venus.CRAFT, **moon.CRAFT, **more.CRAFT, **near.CRAFT, **far.CRAFT}
for bare in ("minerva", "minerva_ii", "sep"):       # solid() welds thin cells together; a box with 18 m of wires leaves no room for pictures. They keep the finishes of kit.py
    CRAFT.pop(bare)
NASA = re.findall(r"^  (\w+): \{file:", (ROOT / "tools/craft/nasa.mjs").read_text("utf-8"), re.M)


def nasa(name):
    """One mesh in metres, +Y up, and what its materials are: a finish of kit.py by name, or NASA's own drawing."""
    path = MODELS / (name + ".glb")
    data = path.read_bytes()
    doc = json.loads(data[20:20 + struct.unpack("<I", data[12:16])[0]])
    if [m.get("name") for m in doc["materials"]] == ["skin"]:
        raise SystemExit(f"{name} is painted already: run tools/craft/nasa.mjs first")
    bpy.ops.import_scene.gltf(filepath=str(path))
    parts = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    for o in parts:
        m = o.data
        if m.users > 1:
            m = o.data = m.copy()
        for u in [u.name for u in m.uv_layers][1:]:
            m.uv_layers.remove(m.uv_layers[u])
        if m.uv_layers:
            m.uv_layers[0].name = "map"
        else:
            m.uv_layers.new(name="map")
        m.transform(o.matrix_world)
        if o.matrix_world.determinant() < 0:
            m.flip_normals()
        o.parent = None
        o.matrix_world = Matrix.Identity(4)
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obj = parts[0]
    if len(parts) > 1:
        bpy.ops.object.join()
    obj.name, mesh = name, obj.data
    mesh.transform(Matrix.Rotation(-math.pi / 2, 4, "X"))
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.calc_area() < 1e-12], context="FACES")
    bm.to_mesh(mesh)
    bm.free()
    mesh.uv_layers["map"].active_render = True
    for i, m in enumerate(mesh.materials):
        if m is None:
            mesh.materials[i] = bpy.data.materials.new("none")
    names = [m.name for m in mesh.materials]
    return obj, {n: dict(kit=n.split(".")[0]) for n in names if n.split(".")[0] in kit.MATERIALS}


if __name__ == "__main__":
    small = "--draft" in sys.argv
    for name in [a for a in sys.argv[1:] if a[0] != "-"] or [*CRAFT, *NASA]:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        source, look = nasa(name) if name in NASA else (CRAFT[name](), None)
        skin.dress(source, MODELS / (name + ".glb"), size=2048 if name in FINE and not small else 1024, dust=LANDED.get(name, MOON.get(name, 0)), tint=REGOLITH if name in MOON else SOIL, look=look)
