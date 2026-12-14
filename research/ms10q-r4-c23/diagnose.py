"""Post-freeze diagnostic of mandatory edges, without constructing any mesh."""
from collections import Counter
import json
from trial import cases
from morphospace.r4 import field, contacts

counts = Counter()
for _, _, plan, _, _ in cases():
    parts = plan["parts"]
    classify = contacts.prepare(field.prepare(plan), field.distance)
    kinds = Counter(classify((p["parent"],p["id"]))["kind"]
                    for p in parts if p["parent"] is not None)
    counts.update(kinds)
    counts["plans"] += 1
    counts["plansWithUnknown"] += int(kinds["unknown"]>0)
    counts["plansWithGap"] += int(kinds["gap"]>0)
print(json.dumps(counts,sort_keys=True))
