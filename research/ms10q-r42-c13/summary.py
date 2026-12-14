"""Check both owners against fresh C13 process logs, without their scorers."""
from compare import *

OWNER="817a032ae037895a2455183b1dc7fa4b282c65ad"
PACKAGE="e7698f61f36d2cb086850ac03c6a0d35ebb330e7"


def bag(rows):
    return Counter(map(digest,rows))


def check():
    need(freeze(OWNER)["freeze"]==PIN,"revision")
    root=Path(os.environ["BUILD_ROOT"])
    raw=[(root/f"job{i}{j}.json").read_bytes() for i in "01" for j in "12"]
    need(len(set(raw))==1,"nondeterministic")
    out=json.loads(raw[0])
    owner=json.loads(blob(OWNER,C+"summary.json"))
    need(owner["candidate"]==out["trial"],"C23 trial")
    package=json.loads(blob(PACKAGE,T+"evidence.json"))
    replay=(root/"jobpeer.json").read_bytes()
    need(sha(replay)==package["sha256"],"C17 replay")
    peer=json.loads(replay)["cases"]
    for row in peer:
        for link in row["links"]:
            need(link.pop("independent") is True,"C25")
    need(peer==out["cases"],"peer mismatch")
    old=baseline()
    archive(old)
    events,stages=[],[]
    for a,b in zip(old,peer,strict=True):
        r=b["result"]
        s=r["stats"]
        need(all(r[k]==a["result"][k] for k in ("plan","index","seed","tick","scope")),"plan")
        stages.append(dict(stage=s["stage"],reason=r.get("reason"),nodes=s.get("nodes"),
                           leaves=s.get("leaves"),sampled=s.get("samples",0),
                           exported="sha256" in r,passed=r["status"]=="pass"))
        for p,q in zip(a["links"],b["links"],strict=True):
            need(p["edge"]==q["edge"] and q["verified"],"identity")
            if admit(q["kind"]):
                need(math.isfinite(q["margin"]) and q["margin"]>0,"margin")
            else:
                need(s["stage"]=="contacts" and r["status"]=="rejected","gate")
            event=dict(previous=p["kind"],current=q["kind"],proof=q["proof"])
            if admit(p["kind"]):
                event["sameWitness"]=q["witness"]==p["witness"]
            events.append(event)
    for k in ("Unknown","Overlap"):
        rows=list(map(json.loads,blob(OWNER,C+"former"+k+".jsonl").splitlines()))
        need(bag(rows)==bag(e for e in events if e["previous"]==k.lower()),"C23 proofs")
    need(bag(stages)==bag(package["stages"]) and bag(events)==bag(package["links"]),"C17 evidence")
    counts=dict(transitions=Counter(e["previous"]+"_"+e["current"] for e in events),
                reasons=Counter(e["proof"]["reason"] for e in events),
                depth=max(e["proof"]["depth"] for e in events),
                cells=sum(e["proof"]["nodes"] for e in events),
                changed=sum(e.get("sameWitness") is False for e in events),
                stages=Counter(s["stage"] for s in stages),
                stops=Counter(s["reason"] for s in stages if s["reason"]),
                exported=sum(s["exported"] for s in stages),passed=sum(s["passed"] for s in stages))
    need(counts==package["summary"],"package statistics")
    for x,y in zip(("transitions","stops","exported","passed"),("transitions","refusals","exported","accepted")):
        need(counts[x]==owner[y],"owner statistics")
    return dict(**counts,plans=len(peer),links=len(events),runs=len(raw),journal=sha(raw[0]),
                C23=out["trial"],C17=sha(replay),qualification="pass" if counts["passed"]==6
                and counts["transitions"]["overlap_overlap"]==100 and not counts["changed"] else "fail")


if __name__=="__main__":
    print(json.dumps(check(),sort_keys=True,indent=2))
