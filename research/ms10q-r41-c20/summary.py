"""Summarise the three completed replay tables without source geometry."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import os

out = {}
for run in ("control","extract","overlay"):
    raw = (Path(os.environ["BUILD_ROOT"])/run/"result.json").read_bytes()
    rows = json.loads(raw)
    assert len(rows)==len({(r["profile"],r["sin"],r["phase"]) for r in rows})==24
    counts = Counter(r["stage"] for r in rows)
    passed = Counter(r["profile"] for r in rows if r["stage"]=="pass")
    refusals = Counter(r["reason"].split(" hits=")[0] for r in rows if "reason" in r)
    out[run] = dict(sha256=hashlib.sha256(raw).hexdigest(),stages=counts,
                    passed=passed,refusals=refusals,
                    short=[{k:v for k,v in r.items() if k not in ("digest","reason")}
                           for r in rows if r["profile"]=="short"])
print(json.dumps(out,sort_keys=True,indent=2))
