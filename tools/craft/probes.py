#!/usr/bin/env python3
"""The craft of examples/solar (tools/solar/craft.py) as GLB files that the AIVERSE loader reads: examples/craft/models/<id>.glb.gz.

    tools/craft/probes.py [id ...]

One part for every picture, metal and roughness of the source; the tints of parts become colours of vertices. The engine reads
neither WebP nor packed geometry, so pictures are JPEG (PNG where the picture has holes), the numbers are only quantized, and the
whole file is under gzip: the page unpacks it (examples/world/world.js, PROBES).
"""
import gzip, io, json, struct, sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
CRAFT = {"iss": 1024, "webb": 1024, "hubble": 1024, "lro": 1024}      # the side of the wide colour pictures


def unpack(path):
    b = gzip.open(path).read()
    n, two, one, half = struct.unpack("<3If", b[:16])
    v = np.cumsum(np.frombuffer(b, np.uint8, n * 32, 16).reshape(32, n), axis=1, dtype=np.uint8).T.copy()
    d = np.frombuffer(b, np.uint8, offset=16 + n * 32).reshape(4, -1).T.copy().view("<u4")[:, 0].astype(np.int64)
    field = lambda a, z, t: v[:, a:z].copy().view(t)
    return dict(P=field(0, 12, "<f4"), L=v[:, 12:16], N=field(16, 19, "i1"), T=field(20, 24, "<i2"), C=v[:, 28:31]), np.cumsum(np.where(d & 1, -(d >> 1) - 1, d >> 1)).reshape(-1, 3), two


def sheets(folder):
    """layer -> (colour with alpha, x of the normal, y of the normal)"""
    look = json.loads((folder / "look.json").read_text()); first = 0
    for count, side, start in ((look["wide"], 1024, 0), (look["small"], 512, look["wide"])):
        row = 4096 // side
        for i in range(count):
            if i % (row * row) == 0:
                at = first + i // (row * row)
                colour = Image.open(folder / f"color-{at}.webp").convert("RGBA"); normal = Image.open(folder / f"normal-{at}.webp").convert("L")
            j = i % (row * row); x, y = j % row * side, j // row * side
            yield start + i, (colour.crop((x, y, x + side, y + side)), normal.crop((x, y, x + side, y + side)), normal.crop((4096 + x, y, 4096 + x + side, y + side)))
        first += -(-count // (row * row))


def convert(name):
    folder = ROOT / "examples/solar" / name; V, F, two = unpack(folder / "model.bin"); widest = CRAFT[name]
    # There x looks ahead and z to the side; in the craft layer z looks ahead. y is up in both.
    turn = lambda a: np.stack([-a[:, 2], a[:, 1], a[:, 0]], 1)
    P, N = turn(V["P"].astype(np.float64)), turn(V["N"].astype(np.int16)); half = float(np.abs(P).max())
    Q = np.round(P / half * 32767).astype("<i2"); L = V["L"].astype(np.int64)
    binary, views, access, images, textures, materials, parts = bytearray(), [], [], [], [], [], []

    def view(data, **more):
        binary.extend(b"\0" * (-len(binary) % 4)); views.append(dict(buffer=0, byteOffset=len(binary), byteLength=len(data), **more)); binary.extend(data); return len(views) - 1

    def picture(image, png=False, quality=86):
        out = io.BytesIO()
        if png: image.quantize(256, method=Image.Quantize.FASTOCTREE).save(out, "PNG", optimize=True)
        else: image.convert("RGB").save(out, "JPEG", quality=quality, subsampling=0 if quality > 88 else 2)
        images.append(dict(bufferView=view(out.getvalue()), mimeType="image/png" if png else "image/jpeg")); textures.append(dict(source=len(images) - 1, sampler=0)); return len(textures) - 1

    pics = {}
    for layer, (colour, nx, ny) in sheets(folder):
        if not (L[:, 0] == layer).any(): continue
        side = min(widest, colour.width); fine = max(256, side // 2); alpha = np.asarray(colour)[..., 3]; holes = bool((alpha < 26).mean() > .0005)
        x, y = (np.asarray(p.resize((fine, fine), Image.LANCZOS)).astype(np.float32) / 255 * 2 - 1.004 for p in (nx, ny))
        z = np.sqrt(np.clip(1 - x * x - y * y, .05, 1)); k = 1 / np.sqrt(x * x + y * y + z * z)
        normal = Image.fromarray(np.uint8(np.clip((np.stack([x, y, z], -1) * k[..., None] + 1) * 127.5 + .5, 0, 255)))
        rough = np.asarray(colour.getchannel("A").resize((fine // 2, fine // 2), Image.BOX)); rough = Image.fromarray(np.stack([np.full_like(rough, 255), rough, np.full_like(rough, 255)], -1))
        shown = colour.resize((side, side), Image.LANCZOS) if side < colour.width else colour
        if holes:
            a = np.asarray(shown).copy(); a[..., 3] = np.where(a[..., 3] < 26, 0, 255); shown = Image.fromarray(a)
        pics[layer] = (picture(shown, holes), picture(normal, quality=90), picture(rough, quality=80), holes)

    sided = np.arange(len(F)) < two; key = L[F[:, 0], 0] << 17 | L[F[:, 0], 1] << 9 | L[F[:, 0], 2] << 1 | sided
    for one in np.unique(key):
        f = F[key == one]; layer, metal, rough, both = int(one >> 17), int(one >> 9 & 255), int(one >> 1 & 255), bool(one & 1); used = np.unique(f)
        linear = np.round((V["C"][used] / 255.) ** 2.2 * 255).astype(np.uint8); tint = bool((linear != 255).any())
        row = np.zeros(len(used), [("p", "<i2", 4), ("n", "i1", 4), ("t", "<i2", 2)] + [("c", "u1", 4)] * tint); row["p"][:, :3] = Q[used]; row["n"][:, :3] = N[used]; row["t"] = V["T"][used]; 
        if tint: row["c"][:, :3] = linear; row["c"][:, 3] = 255
        row, back = np.unique(row, return_inverse=True); g = back.reshape(-1)[np.searchsorted(used, f)]; g = g[(g[:, 0] != g[:, 1]) & (g[:, 1] != g[:, 2]) & (g[:, 0] != g[:, 2])]
        if not len(g): continue
        order = np.full(len(row), -1); flat = g.reshape(-1); seen, first = np.unique(flat, return_index=True); order[seen[np.argsort(first)]] = np.arange(len(seen)); row = row[seen[np.argsort(first)]]; flat = order[flat]
        wide = len(row) > 65535; block = view(row.tobytes(), byteStride=row.dtype.itemsize, target=34962); base = len(access)
        access.append(dict(bufferView=block, byteOffset=0, componentType=5122, normalized=True, count=len(row), type="VEC3", min=row["p"][:, :3].min(0).tolist(), max=row["p"][:, :3].max(0).tolist()))
        access.append(dict(bufferView=block, byteOffset=8, componentType=5120, normalized=True, count=len(row), type="VEC3"))
        access.append(dict(bufferView=block, byteOffset=12, componentType=5122, normalized=True, count=len(row), type="VEC2"))
        attributes = dict(POSITION=base, NORMAL=base + 1, TEXCOORD_0=base + 2)
        if tint: access.append(dict(bufferView=block, byteOffset=16, componentType=5121, normalized=True, count=len(row), type="VEC4")); attributes["COLOR_0"] = base + 3
        access.append(dict(bufferView=view(flat.astype("<u4" if wide else "<u2").tobytes(), target=34963), componentType=5125 if wide else 5123, count=len(flat), type="SCALAR"))
        colour, normal, grain, holes = pics[layer]; scale = {"KHR_texture_transform": {"scale": [32767 / 4096] * 2}}
        # rough metal of the hulls is anodised: it scatters light like paint
        r = rough / 255 * 1.02; m = metal / 255 * (1 - .6 * float(np.clip((r * .8 - .16) / .29, 0, 1)))
        material = dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=colour, extensions=scale), metallicRoughnessTexture=dict(index=grain, extensions=scale), metallicFactor=round(m, 3), roughnessFactor=round(min(r, 1), 3)), normalTexture=dict(index=normal, extensions=scale), doubleSided=both)
        if holes: material.update(alphaMode="MASK", alphaCutoff=.5)
        materials.append(material); parts.append(dict(attributes=attributes, indices=len(access) - 1, material=len(materials) - 1))

    binary.extend(b"\0" * (-len(binary) % 4)); used = ["KHR_mesh_quantization", "KHR_texture_transform"]
    doc = dict(asset=dict(version="2.0", generator="GENESIS tools/craft/probes.py"), extensionsUsed=used, extensionsRequired=used, scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=name, mesh=0, scale=[half] * 3)], meshes=[dict(primitives=parts)],
               materials=materials, textures=textures, images=images, samplers=[dict(magFilter=9729, minFilter=9987, wrapS=10497, wrapT=10497)], accessors=access, bufferViews=views, buffers=[dict(byteLength=len(binary))])
    text = json.dumps(doc, separators=(",", ":")).encode(); text += b" " * (-len(text) % 4)
    out = ROOT / "examples/craft/models" / f"{name}.glb.gz"
    out.write_bytes(gzip.compress(struct.pack("<3I", 0x46546C67, 2, 28 + len(text) + len(binary)) + struct.pack("<2I", len(text), 0x4E4F534A) + text + struct.pack("<2I", len(binary), 0x004E4942) + binary, 9, mtime=0))
    print(name, "parts", len(parts), "pictures", len(images), "triangles", sum(access[p["indices"]]["count"] for p in parts) // 3, "vertices", sum(access[p["attributes"]["POSITION"]]["count"] for p in parts), "MB", round(out.stat().st_size / 1e6, 2), flush=True)


if __name__ == "__main__":
    for name in sys.argv[1:] or CRAFT: convert(name)
