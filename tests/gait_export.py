"""Convert a contract-following native gait reply into a GLB without the native build.

`gait_reply.json` is a small hand-written reply for a two-legged rig (docs/gait.md).
The bridge is replaced by a shell script that checks the `@file --gait` call and prints it.
"""
import json
import os
from pathlib import Path
import sys
import tempfile
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent/"examples"))
import gait
from fauna_legs import _CHAINS
from fauna_mesh import Mesh, encode
from gltf_check import check
from bake import unpack

RIG = [("root", None, [0., 0., 0.]), ("body", "root", [0., .5, 0.])]
for side, tag in ((1, "R"), (-1, "L")):
    names = [f"leg{tag}_{p}" for p in ("hip", "knee", "foot")]
    RIG += list(zip(names, ["body"]+names[:-1], [[0., .5, .1*side], [.03, .26, .1*side], [0., 0., .1*side]]))
LEGS = [["legR_hip", "legR_knee", "legR_foot"], ["legL_hip", "legL_knee", "legL_foot"]]


def material(name):
    return dict(name=name, pbrMetallicRoughness=dict(baseColorFactor=[.5, .4, .3, 1.])), {}


def mesh():
    m = Mesh()
    m.ellipsoid("body", [0, .55, 0], [.15, .1, .14], "body")
    for chain in LEGS:
        p = np.array([dict((n, q) for n, _, q in RIG)[name] for name in chain])
        centers = np.vstack([np.linspace(p[i], p[i+1], 6, endpoint=i==1) for i in range(2)])
        m.tube("body", centers, .03, [{"body": .5, chain[0]: .5}]+[chain[0]]*5+[chain[1]]*6)
    return m


def main():
    reply = json.loads((HERE/"gait_reply.json").read_text())
    request = gait.rig_request(RIG, LEGS, 1000, frames=4)
    assert request["bones"][2]==dict(name="legR_hip", parent="body", positionUm=[0, 500000, 100000])
    assert request["bones"][0]["parent"]=="" and request["body"]=="root" and "head" not in request
    json.dumps(request, allow_nan=False)
    assert [chain[0] for chain in gait.deer_legs()]==["rearR_hip", "frontR_shoulder", "rearL_hip", "frontL_shoulder"]
    assert len(gait.deer_legs())==len(_CHAINS) and all(len(c)==5 for c in gait.deer_legs())

    with tempfile.TemporaryDirectory() as folder:
        bridge = Path(folder)/"bridge"
        bridge.write_text('#!/bin/sh\n[ "$2" = --gait ] && [ -f "${1#@}" ] && grep -q gravityMilliG "${1#@}"'
                          f' && exec cat "{HERE/"gait_reply.json"}"\nexit 2\n')
        os.chmod(bridge, 0o755)
        assert gait.solve(bridge, request)==reply

    clips = gait.clips(reply)
    assert [c["name"] for c in clips]==["Walk", "WalkRootMotion", "Idle"]
    walk, root = clips[0], clips[1]
    assert walk["times"][-1]==1. and np.allclose(walk["times"], [0, .25, .5, .75, 1])
    assert np.allclose(root["translations"]["root"][-1], [.4, 0, 0])
    for clip in clips:
        for q in clip["rotations"].values():
            assert np.allclose(np.linalg.norm(q, axis=1), 1, atol=1e-12)
            assert np.allclose(q[0], q[-1])
    info = gait.summary(reply)
    assert "clips" in info and all("timesUs" not in c for c in info["clips"]) and info["pattern"]=="biped-walk"

    blob, _ = encode(mesh(), RIG, clips, material, dict(lineage="fixture", gait=info))
    report = check(blob)
    assert [a["name"] for a in report["animations"]]==["Walk", "WalkRootMotion", "Idle"]
    doc, _ = unpack(blob)
    assert doc["asset"]["extras"]["genesis"]["gait"]==json.loads(json.dumps(info))
    names = [doc["nodes"][c["target"]["node"]]["name"] for c in doc["animations"][0]["channels"]]
    assert sorted(names)==sorted(["root", "legR_hip", "legR_knee", "legL_hip", "legL_knee"])
    # The single-tuple form stays a clip named Walk.
    legacy = (walk["times"], {}, walk["rotations"])
    doc, _ = unpack(encode(mesh(), RIG, legacy, material, dict(lineage="fixture"))[0])
    assert [a["name"] for a in doc["animations"]]==["Walk"] and "images" not in doc
    for bad in ({"timesUs": [0, 0]}, {"rotations": {"legR_hip": [[0, 0, 0, 900000]]*5}}):
        broken = json.loads(json.dumps(reply))
        broken["clips"][0].update(bad)
        try:
            gait.clips(broken)
        except ValueError:
            pass
        else:
            raise AssertionError(f"Accepted a bad reply {bad}")
    print("gait export OK", report)


if __name__=="__main__":
    main()
