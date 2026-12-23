#!/usr/bin/env python3
"""The Earth's year for the viewer of worlds: examples/world/seasons/earth.bin (docs/seasons.md).

    python3 tools/seasons/pack.py fetch CACHE      # means of 2016-2025 from ERA5, about 1 GB of traffic, half an hour
    python3 tools/seasons/pack.py pack CACHE OUT   # needs numpy; the fetch numcodecs too

Source: ERA5 of the Copernicus Climate Change Service, the public copy ARCO-ERA5. Attribution: examples/solar/CREDITS.md.
The file is zlib over the differences along the rows of these planes, a byte a cell, latitude from north, longitude from -180:
  12 x W*H     snow cover (high four bits, 0..15) and ice of the sea (low four)
  12 x W*H/2   water in the upper soil, 0..15 for 0..0.45 m3/m3, two cells a byte, the west one in the high bits
  12 x w*h     temperature reduced to the level of the sea, 0.5 K from -70 C
  W*H          height of the land, 50 m from -1000 m
  W*H          share of the trees that shed their leaves, 0..255
"""
import datetime as D, os, sys, time, urllib.request, zlib
import numpy as np

W, H, w, h = 512, 256, 128, 64
SOURCE = 'https://storage.googleapis.com/gcp-public-data-arco-era5/ar/full_37-1h-0p25deg-chunk-1.zarr-v3'
YEARS = range(2016, 2026)
# ECMWF's kinds of high vegetation: needles, larches, broad leaves that fall, the evergreen ones, mixed and broken woods; none: shrubs.
SHED = {0: .9, 3: .1, 4: 1, 5: .95, 6: 0, 18: .5, 19: .5}


def fetch(cache):
    from concurrent.futures import ThreadPoolExecutor
    from numcodecs import Blosc
    os.makedirs(cache, exist_ok=True)

    def get(name, t):
        i = int((t - D.datetime(1900, 1, 1)).total_seconds() // 3600)
        for k in range(5):
            try:
                b = urllib.request.urlopen(f'{SOURCE}/{name}/{i}.0.0', timeout=60).read()
                return np.nan_to_num(np.frombuffer(Blosc().decode(b), '<f4').reshape(721, 1440))
            except OSError as e:
                last = e; time.sleep(1 + k)
        raise last

    def snow(t):        # the share of a cell that snow covers, as the model itself has it: whole at ten centimetres
        return np.clip(get('snow_depth', t) * 1000 / np.maximum(get('snow_density', t), 50) / .1, 0, 1)

    def mean(name, times, f):
        out = f'{cache}/{name}.npy'
        if os.path.exists(out): return
        total = 0
        with ThreadPoolExecutor(12) as pool:
            for a in pool.map(f, times): total = total + a.astype('f8')
        np.save(out, (total / len(times)).astype('f4')); print(name, flush=True)

    for m in range(1, 13):
        days = lambda *d: [D.datetime(y, m, q, 12) for y in YEARS for q in d]
        mean(f'snow{m:02d}', days(5, 15, 25), snow)
        mean(f'ice{m:02d}', days(5, 15, 25), lambda t: get('sea_ice_cover', t))
        mean(f't{m:02d}', [D.datetime(y, m, 15, q) for y in YEARS for q in (0, 6, 12, 18)], lambda t: get('2m_temperature', t))
        mean(f'soil{m:02d}', days(8, 22), lambda t: get('volumetric_soil_water_layer_1', t))
    for name, short in (('land_sea_mask', 'lsm'), ('type_of_high_vegetation', 'th'), ('geopotential_at_surface', 'geo')):
        mean(short, [D.datetime(2023, 1, 15, 12)], lambda t: get(name, t))


def shrink(a, W=W, H=H, weight=None):
    """Means over cells of a grid that starts at -180, 90; with a weight only where it counts, its neighbours' values elsewhere."""
    one = np.ones_like(a) if weight is None else weight
    def cells(q):
        q = np.roll(q, 720, 1); fine = np.repeat(np.repeat(q[:720] * .5 + q[1:] * .5, 8, 0)[:, :], 1, 1)
        rows = np.add.reduceat(fine, np.arange(H) * 5760 // H, 0) / (5760 / H)
        wide = np.repeat(rows, 16, 1); return np.add.reduceat(wide, np.arange(W) * 23040 // W, 1) / (23040 / W)
    v, n = cells(a * one), cells(one); known = n > .02
    for _ in range(64):
        if known.all(): break
        near = lambda q: sum(np.roll(np.pad(q, ((1, 1), (0, 0)), 'edge'), s, 1)[1 + r:H + 1 + r] for r in (-1, 0, 1) for s in (-1, 0, 1))
        k = near(known.astype(float)); fill = ~known & (k > 0); mean = near(np.where(known, v / np.maximum(n, 1e-9), 0)) / np.maximum(k, 1)
        v = np.where(fill, mean, v); n = np.where(fill, 1, n); known |= fill
    return np.where(known, v / np.maximum(n, 1e-9), 0)


def pack(cache, out):
    get = lambda name: np.load(f'{cache}/{name}.npy').astype('f8')
    lsm = get('lsm'); land = (lsm > .5).astype(float); sea = 1 - land
    high = get('geo') / 9.80665; months = [f'{m:02d}' for m in range(1, 13)]; planes = []
    byte = lambda a, most=255: np.clip(np.rint(a), 0, most).astype('u1')
    for m in months: planes.append(byte(shrink(get('snow' + m), weight=land) * 15, 15) << 4 | byte(shrink(get('ice' + m), weight=sea) * 15, 15))
    for m in months:
        q = byte(shrink(get('soil' + m), weight=land) / .45 * 15, 15); planes.append(q[:, ::2] << 4 | q[:, 1::2])
    for m in months: planes.append(byte((shrink(get('t' + m) - 273.15 + 6.5e-3 * high, w, h) + 70) * 2))
    planes.append(byte((shrink(high, weight=land) + 1000) / 50))
    kind = np.rint(get('th')).astype(int); shed = np.vectorize(lambda k: SHED.get(k, .9))(kind)
    planes.append(byte(shrink(shed, weight=land) * 255))
    raw = b''.join(np.diff(p.astype('i2'), axis=1, prepend=np.int16(0)).astype('u1').tobytes() for p in planes)
    z = zlib.compress(raw, 9)
    with open(out, 'wb') as f: f.write(z)
    print(f'{len(raw)} bytes, {len(z)} packed')


if __name__ == '__main__':
    if sys.argv[1:2] == ['fetch'] and len(sys.argv) == 3: fetch(sys.argv[2])
    elif sys.argv[1:2] == ['pack'] and len(sys.argv) == 4: pack(*sys.argv[2:])
    else: sys.exit(__doc__)
