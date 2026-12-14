"""Short archive gate. The live gate also recomputes geometric certificates."""
from collections import Counter
import json
from pathlib import Path
from audit import archive,read,digest,need,C14
from peer import OWNER,PREFIX


def verify(report):
    archive()
    summary=json.loads(read(OWNER,PREFIX+"summary.json"))
    pub=json.loads(read("e7698f61f36d2cb086850ac03c6a0d35ebb330e7",
                        "research/ms10q-r42-c17/evidence.json"))
    need(pub["sha256"]==report["C17"] and report["C23"]==[
        summary["reference"],summary["candidate"]],"journal binding")
    need(report["conditions"]==json.loads(read(C14,"research/ms10q-r41-c14/results.json"))[
        "conditions"],"conditions")
    records=[]
    for group in ("formerOverlap","formerUnknown"):
        records.extend(map(json.loads,read(OWNER,PREFIX+group+".jsonl").splitlines()))
    need(len(records)==109 and Counter(map(digest,records))==Counter(map(digest,pub["links"])),
         "certificates")
    cohorts=dict(original=Counter(),added=Counter(),unresolved=Counter())
    for item in records:
        reason=item["proof"]["reason"]
        if item["previous"]=="unknown":
            k="unresolved"
        else:
            need(item["sameWitness"] is True,"lost positive")
            k={"scan":"original","extra":"added"}[reason]
        cohorts[k][item["current"]]+=1
    for name,c in cohorts.items():
        need(c==Counter(report["groups"][name]),"class drift")
    need(Counter(r["stage"] for r in pub["stages"])==report["stages"],"stages")
    need(summary["refusals"]==report["refusals"] and
         summary["exported"]==report["counts"]["exported"] and
         summary["accepted"]==report["counts"]["passed"],"admission")
    need([r for r in pub["stages"] if r["nodes"] is not None]==report["grid"],"tree")
    for key in ("cells","depth"):
        need(report[key]==pub["summary"][key],"budget")
    need(report["proofs"]==pub["summary"]["reasons"],"proof totals")


if __name__=="__main__":
    verify(json.loads(Path(__file__).with_name("results.json").read_bytes()))
    print("C17 and C23 archives matched")
