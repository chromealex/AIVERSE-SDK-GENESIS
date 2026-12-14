"""C16 R4 offline accounting. Only aggregate values leave this module."""
from collections import Counter, defaultdict
from math import isfinite
from statistics import median
import re

STAGES="preflight covers field tree extract attribution weld surface uv rig materials glb exported".split()
GATES="geometry smooth detail boundary materials joint".split()
COUNTS={"reference":14,"midpoint":91,"grid":6023}
COSTS="samples nodes leaves triangles bytes payload_peak_bytes python_peak_bytes rss_peak_bytes".split()
BUDGETS={"sample budget","node budget","leaf budget","triangle budget","budget","max_nodes","max_samples","max_leaves","max_triangles"}


def require(ok):
    if not ok:
        raise ValueError("invalid or conflicting observation")


def digest(x):
    require(isinstance(x,str) and re.fullmatch("[0-9a-f]{64}",x))
    return x


def ms(x):
    require(type(x) in (float,int) and isfinite(x) and x>=0)
    return x


def distribution(values):
    return {"n":len(values),"median":median(values),"max":max(values)} if values else None


def group_names():
    for scope in COUNTS:
        for seed in (42,43):
            for mode in (0,1):
                for direction in (("forward","reverse") if scope=="grid" else ("forward",)):
                    yield scope,seed,mode,direction


def summarize(rows):
    groups={g:{} for g in group_names()}
    plans={}
    for r in rows:
        scope,i,seed,mode=(r[k] for k in ("scope","index","seed","mode"))
        key=(scope,seed,mode,r.get("direction","forward"))
        require(key in groups and all(type(x) is int for x in (seed,mode,i)))
        require(0<=i<COUNTS[scope] and i not in groups[key])
        plan=digest(r["plan"])
        require(plans.setdefault((scope,seed,i),plan)==plan)
        groups[key][i]=r

    result={"technical_acceptance":None,"groups":[],"comparisons":[]}
    for key,entries in groups.items():
        scope,seed,mode,direction=key
        counts=Counter(exported=0,rejected=0,all_local=0,partial=0,gate_failed=0)
        reasons=Counter()
        gates=defaultdict(Counter)
        costs=defaultdict(list)
        times=defaultdict(list)
        qualified=[]
        for r in entries.values():
            stats=r.get("stats",{})
            stage=r.get("stage",stats.get("stage","unknown"))
            require(stage in STAGES+["unknown"] and stats.get("stage",stage)==stage)
            if "planSha256" in stats:
                require(stats["planSha256"]==r["plan"])
            status=r["status"]
            checks=r.get("gates",{})
            if status=="rejected":
                require(stage!="exported" and not checks and not r.get("sha256") and
                        isinstance(r["reason"],str) and r["reason"].strip() and "q1_ms" not in r)
                reason=r["reason"].strip()
                bucket=reason if reason in BUDGETS else "other"
                reasons[stage+"/"+bucket]+=1
                counts["rejected"]+=1
                outcome="rejected"
            else:
                require(status in ("exported","failed","pass") and stage in ("unknown","exported"))
                digest(r["sha256"])
                require(set(checks)<=set(GATES) and all(v in ("pass","fail") for v in checks.values()))
                counts["exported"]+=1
                for name in GATES:
                    gates[name][checks.get(name,"unknown")]+=1
                outcome=("gate_failed" if "fail" in checks.values() else
                         "all_local" if len(checks)==len(GATES) else "partial")
                require(status=="exported" or (status=="pass" and outcome=="all_local") or
                        (status=="failed" and outcome=="gate_failed"))
                counts[outcome]+=1
                if "q1_ms" in r:
                    require(r.get("warmed") is True and r.get("sequential") is True and
                            len(r["q1_ms"])==5 and "bytes" in r)
                    qualified.append(distribution([ms(v) for v in r["q1_ms"]]))
            if stats.get("failure") is not None:
                require(status=="rejected" and stats["failure"]["reason"]==r["reason"])
            if "elapsed_ns" in stats:
                times[outcome+"/instrumented"].append(ms(stats["elapsed_ns"])/1e6)
            for name in COSTS:
                if name in r or name in stats:
                    n=r.get(name,stats.get(name))
                    require(type(n) is int and n>=0 and stats.get(name,n)==n)
                    costs[outcome+"/"+name].append(n)
            for name,value in r.get("stage_ms",{}).items():
                require(name in STAGES)
                times[outcome+"/"+name].append(ms(value))
        result["groups"].append(dict(scope=scope,seed=seed,mode=mode,direction=direction,
            observed=len(entries),missing=COUNTS[scope]-len(entries),counts=dict(counts),
            refusals=dict(reasons),gates={k:dict(v) for k,v in gates.items()},
            costs={k:distribution(v) for k,v in costs.items()},
            stage_ms={k:distribution(v) for k,v in times.items()},
            timed_inputs=len(qualified),median_per_input_ms=distribution([v["median"] for v in qualified]),
            peak_ms=max((v["max"] for v in qualified),default=None)))
        for axis,other in (("mode",(scope,seed,1,direction)),("direction",(scope,seed,mode,"reverse"))):
            if key==other or other not in groups:
                continue
            right=groups[other]
            joined=entries.keys() & right.keys()
            both=[i for i in joined if entries[i].get("sha256") and right[i].get("sha256")]
            result["comparisons"].append(dict(scope=scope,seed=seed,mode=mode,direction=direction,
                axis=axis,paired=len(joined),unpaired=len(entries.keys() ^ right.keys()),
                outcome_changes=sum(any(entries[i].get(k)!=right[i].get(k)
                    for k in ("status","gates","reason")) for i in joined),
                both_emitted=len(both),hash_differences=sum(entries[i]["sha256"]!=right[i]["sha256"] for i in both)))
    return result

def from_git(package,freeze,journal):
    """Read an immutable C17 journal only after explicit C23 registration."""
    import subprocess
    import hashlib
    import json
    for sha in (package,freeze):
        require(re.fullmatch("[a-f0-9]{40}",sha))
    require(re.fullmatch(r"research/ms10q-r4-c17/[a-zA-Z0-9_-]+\.jsonl",journal))
    def blob(pin,path):
        return subprocess.check_output(["git","show",pin+":"+path],stderr=subprocess.DEVNULL)
    proof=blob(freeze,"research/ms10q-r4-c23/FREEZE.md")
    require(proof.strip())
    raw=blob(package,journal)
    result=summarize(json.loads(line) for line in raw.splitlines())
    result.update(package=package,freeze=freeze,journal_sha256=hashlib.sha256(raw).hexdigest())
    return result


if __name__=="__main__":
    import json
    import sys
    try:
        print(json.dumps(from_git(*sys.argv[1:]),sort_keys=True,allow_nan=False))
    except Exception:
        sys.exit("R4 journal unavailable or incompatible")
