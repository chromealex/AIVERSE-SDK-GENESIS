import csv
import hashlib
import json
from pathlib import Path
import sys
import morphospace as m

HERE=Path(__file__).resolve().parent


def need(ok):
    if not ok:
        raise ValueError("invalid evidence")


def verify():
    sources=json.loads((HERE/"owners.json").read_bytes())
    for name,item in sources.items():
        need(hashlib.sha256(Path(name).read_bytes()).hexdigest()==item["sha256"])
    refs=list(csv.DictReader((HERE/"results/refs.csv").open()))
    need(len(refs)==len({r["reference"] for r in refs})==14)
    for r in refs:
        k=r["reference"]
        v=m.read(Path("morphospace/references")/(k+".json"))
        blob=(HERE/"results/glb"/(k+".glb")).read_bytes()
        need(len(blob)==int(r["bytes"]) and hashlib.sha256(blob).hexdigest()==r["sha256"])
        if "--export" in sys.argv:
            for mode in (0,1):
                need(m.generate(v,42,mode)==blob)
    grid=list(csv.DictReader((HERE/"results/grid.csv").open()))
    need(len(grid)==len({(r["left"],r["right"]) for r in grid})==91)
    print("verified",len(sources),"owner files, 14 GLBs, 91 pair addresses")


if __name__=="__main__":
    verify()
