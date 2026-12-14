"""Exact interval of a linear functional for a straight untwisted flat cylinder."""
from fractions import Fraction as F
import math
from controls import cylinder,sample
from proof import need


def dot(a,b):
    return sum(x*y for x,y in zip(a,b,strict=True))


def cross(a,b):
    return tuple(a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3))


def interval(primitive,n):
    a,b,t,u,v,twist,r,s,_,left,right=primitive["_data"]
    need(r==s and left is right is None and not twist,"unsupported geometry")
    a,b,t,u,v,n=([F(x) for x in row] for row in (a,b,t,u,v,n))
    det=dot(t,cross(u,v))
    need(det and any(n),"singular")
    # n = alpha*t + beta*u + gamma*v, exact for stored coefficients
    al,be,ga=(dot(n,cross(x,y))/det for x,y in ((u,v),(v,t),(t,u)))
    h=dot(b,t)-dot(a,t)
    need(h>0,"invalid cap")
    base=dot(a,n)
    radius2=(be*F(r[0]))**2+(ga*F(r[1]))**2
    return base+min(0,al*h),base+max(0,al*h),radius2


def compare(a,b,n):
    _,hi,x=interval(a,n)
    lo,_,y=interval(b,n)
    # d >= sqrt(x)+sqrt(y) iff d>=0, k=d²−x−y>=0 and k²>=4xy.
    d=lo-hi
    k=d*d-x-y
    if d<0 or k<0 or k*k<4*x*y:
        return "unknown"
    return "strict" if k*k>4*x*y else "support_equality"


def main():
    for slope in (.5,.75,1.):
        for delta,expected in [(0.,"support_equality"),(math.ulp(.0625),"strict"),
                               (.03125,"strict"),(-.01,"unknown")]:
            a=cylinder("a",r=(.5,.03125),tilt=slope)
            b=cylinder("b",r=(.5,.03125),tilt=-slope)
            for p in b["points"]:
                p[1]=.0625+delta
            prim,_,row=sample(a,b)
            left,right=prim
            need(all(l<h for l,h in zip(right["lo"],left["hi"])),"box")
            cert=compare(left,right,(0,1,0))
            need(cert==expected,"projection")
            if cert!="unknown":
                need(row["kind"]!="overlap","spurious skew contact")
    print("verified 12 support bounds")


if __name__=="__main__":
    main()
