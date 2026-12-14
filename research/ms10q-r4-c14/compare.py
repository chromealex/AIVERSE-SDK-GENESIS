"""Offline R4 comparison against an immutable R2 archive. No geometry imports."""
import argparse
from collections import Counter
import gzip
import hashlib
import itertools
import json
from pathlib import Path
import re
import subprocess

BASE = "8558f9816f8e20aeef382d0cc75a3305467a0c5e"
ROOT = Path(__file__).resolve().parents[2]
T = 10**14
PAIRS = list(itertools.combinations(range(14),2))
SCOPES = {"reference":14, "midpoint":91}
GATES = {"preflight","legacy","smooth","geometry","materials","skin","cap",
         "boundary","s11","joint"}


def need(ok,msg):
    if not ok:
        raise ValueError(msg)


def show(path,rev=BASE):
    return subprocess.check_output(["git","show",rev+":"+path],cwd=ROOT,stderr=subprocess.DEVNULL)


def unique(items):
    result=dict(items)
    need(len(result)==len(items),"duplicate field")
    return result


def rows(raw):
    return [json.loads(line,object_pairs_hook=unique) for line in raw.splitlines()]


def integer(x):
    need(type(x) is int,"integer")
    return x


def sha(x):
    need(type(x) is str and re.fullmatch("[a-f0-9]{64}",x),"digest")
    return x


def identity(mode,scope,seed,index):
    need(integer(mode) in (0,1) and scope in SCOPES and integer(seed) in (42,43)
         and 0<=integer(index)<SCOPES[scope],"invalid identity")
    return mode,scope,seed,index


def plans():
    data=gzip.decompress(show("research/ms10q-r2-c17/audit.jsonl.gz"))
    need(data==gzip.decompress(show("research/ms10q-relative-c17/audit.jsonl.gz")),"E2 drift")
    result={}
    seen=set()
    counts=Counter()
    for r in rows(data):
        s,p,t=(integer(r[k]) for k in ("seed","pair","t14"))
        need((s,p,t) not in seen and s in (42,43) and 0<=p<91 and 0<=t<=T,"grid")
        seen.add((s,p,t))
        counts[s,r["original"]]+=1
        need(not r["error"] and r["D"]>0 and
             r["h"]>=r["limit"]==max(2e-5,2e-5*r["D"]),"thickness")
        if t in (0,T//2,T):
            k=("midpoint",s,p) if t==T//2 else ("reference",s,PAIRS[p][t//T])
            need(result.setdefault(k,sha(r["sha256"]))==r["sha256"],"endpoint")
    need(len(result)==210 and len(seen)==12046 and
         counts=={(s,a):n for s in (42,43) for a,n in ((True,5455),(False,568))}
         and all((s,p,t) in seen for s in (42,43) for p in range(91)
                 for t in (0,T//2,T)),"grid coverage")
    return result


def keyed(records,fn):
    result={}
    for r in records:
        k=fn(r)
        need(k not in result,"duplicate observation")
        result[k]=r
    return result


def baseline():
    grid=plans()
    def mids(name):
        return keyed(rows(show("research/ms10q-"+name+"-c17/mid.jsonl")),
            lambda r:identity(r["mode"],"midpoint",r["seed"],r["pair"]))
    origin=mids("relative")
    logs=mids("r2")
    need(origin.keys()==logs.keys() and len(origin)==364,"midpoints")
    out={}
    for mode in (0,1):
        for scope in SCOPES:
            ref=scope=="reference"
            if ref:
                logs.update(keyed(rows(show(f"research/ms10q-r2-c17/references-{mode}.jsonl")),
                    lambda r:identity(mode,scope,r["seed"],r["case"])))
            raw=show(f"research/ms10q-sections-c17/{scope}-{mode}.jsonl")
            for r in rows(raw):
                k=identity(mode,scope,r["seed"],r["index"])
                need(scope==r["scope"] and k not in out,"scope")
                src=logs[k]
                need(r["upstream"]==src["status"],"export status")
                record=dict(plan=grid[k[1:]],slots=0,group="extra",checks={},export=False)
                if src["status"]=="rejected":
                    need(r["reason"]==src["reason"] and "sha256" not in r,"archive refusal")
                    record["reason"]=r["reason"]
                else:
                    need(sha(r["sha256"])==src["sha256"] and r["boundary"]=="pass","artifact")
                    need(sha(r["mapping"])==src.get("audit",r["mapping"]),"map")
                    need(ref or r["plan"]==grid[k[1:]],"midpoint plan")
                    checks={"preflight":"pass","boundary":r["boundary"]}
                    for g in ("legacy","smooth","materials","geometry"):
                        name="detail" if g=="legacy" else g
                        value=src["issues"].get(name,src.get(name)) if ref else src["checks"][name]
                        need(r[g]==value,"archived gate")
                        checks[g]=value
                    if ref:
                        need(r["combined"]==src["issues"].get("joint",src.get("joint")),"joint")
                        checks.update(joint=r["combined"],cap="pass" if src["triangles"]<=src["limit"] else "cap")
                    record.update(export=True,plan=sha(r["plan"]),sha256=r["sha256"],
                                  mapping=r["mapping"],checks=checks,slots=integer(r["slots"]))
                    if not ref:
                        record["group"]="old" if origin[k]["status"]=="exported" else "new"
                out[k]=record
    need(len(logs)==len(out)==420 and all(out[(0,)+k]==out[(1,)+k] for k in grid),"archive modes")
    for mode in (0,1):
        mode_rows=[r for k,r in out.items() if k[0]==mode]
        need(sum(r["export"] for r in mode_rows)==25 and
             sum(r["checks"].get("joint")=="pass" for r in mode_rows)==2,"archive pass count")
        for group,n in (("old",15),("new",21)):
            need(sum(r["slots"] for r in mode_rows if r["group"]==group)==n,"cohort")
    return out


def clean_reason(x):
    need(type(x) is str and x.strip() and x!="pass","reason")
    # Keep only a non-reversible grouping label in the report.
    return hashlib.sha256(x.encode()).hexdigest()[:16]


def ingest_c17(records,old):
    # C17 945800ad. Never infer section outcomes from a whole-object result.
    from schedule import assigned
    fixed=assigned(old,plans())
    result=[]
    for src in records:
        r=dict(src)
        k=identity(r["mode"],r["scope"],r["seed"],r["index"])
        need(r["tick"]==(None if k[1]=="reference" else T//2),"wrong epoch")
        stage=r["stats"]["stage"]
        need(r["stats"].get("planSha256",r["plan"])==r["plan"],"plan changed")
        r["stage"]=stage
        r["slots"]=len(fixed[k[1:]])
        if r["status"]!="rejected":
            need(r["status"] in ("pass","failed") and stage=="exported","export stage")
            gates=r["checks"]
            need(set(gates)=={"legacy","s11","geometry","materials","smooth","joint","boundary"}
                 and all(type(v) is str and v.strip() for v in gates.values()),"gate roster")
            need((set(gates.values())=={"pass"})==(r["status"]=="pass"),"inconsistent status")
            r["status"]="exported"
            # _start completed. The unchanged joint gate includes cap and skin.
            r["checks"]=dict(gates,preflight="pass")
            if gates["joint"]=="pass":
                r["checks"].update(cap="pass",skin="pass")
        result.append(r)
    return result


def evaluate(old,records):
    current=keyed(records,lambda r:identity(r["mode"],r["scope"],r["seed"],r["index"]))
    need(current.keys()<=old.keys(),"extra observation")
    stats={}
    drift=0
    for k,b in old.items():
        mode,scope,seed,i=k
        c=stats.setdefault(f"{scope}-{mode}",Counter())
        c["required"]+=1
        c["R2_export"]+=b["export"]
        full=b["checks"].get("joint")=="pass"
        c["R2_full"]+=full
        cat=b["group"]
        count=b["slots"]
        c[cat+"_required"]+=count
        if k not in current:
            c["unknown"]+=1
            c[cat+"_unknown"]+=count
            c["prior_full_unknown"]+=full
            continue
        r=current[k]
        other=current.get((1-mode,scope,seed,i))
        if mode==0 and other is not None:
            drift+=dict(other,mode=0)!=r
        need(r["status"] in ("rejected","exported"),"status")
        if sha(r["plan"])!=b["plan"]:
            c["plan_mismatch"]+=1
            c[cat+"_unknown"]+=count
            c["prior_full_unknown"]+=full
            continue
        if r["status"]=="rejected":
            need(not set(r)&{"checks","mapping","sha256","planes"},"mixed status")
            reason=clean_reason(r["reason"])
            need(type(r["stage"]) is str and r["stage"].strip(),"stage")
            stage=r["stage"] if r["stage"] in (
                "preflight","field","contacts","tree","extract","attribution","weld","surface",
                "uv","rig","materials","covers","glb") else "other"
            c["rejected"]+=1
            c["stage_"+stage]+=1
            c["lost_export"]+=b["export"]
            c["lost_full"]+=full
            c[cat+"_no_export"]+=count
            if not b["export"]:
                c["changed_refusal"]+=reason!=clean_reason(b["reason"])
            continue
        need(r["status"]=="exported","status")
        sha(r["sha256"])
        sha(r["mapping"])
        c["export"]+=1
        c["new_export"]+=not b["export"]
        checks=r["checks"]
        need(isinstance(checks,dict) and set(checks)<=GATES,"gates")
        for g in GATES:
            if g not in checks or checks[g] in (None,"unknown"):
                c["unknown_"+g]+=1
                continue
            if checks[g]!="pass":
                now=clean_reason(checks[g])
                c["error_"+g]+=1
                previous=b["checks"].get(g)
                if previous=="pass":
                    c["new_error_"+g]+=1
                elif previous:
                    c["changed_error_"+g]+=clean_reason(previous)!=now
            elif g in b["checks"] and b["checks"][g]!="pass":
                c["fixed_"+g]+=1
        n=integer(r["slots"])
        need(n>=0 and n==count,"slot drift")
        planes=r.get("planes",["unknown"]*n)
        need(type(planes) is list and len(planes)==n,"planes")
        for outcome in planes:
            need(outcome in ("measured","failed","unknown"),"plane decision")
            c[cat+"_"+outcome]+=1
        passed=all(checks.get(g)=="pass" for g in GATES) and all(v=="measured" for v in planes)
        c["full"]+=passed
        c["lost_full"]+=full and (any(v not in (None,"pass","unknown") for v in checks.values()) or "failed" in planes)
        c["prior_full_unknown"]+=full and not passed and not any(v not in (None,"pass","unknown") for v in checks.values()) and "failed" not in planes
    return dict(panels=stats,mode_drift=drift,complete=not drift and
                all(c["full"]==c["required"] for c in stats.values()))


def main():
    parser=argparse.ArgumentParser()
    group=parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--baseline",action="store_true")
    group.add_argument("--candidate",type=Path)
    parser.add_argument("--freeze")
    parser.add_argument("--c17",action="store_true")
    args=parser.parse_args()
    if args.candidate:
        need(args.freeze=="35cca8e9a265993a49dbd00c06dfd8561cc1a9f1","freeze SHA")
        need(show("research/ms10q-r4-c23/FREEZE.md",args.freeze).strip(),"freeze")
    old=baseline()
    if args.candidate:
        from schedule import assigned
        fixed=assigned(old,plans())
        for k,r in old.items():
            r["slots"]=len(fixed[k[1:]])
    records=[] if args.baseline else rows(args.candidate.read_bytes())
    if args.c17:
        records=ingest_c17(records,old)
    result=evaluate(old,records)
    print(json.dumps(result,sort_keys=True,indent=2))
    return int(not args.baseline and not result["complete"])


if __name__=="__main__":
    try:
        raise SystemExit(main())
    except (ValueError,TypeError,KeyError,AttributeError,OSError,subprocess.SubprocessError):
        print("Invalid input or missing provenance")
        raise SystemExit(2)
