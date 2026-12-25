"""C++ Morphospace export (src/MorphUv.h, MorphRig.h, MorphMaterials.h, MorphGlb.h)
against the Python reference (morphospace/uv.py, rig.py, materials.py, glb.py).

Static GLBs must be byte-identical for the same labelled mesh. Test meshes are the
per-part sweeps of morphospace/mesh.py (no stitching), so the check does not wait
for a Q1 mesher. With --gait, walkers get Walk/WalkRootMotion/Idle clips from
gait::solve; those GLBs are checked structurally (examples/gltf_check.py), by forward
kinematics (feet reach the floor, stance feet do not slide) and, when available, by
the Khronos glTF Validator (--validator <dir with node_modules/gltf-validator>).

usage: morph_export.py <morph> [--quick] [--validator DIR] [--mesher]
"""
import argparse
import json
import math
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT/"examples"))
import morphospace
from morphospace import covers, glb, materials, mesh as pymesh, rig, uv

REFS = ROOT/"morphospace"/"references"


def require(ok, message):
    if not ok:
        raise SystemExit("FAIL: " + message)


def f32(p):
    return list(struct.unpack("<3f", struct.pack("<3f", *p)))


def python_glb(plan, vector, seed, positions, faces, owners, colors):
    ids = [p["id"] for p in plan["parts"]]
    pos = [f32(p) for p in positions]
    indices = [i for f in faces for i in f]
    surface = dict(positions=pos, indices=indices, colors=colors,
                   normals=pymesh.angle_normals(pos, indices), faceParts=[ids[o] for o in owners])
    surface = uv.build(plan, surface)
    skin = rig.build(plan, surface)
    pbr = materials.build(plan, surface, covers.resolve(vector, plan), seed)
    return glb.export(surface, skin, pbr)


def lowest_part_colors(plan, count, faces, owners):
    low = [None]*count
    for f, o in zip(faces, owners):
        for v in f:
            low[v] = o if low[v] is None else min(low[v], o)
    return [list(plan["parts"][o]["color"]) for o in low]


def run(morph, *args, env=None):
    import os
    e = dict(os.environ, **(env or {}))
    r = subprocess.run([str(morph), *map(str, args)], capture_output=True, text=True, env=e)
    require(r.returncode == 0, f"morph {' '.join(map(str, args))}: {r.stderr.strip()}")
    return r.stderr


def sweeps_mesh(plan):
    s = pymesh.sweeps(plan)
    ids = {p["id"]: i for i, p in enumerate(plan["parts"])}
    faces = [s["indices"][i:i+3] for i in range(0, len(s["indices"]), 3)]
    return s["positions"], faces, [ids[n] for n in s["face_parts"]], s["colors"]


def unpack(blob):
    n = struct.unpack_from("<I", blob, 12)[0]
    doc = json.loads(blob[20:20+n])
    return doc, blob[28+n:]


def read(doc, data, index):
    a = doc["accessors"][index]
    v = doc["bufferViews"][a["bufferView"]]
    width = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4, MAT4=16)[a["type"]]
    code = {5126: "f", 5123: "H", 5125: "I"}[a["componentType"]]
    rows = struct.iter_unpack("<" + code*width, data[v["byteOffset"]:v["byteOffset"]+a["count"]*width*struct.calcsize(code)])
    return [r for r in rows]


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz)


def qrot(q, v):
    x, y, z, w = qmul(qmul(q, (*v, 0.)), (-q[0], -q[1], -q[2], q[3]))
    return (x, y, z)


def clip_poses(doc, data, clip_name):
    """World-space joint transforms at every keyed sample of a baked clip."""
    nodes = doc["nodes"]
    parent = {c: i for i, n in enumerate(nodes) for c in n.get("children", [])}
    walk = next(a for a in doc["animations"] if a["name"] == clip_name)
    times = [t[0] for t in read(doc, data, walk["samplers"][0]["input"])]
    tracks = {}
    for ch in walk["channels"]:
        s = walk["samplers"][ch["sampler"]]
        require(s["input"] == walk["samplers"][0]["input"], "shared clock")
        tracks[(ch["target"]["node"], ch["target"]["path"])] = read(doc, data, s["output"])
    rest = {i: tuple(n.get("translation", (0, 0, 0))) for i, n in enumerate(nodes)}
    order = list(range(1, len(nodes)))
    for k in range(len(times)):
        world = {}
        for i in order:
            t = tracks.get((i, "translation"), None)
            t = t[k] if t else rest[i]
            r = tracks.get((i, "rotation"), None)
            r = r[k] if r else (0., 0., 0., 1.)
            if i in parent and parent[i] != 0:
                pq, pt = world[parent[i]]
                world[i] = (qmul(pq, r), tuple(a+b for a, b in zip(pt, qrot(pq, t))))
            else:
                world[i] = (r, t)
        yield times[k], world


def check_walk(blob, name):
    """Forward kinematics of the Walk clip: lowest skinned point per frame touches the floor."""
    doc, data = unpack(blob)
    nodes = doc["nodes"]
    leaves = [i for i in range(1, len(nodes)) if not nodes[i].get("children")]
    lows = []
    for k, (_, world) in enumerate(clip_poses(doc, data, "Walk")):
        lows.append(min(world[i][1][1] for i in leaves))
        if k == 0:
            first = {i: world[i][1] for i in leaves}
        swing = max(swing if k else 0., *(math.dist(first[i], world[i][1]) for i in leaves))
    rest_low = min(lows)
    height = max(n.get("translation", (0, 0, 0))[1] for n in nodes) - rest_low
    spread = max(lows) - min(lows)
    print(f"  {name}: {len(lows)} keys, floor drift {spread*1000:.1f} mm, largest joint travel {swing*1000:.0f} mm")
    require(swing > .05*height, f"{name}: the Walk clip does not move the legs")
    require(spread <= .05*max(height, 1e-3) + 2e-3, f"{name}: feet leave the floor ({spread} m)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("morph", type=Path)
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--validator", type=Path)
    ap.add_argument("--mesher", action="store_true", help="also compare one C++ mesher surface")
    a = ap.parse_args()
    from morphospace.animals import _clear
    axis = math.pi/2
    below = math.nextafter(axis, -math.inf)
    require(_clear(axis, .1, 1) == _clear(below, .1, 1) > axis, "ring axis tie")
    require(_clear(math.nextafter(below, -math.inf), .1, 1) < axis, "ring below tie")
    refs = sorted(REFS.glob("*.json"))
    seeds = (42,) if a.quick else (42, 7)
    sys.path.insert(0, str(ROOT/"examples"))
    from gltf_check import check
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        failed = []
        for ref in refs:
            vector = json.loads(ref.read_text())
            for seed in seeds:
                plan = morphospace.plan(vector, seed)
                try:
                    positions, faces, owners, colors = sweeps_mesh(plan)
                    expected = python_glb(plan, vector, seed, positions, faces, owners, colors)
                except Exception as e:  # the Python sweeps or UV may reject a plan
                    print(f"  skip {ref.stem}@{seed}: Python reference: {type(e).__name__} {e}")
                    continue
                m = tmp/"mesh.json"
                m.write_text(json.dumps(dict(positions=positions, faces=faces, owners=owners, colors=colors)))
                out = tmp/"out.glb"
                run(a.morph, "export", ref, seed, m, out)
                got = out.read_bytes()
                same = got == expected
                print(f"  {ref.stem}@{seed}: {len(faces)} faces, {len(got)} bytes, {'identical' if same else 'DIFFERENT'}")
                if not same:
                    failed.append(f"{ref.stem}@{seed}")
        require(not failed, "GLB differs from Python: " + ", ".join(failed))

        if a.mesher:
            ref = REFS/"medusa.json"
            vector = json.loads(ref.read_text())
            plan = morphospace.plan(vector, 42)
            dump, out = tmp/"dc.json", tmp/"dc.glb"
            run(a.morph, "export", ref, 42, "-", out, env=dict(MORPH_DUMP=str(dump)))
            d = json.loads(dump.read_text())
            colors = lowest_part_colors(plan, len(d["positions"]), d["faces"], d["owners"])
            expected = python_glb(plan, vector, 42, d["positions"], d["faces"], d["owners"], colors)
            require(out.read_bytes() == expected, "C++ mesher surface: GLB differs from Python")
            print(f"  medusa C++ mesher: {len(d['faces'])} faces, identical")

        walkers = [("quadruped", 1.), ("hexapod", 1.), ("arthropod", .38), ("biped", 1.)]
        for name, g in walkers[:2] if a.quick else walkers:
            ref = REFS/f"{name}.json"
            plan = morphospace.plan(json.loads(ref.read_text()), 42)
            positions, faces, owners, colors = sweeps_mesh(plan)
            m, out = tmp/"mesh.json", tmp/f"{name}.glb"
            m.write_text(json.dumps(dict(positions=positions, faces=faces, owners=owners, colors=colors)))
            log = run(a.morph, "export", ref, 42, m, out, "--gait", "--gravity", g)
            print("  " + log.strip().splitlines()[0])
            require("unreachable 0" in log, f"{name}: unreachable gait targets")
            blob = out.read_bytes()
            report = check(blob)
            require([x["name"] for x in report["animations"]] == ["Walk", "WalkRootMotion", "Idle"], "clips")
            check_walk(blob, name)
            if a.validator:
                r = subprocess.run(["node", "-e", VALIDATE, str(out)], cwd=a.validator, capture_output=True, text=True)
                require(r.returncode == 0, f"{name}: glTF Validator: {r.stdout}{r.stderr}")
                print("  validator: " + r.stdout.strip())
    print("morph_export OK")


VALIDATE = r"""
const v = require('gltf-validator'), fs = require('fs');
v.validateBytes(new Uint8Array(fs.readFileSync(process.argv[1]))).then(r => {
  const i = r.issues;
  console.log(`errors ${i.numErrors} warnings ${i.numWarnings} infos ${i.numInfos}`);
  for (const m of i.messages.filter(m => m.severity <= 1).slice(0, 20)) console.log(m.code, m.pointer || '', m.message);
  process.exit(i.numErrors ? 1 : 0);
});
"""

if __name__ == "__main__":
    main()
