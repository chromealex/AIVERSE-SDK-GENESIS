"""Read-only pairing for C17 six.py and the isolated C14 producer."""
from collections import Counter
import hashlib
import json
import math
import re
import sys

STAGES="preflight covers field contacts tree extract attribution weld surface uv rig materials glb exported".split()


def need(cond,msg):
    if not cond:
        raise ValueError(msg)


def sha(s):
    need(type(s) is str and re.fullmatch("[a-f0-9]{64}",s),"digest")
    return s


def digest(obj):
    return hashlib.sha256(json.dumps(obj,sort_keys=True,separators=(",",":"),
                                     allow_nan=False).encode()).hexdigest()


EMPTY=digest([None,None,None])


def prove(pair,row,primitives,distance):
    need(len(pair)==2 and len(set(pair))==2,"owners")
    kind=row["kind"]
    need(kind in ("overlap","gap","unknown"),"class")
    raw=[row[k] for k in ("indices","point","values")]
    groups=[[p for p in primitives if p["owner"]==key] for key in pair]
    need(all(groups),"missing support")
    if kind=="overlap":
        ids,x,values=raw
        need(len(ids)==len(values)==2 and len(x)==3 and all(math.isfinite(z) for z in x),"point")
        for idx,key,v in zip(ids,pair,values,strict=True):
            need(type(idx) is int and 0<=idx<len(primitives),"index")
            p=primitives[idx]
            need(p["owner"]==key and math.isfinite(v) and v<0 and distance(p,x)==v,
                 "unproved overlap")
            need(all(a<z<b for a,z,b in zip(p["lo"],x,p["hi"],strict=True)),"open support")
    else:
        need(all(z is None for z in raw),"spurious witness")
        if kind=="gap":
            for a in groups[0]:
                for b in groups[1]:
                    need(any(a["hi"][i]<b["lo"][i] or b["hi"][i]<a["lo"][i]
                             for i in range(3)),"uncertified gap")
    return dict(edge=digest(pair),kind=kind,witness=digest(raw))


def index(panel):
    cases={}
    counts=Counter()
    for c in panel["cases"]:
        r=c["result"]
        h=sha(r["plan"])
        need(h not in cases and h==r["stats"]["planSha256"],"duplicate or substituted plan")
        edges={}
        for link in c["links"]:
            k=sha(link["edge"])
            need(k not in edges and link["kind"] in ("overlap","gap","unknown"),"edge")
            need((sha(link["witness"])!=EMPTY)==(link["kind"]=="overlap"),"witness")
            edges[k]=link
            counts[link["kind"]]+=1
        stats=r["stats"]
        need(stats["stage"] in STAGES,"stage")
        if r["status"]=="rejected":
            need(r.get("reason") and stats["stage"]!="exported" and
                 not set(r)&{"sha256","checks","mapping"},"mixed refusal")
        else:
            need(stats["stage"]=="exported" and sha(r["sha256"]) and sha(r["mapping"]),"export")
            checks=r["checks"]
            need(set(checks)>={"legacy","s11","geometry","boundary","smooth","materials","joint"}
                 and all(type(v) is str and v.strip() and v!="unknown" for v in checks.values()),
                 "partial gates")
            need(r["status"]==("pass" if set(checks.values())=={"pass"} else "failed"),"false pass")
        cases[h]=(r,edges)
    need(dict(counts)==panel["counts"],"class totals")
    return cases


def compare(old,new):
    a,b=index(old),index(new)
    need(a.keys()==b.keys(),"input set")
    transitions,totals,progress=Counter(),Counter(),Counter()
    observations=[]
    groups=Counter()
    for h in sorted(a):
        left,p=a[h]
        right,q=b[h]
        need(p.keys()==q.keys(),"edge set")
        for key in ("scope","seed","tick","index"):
            need(type(left[key]) is type(right[key]) and left[key]==right[key],"input drift")
        for key in ("parts","primitives","step","span","planSha256"):
            need(left["stats"][key]==right["stats"][key],"field conditions")
        details=Counter()
        for edge in sorted(p):
            x,y=p[edge],q[edge]
            t=x["kind"]+" -> "+y["kind"]
            transitions[t]+=1
            details[t]+=1
            if x["kind"]=="overlap":
                totals["lost"]+=y["kind"]!="overlap"
                totals["changed"]+=y["kind"]=="overlap" and x["witness"]!=y["witness"]
            if x["kind"]=="gap":
                need(y["kind"]=="gap","changed certified gap")
            totals["gained"]+=x["kind"]=="unknown" and y["kind"]=="overlap"
        stage=right["stats"]["stage"]
        where=STAGES.index(stage)
        need(where<=STAGES.index("contacts") or all(e["kind"]=="overlap" for e in q.values()),
             "contact bypass")
        totals["inputs"]+=1
        totals["lost_exports"]+=left["status"]!="rejected" and right["status"]=="rejected"
        totals["lost_pass"]+=left["status"]=="pass" and right["status"]!="pass"
        totals["grid_entered"]+=where>=STAGES.index("tree")
        totals["grid_completed"]+=where>=STAGES.index("extract")
        totals["exported"]+=right["status"]!="rejected"
        totals["passed"]+=right["status"]=="pass"
        progress[left["stats"]["stage"]+" -> "+stage]+=1
        profile=(left["stats"]["stage"],stage,sum(details.values()),
                 details["unknown -> overlap"],sum(v["kind"]=="unknown" for v in q.values()),
                 sum(v["kind"]=="gap" for v in q.values()))
        groups[profile]+=1
        observations.append((h,sorted(p.items()),sorted(q.items()),left,right,details))
    profiles=[dict(start=a,end=b,links=n,gained=g,unknown=u,gaps=k,inputs=m)
              for (a,b,n,g,u,k),m in sorted(groups.items())]
    for stage in ("contacts","extract","attribution"):
        totals["reached_"+stage]=sum(STAGES.index(r["stats"]["stage"])>=STAGES.index(stage)
                                     for r,_ in b.values())
    return dict(profiles=profiles,counts=totals,transitions=transitions,stages=progress,
                before=old["counts"],after=new["counts"],binding=digest(observations))


def registered(old,new):
    need(digest(index(old))=="dea77f223d85942fc6e2282c29b81600b92da639f98aae0886228e6a23c98a7a",
         "C17 control drift")
    result=compare(old,new)
    need(result["counts"]["inputs"]==6 and old["counts"]=={"overlap":92,"unknown":17}
         and sum(new["counts"].values())==109 and
         all(r["result"]["status"]=="rejected" and r["result"]["stats"]["stage"]=="contacts"
             for r in old["cases"]),"control")
    return result


if __name__=="__main__":
    try:
        from pathlib import Path
        before,after=(json.loads(Path(p).read_bytes()) for p in sys.argv[1:])
        report=registered(before,after)
        print(json.dumps(report,indent=2,sort_keys=True))
        c=report["counts"]
        sys.exit(int(bool(c["lost"] or c["changed"] or c["passed"]!=6)))
    except (TypeError,KeyError,ValueError,OSError):
        sys.exit(2)
