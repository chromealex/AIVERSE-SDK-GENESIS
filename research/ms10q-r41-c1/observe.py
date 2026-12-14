"""Separate diagnostic replay through the tree only. Aggregate without labels."""
from collections import Counter
import json
from trial import cases
from morphospace.r4 import field, union, refine, lattice, config
import observer
from probe import compare


def run(body):
    prim = field.prepare(body)
    cfg = config(prim)
    stats, cache = {}, {}
    try:
        sample = union.checked(body,prim)
    except ValueError as exc:
        assert str(exc) in ("contact unknown","contact gap")
        return ("contacts",str(exc),0,0,0,0,0)
    value = lattice(cfg,sample,cache)
    try:
        cells = observer.build(cfg,value,refine.prepare(prim,cfg),stats=stats)
    except ValueError as exc:
        assert str(exc) == stats["reason"] and stats["cell"]
        ratio = violations = None
    else:
        report = observer.balance_report(cells,cfg["depth"])
        ratio, violations = report["max_ratio"],report["violations"]
    assert stats["nodes"]<=cfg["max_nodes"] and stats["leaves"]<=cfg["max_leaves"]
    assert cache["samples"]<=cfg["max_samples"]
    return (stats["stage"],stats["reason"],stats["nodes"],stats["leaves"],
            cache["samples"],ratio,violations)


jobs = list(cases())
assert len(jobs)==6
counts = Counter()
links = Counter()
for job in jobs:
    links.update(compare(job[2])[0])
    counts[run(job[2])] += 1
assert links["overlap_overlap"] == 92 and sum(links.values()) == 109
print(json.dumps(dict(links=links, stages=sorted(list(k)+[v] for k,v in counts.items())),
                 sort_keys=True, indent=2))
