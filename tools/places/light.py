#!/usr/bin/env python3
"""The light twin of every wreck: what the viewer shows while the whole model is still on its way.

    python3 tools/places/light.py [name ...] [--skins]

models/<name>.glb  ->  models/light/<name>.glb (packed with gzip), some hundreds of kilobytes. Corners that share a cell become one; the
cells are small where a diver looks from (`eye`, `look` and `views` of earth.json) and grow with the distance, so the first look is the
true shape. The largest of what grows on the hull comes along, nearest first.

Also writes `near` of each part into earth.json: the share of the way from `eye` to `look` at which the searchlight reaches the hull.
The camera goes there at once and does not have to know the model. And `whole`: from where all of it is seen in clear water. --skins: surfaces of 256 instead of 1024 for the first seconds.
"""
import gzip
import json
import re
import struct
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
PLACES, SKINS = ROOT / "examples/places", ROOT / "examples/world/wreck"
DAY = 250                                       # metres: above that a wreck is shown by day (places.js)
REACH = 7.                                      # metres from the first look to the nearest plate: under the 9 of the lamp (World.cpp)
CELL, GROW, MOST = .10, .014, 70000             # metres near the look, their growth with every metre from it, triangles at most
HAND = {"titanic-debris": .4}                    # chosen by eye: the third of the plates says nothing about a sheet that lies flat
GROWN = np.dtype([("at", "<f4", 3), ("axes", "<i2", (3, 3)), ("shape", "u1"), ("finish", "u1"), ("tint", "u1", 3), ("none", "u1")])


def read(path):
    """Corners, normals with their fourth byte, rise, triangles, the material of each, all materials, what grows."""
    b = path.read_bytes()
    if b[:2] == b"\x1f\x8b":
        b = gzip.decompress(b)
    n = struct.unpack_from("<I", b, 12)[0]
    j, blob = json.loads(b[20:20 + n]), 28 + n

    def array(i):
        a = j["accessors"][i]
        v, kind = j["bufferViews"][a["bufferView"]], {5120: "i1", 5121: "u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        size, wide = np.dtype(kind).itemsize, {"SCALAR": 1, "VEC3": 3, "VEC4": 4}[a["type"]]
        step = v.get("byteStride", size * wide)
        raw = np.frombuffer(b, kind, count=(a["count"] * step - (step - size * (step // size))) // size, offset=blob + v.get("byteOffset", 0) + a.get("byteOffset", 0)).reshape(a["count"], -1)
        top = {5120: 127., 5121: 255., 5122: 32767., 5123: 65535.}.get(a["componentType"], 1.) if a.get("normalized") else 1.
        return raw / top if top != 1 or kind == "<f4" else raw.astype(float) if wide > 1 else raw
    V, N, R, T, M, at = [], [], [], [], [], 0
    for q in j["nodes"]:
        s, t = np.array(q.get("scale", [1, 1, 1]), float), np.array(q.get("translation", [0, 0, 0]), float)
        for p in j["meshes"][q["mesh"]]["primitives"]:
            v, m, i = array(p["attributes"]["POSITION"]), array(p["attributes"]["NORMAL"]), array(p["indices"])[:, 0].astype(np.int64)
            V.append(v[:, :3] * s + t)
            R.append(v[:, 3] * s[0] if v.shape[1] > 3 else np.zeros(len(v)))
            m = np.concatenate([m[:, :3] / s, m[:, 3:4] if m.shape[1] > 3 else np.zeros((len(m), 1))], 1)
            m[:, :3] /= np.maximum(np.linalg.norm(m[:, :3], axis=1, keepdims=True), 1e-9)
            N.append(m)
            T.append(i.reshape(-1, 3) + at)
            M.append(np.full(len(i) // 3, p.get("material", 0)))
            at += len(v)
    grown, k = np.zeros(0, GROWN), blob + struct.unpack_from("<I", b, 20 + n)[0]
    while k + 8 <= len(b):
        size, kind = struct.unpack_from("<I4s", b, k)
        if kind == b"GROW":
            grown = np.frombuffer(b, GROWN, size // GROWN.itemsize, k + 8)
        k += 8 + size
    return np.concatenate(V), np.concatenate(N), np.concatenate(R), np.concatenate(T), np.concatenate(M), j["materials"], grown


def groups(*keys):
    """The number of the group of equal keys for each row, and how many groups there are."""
    k = np.stack([np.asarray(x, np.int64) for x in keys], 1)
    h = np.zeros(len(k), np.uint64)
    for c in range(k.shape[1]):
        h = (h ^ k[:, c].astype(np.uint64)) * np.uint64(0x9E3779B97F4A7C15)
        h ^= h >> np.uint64(29)
    _, i = np.unique(h, return_inverse=True)
    return i, int(i.max()) + 1


def simplify(v, n, rise, t, m, looks, bend):
    far = np.min([np.linalg.norm(v - q, axis=1) * (1 if i == 0 else 2.5) for i, q in enumerate(looks)], 0)          # the first look is what everybody sees first
    level = np.clip(np.round(np.log2(np.maximum(CELL, far * GROW + far * far * bend) / CELL)), 0, 5).astype(int)
    c = np.floor(v / (CELL * 2. ** level)[:, None]).astype(np.int64)
    of, many = groups(level, c[:, 0], c[:, 1], c[:, 2])
    share = np.bincount(of, minlength=many)
    at = np.stack([np.bincount(of, v[:, k], many) / share for k in range(3)], 1)
    a = of[t]
    keep = (a[:, 0] != a[:, 1]) & (a[:, 1] != a[:, 2]) & (a[:, 0] != a[:, 2])
    t, m, a = t[keep], m[keep], a[keep]
    # Sheets that fall together become one, of the material that has most of them there: patches of all kinds would look like camouflage.
    s = np.sort(a, 1)
    g, sheets = groups(s[:, 0], s[:, 1], s[:, 2])
    area = np.linalg.norm(np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]]), axis=1)
    kinds = int(m.max()) + 1
    whole = np.stack([np.bincount(of[t[:, 0]], area * (m == k), many) for k in range(kinds)], 1)      # of each cell
    order = np.lexsort((-whole[a[:, 0], m] - whole[a[:, 1], m] - whole[a[:, 2], m], g))
    first = order[np.concatenate([[True], np.diff(g[order]) > 0])]
    t, m, a = t[first], m[first], a[first]
    # A corner keeps its own normal on each side of an edge and in each material.
    flat = t.ravel()
    side = np.argmax(np.abs(n[flat, :3]), 1) * 2 + (np.take_along_axis(n[flat, :3], np.argmax(np.abs(n[flat, :3]), 1)[:, None], 1)[:, 0] > 0)
    own, count = groups(a.ravel(), np.repeat(m, 3), side)
    weight = np.maximum(np.bincount(own, minlength=count), 1)
    N = np.stack([np.bincount(own, n[flat, k], count) / weight for k in range(4)], 1)
    N[:, :3] /= np.maximum(np.linalg.norm(N[:, :3], axis=1, keepdims=True), 1e-9)
    P = np.zeros((count, 3))
    P[own] = at[a.ravel()]
    return P, N, np.bincount(own, rise[flat], count) / weight, own.reshape(-1, 3), m


def write(path, v, n, rise, t, m, mats, grown):
    blob, views, access, prims = bytearray(), [], [], []
    low, high = v.min(0), v.max(0)
    mid, s = (low + high) / 2, float(max((high - low).max() / 2, np.abs(rise).max()) / 32767)

    def view(data, step=0):
        views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data), **({"byteStride": step} if step else {})))
        blob.extend(data + b"\0" * (-len(data) % 4))
        return len(views) - 1
    for k in np.unique(m):
        whole = t[m == k]
        whole = whole[np.argsort(whole.min(1), kind="stable")]
        while len(whole):
            many = min(len(whole), 21800)                                       # never more than 65535 corners
            used, ix = np.unique(whole[:many], return_inverse=True)
            whole = whole[many:]
            P, N = np.zeros((len(used), 4), "<i2"), np.zeros((len(used), 4), "i1")
            P[:, :3], P[:, 3] = np.round((v[used] - mid) / s), np.round(rise[used] / s)
            N[:] = np.round(n[used] * 127)
            i = len(access)
            access += [dict(bufferView=view(P.tobytes(), 8), componentType=5122, count=len(used), type="VEC3", min=P[:, :3].min(0).tolist(), max=P[:, :3].max(0).tolist()),
                       dict(bufferView=view(N.tobytes(), 4), componentType=5120, normalized=True, count=len(used), type="VEC3"),
                       dict(bufferView=view(ix.astype("<u2").tobytes()), componentType=5123, count=ix.size, type="SCALAR")]
            prims.append(dict(attributes=dict(POSITION=i, NORMAL=i + 1), indices=i + 2, material=int(k)))
    text = json.dumps(dict(asset=dict(version="2.0", generator="tools/places/light.py"), extensionsUsed=["KHR_mesh_quantization"], extensionsRequired=["KHR_mesh_quantization"], scene=0, scenes=[dict(nodes=[0])],
                           nodes=[dict(mesh=0, scale=[s] * 3, translation=mid.tolist())], meshes=[dict(primitives=prims)], materials=mats, accessors=access, bufferViews=views, buffers=[dict(byteLength=len(blob))]), separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    out = struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(blob), b"BIN\0") + bytes(blob)
    if len(grown):
        out += struct.pack("<I4s", grown.nbytes, b"GROW") + grown.tobytes()
    path.parent.mkdir(exist_ok=True)
    path.write_bytes(gzip.compress(struct.pack("<4sII", b"glTF", 2, len(out) + 12) + out, 9, mtime=0))


def nearer(v, eye, look):
    """How far to go from `eye` to `look` until most of what is in the middle of the picture is within the lamp's reach, never through a plate."""
    ray, best = (look - eye) / np.linalg.norm(look - eye), (1e9, 0)      # of the plates in the middle of the picture a third is near enough, and none too near
    for k in range(0, 96, 2):
        if np.linalg.norm(look - eye) * (1 - k / 100) < 6.5:
            break
        r = v - eye - (look - eye) * k / 100
        far = np.maximum(np.linalg.norm(r, axis=1), 1e-6)
        ahead = far[r @ ray > .94 * far]                                        # 20 degrees round the middle
        if far.min() < 1.2:
            break
        if len(ahead) > len(v) * 2e-5:
            if best[1] and np.percentile(ahead, 8) < REACH * .55:
                break
            best = min(best, (max(np.percentile(ahead, 30), REACH), k))
    return best[1] / 100


def afar(v, eye):
    """From where one sees all of it in clear water: as far as it is long, on the side of the first look, never in line with the keel."""
    low, high = np.percentile(v, 1, axis=0), np.percentile(v, 99, axis=0)
    middle, half = (low + high) / 2, max(np.hypot(*(high - low)[[0, 2]]) / 2, 4.)
    way = (eye - middle)[[0, 2]] / half
    way = way / max(np.linalg.norm(way), 1e-6)
    way[0] = np.copysign(max(abs(way[0]), .62), way[0] or 1)                  # x: across the ship
    way *= min(half * 1.4, 140) / np.linalg.norm(way)
    at = np.array([middle[0] + way[0], max(high[1], 2) + np.linalg.norm(way) * .22, middle[2] + way[1]])
    return {"eye": [round(float(x), 1) for x in at], "look": [round(float(x), 1) for x in (middle[0], max(low[1], 0) * .5 + high[1] * .4, middle[2])]}


def main():
    names, file = [a for a in sys.argv[1:] if not a.startswith("-")], PLACES / "earth.json"
    text = file.read_text()
    parts = [dict(q, deep=p["depthM"] > DAY) for p in json.loads(text)["places"] for q in p.get("parts", []) if q.get("model")]
    for path in sorted((PLACES / "models").glob("*.glb")):
        if names and path.stem not in names:
            continue
        v, n, rise, t, m, mats, grown = read(path)
        looks, solid = [], v[np.unique(t[~np.isin(m, [i for i, q in enumerate(mats) if q.get("extras", {}).get("finish") == 16])])]
        for q in parts:
            if q["model"] != path.stem:
                continue
            eye, look = np.array(q["eye"], float), np.array(q["look"], float)
            share = HAND.get(path.stem) or nearer(solid, eye, look) if q["deep"] else 0.          # by daylight one sees it whole from where the record says
            looks += [eye + (look - eye) * share] + [np.array(w["look"], float) for w in q.get("views", [])]
            q["near"], q["whole"] = share, afar(solid, eye)
        bend = 0.
        while True:
            out = simplify(v, n, rise, t, m, looks or [v.mean(0)], bend)
            if len(out[3]) <= MOST:
                break
            bend = max(bend * 1.25, 2e-5)
        if len(grown):
            size = np.abs(grown["axes"].astype(float)).sum(2).max(1) / 8192
            far = np.min([np.linalg.norm(grown["at"] - q, axis=1) for q in looks or [v.mean(0)]], 0)
            grown = grown[np.sort(np.argsort(-size / (far + 6))[:3500])]
        write(PLACES / "models/light" / path.name, *out, mats, grown)
        print(f"{path.stem:22s}{len(t):9d} -> {len(out[3]):6d} triangles, bend {bend:.5f}, {(PLACES / 'models/light' / path.name).stat().st_size // 1000:4d} KB, near {[q['near'] for q in parts if q['model'] == path.stem]}", flush=True)
    # `near` goes into the file as text: the rest of it keeps its lines.
    at = 0
    for q in parts:
        if "near" not in q:
            continue
        found = re.compile(r'"look": \[[^\]]*\](, "near": [\d.]+)?(, "whole": \{[^}]*\})?').search(text, text.index('"model": "' + q["model"] + '"', at))
        at = found.start()
        text = text[:at] + re.sub(r', "near": .*$', "", found[0]) + f', "near": {q["near"]:g}, "whole": {json.dumps(q["whole"])}' + text[found.end():]
    file.write_text(text)
    if "--skins" in sys.argv:
        from PIL import Image
        for path in sorted(SKINS.glob("*_*.webp")):
            if path.stem.endswith("_small"):
                continue
            whole = Image.open(path).convert("RGBA")                             # 1024 x 2048: every level under the one before
            small = whole.crop((0, whole.height - 512, 256, whole.height))
            small.save(path.with_name(path.stem + "_small.webp"), quality=88, method=6, exact=True, alpha_quality=92)


main()
