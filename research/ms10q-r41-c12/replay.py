"""Only after staging the frozen C23 candidate. No export or mesh generation."""
from collections import Counter
import control_contacts
from trial import cases
from morphospace import q1
from morphospace.r4 import field, contacts, union
from proof import verify

counts = Counter()
records = []
jobs = list(cases())
assert len(jobs)==6
for _,_,body,_,_ in jobs:
    before = q1.digest(body)
    prim = field.prepare(body)
    old = control_contacts.prepare(prim,field.distance)
    classify = contacts.prepare(prim)
    pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
    rows = union.diagnose(body,prim)
    for pair,row in zip(pairs,rows,strict=True):
        result = classify(pair)
        assert row==dict(result,owners=pair)
        assert verify(prim,pair,result,field.distance)
        original = old(pair)
        if original["kind"]!="unknown":
            assert original==result
        counts[original["kind"],result["kind"]]+=1
    records.append(rows)
    assert before==q1.digest(body)
assert counts["overlap","overlap"]==92 and counts.total()==109
print("jobs",len(jobs),"verified",counts.total(),sorted(counts.items()))
print("digest",q1.digest(records))
