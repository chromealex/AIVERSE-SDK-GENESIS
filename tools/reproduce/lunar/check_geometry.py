"""Exercise orientation and exported-file failure modes with no network or renderer."""
import argparse
from pathlib import Path

import numpy as np

from geometry import pack, reference, require, unpack, verify


def check_frames():
    u = np.array([.50, .75, .50])
    v = np.array([.50, .50, .0])
    normals, east = reference(u, v, True)
    require(np.allclose(normals, [[1, 0, 0], [0, 0, -1], [0, 1, 0]]), "global axes")
    require(np.allclose(east[0], [0, 0, -1]), "global east")
    p, e = reference(u, v, False)
    require(np.allclose(p[0], [0, 1, 0]) and np.allclose(e[0], [1, 0, 0]), "local axes")
    require(p[1, 0] > 0 and p[2, 2] < 0, "east and north on the patch")


def regressions(directory):
    check_frames()
    for globe in (True, False):
        name = "moon.glb" if globe else "copernicus.glb"
        blob = (directory / name).read_bytes()
        verify(blob, globe)
        doc, binary = unpack(blob)
        prim = doc["meshes"][0]["primitives"][0]

        def read(index, dtype, width):
            a = doc["accessors"][index]
            view = doc["bufferViews"][a["bufferView"]]
            return np.frombuffer(binary, dtype, a["count"]*(1 if a["type"] == "SCALAR" else width),
                                 view["byteOffset"]).reshape(-1, width)

        def reject(label):
            try:
                verify(pack(doc, binary), globe)
            except ValueError:
                return
            raise AssertionError("accepted " + label)

        indices = read(prim["indices"], "<u4", 3)
        indices[0] = indices[0, ::-1].copy()
        reject("reversed face")
        indices[0] = indices[0, ::-1].copy()
        normal = read(prim["attributes"]["TANGENT"], "<f4", 4)
        normal[0, 3] = -1.
        reject("inverted tangent basis")
        normal[0, 3] = 1.
        uv = read(prim["attributes"]["TEXCOORD_0"], "<f4", 2)
        uv[:, 1] = 1-uv[:, 1]
        reject("flipped latitude")
        print(name, "axes, topology and material checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    regressions(parser.parse_args().out)
