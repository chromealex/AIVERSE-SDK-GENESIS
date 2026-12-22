"""genesis_export (examples/Export.cpp, docs/export.md): engine-ready GLB for Blender, Unity, Unreal.

usage: export_engines.py <genesis_export> <work-dir> [--blender PYTHON] [--usd PYTHON] [--validator DIR]

Exports, from morphospace/references and morphospace/forms:
  quadruped   SDF mesher, walking clips          cactus, grass   plant: tubes, static
  hexapod     blended skin, walking clips        starfish        tubes, Swim clip (non-walker)
and the plant layers of the Earth world (`world earth --plants-only`, through the plugin).
Each GLB is checked structurally (examples/gltf_check.py) and for what engines rely on:
names on the mesh, every bone and material (unique), asset.generator, scene extras,
rest pose on y = 0, metres (body size within a sane range), static plants without a skin,
the JSON sidecar matching the GLB. With --validator: Khronos glTF Validator, no errors.
With --blender (a Python that imports bpy): tests/blender_import.py imports every file,
checks armature, weights, actions, textures, ground, and round-trips them through FBX.
With --usd (a Python with usd-core): quadruped, starfish and cactus are also exported with
--usdz and --usda and checked by tests/usd_check.py (OpenUSD validators, UsdSkel skinning).
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"examples"))
from bake import unpack  # noqa: E402
from gltf_check import check  # noqa: E402

VALIDATE = r"""
const v = require('gltf-validator'), fs = require('fs');
v.validateBytes(new Uint8Array(fs.readFileSync(process.argv[1]))).then(r => {
  const i = r.issues;
  console.log(`errors ${i.numErrors} warnings ${i.numWarnings} infos ${i.numInfos}`);
  for (const m of i.messages.filter(m => m.severity <= 1).slice(0, 20)) console.log(m.code, m.pointer || '', m.message);
  process.exit(i.numErrors ? 1 : 0);
});
"""


def require(ok, message):
    if not ok:
        raise SystemExit("FAIL: " + message)


def run(*args):
    r = subprocess.run([str(a) for a in args], capture_output=True, text=True)
    require(r.returncode == 0, f"{' '.join(map(str, args))}:\n{r.stderr}")
    return r.stderr


def lowest_y(doc):
    a = doc["accessors"][doc["meshes"][0]["primitives"][0]["attributes"]["POSITION"]]
    return a["min"][1], a["max"]


def inspect(path, plant, clips=None):
    blob = path.read_bytes()
    check(blob)
    doc, _ = unpack(blob)
    meta = json.loads(Path(str(path) + ".json").read_text())
    name = meta["name"]
    require(doc["asset"].get("generator", "").startswith("AIVERSE GENESIS"), f"{path.name}: generator")
    require(doc["meshes"][0].get("name") == name and doc["scenes"][0].get("name") == name, f"{path.name}: mesh/scene name")
    extras = doc["scenes"][0].get("extras", {})
    require(extras.get("kind") == ("plant" if plant else "animal") and extras.get("mesher") == meta["mesher"], f"{path.name}: extras {extras}")
    mats = [m.get("name") for m in doc["materials"]]
    require(all(m and m.startswith(name + "_") for m in mats) and len(set(mats)) == len(mats), f"{path.name}: material names {mats}")
    low, high = lowest_y(doc)
    require(abs(low) < 1e-6, f"{path.name}: rest pose lowest y {low}, expected 0")
    require(0.002 < max(high) < 60, f"{path.name}: size {high} is not metres")
    require(meta["faces"] > 0 and meta["vertices"] > 0, f"{path.name}: sidecar")
    if plant:
        require("skins" not in doc and "animations" not in doc and meta["bones"] == 0, f"{path.name}: plant must be static")
        require(not any("JOINTS_0" in p["attributes"] for p in doc["meshes"][0]["primitives"]), f"{path.name}: plant joints")
    else:
        joints = doc["skins"][0]["joints"]
        names = [doc["nodes"][j].get("name") for j in joints]
        require(all(names) and len(set(names)) == len(names) and names[0] == "root", f"{path.name}: bone names")
        require(len(joints) == meta["bones"], f"{path.name}: sidecar bones")
        got = [a["name"] for a in doc.get("animations", [])]
        require(got == meta["clips"], f"{path.name}: clips {got} vs sidecar {meta['clips']}")
        for c in clips or []:
            require(c in got, f"{path.name}: no {c} clip in {got}")
    return doc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("export", type=Path)
    ap.add_argument("work", type=Path)
    ap.add_argument("--blender", default="")
    ap.add_argument("--usd", default="")
    ap.add_argument("--validator", type=Path)
    a = ap.parse_args()
    a.export = a.export.resolve()
    a.work.mkdir(parents=True, exist_ok=True)
    refs, forms = ROOT/"morphospace"/"references", ROOT/"morphospace"/"forms"
    cases = [
        (refs/"quadruped.json", [], False, ["Walk", "WalkRootMotion", "Idle"]),
        (refs/"hexapod.json", ["--blend"], False, ["Walk", "WalkRootMotion", "Idle"]),
        (refs/"cactus.json", [], True, []),
        (refs/"grass.json", [], True, []),
        (forms/"starfish.json", ["--tubes"], False, ["Swim"]),
    ]
    files, usd = [], []
    for vector, extra, plant, clips in cases:
        out = a.work/(vector.stem + ".glb")
        with_usd = bool(a.usd) and vector.stem in ("quadruped", "starfish", "cactus")
        run(a.export, "asset", vector, out, *extra, *(["--usdz", "--usda"] if with_usd else []))
        if with_usd:
            usd += [out.with_suffix(".usdz"), out.with_suffix(".usda")]
        doc = inspect(out, plant, clips)
        files.append(out)
        print(f"{out.name}: {len(doc['meshes'][0]['primitives'])} materials, "
              f"{len(doc.get('skins', [{}])[0].get('joints', []))} bones, "
              f"clips {[x['name'] for x in doc.get('animations', [])]}")
    world = a.work/"world-earth"
    run(a.export, "world", "earth", world, "--plants-only")
    manifest = json.loads((world/"world.json").read_text())
    require(manifest["preset"] == "earth" and len(manifest["assets"]) >= 2, f"world manifest: {manifest}")
    for entry in manifest["assets"]:
        path = world/entry["file"]
        inspect(path, entry["export"]["kind"] == "plant")
        require((world/entry["vector"]).exists(), f"world: missing {entry['vector']}")
        files.append(path)
    print(f"world earth: {len(manifest['assets'])} plant layers " + ", ".join(e["export"]["name"] for e in manifest["assets"]))
    if a.validator:
        for f in files:
            r = subprocess.run(["node", "-e", VALIDATE, str(f)], cwd=a.validator, capture_output=True, text=True)
            require(r.returncode == 0, f"{f.name}: glTF Validator: {r.stdout}{r.stderr}")
            print(f"  validator {f.name}: {r.stdout.strip().splitlines()[0]}")
    if a.usd:
        r = subprocess.run([a.usd, str(ROOT/"tests"/"usd_check.py"), *map(str, usd)], capture_output=True, text=True)
        print("\n".join(l for l in r.stdout.splitlines() if l.startswith(("{", "FAIL", "usd "))))
        require(r.returncode == 0, "USD check:\n" + r.stdout[-3000:] + r.stderr[-3000:])
    else:
        print("USD check skipped (configure with -DGENESIS_USD_PYTHON=<python with usd-core>)")
    if a.blender:
        r = subprocess.run([a.blender, str(ROOT/"tests"/"blender_import.py"), *map(str, files), "--fbx", str(a.work/"fbx")],
                           capture_output=True, text=True)
        lines = [l for l in r.stdout.splitlines() if l.startswith(("{", "FAIL", "blender "))]
        print("\n".join(lines))
        require(r.returncode == 0, "Blender import:\n" + r.stdout[-3000:] + r.stderr[-3000:])
    else:
        print("Blender check skipped (configure with -DGENESIS_BLENDER_PYTHON=<python with bpy>)")
    print("export_engines OK")


if __name__ == "__main__":
    main()
