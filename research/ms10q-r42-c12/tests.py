"""No roster data. Verify complete strict, touching and uncertain pairs."""
from copy import deepcopy
from proof import verify
from math import nextafter
from json import loads, dumps
from morphospace.r4 import contacts, field, union
from morphospace.r4 import old


def cyl(name,x=0.,y=0.,r=.5,z=(-1.,1.),parent=None):
    sizes = [r,r] if type(r)==float else list(r)
    return dict(id=name,parent=parent,up=[1.,0.,0.],
                points=[[x,y,h] for h in z],radii=[sizes,sizes])


pair = ("a","b")


def test(other,kind,reason):
    other["parent"]="a"
    plan = dict(parts=[cyl("a"),other])
    rows = field.prepare(plan)
    snapshot = deepcopy(rows)
    row = contacts.prepare(rows)(pair)
    proof = row["proof"]
    assert row["kind"]==kind and proof["reason"]==reason, row
    assert contacts.verify(rows,pair,loads(dumps(row)))
    assert verify(rows,pair,row,field.distance)
    assert union.diagnose(plan,rows)[0]==dict(row,owners=pair)
    assert rows==snapshot
    print(kind,reason,proof["nodes"],proof["depth"],proof["sha256"])
    return rows,row


rows,row = test(cyl("b",r=.1),"overlap","scan")
for bad in (dict(row,point=(.1,.1,.1)),dict(row,indices=(1,0)),
            dict(row,proof=dict(row["proof"],nodes=True)),
            dict(row,proof=dict(row["proof"],sha256="0"*64)),
            dict(row,proof=None),dict(row,owners=("b","a"))):
    try:
        contacts.verify(rows,pair,bad)
    except ValueError:
        continue
    raise AssertionError("altered proof")
test(cyl("b",2.),"gap","supports")
test(cyl("b",.8,.8),"gap","cover")
test(cyl("b",1.),"tangent","exact")
test(cyl("b",z=(1.,2.)),"tangent","exact")
test(cyl("b",.125,r=(.01,1.)),"overlap","extra")

# Later primitive can reverse an apparent refusal. A tangent plus
# disjoint support remains a tangent. All pairs matter.
a,b,c = field.prepare(dict(parts=[cyl("a"),cyl("b",1.),cyl("c",4.)]))
c["owner"]="b"
assert contacts.prepare([a,b,c])(pair)["kind"]=="tangent"
assert contacts.prepare([a,c,dict(a,owner="b")])(pair)["kind"]=="overlap"
assert contacts.prepare([a,b,dict(a,owner="b")])(pair)["kind"]=="overlap"

# The old control has no C6 guard. Use its explicit callback interface.
near = field.prepare(dict(parts=[cyl("a"),cyl("b",nextafter(nextafter(1.,0.),0.))]))
assert old.prepare(near,lambda r,p: field.distance(r,p))(pair)["kind"]=="overlap"
uncertain = contacts.prepare(near)(pair)
assert uncertain["kind"]=="unknown" and uncertain["proof"]["nodes"]==16384
print("unconfirmed old witness refused",uncertain["proof"])

# Two synthetic lenses with distinct known overlap margins.
for d,reason in ((.6,"scan"),(.624,"cell")):
    p=field.prepare(dict(parts=[cyl("a",r=.125,z=(-.02,.02)),
                                cyl("b",d*.6,d*.8,z=(-.02,.02))]))
    result=contacts.prepare(p)(pair)
    assert result["proof"]["reason"]==reason
    x,y,z=result["point"]
    assert abs(z)<.02 and x*x+y*y<.125**2 and (x-d*.6)**2+(y-d*.8)**2<.5**2
    print("lens",d,result["proof"])
