"""Run from the root with the C23 frozen overlay on PYTHONPATH."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys
from check import read, certificate
from morphospace import q1, r4
from morphospace.r4 import union, field, contacts


def replay(freeze):
    folder = "research/ms10q-r41-c23/"
    read(freeze,folder+"FREEZE.md")
    pins = json.loads(read(freeze,folder+"pins.json"))
    for mod in (union,contacts):
        path = "morphospace/r4/"+mod.__name__.split(".")[-1]+".py"
        assert hashlib.sha256(Path(mod.__file__).read_bytes()).hexdigest()==pins[path][1]
    import control_contacts
    from trial import cases
    verify = certificate()
    jobs = list(cases())
    assert len(jobs)==6
    edges = Counter()
    plans = Counter()
    for _,_,plan,slots,_ in jobs:
        before = q1.digest(plan)
        r4._start(plan,slots,{})
        prim = field.prepare(plan)
        r4.config(prim)
        original = control_contacts.prepare(prim,field.distance)
        report = []
        try:
            sample = union.checked(plan,prim,report=report)
        except ValueError as exc:
            assert str(exc) in ("contact gap","contact unknown")
            plans[str(exc)] += 1
        else:
            assert sample.contacts==tuple(report)
            plans["checked"] += 1
        assert tuple(report)==union.diagnose(plan,prim)
        pairs = [(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
        for pair,row in zip(pairs,report,strict=True):
            assert row["owners"]==pair
            old = original(pair)
            edges[old["kind"]+" -> "+row["kind"]] += 1
            if old["kind"]=="overlap":
                assert all(row[k]==v for k,v in old.items())
            assert verify(prim,pair,row,field.distance)
        assert before==q1.digest(plan)
    assert sum(edges.values())==109 and edges["overlap -> overlap"]==92
    assert sum(n for k,n in edges.items() if k.startswith("unknown"))==17
    print(json.dumps(dict(edges=edges,plans=plans),sort_keys=True))


if __name__=="__main__":
    replay(sys.argv[1])
