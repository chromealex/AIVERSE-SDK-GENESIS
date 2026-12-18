#!/usr/bin/env python3
"""Bake the Apollo LM descent stage from the NASA 3D Resources model.

Source: "Apollo Lunar Module" in https://github.com/nasa/NASA-3D-Resources
(commit below), released under the NASA media usage guidelines
(https://www.nasa.gov/nasa-brand-center/images-and-media). Only the descent
stage stays on the Moon, so every part that starts above the top deck (the
ascent stage, its RCS quads and antennas) is dropped.

The model is drawn at 1/1.45 of the real size: its descent stage is 2.22 units
from footpad to deck (real 3.23 m), its opposite footpads 6.4 units apart over
their rims (real 9.4 m) and the whole vehicle 5.0 units tall (real 7.04 m).
Output: one mesh in metres, +Y up, footpads at y=0, ladder on +Z, one
primitive per material, PNG textures, no Draco. Needs `pip install DracoPy`.

    python3 tools/reproduce/lunar/nasa_lm.py [source.glb] docs/lunar/craft/lm.glb
"""
import json
import struct
import sys
import urllib.request
from pathlib import Path

import DracoPy
import numpy as np

COMMIT = "11ebb4ee043715aefbba6aeec8a61746fad67fa7"
URL = (f"https://raw.githubusercontent.com/nasa/NASA-3D-Resources/{COMMIT}/"
       "3D%20Models/Apollo%20Lunar%20Module/Apollo%20Lunar%20Module.glb")
SCALE = 1.45
DECK = 2.40      # parts starting above this belong to the ascent stage
TOP = 2.95       # and nothing of the descent stage reaches higher
# The source paints the Kapton and Mylar blankets as flat, non-metallic gold.
# Give them the foil finish of the procedural craft (Craft.h), seen from both
# sides because the blankets are open shells.
FOIL = {"blinn1SG.002": [.80, .55, .18, 1], "blinn9SG.001": [.62, .33, .08, 1]}


def read_glb(data):
    magic, version, length = struct.unpack_from("<4sII", data)
    assert magic == b"glTF" and version == 2 and length == len(data)
    n, kind = struct.unpack_from("<I4s", data, 12)
    assert kind == b"JSON"
    doc = json.loads(data[20:20 + n])
    m, kind = struct.unpack_from("<I4s", data, 20 + n)
    assert kind == b"BIN\0"
    return doc, data[28 + n:28 + n + m]


def view(doc, blob, index):
    v = doc["bufferViews"][index]
    start = v.get("byteOffset", 0)
    return blob[start:start + v["byteLength"]]


def main():
    args = sys.argv[1:]
    source = Path(args[0]).read_bytes() if len(args) == 2 else urllib.request.urlopen(URL).read()
    out = Path(args[-1])
    doc, blob = read_glb(source)
    groups = {}
    kept = dropped = 0
    for node in doc["nodes"]:
        if "mesh" not in node:
            continue
        assert not ({"matrix", "translation", "rotation", "scale"} & node.keys())
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            mesh = DracoPy.decode(view(doc, blob, prim["extensions"]["KHR_draco_mesh_compression"]["bufferView"]))
            p = np.asarray(mesh.points, np.float32)
            if p[:, 1].min() > DECK or p[:, 1].max() > TOP:
                dropped += 1
                continue
            kept += 1
            nrm = np.asarray(mesh.normals, np.float32) if len(mesh.normals) else None
            uv = np.asarray(mesh.tex_coord, np.float32) if len(mesh.tex_coord) else np.zeros((len(p), 2), np.float32)
            if nrm is None:
                raise SystemExit("LM part without normals")
            g = groups.setdefault(prim.get("material", 0), {"p": [], "n": [], "t": [], "i": [], "count": 0})
            g["p"].append(p)
            g["n"].append(nrm)
            g["t"].append(uv)
            g["i"].append(np.asarray(mesh.faces, np.uint32).reshape(-1) + g["count"])
            g["count"] += len(p)
    low = min(np.concatenate(g["p"])[:, 1].min() for g in groups.values())
    bin_, views, accessors, prims = bytearray(), [], [], []

    def add(array, target, kind, bounds=False):
        while len(bin_) % 4:
            bin_.append(0)
        views.append({"buffer": 0, "byteOffset": len(bin_), "byteLength": array.nbytes, "target": target})
        bin_.extend(array.tobytes())
        acc = {"bufferView": len(views) - 1, "componentType": 5126 if array.dtype == np.float32 else 5125,
               "count": len(array), "type": kind}
        if bounds:
            acc["min"] = array.min(0).tolist()
            acc["max"] = array.max(0).tolist()
        accessors.append(acc)
        return len(accessors) - 1

    used = sorted(groups)
    triangles = 0
    for slot, material in enumerate(used):
        g = groups[material]
        p = np.concatenate(g["p"])
        p = (p - [0, low, 0]) * SCALE
        n = np.concatenate(g["n"])
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
        idx = np.concatenate(g["i"])
        triangles += len(idx) // 3
        prims.append({"attributes": {"POSITION": add(p.astype(np.float32), 34962, "VEC3", True),
                                     "NORMAL": add(n.astype(np.float32), 34962, "VEC3"),
                                     "TEXCOORD_0": add(np.concatenate(g["t"]).astype(np.float32), 34962, "VEC2")},
                      "indices": add(idx.astype(np.uint32), 34963, "SCALAR"), "material": slot})
    materials, images, textures = [], [], []
    for material in used:
        m = json.loads(json.dumps(doc["materials"][material]))
        m.pop("extensions", None)
        pbr = m.setdefault("pbrMetallicRoughness", {})
        m["doubleSided"] = True
        if m.get("name") in FOIL:
            pbr.update(baseColorFactor=FOIL[m["name"]], metallicFactor=.85, roughnessFactor=.33)
        if "baseColorTexture" in pbr:
            texture = doc["textures"][pbr["baseColorTexture"]["index"]]
            png = doc["images"][texture["source"]]
            assert png["mimeType"] == "image/png"
            while len(bin_) % 4:
                bin_.append(0)
            data = view(doc, blob, png["bufferView"])
            views.append({"buffer": 0, "byteOffset": len(bin_), "byteLength": len(data)})
            bin_.extend(data)
            images.append({"bufferView": len(views) - 1, "mimeType": "image/png"})
            textures.append({"source": len(images) - 1, "sampler": 0})
            pbr["baseColorTexture"] = {"index": len(textures) - 1}
        materials.append(m)
    while len(bin_) % 4:
        bin_.append(0)
    gltf = {"asset": {"version": "2.0", "generator": "GENESIS nasa_lm.py",
                      "copyright": "NASA 3D Resources, Apollo Lunar Module (descent stage)"},
            "scene": 0, "scenes": [{"nodes": [0]}],
            "nodes": [{"name": "Apollo LM descent stage", "mesh": 0}],
            "meshes": [{"name": "lm_descent", "primitives": prims}],
            "materials": materials, "textures": textures, "images": images,
            "samplers": [doc["samplers"][0]] if textures else [],
            "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(bin_)}]}
    if not textures:
        for key in ("textures", "images", "samplers"):
            gltf.pop(key)
    text = json.dumps(gltf, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(bin_)) +
                    struct.pack("<I4s", len(text), b"JSON") + text +
                    struct.pack("<I4s", len(bin_), b"BIN\0") + bytes(bin_))
    hi = max(np.concatenate(g["p"])[:, 1].max() for g in groups.values())
    print(f"nasa_lm: kept {kept} parts, dropped {dropped}, {triangles} triangles, "
          f"height {(hi - low) * SCALE:.2f} m, {out.stat().st_size} bytes")


if __name__ == "__main__":
    main()
