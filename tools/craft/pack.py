"""Small files for painted craft: 16-bit places, 8-bit normals, 16-bit picture coordinates (KHR_mesh_quantization), smaller pictures.

    pip install numpy pillow
    python3 tools/craft/pack.py [--side 1024] model.glb ...

The site and the glTF loader of AIVERSE both read it. A place is off by less than 1/65000 of the craft: 0.2 mm on 13 m.
A second run changes nothing but the pictures that are still larger than --side. GPU-TWIN: exempt, offline asset authoring only.
"""
import io
import json
import struct
import sys
from pathlib import Path

import numpy as np

KIND = {5120: "<i1", 5121: "<u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}
WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def pack(path, side=None):
    """`side`: no colour picture wider than this, the other two no wider than it either."""
    data = Path(path).read_bytes()
    n = struct.unpack("<I", data[12:16])[0]
    doc, start = json.loads(data[20:20 + n]), 28 + n
    if [m.get("name") for m in doc["materials"]] != ["skin"]:
        raise SystemExit(f"{path}: not a model of skin.py")

    def view(i):
        v = doc["bufferViews"][i]
        return data[start + v.get("byteOffset", 0):start + v.get("byteOffset", 0) + v["byteLength"]]
    part = doc["meshes"][0]["primitives"][0]
    pictures = [view(i["bufferView"]) for i in doc["images"]]
    if side:
        from PIL import Image
        for k, p in enumerate(pictures):
            im = Image.open(io.BytesIO(p))
            if im.width > side:
                out = io.BytesIO()
                im.resize((side, side), Image.BOX).save(out, "JPEG", quality=88, subsampling=2 if k == 0 else 0, optimize=True)
                pictures[k] = out.getvalue()
    names = ("POSITION", "NORMAL", "TEXCOORD_0")
    old = [doc["accessors"][i] for i in (*[part["attributes"][k] for k in names], part["indices"])]
    if old[0]["componentType"] == 5126:
        pos, nrm, uv, index = (np.frombuffer(view(a["bufferView"]), KIND[a["componentType"]]).reshape(-1, WIDE[a["type"]]) for a in old)
        low, high = pos.min(0), pos.max(0)
        middle, scale = (low + high) / 2, float((high - low).max() / 2)
        table = np.zeros((len(pos), 16), "u1")
        q = np.zeros((len(pos), 4), "<i2")
        q[:, :3] = np.round((pos - middle) / scale * 32767)
        m = np.zeros((len(pos), 4), "i1")
        m[:, :3] = np.round(nrm * 127)
        table[:, :8], table[:, 8:12] = q.view("u1"), m.view("u1")
        table[:, 12:] = np.round(np.clip(uv, 0, 1) * 65535).astype("<u2").view("u1").reshape(-1, 4)
        table, back = np.unique(table, axis=0, return_inverse=True)
        index = back.reshape(-1)[index.reshape(-1)]
        # Vertices in the order in which the triangles ask for them.
        _, first = np.unique(index, return_index=True)
        order = index[np.sort(first)]
        place = np.empty(len(table), "i8")
        place[order] = np.arange(len(order))
        table, index = table[order], place[index]
        wide = len(table) >= 65536
        q = table[:, :6].copy().view("<i2")
        doc["nodes"][0].update(scale=[scale] * 3, translation=middle.tolist())
        parts = [(table[:, :8].tobytes(), 5122, "VEC3", 8, len(table)), (table[:, 8:12].tobytes(), 5120, "VEC3", 4, len(table)),
                 (table[:, 12:].tobytes(), 5123, "VEC2", 4, len(table)), (index.astype("<u4" if wide else "<u2").tobytes(), 5125 if wide else 5123, "SCALAR", 0, len(index))]
        doc["extensionsUsed"] = doc["extensionsRequired"] = ["KHR_mesh_quantization"]
        accessors = [dict(bufferView=i, componentType=c, count=k, type=t, **(dict(normalized=True) if s else {})) for i, (_, c, t, s, k) in enumerate(parts)]
        accessors[0].update(min=q.min(0).tolist(), max=q.max(0).tolist())
        part["attributes"], part["indices"] = dict(zip(names, range(3))), 3
    else:
        parts = [(view(a["bufferView"]), a["componentType"], a["type"], doc["bufferViews"][a["bufferView"]].get("byteStride", 0), a["count"]) for a in old]
        accessors = doc["accessors"]
    blob, views = bytearray(), []
    for i, (b, stride) in enumerate([(p[0], p[3]) for p in parts] + [(p, 0) for p in pictures]):
        views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(b), **(dict(target=34963 if i == 3 else 34962) if i < 4 else {}), **(dict(byteStride=stride) if stride else {})))
        blob += b + bytes(-len(b) % 4)
    for i, image in enumerate(doc["images"]):
        image["bufferView"] = 4 + i
    doc.update(accessors=accessors, bufferViews=views, buffers=[dict(byteLength=len(blob))])
    head = json.dumps(doc, separators=(",", ":")).encode()
    head += b" " * (-len(head) % 4)
    Path(path).write_bytes(b"glTF" + struct.pack("<III", 2, 28 + len(head) + len(blob), len(head)) + b"JSON" + head + struct.pack("<I", len(blob)) + b"BIN\0" + blob)
    return len(data), 28 + len(head) + len(blob)


if __name__ == "__main__":
    args, limit = sys.argv[1:], None
    if args[:1] == ["--side"]:
        limit, args = int(args[1]), args[2:]
    if not args:
        sys.exit(__doc__)
    total = [pack(p, limit) for p in args]
    print(f"{len(total)} files, {sum(a for a, _ in total) / 1e6:.1f} -> {sum(b for _, b in total) / 1e6:.1f} MB")
