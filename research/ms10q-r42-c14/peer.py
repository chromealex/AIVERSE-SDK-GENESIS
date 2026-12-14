"""Cross-check owner journals without writing per-trial records."""
from collections import Counter
import json
from audit import compare,digest,need,read,archive

OWNER="424d7ad9cebef058fd33f48be50c6960e3632c51"
PREFIX="research/ms10q-r42-c23/"


def owner(report,b,c):
    summary=json.loads(read(OWNER,PREFIX+"summary.json"))
    need(report["C23"]==[summary["reference"],summary["candidate"]],"owner log hashes")
    need(report["refusals"]==summary["refusals"],"refusals")
    need(report["counts"]["exported"]==summary["exported"] and
         report["counts"]["passed"]==summary["accepted"],"gates")
    previous={(r["result"]["plan"],e["edge"]):e for r in b["cases"] for e in r["links"]}
    changes=Counter()
    evidence=Counter()
    for r in c["cases"]:
        for e in r["links"]:
            prior=previous[r["result"]["plan"],e["edge"]]
            changes[prior["kind"]+"_"+e["kind"]]+=1
            item=dict(previous=prior["kind"],current=e["kind"],proof=e["proof"])
            if prior["kind"]==e["kind"]=="overlap":
                item["sameWitness"]=prior["witness"]==e["witness"]
            evidence[digest(item)]+=1
    need(changes==summary["transitions"],"cohorts")
    published=Counter()
    for label,kind,n in (("formerUnknown","unknown",9),("formerOverlap","overlap",100)):
        rows=read(OWNER,PREFIX+label+".jsonl").splitlines()
        need(len(rows)==n,"owner coverage")
        for raw in rows:
            item=json.loads(raw)
            need(item["previous"]==kind,"owner group")
            published[digest(item)]+=1
    need(evidence==published,"owner certificates")


    import hashlib
    rev="e7698f61f36d2cb086850ac03c6a0d35ebb330e7"
    package=json.loads(read(rev,"research/ms10q-r42-c17/evidence.json"))
    need(Counter(digest(e) for e in package["links"])==evidence,"package certificates")
    records=[]
    for job in c["cases"]:
        r=job["result"]
        s=r["stats"]
        records.append(dict(stage=s["stage"],reason=r.get("reason"),
                            leaves=s.get("leaves"),nodes=s.get("nodes"),
                            sampled=s.get("samples",0),exported="sha256" in r,passed=r["status"]=="pass"))
    need(Counter(map(digest,records))==Counter(map(digest,package["stages"])),"package stages")
    report["grid"]=[r for r in records if r["nodes"] is not None]
    proof=[e["proof"] for row in c["cases"] for e in row["links"]]
    report["cells"]=sum(p["nodes"] for p in proof)
    report["depth"]=max(p["depth"] for p in proof)
    changed=sum(g["changed"] for g in report["groups"].values())
    need(package["summary"]==dict(transitions=changes,changed=changed,cells=report["cells"],
         depth=report["depth"],exported=report["counts"]["exported"],passed=report["counts"]["passed"],
         stops=report["refusals"],reasons=report["proofs"],stages=report["stages"]),"package totals")
    raw=dict(cases=[dict(result=r["result"],links=r["links"]) for r in c["cases"]])
    data=(json.dumps(raw,sort_keys=True,allow_nan=False)+"\n").encode()
    report["C17"]=hashlib.sha256(data).hexdigest()
    need(report["C17"]==package["sha256"],"native journal")
