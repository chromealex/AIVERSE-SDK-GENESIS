"""Surface benchmark for 2005-07 through 2015-06. All temperatures in kelvins."""
from datetime import date, timedelta
from pathlib import Path
import csv
import hashlib
import importlib.util
import io
import shutil
import urllib.request

import h5py
import numpy as np


HERE = Path(__file__).resolve().parent
PRIOR = HERE.parents[1] / "radiative-benchmark" / "skin"
spec = importlib.util.spec_from_file_location("paired_skin", PRIOR / "run.py")
skin = importlib.util.module_from_spec(spec)
spec.loader.exec_module(skin)
MONTHS, DAYS, require = skin.MONTHS, skin.DAYS, skin.require
GROUP = np.array([m.month for m in MONTHS])
NDAYS = np.array([DAYS[GROUP == m].sum() for m in range(1, 13)])
PULSE = "https://sites.ecmwf.int/data/climatepulse/data/series/era5_daily_series_2t_global.csv"
ERA5_SUBSET = "a94acb6b9466bdad34d38415177123b77753e62907926bb4df13645e5fdba2f7"


def check_sha(path, expected):
    digest = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
    require(digest.hexdigest() == expected, "SHA-256 mismatch " + path.name)


def source(cache, name, url, fetch, sha=None):
    target = cache / name
    if not target.exists() and fetch:
        cache.mkdir(parents=True, exist_ok=True)
        partial = target.with_suffix(target.suffix + ".part")
        with urllib.request.urlopen(url, timeout=180) as response, partial.open("wb") as out:
            shutil.copyfileobj(response, out, length=1 << 20)
        if sha:
            check_sha(partial, sha)
        partial.replace(target)
    require(target.is_file(), "Missing " + name + ", use --fetch")
    if sha:
        check_sha(target, sha)
    return target


def table(columns, rows):
    output = io.StringIO()
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(columns.split())
    for row in rows:
        require(len(columns.split()) == len(row), "Column mismatch")
        writer.writerow([f"{round(float(x), 8) or 0.:.8f}" if isinstance(x, (float, np.floating)) else x
                         for x in row])
    return output.getvalue().encode()


def climatology(values):
    require(len(values) == 120 and np.all(np.isfinite(values)), "Bad monthly series")
    return np.array([np.average(values[GROUP == m], weights=DAYS[GROUP == m], axis=0)
                     for m in range(1, 13)])


def pulse(text):
    # The full product refreshes daily. Pin the exact dated observations used.
    require("# Units: deg. C" in text.splitlines(), "ERA5 units")
    rows = csv.DictReader(line for line in text.splitlines() if not line.startswith("#"))
    require({"date", "2t", "status"} <= set(rows.fieldnames or []), "ERA5 columns")
    expected = date(2005, 7, 1)
    digest = hashlib.sha256()
    values = []
    for row in rows:
        if not "2005-07-01" <= row["date"] < "2015-07-01":
            continue
        require(row["date"] == expected.isoformat(), "ERA5 date gap or duplicate")
        require(row["status"] == "FINAL", "Preliminary ERA5")
        digest.update(f"{row['date']},{row['2t']}\n".encode())
        value = float(row["2t"]) + 273.15
        require(150 < value < 400, "Invalid ERA5 value")
        values.append(value)
        expected += timedelta(days=1)
    require(len(values) == sum(DAYS) == 3652, "ERA5 incomplete")
    require(digest.hexdigest() == ERA5_SUBSET, "ERA5 historical subset changed")
    return np.array([np.mean(block) for block in np.split(values, np.cumsum(DAYS)[:-1])])


def bands(lat, lon):
    x, w = np.polynomial.legendre.leggauss(94)
    require(lat.shape == (94,) and np.max(np.abs(np.degrees(np.arcsin(x[::-1])) - lat)) < .0001,
            "Gaussian latitudes must run from north to south")
    require(np.array_equal(lon, np.arange(192)*1.875), "Longitude spacing")
    # Integrate each constant cell mean over its intersection with each zone.
    edges = np.r_[-1., -1. + np.cumsum(w)]
    z = np.linspace(-1., 1., 13)
    overlap = np.maximum(0., np.minimum(z[1:, None], edges[None, 1:]) -
                          np.maximum(z[:-1, None], edges[None, :-1]))
    require(np.max(np.abs(overlap.sum(axis=0) - w)) < 1e-13, "Missing cell area")
    require(np.max(np.abs(overlap.sum(axis=1) - 1/6)) < 1e-13, "Unequal zone area")
    return z, 6 * overlap[:, ::-1], w[::-1]/2


def discrepancy(ncep, era, days):
    bias = ncep - era
    mean = lambda x: np.average(x, weights=days)
    return (mean(ncep), mean(era), mean(bias), mean(abs(bias)), mean(bias**2)**.5, max(abs(bias)))


def surface(cache, prior_cache, fetch):
    era = pulse(source(cache, "era5.csv", PULSE, fetch).read_text(encoding="utf-8"))
    data = []
    for name, var, units, level in [("skt.sfc.nc", "skt", b"degC", b"Surface"),
                                    ("air.2m.nc", "air", b"degK", b"2 m")]:
        link, sha = skin.SOURCES[name]
        path = source(prior_cache, name, skin.ROOT + link, fetch, sha)
        with h5py.File(path) as f:
            if not data:
                lat, lon = f["lat"][:], f["lon"][:]
                z, area, global_area = bands(lat, lon)
            require(np.array_equal(lat, f["lat"][:]) and np.array_equal(lon, f["lon"][:]),
                    "Nonmatching temperature grids")
            data.append(skin.read_temp(f, var, units, level).mean(axis=-1))
    fields = np.stack(data, axis=1)
    series = fields @ global_area
    zonal = climatology(fields @ area.T)
    means = climatology(np.column_stack([series, era]))
    require(np.max(np.abs(means[:, :2] - zonal.mean(axis=2))) < 1e-9, "Zone closure")
    with (PRIOR / "paired.csv").open() as f:
        prior = next(csv.DictReader(f))
    require(prior["mask"] == "all" and prior["days"] == "3652", "Prior interval")
    for j, field in enumerate(("skin_K", "air2m_K")):
        require(abs(np.average(series[:, j], weights=DAYS) - float(prior[field])) < 1e-7,
                "Prior global temperature mismatch")

    return {
        "zones.csv": table("month zone sinSouth sinNorth days skin_K air2m_K", (
            (m+1, k, z[k], z[k+1], NDAYS[m], *zonal[m, :, k])
            for m in range(12) for k in range(12))),
        "global.csv": table("month days skin_K air2m_K era5_2m_K",
                            ((m+1, NDAYS[m], *means[m]) for m in range(12))),
        "crosscheck.csv": table("months days ncep_K era5_K bias_K mae_K rmse_K maxAbs_K", [
            (120, DAYS.sum(), *discrepancy(series[:, 1], era, DAYS)),
            (12, NDAYS.sum(), *discrepancy(means[:, 1], means[:, 2], NDAYS))]),
        "monthly.csv": table("year month days skin_K air2m_K era5_2m_K", (
            (d.year, d.month, DAYS[i], *series[i], era[i]) for i, d in enumerate(MONTHS)))
    }
