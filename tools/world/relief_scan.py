#!/usr/bin/env python3
"""Walks over random places of every solid body and lists the worst relief: walls over 60 degrees, forms taller than wide.

    c++ -std=c++20 -O2 -msse4.1 tools/world/relief_scan.cpp examples/planet/Open.cpp -o SCAN
    python3 tools/world/relief_scan.py SCAN [--count 40] [--seed 1] [--globes FOLDER]... [NAME]...   # needs Pillow

Bodies: examples/solar/*/globe and the meshes of examples/solar/*/shape.bin; --globes adds FOLDER/NAME/globe.json or
FOLDER/NAME/globe/globe.json, as genesis_globe and the atlas write them. The Earth is looked at without its measured
heights, which come over the net. Exit code 1 when a round body has a pillar taller than wide or a tenth of a tile in walls.
"""
import argparse
import json
import shutil
import subprocess
import sys
import tempfile
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from PIL import Image

SOLAR = Path(__file__).resolve().parents[2] / "examples/solar"


def bodies(folders):
    for f in sorted(SOLAR.glob("*/globe")):
        yield f.parent.name, f
    for folder in folders:
        for f in sorted(folder.iterdir()):
            g = f / "globe" if (f / "globe/globe.json").exists() else f
            if (g / "globe.json").exists():
                yield f.name, g
    for f in sorted(SOLAR.glob("*/shape.bin")):
        yield f.parent.name, f


def scan(name, source, a):
    with tempfile.TemporaryDirectory() as t:
        t = Path(t)
        if source.name == "shape.bin":
            entry = next(b for b in json.loads((SOLAR / "bodies.json").read_text(encoding="utf-8"))["bodies"] if b["id"] == name)
            (t / "body.json").write_text(json.dumps(entry), encoding="utf-8")
            shutil.copy(source, t)
        else:
            shutil.copy(source / "globe.json", t / "body.json")
            (t / "relief.raw").write_bytes(zlib.decompress((source / "height.bin").read_bytes()))
            for p in ("life", "ground"):
                (t / f"{p}.raw").write_bytes(Image.open(source / f"{p}.jpg").convert("RGBA").tobytes())
            heights = SOLAR / name / "heights"
            if heights.exists():
                shutil.copy(heights / "heights.json", t)
                listed = json.loads((heights / "heights.json").read_text())
                lists = [more for part in (listed, listed.get("tones", {})) for more in (part, part.get("closer"), part.get("canyons")) if more]
                packed = {more.get("file", "heights.bin"): (heights / more.get("file", "heights.bin")).read_bytes() for more in lists}
                (t / "pieces.raw").write_bytes(b"".join(zlib.decompress(packed[more.get("file", "heights.bin")][i:j]) for more in lists for i, j in zip(more["at"], more["at"][1:])))
        r = subprocess.run([a.scan, str(t), str(a.count), str(a.seed)], capture_output=True, text=True)
        return name, r.returncode, r.stdout or r.stderr


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("scan")
    p.add_argument("names", nargs="*")
    p.add_argument("--count", type=int, default=40)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--globes", type=Path, action="append", default=[])
    a = p.parse_args()
    a.scan = str(Path(a.scan).resolve())
    todo, bad = [b for b in bodies(a.globes) if not a.names or b[0] in a.names], 0
    with ThreadPoolExecutor(4) as pool:
        for name, code, said in pool.map(lambda b: scan(*b, a), todo):
            bad += code != 0
            print(("BAD " if code else "ok  ") + name + "\n" + said, end="", flush=True)
    print(f"{len(todo)} bodies, {bad} bad")
    sys.exit(bad != 0)
