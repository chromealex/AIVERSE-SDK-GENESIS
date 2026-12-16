"""Demo scene baker check: genesis_bake meshes a planet plan into a skinned, walking GLB.

usage: scene_bake.py <genesis_bake> <vector.json> <out-dir>

The vector is the Earth predator plan the scene bakes (written by the scene_0 check). The GLB must
parse, carry one skin, the Walk / WalkRootMotion / Idle clips and what the scene picks from by
behaviour (src/Animate.h: faster gaits and their transitions, Jump/Climb/Dig/Paddle, Fear/Threat/
Curious), and the sidecar must name four walking legs whose first joints are skin joints, with a
stride and speed from the gait solver and the gait ladder.
"""
import json
import math
from pathlib import Path
import os
import struct
import subprocess
import sys
import time


def wide_walk(baker, out, slug, g, legs):
    """The two exact line-1 vectors seen in the six-planet capture."""
    from morph_export import clip_poses, unpack
    source = Path(__file__).with_name("gait_" + slug + ".vector.json")
    target = Path(out) / (slug + ".glb")
    subprocess.run([baker, source, target, "--seed", "8", "--gravity", str(g), "--faces"], check=True)
    doc, data = unpack(target.read_bytes())
    meta = json.loads(target.with_suffix(".glb.json").read_bytes())
    assert len(meta["legNodes"]) == legs
    tips = []
    for root in meta["legNodes"]:
        n = root
        while doc["nodes"][n].get("children"):
            n, = doc["nodes"][n]["children"]
        tips.append(n)
    assert len(set(tips)) == legs
    height = meta["hip"]
    assert meta["stride"] > 1.3 * height and meta["cycle"] > .19
    assert len(meta["gaits"]) >= 2
    for gait in meta["gaits"]:
        poses = list(clip_poses(doc, data, gait["name"]))
        stride = gait["speed"] * poses[-1][0]
        if gait["name"] == "Walk":
            assert abs(stride - meta["stride"]) < 1e-5
        assert stride > height, (slug, gait, stride)
        reaches, lifts, support = [], [], []
        for tip in tips:
            feet = [w[tip][1] for _, w in poses]
            # Native +Z is forward. Measure every foot, not just the head or tail.
            reaches.append(max(p[2] for p in feet) - min(p[2] for p in feet))
            lifts.append(max(p[1] for p in feet) - min(p[1] for p in feet))
            world = [(p[0], p[1], p[2] + t*gait["speed"]) for (t, _), p in zip(poses, feet)]
            support.append(sum(math.dist(a, b) < 1e-4 for a, b in zip(world, world[1:])))
        print(f"{slug} {gait['name']} stride {stride:.3f} m, min travel {min(reaches):.3f}, "
              f"min lift {min(lifts):.3f}, min planted intervals {min(support)}")
        assert min(reaches) > .35 * height and min(lifts) > .07 * height
        # The shortest stance belongs to a galloping foot. The walk must
        # keep at least half the cycle stationary on the moving floor.
        assert min(support) >= (len(poses)-1) * (.5 if gait["name"] == "Walk" else .18)


def grazer_detail(baker, out):
    """Earth founder 1, same seed and gait on the original and close-up skins."""
    from morph_export import clip_poses, unpack
    from gltf_check import check

    def bake(slug, detail):
        source = Path(__file__).with_name("gait_" + slug + ".vector.json")
        target = Path(out) / f"{slug}-profile-{int(detail)}.glb"
        args = [baker, source, target, "--seed", "8", "--gravity", ".994", "--faces"]
        subprocess.run(args + (["--grazer-detail"] if detail else []), check=True)
        return target.read_bytes(), json.loads(target.with_suffix(".glb.json").read_bytes())

    plain, base = bake("earth", False)
    close, high = bake("earth", True)
    assert 2*base["faces"] < high["faces"] < 90000 and not high["missing"]
    for field in ("gaits", "stride", "speed", "cycle", "hip", "pattern"):
        assert high[field] == base[field], field
    def clips(blob):
        return [(a["name"], a["seconds"]) for a in check(blob)["animations"]]
    assert clips(plain) == clips(close)
    assert close == bake("earth", True)[0], "non-deterministic detail"
    assert bake("dense", False)[0] == bake("dense", True)[0], "six-legged fallback"

    def feet(blob, meta):
        doc, data = unpack(blob)
        tips = []
        for n in meta["legNodes"]:
            while doc["nodes"][n].get("children"):
                n, = doc["nodes"][n]["children"]
            tips.append(n)
        assert len(set(tips)) == 4
        poses = {}
        for gait in meta["gaits"]:
            for time, world in clip_poses(doc, data, gait["name"]):
                for leg, tip in enumerate(tips):
                    poses[gait["name"], time, leg] = world[tip][1]
        return poses

    before, after = feet(plain, base), feet(close, high)
    assert before.keys() == after.keys()
    drift = max(math.dist(v, after[k]) for k, v in before.items())
    print(f'Earth close-up {base["faces"]} -> {high["faces"]} triangles, '
          f'{len(plain)} -> {len(close)} bytes, max toe displacement over {len(before)} samples {drift:.8f} m')
    assert drift <= 1e-5


def main():
    baker, vector, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    glb = os.path.join(out, "predator.glb")
    for path in (glb, glb + ".json"):
        if os.path.exists(path):
            os.remove(path)
    wide_walk(baker, out, "sun", .9, 4)
    wide_walk(baker, out, "dense", 3, 6)
    grazer_detail(baker, out)
    t0 = time.time()
    subprocess.run([baker, vector, glb, "--gravity", "1"], check=True)
    seconds = time.time() - t0
    data = open(glb, "rb").read()
    magic, version, length = struct.unpack_from("<III", data, 0)
    assert magic == 0x46546C67 and version == 2 and length == len(data), "not a GLB"
    chunk, kind = struct.unpack_from("<II", data, 12)
    assert kind == 0x4E4F534A, "first chunk is not JSON"
    doc = json.loads(data[20:20 + chunk])
    assert len(doc["skins"]) == 1
    joints = set(doc["skins"][0]["joints"])
    clips = [a["name"] for a in doc.get("animations", [])]
    assert clips[:3] == ["Walk", "WalkRootMotion", "Idle"], clips
    for want in ("Jump", "Climb", "Dig", "Paddle", "Fear", "Threat", "Curious"):
        assert want in clips, (want, clips)
    meta = json.load(open(glb + ".json"))
    assert meta["version"] == "genesis-bake/5"
    ladder = [g["name"] for g in meta["gaits"]]
    assert ladder[0] == "Walk" and len(ladder) >= 2, ladder
    for a, b in zip(ladder, ladder[1:]):
        assert a + "To" + b in clips and b + "To" + a in clips, (a, b, clips)
    assert all(x["speed"] < y["speed"] for x, y in zip(meta["gaits"], meta["gaits"][1:])), meta["gaits"]
    assert meta["walking"] and meta["pattern"], meta
    assert len(meta["legNodes"]) == 4 and all(n in joints for n in meta["legNodes"]), meta["legNodes"]
    assert meta["stride"] > 0.3 and meta["speed"] > 0.3 and meta["hip"] > meta["ground"], meta
    assert meta["faces"] > 2000, meta
    assert not os.path.exists(glb + ".rung"), "progress file left behind"
    print("scene_bake ok: %d faces, %s, stride %.2f m, speed %.2f m/s, %.1f s"
          % (meta["faces"], meta["pattern"], meta["stride"], meta["speed"], seconds))


if __name__ == "__main__":
    main()
