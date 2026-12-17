"""Reduce the original NOAA SYNTRACE multi-core SST zip with the S17 protocol."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import statistics
import zipfile


def reduce(file):
    plan = json.loads(Path(__file__).with_name("protocol-data.json").read_text())
    if hashlib.sha256(file.read_bytes()).hexdigest()!=plan["sha256"]:
        raise ValueError("unexpected archive")
    rows = ["site,lon_e,lat_n,cell,status,bin,samples,sst_c"]
    with zipfile.ZipFile(file) as z:
        names = sorted(k for k in z.namelist() if k.endswith(".txt"))
        if len(names)!=59:
            raise ValueError("record count")
        for name in names:
            members = z.read(name).decode("latin-1").splitlines()
            def coord(label):
                line = next(r for r in members if r.startswith("# "+label+":"))
                return float(re.search(r"\(([^)]+)\)",line)[1])
            lat,lon = coord("Latitude"),coord("Longitude")
            cell = 16*int(8*(1+math.sin(math.radians(lat))))+int(((lon+180)%360)/22.5)
            data = [r for r in members if r.strip() and not r.startswith("#")]
            header = [k.strip().lower() for k in data[0].split("\t")]
            age,sst = (next((i for i,k in enumerate(header) if k.startswith(prefix)),None)
                       for prefix in ("calyrbp","sst-"))
            prefix = f"{Path(name).stem},{lon},{lat},{cell}"
            bins = [[] for _ in range(10)]
            if age is None:
                cause = "no_calendar"
            elif sst is None:
                cause = "no_sst"
            else:
                for line in data[1:]:
                    vals = line.split("\t")
                    if not vals[age].strip() or not vals[sst].strip():
                        continue
                    year,val = float(vals[age]),float(vals[sst])
                    if 0<=year<=20000 and val!=-999:
                        if not math.isfinite(val):
                            raise ValueError("nonfinite temperature")
                        bins[min(9,int(year//2000))].append(val)
                cause = "no_base" if not bins[0] else "no_pair" if not any(bins[1:]) else ""
            if cause:
                rows.append(f"{prefix},{cause},,,")
            else:
                for k,values in enumerate(bins):
                    if values:
                        rows.append(f"{prefix},used,{k},{len(values)},{statistics.mean(values):.9f}")
    return "\n".join(rows)+"\n"


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path)
    try:
        print(reduce(parser.parse_args().archive),end="")
    except (OSError,ValueError,zipfile.BadZipFile):
        parser.error("Expected the original SYNTRACE sea-surface temperature archive")
