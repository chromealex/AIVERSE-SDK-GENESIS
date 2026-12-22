"""Annual mean temperature of the sea surface for the dive (examples/atlas/sea/surface.json).

    python3 tools/reproduce/sea_surface.py CACHE_DIR examples/atlas/sea/surface.json      # needs numpy, netCDF4; about 120 MB of downloads

Source: NOAA OISST v2.1 daily analysis (Huang et al. 2021, J. Climate 34, 2923, doi:10.1175/JCLI-D-20-0166.1), satellites, ships and
buoys, 0.25 degrees, public domain. Two days a month of 2022-2024 are averaged and put on 1.5 degrees; land takes its nearest sea.
"""
import base64, json, sys, urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np

URL = "https://noaa-cdr-sea-surface-temp-optimum-interpolation-pds.s3.amazonaws.com/data/v2.1/avhrr/{0}/oisst-avhrr-v02r01.{0}{1:02d}.nc"
W, H, LOW, SCALE = 240, 120, -2.0, 0.13
cache, out = Path(sys.argv[1]), Path(sys.argv[2]); cache.mkdir(parents=True, exist_ok=True)


def fetch(job):
    to = cache / f"{job[0]}{job[1]:02d}.nc"
    if not to.exists() or to.stat().st_size < 1e5: urllib.request.urlretrieve(URL.format(*job), to)
    return to


def read(path):
    import netCDF4
    with netCDF4.Dataset(path) as d: return np.ma.filled(d["sst"][0, 0].astype(float), np.nan)


files = list(ThreadPoolExecutor(8).map(fetch, [(f"{y}{m:02d}", d) for y in (2022, 2023, 2024) for m in range(1, 13) for d in (8, 23)]))
total = 0
for f in files: total = total + read(f)
sst = np.roll(total / len(files), 720, 1)[::-1]                                                  # from 180 W, north first
sst = sst.reshape(H, 720 // H, W, 1440 // W); n = np.isfinite(sst).sum((1, 3)); mean = np.where(n > 0, np.nansum(sst, (1, 3)) / np.maximum(n, 1), np.nan)
while np.isnan(mean).any():                                                                      # land: the sea spreads over it
    near = np.stack([np.roll(mean, 1, 1), np.roll(mean, -1, 1), np.vstack([mean[:1], mean[:-1]]), np.vstack([mean[1:], mean[-1:]])]); k = np.isfinite(near).sum(0); mean = np.where(np.isnan(mean) & (k > 0), np.nansum(near, 0) / np.maximum(k, 1), mean)
b = np.clip(np.round((mean - LOW) / SCALE), 0, 255).astype(np.uint8)
out.write_text(json.dumps({"what": "annual mean sea surface temperature, C = value * scale + low", "source": "NOAA OISST v2.1, 2022-2024", "w": W, "h": H, "scale": SCALE, "low": LOW, "t": base64.b64encode(b.tobytes()).decode()}))
print(f"{out}: {mean.min():.1f} to {mean.max():.1f} C, mean over the sea {np.nansum(np.where(n > 0, mean, 0) * np.cos(np.radians(89.25 - 1.5 * np.arange(H)))[:, None]) / (np.cos(np.radians(89.25 - 1.5 * np.arange(H)))[:, None] * (n > 0)).sum():.1f} C, {out.stat().st_size // 1024} KB")
