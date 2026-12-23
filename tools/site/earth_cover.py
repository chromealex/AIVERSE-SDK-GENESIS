#!/usr/bin/env python3
"""Earth's cover for genesis_globe from ESA WorldCover 2021 (10 m, CC BY 4.0).

    python3 tools/site/earth_cover.py WORK        # rasterio, numpy, scipy, Pillow; about 5 minutes, 400 MB read

Writes examples/planets/earth-cover.jpg (red trees, green herbs, blue ice, shares of the ground, 2048 x 1024) and
earth-color.jpg (square root of the reflectance of bare ground, 4096 x 2048; mean soil where plants hide it).
earth-photo.jpg is the land as it looks from above, 8192 x 4096, about 10 minutes more. WORK keeps the sums, so a second run only draws the maps. Nothing is read at full size: the files carry overviews.

(c) ESA WorldCover project 2021 / Contains modified Copernicus Sentinel data (2021) processed by ESA WorldCover consortium.
"""
import os
import re
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage

OUT = Path(__file__).resolve().parents[2] / "examples" / "planets"
HOST = "https://{}.s3.eu-central-1.amazonaws.com/"
CODES = [10, 20, 30, 40, 50, 60, 70, 80, 90, 95, 100]  # trees shrubs grass crops built bare snow water marsh mangrove moss
SOIL = np.array([.175, .126, .086])                    # mean reflectance of soil under plants
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN="EMPTY_DIR", CPL_VSIL_CURL_ALLOWED_EXTENSIONS=".tif", GDAL_HTTP_MAX_RETRY="4", GDAL_HTTP_RETRY_DELAY="1", GDAL_NUM_THREADS="1")


def listing(bucket, prefix, ending):
    keys, token = [], ""
    while True:
        url = HOST.format(bucket) + f"?list-type=2&prefix={prefix}" + (f"&continuation-token={urllib.request.quote(token, safe='')}" if token else "")
        page = urllib.request.urlopen(url, timeout=60).read().decode()
        keys += [k for k in re.findall(r"<Key>([^<]+)</Key>", page) if k.endswith(ending)]
        more = re.search(r"<NextContinuationToken>([^<]+)<", page)
        if not more:
            return keys
        token = more[1]


def cells(left, bottom, right, top, n, m, width, height):
    """The map cell under every pixel of a tile of n rows and m columns."""
    lon = left + (np.arange(m) + .5) / m * (right - left)
    lat = top - (np.arange(n) + .5) / n * (top - bottom)
    return ((((90 - lat) / 180 * height).astype(int))[:, None] * width + (((lon + 180) / 360 * width).astype(int) % width)[None, :]).ravel()


def gather(work, one, jobs, threads):
    missed = 0
    with ThreadPoolExecutor(threads) as pool:
        for r in pool.map(one, jobs):
            if r is None:
                missed += 1
            else:
                work(*r)
    print(f"{len(jobs)} files, {missed} unread", flush=True)
    if missed > len(jobs) * .01:
        raise SystemExit("too many files unread, run again")


def classes(width=2048, height=1024):
    import rasterio
    total, lut = np.zeros((12, height * width), np.uint32), np.zeros(256, int)
    lut[CODES] = np.arange(1, 12)

    def one(key):
        try:
            with rasterio.open("/vsicurl/" + HOST.format("esa-worldcover") + key) as d:
                x, b = d.read(1, out_shape=(562, 562)), d.bounds
        except rasterio.errors.RasterioError:
            return None
        u, back = np.unique(cells(*b, 562, 562, width, height), return_inverse=True)
        return u, np.stack([np.bincount(back, lut[x].ravel() == i, len(u)) for i in range(12)])

    def add(u, s):
        total[:, u] += s.astype(np.uint32)
    gather(add, one, listing("esa-worldcover", "v200/2021/map/", "_Map.tif"), 40)
    return total.reshape(12, height, width)


def ground(share, width=4096, height=2048):
    """Sums of the red, green and blue composites where most of the land is bare; everywhere without a share."""
    import rasterio
    h, w = share.shape if share is not None else (1, 1)
    jobs = []
    for key in listing("esa-worldcover-s2", "rgbnir/2021/", ".tif"):
        m = re.search(r"_([NS])(\d\d)([EW])(\d\d\d)_S2RGB", key)
        if not m:
            continue
        lat, lon = int(m[2]) * (1 if m[1] == "N" else -1), int(m[4]) * (1 if m[3] == "E" else -1)
        y, x = max(int((89 - lat) / 180 * h), 0), int((lon + 180) / 360 * w)
        if share is None or share[y:y + 6, x:x + 6].mean() > .35:
            jobs.append((key, lat, lon))
    total, count = np.zeros((3, height * width)), np.zeros(height * width)

    def one(job):
        key, lat, lon = job
        try:
            with rasterio.open("/vsicurl/" + HOST.format("esa-worldcover-s2") + key) as d:
                x = d.read([1, 2, 3], out_shape=(3, d.height // 16, d.width // 16))
        except rasterio.errors.RasterioError:
            return None
        ok = (x.min(0) > 0).ravel()
        u, back = np.unique(cells(lon, lat, lon + 1, lat + 1, *x.shape[1:], width, height)[ok], return_inverse=True)
        return u, np.stack([np.bincount(back, c.ravel()[ok], len(u)) for c in x]), np.bincount(back, None, len(u))

    def add(u, s, n):
        total[:, u] += s
        count[u] += n
    gather(add, one, jobs, 48)
    return total.reshape(3, height, width), count.reshape(height, width)


def photo(work, width=8192, height=4096):
    """The land as it looks from above, plants and snow with it: square root of the reflectance, black where nothing is known."""
    kept = work / "photo.npz"
    if not kept.is_file():
        s, n = ground(None, width, height)
        np.savez(kept, S=s.astype(np.float32), N=n.astype(np.uint32))
    z = np.load(kept)
    s, n = z["S"], z["N"]
    known = n > 3
    # Past the shore the nearest land goes on for a few pixels, so that no edge of the picture falls on the beach.
    far, at = ndimage.distance_transform_edt(~known, return_indices=True)
    rgb = np.sqrt(np.clip(s / np.maximum(n, 1) / 1e4, 0, 1))[:, at[0], at[1]] * np.clip((12 - far) / 4, 0, 1)
    photo = Image.fromarray((np.moveaxis(rgb, 0, -1) * 255 + .5).astype(np.uint8))
    photo.save(OUT / "earth-photo.jpg", quality=82, optimize=True)
    photo.resize((4096, 2048), Image.BOX).save(OUT / "earth-photo-half.jpg", quality=80, optimize=True)      # what the scene begins with


def main(work):
    work.mkdir(parents=True, exist_ok=True)
    kept = work / "cls.npy"
    if not kept.is_file():
        np.save(kept, classes())
    c = np.load(kept).astype(np.float32)
    _, tree, shrub, grass, crop, built, bare, snow, _, marsh, mangrove, moss = c
    land = tree + shrub + grass + crop + built + bare + snow + marsh + mangrove + moss
    any_, one = land > 0, np.maximum(land, 1)

    # Shores of the relief and of the satellite differ by a pixel or two: the nearest land fills the gap, nothing farther.
    far, at = ndimage.distance_transform_edt(~any_, return_indices=True)
    a = np.stack([tree + mangrove + .12 * shrub + .1 * built + .15 * marsh, grass + crop + .65 * shrub + .8 * marsh + .8 * moss + .35 * built, snow]) / one
    a = a[:, at[0], at[1]]
    a[:, far > 14] = 0
    south = 90 - (np.arange(a.shape[1]) + .5) / a.shape[1] * 180 < -60      # Antarctica is not in the data
    a[:, south] = np.array([0, 0, 1])[:, None, None]
    Image.fromarray(np.moveaxis(np.round(np.clip(a, 0, 1) * 31) * 255 / 31, 0, -1).astype(np.uint8)).save(OUT / "earth-cover.jpg", quality=92, subsampling=0, optimize=True)

    share = np.where(any_, bare / one, 0)
    kept = work / "bare.npz"
    if not kept.is_file():
        s, n = ground(share)
        np.savez(kept, S=s, N=n)
    z = np.load(kept)
    h, w = 2 * share.shape[0], 2 * share.shape[1]
    s, n = z["S"].reshape(3, h, w), z["N"].reshape(h, w)
    trust = np.clip((ndimage.zoom(share, 2, order=1) - .15) / .45, 0, 1) * (n > 3)
    rgb = SOIL + (np.moveaxis(s / np.maximum(n, 1), 0, -1) / 1e4 - SOIL) * ndimage.gaussian_filter(trust, 1.2)[..., None] * (n > 3)[..., None]
    Image.fromarray((np.sqrt(np.clip(rgb, 0, 1)) * 255 + .5).astype(np.uint8)).save(OUT / "earth-color.jpg", quality=80, optimize=True)
    photo(work)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(Path(sys.argv[1]))
