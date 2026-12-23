#!/usr/bin/env python3
"""Trees of the engine's Terra (trees.glb) for the forest of the site, examples/atlas/forest.js.

    npm i meshoptimizer
    node tools/plants/decode.mjs trees.glb WORK
    python3 tools/plants/pack.py WORK examples/atlas/plants [NAME]   # needs numpy and Pillow; NAME: leaves-NAME.webp, a pack of its own

One .bin a kind: zlib of a uint32 count, count x (variant, level, vertices, indices, height mm, crown radius mm), then per
mesh the vertices as 28 planes of bytes, each a running difference, and the indices as two such planes of differences.
A vertex: place int16x3 / 32767 of twice the crown, the height, the crown; phase of its spray int16; three zeros and the
kind of surface int16 (0 bark, 1 leaf); uv uint16 (leaf / 65535, bark / 2048); normal and inner light int8; the direction
the picture's top points to and freedom in the wind int8. Pictures: leaves.webp (brightness, light let through, wood,
cover), leaves-relief.webp, bark-KIND.webp (brightness, normal x and y).

    python3 tools/plants/pack.py --near DIR examples/atlas/plants    # the leaves of tools/plants/near.cpp, after every new pack

puts DIR/KIND.near and the limbs of tools/plants/wood.cpp, DIR/KIND.wood, behind the meshes of KIND.bin; who does not
know them does not read that far. What DIR lacks of the two stays as KIND.bin has it.
"""
import json, struct, sys, zlib
from pathlib import Path
import numpy as np
from PIL import Image

if sys.argv[1] == "--near":
    for kind in sorted({p.stem for end in ("near", "wood") for p in Path(sys.argv[2]).glob(f"*.{end}")}):
        path = Path(sys.argv[3]) / f"{kind}.bin"
        raw = zlib.decompress(path.read_bytes())
        n, size = struct.unpack("<I", raw[:4])[0], 0
        for i in range(n):
            v, i_ = struct.unpack("<2I", raw[12 + 24 * i:20 + 24 * i])
            size += v * 28 + i_ * 2
        meshes, tail = raw[:4 + 24 * n + size], raw[4 + 24 * n + size:]
        cut = tail.find(b"WOOD" + struct.pack("<I", max(struct.unpack("<I", raw[4 + 24 * i:8 + 24 * i])[0] for i in range(n)) + 1))
        parts = {"near": tail[:cut] if cut >= 0 else tail, "wood": tail[cut:] if cut >= 0 else b""}
        for end in parts:
            if (own := Path(sys.argv[2]) / f"{kind}.{end}").exists():
                parts[end] = own.read_bytes()
        path.write_bytes(zlib.compress(meshes + parts["near"] + parts["wood"], 9))
        print(kind, path.stat().st_size // 1024, "KB")
    sys.exit()

work, out, own = Path(sys.argv[1]), Path(sys.argv[2]), "-" + sys.argv[3] if len(sys.argv) > 3 else ""
meshes, data = json.loads((work / "meshes.json").read_text()), np.fromfile(work / "meshes.f32", "<f4")
get = lambda m, k, n=1: (lambda a: a.reshape(-1, n) if n > 1 else a)(data[m[k][0]:m[k][0] + m[k][1]].astype(np.float64))
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9)
i8 = lambda v: np.clip(np.round(v * 127), -127, 127).astype(np.int8)


def tops(p, uv, n, tri):
    """Where the top of the picture points, vertex by vertex, along the surface."""
    a, b, c = tri.T
    e1, e2, d1, d2 = p[b] - p[a], p[c] - p[a], uv[b] - uv[a], uv[c] - uv[a]
    det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
    det = np.where(np.abs(det) < 1e-12, 1e-12, det)
    down = unit((e2 * d1[:, :1] - e1 * d2[:, :1]) / det[:, None])
    s = np.zeros_like(p)
    for i in (a, b, c):
        np.add.at(s, i, -down)
    return unit(s - n * (s * n).sum(1, keepdims=True))


def sprays(tri, n):
    """The number of the connected piece every vertex belongs to."""
    root = np.arange(n)
    while True:
        low = root[tri].min(1)
        new = root.copy()
        for k in range(3):
            np.minimum.at(new, tri[:, k], low)
        new = new[new]
        if (new == root).all():
            return root
        root = new


def planes(a):
    """Bytes by place in the record, as differences: what zlib likes."""
    b = np.frombuffer(a.tobytes(), np.uint8).reshape(len(a), -1).T
    return np.diff(b, axis=1, prepend=np.zeros((len(b), 1), np.uint8)).astype(np.uint8).tobytes()


kinds = {}
for m in meshes:
    kind, v, l = m["name"].split(".")
    kinds.setdefault(kind, {}).setdefault((int(v), int(l)), []).append(m)
VERTEX = np.dtype([("p", "<i2", 4), ("o", "<i2", 4), ("t", "<u2", 2), ("n", "i1", 4), ("d", "i1", 4)])
for kind, all_ in kinds.items():
    head, body = [], b""
    for (v, l), parts in sorted(all_.items()):
        near = np.concatenate([get(m, "place", 3) for m in all_[v, 1]])       # one size for all levels of a variant
        H, W = near[:, 1].max(), np.percentile(np.hypot(near[:, 0], near[:, 2]), 98)
        # A far level has few large sprays: keep them inside the outline of the near one.
        verts, index, base = [], [], 0
        for m in parts:
            p, n, uv, tri = get(m, "place", 3), unit(get(m, "normal", 3)), get(m, "uv", 2), get(m, "index").astype(np.int64).reshape(-1, 3)
            leaf, r = m["material"] == "foliage", np.zeros(len(p), VERTEX)
            r["p"][:, :3] = np.clip(np.round(p / [2 * W, 2 * H, 2 * W] * 32767), -32767, 32767)
            r["p"][:, 3] = (sprays(tri, len(p)) * 7919 % 32749)
            r["o"][:, 3] = leaf
            r["t"] = np.clip(np.round(uv * (65535 if leaf else 2048)), 0, 65535)
            r["n"] = np.column_stack([i8(n), i8(get(m, "open"))])
            r["d"] = np.column_stack([i8(tops(p, uv, n, tri)), i8(get(m, "sway"))])
            verts.append(r); index.append((tri + base).reshape(-1)); base += len(p)
        r, ix = np.concatenate(verts), np.concatenate(index)
        assert base < 65536
        head.append(struct.pack("<6I", v, l, len(r), len(ix), round(H * 1000), round(W * 1000)))
        body += planes(r) + planes(np.diff(ix, prepend=0).astype("<i2"))
    raw = zlib.compress(struct.pack("<I", len(head)) + b"".join(head) + body, 9)
    (out / f"{kind}.bin").write_bytes(raw)
    print(kind, len(raw) // 1024, "KB", [struct.unpack("<6I", h) for h in head])

pic = lambda n: Image.open(work / f"{n}.webp")
c, s = pic("leaves_colour").convert("RGBA"), pic("leaves_surface").convert("RGB")
Image.merge("RGBA", (c.getchannel(0), s.getchannel(0), s.getchannel(2), c.getchannel(3))).save(out / f"leaves{own}.webp", quality=82, alpha_quality=80, method=6, exact=True)
pic("leaves_normal").convert("RGB").save(out / f"leaves{own}-relief.webp", quality=80, method=6)
for kind in sorted(p.name[:-20] for p in work.glob("*_bark_basecolor.webp")):
    n = pic(f"{kind}_bark_normal").convert("RGB")
    Image.merge("RGB", (pic(f"{kind}_bark_basecolor").convert("L"), n.getchannel(0), n.getchannel(1))).save(out / f"bark-{kind}.webp", quality=80, method=6)
