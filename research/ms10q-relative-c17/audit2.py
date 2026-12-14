"""Audit one native packet per sample, direction and mode. No asset I/O."""
import gzip
import json
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import sys
import morphospace as m
from morphospace import events as e, relative_snapshot as wire, relative, transitions, identity
from morphospace.q1 import require, digest
from schedule import pairs, compile_schedule


def slots(row):
    mapping=row["slots"]
    result={}
    for p in row["plan"]["parts"]:
        address=mapping[p["id"]]
        prefix,_,role=address.rpartition(":")[0].rpartition("/")
        parent=prefix or None
        require(address not in result and role==p["role"]
                and (parent is None or parent in result)
                and (p["parent"] is None if parent is None else mapping[p["parent"]]==parent),
                "lineage")
        result[address]=p
    require(len(result)==len(mapping)==len(set(mapping.values()))
            and set(mapping)=={p["id"] for p in result.values()},"hidden or omitted slot")
    return result


def measure(body):
    parts=body["parts"]
    xyz=list(zip(*(pt for p in parts for pt in p["points"])))
    D=max(max(max(c)-min(c) for c in xyz),max(2*max(r) for p in parts for r in p["radii"]))
    limit=max(2e-5,2e-5*D)
    minimum=min(2*min(r) for p in parts for r in p["radii"])
    try:
        require(m.preflight(body)==D,"span mismatch")
    except ValueError as exc:
        if not str(exc).startswith("thickness ") or minimum>=limit:
            raise
        return D,minimum,limit,str(exc)
    require(minimum>=limit,"missed failure")
    return D,minimum,limit,None


def deviation(a,b,c):
    peak=0
    for s in a.keys() & c.keys():
        for field in ("points","radii","color"):
            def values(x):
                f=x[s][field]
                return f if field=="color" else (v for item in f for v in item)
            peak=max(peak,max(abs(y-(x+z)/2) for x,y,z in
                              zip(values(a),values(b),values(c),strict=True)))
    return peak


def run(item):
    seed,n,(a,b)=item
    path=relative.prepare(a,b,seed)
    ts=list(map(e.tick,path.samples()))
    legacy=set(map(e.tick,transitions.samples(a,b)))
    ev=list(map(e.tick,path.events()))
    guards={x+y for x in ev for y in (-e.GUARD,0,e.GUARD)}
    left,right=[set(identity.resolve(v,seed,m.plan(v,seed)).values()) for v in (path.left,path.right)]
    births={s:e.birth(s.count(":")-1) for s in left ^ right}
    def stream(x,y,ks):
        packets=wire.batch(x,y,ks,seed,0)
        require(packets==wire.batch(x,y,ks,seed,1),"mode drift")
        first=packets[0]
        v=first["vector"]
        p=relative.prepare(v["a"],v["b"],first["seed"])
        for snap in packets:
            yield p.at_tick(snap["vector"]["t14"])
    rows={}
    cache={}
    f=stream(a,b,ts)
    r=stream(b,a,[e.TICKS-t for t in ts])
    from morphospace import event_snapshot as old
    base=old.samples(a,b,ts,seed,0)
    for t,x,y,z in zip(ts,f,r,base,strict=True):
        require(x["slots"]==z["slots"] and digest(x)==digest(y),"slots or byte reflection")
        require(x==y,"reflection")
        if t in (0,e.TICKS):
            require(x["plan"]==m.plan(b if t else a,seed),"endpoint drift")
        k=e.TICKS-t if path.reverse else t
        expected=(left & right)|{s for s,j in births.items() if (k<e.TICKS-j if s in left else k>=j)}
        parts=slots(x)
        require(parts.keys()==expected,"composition")
        body=x["plan"]
        D,h,limit,error=measure(body)
        rows[t]=dict(seed=seed,pair=n,t14=t,original=t in legacy,parts=len(parts),
                     old=digest(z["plan"]),D=D,h=h,limit=limit,error=error,sha256=digest(body))
        if t in guards:
            cache[t]=parts
    for t in ev:
        lo,hi=map(slots,path.limits(t))
        common=lo.keys() & hi.keys()
        require(common and all(lo[s]==hi[s] for s in common),"persistent limits")
        rows[t]["persistent"]=len(common)
        l,r=t-e.GUARD,t+e.GUARD
        require(lo.keys()==cache[l].keys() and hi.keys()==cache[r].keys(),"cohorts")
        require(cache[t].keys()==cache[r if not path.reverse else l].keys(),"tie")
        rows[t].update(deltaD=rows[r]["D"]-rows[l]["D"],
                       deltaN=rows[r]["parts"]-rows[l]["parts"],
                       residual=deviation(cache[l],cache[t],cache[r]))
    return list(rows.values())


def summary(rows):
    out=[]
    for seed in (42,43):
        data=[r for r in rows if r["seed"]==seed]
        changes=[r for r in data if "deltaD" in r]
        require(len(data)==len({(r["pair"],r["t14"]) for r in data})==6023
                and len(changes)==439,"coverage")
        rec=dict(seed=seed,events=len(changes),maxResidual=max(r["residual"] for r in changes))
        for name in ("deltaD","deltaN"):
            values=[r[name] for r in changes]
            rec[name]=[min(values),max(values)]
        for label,flag in (("original",True),("added",False)):
            group=[r for r in data if r["original"]==flag]
            require(len(group)==(5455 if flag else 568),"stratum")
            rec[label]=dict(count=len(group),failed=sum(bool(r["error"]) for r in group),
                            minMargin=min(r["h"]-r["limit"] for r in group))
        out.append(rec)
    return out


if __name__=="__main__":
    root=Path(sys.argv[1])
    require(__debug__ and [compile_schedule(s) for s in (42,43)]==
            json.loads(Path(__file__).with_name("SCHEDULE.json").read_text()),"schedule")
    jobs=[(s,i,p) for s in (42,43) for i,p in enumerate(pairs())]
    rows=[]
    with ProcessPoolExecutor(4) as pool, gzip.GzipFile(filename="",mode="wb",
            fileobj=(root/"audit.jsonl.gz").open("wb"),mtime=0) as out:
        for group in pool.map(run,jobs):
            rows.extend(group)
            for row in group:
                out.write((json.dumps(row,separators=(",",":"),allow_nan=False)+"\n").encode())
    with gzip.open("research/ms10q-events-package/audit.jsonl.gz") as f:
        for x,y in zip(rows,map(json.loads,f),strict=True):
            require(all(x[k]==y[k] for k in ("pair","seed","t14","original","parts")) and
                    x["old"]==y["sha256"],"E1 mismatch")
    report=summary(rows)
    print(json.dumps(report,indent=2))
    sys.exit(int(any(r[g]["failed"] for r in report for g in ("original","added"))))
