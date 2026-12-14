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


def extrema(lo,hi,origin,d):
    v=[(F(x)-F(a))*F(b) for x,a,b in zip(lo,origin,d)]
    w=[(F(x)-F(a))*F(b) for x,a,b in zip(hi,origin,d)]
    return sum(map(min,v,w)),sum(map(max,v,w))


def trig(theta):
    # Rational enclosure at the middle plus the derivative bound on
    # either side. Never trust a host trigonometric rounding direction.
    a,b=theta
    t=(a+b)/2
    c,s,term=F(1),F(0),F(1)
    for n in range(1,33):
        term=term*t/n
        if n%2:
            s+=term if n%4==1 else -term
        else:
            c+=term if n%4==0 else -term
    pad=abs(t)**33/factorial(33)+(b-a)/2
    return (c-pad,c+pad),(s-pad,s+pad)


def mul(a,b):
    v=[x*y for x,y in product(a,b)]
    return min(v),max(v)


def outside(prim,lo,hi):
    """Sufficient strict exclusion on the whole closed cell."""
    need(len(lo)==len(hi)==3 and all(x<=y for x,y in zip(lo,hi)),"box")
    a,b,t,u,v,twist,r,s,L,left,right=prim["_data"]
    h=extrema(lo,hi,a,t)
    k=extrema(lo,hi,b,t)
    if (left is None and h[1]<0) or (right is None and k[0]>0):
        return True
    f=[max(F(0),min(F(1),x/F(L))) for x in h]
    x,y=extrema(lo,hi,a,u),extrema(lo,hi,a,v)
    if twist:
        c,d=trig(sorted(F(twist)*z for z in f))
        x,y=(tuple(map(sum,zip(mul(c,x),mul(d,y)))),
             tuple(map(sum,zip(mul(c,y),mul(d,(-x[1],-x[0]))))))
    lower=F(0)
    for w,i in ((x,0),(y,1)):
        high=max((1-z)*F(r[i])+z*F(s[i]) for z in f)
        lower+=(max(F(0),w[0],-w[1])/high)**2
    if left and h[1]<0:
        lower+=(-h[1]/F(left))**2
    if right and k[0]>0:
        lower+=(k[0]/F(right))**2
    return lower>1


def disk(prim):
    a,b,t,u,v,twist,r,s,L,left,right=prim["_data"]
    if twist or left or right or not (r==s and r[0]==r[1]):
        return None
    basis=[tuple(map(abs,row)) for row in (t,u,v)]
    if set(basis)!={(1,0,0),(0,1,0),(0,0,1)}:
        return None
    j=basis[0].index(1)
    if any(x!=y for i,(x,y) in enumerate(zip(a,b)) if i!=j):
        return None
    return j,[F(x) for i,x in enumerate(a) if i!=j],sorted((F(a[j]),F(b[j]))),F(r[0])


def tangent(a,b):
    # Common boundary is constructed analytically. With axial equality
    # take the radius-weighted centre between the two disks. With radial
    # equality take the same centre at the midpoint of the axial overlap.
    x,y=disk(a),disk(b)
    if x is None or y is None or x[0]!=y[0]:
        return False
    d=sum((i-j)**2 for i,j in zip(x[1],y[1]))
    r=(x[3]+y[3])**2
    low=max(x[2][0],y[2][0])
    high=min(x[2][1],y[2][1])
    return low<=high and d<=r and (low==high or d==r)


def roots(primitives,owners):
    groups=[[i for i,p in enumerate(primitives) if p["owner"]==key] for key in owners]
    need(all(groups),"missing owner")
    for ids in product(*groups):
        lo=tuple(max(primitives[i]["lo"][a] for i in ids) for a in range(3))
        hi=tuple(min(primitives[i]["hi"][a] for i in ids) for a in range(3))
        yield ids,lo,hi


def cover(primitives,owners):
    from collections import deque
    pending=deque()
    counts=dict(total=0,disjoint=0,roots=0,nodes=0,excluded=0,tangent=0,blocked=0,split=0)
    for ids,lo,hi in roots(primitives,owners):
        counts["total"]+=1
        if any(a>b for a,b in zip(lo,hi)):
            counts["disjoint"]+=1
        else:
            pending.append((ids,lo,hi,0))
            counts["roots"]+=1
    while pending and counts["nodes"]<16384:
        ids,lo,hi,depth=pending.popleft()
        counts["nodes"]+=1
        if any(outside(primitives[i],lo,hi) for i in ids):
            counts["excluded"]+=1
            continue
        if depth==0 and len(ids)==2 and tangent(*(primitives[i] for i in ids)):
            counts["tangent"]+=1
            continue
        # A strict midpoint makes a claimed gap/tangency impossible.
        # Do not publish this point as a new candidate.
        center=tuple(float((F(x)+F(y))/2) for x,y in zip(lo,hi))
        if all(interior(primitives[i],center) for i in ids):
            counts["blocked"]+=1
            continue
        k=max(range(3),key=lambda j:F(hi[j])-F(lo[j]))
        mid=float((F(lo[k])+F(hi[k]))/2)
        if depth==48 or not lo[k]<mid<hi[k]:
            counts["blocked"]+=1
            continue
        counts["split"]+=1
        pending.append((ids,lo,hi[:k]+(mid,)+hi[k+1:],depth+1))
        pending.append((ids,lo[:k]+(mid,)+lo[k+1:],hi,depth+1))
    counts["pending"]=len(pending)
    need(counts["roots"]+counts["split"]==counts["excluded"]+counts["tangent"]+
         counts["blocked"]+len(pending),"incomplete accounting")
    kind="unknown" if pending or counts["blocked"] else "tangent" if counts["tangent"] else "gap"
    return kind,counts


def verify(primitives,owners,record,distance):
    need(len(owners)>=2 and len(set(owners))==len(owners),"owners")
    if "owners" in record:
        need(tuple(record["owners"])==tuple(owners),"owner mismatch")
    groups=[[p for p in primitives if p["owner"]==key] for key in owners]
    need(all(groups),"missing owner")
    need(isinstance(record,dict) and {"kind","point","indices","values"}<=record.keys(),"format")
    kind=record["kind"]
    point,indices,values=(record[k] for k in ("point","indices","values"))
    if kind!="overlap":
        need(kind in ("gap","unknown","tangent") and point is indices is values is None,"false evidence")
        if kind!="unknown":
            need(cover(primitives,owners)[0]==kind,"unproved exclusion")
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
