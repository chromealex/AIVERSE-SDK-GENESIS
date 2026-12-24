#!/usr/bin/env python3
"""How thick with silt the sea stands at the coasts of the Earth: examples/world/silt/earth.bin (docs/sea.md).

    python3 tools/silt/pack.py fetch CACHE      # the coarsest view of some 6000 pictures, a square degree each, about 10 GB of traffic
    python3 tools/silt/pack.py pack CACHE OUT

Needs numpy, rasterio and global-land-mask (only to pick the squares with a coast).
Source: ESA WorldCover Sentinel-2 RGBNIR composite of 2021, the median of a year (CC BY 4.0). Attribution: examples/solar/CREDITS.md.
fetch keeps for every cell of 1/30 degree the median red, green, blue and infrared of its water and how much of the cell is water.
"""
import os, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np

BUCKET = 'https://esa-worldcover-s2.s3.eu-central-1.amazonaws.com/rgbnir/2021/'
CELLS = 30          # cells a degree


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
    jobs = [(cache, *c) for c in coasts()]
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


def thick(c):
    """0..1 out of the cells of a square. Clear water sends back next to no red light, silt a tenth. What is infrared too lay on the water: glint and haze.
    White sand under a hand's breadth of clear water is red as well, but far more blue, and ice in its melt is grey."""
    red, green, blue, near, wet = c
    own = np.maximum(red - .85 * near, 0)
    return step(.014, .062, own) * step(.76, .97, red / np.maximum(blue, 1e-3)), (green > 0) * np.clip(wet, .02, 1)


def pack(cache, out):
    import zlib
    from scipy.ndimage import gaussian_filter
    m, w = np.zeros((180 * CELLS, 360 * CELLS), np.float32), np.zeros((180 * CELLS, 360 * CELLS), np.float32)
    for f in os.listdir(cache):
        lat, lon = int(f[1:3]) * (1 if f[0] == 'N' else -1), int(f[4:7]) * (1 if f[3] == 'E' else -1)
        at = np.s_[(lat + 90) * CELLS:(lat + 91) * CELLS, (lon + 180) * CELLS:(lon + 181) * CELLS]
        a, b = thick(np.load(os.path.join(cache, f)))
        m[at], w[at] = a[::-1], b[::-1]
    # Cells without water take that of the water round them, and beyond the last picture the silt thins out within some tens of kilometres.
    near, wide = [(gaussian_filter(m * w, s, mode='wrap'), gaussian_filter(w, s, mode='wrap')) for s in (.7, 4)]
    fill = wide[0] / np.maximum(wide[1], 1e-6) * step(0, .12, wide[1])
    k = np.clip(near[1] / .25, 0, 1)
    m = near[0] / np.maximum(near[1], 1e-6) * k + fill * (1 - k)
    q = np.rint(np.clip(m, 0, 1) * 15).astype(np.uint8)
    index, blocks = np.zeros((180, 360), '<u2'), []
    for lat in range(180):
        for lon in range(360):
            b = q[lat * CELLS:(lat + 1) * CELLS, lon * CELLS:(lon + 1) * CELLS].ravel()
            if b.max() > 0:
                blocks.append((b[::2] | b[1::2] << 4).tobytes())
                index[lat, lon] = len(blocks)
    packed = zlib.compress(index.tobytes() + b''.join(blocks), 9)
    os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
    open(out, 'wb').write(packed)
    print(len(blocks), 'squares with silt,', len(packed), 'bytes')


if __name__ == '__main__':
    fetch(sys.argv[2]) if sys.argv[1] == 'fetch' else pack(sys.argv[2], sys.argv[3])
