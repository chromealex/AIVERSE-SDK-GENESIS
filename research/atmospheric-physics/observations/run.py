"""Reproduce the NCEP R1 / ERA5 air temperature benchmark in an external cache."""
import argparse
from datetime import datetime
from pathlib import Path

import h5py
import numpy as np

from surface import HERE, DAYS, MONTHS, NDAYS, climatology, require, skin, source, surface, table


NOAA = skin.ROOT + "ncep.reanalysis.derived/"
AIR_SHA = "4e1e1f593e538cc940590cccac8488dfad97de7a29e86a140300c8a791c640d8"
PRES_SHA = "fcc3c19abeebaaf099948ac90c3457d5717ea602df5e182f101aecb4873b752e"
PRESSURES = [1000, 925, 850, 700, 600, 500, 400, 300, 250, 200, 150, 100, 70, 50, 30, 20, 10]


def pressure_grid(f):
    lat, lon, time = f["lat"][:], f["lon"][:], f["time"]
    require(np.array_equal(lat, np.arange(90, -91, -2.5)) and
            np.array_equal(lon, np.arange(0, 360, 2.5)), "Expected regular 2.5 degree grid")
    require(time.attrs["units"] == b"hours since 1800-01-01 00:00:0.0", "Time units")
    hours = [(d - datetime(1800, 1, 1)).days * 24 for d in MONTHS]
    start = int(np.searchsorted(time[:], hours[0]))
    interval = slice(start, start + len(hours))
    require(np.array_equal(time[interval], hours), "Nonmatching months")
    edges = np.r_[90, .5*(lat[1:] + lat[:-1]), -90]
    weights = -np.diff(np.sin(np.deg2rad(edges.astype(float)))) / (2 * len(lon))
    require(abs(weights.sum()*len(lon)-1) < 1e-13 and np.all(weights > 0), "Pressure grid area")
    return interval, weights[:, None]


def units(field, expected, level):
    require(field.attrs["units"] == expected and field.attrs["level_desc"] == level, "Bad units or level")
    require(float(np.asarray(field.attrs.get("scale_factor", 1)).item()) == 1 and
            float(np.asarray(field.attrs.get("add_offset", 0)).item()) == 0, "Unexpected packing")


def layer(values, pressure, level, weights):
    require(values.shape == pressure.shape and np.all((values > 150) & (values < 400)), "Bad air temperature")
    w = weights * (pressure >= level)
    coverage = w.sum(axis=(1, 2))
    require(np.all((coverage > 0) & (coverage <= 1 + 1e-12)), "No valid area")
    return coverage, (w * values).sum(axis=(1, 2)), (weights * values).sum(axis=(1, 2))


def profile(cache, fetch):
    ta = source(cache, "air.mon.mean.nc", NOAA + "pressure/air.mon.mean.nc", fetch, AIR_SHA)
    ps = source(cache, "pres.sfc.mon.mean.nc", NOAA + "surface/pres.sfc.mon.mean.nc", fetch, PRES_SHA)
    rows, annual = [], []
    with h5py.File(ta) as t, h5py.File(ps) as p:
        i, weights = pressure_grid(t)
        j, _ = pressure_grid(p)
        units(t["air"], b"degC", b"Pressure Levels")
        units(p["pres"], b"millibars", b"Surface")
        require(t["level"].attrs["units"] == b"millibar" and
                np.array_equal(t["level"][:], PRESSURES), "Pressure levels")
        pressure = p["pres"][j].astype(float)
        require(pressure.shape == (120, 73, 144) and np.all((pressure >= 400) & (pressure <= 1150)),
                "Invalid surface pressure")
        previous = np.zeros(120)
        for k, level in enumerate(PRESSURES):
            values = t["air"][i, k].astype(float) + 273.15
            cov, weighted, full = layer(values, pressure, level, weights)
            require(np.all(cov >= previous - 1e-12), "Coverage decreases aloft")
            previous = cov
            fraction = climatology(cov)
            monthly = climatology(weighted) / fraction
            for m, (f, temp) in enumerate(zip(fraction, monthly), 1):
                rows.append((m, level, NDAYS[m-1], min(f, 1.), temp))
            pooled = np.dot(weighted, DAYS) / np.dot(cov, DAYS)
            require(abs(np.average(monthly, weights=NDAYS*fraction) - pooled) < 1e-9, "Profile closure")
            annual.append((level, min(1., np.average(cov, weights=DAYS)), pooled,
                           np.average(full, weights=DAYS), pooled - np.average(full, weights=DAYS)))
    rows.sort(key=lambda r: (r[0], -r[1]))
    return {"profile.csv": table("month pressure_hPa days coverage air_K", rows),
            "mask.csv": table("pressure_hPa coverage air_K unmasked_K difference_K", annual)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--prior-cache", type=Path, help="Reuse two NOAA surface files from the skin benchmark")
    parser.add_argument("--fetch", action="store_true", help="Download missing data files")
    parser.add_argument("--write", action="store_true", help="Regenerate all six tables instead of checking")
    options = parser.parse_args()
    outputs = surface(options.cache, options.prior_cache or options.cache, options.fetch)
    outputs.update(profile(options.cache, options.fetch))
    for name, result in outputs.items():
        path = HERE / name
        if options.write:
            path.write_bytes(result)
        else:
            require(path.read_bytes() == result, "CSV mismatch " + name)
    print("Verified 120 months, 3652 ERA5 days, 12 bands and 17 pressure levels")


if __name__ == "__main__":
    main()
