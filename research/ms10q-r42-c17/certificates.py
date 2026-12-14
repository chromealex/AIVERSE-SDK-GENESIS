"""C17 defensive verification of a primary record, independent of union.checked."""
from math import isfinite
from re import fullmatch


def need(condition, reason):
    if not condition:
        raise ValueError(reason)


def validate(field, primitives, owners, record):
    proof = record["proof"]
    need(tuple(record["owners"]) == owners and len(set(owners)) == 2, "wrong owners")
    need(type(proof["reason"]) is str and proof["reason"], "reason")
    for key,limit in (("depth",48),("nodes",16384)):
        need(type(proof[key]) is int and 0 <= proof[key] <= limit, "budget")
    need(type(proof["sha256"]) is str and fullmatch("[0-9a-f]{64}",proof["sha256"]), "digest")
    kind = record["kind"]
    p,ids,values = (record[k] for k in ("point","indices","values"))
    if kind != "overlap":
        need(kind in ("gap","tangent","unknown"),"unknown classification")
        need(p is None and ids is None and values is None,"spurious witness")
        return None
    need(len(p)==3 and len(ids)==len(values)==2,"shape")
    need(all(type(x) in (float,int) and isfinite(x) for x in p),"nonfinite point")
    margins=[]
    for owner,i,value in zip(owners,ids,values,strict=True):
        need(type(i) is int and 0<=i<len(primitives),"index")
        prim=primitives[i]
        need(prim["owner"]==owner,"primitive owner")
        need(all(lo<x<hi for lo,x,hi in zip(prim["lo"],p,prim["hi"],strict=True)),"open support")
        d=field.distance(prim,p)
        need(type(value) in (int,float) and isfinite(value) and value==d<0,"proxy sign")
        w=field.witness(prim,p)
        low,high=field.bounds(prim,p,p)
        need(low<=d<=high<0 and w["lower"]<=d<=w["upper"]<0,"interval sign")
        need(w["kind"]=="inside" and w["value"]==d and w["margin"]==-w["upper"],"witness")
        need(field.interior(prim,p) is True,"interior")
        margins.append(-high)
    return min(margins)
