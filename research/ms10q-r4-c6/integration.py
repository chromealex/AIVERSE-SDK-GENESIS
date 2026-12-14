"""Synthetic C23 exercise on an immutable single circular sweep."""
from math import hypot
import json
from morphospace import q1, r4

plan = dict(parts=[dict(id="axis",parent=None,points=[[0.,0.,-1.],[0.,0.,1.]],
                        radii=[[1.,1.],[1.,1.]],color=[.5,.5,.5,1.])])
before = q1.digest(plan)
stats = {}
try:
    mesh = r4.build(plan,stats=stats)
except ValueError as exc:
    stats["refusal"] = str(exc)
else:
    def exact(x,y,z):
        a,b = hypot(x,y)-1,abs(z)-1
        return min(max(a,b),0)+hypot(max(0,a),max(0,b))
    stats["max_vertex_sdf_m"] = max(abs(exact(x,y,z))
                                    for x,y,z in mesh["positions"])
assert before==q1.digest(plan)
stats.pop("planSha256")
print(json.dumps(stats,sort_keys=True,indent=2))
