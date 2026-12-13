"""Additional independent controls and measurements. Requires the pinned C6 object."""
import json
import os
import sys
import tempfile
import time
from pathlib import Path
from statistics import median
from collections import Counter

import baseline
from kernel import read, simulate, OLD, save, model
from interfaces import C6
from extension import fixed


def c6_probe():
    # Use the pinned C6 module without monkeypatching it or creating any program.
    root=os.environ.get("BUILD_ROOT")
    if not root or not Path(root).is_dir():
        raise ValueError("set BUILD_ROOT to an existing external build directory")
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        for name in ("bridge.py","mapping.py"):
            code=baseline.git("show",C6+":research/open-evolution/"+name)
            (Path(tmp)/name).write_text(code)
        sys.path.insert(0,tmp)
        try:
            from bridge import Source, Allocation, annotate
            trace=json.loads((baseline.HERE/"diagnostics.json").read_text())
            empty=Allocation(0,0,())
            assert annotate({},empty,{})=={}
            for r in trace:
                assert r["retained"] is None and r["program"] is None
                assert r["representation"] is None and r["status"]=="diagnostic"
                assert all(0<=idx<2 for idx in r["region_ids"])
                # A deliberately malformed proposal is never committed, even
                # with a synthetic slot. No C5 state is translated into code.
                bad=Source(r["source_id"],r["origin"],False,"",())
                for allocation in (empty,Allocation(0,0,("denied",))):
                    try:
                        annotate({},allocation,{"denied":bad})
                    except ValueError:
                        continue
                    raise AssertionError("C6 accepted a diagnostic")
            print("C6 empty join OK, denied",2*len(trace))
        finally:
            sys.path.pop(0)


def controls():
    previous=read(OLD/"sensitivity.csv")
    misses=[r for r in previous if r["within"]=="0"]
    assert len(previous)==36 and len(misses)==1 and misses[0]["seed"]=="5"
    check=read(baseline.HERE/"comparisons.csv")
    for row in previous:
        if row["n1"]==row["n2"]:
            continue
        selected=[x for x in check if x["seed"]==row["seed"] and x["n0"]==row["n1"]
                  and x["n"]==row["n2"] and x["end"]=="64" and x["order"]=="RD"]
        assert len(selected)==1 and abs(float(row["max_delta"])-float(selected[0]["max_bound"]))<1e-10
    for case in ("A","B","linearA","linearB","resetA","resetB"):
        assert len([r for r in read(baseline.HERE/"memory_budget.csv") if r["case"]==case])==9
    budgets=[]
    for group,n in (("grid",49),("memory",144),("disturbance",117),("long",8)):
        rows=read(baseline.HERE/(group+"_budget.csv"))
        assert len(rows)==n
        budgets.extend(rows)
    assert sum(r["reference"]!="" for r in budgets)==27
    assert all(float(r[k])<=1e-10 for k in ("mass","energy","stock","regional") for r in budgets)
    assert all(abs(float(r["net_to_first"]))<=float(r["gross"])+1e-10 for r in budgets)
    assert all(float(r["input"])>=2*float(r["formed"])-1e-8 for r in budgets)
    env=read(baseline.HERE/"contexts.csv")
    assert Counter(r["status"] for r in env)==dict(unknown=61,absent=2,phase_missing=9,present=9)
    assert [tuple(x[k] for k in old) for old,x in zip(read(OLD/"environments.csv"),env)]==[
        tuple(r.values()) for r in read(OLD/"environments.csv")]
    # Verify both asymmetric steady states with the actual homogeneous step.
    for sign in (-1,0,1):
        eq=fixed(sign)
        s,d=eq["S"],eq["D"]
        x=model.start("uniform",42)
        row=[1-s]+[(s+d)/4]*2+[(s-d)/4]*2
        x.cells=[row[:] for _ in range(16)]
        x.formed=x.heat=s
        x.work=2*s
        model.Dynamics(x).advance(x)
        assert max(abs(u-v) for r in x.cells for u,v in zip(row,r)) < 1e-12
    # Compare exact old pulse runs throughout the original horizon.
    for name in ("pulseA","pulseB","constant","uniform"):
        s=model.start(name,42)
        dynamics=model.Dynamics(s)
        for t,rows,totals,_,_ in simulate(name,42,flat=True,end=64):
            if t:
                for _ in range(8):
                    dynamics.advance(s)
            assert max(abs(u-v) for r,w in zip(rows,s.cells) for u,v in zip(r,w))<1e-10
            assert abs(totals[1]-s.heat)<1e-10
    print("paired grids, 318 budgets, 81 contexts, steady states and pulse replays OK")


def cost(write):
    rows=[]
    for n in (8,16,32,64):
        ms=[]
        for _ in range(3):
            start=time.perf_counter_ns()
            list(simulate("open",5,n=n,rate=32,end=2))
            ms.append((time.perf_counter_ns()-start)/1e6)
        rows.append(dict(n=n,steps=64,r1=ms[0],r2=ms[1],r3=ms[2],median_ms=median(ms)))
    if write:
        save("performance.csv",rows,True)
    else:
        for old,r in zip(read(baseline.HERE/"performance.csv"),rows,strict=True):
            assert int(old["n"])==r["n"] and int(old["steps"])==64
            assert median(float(old[k]) for k in ("r1","r2","r3"))==float(old["median_ms"])
            print("cells",r["n"],"new median ms",round(r["median_ms"],3))


if __name__=="__main__":
    controls()
    c6_probe()
    cost("--write" in sys.argv)
