"""Only R2 plans with registered slots, all from the frozen C23 R4 overlay."""
from collections import Counter
import json
from pathlib import Path
import gzip
from schedule import pairs
from morphospace import relative,events,q1
import adapter

src=Path("research/ms10q-r2-c17")
with gzip.open(src/"audit.jsonl.gz") as f:
    audit={(r["seed"],r["pair"],r["t14"]):r["sha256"] for r in map(json.loads,f)}
assert len(audit)==12046
def emitted(src):
    return {(r["seed"],r["pair"]) for r in map(json.loads,(src/"mid.jsonl").read_text().splitlines())
            if r["mode"]==0 and r["status"]=="exported"}
original=emitted(Path("research/ms10q-relative-c17"))
rows=emitted(src)
assert len(rows)==13 and len(original)==7 and original<=rows
grid=list(pairs())
t=events.TICKS//2
totals={"original":Counter(),"additional":Counter()}
for seed,i in sorted(rows):
    a,b=grid[i]
    row=relative.prepare(a,b,seed).at_tick(t)
    assert row==relative.prepare(b,a,seed).at_tick(t)
    plan=row["plan"]
    assert q1.digest(plan)==audit[seed,i,t]
    n=len(adapter.frozen.schedule(plan))
    if not n:
        continue
    counters=totals["original" if (seed,i) in original else "additional"]
    counters.update(cases=1,scheduled=n)
    stats={}
    try:
        raw,meta,r=adapter.export_active(row["vector"],seed,plan,slots=row["slots"],stats=stats)
    except ValueError as exc:
        counters["blocked "+stats["stage"]]+=1
        counters["unmeasured"]+=n
        reason=next((x for x in ("node budget","leaf budget","sample budget","R4 sample budget",
                     "unresolved","gap","unknown","contact","empty or coincident dual vertices")
                     if x in str(exc)),"other")
        counters[reason]+=1
    else:
        counters["exported"]+=1
        counters["checked"]+=len(r["planes"])
        counters["unmeasured"]+=n-len(r["planes"])
        counters["accepted"]+=int(r["accepted"])
        for p in r["planes"]:
            counters[p.get("error","pass")]+=1
    print("stage",stats["stage"],flush=True)
print(json.dumps(totals,sort_keys=True))
assert [v["scheduled"] for v in totals.values()]==[15,21]
assert all(v["unmeasured"]+v["checked"]==v["scheduled"] for v in totals.values())
