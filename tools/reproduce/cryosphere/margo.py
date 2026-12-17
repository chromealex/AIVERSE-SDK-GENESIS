"""NOAA/WDS MARGO S9. Extract all paired annual reconstructions by grid center."""
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import sys


def extract(path):
    info = json.loads(Path(__file__).with_name("protocol-glacial.json").read_text())
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=info["sha256"]:
        raise ValueError("unexpected NOAA input")
    out = io.StringIO()
    table = csv.writer(out,lineterminator="\n")
    table.writerow(("lon_e","lat_n","cell","modern_c","lgm_c"))
    centers = set()
    for line in csv.reader(io.StringIO(raw.decode("latin1")),delimiter="\t"):
        if not line or not line[0].strip() or line[0].startswith(("#","NGS-")):
            continue
        lon,lat,modern,lgm = [float(line[i]) for i in (0,1,2,5)]
        if len(line)!=29 or (lon,lat) in centers or not (0<=lon<360 and -90<lat<90):
            raise ValueError("unexpected MARGO grid")
        centers.add((lon,lat))
        if -99.99 in (modern,lgm):
            continue
        if not -5<=modern<=40 or not -5<=lgm<=40:
            raise ValueError("unexpected temperature")
        band = int(8*(1+math.sin(math.radians(lat))))
        cell = 16*band+int(((lon+180)%360)/22.5)
        table.writerow((lon,lat,cell,modern,lgm))
    if centers!={(2.5+5*i,87.5-5*j) for i in range(72) for j in range(35)}:
        raise ValueError("incomplete MARGO grid")
    return out.getvalue()


if __name__=="__main__":
    if len(sys.argv)!=2:
        raise SystemExit("Pass NOAA MARGO gridded Table S9")
    sys.stdout.write(extract(Path(sys.argv[1])))
