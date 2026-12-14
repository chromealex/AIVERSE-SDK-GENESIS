"""Independent analytical controls. Test overlap and refusal separately."""
from collections import Counter
from copy import deepcopy
from math import isfinite
from unittest.mock import patch

from cases import cases, inside
from morphospace.q1 import require
from pinned import control, install

PAIR = ("a0","a1")


def reject(call):
    try:
        call()
    except ValueError:
        return
    raise AssertionError("unrefused invalid input")


def inject(r,row):
    # Corrupt only the first classify response. C12 replay must remain genuine.
    original = r.contacts.prepare
    first = True
    def once(*args,**kwargs):
        nonlocal first
        if first:
            first = False
            return lambda pair:row
        return original(*args,**kwargs)
    return patch.object(r.contacts,"prepare",side_effect=once)


def rounded(r, current):
    _, plan, _ = next(row for row in cases() if row[0]=="rounded")
    prim = r.field.prepare(plan)
    p = (.1,.2,0.)
    values = tuple(r.field.distance(t,p) for t in prim)
    require(max(values)<0 and not any(inside(part,p) for part in plan["parts"]),
            "rounded sign control")
    fake = dict(kind="overlap",point=p,indices=(0,1),values=values)
    if current:
        for t in prim:
            w = r.field.witness(t,p)
            require(w["kind"]=="unknown" and w["lower"]<=0<=w["upper"] and
                    not r.field.interior(t,p),"false C6 interior")
        fake["proof"] = r.contacts.prepare(prim)(PAIR)["proof"]
    with inject(r,fake):
        call = lambda:r.union.checked(plan,prim)
        if current:
            reject(call)
        else:
            call()
    print("rounded tangent: two binary64 negatives",values[0],
          "forgery refused" if current else "injected record admitted by old gate")


def analytic(r,current):
    counts = Counter()
    for name,plan,expected in cases():
        prim = r.field.prepare(plan)
        classify = r.contacts.prepare(prim)
        for owners in (PAIR,PAIR[::-1]):
            row = classify(owners)
            kind = row["kind"]
            counts[expected,kind] += 1
            require(kind=="unknown" or kind==("tangent" if expected=="touch" else expected),
                    "false classification "+name)
            if name in ("nested","coincident","cross","far"):
                require(kind==expected,"positive or separation control")
            if kind=="overlap":
                point = row["point"]
                require(len(point)==3 and all(map(isfinite,point)) and
                        all(inside(p,point) for p in plan["parts"]),"false interior")
                for owner,i,value in zip(owners,row["indices"],row["values"],strict=True):
                    require(prim[i]["owner"]==owner and value==r.field.distance(prim[i],point)<0,
                            "witness mismatch")
            else:
                require(all(row[k] is None for k in ("point","indices","values")),
                        "nonpositive witness")
            if current:
                require(r.contacts.verify(prim,owners,row) is True,"proof replay")
        if expected!="overlap":
            reject(lambda:r.union.checked(plan,prim))
    print("exact vs classified",dict(counts))


def faults(r):
    _,plan,_ = next(row for row in cases() if row[0]=="cross")
    prim = r.field.prepare(plan)
    classify = r.contacts.prepare(prim)
    row = classify(PAIR)
    require(row["kind"]=="overlap","control")
    r.union.checked(plan,prim)
    reject(lambda:classify(("a0","absent")))
    reject(lambda:classify(("a0","a0")))
    reject(lambda:r.union.checked(plan,prim[:1]))
    reject(lambda:r.contacts.verify(prim,PAIR[::-1],row))
    for k,v in (("sha256","0"*64),("nodes",-1),("depth",49),("reason","fake")):
        bad = deepcopy(row)
        bad["proof"][k] = v
        reject(lambda:r.contacts.verify(prim,PAIR,bad))
    for k,v in (("point",(0.,0.,0.)),("indices",(1,0)),("values",(-1.,-1.))):
        reject(lambda:r.contacts.verify(prim,PAIR,dict(row,**{k:v})))
    bad = deepcopy(row)
    bad["proof"]["sha256"] = "0"*64
    with inject(r,bad):
        reject(lambda:r.union.checked(plan,prim))
    print("missing owners, malformed certificates and forged admission refused")


if __name__=="__main__":
    r = install(control())
    rounded(r,False)
    analytic(r,False)


def omitted(r):
    from cases import part
    # The first primitive pair has disjoint boxes. Only the later source
    # has a strict positive contact. Reusing the prefix proof is invalid.
    pieces = r.field.prepare(dict(parts=[part(0),part(1,.5)]))
    later = r.field.prepare(dict(parts=[part(0),part(1,.125)]))[1]
    stale = r.contacts.prepare(pieces)(PAIR)
    require(stale["kind"]=="gap","prefix control")
    all_pieces = pieces+[later]
    complete = r.contacts.prepare(all_pieces)(PAIR)
    require(complete["kind"]=="overlap" and tuple(complete["indices"])==(0,2),
            "missed late pair")
    reject(lambda:r.contacts.verify(all_pieces,PAIR,stale))
    reject(lambda:r.contacts.verify(pieces,PAIR,complete))
    print("omitted primitive pair detected in both directions")


def roster(r):
    from cases import part
    plan = dict(parts=[part(0),part(1,.5),part(2,.125)])
    prim = r.field.prepare(plan)
    log = []
    reject(lambda:r.union.checked(plan,prim,report=log))
    require([x["kind"] for x in log]==["gap","overlap"],"truncated report")
    # Replay the second edge under the first pair and retain both diagnoses.
    row = r.contacts.prepare(prim)(("a0","a2"))
    log = []
    with inject(r,row):
        reject(lambda:r.union.checked(plan,prim,report=log))
    require([x["kind"] for x in log]==["invalid","overlap"],"foreign proof")
    print("foreign certificate refused, complete diagnostics")
