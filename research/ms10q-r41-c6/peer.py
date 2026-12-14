"""C12 and C25 on synthetic C6 records only."""
from math import nextafter
from morphospace.r4 import contacts, field
import proof


def test():
    owners = ["a","b"]
    def cylinder(x,owner):
        return dict(id=owner,parent=None,points=[[x,0.,0.],[x,0.,1.]],radii=[[1.,1.]]*2)
    for x,kind in ((1.5,"overlap"),(2.,"unknown"),(2.5,"gap"),
                   (nextafter(2.,0.),"unknown")):
        prim = field.prepare(dict(parts=[cylinder(0.,"a"),cylinder(x,"b")]))
        record = contacts.prepare(prim)(owners)
        assert record["kind"]==kind
        assert proof.verify(prim,owners,record,field.distance)
        if kind=="overlap":
            assert all(field.interior(p,record["point"]) for p in prim)
    prim = field.prepare(dict(parts=[
        dict(id="a",parent=None,points=[[0.,0.,0.],[0.,0.,1e-6]],
             radii=[[1.,.01],[.01,1.]]),cylinder(.75,"b")]))
    point = (.74755,0.,2.5499999999999994e-7)
    values = tuple(field.distance(p,point) for p in prim)
    assert max(values)<0
    record = dict(kind="overlap",indices=(0,1),point=point,values=values)
    try:
        proof.verify(prim,owners,record,field.distance)
    except ValueError as exc:
        assert str(exc)=="no strict interior proof"
    else:
        raise AssertionError("C25 accepted false evidence")
    assert not all(field.interior(p,point) for p in prim)
    print("C12 overlap, gap, tangent and near-contact, C25 rejected false witness")


if __name__=="__main__":
    assert __debug__
    test()
