from math import nextafter, inf
import morphospace_geometry as geometry
import morphospace_smooth as smooth
from morphospace.q1 import require
from controls import thin,gap,sphere,stairs
from owners import field,union,refine


def rejected(reason,fn,*args):
    try:
        fn(*args)
    except ValueError as exc:
        require(reason in str(exc),"unrelated: "+str(exc))
        return
    raise AssertionError("missed "+reason)


def inputs(*, curvature=False):
    primitives=field.prepare(thin())
    sample=union.prepare(primitives)
    values=tuple(sample((i&1,(i>>1)&1,i>>2))[0] for i in range(8))
    center=(.375,.5,.625)
    require(min(values)>0 and sample(center)[0]<0,"hidden feature")
    decide=refine.prepare(primitives,dict(samples_per_radius=4))
    require(decide((.5,)*3,1.,values)=="split","corner-only pruning")
    side=primitives[0]["radius"]/4
    if curvature:
        # The frozen C2 additionally bounds curvature using padded extents.
        # Check the adjacent floats against the exact rational inequality.
        from fractions import Fraction
        row = primitives[0]
        width = min(Fraction(b)-Fraction(a) for a,b in zip(row["lo"],row["hi"]))
        bound = 2*Fraction(row["radius"])**2/width/4
        require(0 < bound <= side,"curvature bound")
        side = float(bound)
        if Fraction(side)>bound:
            side = nextafter(side,0.)
        require(side <= bound < nextafter(side,inf),"bracket")
    for size,action in ((nextafter(side,-inf),"leaf"),(side,"leaf"),
                        (nextafter(side,inf),"split")):
        require(decide(center,size,(sample(center)[0],)*8)==action,"radius limit")
    sample=union.prepare(field.prepare(gap()))
    require(sample((0.,0.,0.))[0]>0,"dilation")
    print("C6/C7/C2 thin: 8 exterior corners, interior retained, 3 radius probes; gap positive")


def witness():
    stats=[]
    for turned in (False,True):
        p,n,f=stairs(turned)
        require(geometry.surface(p,n,f,list(range(len(f))))==1,"coupon")
        report=smooth.measure(p,n,f)
        require(len(set(report["staircase"]))==(0 if turned else 4),"stairs")
        stats.append(report["above_30"])
    require(stats[0]==stats[1]>0,"angle control")
    print("staircase patches=4 turned=0 same excess count",stats[0])


if __name__=="__main__":
    inputs()
    witness()
    from path_checks import pipeline, transition, serialized
    transition(rejected)
    pipeline(rejected)
    serialized(rejected)
