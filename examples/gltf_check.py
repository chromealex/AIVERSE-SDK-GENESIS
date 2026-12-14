"""Structural checks of a skinned, animated GENESIS GLB (stdlib and numpy only).

Checks accessor bounds and counts, unit rotation keys, strictly increasing key times,
normalised skin weights, valid skin joints and that every animation target exists.
Returns a short report and raises ValueError on the first failure.
"""
import argparse
from pathlib import Path
import numpy as np
from bake import require, unpack

_TYPES = {5120: "i1", 5121: "u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}
_WIDTH = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4, MAT4=16)


def check(blob):
    doc, data = unpack(bytes(blob))
    require(doc["asset"]["version"]=="2.0", "Expected glTF 2.0")
    nodes = doc["nodes"]

    def read(index):
        a = doc["accessors"][index]
        view = doc["bufferViews"][a["bufferView"]]
        dtype = np.dtype(_TYPES[a["componentType"]])
        width = _WIDTH[a["type"]]
        start = view.get("byteOffset", 0)+a.get("byteOffset", 0)
        require("byteStride" not in view and start+a["count"]*width*dtype.itemsize
                <= view.get("byteOffset", 0)+view["byteLength"] <= len(data), f"Accessor {index} out of range")
        out = np.frombuffer(data, dtype=dtype, count=a["count"]*width, offset=start).reshape(a["count"], width)
        require(np.isfinite(out).all(), f"Accessor {index} is not finite")
        if "min" in a:
            require(np.allclose(out.min(axis=0), a["min"]) and np.allclose(out.max(axis=0), a["max"]),
                    f"Accessor {index} bounds")
        return out

    children = [c for n in nodes for c in n.get("children", [])]
    require(len(children)==len(set(children)) and all(0<=c<len(nodes) for c in children), "Bad node tree")
    report = dict(nodes=len(nodes), vertices=0, animations=[])
    for skin in doc.get("skins", []):
        joints = skin["joints"]
        require(joints and len(set(joints))==len(joints) and all(0<=j<len(nodes) for j in joints),
                "Bad skin joints")
        require(len(read(skin["inverseBindMatrices"]))==len(joints), "Inverse bind count")
    for node in nodes:
        if "mesh" not in node:
            continue
        count = len(doc["skins"][node["skin"]]["joints"]) if "skin" in node else 0
        for primitive in doc["meshes"][node["mesh"]]["primitives"]:
            fields = {k: read(i) for k, i in primitive["attributes"].items()}
            n = len(fields["POSITION"])
            require(all(len(v)==n for v in fields.values()), "Attribute counts differ")
            require(read(primitive["indices"]).max()<n, "Index out of range")
            if "NORMAL" in fields:
                require(np.allclose(np.linalg.norm(fields["NORMAL"], axis=1), 1, atol=1e-4), "Normals not unit")
            if "JOINTS_0" in fields:
                require(count and fields["JOINTS_0"].max()<count, "Skin joint index out of range")
                w = fields["WEIGHTS_0"]
                require((w>=0).all() and np.allclose(w.sum(axis=1), 1, atol=1e-5), "Weights do not sum to 1")
            report["vertices"] += n
    for anim in doc.get("animations", []):
        require(anim["channels"], f'Empty animation {anim.get("name")}')
        duration = 0.
        for channel in anim["channels"]:
            target = channel["target"]
            require(0<=target["node"]<len(nodes), f'Animation {anim["name"]} targets a missing node')
            sampler = anim["samplers"][channel["sampler"]]
            t = read(sampler["input"])[:, 0]
            v = read(sampler["output"])
            require(len(t)>=2 and t[0]>=0 and np.all(np.diff(t)>0), f'Times of {anim["name"]} not increasing')
            require(len(v)==len(t), f'Key count of {anim["name"]} differs from its times')
            require(v.shape[1]=={"translation": 3, "rotation": 4, "scale": 3}[target["path"]], "Key width")
            if target["path"]=="rotation":
                require(np.allclose(np.linalg.norm(v, axis=1), 1, atol=1e-5), f'Rotations of {anim["name"]} not unit')
            duration = max(duration, float(t[-1]))
        report["animations"].append(dict(name=anim["name"], channels=len(anim["channels"]),
                                         seconds=round(duration, 4)))
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", type=Path, nargs="+")
    for path in parser.parse_args().files:
        print(path.name, check(path.read_bytes()))


if __name__=="__main__":
    main()
