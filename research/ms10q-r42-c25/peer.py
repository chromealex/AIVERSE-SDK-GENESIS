"""Cross-check the anonymous C23 multiset, preserving multiplicities."""
from replay import cases, field, contacts, digest, need, Counter, Path, json
from subprocess import check_output
import os

base="817a032ae037895a2455183b1dc7fa4b282c65ad:research/ms10q-r42-c23/"
expected=Counter()
for name in ("formerUnknown","formerOverlap"):
    lines=check_output(["git","show",base+name+".jsonl"]).splitlines()
    expected.update(digest(json.loads(line)) for line in lines)

old=json.loads((Path(os.environ["BUILD_ROOT"])/"old1.json").read_text())["rows"]
actual=Counter()
for plan in cases():
    classify=contacts.prepare(field.prepare(plan))
    for part in plan["parts"]:
        if part["parent"] is None:
            continue
        owners=(part["parent"],part["id"])
        previous,witness=old.pop(digest([digest(plan),owners]))
        row=classify(owners)
        summary=dict(previous=previous,current=row["kind"],proof=row["proof"])
        if previous=="overlap":
            summary["sameWitness"]=witness==digest([row[k] for k in ("point","indices","values")])
        actual[digest(summary)]+=1
need(not old and actual==expected and sum(actual.values())==109,"peer mismatch")
print("C23 multiset 109/109")
