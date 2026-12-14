"""Exact reference for parallel, vertically oriented, flat circular sweeps."""
from fractions import Fraction as Q
from math import nextafter, inf


def part(i, x=0., z=0., lo=0., hi=1., radius=.125):
    return dict(id=f"a{i}", parent="a0" if i else None,
                points=[[x,lo,z],[x,hi,z]], radii=[[radius,radius]]*2,
                color=[.45,.55,.65,1.], role="body" if not i else "neck",
                sharpEdges=[], cover="smooth")


def axial(p):
    (x,lo,z),(u,hi,v) = p["points"]
    r = p["radii"][0][0]
    if not (x==u and z==v and lo<hi and r>0 and p["radii"]==[[r,r]]*2):
        raise ValueError("outside analytic domain")
    return tuple(map(Q,(x,z,lo,hi,r)))


def inside(p,point):
    x,z,lo,hi,r = axial(p)
    u,y,v = map(Q,point)
    return lo<y<hi and (u-x)**2+(v-z)**2<r*r


def exact(a,b):
    x,z,l,h,r = axial(a)
    u,v,m,n,s = axial(b)
    axial_gap = max(l,m)-min(h,n)
    radial_gap = (u-x)**2+(v-z)**2-(r+s)**2
    if axial_gap>0 or radial_gap>0:
        return "gap"
    return "touch" if not axial_gap or not radial_gap else "overlap"


def cases():
    a = part(0)
    for name,d in (("below",-inf),("equal",0.),("above",inf)):
        x = nextafter(.25,d) if d else .25
        y = nextafter(1.,d) if d else 1.
        for axis,b in (("radial",part(1,x)),("axial",part(1,lo=y,hi=2.))):
            yield axis+"_"+name,dict(parts=[a,b]),exact(a,b)
    for name,b in (("nested",part(1,.03125,lo=.25,hi=.75,radius=.0625)),
                   ("coincident",part(1)),("cross",part(1,.1875)),
                   ("diagonal",part(1,.1875,.1875)),("far",part(1,.5))):
        yield name,dict(parts=[a,b]),exact(a,b)
    a,b = part(0,radius=.1),part(1,.2,radius=.1)
    yield "rounded",dict(parts=[a,b]),exact(a,b)


if __name__=="__main__":
    rows = dict((k,v) for k,_,v in cases())
    for axis in ("radial","axial"):
        assert [rows[axis+"_"+k] for k in ("below","equal","above")]==[
            "overlap","touch","gap"]
    assert rows["nested"]==rows["coincident"]==rows["cross"]=="overlap"
    assert rows["diagonal"]==rows["far"]=="gap" and rows["rounded"]=="touch"
    print("exact cases",len(rows))
