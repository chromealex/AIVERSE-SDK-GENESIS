"""Count grass bake intersections with the Q1 predicates, including crossing leaves."""
from collections import Counter
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import morphospace_geometry as geometry
from morph_q1_matrix import CAPS, REFERENCES, SEEDS
from morphospace import materials, traits


def crossings(model, owners):
    grid = geometry.integer_grid(model["physical"])
    faces = [tuple(model["weld"][i] for i in face) for face in model["faces"]]
    triangles = [tuple(grid[i] for i in face) for face in faces]
    boxes = [tuple((min(xs), max(xs)) for xs in zip(*tri)) for tri in triangles]
    planes = [geometry.cross(geometry.sub(b, a), geometry.sub(c, a)) for a, b, c in triangles]
    counts = Counter()
    for i, j in geometry.overlapping(boxes):
        common = [grid[x] for x in faces[i] if x in faces[j]]
        if geometry.forbidden(triangles[i], triangles[j], planes[i], planes[j], common):
            counts[tuple(sorted((owners[i], owners[j])))] += 1
    return counts


def check(binary, seed):
    ref = REFERENCES / "grass.json"
    env = {k: v for k, v in os.environ.items() if not k.startswith("MORPH_")}
    env.update(MORPH_PROFILE="bake", MORPH_THREADS="2")
    parts = json.loads(subprocess.check_output([binary, "plan", ref, str(seed)], env=env))["parts"]
    with tempfile.TemporaryDirectory() as tmp:
        target = Path(tmp) / "grass.glb"
        dump = Path(tmp) / "mesh.json"
        subprocess.run([binary, "export", ref, str(seed), "-", target],
                       check=True, env=dict(env, MORPH_DUMP=str(dump)), capture_output=True)
        model = geometry.decoded(target.read_bytes())
        # GLB material groups preserve within-group face order.
        groups = [traits.COVERS.index(materials.resolve(p["cover"], p["role"])) for p in parts]
        owners = sorted(json.loads(dump.read_bytes())["owners"], key=groups.__getitem__)
    if len(model["faces"]) != len(owners) or not 0 < len(owners) <= CAPS["grass"]:
        raise ValueError("grass triangle budget or missing labels")
    counts = crossings(model, owners)
    print(seed, len(owners), sum(counts.values()), counts, flush=True)
    if any(a == b or parts[a]["role"] != "leaf" or parts[b]["role"] != "leaf" for a, b in counts):
        raise ValueError("grass stem intersection or self-intersection")


if __name__ == "__main__":
    for seed in SEEDS:
        check(sys.argv[1], seed)
