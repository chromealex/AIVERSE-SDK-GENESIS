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
import control_contacts as old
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
    need(Path("FREEZE.md").is_file(),"candidate not frozen")
    counts=Counter()
    records=[]
    per_plan=[]
    peer_rows=[]
    for plan in cases():
        original=digest(plan)
        primitives=field.prepare(plan)
        edges=[(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
        c7=union.diagnose(plan,primitives)
        need(len(c7)==len(edges),"missing evidence")
        R4=old.prepare(primitives,field.distance)
        R41=contacts.prepare(primitives,field.distance)
        per_plan.append(digest(c7))
        peer_rows.append(c7)
        unresolved=False
        for owners,peer in zip(edges,c7,strict=True):
            baseline=R4(owners)
            candidate=R41(owners)
            need(tuple(peer["owners"])==owners,"pair ordering")
            need(all(peer[k]==candidate[k] for k in ("kind","point","indices","values")),"C7 disagreement")
            for key,record in (("old",baseline),("new",candidate)):
                counts[key+"_"+record["kind"]]+=1
                try:
                    verify(primitives,owners,record,field.distance)
                except ValueError:
                    counts[key+"_unverified"]+=1
            prev=baseline["kind"]=="overlap"
            now=candidate["kind"]=="overlap"
            unresolved |= not now
            counts["lost"]+=prev and not now
            counts["gained"]+=now and not prev
            counts["changed_witness"]+=prev and any(baseline[k]!=candidate[k]
                                                    for k in ("point","indices","values"))
            counts["retained"]+=prev and now
            counts["edges"]+=1
            records.append([original,owners,baseline,candidate,peer])
        report=[]
        try:
            union.checked(plan,primitives,report=report)
        except ValueError as exc:
            need(str(exc) in ("contact gap","contact unknown"),"unexpected refusal")
            counts["plan_"+str(exc).split()[-1]]+=1
            counts["plan_refused"]+=1
        else:
            need(not unresolved,"false admission")
            counts["plan_admitted"]+=1
        need(tuple(report)==tuple(c7) and digest(plan)==original,"report or plan drift")
        counts["plans"]+=1
    need(counts["plans"]==6 and counts["edges"]==109 and counts["old_overlap"]==92
         and counts["old_unknown"]==17,"control drift")
    for group in ("old","new"):
        for suffix in ("gap","unknown","overlap","unverified"):
            counts[group+"_"+suffix]+=0
    # Compare complete evidence locally without publishing the contact roster.
    print(json.dumps(dict(counts=counts,replay=digest(records),batch=digest(sorted(per_plan)),peer=digest(peer_rows)),indent=2,sort_keys=True))


if __name__=="__main__":
    run()
