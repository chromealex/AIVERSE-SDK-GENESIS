#!/usr/bin/env python3
"""Data for the Earth's real heights: what examples/atlas/heights.js and genesis_globe need beside the open tiles.

  pip install numpy pillow rasterio
  python3 tools/globe/earth_heights.py CACHE [--only ice,dry,geoid,base,summits]

CACHE keeps downloads (about 2 GB) and holds land-10m.json of the npm package world-atlas 2 (Natural Earth,
public domain) and egm, a folder where `npm i egm96-universal@1` was run. Writes:
  planets/earth-relief.bin    the coarse map, 2048 x 1024, coded like height.bin: averages of the open tiles
  atlas/heights/heights.json  index of the ice, water levels, surveyed summits and deeps
  atlas/heights/dry.bin       where ground lies below the sea level and is still not the sea
  atlas/heights/ice/*.bin     the surface of the Antarctic and Greenland ice, 2 km: the open tiles hold the rock under it
  atlas/heights/geoid.bin     the sea level over the ellipsoid (EGM96) north of 50 degrees: the open tiles give
                              ArcticDEM over the ellipsoid, up to 70 m off

Heights: AWS Terrain Tiles (SRTM, 3DEP, EU-DEM, ArcticDEM, GMTED2010, ETOPO1 and others, docs/globe.md),
Copernicus DEM GLO-90 for the ice.
"""
import argparse, io, json, math, struct, time, urllib.request, zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2] / "examples"
RELIEF, OUT = ROOT / "planets" / "earth-relief.bin", ROOT / "atlas" / "heights"
TILES = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium"
GLO = "https://copernicus-dem-90m.s3.amazonaws.com"
DEG = 6371000 * math.pi / 180
STEP, CHUNK = 2000, 256                      # of the ice, metres and samples
NONE = -32768

# Heights by survey. A 30 m grid cuts a sharp summit by 5 to 130 m, a 2 km one fills a deep by 100 m.
SUMMITS = [
    ("Everest", 27.98806, 86.92528, 8849), ("K2", 35.8825, 76.5133, 8611), ("Kangchenjunga", 27.7025, 88.1467, 8586),
    ("Lhotse", 27.9617, 86.9333, 8516), ("Makalu", 27.8892, 87.0886, 8485), ("Cho Oyu", 28.0942, 86.6608, 8188),
    ("Dhaulagiri", 28.6983, 83.4875, 8167), ("Manaslu", 28.5494, 84.5597, 8163), ("Nanga Parbat", 35.2375, 74.5892, 8126),
    ("Annapurna", 28.5961, 83.8203, 8091), ("Gasherbrum I", 35.7244, 76.6964, 8080), ("Broad Peak", 35.8106, 76.5681, 8051),
    ("Shishapangma", 28.3525, 85.7797, 8027), ("Ama Dablam", 27.8611, 86.8611, 6812), ("Kailash", 31.0672, 81.3125, 6638),
    ("Aconcagua", -32.6532, -70.0109, 6961), ("Huascaran", -9.1217, -77.6042, 6768), ("Chimborazo", -1.4692, -78.8175, 6263),
    ("Cotopaxi", -0.6806, -78.4378, 5897), ("Fitz Roy", -49.2713, -73.0433, 3405),
    ("Denali", 63.0692, -151.0070, 6190), ("Logan", 60.5672, -140.4053, 5959), ("Pico de Orizaba", 19.0303, -97.2681, 5636),
    ("Whitney", 36.5786, -118.2920, 4421), ("Rainier", 46.8529, -121.7604, 4392), ("Mauna Kea", 19.8207, -155.4681, 4207),
    ("Kilimanjaro", -3.0758, 37.3533, 5895), ("Mount Kenya", -0.1508, 37.3075, 5199), ("Toubkal", 31.0600, -7.9150, 4167),
    ("Table Mountain", -33.9575, 18.4031, 1085), ("Teide", 28.2723, -16.6422, 3715),
    ("Elbrus", 43.3525, 42.4378, 5642), ("Kazbek", 42.6970, 44.5180, 5054), ("Ararat", 39.7019, 44.2983, 5137),
    ("Damavand", 35.9517, 52.1097, 5609), ("Belukha", 49.8069, 86.5897, 4506), ("Klyuchevskaya", 56.0560, 160.6420, 4750),
    ("Mont Blanc", 45.8326, 6.8652, 4806), ("Matterhorn", 45.9764, 7.6586, 4478), ("Monte Rosa", 45.9369, 7.8668, 4634),
    ("Eiger", 46.5776, 8.0053, 3967), ("Jungfrau", 46.5368, 7.9626, 4158), ("Grossglockner", 47.0742, 12.6939, 3798),
    ("Zugspitze", 47.4211, 10.9853, 2962), ("Etna", 37.7510, 14.9934, 3357), ("Olympus", 40.0816, 22.3494, 2918),
    ("Mulhacen", 37.0534, -3.3112, 3479), ("Aneto", 42.6311, 0.6567, 3404), ("Triglav", 46.3783, 13.8367, 2864),
    ("Galdhopiggen", 61.6364, 8.3125, 2469), ("Ben Nevis", 56.7969, -5.0036, 1345), ("Narodnaya", 65.0350, 60.1150, 1895),
    ("Fuji", 35.3606, 138.7274, 3776), ("Kinabalu", 6.0750, 116.5583, 4095), ("Puncak Jaya", -4.0789, 137.1583, 4884),
    ("Aoraki / Mount Cook", -43.5950, 170.1419, 3724), ("Kosciuszko", -36.4559, 148.2636, 2228),
    ("Vinson", -78.5254, -85.6171, 4892),
]
# Greenaway 2021 (Challenger), Bongiovanni 2021 (Brownson, Meteor, Java, Molloy), Stewart & Jamieson 2019 (Horizon), stations of cruise SO250 of 2016 (Kuril-Kamchatka).
DEEPS = [("Challenger Deep", 11.3717, 142.5883, -10935), ("Horizon Deep", -23.2583, -174.7267, -10816),
         ("Kuril-Kamchatka Trench", 44.2067, 150.6005, -9540), ("Brownson Deep", 19.7120, -67.3110, -8378),
         ("Meteor Deep", -55.2245, -26.1705, -8265), ("Java Trench", -11.1290, 114.9420, -7187),
         ("Molloy Deep", 79.1940, 2.7060, -5551)]
# Water that is not at the sea level: where (Natural Earth's hole or a box), how high it stood when it was measured.
CASPIAN, DEADSEA = -27.0, -411.0

# Where land lies below the sea level: south, north, west, east. Elsewhere a depth inside the coastline is a fjord.
LOWLANDS = [(50.8, 54.9, 2.5, 9.8), (52.2, 53.6, -.6, .6), (43.9, 45.8, 11.6, 13.0), (53.9, 54.5, 18.8, 19.6), (28.5, 31.6, 23, 32.6), (33, 34.8, 5.8, 9),
            (27.3, 28.2, -13.2, -12.2), (29.8, 33.3, 35, 35.8), (10.8, 15.2, 39.8, 42.8), (36.3, 49.5, 44.5, 55.5), (39.5, 42.2, 56, 59.5),
            (42, 43.4, 88, 91.5), (31.6, 37, -118, -114.8), (-49.9, -49.1, -69, -67.8), (-42.9, -38.3, -64.6, -62.3), (-40.8, -40, -65.8, -64.7),
            (-30.2, -27, 136, 138.7), (18.3, 18.75, -72.1, -71.2), (29.5, 30.4, -90.9, -89.6), (37.7, 38.5, -122, -121.1), (34.9, 35.3, 136.5, 136.95),
            (-6.4, -5.6, -81.1, -80.4), (9.2, 9.9, 76.25, 76.6)]


def fetch(url, path):
    if path.exists():
        return path.read_bytes()
    for k in range(5):
        try:
            data = urllib.request.urlopen(url, timeout=60).read()
            break
        except Exception:
            if k == 4:
                raise
            time.sleep(1 + k)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return data


class Tiles:
    def __init__(self, cache):
        self.cache = cache

    def tile(self, z, x, y):
        a = np.asarray(Image.open(io.BytesIO(fetch(f"{TILES}/{z}/{x}/{y}.png", self.cache / f"t{z}" / f"{x}_{y}.png"))).convert("RGB")).astype(np.float32)
        return a[..., 0] * 256 + a[..., 1] + a[..., 2] / 256 - 32768

    def many(self, z, keys):
        with ThreadPoolExecutor(24) as pool:
            yield from zip(keys, pool.map(lambda k: self.tile(z, *k), keys))


def zigzag(v):
    """Rows as differences, low and high bytes apart, zlib: the coding of height.bin."""
    d = np.diff(v.astype(np.int32), axis=1, prepend=0).astype(np.int16).astype(np.int32)
    u = ((d << 1) ^ (d >> 15)) & 0xffff
    return zlib.compress((u & 255).astype(np.uint8).tobytes() + (u >> 8).astype(np.uint8).tobytes(), 9)


def polygons(cache):
    t = json.load(open(cache / "land-10m.json"))
    s, o = t["transform"]["scale"], t["transform"]["translate"]
    arcs = [np.cumsum(np.array(a), 0) * s + o for a in t["arcs"]]
    ring = lambda r: np.concatenate([arcs[i] if i >= 0 else arcs[~i][::-1] for i in r]).tolist()
    out = []
    def walk(g):
        if g["type"] == "GeometryCollection":
            for x in g["geometries"]:
                walk(x)
        else:
            for p in ([g["arcs"]] if g["type"] == "Polygon" else g["arcs"]):
                out.append([ring(r) for r in p])
    walk(t["objects"]["land"])
    return out


def inside(ring, lat, lon):
    r = np.array(ring); x, y = r[:, 0], r[:, 1]; x2, y2 = np.roll(x, 1), np.roll(y, 1)
    c = (y > lat) != (y2 > lat)
    return np.count_nonzero(lon < (x2 - x)[c] * (lat - y[c]) / (y2 - y)[c] + x[c]) % 2 == 1


# ---- the ice: distance from the pole times the direction of the longitude --------------------------------
def polar(lat, lon):
    r = (90 - np.abs(lat)) * DEG
    a = np.radians(lon)
    return r * np.sin(a), r * np.cos(a)


def ice(cache, polys):
    import rasterio
    from rasterio.enums import Resampling
    from rasterio.io import MemoryFile
    from rasterio.features import rasterize
    from rasterio.transform import from_origin
    names = fetch(f"{GLO}/tileList.txt", cache / "glo90.txt").decode().split()
    green = next(p for p in polys if inside(p[0], 72, -40))
    greenland = rasterize([{"type": "Polygon", "coordinates": green}], (2700, 7200), transform=from_origin(-75, 85, .01, .01), all_touched=True)
    chunks, half = {}, 14                     # chunks -14 .. 13, enough for 30 degrees and more
    n = 2 * half * CHUNK
    for pole, tag in ((-1, "s"), (1, "n")):
        keep = []
        for name in names:
            p = name.split("_"); la = int(p[4][1:]) * (1 if p[4][0] == "N" else -1); lo = int(p[6][1:]) * (1 if p[6][0] == "E" else -1)
            if (la < -60) if pole < 0 else (59 <= la < 84 and -74 <= lo < -10 and greenland[int((85 - la - 1) * 100):int((85 - la) * 100), int((lo + 75) * 100):int((lo + 76) * 100)].any()):
                keep.append((name, la, lo))
        def read(job):
            name, la, lo = job; path = cache / "glo90" / (name + ".npy")
            if path.exists():
                return job, np.load(path)
            # The overviews stand at the head of the file: 300 rows a degree without the other megabyte.
            for size in (150000, 400000, None):
                q = urllib.request.Request(f"{GLO}/{name}/{name}.tif", headers={"Range": f"bytes=0-{size}"} if size else {})
                for k in range(5):
                    try:
                        data = urllib.request.urlopen(q, timeout=60).read()
                        break
                    except Exception:
                        if k == 4:
                            raise
                        time.sleep(1 + k)
                try:
                    with MemoryFile(data) as m, m.open(overview_level=1) as d:
                        a = d.read(1, out_shape=(60, max(4, d.width * 60 // d.height)), resampling=Resampling.average)
                    break
                except rasterio.errors.RasterioError:
                    if not size:
                        raise
            path.parent.mkdir(parents=True, exist_ok=True); np.save(path, a.astype(np.float32)); return job, a
        grid = np.full((n, n), NONE, np.int16)
        # Every sample of the grid knows its degree cell; the cells are filled one by one.
        g = (np.arange(n) - n // 2) * STEP
        gx, gy = np.meshgrid(g, g); r = np.hypot(gx, gy) / DEG
        lat, lon = pole * (90 - r), np.degrees(np.arctan2(gx, gy))
        cell = ((np.floor(lat).astype(np.int64) + 90) * 360 + np.floor(lon).astype(np.int64) + 180).ravel()
        order = np.argsort(cell, kind="stable"); cells = cell[order]
        with ThreadPoolExecutor(24) as pool:
            for k, ((name, la, lo), a) in enumerate(pool.map(read, keep)):
                if k % 1000 == 0:
                    print(tag, k, "of", len(keep), flush=True)
                key = (la + 90) * 360 + lo + 180
                i = order[np.searchsorted(cells, key):np.searchsorted(cells, key, "right")]
                y = (la + 1 - lat.ravel()[i]) * a.shape[0]; x = (lon.ravel()[i] - lo) * a.shape[1]
                v = a[np.clip(y.astype(int), 0, a.shape[0] - 1), np.clip(x.astype(int), 0, a.shape[1] - 1)]
                if pole > 0:
                    v = np.where(greenland[np.clip(((85 - lat.ravel()[i]) * 100).astype(int), 0, 2699), np.clip(((lon.ravel()[i] + 75) * 100).astype(int), 0, 7199)] > 0, v, 0)
                grid.ravel()[i] = np.where(np.isfinite(v) & (v > .5), np.round(v), NONE)
        for y in range(2 * half):
            for x in range(2 * half):
                c = grid[y * CHUNK:(y + 1) * CHUNK, x * CHUNK:(x + 1) * CHUNK]
                if (c != NONE).any():
                    chunks[f"{tag}_{x - half}_{y - half}"] = zigzag(c)
    folder = OUT / "ice"; folder.mkdir(parents=True, exist_ok=True)
    for f in folder.glob("*.bin"):
        f.unlink()
    for k, v in chunks.items():
        (folder / (k + ".bin")).write_bytes(v)
    print("ice:", len(chunks), "chunks,", sum(map(len, chunks.values())) // 1024, "KB")


class Ice:
    """The written ice, to sample it here as heights.js does."""
    def __init__(self):
        self.c = {}
        for f in (OUT / "ice").glob("*.bin"):
            raw = np.frombuffer(zlib.decompress(f.read_bytes()), np.uint8).astype(np.int32); n = CHUNK * CHUNK
            q = raw[:n] | raw[n:] << 8; d = (q >> 1) ^ -(q & 1)
            t, x, y = f.stem.split("_"); self.c[t, int(x), int(y)] = np.cumsum(d.reshape(CHUNK, CHUNK), axis=1).astype(np.int16)

    def at(self, lat, lon):
        out = np.full(lat.shape, np.nan, np.float32); x, y = polar(lat, lon)
        i, j = np.rint(x / STEP).astype(int), np.rint(y / STEP).astype(int)
        for (t, cx, cy), c in self.c.items():
            m = (i // CHUNK == cx) & (j // CHUNK == cy) & ((lat < 0) == (t == "s"))
            if m.any():
                v = c[j[m] % CHUNK, i[m] % CHUNK].astype(np.float32); v[v == NONE] = np.nan; out[m] = v
        return out


# ---- ground below the sea level ---------------------------------------------------------------------------
def grow(m, k):
    for _ in range(k):
        q = m.copy(); q[1:] |= m[:-1]; q[:-1] |= m[1:]; q[:, 1:] |= m[:, :-1]; q[:, :-1] |= m[:, 1:]; m = q
    return m


def dry(cache, polys, tiles):
    from rasterio.features import rasterize
    from rasterio.transform import Affine
    def merc(ring):
        r = np.array(ring); s = np.sin(np.radians(np.clip(r[:, 1], -85.05, 85.05)))
        return np.stack([(r[:, 0] + 180) / 360, .5 - np.log((1 + s) / (1 - s)) / (4 * np.pi)], 1).tolist()
    world = [{"type": "Polygon", "coordinates": [merc(r) for r in p]} for p in polys]
    box = [(min(q[0] for q in w["coordinates"][0]), min(q[1] for q in w["coordinates"][0]), max(q[0] for q in w["coordinates"][0]), max(q[1] for q in w["coordinates"][0])) for w in world]
    hole = next(r for p in polys for r in p[1:] if inside(r, 42, 50.5))
    size = 256 * 256; land = rasterize(world, (size // 4, size // 4), transform=Affine(4 / size, 0, 0, 0, 4 / size, 0), all_touched=True, dtype="uint8")
    # Candidates at zoom 7, then the mask at zoom 8, 600 m on the equator.
    blocks = land.reshape(128, 128, 128, 128).any((1, 3)); blocks[101:] = False      # not the Antarctic
    keys = [(x, y) for y in range(128) for x in range(128) if blocks[y, x]]
    print("zoom 7:", len(keys), flush=True); found = []
    for (x, y), h in tiles.many(7, keys):
        m = land[y * 128:y * 128 + 128, x * 128:x * 128 + 128].repeat(2, 0).repeat(2, 1)
        if ((h < -.5) & (m > 0)).any():
            found += [(2 * x + a, 2 * y + b) for a in (0, 1) for b in (0, 1)]
    want = set(found)
    print("zoom 8:", len(want), flush=True)
    pad = 16; out = {}
    dead = [((35.3 + 180) / 360, (35.65 + 180) / 360)] + [(.5 - math.log((1 + math.sin(math.radians(a))) / (1 - math.sin(math.radians(a)))) / (4 * math.pi)) for a in (31.85, 30.9)]
    # The coastline is drawn in bands of eight rows of tiles: a tile alone would draw the whole of Eurasia again.
    band, n, pad2 = None, 256 + 2 * pad, 2 * pad
    want = {k for k in want if any((k[0] + 1) / 256 * 360 - 180 > c and k[0] / 256 * 360 - 180 < d for a, b, c, d in LOWLANDS)}
    for (x, y), h in tiles.many(8, sorted(want, key=lambda k: (k[1], k[0]))):
        if band != y // 8:
            band = y // 8; top = band * 2048 - pad; at = Affine(1 / size, 0, -pad / size, 0, 1 / size, top / size); shape = (2048 + pad2, size + pad2); lo, hi = top / size, (top + shape[0]) / size
            strip = rasterize([w for w, b in zip(world, box) if b[1] < hi and b[3] > lo], shape, transform=at, dtype="uint8") > 0
            lake = rasterize([{"type": "Polygon", "coordinates": [merc(hole)]}], shape, transform=at, dtype="uint8") > 0
        if not (h < 0).any():
            continue
        cut = np.s_[(y % 8) * 256:(y % 8) * 256 + n, x * 256:x * 256 + n]; m, sea = strip[cut], lake[cut]
        inner = ~grow(~m & ~sea, 2)
        low = np.zeros((n, n), bool); low[pad:-pad, pad:-pad] = h < 6                       # the plain around them too: no beach there
        X = (x + (np.arange(n) - pad + .5) / 256) / 256; Y = (y + (np.arange(n) - pad + .5) / 256) / 256
        lon, lat = X * 360 - 180, np.degrees(np.arctan(np.sinh(np.pi * (1 - 2 * Y)))); known = np.zeros((n, n), bool)
        for a, b, c, d in LOWLANDS:
            known[np.ix_((lat > a) & (lat < b), (lon > c) & (lon < d))] = True
        d = grow(low & inner & ~sea & known, 3) & m
        code = d.astype(np.uint8)
        code[grow(sea, 6)] = 2
        code[np.ix_((Y > dead[1]) & (Y < dead[2]), (X > dead[0][0]) & (X < dead[0][1]))] = 3
        code = code[pad:-pad, pad:-pad]
        if code.any():
            out[x, y] = code
    keys = sorted(out); body = zlib.compress(b"".join(out[k].tobytes() for k in keys), 9)
    data = struct.pack("<I", len(keys)) + b"".join(struct.pack("<BB", *k) for k in keys) + body
    OUT.mkdir(exist_ok=True); (OUT / "dry.bin").write_bytes(data)
    print("dry:", len(keys), "tiles,", len(data) // 1024, "KB,", sum(int((v == 1).sum()) for v in out.values()), "cells")


def codes():
    data = (OUT / "dry.bin").read_bytes(); n = struct.unpack("<I", data[:4])[0]
    keys = [tuple(data[4 + 2 * i:6 + 2 * i]) for i in range(n)]
    raw = np.frombuffer(zlib.decompress(data[4 + 2 * n:]), np.uint8).reshape(n, 256, 256)
    full = np.zeros((65536, 65536), np.uint8)
    for k, v in zip(keys, raw):
        full[k[1] * 256:k[1] * 256 + 256, k[0] * 256:k[0] * 256 + 256] = v
    return full


def geoid(cache):
    import subprocess
    code = "const g=require(process.argv[1]);const o=[];for(let a=90;a>=50;a--)for(let b=-180;b<180;b++)o.push(Math.round(g.meanSeaLevel(a,b)*10));console.log(JSON.stringify(o))"
    v = np.array(json.loads(subprocess.run(["node", "-e", code, str((cache / "egm" / "node_modules" / "egm96-universal").resolve())], capture_output=True, text=True, check=True).stdout)).reshape(41, 360)
    (OUT / "geoid.bin").write_bytes(zigzag(v)); print("geoid:", v.min() / 10, v.max() / 10, (OUT / "geoid.bin").stat().st_size, "bytes")


# ---- the coarse map -----------------------------------------------------------------------------------------
def base(tiles):
    w, z, sub = 2048, 5, 4; size = 256 * 2 ** z
    world = np.empty((size, size), np.float32)
    for (x, y), h in tiles.many(z, [(x, y) for y in range(2 ** z) for x in range(2 ** z)]):
        world[y * 256:y * 256 + 256, x * 256:x * 256 + 256] = h
    old = RELIEF; raw = np.frombuffer(zlib.decompress(old.read_bytes()), np.uint8).astype(np.int32); n = w * w // 2
    q = raw[:n] | raw[n:] << 8; before = np.cumsum(((q >> 1) ^ -(q & 1)).reshape(w // 2, w), axis=1).astype(np.int16).astype(np.float32)
    before = np.where(before > 0, before * 2, before * 8)
    sheet, low = Ice(), codes(); out = np.empty((w // 2, w), np.float32)
    lon = (np.arange(w * sub) + .5) / (w * sub) * 360 - 180
    for y in range(w // 2):
        lat = 90 - (y + (np.arange(sub) + .5) / sub) / (w // 2) * 180
        LA, LO = np.meshgrid(lat, lon, indexing="ij"); s = np.sin(np.radians(np.clip(LA, -85.05, 85.05)))
        u, v = (LO + 180) / 360, .5 - np.log((1 + s) / (1 - s)) / (4 * np.pi)
        h = world[np.clip((v * size).astype(int), 0, size - 1), (u * size).astype(int) % size]
        c = low[np.clip((v * 65536).astype(int), 0, 65535), (u * 65536).astype(int) % 65536]
        h = np.where((c == 1) & (h <= 0), 2, h)                     # dry land: this map knows only the sea level
        if lat[0] < -59 or lat[0] > 59:
            i = sheet.at(LA, LO); h = np.where(np.isfinite(i), i, h)
        if lat[-1] < -84:
            h = np.where(np.isfinite(i), h, np.nanmean(i) if np.isfinite(i).any() else 2800)
        h = np.where(LA > 85, before[y].repeat(sub)[None], h)       # the tiles end here
        b = h.reshape(sub, w, sub).transpose(1, 0, 2).reshape(w, -1); up = b > 0; k = up.sum(1)
        out[y] = np.where(k * 2 >= sub * sub, np.where(up, b, 0).sum(1) / np.maximum(k, 1), np.where(up, 0, b).sum(1) / np.maximum(sub * sub - k, 1))
    code = np.where(out > 0, np.maximum(np.round(out / 2), 1), np.minimum(np.round(out / 8), 0)).astype(np.int32)
    old.write_bytes(zigzag(code)); print("base:", out.min(), out.max(), "land", float(((out > 0) * np.cos(np.radians(90 - (np.arange(w // 2) + .5) / (w // 2) * 180))[:, None]).sum() / (np.cos(np.radians(90 - (np.arange(w // 2) + .5) / (w // 2) * 180)).sum() * w)), old.stat().st_size // 1024, "KB")


# ---- summits and deeps ------------------------------------------------------------------------------------------
def summits(tiles):
    """Where the tiles have the top and how much is missing there."""
    out = []
    for name, lat, lon, high in SUMMITS + DEEPS:
        deep = high < 0; z = 8 if deep else 13; reach = 6000 if deep else 800      # the deepest place of the map is not always the measured one: look near that
        if lat < -60:
            z = None
        px = 2 * math.pi * 6378137 * math.cos(math.radians(lat)) / 256 / 2 ** (z or 8)
        if z is None:
            i = Ice(); g = np.arange(-6, 7) * 1000 / DEG
            LA, LO = np.meshgrid(lat + g, lon + g / math.cos(math.radians(lat)), indexing="ij"); a = i.at(LA, LO); k = np.unravel_index(np.nanargmax(a), a.shape)
            v, la, lo = float(a[k]), float(LA[k]), float(LO[k]); la, lo = lat, lon
        else:
            size = 256 * 2 ** z; s = math.sin(math.radians(lat)); X = (lon + 180) / 360 * size; Y = (.5 - math.log((1 + s) / (1 - s)) / 4 / math.pi) * size; r = int(reach / px) + 1
            a = np.full((2 * r + 1, 2 * r + 1), np.nan)
            cache = {}
            for j in range(-r, r + 1):
                for i in range(-r, r + 1):
                    if i * i + j * j <= r * r:
                        x, y = int(X) + i, int(Y) + j; k = (x // 256, y // 256)
                        if k not in cache:
                            cache[k] = tiles.tile(z, *k)
                        a[j + r, i + r] = cache[k][y % 256, x % 256]
            k = np.unravel_index(np.nanargmin(a) if deep else np.nanargmax(a), a.shape); v = float(a[k])
            x, y = int(X) + k[1] - r + .5, int(Y) + k[0] - r + .5; lo = x / size * 360 - 180; la = math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * y / size))))
        add = high - v; print(f"{name:20} survey {high:7} tiles {v:9.1f} missing {add:7.1f}")
        if deep and abs(add) >= 1 or add >= 1:             # a volcano may have lost height since: the tiles stay
            radius = (12000 if abs(add) < 300 else 7000) if deep else 5000 if z is None else min(max(add * 4, 120), 900)
            out.append([name, round(la, 5), round(lo, 5), high, round(add, 1), round(radius)])
    return out


def main():
    p = argparse.ArgumentParser(); p.add_argument("cache", type=Path); p.add_argument("--only", default="ice,dry,geoid,base,summits"); a = p.parse_args(); only = a.only.split(",")
    tiles, polys = Tiles(a.cache), polygons(a.cache)
    if "ice" in only:
        ice(a.cache, polys)
    if "dry" in only:
        dry(a.cache, polys, tiles)
    if "geoid" in only:
        geoid(a.cache)
    if "base" in only:
        base(tiles)
    if "summits" in only:
        points = summits(tiles)
        data = {"ice": {"step": STEP, "size": CHUNK, "chunks": sorted(f.stem for f in (OUT / "ice").glob("*.bin"))}, "levels": [0, None, CASPIAN, DEADSEA], "points": points}
        (OUT / "heights.json").write_text(json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace('],["', '],\n["') + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
