"""Rebuild the C12 stream from C6 primitives, without querying C12."""
from collections import Counter,deque
from fractions import Fraction as F
from hashlib import sha256
from itertools import product,islice
import json
from morphospace.r4 import field
from proof import roots,need,outside,tangent,disk,interior
import schedule41


def encode(v):
    if isinstance(v,(tuple,list)):
        return [encode(x) for x in v]
    if type(v) is float:
        return v.hex()
    return v


def point_of_contact(p,q):
    if not tangent(p,q):
        return None
    j,u,a,r=disk(p)
    _,v,b,s=disk(q)
    result=[str(x+r*(y-x)/(r+s)) for x,y in zip(u,v)]
    result.insert(j,str((max(a[0],b[0])+min(a[1],b[1]))/2))
    return result


def check(prims,owners,row):
    """Return anonymous coverage counts. Recompute all positive decisions."""
    h=sha256()
    stats=Counter()
    def event(*items):
        h.update((json.dumps(encode(items),separators=(",",":"))+"\n").encode("ascii"))

    event("owners",owners)
    groups=[[] for _ in owners]
    for i,p in enumerate(prims):
        if p["owner"] in owners:
            event("source",i,p["owner"],p["lo"],p["hi"],p["radius"],p["_data"])
            groups[owners.index(p["owner"])].append((i,p["lo"],p["hi"]))
    todo=deque()
    def end(kind,why,idx=None,point=None,values=None):
        event("end",kind,why,stats["nodes"],stats["depth"],len(todo))
        proof=dict(reason=why,nodes=stats["nodes"],depth=stats["depth"],sha256=h.hexdigest())
        need(row["kind"]==kind and row["proof"]==proof,"transcript")
        for key,val in (("point",point),("indices",idx),("values",values)):
            need(encode(row[key])==encode(val),"record")
        if "owners" in row:
            need(tuple(row["owners"])==tuple(owners),"owner order")
        stats["pending"]=len(todo)
        if why in ("exact","cover","budget","collapse","depth","cell"):
            need(stats["roots"]+stats["split"]==stats["excluded"]+stats["tangent"]+
                 stats["blocked"]+int(why=="cell")+len(todo),"incomplete cover")
        return stats

    def sign(ids,p,stage=None):
        values=tuple(field.distance(prims[i],p) for i in ids)
        ok=all(v<0 for v in values) and all(field.interior(prims[i],p) for i in ids)
        if ok:
            need(all(interior(prims[i],p) for i in ids),"unproved sign")
            need(all(all(l<x<r for l,x,r in zip(prims[i]["lo"],p,prims[i]["hi"]))
                     for i in ids),"witness outside support")
        if stage:
            event(stage,ids,p,values,ok)
        return values if ok else None

    boxes=[]
    for ids,l,r in roots(prims,owners):
        stats["pairs"]+=1
        if any(a>b for a,b in zip(l,r)):
            stats["disjoint"]+=1
        else:
            boxes.append((ids,l,r))
    stats["roots"]=len(boxes)
    if not boxes:
        return end("gap","supports")
    for ids,l,r in boxes:
        if all(a<b for a,b in zip(l,r)):
            axes=[list(dict.fromkeys(float(F(a)+i*(F(b)-F(a))/4) for i in (2,1,3)))
                  for a,b in zip(l,r)]
            for p in product(*axes):
                if all(a<x<b for a,x,b in zip(l,p,r)):
                    values=sign(ids,p,"scan")
                    if values:
                        return end("overlap","scan",ids,p,values)
    # R4.1 controls only the additional probe order, never any status.
    for ids,p in islice(schedule41._extra(prims,groups),4096):
        stats["extra"]+=1
        values=sign(ids,p,"extra")
        if values:
            return end("overlap","extra",ids,p,values)
    for ids,l,r in boxes:
        event("root",ids,l,r)
        todo.append((ids,l,r,0))
    reason=None
    while todo and stats["nodes"]<16384:
        ids,l,r,d=todo.popleft()
        stats["nodes"]+=1
        stats["depth"]=max(stats["depth"],d)
        lower=tuple(field.bounds(prims[i],l,r)[0] for i in ids)
        cell=("cell",ids,d,l,r,lower)
        if max(lower)>0:
            for i,v in zip(ids,lower):
                if v>0:
                    need(outside(prims[i],l,r),"unconfirmed strict exclusion")
            stats["excluded"]+=1
            event(*cell,"exclude",None)
            continue
        p=tuple(float((F(a)+F(b))/2) for a,b in zip(l,r))
        values=sign(ids,p)
        if values:
            event(*cell,"inside",(p,values))
            return end("overlap","cell",ids,p,values)
        contact=point_of_contact(*(prims[i] for i in ids)) if d==0 and len(ids)==2 else None
        if contact:
            event(*cell,"tangent",contact)
            stats["tangent"]+=1
            continue
        j=max(range(3),key=lambda i:F(r[i])-F(l[i]))
        if d==48 or not l[j]<p[j]<r[j]:
            cause="depth" if d==48 else "collapse"
            event(*cell,cause,None)
            reason=reason or cause
            stats["blocked"]+=1
            continue
        event(*cell,"split",(j,p[j]))
        stats["split"]+=1
        todo.extend(((ids,l,r[:j]+(p[j],)+r[j+1:],d+1),
                     (ids,l[:j]+(p[j],)+l[j+1:],r,d+1)))
    if todo or reason:
        return end("unknown","budget" if todo else reason)
    return end("tangent","exact") if stats["tangent"] else end("gap","cover")
