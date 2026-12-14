"""Exercise C23's own world coordinates and C19's actual extraction."""
from audit import *
from morphospace.r4 import config as fixed,lattice,extract


def trial(prim):
    cfg=fixed(prim)
    stats={}
    value=lattice(cfg,union.prepare(prim),stats)
    decide=refine.prepare(prim,cfg)
    leaves=tree.build(cfg,value,decide)
    return cfg,value,leaves,decide


def small():
    prim=compile_parts(part("a",-.25,-3/128,-1/128,(.25,.25)),
                       part("b",.25,1/128,3/128,(.25,.25)))
    cfg,value,leaves,_=trial(prim)
    minimum=min(min(corners(c,value)) for c in leaves)
    inside=union.prepare(prim)((-.25,0.,-1/64))[0]
    assert inside<0<minimum
    try:
        extract.extract(leaves,cfg,value)
    except ValueError as exc:
        return dict(leaves=len(leaves),minimum=minimum,inside=inside,reason=str(exc))
    raise AssertionError("an all-positive lattice produced triangles")


def roundoff():
    h,N=1024,131072
    anchors=[part(str(i),i*.25,-.45,.45,(.1,.1)) for i in (-1,1)]
    cfg=fixed(compile_parts(*anchors))
    y=cfg["step"]*h/2
    r=.05
    target=part("p",r-4e-17,-.1,.1,(r,r))
    for p in target["points"]:
        p[1]=y
    prim=compile_parts(*anchors,target)
    cfg,value,leaves,decide=trial(prim)
    step=cfg["step"]
    cell=(N-h,N,N,h)
    center=tuple(o+step*(i+h/2) for o,i in zip(cfg["origin"],cell))
    vals=corners(cell,value)
    actual=cfg["origin"][0]+step*N
    c=(-1e-17,y,y)
    assert all(o+step*i<j<o+step*(i+h) for o,i,j in zip(cfg["origin"],cell,c))
    inside=union.prepare(prim)(c)[0]
    assert inside<0<min(vals)
    covered=any(a<=N-1<a+d and b<=N<b+d and z<=N<z+d for a,b,z,d in leaves)
    return dict(decision=decide(center,step*h,vals),covered=covered,actual_hi=actual,
                reconstructed_hi=nextafter(center[0]+nextafter(step*h/2,inf),inf),
                support_lo=prim[-1]["lo"][0],inside=inside,corner_min=min(vals))


if __name__=="__main__":
    print(json.dumps(dict(subcell=small(),roundoff=roundoff()),sort_keys=True,indent=2))
