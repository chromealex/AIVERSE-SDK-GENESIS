"""Numerical fixture, no real shapes or file outputs from generation."""
from math import dist
import json
import sys
from morphospace import r4
from morphospace.r4 import budget, tree, extract, refine


def run(case):
    cfg = r4.config([dict(lo=(-1.,)*3, hi=(1.,)*3, radius=1.)])
    assert all(cfg[k]==v for k,v in budget.LIMITS.items())
    assert cfg["depth"]==18 and cfg["samples_per_radius"]==4
    if case in budget.LIMITS and case!="max_triangles":
        cfg[case]=10
    cap=10 if case=="max_triangles" else 80000
    calls=0

    def field(point):
        nonlocal calls
        calls+=1
        return dist(point,(0.,0.,0.))-.91, "fixture"

    def decide(center,side,values):
        if abs(dist(center,(0.,0.,0.))-.91)>side*0.87:
            return "skip"
        return "split" if side>.25 else "leaf"

    if case=="support":
        decide=refine.prepare([dict(lo=(-1.,)*3, hi=(1.,)*3, radius=1.)],cfg)
    stats={}
    try:
        raw=budget.observe(cfg,cap,field,decide,tree.build,extract.extract,stats,lattice=r4.lattice)
    except ValueError:
        assert case!="success" and not stats["completed"]
        key=case[4:]
        assert stats["failure"]==dict(reason=case,attempted=11)
        assert stats[key]==10
    else:
        assert case in ("success","support") and stats["completed"] and stats["failure"] is None
        assert stats["triangles"]*3==len(raw["indices"])
        assert stats["nodes"]>stats["leaves"]>0
        assert stats["payload_peak_bytes"]==8*calls+16*stats["leaves"]+24*len(raw["positions"])+4*len(raw["indices"])
    assert calls==stats["samples"]
    assert all(stats[k]>0 for k in ("elapsed_ns","python_peak_bytes","rss_peak_bytes"))
    print(json.dumps(dict(case=case,**stats),sort_keys=True))


if __name__=="__main__":
    assert __debug__
    run(sys.argv[1])
