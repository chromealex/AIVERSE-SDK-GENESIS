"""Check native GLBs and repeatability with the original Q1 validators."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

from morph_q1_matrix import CAPS, REFERENCES, SEEDS
import morphospace as m
from morphospace import materials, q1, textures, traits
import morphospace_geometry as geometry
import morphospace_materials as pbr


def check(binary, name, seed):
    ref = REFERENCES / (name + ".json")
    body = m.plan(m.read(ref), seed)
    q1.preflight(body)
    env = {k: v for k, v in os.environ.items() if not k.startswith("MORPH_")}
    env["MORPH_THREADS"] = "2"
    source = subprocess.run([binary, "surface", ref, str(seed)], env=env, check=True, capture_output=True)
    q1.require(b"issues 0 " in source.stderr, "mesher issues")
    surface = json.loads(source.stdout)
    surface["sharpEdges"] = []

    with tempfile.TemporaryDirectory() as tmp:
        glb = Path(tmp) / "body.glb"
        runs = []
        for threads in ("1", "2"):
            result = subprocess.run([binary, "export", ref, str(seed), "-", glb], check=True,
                                    env=dict(env, MORPH_THREADS=threads), capture_output=True)
            q1.require(b"mesher issue:" not in result.stderr, "mesher issues")
            runs.append(glb.read_bytes())
            glb.unlink()
    q1.require(runs[0] == runs[1], "native GLB differs between processes")
    # The exporter groups faces by material in the registered cover order.
    # Bind the actual GLB bytes to the native face owners and attachment loops.
    tokens = {p["id"]: materials.resolve(p["cover"], p["role"]) for p in body["parts"]}
    order = [token for token in traits.COVERS if token in tokens.values()]
    groups = [order.index(tokens[label]) for label in surface["faceParts"]]
    audit = q1.bind(runs[0], body, surface, dict(faceMaterials=groups, materials=order))
    expected = pbr.expectations(body, seed, textures.build)
    result = geometry.validate_q1(runs[0], body, audit, CAPS[name], expected=expected)
    print(name, seed, result["triangles"], result["smooth"]["max_deg"], result["sha256"], flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("morph", type=Path)
    parser.add_argument("--reference", choices=sorted(CAPS), default="quadruped")
    args = parser.parse_args()
    for seed in SEEDS:
        check(args.morph.resolve(), args.reference, seed)
