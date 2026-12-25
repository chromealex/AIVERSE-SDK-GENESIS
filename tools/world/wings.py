#!/usr/bin/env python3
"""Gives the birds of tools/blender/herd_birds.py the clips Fly and Glide the world viewer asks for.

    python3 tools/world/wings.py OUT kite.glb vulture.glb ...

The poses are those of examples/herds.py, written as turns and shifts of the bones; the rest of the file stays as it is. Then
tools/world/herd.mjs makes the far copies as for the other animals."""
import argparse
import json
import math
import shutil
import struct
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "examples"))
from herds import Body, Glb  # noqa: E402


def quaternion(m):
    """x, y, z, w of a turn."""
    k = np.array([[m[0, 0] - m[1, 1] - m[2, 2], 0, 0, 0], [m[0, 1] + m[1, 0], m[1, 1] - m[0, 0] - m[2, 2], 0, 0],
                  [m[0, 2] + m[2, 0], m[1, 2] + m[2, 1], m[2, 2] - m[0, 0] - m[1, 1], 0], [m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1], m[0, 0] + m[1, 1] + m[2, 2]]]) / 3
    return np.linalg.eigh(k)[1][:, -1]


def wings(src, out):
    g = Glb(src)
    facts = json.loads(src.with_suffix(".json").read_text(encoding="utf-8"))
    b = Body(g)
    b.span = facts["wide"] / 2
    poses = b.flight()
    chain = {}

    def rest(i):
        if i not in chain:
            chain[i] = g.local(i) if g.parent.get(i) is None else rest(g.parent[i]) @ g.local(i)
        return chain[i]

    data = bytearray(g.b)

    def put(a, kind):
        a = np.ascontiguousarray(a, "<f4")
        data.extend(b"\0" * (-len(data) % 4))
        g.j["bufferViews"].append({"buffer": 0, "byteOffset": len(data), "byteLength": a.nbytes})
        data.extend(a.tobytes())
        x = {"bufferView": len(g.j["bufferViews"]) - 1, "componentType": 5126, "count": len(a), "type": kind}
        if kind == "SCALAR":
            x.update(min=[float(a.min())], max=[float(a.max())])
        g.j["accessors"].append(x)
        return len(g.j["accessors"]) - 1

    beat = .28 * math.sqrt(facts["kg"] / .8) ** .67            # larger birds beat slower
    g.j["animations"] = [a for a in g.j["animations"] if a["name"] not in ("Fly", "Glide")]
    for name, clip, seconds in (("Fly", "flap", beat), ("Glide", "soar", 4.)):
        frames = np.array(poses[clip] + poses[clip][:1])       # the last pose is the first: the clip goes round
        time = put(np.linspace(0, seconds, len(frames)), "SCALAR")
        samplers, channels = [], []
        for k, i in enumerate(g.joints):
            up = g.parent.get(i)
            own = [np.linalg.inv(f[g.joints.index(up)] if up in g.joints else np.eye(4) if up is None else rest(up)) @ f[k] for f in frames]
            turns, last = [], None
            for m in own:
                q = quaternion(m[:3, :3] / np.linalg.norm(m[:3, :3], axis=0))
                last = -q if last is not None and np.dot(q, last) < 0 else q
                turns.append(last)
            for path, values, kind in (("rotation", turns, "VEC4"), ("translation", [m[:3, 3] for m in own], "VEC3")):
                samplers.append({"input": time, "output": put(values, kind), "interpolation": "LINEAR"})
                channels.append({"sampler": len(samplers) - 1, "target": {"node": i, "path": path}})
        g.j["animations"].append({"name": name, "samplers": samplers, "channels": channels})
    data.extend(b"\0" * (-len(data) % 4))
    g.j["buffers"] = [{"byteLength": len(data)}]
    text = json.dumps(g.j, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    to = out / src.name
    to.write_bytes(struct.pack("<4sIII4s", b"glTF", 2, 28 + len(text) + len(data), len(text), b"JSON") + text + struct.pack("<I4s", len(data), b"BIN\0") + data)
    shutil.copy(src.with_suffix(".json"), to.with_suffix(".json"))
    # What was written, read again, gives the poses that were meant.
    again = Glb(to)
    worst = max(np.abs(again.clip(n, len(poses[c]))[0] - np.array(poses[c])).max() for n, c in (("Fly", "flap"), ("Glide", "soar")))
    print(f"{src.name}: a beat of {beat:.2f} s, off by {worst * 1000:.2f} mm")
    if worst > .002:
        raise SystemExit("the clips differ from the poses")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("birds", nargs="+", type=Path)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    for f in a.birds:
        wings(f, a.out)
