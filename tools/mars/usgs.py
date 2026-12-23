"""Pictures and heights of Mars from the open store of USGS Astrogeology, read by ranges: for heights.py and tones.py beside."""
import subprocess
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

BASE = "https://asc-pds-services.s3.us-west-2.amazonaws.com/mosaic/"
MOLA = (BASE + "Mars_MGS_MOLA_DEM_mosaic_global_463m.tif", 46080, 23040, 184973)   # rows of int16, metres above the areoid, from 90 N and 180 W
HRSC = (BASE + "Mars/HRSC_MOLA_Blend/Mars_HRSC_MOLA_BlendDEM_Global_200mp_v2.tif", 106694, 53347)
TORN = [(21.6, 20.1, -139.85, -138.5), (18.45, 16.2, -139.75, -138.85), (23.95, 23.6, -134.3, -131.4)]     # north, south, west, east: gaps between its strips, filled with flat facets


def fetch(url, first, size):
    for _ in range(6):
        data = subprocess.run(["curl", "-s", "-m", "300", "-r", f"{first}-{first + size - 1}", url], capture_output=True).stdout
        if len(data) == size:
            return data
    raise SystemExit(f"bytes {first} of {url} do not come")


def start(url, height, bands=1):
    """Where the rows of an uncompressed TIFF or BigTIFF begin."""
    head = fetch(url, 0, 16)
    big = head[2] == 43
    if head[:2] != b"II":
        raise SystemExit(f"{url} is not a TIFF of ours")
    count, size, wide = (8, 20, 8) if big else (2, 12, 4)
    at = int.from_bytes(head[8:16] if big else head[4:8], "little")
    n = int.from_bytes(fetch(url, at, count), "little")
    tags = fetch(url, at + count, n * size)
    for k in range(n):
        t = tags[size * k:size * k + size]
        if t[:2] == b"\x11\x01":            # StripOffsets
            return np.frombuffer(fetch(url, int.from_bytes(t[-wide:], "little"), wide * height * bands), f"<u{wide}").astype(np.int64)
    raise SystemExit(f"{url} has no rows")


def rows(url, offsets, width, top, count, kind="u1", band=0, height=0):
    """Rows of a picture that lie one behind another."""
    out, size = np.empty((count, width), kind), np.dtype(kind).itemsize

    def part(y):
        n = min(128, count - y)
        out[y:y + n] = np.frombuffer(fetch(url, int(offsets[band * height + top + y]), n * width * size), kind).reshape(n, width)
    with ThreadPoolExecutor(12) as pool:
        list(pool.map(part, range(0, count, 128)))
    return out


def smooth(a, sigma):
    return gaussian_filter(a, sigma, mode="nearest", truncate=3)


def sample(a, down, across):
    """A picture at rows and columns given one by one, linear between its points."""
    y, x = np.meshgrid(np.asarray(down, np.float32), np.asarray(across, np.float32), indexing="ij")
    return map_coordinates(a, [y, x], order=1, mode="nearest")


def fine_heights(north, south, west, east, per):
    """Heights by the stereo camera of Mars Express, `per` points a degree. Where they leave the altimeter's on a wide front, its own stand."""
    n, s, w, e = north + 1, south - 1, west - 1, east + 1
    lat, lon = north - (np.arange((north - south) * per) + .5) / per, west + (np.arange((east - west) * per) + .5) / per
    url, width, height, first = MOLA
    one = width / 360
    laser = rows(url, first + np.arange(height, dtype=np.int64) * width * 2, width, int((90 - n) * one), int((n - s) * one), "<i2")[:, int((w + 180) * one):int((e + 180) * one)].astype(np.float32)
    laser = sample(laser, (n - lat) * one - .5, (lon - w) * one - .5)
    url, width, height = HRSC
    one = width / 360
    top, left = int((90 - n) * one), int((w + 180) * one)
    a = rows(url, start(url, height), width, top, int((n - s) * one), "<i2")[:, left:int((e + 180) * one)].astype(np.float32)
    a = sample(smooth(a, .5), (90 - lat) * one - .5 - top, (lon + 180) * one - .5 - left)
    a -= smooth(a - laser, per / 10)         # strips of the camera lie up to 40 m off
    off = np.clip(np.abs(smooth(a - laser, per / 40)) / 250 - 1, 0, 1)
    for north, south, west, east in TORN:
        off[np.ix_((lat < north) & (lat > south), (lon > west) & (lon < east))] = 1
    return a + (laser - a) * smooth(off, 6)
