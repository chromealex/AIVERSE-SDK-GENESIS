"""Run frozen C23 functions, report only aggregate stages and counts."""
from collections import Counter
import json
from probe import cases, measure, q1, r4, ROOT
from pathlib import Path

assert __debug__ and Path(r4.__file__).resolve()==ROOT/"morphospace/r4/__init__.py"
totals=Counter()
stops=Counter()
jobs=list(cases())
assert len(jobs)==6
rows=[]
for job in jobs:
    row=measure(*job)
    rows.append(row)
    totals.update(row["contacts"])
    stops[(row["stats"]["stage"],row.get("refusal","returned"))]+=1
assert totals["overlap_overlap"]==92 and sum(totals.values())==109
print("jobs",len(rows),"links",sum(totals.values()),"exports",sum("glb" in x for x in rows))
print(json.dumps(totals,sort_keys=True))
for (stage,reason),count in sorted(stops.items()):
    print(stage,reason,count)
print("tree entered",sum("tree" in row["entered"] for row in rows))
print("full records digest",q1.digest(rows))
