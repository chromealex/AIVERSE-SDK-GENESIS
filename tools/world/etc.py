#!/usr/bin/env python3
"""Pictures for the video card of a phone: ETC2, a quarter of the memory, never unpacked on their way.

    pip install etcpak pillow numpy;  python3 tools/world/etc.py [landmarks] [town] [street] [plants] [materials]

Every NAME.webp (of the materials NAME_look and NAME_form together) gets a NAME.etc beside it, deflated: "ETC2", side and number of pictures (u16 each), then of every picture all levels
from the largest to one texel, RGBA with eight bits of alpha (sixteen bytes for four by four texels). Sizes are those a phone draws.
Run it again after a change of a picture."""
import pathlib, struct, sys, zlib
from concurrent.futures import ThreadPoolExecutor
import etcpak
import numpy as np
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2] / "examples"


def half(a):
    a = a.astype(np.uint16)
    return ((a[0::2, 0::2] + a[1::2, 0::2] + a[0::2, 1::2] + a[1::2, 1::2] + 2) // 4).astype(np.uint8)


def level(a):
    n = a.shape[0]
    b = a if n >= 4 else np.tile(a, (4 // n, 4 // n, 1))
    return etcpak.compress_etc2_rgba(np.ascontiguousarray(b).tobytes(), b.shape[1], b.shape[0])


def packed(a):
    """All levels of a square picture, or of one that has them below it (Macro.h): the one of side s in the left corner at the row 2 (side - s)."""
    side = a.shape[1]
    out = []
    if a.shape[0] == 2 * side:
        while side:
            at = 2 * (a.shape[1] - side)
            out.append(level(a[at:at + side, :side]))
            side //= 2
        return b"".join(out)
    while True:
        out.append(level(a))
        if a.shape[0] == 1:
            return b"".join(out)
        a = half(a)


def pictures(path, kind):
    a = np.asarray(Image.open(path).convert("RGBA"))
    side = a.shape[1]
    if kind == "plants":
        return [a]
    if kind == "materials":     # the look of a ground, its form in a file of its own
        return [a, np.asarray(Image.open(path.with_name(path.name.replace("_look", "_form"))).convert("RGBA"))]
    if kind == "street":        # look over form
        return [a[:side], a[side:2 * side]]
    # look, form and what they keep in alpha, one under another
    return [np.dstack([a[p * side:(p + 1) * side, :, :3], a[2 * side:3 * side, :, p]]) for p in range(2)]


SETS = {"landmarks": ("world/landmarks", 512, "*.webp"), "town": ("world/town", 256, "*.webp"), "street": ("world/town/street", 512, "*.webp"),
        "plants": (None, 1024, "*.webp"), "materials": ("world/materials", 1024, "*_look.webp")}


def files(kind):
    where, side, mask = SETS[kind]
    if where:
        return [(p, side) for p in sorted((ROOT / where).glob(mask))]
    import json
    used = {q[k] for q in json.loads(next(p for p in (ROOT / "world/plants/plants.json", ROOT / "atlas/plants/plants.json") if p.exists()).read_text()).values() for k in ("leaves", "relief", "bark")}
    return [(next(p for p in (ROOT / "world/plants" / f"{n}.webp", ROOT / "atlas/plants" / f"{n}.webp") if p.exists()), side) for n in sorted(used)]


def make(job):
    kind, path, side = job
    out = []
    for a in pictures(path, kind):
        while a.shape[0] > side:
            a = half(a)
        out.append(a)
    data = struct.pack("<4sHH", b"ETC2", out[0].shape[1], len(out)) + b"".join(map(packed, out))
    to = path.with_name(path.stem.removesuffix("_look") + ".etc")
    to.write_bytes(zlib.compress(data, 9))
    return to.stat().st_size


if __name__ == "__main__":
    kinds = sys.argv[1:] or list(SETS)
    with ThreadPoolExecutor(4) as pool:
        for kind in kinds:
            sizes = list(pool.map(make, [(kind, p, s) for p, s in files(kind)]))
            print(kind, len(sizes), "files", round(sum(sizes) / 1e6, 1), "MB")
