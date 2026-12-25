"""Reconstruct C12 transcripts from C6 values and the frozen R4.1 probe schedule."""
from collections import deque
from fractions import Fraction
import hashlib
from itertools import product,islice
import json
from certificates import need


def encode(value):
    if isinstance(value,(tuple,list)):
        return [encode(x) for x in value]
    if type(value) is float:
        return value.hex()
    return value


def centre(x,y):
    return float((Fraction(x)+Fraction(y))/2)


def replay(field,schedule,records,owners):
    transcript=hashlib.sha256()
    def event(*args):
        line=json.dumps(encode(args),ensure_ascii=True,separators=(",",":"))
        transcript.update((line+"\n").encode("ascii"))

    queue=deque()
    nodes=depth=0
    def end(kind,reason,hit=(None,None,None)):
        event("end",kind,reason,nodes,depth,len(queue))
        return dict(kind=kind,indices=hit[0],point=hit[1],values=hit[2],
                    proof=dict(reason=reason,nodes=nodes,depth=depth,sha256=transcript.hexdigest()))

    event("owners",owners)
    groups=[[] for _ in owners]
    for i,r in enumerate(records):
        if r["owner"] in owners:
            event("source",i,r["owner"],r["lo"],r["hi"],r["radius"],r.get("_data"))
            groups[owners.index(r["owner"])].append((i,r["lo"],r["hi"]))
    need(len(owners)==2 and all(groups),"missing support")
    roots=[]
    for a,b in product(*groups):
        lo=tuple(map(max,a[1],b[1]))
        hi=tuple(map(min,a[2],b[2]))
        if all(x<=y for x,y in zip(lo,hi)):
            roots.append(((a[0],b[0]),lo,hi))

    def probes():
        for ids,lo,hi in roots:
            if all(x<y for x,y in zip(lo,hi)):
                for p in product(*(schedule._probes(x,y) for x,y in zip(lo,hi))):
                    if all(x<t<y for x,t,y in zip(lo,p,hi)):
                        yield "scan",ids,p
        for ids,p in islice(schedule._extra(records,groups),4096):
            yield "extra",ids,p

    def inspect(ids,p):
        vals=tuple(field.distance(records[i],p) for i in ids)
        passed=max(vals)<0 and all(field.interior(records[i],p) for i in ids)
        return vals,passed

    for source,ids,p in probes():
        vals,ok=inspect(ids,p)
        event(source,ids,p,vals,ok)
        if ok:
            return end("overlap",source,(ids,p,vals))
    if not roots:
        return end("gap","supports")
    for ids,lo,hi in roots:
        event("root",ids,lo,hi)
        queue.append((ids,lo,hi,0))
    tangent=False
    unresolved=None
    while queue and nodes<16384:
        ids,lo,hi,h=queue.popleft()
        nodes+=1
        depth=max(depth,h)
        lower=tuple(field.bounds(records[i],lo,hi)[0] for i in ids)
        def cell(action,detail=None):
            event("cell",ids,h,lo,hi,lower,action,detail)
        if max(lower)>0:
            cell("exclude")
            continue
        p=tuple(map(centre,lo,hi))
        values,ok=inspect(ids,p)
        if ok:
            cell("inside",(p,values))
            return end("overlap","cell",(ids,p,values))
        if h==0:
            point=touch([records[i]["_data"] for i in ids])
            if point is not None:
                cell("tangent",point)
                tangent=True
                continue
        axis=max(range(3),key=lambda j:Fraction(hi[j])-Fraction(lo[j]))
        mid=p[axis]
        if h>=48 or not lo[axis]<mid<hi[axis]:
            reason="depth" if h>=48 else "collapse"
            cell(reason)
            unresolved=unresolved or reason
            continue
        cell("split",(axis,mid))
        queue.append((ids,lo,hi[:axis]+(mid,)+hi[axis+1:],h+1))
        queue.append((ids,lo[:axis]+(mid,)+lo[axis+1:],hi,h+1))
    if queue or unresolved:
        return end("unknown","budget" if queue else unresolved)
    return end("tangent","exact") if tangent else end("gap","cover")


def match(actual,expected):
    need(actual["proof"]==expected["proof"],"transcript mismatch")
    for k in ("kind","point","indices","values"):
        need(encode(actual[k])==encode(expected[k]),"decision mismatch")


def touch(data):
    """Exact common boundary for two coordinate-aligned flat circular products."""
    items=[]
    for a,b,t,u,v,twist,r,s,length,left,right in data:
        if twist or (left,right)!=(None,None) or not (r[0]==r[1]==s[0]==s[1]>0):
            return None
        axes=[]
        for direction in (t,u,v):
            nonzero=[i for i,x in enumerate(direction) if x]
            if len(nonzero)!=1 or abs(direction[nonzero[0]])!=1:
                return None
            axes.extend(nonzero)
        j=axes[0]
        if len(set(axes))!=3 or any(a[i]!=b[i] for i in axes[1:]) or (b[j]-a[j])*t[j]<=0:
            return None
        items.append((j,list(map(Fraction,a)),Fraction(r[0]),sorted(map(Fraction,(a[j],b[j])))))
    (j,a,r,(l,h)),(k,b,s,(m,n))=items
    if j!=k:
        return None
    low,high=max(l,m),min(h,n)
    distance2=sum((x-y)**2 for i,(x,y) in enumerate(zip(a,b)) if i!=j)
    if low>high or distance2>(r+s)**2 or (low!=high and distance2!=(r+s)**2):
        return None
    point=[x+(y-x)*r/(r+s) for x,y in zip(a,b)]
    point[j]=(low+high)/2
    return tuple(map(str,point))
