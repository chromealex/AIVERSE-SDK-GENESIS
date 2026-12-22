#!/usr/bin/env python3
"""Grass of the world viewer from the plants of AIVERSE Terra: every blade of a tuft becomes a ribbon.

    python3 tools/world/grass.py OUT/grass.bin PLANTS     # PLANTS: savanna-tussock.glb, savanna-lawn.glb, meadow-grass.glb ...

Three levels for every tuft: fewer blades, each wider, so a meadow keeps its cover while its triangles fall. No pictures:
the brightness of Terra's blade goes into the vertices, the colour comes from the place.
File: 'GRS1', number of tufts; then for each: kind, height (float), 3 x (vertices, indices), then vertices (20 bytes:
float3 position, normal as 3 bytes + how far up the tuft, brightness, dryness, sway, transmission) and uint16 indices, level by level.
"""
import io, json, struct, sys
import numpy as np
from PIL import Image

TYPE = {5126: np.float32, 5125: np.uint32, 5123: np.uint16, 5121: np.uint8}
WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
# file, tufts of it, kind (0 low lawn, 1 tussock, 2 green meadow), blades by level, width by level
SETS = [("savanna-lawn", 3, 0, (150, 60, 16), (1.5, 2.6, 6.0)), ("savanna-tussock", 3, 1, (320, 100, 26), (1.4, 2.7, 6.0)), ("meadow-grass", 3, 2, (320, 100, 26), (1.4, 2.7, 6.0))]
ROWS = (5, 4, 3)


def tuft(j, blob, mesh, counts, widths, rng, light):
    def read(i):
        a = j["accessors"][i]; v = j["bufferViews"][a["bufferView"]]
        return np.frombuffer(blob, TYPE[a["componentType"]], a["count"] * WIDE[a["type"]], v.get("byteOffset", 0) + a.get("byteOffset", 0)).reshape(a["count"], -1)
    p = mesh["primitives"][0]; at = p["attributes"]
    pos, nrm, uv, dry, sway = read(at["POSITION"]), read(at["NORMAL"]), read(at["TEXCOORD_0"]), read(at["_DRY"])[:, 0], read(at["_SWAY"])[:, 0]
    tri = read(p["indices"]).reshape(-1, 3).astype(np.int64)
    root = np.arange(len(pos))
    while True:                                                     # connected blades
        low = np.minimum.reduce([root[tri[:, 0]], root[tri[:, 1]], root[tri[:, 2]]]); new = root.copy()
        for k in range(3): np.minimum.at(new, tri[:, k], low)
        new = new[new]
        if (new == root).all(): break
        root = new
    order = np.argsort(root, kind="stable"); cuts = np.flatnonzero(np.diff(root[order])) + 1
    h, w = light.shape[:2]; top = float(pos[:, 1].max()); blades = []
    for part in np.split(order, cuts):
        v = np.round(uv[part, 1], 4); rows = []
        for y in np.unique(v):
            q = part[v == y]; a, b = q[np.argmin(uv[q, 0])], q[np.argmax(uv[q, 0])]; mid = pos[q].mean(0); half = (pos[b] - pos[a]) / 2
            c = light[min(h - 1, int(y * h)), np.clip((uv[q, 0] * w).astype(int), 0, w - 1)].mean(0)
            rows.append((mid, half, nrm[q].mean(0), c, dry[q].mean(), sway[q].mean()))
        if len(rows) < 3: continue
        if rows[0][0][1] > rows[-1][0][1]: rows.reverse()
        long = sum(np.linalg.norm(rows[i + 1][0] - rows[i][0]) for i in range(len(rows) - 1)); wide = max(np.linalg.norm(r[1]) for r in rows)
        blades.append((long * max(wide, 1e-4), rows))
    size = np.array([b[0] for b in blades]); out = []
    rank = np.argsort(-size * rng.uniform(.35, 1, len(size)))       # large blades first, but not only them
    for count, width, keep in zip(counts, widths, ROWS):
        chosen = [blades[i][1] for i in rank[:count]]; vs, ix = [], []
        for rows in chosen:
            steps = np.linspace(0, len(rows) - 1, keep); base = len(vs)
            for n, s in enumerate(steps):
                i = min(int(s), len(rows) - 2); f = s - i; m, half, no, c, d, sw = (rows[i][k] * (1 - f) + rows[i + 1][k] * f for k in range(6))
                no = no / max(np.linalg.norm(no), 1e-6); pack = lambda x: int(np.clip(round(x * 255), 0, 255))
                last = n == keep - 1
                for side in ((0,) if last else (-1, 1)):
                    vs.append(struct.pack("<3f8B", *(m + half * side * width), *(pack(x * .5 + .5) for x in no), pack(max(m[1], 0) / top), pack(c[0]), pack(d), pack(sw), pack(c[1])))
            for n in range(keep - 1):
                a = base + n * 2
                ix += [a, a + 1, a + 2] if n == keep - 2 else [a, a + 1, a + 2, a + 1, a + 3, a + 2]
        out.append((vs, ix))
    return top, out


def main():
    to, plants = sys.argv[1:3]; rng = np.random.default_rng(7); done = []
    for name, number, kind, counts, widths in SETS:
        raw = open(f"{plants}/{name}.glb", "rb").read(); n = struct.unpack("<I", raw[12:16])[0]; j = json.loads(raw[20:20 + n]); blob = raw[28 + n:]
        def picture(i):
            v = j["bufferViews"][j["images"][j["textures"][i]["source"]]["bufferView"]]; o = v.get("byteOffset", 0); return np.asarray(Image.open(io.BytesIO(blob[o:o + v["byteLength"]])).convert("RGB"), np.float32) / 255
        m = j["materials"][0]; col = picture(m["pbrMetallicRoughness"]["baseColorTexture"]["index"]).mean(2) ** 2.2; surface = picture(m["pbrMetallicRoughness"]["metallicRoughnessTexture"]["index"])[..., 0]
        if surface.shape != col.shape: surface = np.asarray(Image.fromarray((surface * 255).astype("uint8")).resize(col.shape[::-1]), np.float32) / 255
        light = np.stack([np.clip(col / max(np.percentile(col, 90), 1e-3), 0, 1), surface], 2)
        for mesh in [x for x in j["meshes"] if x["name"].endswith(".0")][:number]:
            top, levels = tuft(j, blob, mesh, counts, widths, rng, light); done.append((kind, top, levels)); print(mesh["name"], f"{top:.2f} m", [len(i) // 3 for _, i in levels])
    with open(to, "wb") as f:
        f.write(b"GRS1" + struct.pack("<I", len(done)))
        for kind, top, levels in done:
            f.write(struct.pack("<If6I", kind, top, *(x for v, i in levels for x in (len(v), len(i)))))
            for v, i in levels: f.write(b"".join(v)); f.write(np.asarray(i, "<u2").tobytes()); f.write(b"\0" * (len(i) * 2 % 4))


main()
