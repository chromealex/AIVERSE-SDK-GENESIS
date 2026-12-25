from negative import fixture
import morphospace_sections_s1 as s
import morphospace_detail as q
from copy import deepcopy


def reject(fn):
    try:
        fn()
    except ValueError:
        return
    raise AssertionError("accepted")


for key in ("clean","split"):
    _,data,plan,audit = fixture(key)
    assert not s.schedule(plan)
    report = s.validate(data,plan,audit)
    assert report["measurements"] == q.validate(data,plan,audit)["measurements"]
    for joins in ([],[dict(audit["joins"][0],loop=[0,1,2])]):
        reject(lambda:s.validate(data,plan,dict(audit,joins=joins)))
    for field in ("points","radii"):
        bad = deepcopy(plan)
        if field=="points":
            bad["parts"][0][field][0][1] = -1.5
        else:
            bad["parts"][0][field][0][0] = .5
        reject(lambda:s.validate(data,bad,dict(audit,planSha256=q.digest(bad))))
for key in ("lost","swapped"):
    _,data,plan,audit = fixture(key)
    reject(lambda:s.validate(data,plan,audit))

_,data,plan,audit = fixture("clean")
part = plan["parts"][0]
for j in (-1,1):
    plan["parts"].append(dict(id=str(j),parent=part["id"],points=[[0,0,0],[j,0,0]],
                              radii=[[.1,.1]]*2,color=[1]*4))
specs = s.schedule(plan)
assert len(specs)==3
spec = specs[part["id"],2]
assert spec["fraction"]==.75 and len(spec["interfaces"])==2
points,faces,_ = q.decoded(data)
tris = [tuple(points[i] for i in tri) for tri,name in zip(faces,audit["faceParts"]) if name==part["id"]]
tree = s._seam_tree(points,faces)
def wall(p,d,tol):
    return [(t,audit["faceParts"][i],out) for t,i,out,_ in s._walls(tree,points,faces,p,d,tol)]
loops = {str(i):[(i,0,0),(i,1,0),(i,0,1)] for i in (-1,1)}
assert max(s._plane(part,spec,tris,wall,loops)["errors"])<.15
reject(lambda:s._plane(part,spec,tris,lambda *_:[(.01,"foreign",True)],loops))
reject(lambda:s._plane(part,spec,[],wall,loops))
reject(lambda:s._widths([(-1,-1),(1,1),(-1,1),(1,-1)]))
reject(lambda:s._widths([(-1,-1),(1,-1),(1,1),(0,0),(-1,1)]))
print("synthetic controls passed")
