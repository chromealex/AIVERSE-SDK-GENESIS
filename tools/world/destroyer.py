#!/usr/bin/env python3
"""Packs the light form of the star destroyer into examples/world/destroyer.bin, which examples/world/Destroyer.h reads.

  python tools/world/destroyer.py DIR      DIR holds form.bin and form.json, written by the Blender script of the model (docs/film-planets.md)

Little endian. Metres in the axes of the model: bow +X, port +Y, up +Z.
  u32      "SHP1", vertices, indices, facets, turrets, guns; first index and count of hull, super, bridge, bays, frames, turret, gun
  4 float  each turret and gun: place, which axes are mirrored (1 x, 2 y, 4 z)
  62 float each flat facet that carries blocks: middle, two axes, normal, 1 machinery or 0 armour, corners, 24 corners of two coordinates
  20 byte  each vertex: place, 3 float; normal*127+128, 3 byte, 1 on a round thing; facet, 2 byte, material, 0
  u32      indices
"""
import json, math, struct, sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
PARTS = ("hull", "super", "bridge", "bays", "frames", "turret", "gun")


def pack(source):
    d = json.loads((source / "form.json").read_text(encoding="utf8"))
    raw, n = (source / "form.bin").read_bytes(), d["vertices"]
    v = np.frombuffer(raw, np.dtype([("p", "<3f4"), ("n", "4i1"), ("f", "<u2"), ("m", "u1"), ("c", "u1")]), n)
    index = np.frombuffer(raw, "<u4", d["indices"], n * 20)
    assert index.max() < n and len(raw) == n * 20 + len(index) * 4
    head = [n, len(index), len(d["facets"]), len(d["turrets"]), len(d["guns"])]
    out = [b"SHP1", struct.pack("<5I", *head)] + [struct.pack("<2I", d["parts"][k]["first"], d["parts"][k]["count"]) for k in PARTS]
    out += [struct.pack("<4f", x, y, z, 3 if abs(turn) > 1 else 0) for x, y, z, turn in d["turrets"]]      # half a turn mirrors both
    out += [struct.pack("<4f", x, y, z, (2 if sy < 0 else 0) + (4 if sz < 0 else 0)) for x, y, z, sy, sz in d["guns"]]
    for f in d["facets"]:
        poly = f["poly"]
        assert len(poly) <= 24
        out.append(struct.pack("<62f", *f["o"], *f["u"], *f["v"], *f["n"], f["m"], len(poly), *[c for p in poly for c in p], *[0.0] * (48 - 2 * len(poly))))
    q = np.zeros(n, np.dtype([("p", "<3f4"), ("n", "3u1"), ("c", "u1"), ("f", "<u2"), ("m", "u1"), ("z", "u1")]))
    q["p"], q["n"], q["c"], q["f"], q["m"] = v["p"], v["n"][:, :3].astype(int) + 128, v["c"], v["f"], v["m"]
    return b"".join(out + [q.tobytes(), index.tobytes()])


if __name__ == "__main__":
    data = pack(Path(sys.argv[1]))
    (ROOT / "examples/world/destroyer.bin").write_bytes(data)
    print("destroyer.bin", len(data), "bytes")
