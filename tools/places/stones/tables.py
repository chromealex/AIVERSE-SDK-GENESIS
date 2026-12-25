"""Where the pyramids of Giza and the Great Wall stand, for examples/planet/Stoneworks.h: python3 tools/places/stones/tables.py CACHE

Outlines and lines: Overture Maps (OpenStreetMap contributors, ODbL), vector tiles read by ranges of bytes. Heights: the open Terrain Tiles.
OUT: examples/planet/StoneworksGiza.inc, StoneworksWall.inc. Needs numpy, scipy, pillow, shapely.
The levels of the great pyramids are set in LEVELS, for the open heights hold half a pyramid each; the wall gets a smoothed line of heights,
and planet/Stoneworks.h lays the ground to it.
"""
import bisect
import gzip
import json
import math
import re
import struct
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, gaussian_filter1d, map_coordinates
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import linemerge, unary_union

ROOT = Path(__file__).resolve().parents[3]
STORE = "https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/"
TERRAIN = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/"
K = 6371000 * math.pi / 180

# ---- Overture's PMTiles


def ranged(path, at=None, n=0, base=STORE):
    r = urllib.request.Request(base + path, headers={"Range": f"bytes={at}-{at + n - 1}"} if at is not None else {})
    return urllib.request.urlopen(r, timeout=40).read()


def numbers(b):
    out, v, s = [], 0, 0
    for c in b:
        v |= (c & 127) << s
        s += 7
        if c < 128:
            out.append(v)
            v = s = 0
    return out


def directory(b):
    v = numbers(b)
    n = v[0]
    ids = np.cumsum(v[1:1 + n]).tolist()
    run, size, off = v[1 + n:1 + 2 * n], v[1 + 2 * n:1 + 3 * n], v[1 + 3 * n:1 + 4 * n]
    at = []
    for i, o in enumerate(off):
        at.append(at[-1] + size[i - 1] if o == 0 and i else o - 1)
    return ids, run, size, at


def hilbert(z, x, y):
    n, d, s = (4 ** z - 1) // 3, 0, 2 ** z // 2
    while s:
        rx, ry = int(x & s > 0), int(y & s > 0)
        d += s * s * ((3 * rx) ^ ry)
        x, y = x & (s - 1), y & (s - 1)
        if not ry:
            if rx:
                x, y = s - 1 - x, s - 1 - y
            x, y = y, x
        s //= 2
    return n + d


class Shelf:
    def __init__(self, release, theme):
        self.path = f"tiles/{release}/{theme}.pmtiles"
        h = ranged(self.path, 0, 16384)
        n = struct.unpack("<8Q", h[8:72])
        self.leaves, self.data, self.zoom = n[4], n[6], h[101]
        self.root, self.kept = directory(gzip.decompress(h[n[0]:n[0] + n[1]])), {}

    def tile(self, x, y):
        i, d = hilbert(self.zoom, x, y), self.root
        while True:
            k = bisect.bisect_right(d[0], i) - 1
            if k < 0:
                return b""
            if d[1][k]:
                return gzip.decompress(ranged(self.path, self.data + d[3][k], d[2][k])) if i < d[0][k] + d[1][k] else b""
            o = (d[3][k], d[2][k])
            if o not in self.kept:
                self.kept[o] = directory(gzip.decompress(ranged(self.path, self.leaves + o[0], o[1])))
            d = self.kept[o]


def fields(b):
    i = 0

    def one():
        nonlocal i
        v = s = 0
        while True:
            c = b[i]
            i += 1
            v |= (c & 127) << s
            s += 7
            if c < 128:
                return v
    while i < len(b):
        k = one()
        w = k & 7
        if w == 0:
            yield k >> 3, one()
        elif w == 2:
            n = one()
            yield k >> 3, b[i:i + n]
            i += n
        else:
            n = 4 if w == 5 else 8
            yield k >> 3, struct.unpack("<f" if w == 5 else "<d", b[i:i + n])[0]
            i += n


def features(b, z, x, y):
    n = 2 ** z
    for f, layer in fields(b):
        if f != 3:
            continue
        keys, values, found = [], [], []
        for g, v in fields(layer):
            if g == 3:
                keys.append(v.decode())
            elif g == 4:
                q = next(fields(v))
                values.append(q[1].decode() if q[0] == 1 else q[1])
            elif g == 2:
                found.append(v)
        for v in found:
            q = dict(fields(v))
            tags, path = numbers(q.get(2, b"")), numbers(q.get(4, b""))
            parts, cx, cy, i = [], 0, 0, 0
            while i < len(path):
                c, m = path[i] & 7, path[i] >> 3
                i += 1
                if c == 7:
                    parts[-1].append(parts[-1][0])
                    continue
                for _ in range(m):
                    a, o = path[i], path[i + 1]
                    i += 2
                    cx += (a >> 1) ^ -(a & 1)
                    cy += (o >> 1) ^ -(o & 1)
                    p = ((x + cx / 4096) / n * 360 - 180, math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * (y + cy / 4096) / n)))))
                    if c == 1:
                        parts.append([])
                    parts[-1].append(p)
            yield {keys[a]: values[o] for a, o in zip(tags[::2], tags[1::2])}, parts, (z, x, y)


def fetch(cache, name, theme, west, south, east, north):
    f = cache / f"{name}-{theme}.json"
    if f.exists():
        return json.loads(f.read_text("utf-8"))
    release = sorted(re.findall(r"<Prefix>tiles/([\d.-]+)/</Prefix>", ranged("?list-type=2&prefix=tiles/&delimiter=/").decode()))[-1]
    s = Shelf(release, theme)
    n = 2 ** s.zoom

    def at(lon, lat):
        return int((lon + 180) / 360 * n), int((.5 - math.asinh(math.tan(math.radians(lat))) / 2 / math.pi) * n)
    (x0, y0), (x1, y1) = at(west, north), at(east, south)
    with ThreadPoolExecutor(8) as t:
        out = [q for r in t.map(lambda p: list(features(s.tile(*p), s.zoom, *p)), [(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)]) for q in r]
    f.write_text(json.dumps(out), "utf-8")
    print(name, theme, release, len(out))
    return out


# ---- heights


def heights(cache, z, lat, lon):
    n = 2 ** z * 256
    x, y = (np.asarray(lon) + 180) / 360 * n - .5, (.5 - np.arcsinh(np.tan(np.radians(lat))) / 2 / math.pi) * n - .5
    x0, y0, x1, y1 = (int(v) // 256 for v in (x.min() - 2, y.min() - 2, x.max() + 2, y.max() + 2))
    big = np.zeros(((y1 - y0 + 1) * 256, (x1 - x0 + 1) * 256))

    def one(q):
        f = cache / f"{z}-{q[0]}-{q[1]}.png"
        if not f.exists():
            f.write_bytes(ranged(f"{z}/{q[0]}/{q[1]}.png", base=TERRAIN))
        a = np.asarray(Image.open(BytesIO(f.read_bytes())).convert("RGB"), float)
        big[(q[1] - y0) * 256:(q[1] - y0 + 1) * 256, (q[0] - x0) * 256:(q[0] - x0 + 1) * 256] = a[..., 0] * 256 + a[..., 1] + a[..., 2] / 256 - 32768
    with ThreadPoolExecutor(8) as t:
        list(t.map(one, [(i, j) for i in range(x0, x1 + 1) for j in range(y0, y1 + 1)]))
    return map_coordinates(gaussian_filter(big, .7), [y - y0 * 256, x - x0 * 256], order=1)


def rows(name, kind, values, per=24):
    v = [str(int(q)) for q in values]
    return f"inline constexpr {kind} {name}[]{{\n" + ",\n".join(",".join(v[i:i + per]) for i in range(0, len(v), per)) + "};\n"


HEAD = "// Written by tools/places/stones/tables.py. (c) OpenStreetMap contributors, Overture Maps Foundation, ODbL; heights: Terrain Tiles.\n"

# ---- Giza. Metres east and north of the middle between the great pyramids, as Patch::flat() counts them.
GIZA = (29.9761, 31.1308)
# middle, half a side, metres above the sea of the pavement: Khufu, Khafre, Menkaure; then lower places, by the plans of the plateau and the open heights
LEVELS = [(328.7, 341.1, 116, 60.0), (-6.2, -12.3, 108, 70.1), (-244.5, -399.5, 53, 72.9), (521, 308, 24, 58.5), (521, 249, 24, 58.5), (521, 198, 24, 58.5), (688, -90, 45, 20.3), (780, -110, 30, 18.0), (165, -12, 45, 68.5)]


def giza(cache):
    lat0, lon0 = GIZA
    flat = lambda p: ((p[0] - lon0) * K * math.cos(math.radians(lat0)), (p[1] - lat0) * K)
    found = {}
    for tags, parts, _ in fetch(cache, "giza", "buildings", 31.115, 29.965, 31.150, 29.990):
        if parts and len(parts[0]) > 3:
            found.setdefault(tags["id"], [tags, []])[1].append(Polygon([flat(p) for p in parts[0]]).buffer(0))
    tombs = []
    for tags, polys in found.values():
        g = unary_union(polys)
        c = g.representative_point()
        if tags.get("roof_shape") == "pyramidal" or tags.get("subtype") in ("commercial", "outbuilding", "religious") or tags.get("@name") or g.area < 12:
            continue
        inside = (-500 < c.x < 205 and 225 < c.y < 745) or (200 < c.x < 480 and 105 < c.y < 212) or (550 < c.x < 745 and 55 < c.y < 400) or (225 < c.x < 670 and -360 < c.y < -40 and not (420 < c.x < 480 and -330 < c.y < -275))
        if not inside:
            continue
        r = g.minimum_rotated_rectangle
        q = list(r.exterior.coords)[:4]
        e = [math.dist(q[i], q[i + 1]) for i in (0, 1)]
        turn = math.degrees(math.atan2(q[1][1] - q[0][1], q[1][0] - q[0][0]))
        quarter = round(turn / 90)      # a rectangle turned by a quarter is the same with its sides swapped
        turn -= 90 * quarter
        a, b = e[::-1] if quarter % 2 else e
        if min(a, b) > 2.2:
            tombs.append((r.centroid.x, r.centroid.y, a / 2, b / 2, turn))
    tombs.sort()
    x0, y0, step, nx, ny = -760, -760, 20, 95, 80
    X, Y = np.meshgrid(x0 + np.arange(nx) * step, y0 + np.arange(ny) * step)
    fine = 5
    fx, fy = np.meshgrid(np.arange(x0 - 100, x0 + nx * step + 100, fine), np.arange(y0 - 100, y0 + ny * step + 100, fine))
    h = heights(cache, 15, lat0 + fy / K, lon0 + fx / K / math.cos(math.radians(lat0)))
    w = np.ones(h.shape)
    for x, y, r, _ in LEVELS[:6]:
        w[(abs(fx - x) < r + 25) & (abs(fy - y) < r + 25)] = 0
    s = lambda sigma: gaussian_filter(h * w, sigma / fine) / np.maximum(gaussian_filter(w, sigma / fine), 1e-9)
    near = gaussian_filter(w, 32 / fine)
    land = np.where(near > .15, s(32), s(90))
    lack = np.zeros(h.shape)
    for _ in range(12):      # the known levels bend the land round them until it agrees
        for x, y, r, level in LEVELS:
            i, j = int((y - fy[0, 0]) / fine), int((x - fx[0, 0]) / fine)
            d = np.hypot(np.maximum(abs(fx - x) - r, 0), np.maximum(abs(fy - y) - r, 0))
            lack += (level - (land + lack)[i, j]) * np.exp(-(d / 70) ** 2)
    land = land + lack
    for x, y, r, level in LEVELS:
        d = np.hypot(np.maximum(abs(fx - x) - r - 12, 0), np.maximum(abs(fy - y) - r - 12, 0))
        land += (level - land) * np.exp(-(d / 28) ** 2)
    net = map_coordinates(land, [(Y - fy[0, 0]) / fine, (X - fx[0, 0]) / fine], order=1)
    print("giza", len(tombs), "tombs, land", net.min().round(1), net.max().round(1))
    text = HEAD + f"inline constexpr double kGizaNet[]{{{x0},{y0},{step},{nx},{ny}}};      // west, south, step, columns, rows\n"
    text += rows("kGizaLand", "std::int16_t", np.rint(net * 10).ravel())
    text += "// middle and halves of the sides in decimetres, turn in tenths of a degree\n" + rows("kTombs", "std::int16_t", [round(v * 10) for t in tombs for v in t], 25)
    (ROOT / "examples/planet/StoneworksGiza.inc").write_text(text, "utf-8")


# ---- the wall
WALLS = [("badaling", 40.36, 116.013, (115.975, 40.325, 116.06, 40.415)), ("mutianyu", 40.44, 116.565, (116.498, 40.415, 116.635, 40.48))]
# Rebuilt for visitors, by the tags of the map (steps or paving that is kept, height and width given): the rest stands as time has left it.
KEPT = ("w52440890", "w89351141", "w725117619", "w85322148", "w85322145")
STEP = 6.


def wall(cache):
    text, chains, points, towers, guessed = HEAD, [], [], [], 0
    for area, (name, lat0, lon0, frame) in enumerate(WALLS):
        kx = K * math.cos(math.radians(lat0))
        ways, spots = {}, {}
        for tags, parts, (z, x, y) in fetch(cache, name, "base", *frame):
            if tags.get("class") == "city_wall" and tags.get("@name"):
                w = next(iter(re.findall(r'"record_id":"(w\d+)', tags["sources"])), "")
                # a cell holds a little of its neighbours too: only its own part counts, or the wall would stand twice
                north, south = (math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * v / 2 ** z)))) for v in (y, y + 1))
                own = box(((x / 2 ** z * 360 - 180) - lon0) * kx, (south - lat0) * K, (((x + 1) / 2 ** z * 360 - 180) - lon0) * kx, (north - lat0) * K)
                for q in parts:
                    g = LineString([((p[0] - lon0) * kx, (p[1] - lat0) * K) for p in q]).intersection(own) if len(q) > 1 else None
                    ways.setdefault(w, []).extend(v for v in (getattr(g, "geoms", [g]) if g is not None else []) if v.geom_type == "LineString" and not v.is_empty)
            if tags.get("class") in ("defensive", "watchtower"):
                p = parts[0][0]
                spots[tags["id"]] = ((p[0] - lon0) * kx, (p[1] - lat0) * K)
        # where the wall is rebuilt its towers are houses on the map
        for tags, parts, _ in fetch(cache, name, "buildings", *frame):
            g = Polygon([((p[0] - lon0) * kx, (p[1] - lat0) * K) for p in parts[0]]).buffer(0) if parts and len(parts[0]) > 3 else None
            if g is not None and 25 < g.area < 420 and any(q.distance(g.centroid) < 5 for w in KEPT for q in ways.get(w, [])):
                spots[tags["id"]] = (g.centroid.x, g.centroid.y)
        lines = {True: [], False: []}
        for w, parts in ways.items():
            g = unary_union(parts)
            lines[w in KEPT].append(g if g.geom_type == "LineString" else linemerge(g))
        one = []
        for kept, all_ in lines.items():
            flat_ = [q for g in all_ for q in (g.geoms if hasattr(g, "geoms") else [g])]
            # cells of the map cut a way: ends a metre or two apart belong together
            ends = [Point(c) for q in flat_ for c in (q.coords[0], q.coords[-1])]
            done = []
            for q in flat_:
                c = list(q.coords)
                for i in (0, -1):
                    for e in ends:
                        if 0 < math.dist(c[i][:2], (e.x, e.y)) < 3:
                            c[i] = min((e.x, e.y), tuple(c[i][:2]))
                            break
                done.append(LineString(c))
            g = linemerge(done)
            one += [(q, kept) for q in (g.geoms if hasattr(g, "geoms") else [g]) if q.length > 40 and not (q.is_ring and q.length < 700)]
        for q, kept in sorted(one, key=lambda v: -v[0].length):
            n = max(4, round(q.length / STEP))
            xy = np.array([q.interpolate(i / n, normalized=True).coords[0] for i in range(n + 1)])
            ends = xy[[0, -1]].copy()
            xy = gaussian_filter1d(xy, 1.1, axis=0, mode="nearest")
            xy[[0, -1]] = ends
            h = heights(cache, 14, lat0 + xy[:, 1] / K, lon0 + xy[:, 0] / kx)
            h = gaussian_filter1d(h, 2.2, mode="nearest")
            first = len(points)
            points += [(round(x * 3), round(y * 3), round(z * 10)) for (x, y), z in zip(xy, h)]
            chains.append((area, int(kept), first, n + 1))
            line = LineString(xy)
            near = sorted({round(line.project(Point(p)) / line.length * n * 10) for p in spots.values() if line.distance(Point(p)) < 22})
            if kept:      # those the map lacks: a tower stood every hundred metres or two, on the heights
                bump = h - gaussian_filter1d(h, 9, mode="nearest")
                while True:
                    marks = [0] + near + [n * 10]
                    a, b = max(zip(marks, marks[1:]), key=lambda v: v[1] - v[0])
                    if b - a < 460:
                        break
                    near = sorted(near + [10 * (a // 10 + 12 + int(np.argmax(bump[a // 10 + 12:b // 10 - 12])))])
                    guessed += 1
            last = -99
            for t in near:
                if t - last > 45:      # two marks of one tower
                    towers.append((len(chains) - 1, t))
                    last = t
        print(name, sum(c[3] for c in chains if c[0] == area) * STEP / 1000, "km,", len(spots), "towers on the map")
    text += "// area, 1 rebuilt for visitors, first point, points\n" + rows("kWallChains", "std::int32_t", [v for c in chains for v in c], 24)
    text += "// thirds of a metre east and north of the area's middle, decimetres above the sea\n" + rows("kWallLine", "std::int16_t", [v for p in points for v in p], 30)
    text += "// chain, tenths of a step along it\n" + rows("kWallTowers", "std::int16_t", [v for p in towers for v in p], 24)
    print(len(chains), "chains,", len(points), "points,", len(towers), "towers,", guessed, "of them by the rule; steepest", max(abs(points[i + 1][2] - points[i][2]) / 60 for c in chains for i in range(c[2], c[2] + c[3] - 1)))
    (ROOT / "examples/planet/StoneworksWall.inc").write_text(text, "utf-8")


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    giza(folder)
    wall(folder)
