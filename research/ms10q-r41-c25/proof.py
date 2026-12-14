"""Independent certificate checks for the pinned C6 representation, metres."""
from fractions import Fraction as F
from itertools import product
from math import factorial,isfinite


def need(test,reason):
    if not test:
        raise ValueError(reason)


def finite(v):
    return type(v) in (float,int) and isfinite(v)


def project(p,a,t):
    return sum((F(x)-F(y))*F(d) for x,y,d in zip(p,a,t,strict=True))


def rotate(x,y,angle):
    """Absolute coordinate upper bounds. Lagrange remainder for both series."""
    if not angle:
        return abs(x),abs(y)
    c,s=F(1),F(0)
    term=F(1)
    for n in range(1,33):
        term=term*angle/n
        if n%2:
            s+=term if n%4==1 else -term
        else:
            c+=term if n%4==0 else -term
    error=(abs(x)+abs(y))*abs(angle)**33/factorial(33)
    return abs(c*x+s*y)+error,abs(c*y-s*x)+error


def interior(primitive,p):
    a,b,t,u,v,twist,r,s,length,left,right=primitive["_data"]
    h,k=project(p,a,t),project(p,b,t)
    if (left is None and h<=0) or (right is None and k>=0):
        return False
    f=min(F(1),max(F(0),h/F(length)))
    rx,ry=((1-f)*F(x)+f*F(y) for x,y in zip(r,s,strict=True))
    dx,dy=rotate(project(p,a,u),project(p,a,v),f*F(twist))
    cap=F(0)
    if h<0:
        cap=-h/F(left)
    if k>0:
        cap=k/F(right)
    return (dx/rx)**2+(dy/ry)**2+cap**2<1


def separated(groups):
    # Every selection must have an axis of strict separation.
    return all(any(max(p["lo"][d] for p in combo)>min(p["hi"][d] for p in combo)
                   for d in range(3)) for combo in product(*groups))


def verify(primitives,owners,record,distance):
    need(len(owners)>=2 and len(set(owners))==len(owners),"owners")
    groups=[[p for p in primitives if p["owner"]==key] for key in owners]
    need(all(groups),"missing owner")
    need(isinstance(record,dict) and {"kind","point","indices","values"}<=record.keys(),"format")
    kind=record["kind"]
    point,indices,values=(record[k] for k in ("point","indices","values"))
    if kind!="overlap":
        need(kind in ("gap","unknown") and point is indices is values is None,"false evidence")
        if kind=="gap":
            need(separated(groups),"unproved separation")
        return True
    need(isinstance(point,(tuple,list)) and len(point)==3 and all(map(finite,point)),"point")
    need(all(isinstance(x,(tuple,list)) and len(x)==len(owners) for x in (indices,values)),"arity")
    for owner,i,value in zip(owners,indices,values,strict=True):
        need(type(i)==int and 0<=i<len(primitives),"index")
        p=primitives[i]
        need(p["owner"]==owner,"owner order")
        need(all(l<x<h for l,x,h in zip(p["lo"],point,p["hi"],strict=True)),"open bounds")
        need(finite(value) and value<0 and distance(p,point)==value,"distance")
        need(interior(p,point),"no strict interior proof")
    return True
