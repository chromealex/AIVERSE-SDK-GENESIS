"""Where the plates of the Earth were: open reconstructions brought to the places of today.

    python3 tools/globe/earth_plates.py FOLDER OUT      # FOLDER holds the three archives below, unpacked; needs numpy, Pillow, h5py

    1.8Ga_model_GSF.zip                                          Cao et al. 2024, https://zenodo.org/records/13628813 (CC BY 4.0)
    Scotese_Wright_2018_Maps_1-88_1degX1deg_PaleoDEMS_nc.zip     Scotese & Wright 2018, https://zenodo.org/records/5460860 (CC BY 4.0)
    Scotese_PaleoAtlas_v3.zip                                    the plates those heights were drawn on, same record

It writes for examples/evolution.py:

    earth-plates.json   ages (million years ago), plates, their turns from today's place as x, y, z, w (axes of the viewer:
                        x to 0 E, y to the north pole, z to 90 W)
    earth-plates.png    2048 x 1024: red the number of the plate, 255 none; green the age of the crust in tens of million years
    earth-past.png      heights of the past at the places of today, 512 x 256 for every age of `heights` in the json, one under
                        another: 128 + 127 * sign * sqrt(|metres| / 7000); 0 where the ground did not exist or is not known

The heights were reconstructed with other plates than the turns. Each is therefore taken back to the present with its own
plates first: what is kept is how high a place stood, and the turns alone say where.
"""
import argparse
import gzip
import json
import re
import xml.etree.ElementTree as ET
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

W, H = 2048, 1024
LIMIT = 120                       # Epoch.h holds 128
SHORE = -300                      # islands above this depth ride on the sea floor's plate


# ---- turns: quaternions w, x, y, z in geographic axes (x to 0 E, y to 90 E, z to the north pole) ------------------
def times(a, b):
    w, x, y, z = a
    p, q, r, s = b
    return np.array([w * p - x * q - y * r - z * s, w * q + x * p + y * s - z * r, w * r - x * s + y * p + z * q, w * s + x * r - y * q + z * p])


def pole(lat, lon, angle):
    a, b, h = np.radians([lat, lon, angle / 2])
    return np.array([np.cos(h), *(np.sin(h) * np.array([np.cos(a) * np.cos(b), np.cos(a) * np.sin(b), np.sin(a)]))])


def between(a, b, k):
    c = float(np.dot(a, b))
    if c < 0:
        b, c = -b, -c
    o = np.arccos(min(c, 1.0))
    q = a * (1 - k) + b * k if o < 1e-6 else (a * np.sin((1 - k) * o) + b * np.sin(k * o)) / np.sin(o)
    return q / np.linalg.norm(q)


def spin(q, v):
    u = q[1:]
    c = np.cross(u, v) + q[0] * v
    return v + 2 * np.cross(u, c)


class Turns:
    """Rotation files of GPlates: a plate turns against another one, up to plate 0."""

    def __init__(self, files):
        self.steps = {}                                       # plate: [(young, old, against, turn at young, turn at old)]
        for f in files:
            last = {}
            for line in Path(f).read_text(encoding="latin-1").splitlines():
                m = re.match(r"\s*(\d+)\s+(-?[\d.]+)\s+(-?[\d.]+)\s+(-?[\d.]+)\s+(-?[\d.]+)\s+(\d+)", line)
                if not m or int(m[1]) == 999:
                    continue
                plate, against, t, q = int(m[1]), int(m[6]), float(m[2]), pole(*map(float, m.group(3, 4, 5)))
                if plate in last and last[plate][0] == against and t >= last[plate][1]:
                    if t > last[plate][1]:
                        self.steps.setdefault(plate, []).append((last[plate][1], t, against, last[plate][2], q))
                last[plate] = (against, t, q)

    def at(self, plate, t, depth=0):
        """From today's place to that of `t` million years ago; None: the files do not say."""
        if plate == 0 or t == 0:
            return np.array([1.0, 0, 0, 0])
        if depth > 60:
            raise ValueError(f"plate {plate} turns against itself")
        for young, old, against, a, b in self.steps.get(plate, []):
            if young <= t <= old:
                base = self.at(against, t, depth + 1)
                if base is not None:
                    return times(base, between(a, b, (t - young) / (old - young)))
        return None


# ---- polygons of GPlates ---------------------------------------------------------------------------------------------
def shapes(path):
    raw = Path(path).read_bytes()
    raw = gzip.decompress(raw) if raw[:2] == b"\x1f\x8b" else raw
    tag = lambda e: e.tag.rsplit("}", 1)[-1]

    def when(s):
        s = s.strip()
        return 1e9 if "distantPast" in s else -1e9 if "distantFuture" in s else float(s)

    for member in ET.fromstring(raw):
        for f in member:
            plate, begin, end, name, rings = None, 1e9, -1e9, "", []
            for e in f:
                k = tag(e)
                if k == "reconstructionPlateId":
                    plate = next((int(v.text) for v in e.iter() if tag(v) == "value" and v.text and v.text.strip().isdigit()), None)
                elif k == "validTime":
                    t = [when(v.text) for v in e.iter() if tag(v) == "timePosition" and v.text]
                    if len(t) == 2:
                        begin, end = max(t), min(t)
                elif k == "name" and e.text:
                    name = e.text.strip()
                else:
                    for g in e.iter():
                        if tag(g) in ("exterior", "interior"):
                            p = next((v for v in g.iter() if tag(v) == "posList" and v.text), None)
                            if p is not None:
                                rings.append((tag(g) == "interior", np.array(p.text.split(), float).reshape(-1, 2)))
            if plate is not None and rings:
                yield {"plate": plate, "begin": begin, "end": end, "name": name, "rings": rings}


def fill(rings, w, h):
    """Which cells of a map of the sphere lie inside; rings may cross the date line and hold a pole."""
    inside = np.zeros((h, w), bool)
    for hole, ring in rings:
        lat, lon = ring[:, 0], np.degrees(np.unwrap(np.radians(np.append(ring[:, 1], ring[0, 1]))))
        lat = np.append(lat, lat[0])
        pts = list(zip((lon + 180) / 360 * w - .5, (90 - lat) / 180 * h - .5))
        if abs(lon[-1] - lon[0]) > 180:                        # goes round a pole: closed along that pole
            edge = -1.0 if lat.mean() > 0 else h
            pts += [(pts[-1][0], edge), (pts[0][0], edge)]
        x = [p[0] for p in pts]
        one = np.zeros((h, w), bool)
        for shift in range(int(np.floor(-max(x) / w)), int(np.ceil((w - min(x)) / w)) + 1):
            im = Image.new("1", (w, h))
            ImageDraw.Draw(im).polygon([(a + shift * w, b) for a, b in pts], fill=1)
            one |= np.asarray(im)
        inside = inside & ~one if hole else inside | one
    return inside


def places(w, h):
    """Directions of the cells, geographic axes."""
    lat, lon = np.radians(90 - (np.arange(h) + .5) * 180 / h)[:, None], np.radians((np.arange(w) + .5) * 360 / w - 180)[None]
    return np.stack([np.cos(lat) * np.cos(lon), np.cos(lat) * np.sin(lon), np.broadcast_to(np.sin(lat), (h, w))], -1)


def raster(features, w, h, t=0.0):
    """Plate and age of the crust of every cell among the shapes that exist at `t`; -1: none."""
    plate, born = np.full((h, w), -1, int), np.zeros((h, w))
    for f in features:
        if f["end"] <= t <= f["begin"]:
            m = fill(f["rings"], w, h)
            plate[m], born[m] = f["plate"], f["begin"]
    return plate, born


# ---- heights of the past ----------------------------------------------------------------------------------------------
def grid(path):
    """A map of heights, north first, from 180 W; nodes on whole degrees."""
    import h5py
    with h5py.File(path) as f:
        names = {k.lower(): k for k in f}
        lat, lon = (np.array(f[next(names[k] for k in names if k.startswith(s))]) for s in ("lat", "lon"))
        z = np.array(f[next(k for k in f if f[k].ndim == 2)], float)
    if z.shape == (lon.size, lat.size) and lon.size != lat.size:
        z = z.T
    if lat[0] < lat[-1]:
        z = z[::-1]
    if lon.max() > 181:
        z = np.roll(z[:, :-1], z.shape[1] // 2, axis=1)
        z = np.concatenate([z, z[:, :1]], 1)
    return z


def sample(z, v):
    y, x = (90 - np.degrees(np.arcsin(np.clip(v[..., 2], -1, 1)))) / 180 * (z.shape[0] - 1), (np.degrees(np.arctan2(v[..., 1], v[..., 0])) + 180) / 360 * (z.shape[1] - 1)
    j, i = np.minimum(y.astype(int), z.shape[0] - 2), np.minimum(x.astype(int), z.shape[1] - 2)
    a, b = y - j, x - i
    return (z[j, i] * (1 - b) + z[j, i + 1] * b) * (1 - a) + (z[j + 1, i] * (1 - b) + z[j + 1, i + 1] * b) * a


def code(z):
    return np.clip(np.round(128 + 127.5 * np.sign(z) * np.sqrt(np.abs(z) / 7000)), 1, 255).astype(np.uint8)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("folder", type=Path)
    ap.add_argument("out", type=Path)
    a = ap.parse_args()
    find = lambda name: next(iter(sorted(a.folder.rglob(name))))
    turns = Turns([find("1000_0_rotfile.rot"), find("1800_1000_rotfile.rot")])

    dems = {int(re.search(r"_(\d+)Ma\.nc$", f.name)[1]): f for f in a.folder.rglob("*Ma.nc")}
    today = sample(grid(dems[0]), places(W, H))

    land = list(shapes(find("shapes_continents.gpmlz")))
    plate, born = raster(land, W, H)
    floor, laid = raster(shapes(find("static_polygons.gpmlz")), W, H)
    isle = (plate < 0) & (today > SHORE) & (floor >= 0)
    plate[isle], born[isle] = floor[isle], laid[isle]
    print(f"{len(land)} shapes of continents, {np.unique(plate).size - 1} plates, {(plate >= 0).mean():.1%} of the map, islands {isle.mean():.2%}")

    ages = sorted({*range(0, 541, 5), *range(550, 1801, 10)})
    area = np.repeat(np.sin((np.arange(H) + .5) / H * np.pi)[:, None], W, 1)
    size = {int(p): float(area[plate == p].sum() / area.sum()) for p in np.unique(plate) if p >= 0}
    path = {p: [turns.at(p, t) for t in ages] for p in size}
    lost = [p for p in size if path[p][1] is None]
    print("without turns:", [(p, f"{size[p]:.4%}") for p in lost])
    kept = sorted((p for p in size if p not in lost), key=lambda p: -size[p])[:LIMIT]
    small = [p for p in size if p not in kept]
    if small:                                                  # they ride on the nearest plate that stays
        v = places(W, H)
        core = {p: v[plate == p].mean(0) for p in size}
        for p in small:
            c = core[p] / np.linalg.norm(core[p])
            near = min(kept, key=lambda q: 9 if size[q] < size[p] else -np.max(v[plate == q][::50] @ c))
            plate[plate == p] = near
        print("joined to a neighbour:", len(small), f"{sum(size[p] for p in small):.3%}")
    rows, known = [], {}
    for p in kept:
        q = [k for k in path[p] if k is not None]
        known[p] = ages[len(q) - 1] if None not in path[p][:len(q)] else ages[path[p].index(None) - 1]
        n = ages.index(known[p]) + 1
        # Older than its record the plate stays with the largest one that has a turn there.
        hold = max((k for k in kept if path[k][-1] is not None), key=lambda k: size[k]) if n < len(ages) else None
        line = list(path[p][:n])
        for i in range(n, len(ages)):
            back = path[hold][n - 1] * [1, -1, -1, -1]
            line.append(times(path[hold][i], times(back, line[n - 1])))
        for i in range(1, len(line)):
            if np.dot(line[i], line[i - 1]) < 0:
                line[i] = -line[i]
        rows.append(line)
    number = np.full((H, W), 255, np.uint8)
    for i, p in enumerate(kept):
        number[plate == p] = i
    names = {}
    for f in land:
        names.setdefault(f["plate"], f["name"])

    # Heights: today's cell -> its place on the heights' own plates at that age -> the height there.
    w, h = 512, 256
    own, rot = list(shapes(find("PALEOMAP_PlatePolygons.gpml"))), Turns([find("PALEOMAP_PlateModel.rot")])
    p0, b0 = raster(own, w, h)
    v, cells = places(w, h), []
    steps = [t for t in sorted(dems) if t % 10 == 0 or t < 20]
    for t in steps:
        z, sheet = grid(dems[t]), np.zeros((h, w), np.uint8)
        for p in np.unique(p0):
            q = rot.at(int(p), t) if p >= 0 else None
            m = (p0 == p) & (b0 >= t)
            if q is not None and m.any():
                sheet[m] = code(sample(z, spin(q, v[m])))
        cells.append(sheet)
        print(t, f"{(sheet > 0).mean():.1%} known, land {(sheet > 128).mean():.1%}")

    a.out.mkdir(parents=True, exist_ok=True)
    Image.fromarray(np.stack([number, np.clip(born / 10, 0, 250).astype(np.uint8), np.zeros_like(number)], -1)).save(a.out / "earth-plates.png")
    Image.fromarray(np.concatenate(cells)).save(a.out / "earth-past.png")
    out = {"schema": 1, "source": ["Cao et al. 2024, doi:10.1016/j.gsf.2024.101922, zenodo 13628813, CC BY 4.0", "Scotese & Wright 2018, zenodo 5460860, CC BY 4.0"],
           "ages": ages, "heights": steps,
           "plates": [{"id": p, "name": names.get(p, ""), "share": round(size[p], 5), "known": known[p]} for p in kept],
           "turns": [[round(float(c), 5) for r in rows for c in (r[i][1], r[i][3], -r[i][2], r[i][0])] for i in range(len(ages))]}
    (a.out / "earth-plates.json").write_text(json.dumps(out, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    for f in ("earth-plates.json", "earth-plates.png", "earth-past.png"):
        print(f, (a.out / f).stat().st_size // 1024, "KB")


if __name__ == "__main__":
    main()
