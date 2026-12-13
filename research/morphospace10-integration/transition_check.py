"""Audit every sampled vector and exact native ECS return without persistent model state."""
import csv
import hashlib
from itertools import combinations
import json
from pathlib import Path
import subprocess
import sys

import morphospace as m
from morphospace import traits, transitions


def require(ok):
    if not ok:
        raise ValueError("transition contract")


def check(out):
    base = Path(m.__file__).parent
    require(traits.SCHEMA == json.loads((base/"schema.json").read_bytes()))
    refs = {f.stem:m.read(f) for f in sorted((base/"references").glob("*.json"))}
    require(len(refs)==14 and len({traits.canonical(v) for v in refs.values()})==14)
    writer = csv.writer(out,lineterminator="\n")
    writer.writerow(["left","right","events","samples","sha256"])
    total = 0
    for (a,x),(b,y) in combinations(refs.items(),2):
        ts = transitions.samples(x,y)
        ev = transitions.events(x,y)
        require(sorted(set(ts))==ts and {0,.25,.5,.75,1}<=set(ts))
        for t in ev:
            require(t in ts and (t==0 or any(z<t for z in ts)) and
                    (t==1 or any(z>t for z in ts)))
        payload = bytearray()
        for t in ts:
            v = transitions.interpolate(x,y,t)
            if t==0 or t==1:
                require(v==(y if t else x))
            payload.extend(('{"seed":42,"vector":'+traits.canonical(v)+'}\n').encode())
        expected=payload.splitlines()
        for mode in (0,1):
            raw = subprocess.check_output([m._binary(mode)],input=payload,timeout=60)
            lines = raw.splitlines()
            require(len(lines)==len(ts))
            for line,request in zip(lines,expected):
                r=json.loads(line)
                require(r["schema"]==traits.VERSION and r["snapshot"]==json.loads(request) and
                        r["sha256"]==hashlib.sha256(request).hexdigest())
        total+=len(ts)
        writer.writerow([a,b,len(ev),len(ts),hashlib.sha256(payload).hexdigest()])
    print("ECS windows",total,"pairs",91,flush=True)


if __name__=="__main__":
    with Path(sys.argv[1]).open("w") as out:
        check(out)
