"""Paired midpoint accounting. R2 is always a separate control."""
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
import gzip
import json
from pathlib import Path
import os
import adapter
from morphospace import events, q1, relative
from schedule import pairs


def check(job):
    row,(a,b),expected,original=job
    seed=row["seed"]
    t=events.TICKS//2
    entry=relative.prepare(a,b,seed).at_tick(t)
    plan=entry["plan"]
    assert entry==relative.prepare(b,a,seed).at_tick(t)
    assert q1.digest(plan)==expected
    slots=adapter.frozen.schedule(plan)
    counts=Counter(cases=1,scheduled=len(slots))
    try:
        raw,audit=q1.export_active(entry["vector"],seed,plan,slots=entry["slots"])
    except ValueError:
        counts["export refusal"]+=1
        return original,counts
    assert sha256(raw).hexdigest()==audit["sha256"]
    assert expected==audit["planSha256"]==q1.digest(plan)
    counts["exports"]+=1
    counts["archive match"]+=int(row["sha256"]==audit["sha256"])
    signature=q1.digest(audit)
    report=adapter.inspect(raw,plan,audit)
    assert q1.digest(audit)==signature and q1.digest(plan)==expected
    counts["S1.1 pass"]+=int(report["accepted"])
    counts["unmeasured"]+=len(slots)-len(report["planes"])
    for probe in report["planes"]:
        counts["checked"]+=1
        counts[probe.get("error","pass")]+=1
    return original,counts


if __name__=="__main__":
    src=Path("research/ms10q-r2-c17")
    rows=list(map(json.loads,(src/"mid.jsonl").read_text().splitlines()))
    first=Path("research/ms10q-relative-c17/mid.jsonl")
    orig={(r["seed"],r["pair"]) for r in map(json.loads,first.read_text().splitlines())
          if r["mode"]==0 and r["status"]=="exported"}
    with gzip.open(src/"audit.jsonl.gz") as f:
        audit=list(map(json.loads,f))
    assert len({(r["seed"],r["pair"],r["t14"]) for r in audit})==len(audit)==12046
    grid=list(pairs())
    mid={(r["seed"],r["pair"]):r["sha256"] for r in audit if r["t14"]==events.TICKS//2}
    assert len(mid)==182 and len(rows)==364
    assert len({(r["seed"],r["pair"],r["mode"]) for r in rows})==364
    selected=[r for r in rows if r["mode"]==0]
    assert len(selected)==182 and all(dict(r,mode=1) in rows for r in selected)
    jobs=[(r,grid[r["pair"]],mid[r["seed"],r["pair"]],(r["seed"],r["pair"]) in orig)
          for r in selected if r["status"]=="exported"]
    assert len(jobs)==13 and sum(r["status"]=="rejected" for r in selected)==169
    totals={True:Counter(),False:Counter()}
    with ProcessPoolExecutor(2) as pool:
        for i,(group,counts) in enumerate(pool.map(check,jobs),1):
            totals[group].update(counts)
            print("processed",i,flush=True)
    stats=dict(original=totals[True],additional=totals[False])
    print(json.dumps(stats,sort_keys=True))
    (Path(os.environ["RUN"])/"totals.json").write_text(json.dumps(stats,sort_keys=True,indent=2)+"\n")
    assert [totals[g]["scheduled"] for g in (True,False)]==[15,21]
    assert all(v["scheduled"]==v["checked"] for v in totals.values())
