"""Synthetic C12 replay using the C6 bounds API."""
from morphospace.r4 import contacts, field


def segment(name,y,radius):
    return dict(id=name,parent=None,points=[[0.,y,0.],[0.,y,1.]],radii=[[1.,radius]]*2)


def test():
    owners = ["a","b"]
    for y,r,expected in [(1.,1.,"overlap"),(2.,1.,"tangent"),(3.,1.,"gap"),(.6,.1,"gap")]:
        prim = field.prepare(dict(parts=[segment("a",0.,r),segment("b",y,r)]))
        result = contacts.prepare(prim)(owners)
        assert result["kind"]==expected
        assert contacts.verify(prim,owners,result)
        if r==.1:
            assert result["proof"]["reason"]=="cover" and result["proof"]["nodes"]>1
        if expected=="overlap":
            assert all(field.interior(p,result["point"]) for p in prim)
        else:
            assert result["point"] is None
        print(result["kind"],result["proof"]["reason"],result["proof"]["nodes"])
        fake = dict(result,proof=dict(result["proof"],nodes=-1))
        try:
            contacts.verify(prim,owners,fake)
        except ValueError:
            continue
        raise AssertionError("altered proof")


if __name__=="__main__":
    assert __debug__
    test()
