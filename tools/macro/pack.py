"""The macro materials as files AIVERSE takes as they are: layers of the ground for a texture array, and glTF materials.

    pip install numpy pillow
    python3 tools/macro/pack.py layers OUT [--only NAME,NAME]      # NAME_form.webp, NAME_look.webp, layers.json
    python3 tools/macro/pack.py glb OUT [--only NAME,NAME]         # NAME.glb: a square with the material on it

Made from examples/atlas/macro/library.json (the engine's MACRO profiles) and examples/atlas/ground (the shapes above
a centimetre, tools/blender). Nothing is drawn here.

A layer is SIZE x SIZE pixels without a seam, with its mips in the same picture: 512 x 1024, the mip of size s in the
left corner at the row 1024 - 2 s; the last row is empty. Both pictures RGBA8, straight alpha.
  form  rg: slope of the ground to the right and down the picture, metres in a metre: (v - 127.5) / 127.5 * steep;
        b: height, metres over the middle of the layer: (v / 255 - middle) * deep;
        a: openness to the sky, v / 255
  look  rgb: linear colour (4 (v / 255)^2) * light, light being the mean brightness of the material: layers.json;
        a: roughness, v / 255. In the mips it takes in the slopes that got lost there, so a far ground does not shine.
Closer than a pixel of the picture the MACRO profile of the material (`aiverseMacro`, `surface`) goes on where the picture ends.
"""
import argparse
import io
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parents[2] / "examples" / "atlas"
SIZE = 512


def picture(path):
    return np.asarray(Image.open(path).convert("RGB"), np.float32) / 255


def halve(a):
    return (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4


def brightness(c):
    return c[..., 0] * .3 + c[..., 1] * .59 + c[..., 2] * .11


def read(material, table, size=SIZE):
    """Slopes, height 0..1, openness, linear colour and roughness of a material at `size`."""
    name = material["patch"]
    shape, tone = (picture(HERE / "ground" / f"{name}_{k}.webp") for k in ("shape", "tone"))
    while shape.shape[0] > size:
        shape, tone = halve(shape), halve(tone)
    n = shape[..., :2] * 2 - 1
    slope = n / np.sqrt(np.maximum(1 - (n * n).sum(-1, keepdims=True), .04))
    slope[..., 1] *= -1                                     # the pictures lie with their y up, a texture goes down
    low, middle, high = (np.array(c, np.float32) for c in material["palette"])
    place = tone[..., 1:2] * 2
    # The six patches of the first ground have a mask of stones there: bare stone is the last colour of the palette.
    colour = np.where(place < 1, low + (middle - low) * place, middle + (high - middle) * (place - 1)) * tone[..., :1] * 2
    rough = np.full(shape.shape[:2], material["roughness"], np.float32)
    if name == "straw":     # hollow blades and their rims are narrower than a pixel here: without what their slopes scatter the meadow shone like a sheet of paper
        fine = picture(HERE / "ground" / f"{name}_shape.webp"); m = fine[..., :2] * 2 - 1; steep = m * m / np.maximum(1 - (m * m).sum(-1, keepdims=True), .04); lost = steep.sum(-1)
        while lost.shape[0] > size:
            lost = halve(lost)
        rough = (rough ** 4 + np.maximum(lost - (slope * slope).sum(-1), 0)) ** .25
    return slope, shape[..., 2], tone[..., 2], np.clip(colour, 0, 1), np.minimum(rough, 1), table[name]


def bytes_of(a):
    return (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)


def layer(name, material, table, out):
    slope, height, sky, colour, rough, row = read(material, table)
    light = float(brightness(colour).mean())
    colour0 = colour.mean((0, 1))
    steep = float(max(np.percentile(np.abs(slope), 99.8), .05))
    form, look = np.zeros((2 * SIZE, SIZE, 4), np.uint8), np.zeros((2 * SIZE, SIZE, 4), np.uint8)
    square, size = (slope * slope).sum(-1), SIZE
    while size:
        at = 2 * SIZE - 2 * size
        lost = np.maximum(square - (slope * slope).sum(-1), 0)                       # variance of the slopes inside a pixel
        broad = np.minimum((rough ** 4 + lost) ** .25, 1)
        form[at:at + size, :size] = bytes_of(np.concatenate([slope / steep * .5 + .5, height[..., None], sky[..., None]], -1))
        look[at:at + size, :size] = bytes_of(np.concatenate([np.sqrt(colour / light) / 2, broad[..., None]], -1))
        if size > 1:
            slope, height, sky, colour, rough, square = map(halve, (slope, height, sky, colour, rough, square))
        size //= 2
    files = {}
    for kind, a, quality in (("form", form, 88), ("look", look, 84)):
        path = out / f"{name}_{kind}.webp"
        while True:
            Image.fromarray(a, "RGBA").save(path, quality=quality, alpha_quality=quality - 14, method=6, exact=True)
            if path.stat().st_size <= 200_000 or quality <= 50:
                break
            quality -= 6
        files[kind] = path.stat().st_size
    print(name, files, flush=True)
    return {"title": material["title"], "patch": material["patch"], "group": material["group"], "metres": row["side"], "deep": row["deep"], "middle": row["middle"], "steep": round(steep, 4),
            "light": round(light, 5), "mean": [round(float(v) / light, 4) for v in colour0], "palette": material["palette"], "tied": material.get("tied"), "roughness": material["roughness"], "through": material.get("through", 0),
            "where": material["where"], "aiverseMacro": material["aiverseMacro"], "surface": material.get("surface", [])}


def glb(name, material, table, out):
    """A square of one tile lying on the ground, y up, with the material as the engine's glTF loader reads it."""
    slope, height, sky, colour, rough, row = read(material, table, 1024)
    side, half = row["side"], row["side"] / 2
    n = np.concatenate([-slope[..., :1], slope[..., 1:], np.ones_like(slope[..., :1])], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    srgb = np.where(colour < .0031308, colour * 12.92, 1.055 * np.maximum(colour, 1e-6) ** (1 / 2.4) - .055)
    pictures = [(srgb, "JPEG"), (n * .5 + .5, "PNG"), (np.stack([sky, rough, np.zeros_like(sky)], -1), "JPEG"), (np.repeat(height[..., None], 3, -1), "PNG")]
    views, blob = [], b""

    def put(data):
        nonlocal blob
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)})
        blob += data + b"\0" * (-len(data) % 4)
        return len(views) - 1
    images = []
    for a, kind in pictures:
        f = io.BytesIO()
        Image.fromarray(bytes_of(a)).save(f, kind, **({"quality": 90, "subsampling": 0} if kind == "JPEG" else {}))
        images.append({"bufferView": put(f.getvalue()), "mimeType": "image/" + kind.lower()})
    corners = np.array([[-half, 0, -half], [half, 0, -half], [half, 0, half], [-half, 0, half]], "<f4")
    arrays = [(corners, "VEC3", 5126), (np.tile(np.array([[0, 1, 0]], "<f4"), (4, 1)), "VEC3", 5126), (np.array([[0, 0], [1, 0], [1, 1], [0, 1]], "<f4"), "VEC2", 5126), (np.array([0, 2, 1, 0, 3, 2], "<u2"), "SCALAR", 5123)]
    accessors = [{"bufferView": put(a.tobytes()), "componentType": c, "count": len(a), "type": t} for a, t, c in arrays]
    accessors[0] |= {"min": corners.min(0).tolist(), "max": corners.max(0).tolist()}
    # A material without grains (bark, leaves) has its relief from the height alone.
    profile = dict({"mode": "normalHeight"} | material["aiverseMacro"], tileMetres=[side, side], heightTexture={"index": 3}, maxDisplacementMetres=round(row["deep"] / 2, 6))
    doc = {"asset": {"version": "2.0", "generator": "AIVERSE-SDK-GENESIS tools/macro/pack.py"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": name}],
           "meshes": [{"name": name, "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2}, "indices": 3, "material": 0}]}],
           "materials": [{"name": name, "pbrMetallicRoughness": {"baseColorTexture": {"index": 0}, "metallicRoughnessTexture": {"index": 2}, "metallicFactor": 0},
                          "normalTexture": {"index": 1}, "occlusionTexture": {"index": 2}, "extras": {"aiverseMacro": profile, "genesis": {"title": material["title"], "where": material["where"]}}}],
           "textures": [{"source": i, "sampler": 0} for i in range(4)], "samplers": [{"wrapS": 10497, "wrapT": 10497, "minFilter": 9987, "magFilter": 9729}],
           "images": images, "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    head = json.dumps(doc, separators=(",", ":"), ensure_ascii=False).encode()
    head += b" " * (-len(head) % 4)
    (out / f"{name}.glb").write_bytes(struct.pack("<4sII", b"glTF", 2, 28 + len(head) + len(blob)) + struct.pack("<I4s", len(head), b"JSON") + head + struct.pack("<I4s", len(blob), b"BIN\0") + blob)
    print(name, (out / f"{name}.glb").stat().st_size, flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("kind", choices=("layers", "glb")); p.add_argument("out", type=Path); p.add_argument("--only", default="")
    a = p.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    materials = json.loads((HERE / "macro" / "library.json").read_text(encoding="utf-8"))["materials"]
    table = json.loads((HERE / "ground" / "ground.json").read_text(encoding="utf-8"))
    chosen = a.only.split(",") if a.only else list(materials)
    if a.kind == "glb":
        for name in chosen:
            glb(name, materials[name], table, a.out)
        return
    path = a.out / "layers.json"
    old = json.loads(path.read_text(encoding="utf-8"))["layers"] if a.only and path.exists() else {}
    made = old | {name: layer(name, materials[name], table, a.out) for name in chosen}
    packed = json.loads((HERE / "macro" / "materials.json").read_text(encoding="utf-8"))       # the profile as numbers for the shader
    rows = {name: dict(made[name], layer=i, grit=materials[name].get("grit"), soft=materials[name].get("soft", 0), packed=packed[name], **{k: materials[name][k] for k in ("bed", "leaves") if k in materials[name]}) for i, name in enumerate(n for n in materials if n in made)}
    for row in rows.values():
        if row["patch"] == "straw":      # its blades one by one, tools/macro/sward.py
            row["sward"] = json.loads((HERE / "ground" / "sward.json").read_text(encoding="utf-8"))
    path.write_text(json.dumps({"version": 1, "size": SIZE, "format": "tools/macro/pack.py", "layers": rows}, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
