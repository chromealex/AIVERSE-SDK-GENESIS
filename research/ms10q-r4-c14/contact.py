"""Mandatory C7 contact gate only. No extraction, export or selection."""
import json
from collections import Counter
import platform
from pathlib import Path
import morphospace as m
from morphospace import covers,q1,r4
from morphospace.r4 import field,union
import morphospace_sections_s11 as sections
from compare import need,baseline,plans
from schedule import inputs,read_vectors

need(Path(r4.__file__).resolve().is_relative_to(Path.cwd()),"incorrect overlay")
old=baseline()
grid=plans()
vectors=read_vectors()
cpu=platform.machine()
need((cpu,platform.python_version_tuple()[:2]) in
     (("arm64",("3","11")),("x86_64",("3","12"))),"runtime")
results={}
for key,h in grid.items():
    record=old[(0,)+key]
    if (record["plan"]!=h)!=(cpu=="x86_64"):
        continue
    v,p,slots=inputs(key,vectors)
    if q1.digest(p)!=record["plan"]:
        outcome="unpaired"
        n=record["slots"]
    else:
        n=len(sections.schedule(p))
        if record["export"]:
            need(record["slots"]==n,"slot mismatch")
        start=q1.digest([v,p,slots])
        outcome="other"
        try:
            r4._start(p,slots,{})
            covers.resolve(v,p)
            primitives=field.prepare(p)
            r4.config(primitives)
            union.checked(p,primitives)
        except ValueError as exc:
            if str(exc) in ("contact unknown","contact gap"):
                outcome=str(exc)
        else:
            outcome="gate passed"
        need(start==q1.digest([v,p,slots]),"mutated input")
    results[key]=(outcome,n)

counts={}
for mode in (0,1):
    for scope in ("reference","midpoint"):
        c=Counter()
        for key,(outcome,n) in results.items():
            if key[0]!=scope:
                continue
            r=old[(mode,)+key]
            c["required"]+=1
            c[outcome]+=1
            c["E2_only"]+=not r["export"]
            if outcome not in ("gate passed","unpaired"):
                c["known_export_loss"]+=r["export"]
                c["known_full_loss"]+=r["checks"].get("joint")=="pass"
                c[r["group"]+"_planes_blocked"]+=n
                c["blocked_"+outcome+"_prior_export"]+=r["export"]
            else:
                c[r["group"]+"_planes_pending"]+=n
                c["pending_prior_export"]+=r["export"]
        counts[scope+str(mode)]=dict(c)
print(json.dumps(dict(binding=q1.digest(sorted(results.items())),panels=counts),sort_keys=True))
