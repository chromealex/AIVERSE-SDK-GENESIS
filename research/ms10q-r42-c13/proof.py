"""Replay C12's published event encoding using R4.1 probes and a separate FIFO."""
from audit import *
from collections import deque


def encode(x):
    if type(x)==float:
        return x.hex()
    if isinstance(x,(tuple,list)):
        return [encode(y) for y in x]
    return x


def exact(a,b):
    # A supported analytic contact is a product of an axial interval and a disk.
    data=[p["_data"] for p in (a,b)]
    for axis in range(3):
        others=[j for j in range(3) if j!=axis]
        def flat(d):
            p,q,t,u,v,tw,r,s,_,lc,rc=d
            return (not tw and lc is None and rc is None and len(set((*r,*s)))==1 and
                    all(p[j]==q[j] for j in others) and t[axis]*(q[axis]-p[axis])>0 and
                    all(sorted(map(abs,z))==[0,0,1] for z in (t,u,v)) and
                    all(sum(abs(z[j]) for z in (t,u,v))==1 for j in range(3)))
        if not all(map(flat,data)):
            continue
        def parameters(d):
            p,q=d[:2]
            return (*[p[j] for j in others],min(p[axis],q[axis]),max(p[axis],q[axis]),d[6][0])
        x,y=map(parameters,data)
        if cylinder(x,y)!="tangent":
            return None
        r,s=Q(x[-1]),Q(y[-1])
        mid=[(Q(u)*s+Q(v)*r)/(r+s) for u,v in zip(x,y)]
        coords=mid[:2]
        coords.insert(axis,(Q(max(x[2],y[2]))+Q(min(x[3],y[3])))/2)
        return tuple(map(str,coords))


def replay(ps,owners,legacy,field):
    log=hashlib.sha256()
    def event(*args):
        log.update((json.dumps(encode(args),separators=(",",":"))+chr(10)).encode("ascii"))
    event("owners",owners)
    groups={k:[] for k in owners}
    for i,r in enumerate(ps):
        if r["owner"] in groups:
            event("source",i,r["owner"],r["lo"],r["hi"],r["radius"],r["_data"])
            groups[r["owner"]].append((i,r["lo"],r["hi"]))
    need(len(groups)==2 and all(groups.values()),"sources")
    roots=[]
    for pair in itertools.product(*groups.values()):
        ids,lower,upper=zip(*pair)
        a,b=tuple(map(max,*lower)),tuple(map(min,*upper))
        if all(x<=y for x,y in zip(a,b)):
            roots.append((ids,a,b,0))
    todo=deque()
    n=high=0
    def stop(kind,reason,ids=None,p=None,values=None):
        event("end",kind,reason,n,high,len(todo))
        return dict(kind=kind,indices=ids,point=p,values=values,
                    proof=dict(reason=reason,nodes=n,depth=high,sha256=log.hexdigest()))
    if not roots:
        return stop("gap","supports")

    def test(ids,p,phase=None):
        vals=tuple(float(field.distance(ps[i],p)) for i in ids)
        ok=max(vals)<0
        if ok:
            for i,v in zip(ids,vals):
                x=ps[i]
                lo,hi=field.bounds(x,p,p)
                need(lo<=v<=hi,"point enclosure")
                ok &= hi<0 and all(l<t<h for l,t,h in zip(x["lo"],p,x["hi"]))
        if phase:
            event(phase,ids,p,vals,ok)
        return vals if ok else None

    for ids,a,b,_ in roots:
        if all(x<y for x,y in zip(a,b)):
            for p in itertools.product(*(legacy._probes(x,y) for x,y in zip(a,b))):
                if all(l<t<h for l,t,h in zip(a,p,b)) and (vals:=test(ids,p,"scan")):
                    return stop("overlap","scan",ids,p,vals)
    for ids,p in itertools.islice(legacy._extra(ps,list(groups.values())),4096):
        if vals:=test(ids,p,"extra"):
            return stop("overlap","extra",ids,p,vals)
    for ids,a,b,d in roots:
        event("root",ids,a,b)
        todo.append((ids,a,b,d))
    outcomes=[]
    while todo and n<16384:
        ids,a,b,d=todo.popleft()
        n+=1
        high=max(high,d)
        intervals=[field.bounds(ps[i],a,b) for i in ids]
        lower=tuple(x for x,y in intervals)
        prefix=("cell",ids,d,a,b,lower)
        mid=tuple(float((Q(x)+Q(y))/2) for x,y in zip(a,b))
        need(all(l<=field.distance(ps[i],mid)<=u for i,(l,u) in zip(ids,intervals)),"box midpoint enclosure")
        if max(lower)>0:
            event(*prefix,"exclude",None)
            continue
        if vals:=test(ids,mid):
            event(*prefix,"inside",(mid,vals))
            return stop("overlap","cell",ids,mid,vals)
        touch=exact(*(ps[i] for i in ids)) if d==0 else None
        if touch:
            outcomes.append("tangent")
            event(*prefix,"tangent",touch)
            continue
        widths=[Q(h)-Q(l) for l,h in zip(a,b)]
        j=widths.index(max(widths))
        if d>=48 or mid[j] in (a[j],b[j]):
            reason="depth" if d>=48 else "collapse"
            outcomes.append(reason)
            event(*prefix,reason,None)
            continue
        event(*prefix,"split",(j,mid[j]))
        for side in range(2):
            box=[list(a),list(b)]
            box[1-side][j]=mid[j]
            todo.append((ids,tuple(box[0]),tuple(box[1]),d+1))
    if todo:
        return stop("unknown","budget")
    for unresolved in outcomes:
        if unresolved!="tangent":
            return stop("unknown",unresolved)
    return stop("tangent","exact") if outcomes else stop("gap","cover")


def verify(ps,owners,record,legacy,field):
    expected=replay(ps,owners,legacy,field)
    if "owners" in record:
        expected["owners"]=owners
    need(digest(record)==digest(expected),"certificate mismatch")
    return expected
