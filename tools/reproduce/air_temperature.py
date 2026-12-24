"""Temperature of the Earth's air for the thermometer of the site (examples/atlas/climate.js), and its water vapour for gases.js.

    python3 tools/reproduce/air_temperature.py CACHE_DIR examples/atlas/climate.js      # needs numpy, numcodecs; about 500 MB of downloads

Source: ERA5 (Copernicus Climate Change Service / ECMWF), the 1990-2019 climatology by day of the year and hour
that WeatherBench 2 publishes on a grid of 1.5 degrees (gs://weatherbench2, CC BY 4.0).
Every place gets a fit: T = mean + season * x + half * (2 x^2 - 1) + day * (cos, sin)(local hour), where x is the sine of the Sun's
declination over its greatest value. The same declination comes twice a year, so x is taken `lag` days late:
the air follows the Sun. Above the ground: zonal means every 1 km up to 20 km.
`wet` is the vapour over every place, kg/m2. `--water` works out that part alone (30 MB) and puts it into the file that is there.
"""
import base64
import json
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numcodecs
import numpy as np

ROOT = "https://storage.googleapis.com/weatherbench2/datasets/"
CLIM = ROOT + "era5-hourly-climatology/1990-2019_6h_240x121_equiangular_with_poles_conservative.zarr/"
FULL = ROOT + "era5/1959-2023_01_10-6h-240x121_equiangular_with_poles_conservative.zarr/"
G, TILT = 9.80665, 23.44


def get(url, cache):
    f = cache / url.replace(ROOT, "").replace("/", "_")
    if not f.exists():
        f.write_bytes(urllib.request.urlopen(url, timeout=300).read())
    return f.read_bytes()


def chunk(base, name, key, cache):
    m = json.loads(get(f"{base}{name}/.zarray", cache))
    raw = get(f"{base}{name}/{key}", cache)
    codec = numcodecs.get_codec(m["compressor"]) if m["compressor"] else None
    return np.frombuffer(codec.decode(raw) if codec else raw, m["dtype"]).reshape(m["chunks"], order=m["order"])


def season(day, lag=0):
    n = day - lag
    return -np.cos(2 * np.pi * (n + 10) / 365.25)          # 1 at the June solstice, -1 in December


def fit(x, y):                                              # y = a + b x along the first axis
    x0, y0 = x.mean(), y.mean(0)
    return y0, np.tensordot(x - x0, y, 1) / ((x - x0) ** 2).sum()


def fit2(x, y):                                             # y = a + b x + c (2 x^2 - 1): the long flat winter of Antarctica needs the last one
    A = np.stack([np.ones_like(x), x, 2 * x * x - 1], 1)
    return np.linalg.lstsq(A, y.reshape(len(x), -1), rcond=None)[0].reshape(3, *y.shape[1:])


def water(cache, lag):                                      # kg of vapour over a square metre: the year's mean and half of the swing from December to June, grid of 3 degrees
    with ThreadPoolExecutor(8) as pool:
        w = np.concatenate(list(pool.map(lambda i: chunk(CLIM, "total_column_water_vapour", f"0.{i}.0.0", cache).mean(0), range(13))))[:366]      # day, lon, lat
    a, b = fit(season(np.arange(1, 367), lag), w)
    wide = lambda f: np.roll((np.roll(f, 1, 0) + 2 * f + np.roll(f, -1, 0))[::2] / 4, f.shape[0] // 4, 0).T[::-1][::2]
    planes, scale = [wide(a), wide(b)], [.25, .25]
    pack = [base64.b64encode(np.clip(np.rint(p / q), 0, 255).astype("u1").tobytes() if n == 0 else np.clip(np.rint(p / q), -128, 127).astype("i1").tobytes()).decode() for n, (p, q) in enumerate(zip(planes, scale))]
    return dict(w=planes[0].shape[1], h=planes[0].shape[0], scale=scale, planes=pack)


def write(out, d):
    out.write_text("// Made by tools/reproduce/air_temperature.py, do not edit. ERA5 1990-2019, contains modified Copernicus Climate Change Service information.\nwindow.GenesisClimate=" + json.dumps(d, separators=(",", ":")) + ";\n", encoding="utf-8")


def main(cache, out):
    cache.mkdir(parents=True, exist_ok=True)
    parts = range(13)
    with ThreadPoolExecutor(8) as pool:
        ground = list(pool.map(lambda i: chunk(CLIM, "2m_temperature", f"0.{i}.0.0", cache), parts))
        jobs = [(v, i, k) for v in ("temperature", "geopotential") for i in parts for k in range(5)]
        zonal = dict(zip(jobs, pool.map(lambda j: chunk(CLIM, j[0], f"0.{j[1]}.{j[2]}.0.0", cache).mean((0, 3)), jobs)))   # over hours and longitudes
    t2 = np.concatenate(ground, 1)[:, :366] - 273.15        # hour, day, lon, lat
    lat = chunk(CLIM, "latitude", "0", cache)
    lon = chunk(CLIM, "longitude", "0", cache)
    level = chunk(CLIM, "level", "0", cache)
    assert lat[0] < 0 and lon[0] == 0 and level[0] < level[-1], (lat[:2], lon[:2], level)
    z0 = chunk(FULL, "geopotential_at_surface", "0.0", cache) / G
    day = np.arange(1, 367)
    daily, noon = t2.mean(0), np.array([0, 6, 12, 18])
    lags = {q: float(((daily - (lambda a, b: a + season(day, q)[:, None, None] * b)(*fit(season(day, q), daily))) ** 2 * np.cos(np.radians(lat))).mean()) for q in range(0, 61, 5)}
    lag = min(lags, key=lags.get)
    a, b, half = fit2(season(day, lag), daily)
    h = (noon[:, None] + lon[None] / 15) * np.pi / 12       # local solar hour of every sample
    wave = t2.mean(1) - daily.mean(0)
    c, s = (wave * np.cos(h)[..., None]).sum(0) / 2, (wave * np.sin(h)[..., None]).sum(0) / 2
    T, Z = (np.concatenate([np.concatenate([zonal[v, i, k] for k in range(5)], 1) for i in parts])[:366, :13] for v in ("temperature", "geopotential"))
    T, Z = T - 273.15, Z / G / 1000                          # day, level, lat
    km = np.arange(0, 21)
    P = np.array([[np.interp(km, Z[d, ::-1, y], T[d, ::-1, y]) for y in range(len(lat))] for d in range(0, 366, 6)])
    pa, pb = fit(season(day[::6], lag), P)                   # lat, km
    roll = lambda f: np.roll(f, len(lon) // 2, 0).T[::-1]    # rows from the north, columns from 180 W
    planes = [roll(a), roll(b), roll(c), roll(s), roll(z0), pa[::-4], pb[::-4], roll(half)]
    scale = [.5, .25, .1, .1, 25, .75, .25, .1]
    pack = [base64.b64encode(np.clip(np.rint(p / q), -128, 127).astype("i1").tobytes() if n != 4 else np.clip(np.rint(p / q), 0, 255).astype("u1").tobytes()).decode() for n, (p, q) in enumerate(zip(planes, scale))]
    d = dict(what="temperature of the Earth's air, C", source="ERA5 1990-2019 (Copernicus Climate Change Service, WeatherBench 2, CC BY 4.0)", w=len(lon), h=len(lat), lagDays=lag, tilt=TILT, rows=pa[::-4].shape[0], km=len(km), scale=scale, planes=pack)
    d["wet"] = water(cache, lag)
    write(out, d)
    x = season(day, lag)[:, None, None]
    err = daily - (a + x * b + (2 * x * x - 1) * half)
    print("lag", lag, "rms of the season fit", float(np.sqrt((err ** 2 * np.cos(np.radians(lat))).mean() / np.cos(np.radians(lat)).mean())), "bytes", out.stat().st_size)


if __name__ == "__main__":
    where, page = [Path(p) for p in sys.argv[1:] if not p.startswith("--")]
    if "--water" in sys.argv:
        where.mkdir(parents=True, exist_ok=True)
        old = json.loads(page.read_text(encoding="utf-8").split("GenesisClimate=", 1)[1].rstrip(";\n"))
        write(page, {**old, "wet": water(where, old["lagDays"])})
    else:
        main(where, page)
