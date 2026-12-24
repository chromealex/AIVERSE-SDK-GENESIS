#!/usr/bin/env python3
"""Unpacks models of animals for examples/world/herd_stills.cpp: herd_stills.py OUT examples/world/animals zebra lion ..."""
import gzip, pathlib, struct, sys
from PIL import Image

out, folder = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
for name in sys.argv[3:]:
    (out / f"{name}.glb").write_bytes(gzip.open(folder / f"{name}.glb.gz").read())
    for part in ("", ".n", ".m"):
        image = Image.open(folder / f"{name}{part}.webp").convert("RGBA")
        (out / f"{name}{part}.rgba").write_bytes(struct.pack("<2I", *image.size) + image.tobytes())
