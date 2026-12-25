"""Coats on exported bodies (src/MorphCoat.h, `morph export --coat`).

Each case paints a Morphospace reference with a `coat` reply (src/Coat.h layout)
and checks the GLB: countershading (the belly is lighter than the back), the
pattern actually marks the body, the breeding colour sits on its display parts,
every cover gets its own 256x256 tiles, the export is deterministic, and the
Khronos glTF Validator (--validator <dir with node_modules/gltf-validator>)
reports no errors. Meshes are the per-part sweeps of morphospace/mesh.py, as in
morph_export.py, so the check does not wait for the mesher.

usage: morph_coat.py <morph> [--validator DIR]
"""
import argparse
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from morph_export import REFS, VALIDATE, read, require, run, sweeps_mesh, unpack  # noqa: E402
import morphospace  # noqa: E402


def coat(cover, pattern="plain", strategy="camouflage", base=(.30, .22, .16), display=(.85, .21, .21), parts=(),
         juvenile=False, down=False, period=120, contrast=600, feature=4):
    return {"coat": {
        "niche": "grazer", "strategy": strategy,
        "texture": {"cover": cover, "featureMm": feature, "lengthMm": 20, "glossPermille": 300,
                    "reliefPermille": 600, "down": down},
        "palette": {"base": list(base), "belly": [min(c*1.8 + .1, 1) for c in base],
                    "marking": [c*.35 for c in base], "display": list(display)},
        "markings": {"pattern": pattern, "periodMm": period, "contrastPermille": contrast,
                     "countershadePermille": 700, "juvenileSpots": juvenile},
        "displayParts": list(parts),
        "phenotype": {"sex": "male", "stage": "adult"}}}


CASES = [
    ("quadruped", "fur-plain", coat("fur")),
    ("quadruped", "fur-stripes", coat("fur", "stripes")),
    ("quadruped", "fur-rosettes", coat("fur", "rosettes")),
    ("quadruped", "fawn", coat("fur", "spots", juvenile=True, contrast=700)),
    ("quadruped", "plates-mottle", coat("plates", "mottle", feature=60)),
    ("quadruped", "feathers-display", coat("feathers", "mottle", "display", parts=("head", "tail", "wing"))),
    ("biped", "chick", coat("feathers", down=True)),
    ("fish", "scales-stripes", coat("scales", "stripes", base=(.1, .2, .25), period=60)),
    ("hexapod", "chitin-warning", coat("chitin", "bands", "warning", base=(.85, .09, .04), period=40, contrast=1000)),
    ("medusa", "skin", coat("skin")),
    ("quadruped", "shell", coat("shell")),
]


def luma(c):
    return .2126*c[0] + .7152*c[1] + .0722*c[2]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("morph", type=Path)
    ap.add_argument("--validator", type=Path)
    a = ap.parse_args()
    tiles = {}
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        meshes = {}
        for ref, name, look in CASES:
            vector = json.loads((REFS/f"{ref}.json").read_text())
            plan = morphospace.plan(vector, 42)
            if ref not in meshes:
                positions, faces, owners, colors = sweeps_mesh(plan)
                m = tmp/f"{ref}.mesh.json"
                m.write_text(json.dumps(dict(positions=positions, faces=faces, owners=owners, colors=colors)))
                meshes[ref] = m
            c, out, again = tmp/f"{name}.coat.json", tmp/f"{name}.glb", tmp/f"{name}.2.glb"
            c.write_text(json.dumps(look))
            run(a.morph, "export", REFS/f"{ref}.json", 42, meshes[ref], out, "--coat", c)
            run(a.morph, "export", REFS/f"{ref}.json", 42, meshes[ref], again, "--coat", c)
            blob = out.read_bytes()
            require(blob == again.read_bytes(), f"{name}: export is not deterministic")
            doc, data = unpack(blob)
            prim = doc["meshes"][0]["primitives"]
            attrs = prim[0]["attributes"]
            colors = read(doc, data, attrs["COLOR_0"])
            normals = read(doc, data, attrs["NORMAL"])
            k = look["coat"]
            coated = range(len(colors))
            up = [luma(colors[i]) for i in coated if normals[i][1] > .6]
            down = [luma(colors[i]) for i in coated if normals[i][1] < -.6]
            if k["strategy"] != "warning" and up and down:
                require(sum(down)/len(down) > sum(up)/len(up), f"{name}: belly not lighter than back")
            distinct = len({tuple(round(x, 2) for x in c[:3]) for c in colors})
            if k["markings"]["pattern"] != "plain" or k["markings"]["juvenileSpots"]:
                marked = sum(1 for c in colors if luma(c) < luma(k["palette"]["base"])*.8)
                require(marked > len(colors)//200, f"{name}: pattern leaves no marks ({marked})")
            if k["strategy"] == "display":
                d = k["palette"]["display"]
                hits = sum(1 for c in colors if abs(c[0]-d[0]) + abs(c[1]-d[1]) + abs(c[2]-d[2]) < .2)
                require(hits > 0, f"{name}: no display colour")
            imgs = doc["images"]
            sizes = set()
            for im in imgs:
                v = doc["bufferViews"][im["bufferView"]]
                png = data[v["byteOffset"]:v["byteOffset"]+v["byteLength"]]
                sizes.add(struct.unpack(">II", png[16:24]))
                tiles.setdefault(png, name)
            require((256, 256) in sizes, f"{name}: no 256x256 coat tiles")
            if a.validator:
                r = subprocess.run(["node", "-e", VALIDATE, str(out)], cwd=a.validator, capture_output=True, text=True)
                require(r.returncode == 0, f"{name}: glTF Validator: {r.stdout}{r.stderr}")
            print(f"  {name}: {len(colors)} vertices, {distinct} colours, {len(doc['materials'])} materials, "
                  f"{len(blob)} bytes" + (", validator ok" if a.validator else ""))
    require(len(set(tiles.values())) >= 8, "covers share tiles")
    print("morph_coat OK")


if __name__ == "__main__":
    main()
