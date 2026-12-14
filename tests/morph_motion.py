"""Clips for bodies and organs that do not walk (src/MorphMotion.h).

1. `morph motion` on the plan skeleton: each form gets the clips its organs
   call for, keys are unit quaternions, loops close, joints move but do not fly
   apart (travel 2-60 % of the plan size).
2. GLB export with `--motion` (and `--gait` for walkers) on the per-part sweep
   mesh of morphospace/mesh.py: the clip names reach the file and gltf_check
   accepts it; with --validator <dir> the Khronos glTF Validator too.
Usage: morph_motion.py <morph binary> [--validator DIR]
"""
import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT/"examples"))
sys.path.insert(0, str(ROOT/"tests"))
import morphospace
from morph_export import sweeps_mesh, VALIDATE
from gltf_check import check

FORMS, REFS = ROOT/"morphospace"/"forms", ROOT/"morphospace"/"references"
EXPECT = {
    FORMS/"starfish.json": ["Swim"], FORMS/"glider.json": ["Glide"], FORMS/"armadillo.json": [],
    FORMS/"flytrap.json": ["Snap", "Sway"], FORMS/"pitcher.json": ["Sway"],
    REFS/"medusa.json": ["Swim"], REFS/"cephalopod.json": ["Swim"], REFS/"serpent.json": ["Slither"],
    REFS/"fish.json": ["Swim"], REFS/"bird.json": ["Flap"], REFS/"tree.json": ["Sway"],
}
# Plans whose per-part sweeps the UV stage accepts, and whether they walk.
EXPORT = {FORMS/"starfish.json": False, FORMS/"glider.json": True, FORMS/"armadillo.json": True,
          FORMS/"flytrap.json": False, FORMS/"pitcher.json": False, REFS/"medusa.json": False,
          REFS/"fish.json": False}


def require(ok, text):
    if not ok:
        raise SystemExit("morph_motion: " + text)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("morph", type=Path)
    ap.add_argument("--validator", type=Path)
    a = ap.parse_args()
    for path, names in EXPECT.items():
        for seed in (42, 7):
            out = subprocess.run([a.morph, "motion", path, str(seed)], check=True, capture_output=True, text=True).stdout
            clips = json.loads(out)
            require([c["name"] for c in clips] == names, f"{path.stem}@{seed}: clips {[c['name'] for c in clips]}")
            for c in clips:
                require(c["unit"] and c["loop"], f"{path.stem} {c['name']}: keys")
                require(.02 <= c["travel"] <= .6, f"{path.stem} {c['name']}: travel {c['travel']:.3f}")
        print(f"  {path.stem}: {', '.join(names) or 'no extra clips'}")
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        for path, walks in EXPORT.items():
            plan = morphospace.plan(json.loads(path.read_text()), 42)
            positions, faces, owners, colors = sweeps_mesh(plan)
            m, glb = tmp/"mesh.json", tmp/f"{path.stem}.glb"
            m.write_text(json.dumps(dict(positions=positions, faces=faces, owners=owners, colors=colors)))
            cmd = [a.morph, "export", path, "42", m, glb, "--motion"] + (["--gait"] if walks else [])
            subprocess.run(cmd, check=True, capture_output=True)
            report = check(glb.read_bytes())
            names = [x["name"] for x in report["animations"]]
            want = (["Walk", "WalkRootMotion", "Idle"] if walks else []) + EXPECT[path]
            require(names == want, f"{path.stem}: GLB clips {names}")
            if a.validator:
                r = subprocess.run(["node", "-e", VALIDATE, str(glb)], cwd=a.validator, capture_output=True, text=True)
                require(r.returncode == 0, f"{path.stem}: glTF Validator: {r.stdout}{r.stderr}")
            print(f"  {path.stem}.glb: {', '.join(names)}")
        # Gait ladder (src/Gait.cpp, Options::gaits): the armadillo is small enough to bound.
        path = FORMS/"armadillo.json"
        plan = morphospace.plan(json.loads(path.read_text()), 42)
        positions, faces, owners, colors = sweeps_mesh(plan)
        m, glb = tmp/"mesh.json", tmp/"armadillo-gaits.glb"
        m.write_text(json.dumps(dict(positions=positions, faces=faces, owners=owners, colors=colors)))
        r = subprocess.run([a.morph, "export", path, "42", m, glb, "--gaits"], check=True, capture_output=True, text=True)
        require("unreachable 0 " in r.stderr, f"armadillo gaits: {r.stderr}")
        names = [x["name"] for x in check(glb.read_bytes())["animations"]]
        want = ["Walk", "WalkRootMotion", "Idle", "Trot", "Bound", "WalkToTrot", "TrotToWalk", "TrotToBound", "BoundToTrot"]
        require(names == want, f"armadillo gaits: GLB clips {names}")
        if a.validator:
            r = subprocess.run(["node", "-e", VALIDATE, str(glb)], cwd=a.validator, capture_output=True, text=True)
            require(r.returncode == 0, f"armadillo gaits: glTF Validator: {r.stdout}{r.stderr}")
        print(f"  armadillo-gaits.glb: {', '.join(names)}")
    print("morph_motion OK")


if __name__ == "__main__":
    main()
