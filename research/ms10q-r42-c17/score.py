"""Reconcile C17 native evidence against independently archived C23 rows."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from certificates import need

HERE=Path(__file__).resolve().parent
BASE=HERE.parent/"ms10q-r41-c17/candidate.json"


def owner():
    out=[]
    for group in ("formerUnknown","formerOverlap"):
        raw=subprocess.check_output(["git","show","817a032ae037895a2455183b1dc7fa4b282c65ad:research/ms10q-r42-c23/"+group+".jsonl"],cwd=HERE)
        out.extend(map(json.loads,raw.splitlines()))
    return out


def canonical(rows):
    return sorted(json.dumps(r,sort_keys=True,allow_nan=False) for r in rows)


def assess(old,new):
    need(len(new)==len(old)==6,"job count")
    ledger=[]
    records=[]
    for a,b in zip(old,new,strict=True):
        prior,row=a["result"],b["result"]
        need(all(prior[k]==row[k] for k in ("plan","index","seed","scope","tick")),"plan")
        need(row["plan"]==row["stats"]["planSha256"],"plan binding")
        for p,q in zip(a["links"],b["links"],strict=True):
            need(p["edge"]==q["edge"] and q["verified"] and q["independent"],"proof")
            r=dict(previous=p["kind"],current=q["kind"],proof=q["proof"])
            if q["kind"]=="overlap":
                need(q["margin"]>0,"nonpositive bound")
                if p["kind"]=="overlap":
                    r["sameWitness"]=q["witness"]==p["witness"]
            else:
                need(row["stats"]["stage"]=="contacts" and row["status"]=="rejected","admission")
            ledger.append(r)
        records.append(dict(stage=row["stats"]["stage"],reason=row.get("reason"),
                            leaves=row["stats"].get("leaves"),nodes=row["stats"].get("nodes"),
                            sampled=row["stats"].get("samples",0),exported="sha256" in row,
                            passed=row["status"]=="pass"))
    need(Counter(r["previous"] for r in ledger)=={"overlap":100,"unknown":9},"coverage")
    return ledger,records


def report(rows,records):
    need(canonical(rows)==canonical(owner()),"C23 certificate mismatch")
    return dict(transitions=Counter(r["previous"]+"_"+r["current"] for r in rows),
                changed=sum(r.get("sameWitness") is False for r in rows),
                depth=max(r["proof"]["depth"] for r in rows),
                cells=sum(r["proof"]["nodes"] for r in rows),
                reasons=Counter(r["proof"]["reason"] for r in rows),
                stages=Counter(r["stage"] for r in records),
                stops=Counter(r["reason"] for r in records if r["reason"]),
                exported=sum(r["exported"] for r in records),passed=sum(r["passed"] for r in records))


if __name__=="__main__":
    if len(sys.argv)==1:
        saved=json.loads((HERE/"evidence.json").read_text())
        result=report(saved["links"],saved["stages"])
        need(result==saved["summary"],"summary drift")
    else:
        folder=Path(sys.argv[1])
        files=[(folder/f"six-{mode}-{seed}.json").read_bytes() for mode in (0,1) for seed in (1,2)]
        need(len(set(files))==1,"replay drift")
        old=json.loads(BASE.read_bytes())["cases"]
        new=json.loads(files[0])["cases"]
        links,stages=assess(old,new)
        result=report(links,stages)
        snapshot=dict(links=list(map(json.loads,canonical(links))),stages=list(map(json.loads,canonical(stages))),
                      summary=result,sha256=hashlib.sha256(files[0]).hexdigest())
        (folder/"evidence.json").write_text(json.dumps(snapshot,sort_keys=True,indent=2)+"\n")
    print(json.dumps(result,sort_keys=True))
    if "--qualify" in sys.argv:
        sys.exit(int(result["passed"]!=6 or result["changed"]!=0 or result["transitions"]["overlap_overlap"]!=100))
