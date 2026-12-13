"""Inputs only, before mesh creation. Compare the projected plans to the frozen package."""
import csv
from itertools import combinations
from pathlib import Path
import math
import sys
import morphospace as m
from morphospace import covers,transitions
from morphospace.q1 import digest, require


def boundaries():
    for length,width in ((.1,.04),(2.,.04),(.1,4.)):
        threshold=max(.00002,.00002*max(length,width))
        for value in (math.nextafter(threshold,0.),threshold,math.nextafter(threshold,math.inf)):
            p=dict(id="p",parent=None,points=[[0,0,0],[0,length,0]],
                   radii=[[width/2,width/2],[width/2,value/2]])
            try:
                D=m.preflight(dict(parts=[p]))
            except ValueError as exc:
                require(value<threshold and "part=p station=1" in str(exc),"wrong refusal")
            else:
                require(value>=threshold and D==max(length,width),"threshold")


def project(plan):
    return [{k:p[k] for k in ("id","parent","points","radii","up","color") if k in p}
            for p in plan["parts"]]


def main():
    import frozen
    boundaries()
    refs=[m.read(p) for p in sorted(Path("morphospace/references").glob("*.json"))]
    require(len(refs)==14,"count")
    w=csv.writer(sys.stdout,lineterminator="\n")
    w.writerow(["case","seed","t","parts","geometry_sha256","admission"])
    def check(i,seed,t,v):
        body=m.plan(v,seed)
        geom=project(body)
        require(geom==project(frozen.plan(v,seed)),"geometry drift")
        require(set(covers.resolve(v,body))=={p["id"] for p in geom},"coverage")
        try:
            m.preflight(body)
            status="pass"
        except ValueError as exc:
            status=str(exc)
        w.writerow([i,seed,t,len(geom),digest(geom),status])
    for seed in (42,43):
        for i,v in enumerate(refs):
            check("ref"+str(i),seed,"",v)
    for i,(a,b) in enumerate(combinations(refs,2)):
        for t in transitions.samples(a,b):
            check("pair"+str(i),42,t,transitions.interpolate(a,b,t))


if __name__=="__main__":
    main()
