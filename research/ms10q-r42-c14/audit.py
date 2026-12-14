"""Offline digest join. No job identity or ordering leaves this module."""
from collections import Counter
import json
import math
from pathlib import Path
import subprocess
import types

ROOT=Path(__file__).resolve().parents[2]
C14="038a9127075f4d88b2ace4b7b542bfa8fdcfc439"
C17="ce4845e9ea51091c9e4cb648bb21a2040123d681"


def read(rev,path):
    return subprocess.check_output(["git","show",rev+":"+path],cwd=ROOT,
                                   stderr=subprocess.DEVNULL)


def module(rev,path):
    m=types.ModuleType("frozen")
    m.__file__=str(ROOT/path)
    exec(compile(read(rev,path),path,"exec"),m.__dict__)
    return m


old=module(C14,"research/ms10q-r41-c14/compare.py")
digest,need,sha=old.digest,old.need,old.sha


def archive():
    a,b,s=[json.loads(read(C17,"research/ms10q-r41-c17/"+k+".json"))
           for k in ("control","candidate","summary")]
    report=old.registered(a,b)
    saved=json.loads(read(C14,"research/ms10q-r41-c14/results.json"))
    need(all(saved[k]==v for k,v in json.loads(json.dumps(report)).items()),"archive")
    need(s==dict(candidate=b["counts"],control=a["counts"],exports=0,gained=8,
                 lost=0,passed=0,changedWitness=0),"C17 summary")
    return a,b


def candidate(panel):
    # Reuse R4.1 structural checks while keeping exact R4.2 labels for the join.
    normalized=json.loads(json.dumps(panel,allow_nan=False))
    labels=Counter()
    lookup={}
    for case in normalized["cases"]:
        h=case["result"]["plan"]
        for e in case["links"]:
            kind=e["kind"]
            labels[kind]+=1
            lookup[h,e["edge"]]=kind
            if kind=="tangent":
                e["kind"]="unknown"
            need(e.get("independent") is True and e.get("verified") is True,"missing verification")
            proof=e["proof"]
            need(type(proof) is dict,"proof")
            sha(proof["sha256"])
            for name,limit in (("depth",48),("nodes",16384)):
                need(type(proof[name]) is int and 0<=proof[name]<=limit,"proof budget")
            allowed={"overlap":{"scan","extra","cell"},"gap":{"supports","cover"},
                     "tangent":{"exact"},"unknown":{"budget","depth","collapse"}}
            need(kind in allowed and proof["reason"] in allowed[kind],"proof reason")
            margin=e["margin"]
            if kind=="overlap":
                need(type(margin) in (float,int) and math.isfinite(margin) and margin>0,"margin")
            else:
                need(margin is None,"spurious margin")
    need(dict(labels)==panel.get("counts",dict(labels)),"class totals")
    normalized["counts"]=dict(Counter(e["kind"] for c in normalized["cases"] for e in c["links"]))
    rows=old.index(normalized)
    for h,(r,edges) in rows.items():
        for k,e in edges.items():
            e["kind"]=lookup[h,k]
    return rows


def compare(r4,r41,r42):
    a,b,c=old.index(r4),old.index(r41),candidate(r42)
    need(a.keys()==b.keys()==c.keys(),"jobs")
    groups={k:Counter(overlap=0,gap=0,tangent=0,unknown=0,changed=0,lost=0)
            for k in ("original","added","unresolved")}
    stages=Counter()
    totals=Counter()
    for h in a:
        x,p=a[h]
        y,q=b[h]
        z,r=c[h]
        need(p.keys()==q.keys()==r.keys(),"edges")
        for key in ("scope","seed","tick","index"):
            need(digest(x[key])==digest(y[key])==digest(z[key]),"trial")
        for key in ("parts","primitives","step","span","planSha256"):
            need(digest(x["stats"][key])==digest(y["stats"][key])==digest(z["stats"][key]),"field")
        for k in p:
            left,mid,last=p[k],q[k],r[k]
            if left["kind"]=="overlap":
                need(left==mid,"previous witness")
                group="original"
            else:
                need(left["kind"]=="unknown" and mid["kind"] in ("overlap","unknown"),"cohort")
                group="added" if mid["kind"]=="overlap" else "unresolved"
            g=groups[group]
            g[last["kind"]]+=1
            if mid["kind"]=="overlap":
                g["lost"]+=last["kind"]!="overlap"
                g["changed"]+=last["kind"]=="overlap" and last["witness"]!=mid["witness"]
        stage=z["stats"]["stage"]
        stages[stage]+=1
        pos=old.STAGES.index(stage)
        need(pos<=old.STAGES.index("contacts") or all(e["kind"]=="overlap" for e in r.values()),
             "unproved progress")
        for s in ("contacts","tree","extract","attribution","exported"):
            totals[s]+=pos>=old.STAGES.index(s)
        totals["passed"]+=z["status"]=="pass"
        totals["lost_pass"]+=y["status"]=="pass" and z["status"]!="pass"
        totals["lost_export"]+=y["status"]!="rejected" and z["status"]=="rejected"
    return dict(groups=groups,stages=stages,counts=totals,binding=digest([a,b,c]))


if __name__=="__main__":
    archive()
    print("C17 control pair matched")
