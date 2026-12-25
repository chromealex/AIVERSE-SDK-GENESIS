"""Rebuild the ocean-only S12 sample from the two NOAA OI SST V2 files.

Only raw regeneration requires netCDF4. The archived table is sufficient
for the standard-library fit, held-out scores and C++ runs.
"""
import csv
import hashlib
import io
import math
from pathlib import Path
import sys

FILES = {"sst.ltm.1991-2020.nc": "16f54e4717a949a8e8ddd143cadfed308a1cc0ea4a2be43c522d899543932b34",
         "lsmask.nc": "7f5a9e7459a42c29ec5658e1458f71205034de1a01fc30f8225d5905a8fe2078"}
TEST = (1, 4, 7, 10, 13)


def sample(directory):
    from netCDF4 import Dataset
    values = []
    for name, digest in FILES.items():
        path = directory / name
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError("unexpected NOAA digest")
        with Dataset(path) as raw:
            if list(raw["lat"][:]) != [89.5-i for i in range(180)] or \
                    list(raw["lon"][:]) != [.5+i for i in range(360)]:
                raise ValueError("unexpected NOAA grid")
            values.append(raw["sst" if name.startswith("sst") else "mask"][:].filled(-999))
    sst, mask = values
    if mask[0,90,200] != 1 or mask[0,65,20] != 0:
        raise ValueError("check sea and land mask polarity")
    rows = [[] for _ in range(256)]
    for i in range(180):
        latitude = math.radians(89.5-i)
        band = int(8*(1+math.sin(latitude)))
        for j in range(360):
            if mask[0,i,j] != 1:
                continue
            months = [float(t) for t in sst[:,i,j]]
            if all(-5 <= t <= 40 for t in months):
                cell = 16*band + int(((j+.5+180) % 360)/22.5)
                rows[cell].append((math.fsum(months)/12, math.cos(latitude)))
    out = io.StringIO()
    table = csv.writer(out, lineterminator="\n")
    table.writerow(("cell", "split", "ocean_pixels", "sst_c"))
    for cell, row in enumerate(rows):
        if row:
            mean = math.fsum(t*w for t,w in row)/math.fsum(w for _,w in row)
            table.writerow((cell, "test" if cell//16 in TEST else "train", len(row), f"{mean:.8f}"))
    return out.getvalue()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Pass the directory containing both NOAA files")
    sys.stdout.write(sample(Path(sys.argv[1])))
