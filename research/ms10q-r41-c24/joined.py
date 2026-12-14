"""Frozen synthetic partial overlap from 868835a5. Never export assets."""
from copy import deepcopy
from struct import Struct
from morphospace import r4
from morphospace.r4 import tree,extract,attribution,field,union,refine
from audit24 import inspect

p = dict(id="x",parent=None,role="body",color=[.2,.3,.4,1.],
         points=[[0.,0.,0.],[0.,0.,.72]],radii=[[.16,.16]]*2)
plan = dict(parts=[p,dict(p,id="y",parent="x",points=[[0.,0.,.48],[0.,0.,1.2]])])
prims = field.prepare(plan)
cfg = r4.config(prims)
sample = union.prepare(prims)
value = r4.lattice(cfg,sample,{})
leaves = tree.build(cfg,value,refine.prepare(prims,cfg))
raw = extract.extract(leaves,cfg,value)
packed = Struct("<fff")
compressed = dict(raw, positions=[packed.unpack(packed.pack(*p)) for p in raw["positions"]])
counts = inspect(raw)
assert counts == inspect(compressed) and counts["euler"] == 2
print("partial overlap, binary64 and binary32",counts)
try:
    m = attribution.assign(plan,deepcopy(raw),sample)
except ValueError as exc:
    print("partial attribution refusal",str(exc))
else:
    parents = dict(x=None,y="x")
    result = inspect(m,parents=parents,source=raw)
    assert len(m["attachments"])==1
    loop = m["attachments"][0]["boundary"]
    assert all(.48 < raw["positions"][i][2] < 1.2-.48 for i in loop)
    assert result == inspect(dict(m,positions=compressed["positions"]),parents=parents)
    print("verified shared loop",result["seamEdges"])

# A cavity wholly inside a coarse cell. Corner-only extraction misses it.
cfg = dict(depth=4,origin=(-8.,)*3,step=1.,max_nodes=1000000,max_leaves=250000,
           max_triangles=900000,max_samples=1500000,samples_per_radius=4)
def cavity(i,j,k):
    outer = ((i-8)**2+(j-8)**2+(k-8)**2)**.5-5.3
    inner = ((i-9)**2+(j-9)**2+(k-9)**2)**.5-.25
    return max(outer,-inner)
leaves = tree.build(cfg,cavity,lambda c,h,v:"split" if h>2 else "leaf")
try:
    lost = extract.extract(leaves,cfg,cavity)
except ValueError as exc:
    assert str(exc)=="unresolved interior sign in uniform leaf"
    print("hidden cavity refused")
else:
    assert inspect(lost)["euler"]==2
    print("hidden cavity lost despite closed exterior")
