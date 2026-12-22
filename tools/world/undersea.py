#!/usr/bin/env python3
"""Unpacks what genesis_undersea_check reads: maps of genesis_globe and the models of the sea.

    undersea.py --globe examples/.../globe OUT/planet
    undersea.py --life examples/atlas/sea OUT/life

Relief and pictures come out as raw bytes; a model is three numbers (bytes of the mesh, width, height), the mesh, the picture as RGBA."""
import argparse, base64, json, struct, zlib
from pathlib import Path
from PIL import Image


def words(sea):
    """sea.json in the lines that SeaKinds.h reads; the page writes the same."""
    out = [f"sea {b['id']} {b['kind']} {b['lat']}" for b in sea["biomes"]]
    for b in sea["life"]:
        size = [b.get("length", b.get("height", 1)), b.get("height", 1), b.get("width", b.get("height", 1))]
        out.append(" ".join(map(str, ["body", b["plan"], b["id"], b["share"], *size, *b["colors"][0], *b["colors"][1], *b["biomes"]])))
    return "\n".join(out) + "\n"


def relief(path):
    if not path.exists():
        return b""
    sheet = Image.open(path).convert("RGBA")
    return struct.pack("<2I", *sheet.size) + sheet.tobytes()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    kind = p.add_mutually_exclusive_group(required=True)
    kind.add_argument("--globe", type=Path)
    kind.add_argument("--life", type=Path)
    p.add_argument("out", type=Path)
    a = p.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    if a.globe:
        (a.out / "relief.raw").write_bytes(zlib.decompress((a.globe / "height.bin").read_bytes()))
        (a.out / "globe.json").write_bytes((a.globe / "globe.json").read_bytes())
        for name in ("life", "ground"):
            (a.out / f"{name}.raw").write_bytes(Image.open(a.globe / f"{name}.jpg").convert("RGBA").tobytes())
        if (a.globe / "sea.json").exists():
            (a.out / "sea.txt").write_text(words(json.loads((a.globe / "sea.json").read_text())))
        return
    sst = json.loads((a.life / "surface.json").read_text())          # C = value * .13 - 2
    (a.out / "surface.raw").write_bytes(struct.pack("<2I", sst["w"], sst["h"]) + base64.b64decode(sst["t"]))
    for mesh in sorted(a.life.glob("*.bin")):
        body, skin = zlib.decompress(mesh.read_bytes()), Image.open(mesh.with_suffix(".webp")).convert("RGBA")
        (a.out / f"{mesh.stem}.raw").write_bytes(struct.pack("<3I", len(body), *skin.size) + body + skin.tobytes() + relief(mesh.with_suffix(".r.webp")))


if __name__ == "__main__":
    main()
