#!/usr/bin/env python3
"""Airliners and trains for examples/world/Traffic.h.

    python3 tools/traffic/models.py OUT [NAME ...]          # needs numpy, pillow and bpy (its ray caster only); about 5 minutes

Writes models.bin: 'GTRM', version 1, count (u32); per model a name (16 bytes), width, height, length, height of the middle, hub of the propeller x y z,
lights: tip x y z, tail y z, top y, belly y, beam x y z, (18 floats with one spare), then four levels of (vertices, triangles) and their data:
vertices of 16 bytes: x y z (i16, 1/32767 of the largest size), openness and material (u8), normal (4 x i8), place on the sheet (2 x u16);
triangles 3 x u32 when there are more than 65535 vertices, else u16, padded to 4 bytes.
NAME_c.jpg is colour, NAME_f.jpg the finish (roughness, light at night, share of the operator's colour); far_c.jpg and far_f.jpg hold small copies of all sheets,
eight by eight, for whatever is far away."""
import argparse, concurrent.futures, pathlib, struct, sys
import numpy as np
from PIL import Image
sys.path.insert(0, str(pathlib.Path(__file__).parent))
from shape import *
import planes

FAR = 256


def pack(parts, size, quality):
    v = np.concatenate([p.v for p in parts]); n = np.concatenate([p.normals() for p in parts]); uv = np.concatenate([p.uv for p in parts]); m = np.concatenate([np.full(len(p.v), p.material, np.uint8) for p in parts])
    f = np.concatenate([p.f + k for p, k in zip(parts, np.cumsum([0] + [len(p.v) for p in parts]))]); ao = occlusion(parts, quality, size * .12) if quality else np.ones(len(v))
    row = np.zeros(len(v), np.dtype([("p", "<i2", 3), ("a", "u1"), ("m", "u1"), ("n", "i1", 4), ("t", "<u2", 2)])); row["p"] = np.clip(np.round(v / size * 32767), -32767, 32767); row["a"] = np.round(ao * 255); row["m"] = m; row["n"][:, :3] = np.round(n * 127); row["t"] = np.round(np.clip(uv, 0, 1) * 65535)
    row, at = np.unique(row, return_inverse=True); f = at.ravel()[f]; f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    b = row.tobytes() + f.astype("<u4" if len(row) > 65535 else "<u2").tobytes(); return struct.pack("<II", len(row), len(f)) + b + bytes(-len(b) % 4), len(f)


def build(name, out):
    make = planes
    if name not in planes.KINDS:
        import trains; make = trains
    sheet, regions = make.sheet(name); n = sheet.size
    for im, k, q in ((sheet.color, "c", 88), (sheet.finish, "f", 85)): im.resize((n, n), Image.LANCZOS).save(out / f"{name}_{k}.jpg", quality=q, subsampling=0)
    levels, info = [], None
    for q in range(4):
        parts, i = (planes.plane if make is planes else make.car)(name, sheet, q, regions); info = info or i; size = max(i["size"]); levels.append(pack(parts, size, (48, 32, 16, 0)[q]))
    l = info["lights"]; tip, beam = l["tip"], l["beam"]; head = [*info["size"], info["mid"], *info["hub"], *tip, *l["tail"][1:], l["top"][1], l["belly"][1], *beam[:3], beam[3] if len(beam) > 3 else 0]
    print(name, [k for _, k in levels], flush=True); return struct.pack("<16s18f", name.encode(), *head) + b"".join(b for b, _ in levels)


def read(path, name, level):
    """One level of one model back, for looks and tests."""
    b = pathlib.Path(path).read_bytes(); _, _, count = struct.unpack_from("<4sII", b); at = 12
    for _ in range(count):
        who = b[at:at + 16].rstrip(b"\0").decode(); info = struct.unpack_from("<18f", b, at + 16); at += 88
        for q in range(4):
            nv, nf = struct.unpack_from("<II", b, at); at += 8; row = np.frombuffer(b, np.dtype([("p", "<i2", 3), ("a", "u1"), ("m", "u1"), ("n", "i1", 4), ("t", "<u2", 2)]), nv, at); w = 4 if nv > 65535 else 2; f = np.frombuffer(b, f"<u{w}", nf * 3, at + nv * 16).reshape(-1, 3); at += nv * 16 + nf * 3 * w; at += -at % 4
            if who == name and q == level: return row["p"] / 32767 * max(info[:3]), row["n"][:, :3] / 127, row["t"] / 65535, row["m"], row["a"] / 255, f.astype(int), info
    raise KeyError(name)


def names():
    import trains; return [*planes.KINDS, *trains.KINDS]


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0]); p.add_argument("out", type=pathlib.Path); p.add_argument("name", nargs="*"); o = p.parse_args(); o.out.mkdir(parents=True, exist_ok=True); todo = o.name or names()
    with concurrent.futures.ProcessPoolExecutor(4) as pool: parts = list(pool.map(build, todo, [o.out] * len(todo)))
    (o.out / "models.bin").write_bytes(struct.pack("<4sII", b"GTRM", 1, len(parts)) + b"".join(parts))
    for k in "cf":
        im = Image.new("RGB", (FAR * 8, FAR * 8))
        for i, name in enumerate(todo): im.paste(Image.open(o.out / f"{name}_{k}.jpg").resize((FAR, FAR), Image.LANCZOS), (i % 8 * FAR, i // 8 * FAR))
        im.save(o.out / f"far_{k}.jpg", quality=90, subsampling=0)


if __name__ == "__main__": main()
