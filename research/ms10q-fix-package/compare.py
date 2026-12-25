"""Account for every native case, including pre-export refusals."""
from collections import Counter
import json
from pathlib import Path
import sys
from pins import require
from quick import category

def rows(path):
    data=list(map(json.loads,path.read_text().splitlines()))
    index={(r["case"],r["seed"]):r for r in data}
    require(len(data)==28 and set(index)=={(i,s) for i in range(14) for s in (42,43)},"coverage")
    return index


def main():
    root=Path(sys.argv[1])
    before=rows(Path("research/ms10q-package/references-c6133e43.jsonl"))
    a=rows(root/"q1-references-0.jsonl")
    b=rows(root/"q1-references-1.jsonl")
    require(a==b,"cross-mode drift")
    require((root/"q1-control-0.jsonl").read_bytes()==(root/"q1-control-1.jsonl").read_bytes(),"control")
    replay=json.loads((root/"morphospace-replay.json").read_text())
    require(replay["cases"]==14 and replay["modes"]==[0,0,1,1],"replay scope")
    reported=Counter((r[1],r[2],r[3],tuple(r[5])) for r in replay["outputs"])
    emitted=Counter((s,r["bytes"],r["sha256"],tuple(r["images"])) for (_,s),r in a.items() if "sha256" in r)
    require(reported==emitted,"independent replay drift")
    accepted={i for i in range(14) if all(a[i,s]["status"]=="pass" for s in (42,43))}
    prior={i for i in range(14) if all(before[i,s]["status"]=="pass" for s in (42,43))}
    report=dict(calls=56,modesAgree=True,qualifiedBothSeeds=len(accepted),gained=len(accepted-prior),
                lost=len(prior-accepted),replayComplete=replay["ok"],seeds={})
    for s in (42,43):
        first=Counter()
        for i in range(14):
            r=a[i,s]
            require((r["parts"],r["limit"])==(before[i,s]["parts"],before[i,s]["limit"]),"input drift")
            if r["status"]=="pass":
                first["pass"]+=1
            else:
                first[category(r.get("reason") or r["issues"].get("joint","other gate"))]+=1
        report["seeds"][s]=dict(first=first,exported=sum("sha256" in a[i,s] for i in range(14)),
            sameBaselineBytes=sum(before[i,s].get("sha256")==a[i,s].get("sha256")
                                  for i in prior if "sha256" in a[i,s]))
    print(json.dumps(report,indent=2,sort_keys=True))


if __name__=="__main__":
    main()
