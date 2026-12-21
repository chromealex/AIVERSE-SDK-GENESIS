"""Audit native serpent GLB geometry against Q1 at both reference seeds."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import morphospace_detail as detail
import morphospace_geometry as geometry
import morphospace_materials as materials
from morph_q1_matrix import CAPS, REFERENCES, SEEDS
from morphospace import q1, textures


def bind_surface(data, plan, surface):
    """Match the native labelled surface to GLB after material and UV splits."""
    points, faces, materials = detail.decoded(data)
    vertices = {p: i for i, p in enumerate(points)}
    raw = [tuple(p) for p in surface["positions"]]
    if surface["issues"] or len(set(raw)) != len(raw) or set(raw) != vertices.keys():
        raise ValueError("ambiguous surface or changed positions")
    indices = surface["indices"]
    if len(indices) != 3 * len(faces) or len(surface["faceParts"]) != len(faces):
        raise ValueError("changed triangle count")
    owners = {}
    for i, name in enumerate(surface["faceParts"]):
        triangle = tuple(raw[j] for j in indices[3*i:3*i+3])
        if triangle in owners:
            raise ValueError("duplicate source triangle")
        owners[triangle] = name
    # Pop each oriented triangle once. Reversed faces and duplicates must fail.
    labels = [owners.pop(tuple(points[j] for j in face)) for face in faces]
    joins = [dict(j, loop=[vertices[raw[k]] for k in j["loop"]]) for j in surface["joins"]]
    return detail.bind(data, plan, dict(faceParts=labels, faceMaterials=materials, joins=joins))


def check(binary, seed):
    ref = REFERENCES / "serpent.json"
    env = {k: v for k, v in os.environ.items() if not k.startswith("MORPH_")}
    env.update(MORPH_PROFILE="bake", MORPH_THREADS="2")

    def native(cmd, *args):
        return subprocess.check_output([binary, cmd, ref, str(seed), *args], env=env)

    plan = json.loads(native("plan"))
    q1.preflight(plan)
    surface = json.loads(native("surface"))
    with tempfile.TemporaryDirectory(dir=binary.parent) as tmp:
        glb = Path(tmp) / "serpent.glb"
        native("export", "-", glb)
        data = glb.read_bytes()
    audit = bind_surface(data, plan, surface)
    expected = materials.expectations(plan, seed, textures.build)
    result = geometry.validate_q1(data, plan, audit, CAPS["serpent"], expected=expected)
    if result["components"] != 1:
        raise ValueError("disconnected serpent")
    stats = result["detail"]
    print(seed, result["triangles"], len(audit["joins"]), stats["sections"],
          stats["maxLengthError"], stats["worstAxes"], result["smooth"]["max_deg"],
          result["smooth"]["p95_deg"], flush=True)


if __name__ == "__main__":
    for seed in SEEDS:
        check(Path(sys.argv[1]).resolve(), seed)
