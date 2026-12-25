#!/usr/bin/env python3
"""Lakes of the Earth for the heights of the viewer (examples/planet/Heights.h).

  pip install numpy rasterio pillow
  python3 tools/globe/earth_lakes.py CACHE

Reads the outlines of Natural Earth (ne_10m_lakes, public domain) and the open tiles of heights (docs/globe.md), writes
examples/atlas/heights/lakes.bin: where a lake lies and how high it stands. Heights were measured as the surface of the water, so what is within
two metres and a half of that level near the outline is the lake, and its shore is as fine as the heights are. The outline alone is a kilometre off.
Of lakes whose bed is in the heights instead (the Great Lakes, reservoirs younger than the survey) all that lies lower belongs to them.

lakes.bin: u32 count of blocks; for each x, y (u8, tiles of zoom 8); then zlib: for each block 15 levels (f32, metres; 1e4 added where the bed was
measured or the water was not, 2e4 where the lake seldom freezes), 256 u8 how many runs each row has, then the runs: the column where one begins and its number, u8 both. Number 0: no
lake (every row begins with it), else 1 + place of the level, 16 more well inside the outline.
"""
import io, json, math, struct, sys, urllib.request, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image
from rasterio.features import rasterize
from rasterio.transform import Affine

OUT = Path(__file__).resolve().parents[2] / "examples/atlas/heights/lakes.bin"
SHAPES = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/ne_10m_lakes.geojson"
TILES = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{}/{}/{}.png"
# Levels known better than the tiles tell them, for lakes with a measured bed or a surface of several surveys; metres.
KNOWN = {"Lake Superior": 183, "Lake Michigan": 176, "Lake Huron": 176, "Georgian Bay": 176, "Lake Erie": 174, "Lake Ontario": 75, "Lake Saint Clair": 175,
         "Caspian Sea": -27, "Dead Sea": -411}
# Deep or wide lakes that stay open when the land around them is long white.
OPEN = {"Lake Superior", "Lake Michigan", "Lake Huron", "Georgian Bay", "Lake Erie", "Lake Ontario", "Lake Baikal", "Baikal", "Lake Onega", "Onega", "Caspian Sea",
        "Issyk-Kul", "Vattern", "Vättern", "Vanern", "Vänern", "Lake Geneva", "Lake Constance", "Crater Lake", "Lake Tahoe"}
# Lakes the sea reaches or that have the water of the sea already (Heights::ladoga).
LEFT = {"Lake Ladoga", "Lake Maracaibo", "Lake Pontchartrain", "Lagoa dos Patos"}
SIZE = 65536


def fetched(url, path):
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(url, timeout=60) as r:
            data = r.read()
        path.write_bytes(data)
    return path.read_bytes()


def main():
    cache = Path(sys.argv[1]); shapes = json.loads(fetched(SHAPES, cache / "ne_10m_lakes.geojson"))["features"]

    def merc(ring):
        r = np.array(ring, float)[:, :2]; s = np.sin(np.radians(np.clip(r[:, 1], -85, 85)))
        return np.stack([(r[:, 0] + 180) / 360, .5 - np.log((1 + s) / (1 - s)) / (4 * np.pi)], 1) * SIZE

    def heights(x, y):
        rgb = np.asarray(Image.open(io.BytesIO(fetched(TILES.format(8, x, y), cache / f"8/{x}/{y}.png"))).convert("RGB")).astype(np.float32)
        return rgb[..., 0] * 256 + rgb[..., 1] + rgb[..., 2] / 256 - 32768

    found = {f['properties'].get(k) for f in shapes for k in ('name', 'name_en')}; print('open:', sorted(OPEN & found))
    lakes = []
    for f in shapes:
        g, name = f["geometry"], f["properties"].get("name_en") or f["properties"].get("name") or ""
        polys = [[merc(r) for r in p] for p in (g["coordinates"] if g["type"] == "MultiPolygon" else [g["coordinates"]])]
        if name in LEFT or f["properties"].get("name") in LEFT:
            continue
        lakes.append((name, f["properties"].get("name") or "", polys))
    boxes = []
    for _, _, polys in lakes:
        a = np.concatenate([p[0] for p in polys]); boxes.append((*(np.floor(a.min(0)).astype(int) - 5), *(np.ceil(a.max(0)).astype(int) + 5)))
    keys = {(x, y) for x0, y0, x1, y1 in boxes for x in range(x0 >> 8, (x1 >> 8) + 1) for y in range(y0 >> 8, (y1 >> 8) + 1)}
    with ThreadPoolExecutor(16) as pool:
        relief = dict(zip(sorted(keys), pool.map(lambda k: heights(*k), sorted(keys))))
    print(len(lakes), "lakes,", len(keys), "tiles", flush=True)

    def grown(m, n, shrink=False):
        m = ~m if shrink else m.copy()
        for _ in range(n):
            q = m.copy(); q[1:] |= m[:-1]; q[:-1] |= m[1:]; q[:, 1:] |= m[:, :-1]; q[:, :-1] |= m[:, 1:]; m = q
        return ~m if shrink else m

    blocks, levels, listed = {}, {}, []
    order = sorted(range(len(lakes)), key=lambda i: -(boxes[i][2] - boxes[i][0]) * (boxes[i][3] - boxes[i][1]))
    for i in order:
        (name, short, polys), (x0, y0, x1, y1) = lakes[i], boxes[i]
        shape = (y1 - y0, x1 - x0); at = Affine(1, 0, x0, 0, 1, y0)
        inside = rasterize([{"type": "Polygon", "coordinates": [r.tolist() for r in p]} for p in polys], shape, transform=at, dtype="uint8") > 0
        if inside.sum() < 3:
            inside = rasterize([{"type": "Polygon", "coordinates": [r.tolist() for r in p]} for p in polys], shape, transform=at, dtype="uint8", all_touched=True) > 0
        big = np.zeros(((y1 >> 8) - (y0 >> 8) + 1, (x1 >> 8) - (x0 >> 8) + 1, 256, 256), np.float32)
        for ty in range(big.shape[0]):
            for tx in range(big.shape[1]):
                big[ty, tx] = relief[(x0 >> 8) + tx, (y0 >> 8) + ty]
        h = big.transpose(0, 2, 1, 3).reshape(big.shape[0] * 256, -1)[y0 - (y0 >> 8 << 8):, x0 - (x0 >> 8 << 8):][:shape[0], :shape[1]]
        core = grown(inside, 2, True); core = core if core.sum() > 8 else inside; seen = h[core]
        known = KNOWN.get(name, KNOWN.get(short)); level = float(known if known is not None else np.median(seen))
        flat = float((np.abs(seen - level) < 2.5).mean()); bed = known is not None and name not in ("Caspian Sea",)
        near = 3
        if not bed and flat < .35:         # a survey that did not see the water, or one made before the dam: what lies low within the outline is the lake
            low, level = (float(v) for v in np.percentile(seen, (25, 75))); level = float(round(level)); bed, near = True, 1
            if level - low > 60:
                listed.append((name, round(level), round(level - low), int(inside.sum()))); continue
        if known is None and abs(level) < 3:
            continue                       # a lagoon: the sea stands in it
        body, inner = grown(inside, near), grown(inside, 2, True)
        for ty in range(y0 >> 8, (y1 >> 8) + 1):
            for tx in range(x0 >> 8, (x1 >> 8) + 1):
                a, b = max(ty * 256, y0), min(ty * 256 + 256, y1); c, d = max(tx * 256, x0), min(tx * 256 + 256, x1)
                if a >= b or c >= d:
                    continue
                cut = body[a - y0:b - y0, c - x0:d - x0]
                if not cut.any():
                    continue
                own = levels.setdefault((tx, ty), []); tag = level + (1e4 if bed else 0) + (2e4 if name in OPEN or short in OPEN else 0)
                if tag not in own:
                    if len(own) == 15:
                        continue
                    own.append(tag)
                block = blocks.setdefault((tx, ty), np.zeros((256, 256), np.uint8)); part = block[a - ty * 256:b - ty * 256, c - tx * 256:d - tx * 256]
                free = cut & (part == 0); part[free] = own.index(tag) + 1 + 16 * inner[a - y0:b - y0, c - x0:d - x0][free]
    keys = sorted(blocks)

    def packed(k):
        counts, runs = bytearray(), bytearray()
        for row in blocks[k]:
            at = np.flatnonzero(np.diff(row.astype(int), prepend=0)); counts.append(len(at))
            for i in at:
                runs += bytes((i, row[i]))
        return struct.pack("<15f", *(levels[k] + [0] * (15 - len(levels[k])))) + counts + runs
    body = b"".join(packed(k) for k in keys)
    OUT.write_bytes(struct.pack("<I", len(keys)) + b"".join(struct.pack("<BB", *k) for k in keys) + zlib.compress(body, 9))
    print(len(body) // 1024, "KB unpacked")
    print(len(keys), "blocks,", OUT.stat().st_size // 1024, "KB; left out:", len(listed), sorted(listed, key=lambda q: -q[3])[:25])


main()
