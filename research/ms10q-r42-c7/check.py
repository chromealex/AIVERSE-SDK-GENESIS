"""Offline synthetic integrity checks on the assembled C23 overlay."""
from copy import deepcopy
import json
from unittest.mock import patch
from morphospace import q1
from morphospace.r4 import contacts, field, union


def bar(name, y, parent="root"):
    return dict(id=name, parent=parent, points=[[-1,y,0],[1,y,0]],
                radii=[[.5,.5],[.5,.5]], color=[.25,.25,.25,1.])


def refused(plan, prim):
    report = []
    try:
        union.checked(plan, prim, report=report)
    except ValueError as exc:
        assert report and str(exc)=="contact "+next(r["kind"] for r in report
                                                   if r["kind"]!="overlap")
        return report
    raise AssertionError("invalid contact accepted")


def check():
    root = bar("root",0,None)
    plan = dict(parts=[root,bar("near",.25),bar("next",.5)])
    prim = field.prepare(plan)
    report = []
    valid = union.checked(plan,prim,report=report)
    assert valid.contacts==tuple(report)==union.diagnose(plan,prim)
    assert all(r["kind"]=="overlap" for r in report)
    for row in report:
        assert contacts.verify(prim,row["owners"],json.loads(json.dumps(row))) is True
    before = q1.digest(plan)
    raw = union.prepare(prim)
    for p in ((0,0,0),(0,.125,0),(0,.25,0),(0,1,0),(1,0,0)):
        assert raw.witness(p)==valid.witness(p) and valid(p)==raw(p)
        d,i,key = min((field.distance(r,p),i,r["owner"]) for i,r in enumerate(prim))
        assert valid.witness(p)[:3]==(d,key,i)
    assert raw.witness((0,.125,0))[3]==0
    mixed = dict(parts=[root,bar("far",4),bar("touch",1),bar("last",.25)])
    rows = field.prepare(mixed)
    outcomes = refused(mixed,rows)
    assert tuple(outcomes)==union.diagnose(mixed,rows)
    kinds = [r["kind"] for r in outcomes]
    assert kinds[0]=="gap" and kinds[1] in ("tangent","unknown") and kinds[2]=="overlap"
    for r in outcomes:
        assert contacts.verify(rows,r["owners"],r)
    # Cross-axis tangent is outside the C12 analytic identity.
    maybe = bar("uncertain",1)
    maybe["points"] = [[0,1,-1],[0,1,1]]
    hard = dict(parts=[root,maybe,bar("later",.25)])
    unresolved = refused(hard,field.prepare(hard))
    assert [r["kind"] for r in unresolved]==["unknown","overlap"], unresolved[0]["kind"]
    print("uncertified",unresolved[0]["proof"]["reason"],unresolved[0]["proof"]["nodes"])
    chain = dict(parts=[root,bar("a",.75,None),bar("b",1.5,None)])
    union.checked(chain,field.prepare(chain))
    chain["parts"][2] = bar("b",4,None)
    try:
        union.checked(chain,field.prepare(chain))
    except ValueError as exc:
        assert str(exc)=="contact gap"
    else:
        raise AssertionError("disconnected roots")
    classify = contacts.prepare(prim,field.distance)
    base = classify(("root","near"))
    proof = base["proof"]
    bad = [dict(base,**change) for change in (
        dict(point=(0,0,0),values=(0.,0.)), dict(point=(0,float("nan"),0)),
        dict(indices=(1,0)),dict(indices=(False,1)),dict(indices=(-1,1)),
        dict(values=(-1,-1)),dict(values=(0,0)),dict(kind="unknown"),
        dict(owners=["near","root"]),dict(proof=None))]
    bad.extend(dict(base,proof=dict(proof,**change)) for change in (
        dict(nodes=-1),dict(nodes=True),dict(nodes=16385),dict(depth=49),
        dict(reason=""),dict(reason="bogus"),dict(sha256="0"*64),
        dict(sha256="z"*64)))
    bad.extend({k:v for k,v in base.items() if k!=key}
               for key in ("proof","indices","values","point","kind"))
    for forged in bad:
        def inject(pair):
            return deepcopy(forged) if pair[1]=="near" else classify(pair)
        # Keep C12 verification independent of the injected classifier.
        original = contacts.prepare
        def factory(*args,**kwargs):
            if factory.first:
                factory.first = False
                return inject
            return original(*args,**kwargs)
        factory.first = True
        with patch.object(contacts,"prepare",factory):
            got = refused(plan,prim)
        assert [r["kind"] for r in got]==["invalid","overlap"]
        assert got[1]==report[1]
    # Isolate C7's own sign guard by simulating an erroneously permissive verifier.
    witness = field.witness(prim[0],base["point"])
    for change in (dict(upper=0.),dict(margin=0.),dict(kind="unknown"),
                   dict(lower=float("-inf")),dict(value=-99.)):
        with patch.object(contacts,"prepare",return_value=classify_proxy(report)), \
             patch.object(contacts,"verify",return_value=True), \
             patch.object(field,"witness",return_value=dict(witness,**change)):
            assert refused(plan,prim)[0]["kind"]=="invalid"
    assert q1.digest(plan)==before
    print(json.dumps(dict(mixed=kinds,forgeries=len(bad),sign_guards=5,
                          later_records=len(bad),owner_checks=5),sort_keys=True))


def classify_proxy(rows):
    return lambda pair: next(r for r in rows if r["owners"]==tuple(pair))


if __name__=="__main__":
    check()
