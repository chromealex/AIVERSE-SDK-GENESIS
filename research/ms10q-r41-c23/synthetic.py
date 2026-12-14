"""Non-roster controls including a deliberately loose positive-volume box."""
from math import dist
import json

import control_contacts
from morphospace import q1, r4
from morphospace.r4 import contacts, field, refine
from gates import geometry, materials, textures
from controls import v, cylinder


def analytic(centers,radius,old,new):
    rows = [dict(owner=str(i),lo=(0.,)*3,hi=(1.,)*3,radius=radius,
                 center=c) for i,c in enumerate(centers)]
    calls = []
    def signed(p,x):
        calls.append(tuple(x))
        return dist(p["center"],x)-radius
    pair = ("0","1")
    assert control_contacts.prepare(rows,signed)(pair)["kind"]==old
    calls.clear()
    result = contacts.prepare(rows,signed)(pair)
    assert result["kind"]==new
    assert len(calls)<=2*(27+4096)
    if new=="overlap":
        assert all(dist(c,result["point"])<radius for c in centers)
    return len(calls)


hidden = analytic(((.125,)*3,(.14,)*3),.08,"unknown","overlap")
tangent = analytic(((.25,.5,.5),(.75,.5,.5)),.25,"unknown","unknown")
assert tangent>54
short = cylinder(.125)
short["parts"][0]["points"] = [[0.,0.,.007],[0.,0.,.009]]
prim = field.prepare(short)
choose = refine.prepare(prim,r4.config(prim))
assert choose((.015625,)*3,.03125,(1.,)*8)=="split"

joined = cylinder()
joined["parts"].append(dict(joined["parts"][0],id="y",parent="x",
                            points=[[0.,0.,.48],[0.,0.,1.2]]))
before = q1.digest(joined)
stats = {}
try:
    raw,a = r4.export_active(v,42,joined,stats=stats)
    assert len(a["joins"])==1 and set(a["faceParts"])=={"x","y"}
    geometry.validate(raw)
    materials.validate(raw,joined,a,expected=materials.expectations(joined,42,textures.build))
    result = dict(sha256=a["sha256"],audit=q1.digest(a))
except ValueError as exc:
    result = dict(refusal=str(exc))
assert q1.digest(joined)==before
print(json.dumps(dict(hiddenCalls=hidden,tangentCalls=tangent,short="split",
                      joined=result,stats=stats),sort_keys=True))
