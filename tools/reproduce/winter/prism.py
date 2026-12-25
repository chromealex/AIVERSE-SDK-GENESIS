"""Rebuild the USGS PRISM3 validation sample from its original netCDF-3 archive."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import zipfile


def reduce_sample(file):
    p = json.loads(Path(__file__).with_name("protocol-prism.json").read_text())
    if hashlib.sha256(file.read_bytes()).hexdigest()!=p["archive"]:
        raise ValueError("archive digest")
    with zipfile.ZipFile(file) as z:
        nc = z.read(p["member"])
    if hashlib.sha256(nc).hexdigest()!=p["sha256"]:
        raise ValueError("member digest")
    # These three fixed offsets are from the pinned CDF-1 header.
    lat = struct.unpack_from(">90f",nc,716)
    lon = struct.unpack_from(">180f",nc,1076)
    anomaly = struct.unpack_from(">16200f",nc,1796)
    out = ["lon_e,lat_n,cell,anomaly_k"]
    for i,value in enumerate(anomaly):
        if -2<=value<=50:
            x,y = lon[i%180],lat[i//180]
            cell = 16*int(8*(1+math.sin(math.radians(y))))+int(((x+180)%360)/22.5)
            out.append(f"{x:g},{y:g},{cell},{value:.9g}")
    return "\n".join(out)+"\n"


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("archive",type=Path)
    args = p.parse_args()
    try:
        print(reduce_sample(args.archive),end="")
    except (OSError,ValueError,zipfile.BadZipFile):
        p.error("Expected the original PRISM3_MASST_anomaly_nc.zip")
