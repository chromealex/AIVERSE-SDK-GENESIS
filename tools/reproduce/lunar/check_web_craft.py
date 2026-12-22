"""Verify each support of the 17 exported craft GLBs and the checked-in LM."""
# GPU-TWIN: exempt — offline asset validation only.
import argparse
from itertools import product
from pathlib import Path

import numpy as np

from geometry import require, unpack

# Deployed leg count, hinge azimuth, stance radius and cup radius in metres.
FEET = {
    "blue_ghost": (4, 45, 2.30, .30),
    "change_lander": (4, 45, 2.60, .40),
    "change_return": (4, 45, 2.60, .40),
    "luna_return": (4, 45, 2.20, .32),
    "luna_rover": (4, 45, 2.20, .32),
    "nova_c": (6, 0, 2.40, .25),
    "surveyor": (3, 0, 2.15, .30),
    "vikram": (4, 45, 1.95, .30),
}


def symmetric(x, *z):
    return list(product((-x, x), z))


SUPPORTS = {
    "lm": [(-4.14, 0), (4.14, 0), (0, -4.14), (0, 4.14)],
    "lrv": symmetric(.915, -1.145, 1.145),
    "lunokhod": symmetric(.8, -1.11, -.37, .37, 1.11) + [(0, -1.48)],
    "yutu": symmetric(.62, -.55, 0, .55),
    "pragyan": symmetric(.29, -.29, 0, .29),
    "slim": symmetric(.70, -.65, .65) + [(0, .82)],
    "alsep": symmetric(.35, -.22, .22) + [(2.05, .25), (2.35, .25), (2.2, .60)],
    "lrrr": symmetric(.21, -.121) + [(0, .242)],
    "sep": symmetric(.25, -.20, .20),
    "pse": [(-.75, 0), (.75, 0), (0, -.75), (0, .75)],
}


def positions(path):
    doc, data = unpack(path.read_bytes())
    chunks = []
    for mesh in doc["meshes"]:
        for part in mesh["primitives"]:
            a = doc["accessors"][part["attributes"]["POSITION"]]
            v = doc["bufferViews"][a["bufferView"]]
            require(a["componentType"] == 5126 and a["type"] == "VEC3", "Invalid positions")
            chunks.append(np.ndarray((a["count"], 3), "<f4", buffer=data,
                                     offset=v.get("byteOffset", 0) + a.get("byteOffset", 0),
                                     strides=(v.get("byteStride", 12), 4)))
    return np.vstack(chunks)


def verify(directory):
    total = 0
    for kind in [*FEET, *SUPPORTS]:
        path = directory / (kind + ".glb")
        if kind == "lm" and not path.exists():
            path = Path(__file__).resolve().parents[3] / "docs/lunar/craft/lm.glb"
        p = positions(path)
        # Exclude probes, ramps and central nozzles by checking individual
        # footprints rather than just the minimum height of the whole model.
        if kind in FEET:
            count, phase, radius, cup = FEET[kind]
            angles = np.radians(phase + np.arange(count) * 360 / count)
            points = radius * np.stack((np.sin(angles), np.cos(angles)), axis=1)
        else:
            points = SUPPORTS[kind]
        for index, (x, z) in enumerate(points):
            label = f"{kind} support {index + 1}"
            r = np.hypot(p[:, 0] - x, p[:, 2] - z)
            if kind in FEET:
                ring = p[(np.abs(r - .96 * cup) < .0001) & (np.abs(p[:, 1] + .002) < .00001)]
                require(len(np.unique(ring, axis=0)) == 20, label + " incomplete sole")
            low = p[r < .145, 1]
            require(len(low) and -.008 <= low.min() <= .00001, label + " off ground")
            total += 1
        print(kind, len(points))
    print("Verified", total, "contact regions in", len(FEET) + len(SUPPORTS), "models")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="directory populated by web_craft.export_craft")
    verify(parser.parse_args().directory)
