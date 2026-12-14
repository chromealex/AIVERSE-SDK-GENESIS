"""Observe only the six frozen calls without suppressing any native refusal."""
from collections import Counter
from copy import deepcopy
from unittest.mock import patch
from morphospace.r4 import extract, attribution
from audit24 import inspect
import probe

counts = Counter()
contacts = Counter()


def observe(stage, mesh, **kw):
    try:
        inspect(mesh,**kw)
    except ValueError:
        counts[stage+" invalid"] += 1
    else:
        counts[stage+" verified"] += 1


original_extract,original_assign = extract.extract,attribution.assign


def extracted(*args, **kw):
    mesh = original_extract(*args,**kw)
    observe("extracted",mesh)
    return mesh


def assigned(plan,raw,sample):
    source = deepcopy(raw)
    mesh = original_assign(plan,raw,sample)
    observe("assigned",mesh,source=source,parents={p["id"]:p["parent"] for p in plan["parts"]})
    return mesh


jobs = list(probe.cases())
assert len(jobs)==6
with patch.object(extract,"extract",extracted), patch.object(attribution,"assign",assigned):
    for job in jobs:
        row = probe.measure(*job)
        contacts.update(row["contacts"])
        counts["stop "+row["stats"]["stage"]] += 1
assert contacts["overlap_overlap"]==92 and sum(contacts.values())==109
print(dict(sorted(counts.items())),dict(sorted(contacts.items())))
assert not any("invalid" in k for k in counts)
