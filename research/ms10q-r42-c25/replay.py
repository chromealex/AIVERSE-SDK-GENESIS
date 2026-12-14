"""Frozen six-probe parent audit. No mesh generation, exports, or asset output."""
from collections import Counter
import gzip
from itertools import combinations
import json
from pathlib import Path
import morphospace as m
from morphospace import events,relative
from morphospace.q1 import digest
from morphospace.r4 import contacts,field,union
import sys
from proof import verify,need


def cases():
    refs=[m.read(p) for p in sorted(Path(m.__file__).parent.joinpath("references").glob("*.json"))]
    pairs=list(combinations(range(len(refs)),2))
    folder=Path("research/ms10q-r2-c17")
    with gzip.open(folder/"audit.jsonl.gz") as f:
        grid={(r["seed"],r["pair"],r["t14"]):r["sha256"] for r in map(json.loads,f)}
    modes={(r["seed"],r["pair"],r["mode"]):r for r in map(json.loads,(folder/"mid.jsonl").read_text().splitlines())}
    need(len(grid)==12046 and len(modes)==364 and len(refs)==14,"grid")
    t=events.TICKS//2
    for seed in (42,43):
        for i in range(2):
            plan=m.plan(refs[i],seed)
            need(digest(plan)==grid[seed,pairs.index((i,i+1)),0],"endpoint")
            yield plan
        k=next(i for i in range(91) if modes[seed,i,0].get("sha256"))
        need(modes[seed,k,0]["sha256"]==modes[seed,k,1]["sha256"],"modes")
        a,b=[refs[i] for i in pairs[k]]
        x=relative.prepare(a,b,seed).at_tick(t)
        need(x==relative.prepare(b,a,seed).at_tick(t),"reflection")
        need(digest(x["plan"])==grid[seed,k,t],"plan")
        yield x["plan"]


def run():
    root=Path(__file__).parent
    need(Path(m.__file__).parent==root/"morphospace","isolation")
    old=sys.argv[1]=="control"
    if not old:
        from transcript import check
        prev=json.loads(Path(sys.argv[1]).read_text())
        need((root/"FREEZE.md").is_file(),"freeze")
    counts=Counter()
    details=Counter()
    coverage=Counter()
    rows={}
    reports=[]
    for plan in cases():
        original=digest(plan)
        primitives=field.prepare(plan)
        edges=[(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
        c7=union.diagnose(plan,primitives)
        reports.append(c7)
        refused=False
        for owners,row in zip(edges,c7,strict=True):
            token=digest([original,owners])
            need(token not in rows and tuple(row["owners"])==owners,"identity")
            kind=row["kind"]
            counts[kind]+=1
            rows[token]=[kind,digest([row[k] for k in ("point","indices","values")])]
            if old:
                if kind=="overlap":
                    verify(primitives,owners,row,field.distance)
                continue
            before=prev["rows"][token]
            valid=True
            try:
                stats=check(primitives,owners,row)
            except ValueError as exc:
                counts["invalid "+str(exc)]+=1
                valid=False
                stats=Counter()
            coverage.update(stats)
            ok=valid and kind=="overlap"
            refused |= not ok
            if before[0]=="overlap":
                counts["retained" if ok else "lost"]+=1
                counts["changed"]+=before!=rows[token]
            else:
                counts["gained"]+=ok
                details[(kind,row["proof"]["reason"],valid,tuple(sorted(stats.items())))]+=1
        need(original==digest(plan),"plan drift")
        counts["plans"]+=1
        if not old:
            counts["plans_refused"]+=refused
    need(len(rows)==109 and counts["plans"]==6,"coverage")
    if old:
        need(counts["overlap"]==100 and counts["unknown"]==9,"R41")
        need(digest(reports)=="ddc93d53660c82a1d3d76eb5f97001b3d33788ad73ba6fc7a3674ff931ff7252","ledger")
        result=dict(rows=rows,ledger=digest(reports))
    else:
        need(rows.keys()==prev["rows"].keys() and sum(details.values())==9,"comparison")
        result=dict(control=prev["ledger"],ledger=digest(reports),counts=counts,coverage=coverage,
                    former=[dict(count=n,kind=k,reason=r,verified=v,stats=dict(s))
                            for (k,r,v,s),n in sorted(details.items())])
    print(json.dumps(result,sort_keys=True,indent=2))


if __name__=="__main__":
    run()
