"""Post-freeze pair audit without package generation."""
import os
import sys
import json
from pathlib import Path
from collections import Counter
from trial import cases
from morphospace import q1
from morphospace.r4 import contacts, field, union
from proof import verify

mode = sys.argv[1]
root = Path(os.environ["BUILD_ROOT"])
assert Path(contacts.__file__).resolve()==root/mode/"morphospace/r4/contacts.py"
state = root/("control-"+os.environ["PYTHONHASHSEED"])
jobs = list(cases())
assert len(jobs)==6
ledger = []
counts = Counter()
for _,_,plan,_,_ in jobs:
    before = q1.digest(plan)
    prim = field.prepare(plan)
    pairs = [(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
    for pair,row in zip(pairs,union.diagnose(plan,prim),strict=True):
        assert tuple(row["owners"])==pair
        assert row["kind"] in ("overlap","gap","tangent","unknown")
        if mode=="r42":
            assert verify(prim,pair,row,field.distance)
            counts[row["kind"],row["proof"]["reason"]]+=1
        ledger.append([q1.digest((before,pair)),row["kind"],q1.digest(row),
                       q1.digest([row[f] for f in ("indices","point","values")])])
    assert before==q1.digest(plan)
assert len(ledger)==109
print("digest",q1.digest(ledger))
if mode=="r41":
    assert Counter(row[1] for row in ledger)==dict(overlap=100,unknown=9)
    state.write_text(json.dumps(ledger))
else:
    transitions = Counter()
    changed = 0
    for old,new in zip(json.loads(state.read_text()),ledger,strict=True):
        assert old[0]==new[0]
        transitions[old[1],new[1]]+=1
        changed += old[1]=="overlap" and old[3]!=new[3]
    print("transitions",sorted(transitions.items()))
    print("old witnesses changed or lost",changed)
    print("reasons",sorted(counts.items()))
