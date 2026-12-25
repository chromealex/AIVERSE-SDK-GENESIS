#!/usr/bin/env python3
"""The colour of the water at the coasts and in the lakes of the Earth: examples/world/silt/earth.bin (docs/sea.md).

    python3 tools/silt/pack.py fetch CACHE      # the coarsest view of some 7500 pictures, a square degree each, about 12 GB of traffic
    python3 tools/silt/pack.py pack CACHE OUT

Needs numpy, scipy, rasterio and global-land-mask (only to pick the squares with a coast; those with lakes come from
examples/atlas/heights/lakes.bin, which holds lakes only and not rivers).
Source: ESA WorldCover Sentinel-2 RGBNIR composite of 2021, the median of a year (CC BY 4.0). Attribution: examples/solar/CREDITS.md.
fetch keeps for every cell of 1/30 degree the median red, green, blue and infrared of its water and how much of the cell is water.
"""
import math, os, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor
import numpy as np

BUCKET = 'https://esa-worldcover-s2.s3.eu-central-1.amazonaws.com/rgbnir/2021/'
CELLS = 30          # cells a degree
TINTS = 10          # the same for the colour


def name(lat, lon):
    return f"{'N' if lat >= 0 else 'S'}{abs(lat):02d}", f"{'E' if lon >= 0 else 'W'}{abs(lon):03d}"


def coasts():
    from global_land_mask import globe
    for lat in range(-60, 75):
        for lon in range(-180, 180):
            a, b = np.meshgrid(np.linspace(lat - .05, lat + 1.05, 45), np.linspace(lon - .05, lon + 1.05, 45))
            land = globe.is_land(np.clip(a, -89, 89), (b + 180) % 360 - 180)
            if land.any() and not land.all():
                yield lat, lon


def lakes(file=os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../examples/atlas/heights/lakes.bin')):
    """Squares with water of the lakes: tiles of zoom 8, a row as pairs of (first column, depth)."""
    b = open(file, 'rb').read()
    n = struct.unpack('<I', b[:4])[0]
    d, at, found = zlib.decompress(b[4 + 2 * n:]), 0, set()
    for i in range(n):
        col, row = b[4 + 2 * i], b[5 + 2 * i]
        count = d[at + 60:at + 316]
        at += 316
        for r in range(256):
            runs = [(d[at + 2 * k], d[at + 2 * k + 1]) for k in range(count[r])] + [(256, 0)]
            at += 2 * count[r]
            lat = math.floor(math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * (row + (r + .5) / 256) / 256)))))
            for (first, depth), (end, _) in zip(runs, runs[1:]):
                if depth:
                    found.update((lat, math.floor((col + x / 256) / 256 * 360 - 180)) for x in (*range(first, end, 8), end - 1))
    return found


def cells(a):
    """a: red, green, blue, infrared of a square degree as the file has them, 0 where nothing is known."""
    red, green, blue, near = a.astype(np.float32) / 1e4
    water = (green > 0) & (near < green * .95) & (near < .14)
    n = a.shape[1] // CELLS
    out = np.zeros((5, CELLS, CELLS), np.float32)
    for y in range(CELLS):
        for x in range(CELLS):
            part = np.s_[y * n:(y + 1) * n, x * n:(x + 1) * n]
            wet = water[part]
            out[4, y, x] = wet.mean()
            if wet.sum() >= 12:
                out[:4, y, x] = [np.median(c[part][wet]) for c in (red, green, blue, near)]
    return out


def one(job):
    import rasterio
    cache, lat, lon = job
    f, e = name(lat, lon)
    to = os.path.join(cache, f + e + '.npy')
    if os.path.exists(to):
        return 'had'
    url = f'/vsicurl/{BUCKET}{f}/ESA_WorldCover_10m_2021_v200_{f}{e}_S2RGBNIR.tif'
    for turn in range(3):
        try:
            with rasterio.open(url) as d:
                s = d.overviews(1)[-1]
                a = d.read(out_shape=(4, d.height // s, d.width // s))
            np.save(to, cells(a))
            return 'new'
        except rasterio.errors.RasterioIOError as error:
            why = str(error)
            if '404' in why or 'does not exist' in why:
                np.save(to, np.zeros((5, CELLS, CELLS), np.float32))
                return 'none'
    return 'failed ' + f + e + ' ' + why[:80]


def fetch(cache):
    os.makedirs(cache, exist_ok=True)
    os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN='EMPTY_DIR', CPL_VSIL_CURL_ALLOWED_EXTENSIONS='.tif')
    jobs = [(cache, *c) for c in sorted({*coasts(), *lakes()})]
    print(len(jobs), 'squares', flush=True)
    seen = {}
    with ProcessPoolExecutor(12) as pool:
        for i, r in enumerate(pool.map(one, jobs, chunksize=4)):
            seen[r.split()[0]] = seen.get(r.split()[0], 0) + 1
            if r.startswith('failed') or i % 200 == 199:
                print(i + 1, seen, r if r.startswith('failed') else '', flush=True)


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def water(c):
    """Colour (linear reflectance of red, green, blue under the surface) and how far to trust it, for the cells of a square."""
    red, green, blue, near, wet = c
    # What is infrared too lay on the water: glint and haze. What is left of the air makes dark water bluer than it is.
    # But thick silt sends back infrared of its own, and is redder than any haze: there no more than a usual glint is taken away.
    mud = step(.8, 1.05, red / np.maximum(blue, 1e-4))
    glint = .8 * near * (1 - mud) + np.minimum(.8 * near, .02) * mud
    own = np.stack([red - glint, green - glint - .002, blue - glint - .006])
    return np.maximum(own, .0008), (green > 0) * np.clip(wet, .02, 1)


def pack(cache, out):
    from scipy.ndimage import gaussian_filter
    c, w = np.zeros((3, 180 * CELLS, 360 * CELLS), np.float32), np.zeros((180 * CELLS, 360 * CELLS), np.float32)
    for f in os.listdir(cache):
        lat, lon = int(f[1:3]) * (1 if f[0] == 'N' else -1), int(f[4:7]) * (1 if f[3] == 'E' else -1)
        at = np.s_[(lat + 90) * CELLS:(lat + 91) * CELLS, (lon + 180) * CELLS:(lon + 181) * CELLS]
        a, t = water(np.load(os.path.join(cache, f)))
        c[(slice(None), *at)], w[at] = a[:, ::-1], t[::-1]
    # Cells without water take that of the water round them; beyond the last picture of a coast it goes over to the open sea within some tens of kilometres.
    near, wide = gaussian_filter(w, .7, mode='wrap'), gaussian_filter(w, 4, mode='wrap')
    shore = np.zeros((180, 360), np.float32)
    for lat, lon in coasts():
        shore[lat + 90, lon + 180] = 1
    k, fade = np.clip(near / .25, 0, 1), np.where(np.kron(shore, np.ones((CELLS, CELLS), np.float32)) > 0, step(0, .12, wide), 1)
    n = CELLS // TINTS
    coarse = lambda x: x.reshape(180 * TINTS, n, 360 * TINTS, n).mean((1, 3))
    code = np.zeros((180 * TINTS, 360 * TINTS), '<u2')
    for x, bits, at, sea in zip(c, (5, 6, 5), (11, 5, 0), (.003, .012, .022)):
        a = gaussian_filter(x * w, .7, mode='wrap') / np.maximum(near, 1e-6)
        b = gaussian_filter(x * w, 4, mode='wrap') / np.maximum(wide, 1e-6)
        x = (a * k + b * (1 - k)) * fade + sea * (1 - fade)
        code |= np.rint(np.sqrt(np.clip(coarse(x), 0, .25)) * 2 * (2 ** bits - 1)).astype('<u2') << at
    code = np.where(coarse(wide) > .004, np.maximum(code, 1), 0).astype('<u2')
    index, blocks = np.zeros((180, 360), '<u2'), []
    for lat in range(180):
        for lon in range(360):
            t = code[lat * TINTS:(lat + 1) * TINTS, lon * TINTS:(lon + 1) * TINTS]
            if t.max() > 0:
                blocks.append(t.astype('<u2').tobytes())
                index[lat, lon] = len(blocks)
    packed = zlib.compress(index.tobytes() + b''.join(blocks), 9)
    os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
    open(out, 'wb').write(packed)
    print(len(blocks), 'squares with water,', len(packed), 'bytes')


if __name__ == '__main__':
    fetch(sys.argv[2]) if sys.argv[1] == 'fetch' else pack(sys.argv[2], sys.argv[3])
