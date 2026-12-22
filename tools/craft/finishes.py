#!/usr/bin/env python3
"""Surfaces of craft for the AIVERSE viewer: examples/craft/finish/<n>{c,n,r}.jpg (colour, normal, roughness and metal).

    tools/craft/finishes.py MAPS

MAPS: the folder of <n>.maps that tools/reproduce/lunar/WebCraftExport.cpp writes (see web_craft.py). They are the finishes of the
engine's lunar craft; tools/craft models name them by number in extras.finish of a material.
"""
import struct, sys
from pathlib import Path

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[2] / "examples/craft/finish"
CELLS, NAVY = 4, np.array([30, 48, 104]) / 255      # glass of solar cells: seen without a sky to mirror, it keeps its own blue


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for finish in range(7):
        data = (Path(sys.argv[1]) / f"{finish}.maps").read_bytes(); at = 0
        for kind in "cnr":
            w, h = struct.unpack_from("<2I", data, at); at += 8
            image = Image.fromarray(np.frombuffer(data, np.uint8, w * h * 4, at).reshape(h, w, 4)[..., :3]); at += w * h * 4
            side = 1024 if finish == 0 else 512         # foil has the finest folds
            if w > side: image = image.resize((side, side), Image.LANCZOS)
            if finish == CELLS and kind == "c":
                a = np.asarray(image) / 255.; image = Image.fromarray(np.uint8(np.clip(a + NAVY * (1 - a) ** 2, 0, 1) * 255 + .5))
            image.save(OUT / f"{finish}{kind}.jpg", quality=92 if kind == "n" else 88)


if __name__ == "__main__":
    main()
