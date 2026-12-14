"""Audit one primary seed per declared point, each from two native snapshots."""
from pathlib import Path
from itertools import combinations
import os,json,sys
import multiprocessing as mp
import morphospace as m
from morphospace import transitions
from gates import check,CAPS

FILES=sorted((Path(m.__file__).parent/"references").glob("*.json"))
V=[m.read(p) for p in FILES]


def jobs():
    for index,(a,b) in enumerate(combinations(range(len(V)),2)):
        for t in transitions.samples(V[a],V[b]):
            yield index,a,b,t


def audit(job):
    index,a,b,t=job
    vector=transitions.interpolate(V[a],V[b],t)
    cap=CAPS[FILES[a].stem]+CAPS[FILES[b].stem]
    left=m.snapshot(vector,42,0)
    right=m.snapshot(vector,42,1)
    if left!=right:
        raise ValueError("native mismatch")
    # Python generation is downstream of the immutable snapshot. Repeat
    # every produced GLB in mode 1. A refusal has no output bytes to replay.
    row=check(vector,42,0,cap)
    if "sha256" in row:
        second=check(vector,42,1,cap)
        if row!=second:
            raise ValueError("mode mismatch")
    return dict(pair=index,t=t,**row)


if __name__=="__main__":
    with mp.get_context("spawn").Pool(int(os.environ.get("MORPH_JOBS","5"))) as pool:
        with Path(sys.argv[1]).open("w") as out:
            for n,row in enumerate(pool.imap(audit,jobs()),1):
                out.write(json.dumps(row,sort_keys=True,separators=(",",":"))+"\n")
                if n%50==0:
                    out.flush()
    if n!=5455:
        raise ValueError("schedule")
    print("sampled",n)
