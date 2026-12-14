"""Q1 validators on the C++ runtime surface (oracle for the port).

Usage: morph_q1.py <morph binary> <vector.json|reference name> <seed>
Meshes with `morph surface`, then finishes the asset with the Python
uv/rig/materials/glb stages and runs the unchanged Q1 validators. Prints one
JSON row like research/ms10q-package/gates.py.
"""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

import morphospace as m
from morphospace import covers, glb, materials as pbr, q1, rig, textures, uv
from morphospace.mesh import angle_normals

sys.path.insert(0, str(Path(__file__).parent))
import morphospace_detail as detail
import morphospace_geometry as geometry
import morphospace_materials as materials
import morphospace_smooth as smooth


def surface(binary, path, seed):
    out = subprocess.run([binary, "surface", str(path), str(seed)], check=True,
                         stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=3600)
    return json.loads(out.stdout), out.stderr.decode()


def main():
    binary, target, seed = sys.argv[1], sys.argv[2], int(sys.argv[3])
    path = Path(target)
    if not path.is_file():
        path = Path(m.__file__).parent / "references" / (target + ".json")
    v = m.read(path)
    body = m.plan(v, seed)
    raw, log = surface(binary, path, seed)
    row = dict(seed=seed, parts=len(body["parts"]), triangles=len(raw["faceParts"]), issues={},
               mesher=log.strip().splitlines()[0] if log.strip() else "")
    colors = {p["id"]: p["color"] for p in body["parts"]}
    vertex_color = [None] * len(raw["positions"])
    ids = raw["indices"]
    for f, part in enumerate(raw["faceParts"]):
        for i in ids[3*f:3*f+3]:
            vertex_color[i] = colors[part]
    s = dict(positions=raw["positions"], indices=ids, colors=vertex_color,
             normals=angle_normals(raw["positions"], ids), faceParts=raw["faceParts"],
             joins=raw["joins"], sharpEdges=[], face_parts=raw["faceParts"])
    try:
        fields = covers.resolve(v, body)
        s = uv.build(body, s)
        skin = rig.build(body, s)
        mats = pbr.build(body, s, fields, seed)
        data = glb.export(s, skin, mats)
        audit = q1.bind(data, body, s, mats)
    except ValueError as exc:
        row.update(status="rejected", reason=str(exc))
        print(json.dumps(row, sort_keys=True))
        return
    row["sha256"] = hashlib.sha256(data).hexdigest()
    expected = materials.expectations(body, seed, textures.build)
    for name, run in (
            ("materials", lambda: materials.validate(data, body, audit, expected=expected)),
            ("smooth", lambda: smooth.validate(data, body, audit)),
            ("detail", lambda: detail.validate(data, body, audit)),
            ("geometry", lambda: geometry.validate(data))):
        try:
            run()
            row[name] = "pass"
        except ValueError as exc:
            row["issues"][name] = str(exc)
    rep = smooth.measure_glb(data)
    row["smoothStats"] = {k: rep.get(k) for k in ("above_30", "max_deg", "p95_deg", "staircase", "bad_normals", "bad_seams") if k in rep}
    row["status"] = "failed" if row["issues"] else "pass"
    print(json.dumps(row, sort_keys=True))


if __name__ == "__main__":
    main()
