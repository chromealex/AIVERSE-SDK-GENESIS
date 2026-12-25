"""Cross-mode stage one sample sweep. Only the external build directory is writable."""
import csv
import hashlib
from itertools import combinations
import json
import multiprocessing as mp
import os
from pathlib import Path
import sys
import time

import morphospace as m
from morphospace import transitions
from morphospace_geometry import validate

ROOT=Path(m.__file__).parent
REF={p.stem:m.read(p) for p in sorted((ROOT/"references").glob("*.json"))}
OUT=Path(os.environ["BUILD_ROOT"])/"sweep"
COLS="left right t stage bytes sha256 vertices triangles joints components bounds".split()


def jobs():
    if len(REF)!=14:
        raise ValueError("references")
    pairs=list(combinations(REF,2))
    for a,b in pairs:
        yield a,b,.5
    for a,b in pairs:
        for t in transitions.samples(REF[a],REF[b]):
            if t!=.5:
                yield a,b,t


def sample(job):
    a,b,t=job
    stage="vector"
    try:
        v=transitions.interpolate(REF[a],REF[b],t)
        stage="mode0"
        data=m.generate(v,42,0)
        stage="mode1"
        other=m.generate(v,42,1)
        stage="replay"
        if data!=other:
            raise ValueError("numeric mismatch")
        if t in (0,1):
            if data!=(OUT.parent/"references"/((b if t else a)+".glb")).read_bytes():
                raise ValueError("endpoint mismatch")
        stage="geometry"
        result=validate(data)
        return [a,b,t,"pass",len(data),hashlib.sha256(data).hexdigest(),
                *[result[k] for k in ("vertices","triangles","joints","components")],
                json.dumps(result["bounds"],separators=(",",":"))]
    except Exception as exc:
        msg=str(exc)
        if "/" in msg or "\\" in msg:
            msg=type(exc).__name__
        return [a,b,t,stage+":"+msg[:100]]+[""]*7


def main():
    OUT.mkdir(exist_ok=True)
    ref=OUT.parent/"references"
    ref.mkdir(exist_ok=True)
    for k,v in REF.items():
        data=m.generate(v,42,0)
        if data!=m.generate(v,42,1):
            raise ValueError("reference mismatch")
        (ref/(k+".glb")).write_bytes(data)
    sequence=list(jobs())
    workers=int(os.getenv("MORPH_JOBS","8"))
    done={}
    print(len(sequence),"samples",workers,"workers",flush=True)
    start=time.monotonic()
    with (OUT/"partial.csv").open("w") as file,mp.get_context("spawn").Pool(workers) as pool:
        out=csv.writer(file,lineterminator="\n")
        out.writerow(COLS)
        for row in pool.imap_unordered(sample,sequence,chunksize=1):
            done[tuple(row[:3])]=row
            out.writerow(row)
            file.flush()
            if len(done)%100==0 or row[3]!="pass":
                print(len(done),round(time.monotonic()-start),row[:4],flush=True)
    with (OUT/"all.csv").open("w") as f:
        out=csv.writer(f,lineterminator="\n")
        out.writerow(COLS)
        out.writerows(done[job] for job in sequence)
    return int(any(row[3]!="pass" for row in done.values()))


if __name__=="__main__":
    sys.exit(main())
