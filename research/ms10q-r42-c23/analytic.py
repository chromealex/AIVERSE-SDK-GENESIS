"""No roster access. Reproduce synthetic GLBs and contact refusals."""
from copy import deepcopy
import json

from controls import cylinder, refuse, v, audit
from gates import geometry, materials, textures
from morphospace import r4, q1
from morphospace.r4 import field, union, contacts

assert audit["sha256"]=="d0d543f2fec5c0c8fb8159d22fe45cb5d89d3babf70af2d9c6f3c87080c4edf5"


def pair(dx,dy=0.,dz=0.,ry=.125):
    plan = cylinder(.125)
    one = plan["parts"][0]
    one.update(points=[[0.,0.,0.],[0.,0.,1.]],radii=[[.125,ry]]*2)
    plan["parts"].append(dict(one,id="y",parent="x",points=[[dx,dy,dz],[dx,dy,dz+1.]]))
    return plan


def test(plan, allowed):
    records = field.prepare(plan)
    owners = ("x","y")
    row = contacts.prepare(records)(owners)
    assert row["kind"] in allowed
    assert contacts.verify(records,owners,row) is True
    broken = deepcopy(row)
    broken["proof"]["sha256"] = "0"*64
    refuse(contacts.verify,records,owners,broken)
    if row["kind"]!="overlap":
        refuse(union.checked,plan,records)
    else:
        union.checked(plan,records)
    print(json.dumps([row["kind"],row["proof"]],sort_keys=True))
    return row


test(pair(.125),{"overlap"})
test(pair(.5),{"gap"})
test(pair(.2,.2),{"gap"})
test(pair(.25),{"tangent","unknown"})
unresolved = test(pair(0.,dz=1.,ry=.0625),{"unknown"})
assert unresolved["proof"]["nodes"]==16384
short = cylinder(.125)
short["parts"][0]["points"] = [[0.,0.,.007],[0.,0.,.009]]
prim = field.prepare(short)
choose = r4.refine.prepare(prim,r4.config(prim))
assert choose((.015625,)*3,.03125,(1.,)*8)=="split"

joined = cylinder()
joined["parts"].append(dict(joined["parts"][0],id="y",parent="x",
                            points=[[0.,0.,.48],[0.,0.,1.2]]))
before = q1.digest(joined)
raw,a = r4.export_active(v,42,joined)
assert q1.digest(joined)==before and len(a["joins"])==1
assert set(a["faceParts"])=={"x","y"}
geometry.validate(raw)
materials.validate(raw,joined,a,expected=materials.expectations(joined,42,textures.build))
assert a["sha256"]=="378ef8ef80a22665dac972ed9004ef07ec2783c5f3736268f671dd20a23a62e1"
print("synthetic GLBs equal to R4.1")
