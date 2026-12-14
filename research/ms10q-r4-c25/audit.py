"""Synthetic-only independent checks. No generator changes or asset I/O."""
from functools import lru_cache
from itertools import product
from math import hypot, inf, nextafter
from copy import deepcopy
import json
from morphospace.r4 import tree, refine, field, union


def part(name,x,z0,z1,a,b=None):
    return dict(id=name,parent=None,points=[[x,0.,z0],[x,0.,z1]],
                radii=[list(a),list(b or a)],up=[1.,0.,0.])


def compile_parts(*parts):
    plan=dict(parts=list(parts))
    before=deepcopy(plan)
    prim=field.prepare(plan)
    assert plan==before
    return prim


def config(origin,step):
    return dict(origin=origin,step=step,depth=18,samples_per_radius=4,
                max_nodes=1000000,max_leaves=250000,max_samples=1500000,max_triangles=900000)


def refused(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("invalid input accepted")


def analytic():
    circle,ellipse,taper=compile_parts(
        part("c",0.,-1.,1.,(.25,.25)),part("e",0.,-1.,1.,(.5,.125)),
        part("t",0.,0.,.125,(.125,.125),(.625,.625)))
    pts=list(product((-.75,-.25,0.,.125,.25,.5,.75),(-.3,0.,.25),
                     (-1.25,-1.,-.25,0.,.125,.5,1.,1.5)))
    err=0.
    for x,y,z in pts:
        radial=hypot(x,y)-.25
        axial=abs(z)-1
        exact=hypot(max(radial,0.),max(axial,0.))+min(0.,max(radial,axial))
        err=max(err,abs(exact-field.distance(circle,(x,y,z))))
    assert err<=1e-12
    for x in (nextafter(.25,0.),.25,nextafter(.25,inf)):
        assert field.distance(circle,(x,0.,0.))==x-.25
    # True exterior distance along major axis is x-a by projection.
    proxy=field.distance(ellipse,(.75,0.,0.))
    # Inside AABB, along minor axis the field is exact for this constant ellipse.
    minor=field.distance(ellipse,(0.,.25,0.))
    p=(.5,0.,.0625)
    q=(.5,0.,.09375)
    slope=abs(field.distance(taper,p)-field.distance(taper,q))/(q[2]-p[2])
    assert slope>1 and minor==.125
    # For q=(.3,.1), p=q+.01*(.3/.5²,.1/.125²) lies on the outer normal.
    off=field.distance(ellipse,(.312,.164,0.))
    true=hypot(.012,.064)
    assert abs(off-true)>1e-4
    many=compile_parts(*(part(str(i),i/8.,-1.,1.,(.25,.125)) for i in range(12)))
    sample=union.prepare(many)
    for p in pts:
        values=[field.distance(s,p) for s in many]
        assert sample(p)==(min(values),many[values.index(min(values))]["owner"])
        for s,v in zip(many,values):
            gap=hypot(*(max(l-x,x-h,0.) for x,l,h in zip(p,s["lo"],s["hi"])))
            assert not gap or v>=gap
    refused(field.distance,circle,(inf,0.,0.))
    refused(field.prepare,dict(parts=[]))
    return dict(points=len(pts),circle_error=err,major_proxy=proxy,major_true=.25,
                minor_error=abs(minor-.125),taper_slope=slope,union_checks=len(pts),off_proxy=off,off_true=true)


def run(prim,cfg):
    sample=union.prepare(prim)
    @lru_cache(None)
    def value(*args):
        return sample(tuple(o+cfg["step"]*i for o,i in zip(cfg["origin"],args)))[0]
    decide=refine.prepare(prim,cfg)
    counts={}
    def watch(center,size,values):
        decision=decide(center,size,values)
        counts[decision]=counts.get(decision,0)+1
        return decision
    leaves=tree.build(cfg,value,watch)
    assert leaves==tree.build(cfg,value,decide)
    refused(tree.build,dict(cfg,max_nodes=1),value,decide)
    refused(tree.build,dict(cfg,max_leaves=1),value,decide)
    return leaves,value,counts


def corners(cell,value):
    a,b,c,h=cell
    return tuple(value(a+h*(i&1),b+h*((i>>1)&1),c+h*(i>>2)) for i in range(8))


def thin(scale):
    prim=compile_parts(part("a",-.25,-3/64*scale,-1/64*scale,(.25,.25)),
                       part("b",.25,1/64*scale,3/64*scale,(.25,.25)))
    span=max(max(s["hi"][i] for s in prim)-min(s["lo"][i] for s in prim) for i in range(3))
    cfg=config((-span,)*3,2*span/2**18)
    leaves,value,counts=run(prim,cfg)
    mixed=sum(min(corners(c,value))<0<=max(corners(c,value)) for c in leaves)
    inside=union.prepare(prim)((-.25,0.,-1/32*scale))[0]
    assert inside<0
    return dict(counts=counts,mixed=mixed,inside=inside,
                side=max(c[3] for c in leaves)*cfg["step"],
                min_vertex=min(min(corners(c,value)) for c in leaves))


def cancellation():
    # The actual right lattice boundary is exactly zero in binary64.
    step=.01/16
    i,h=131072,16
    origin=(-(i+h)*step,-.005,-.005)
    cfg=config(origin,step)
    r=.0625
    prim=compile_parts(part("p",r-4e-15,-.125,.125,(r,r)))
    leaves,value,counts=run(prim,cfg)
    cell=(i,0,0,h)
    center=tuple(o+step*(j+h/2) for o,j in zip(origin,cell))
    samples=corners(cell,value)
    decide=refine.prepare(prim,cfg)
    actual=origin[0]+step*(i+h)
    interior=field.distance(prim[0],(-1e-15,0.,0.))
    assert origin[0]+step*i< -1e-15 < actual==0. and interior<0<min(samples)
    action=decide(center,step*h,samples)
    covered=any(a<=i+h-1<a+d and b==c==0 for a,b,c,d in leaves)
    return dict(interior=interior,corner_min=min(samples),actual_hi=actual,
                support_lo=prim[0]["lo"][0],reconstructed_hi=nextafter(center[0]+nextafter(step*h/2,inf),inf),
                decision=action,covered=covered,counts=counts)


if __name__=="__main__":
    assert __debug__
    print(json.dumps(dict(analytic=analytic(),thin=thin(1.),subcell=thin(.5),roundoff=cancellation()),indent=2,sort_keys=True))
