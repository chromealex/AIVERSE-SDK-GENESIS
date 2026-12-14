"""Synthetic observations only. No generator calls on stored inputs."""
import json
from time import perf_counter_ns
from morphospace import r4
from morphospace.r4 import tree, refine, budget
from report import summarize, GATES, require


def rejected(rows):
    try:
        summarize(rows)
    except ValueError:
        return
    raise AssertionError("invalid row accepted")


p=dict(lo=(-1.,)*3,hi=(1.,)*3,radius=1.)
cfg=r4.config([p])
sample=lambda xyz:(sum(x*x for x in xyz)**.5-1.,"unit")
decision=refine.prepare([p],cfg)
stats={}
value=r4.lattice(cfg,sample,stats)
start=perf_counter_ns()
leaves=budget.measure(lambda: tree.build(cfg,value,decision),stats)
meter=budget.Counter(cfg,100)
meter.charge("leaves",len(leaves))
meter.charge("samples",stats["samples"])
meter.charge("triangles",100)
try:
    meter.charge("triangles")
except ValueError as exc:
    require(str(exc)=="max_triangles")
else:
    raise AssertionError("budget")
probe=dict(scope="reference",index=0,mode=0,seed=42,plan="f"*64,status="rejected",
           reason="max_triangles",stage="extract",stats=meter.report())
require(summarize([probe])["groups"][0]["refusals"]=={"extract/max_triangles":1})
elapsed=(perf_counter_ns()-start)/1e6
require(leaves and stats["samples"]>0)
# Deliberately tiny synthetic cap to exercise a refusal, never used in R4.
limited={}
try:
    tree.build(cfg,r4.lattice(dict(cfg,max_samples=1),sample,limited),decision)
except ValueError as exc:
    require(str(exc)=="sample budget")
else:
    raise AssertionError("cap")
require(limited["samples"]==1)
a=dict(scope="reference",index=0,mode=0,seed=42,plan="a"*64,status="rejected",
       reason="sample budget",stats=dict(limited,stage="tree"))
b=dict(scope="reference",index=1,mode=0,seed=42,plan="b"*64,status="exported",
       gates=dict.fromkeys(GATES,"pass"),sha256="c"*64,bytes=100,
       stats=dict(stats,leaves=len(leaves),stage="exported"),stage_ms=dict(tree=elapsed),
       q1_ms=[1,2,3,4,5],sequential=True,warmed=True)
c=dict(b,index=2,plan="d"*64,gates={"joint":"fail"})
d=dict(b,index=3,plan="e"*64,gates={})
for r in (dict(a,index=14),dict(a,mode=True),dict(a,sha256="x"),
          dict(a,reason=""),dict(b,q1_ms=[1]),dict(b,sequential=False),
          dict(b,stage_ms={"tree":float("nan")}),dict(b,stage="tree"),
          dict(c,status="pass"),dict(d,status="pass"),dict(b,bytes=-1)):
    rejected([r])
rejected([a,a])
rejected([a,dict(a,mode=1,plan="c"*64)])
require(sum(g["missing"] for g in summarize([])["groups"])==2*(28+182+12046*2))
r=summarize([a,b,c,d,dict(b,mode=1,sha256="d"*64)])
g=r["groups"][0]
require(g["missing"]==10 and g["counts"]==dict(exported=3,rejected=1,gate_failed=1,partial=1,all_local=1))
require(g["refusals"]=={"tree/sample budget":1})
require(g["stage_ms"]["all_local/instrumented"]["median"]==stats["elapsed_ns"]/1e6)
require(g["stage_ms"]["all_local/tree"]["median"]==elapsed)
require(g["median_per_input_ms"]["median"]==3 and g["peak_ms"]==5)
require(r["comparisons"][0]["hash_differences"]==1)
# No raw messages or per-case records in output.
require("sensitive" not in json.dumps(summarize([dict(a,reason="sensitive")])))
both=[dict(a,scope="grid",direction=direction,index=i,seed=s,mode=m)
      for s in (42,43) for i in range(6023) for m in (0,1) for direction in ("forward","reverse")]
full=summarize(both)
require(all(g["missing"]==0 and g["counts"]["rejected"]==6023
            for g in full["groups"] if g["scope"]=="grid"))
print(json.dumps(dict(synthetic=True,samples=stats["samples"],leaves=len(leaves),
                      negatives=13,synthetic_grid_rows=len(both),limited_samples=limited["samples"]),sort_keys=True))
