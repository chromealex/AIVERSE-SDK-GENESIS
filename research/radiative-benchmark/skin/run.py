"""Paired NCEP R1 skin and two-metre observations of model output.

Use --fetch once to populate an external cache, --write to replace the CSV.
"""
import argparse
import calendar
import csv
from datetime import datetime
import hashlib
import io
from pathlib import Path
import shutil
import urllib.request

import h5py
import numpy as np


ROOT = "https://downloads.psl.noaa.gov/Datasets/"
GAUSS = "ncep.reanalysis.derived/surface_gauss/"
SOURCES = {
    "skt.sfc.nc": (GAUSS + "skt.sfc.mon.mean.nc",
                   "ba38a18a9745b37295260c79dfdcb0ee83ada0d0ac34a21e4c1aee559f45254f"),
    "air.2m.nc": (GAUSS + "air.2m.mon.mean.nc",
                  "1b9d2f0a002177a78b37ce1e3d8edda40f356f73900d3dbc1e3a8d11aa6d9aba"),
    "land.nc": ("ncep.reanalysis/surface_gauss/land.sfc.gauss.nc",
                "7da97a6d508a499302002891bb11e7c284d99019698cb89de1b5f5da37df3ca3"),
}
SIGMA = 5.670374419e-8
MONTHS = [datetime(2005 + i//12, 1 + i%12, 1) for i in range(6, 126)]
DAYS = np.array([calendar.monthrange(d.year, d.month)[1] for d in MONTHS])
CSV = Path(__file__).with_name("paired.csv")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify(cache, fetch):
    cache.mkdir(parents=True, exist_ok=True)
    for name, (path, expected) in SOURCES.items():
        target = cache / name
        if not target.exists() and fetch:
            partial = target.with_suffix(".part")
            with urllib.request.urlopen(ROOT + path, timeout=120) as response, partial.open("wb") as out:
                shutil.copyfileobj(response, out)
            require(hashlib.sha256(partial.read_bytes()).hexdigest() == expected, "New release of " + name)
            partial.replace(target)
        require(target.is_file(), "Missing " + name + ", use --fetch")
        require(hashlib.sha256(target.read_bytes()).hexdigest() == expected, "SHA-256 mismatch " + name)


def read_temp(f, name, unit, level):
    time = f["time"]
    require(time.attrs["units"] == b"hours since 1800-01-01 00:00:0.0", "Time units")
    expected = [(m - datetime(1800, 1, 1)).days * 24 for m in MONTHS]
    hours = time[:]
    start = int(np.searchsorted(hours, expected[0]))
    require(np.array_equal(hours[start:start+120], expected), "Month mismatch")
    v = f[name]
    require(v.attrs["units"] == unit and v.attrs["level_desc"] == level, "Temperature metadata")
    require(v.attrs["scale_factor"].item() == 1 and v.attrs["add_offset"].item() == 0, "Scale")
    values = v[start:start+120].astype(np.float64)
    if unit == b"degC":
        values += 273.15
    require(values.shape == (120, 94, 192) and np.all((values > 150) & (values < 400)), "Bad temperature")
    return values


def inputs(cache):
    with h5py.File(cache/"skt.sfc.nc") as s, h5py.File(cache/"air.2m.nc") as a, h5py.File(cache/"land.nc") as m:
        for axis in ("lat", "lon"):
            for other in (a, m):
                require(np.array_equal(s[axis][:], other[axis][:]), "Coordinates differ")
        x, weights = np.polynomial.legendre.leggauss(94)
        require(np.max(np.abs(np.degrees(np.arcsin(x[::-1])) - s["lat"][:])) < .0001, "Gaussian latitudes")
        require(np.array_equal(s["lon"][:], np.arange(192)*1.875), "Longitude spacing")
        area = np.broadcast_to(weights[::-1, None] / (2 * 192), (94, 192))
        land = m["land"][0]
        require(np.array_equal(np.unique(land), [0, 1]) and land.shape == area.shape, "Nonbinary mask")
        skin = read_temp(s, "skt", b"degC", b"Surface")
        air = read_temp(a, "air", b"degK", b"2 m")
    return skin, air, area, land.astype(bool)


def calculate(skin, air, area, land):
    dt = skin - air
    fs, fa = SIGMA * skin**4, SIGMA * air**4
    df = fs - fa
    factored = SIGMA * dt * (skin + air) * (skin**2 + air**2)
    require(np.max(np.abs(df - factored)) < 1e-10, "Flux difference identity")
    fields = dict(skin_K=skin, air2m_K=air, delta_K=dt, absDelta_K=np.abs(dt),
                  skin_Wm2=fs, airProxy_Wm2=fa, delta_Wm2=df, absDelta_Wm2=np.abs(df),
                  skinWarmerFraction=(dt > 0))
    output = io.StringIO()
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(["start", "end", "mask", "days", "pairs", "areaFraction", *fields,
                     "deltaFromMeanT_Wm2", "deltaEps098_Wm2"])
    for first, last in [(0, 120)] + [(i, i+12) for i in range(0, 120, 12)]:
        period = slice(first, last)
        days = DAYS[period]
        stats = []
        for mask, selected in [("all", np.ones_like(land)), ("land", land), ("sea", ~land)]:
            space = area * selected
            fraction = space.sum()
            w = (days / days.sum())[:, None, None] * (space / fraction)
            means = np.array([np.sum(w * data[period]) for data in fields.values()])
            require(abs(w.sum()-1) < 1e-12, "Unnormalised weights")
            stats.append(means * fraction)
            uniform = SIGMA * (means[0]**4 - means[1]**4)
            writer.writerow([MONTHS[first].strftime("%Y-%m"), MONTHS[last-1].strftime("%Y-%m"),
                             mask, days.sum(), len(days)*selected.sum(),
                             *(f"{v:.8f}" for v in (fraction, *means, uniform, .98*means[6]))])
        require(np.max(np.abs(stats[0]-stats[1]-stats[2])) < 1e-9, "Masked sums do not close")
    return output.getvalue().encode()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--write", action="store_true")
    options = parser.parse_args()
    require(DAYS.sum() == 3652, "Period")
    verify(options.cache, options.fetch)
    result = calculate(*inputs(options.cache))
    if options.write:
        CSV.write_bytes(result)
    else:
        require(CSV.read_bytes() == result, "CSV mismatch")
    print("Paired skin benchmark passed, 120 months, 33 rows")
