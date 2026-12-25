"""Identify the precise support of the sealed-void fix without changing any recorded sample."""
import csv
import hashlib
import itertools
from multiprocessing import get_context
import os
from pathlib import Path
import sys
import morphospace as m
from morphospace import mesh, transitions

REF={p.stem:m.read(p) for p in sorted((Path(m.__file__).parent/"references").glob("*.json"))}


def inspect(pair):
    a,b=pair
    x,y=REF[a],REF[b]
    changed=[]
    count=0
    digest=hashlib.sha256()
    actual=mesh._solid
    def track(field):
        n=len(field)
        actual(field)
        if len(field)!=n:
            changed.append((a,b,t,len(field)-n))
    mesh._solid=track
    try:
        for t in transitions.samples(x,y):
            v=transitions.interpolate(x,y,t)
            digest.update(('{"seed":42,"vector":'+m.traits.canonical(v)+'}\n').encode())
            plan=m.plan(v,42)
            mesh._raster(list(mesh._segments(plan)))
            count+=1
    finally:
        mesh._solid=actual
    return (a,b,count,digest.hexdigest()),changed


if __name__=="__main__":
    with get_context("spawn").Pool(int(os.getenv("MORPH_JOBS","4"))) as pool:
        for n,(row,changes) in enumerate(pool.imap(inspect,itertools.combinations(REF,2)),1):
            print(",".join(map(str,row)),len(changes),flush=True)
            for item in changes:
                print(*item,file=sys.stderr,flush=True)
