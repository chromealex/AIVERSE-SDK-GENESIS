"""Demo scene baker check: genesis_bake meshes a planet plan into a skinned, walking GLB.

usage: scene_bake.py <genesis_bake> <vector.json> <out-dir>

The vector is the Earth predator plan the scene bakes (written by the scene_0 check). The GLB must
parse, carry one skin, the Walk / WalkRootMotion / Idle clips and what the scene picks from by
behaviour (src/Animate.h: faster gaits and their transitions, Jump/Climb/Dig/Paddle, Fear/Threat/
Curious), and the sidecar must name four walking legs whose first joints are skin joints, with a
stride and speed from the gait solver and the gait ladder.
"""
import json
import os
import struct
import subprocess
import sys
import time


def main():
    baker, vector, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    glb = os.path.join(out, "predator.glb")
    for path in (glb, glb + ".json"):
        if os.path.exists(path):
            os.remove(path)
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
    assert meta["version"] == "genesis-bake/3"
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
