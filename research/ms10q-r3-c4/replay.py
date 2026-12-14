"""Frozen R2 journal. Offline paired checks, no native or renderer invocation."""
import gzip
import json
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
from pathlib import Path
from schedule import pairs
from morphospace import events, q1, relative
import morphospace_sections_s1 as old
import morphospace_sections_s11 as new
import morphospace_boundary as boundary


def check(job):
    row,(a,b),expected=job
    seed=row["seed"]
    t=events.TICKS//2
    entry=relative.prepare(a,b,seed).at_tick(t)
    plan=entry["plan"]
    assert entry==relative.prepare(b,a,seed).at_tick(t)
    assert q1.digest(plan)==expected
    slots=old.schedule(plan)
    assert slots==new.schedule(plan)
    result=Counter(slots=len(slots), multiple=bool(slots))
    try:
        raw,audit=q1.export_active(entry["vector"],seed,plan,slots=entry["slots"])
    except ValueError:
        result["export refusal"]+=1
        return result
    assert sha256(raw).hexdigest()==audit["sha256"]
    result["exports"]+=1
    result["archive match"]+=int(row["sha256"]==audit["sha256"])
    signature=q1.digest(audit)
    try:
        boundary.validate(raw,plan,audit)
        result["boundary pass"]+=1
    except ValueError:
        result["boundary refusal"]+=1
    decisions=[]
    for label,mod in (("S1",old),("S1.1",new)):
        try:
            report=mod.validate(raw,plan,audit)
        except ValueError as exc:
            decisions.append(str(exc))
            category=next((k for k in ("isolated plane contact","missing or open cut",
                "missing section","multiple cuts","coplanar edge","radius","length",
                "ambiguous first wall","obscured cut","ambiguous axis","ambiguous join")
                if str(exc).startswith(k)),"other refusal")
        else:
            assert report["version"]==label
            assert report["sections"]==sum(2*len(p["points"])-1 for p in plan["parts"])
            decisions.append("pass")
            category="pass"
        result[label+" "+category]+=1
        assert q1.digest(plan)==expected and q1.digest(audit)==signature
    result["changed outcome"]+=int((decisions[0]=="pass")!=(decisions[1]=="pass"))
    result["changed first result"]+=int(decisions[0]!=decisions[1])
    return result


if __name__=="__main__":
    src=Path("research/ms10q-r2-c17")
    rows=list(map(json.loads,(src/"mid.jsonl").read_text().splitlines()))
    with gzip.open(src/"audit.jsonl.gz") as f:
        audit=list(map(json.loads,f))
    assert len({(r["seed"],r["pair"],r["t14"]) for r in audit})==len(audit)==12046
    grid=list(pairs())
    mid={(r["seed"],r["pair"]):r["sha256"] for r in audit if r["t14"]==events.TICKS//2}
    assert len(mid)==182 and len(rows)==364
    assert len({(r["seed"],r["pair"],r["mode"]) for r in rows})==364
    selected=[r for r in rows if r["mode"]==0]
    assert len(selected)==182 and all(dict(r,mode=1) in rows for r in selected)
    jobs=[(r,grid[r["pair"]],mid[r["seed"],r["pair"]]) for r in selected if r["status"]=="exported"]
    assert len(jobs)==13 and sum(r["status"]=="rejected" for r in selected)==169
    totals=Counter(archive_refusals_per_mode=169)
    with ProcessPoolExecutor(2) as pool:
        for i,counts in enumerate(pool.map(check,jobs),1):
            totals.update(counts)
            print("processed",i,flush=True)
    print(json.dumps(totals,sort_keys=True))
    assert totals["exports"]+totals["export refusal"]==13
