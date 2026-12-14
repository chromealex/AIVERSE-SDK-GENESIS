"""Use C17 actual job enumeration without loading any R4 geometry."""
import ast
import gzip
import json
import os
from compare import ROOT, T, show, need, baseline, evaluate, ingest_c17, plans
from schedule import assigned
from morphospace import events

REV="945800ad573bef43d9f0d39a76610192efeb2977"
os.chdir(ROOT)
path="research/ms10q-r4-c17/matrix.py"
tree=ast.parse(show(path,REV))
tree.body=[node for node in tree.body if isinstance(node,ast.FunctionDef) and node.name=="jobs"]
need(len(tree.body)==1,"missing producer")
exec(compile(tree,path,"exec"))

old=baseline()
grid=plans()
fixed=assigned(old,grid)
for k,r in old.items():
    r["slots"]=len(fixed[k[1:]])
records=[]
for scope in ("reference","midpoint","events","grid"):
    jobs_list=list(jobs(scope))
    need(len(jobs_list)==len(set(jobs_list))==dict(reference=56,midpoint=364,
         events=1756,grid=24092)[scope],"roster")
    for sc,i,seed,mode,tick,h in jobs_list:
        if scope in ("events","grid"):
            continue
        key=mode,sc,seed,i
        need(key in old and (sc=="reference" or tick==T//2 and h==old[key]["plan"]),"schedule")
        rec=dict(mode=mode,scope=sc,index=i,seed=seed,tick=tick,plan=old[key]["plan"])
        if sc=="reference":
            rec.update(status="rejected",reason="synthetic",stats=dict(stage="tree"))
        else:
            rec.update(status="pass",sha256="b"*64,mapping="c"*64,stats=dict(stage="exported"),
                       checks=dict.fromkeys(("legacy","s11","geometry","materials","smooth",
                                             "joint","boundary"),"pass"))
        records.append(rec)
result=evaluate(old,ingest_c17(records,old))
need(not result["complete"] and result["mode_drift"]==0,"synthetic control")
for mode in "01":
    a,b=(result["panels"][scope+"-"+mode] for scope in ("reference","midpoint"))
    need(a["lost_full"]==2 and a["lost_export"]==12 and a["rejected"]==28,"prior passes")
    need(b["new_export"]==169 and b["old_unknown"]==15 and b["new_unknown"]==21
         and b["extra_unknown"]==512,"unmeasured planes")
print("C17 schedules verified; synthetic losses and missing measurements retained")
