"""Compare both complete anonymous C23 evidence streams, including refusals."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys

assert __debug__
pin = "817a032ae037895a2455183b1dc7fa4b282c65ad:research/ms10q-r42-c23/"
report = json.loads(Path(sys.argv[1]).read_text())
for name,n in (("overlap",100), ("unknown",9)):
    raw = subprocess.check_output(["git","show",pin+"former"+name.title()+".jsonl"])
    assert hashlib.sha256(raw).hexdigest()==report["journals"][name]
    rows = list(map(json.loads,raw.splitlines()))
    assert len(rows)==n and all(r["previous"]==name for r in rows)
    for row in rows:
        p = row["proof"]
        if p["reason"]=="budget":
            assert p["nodes"]==16384 and row["current"]=="unknown"
summary = json.loads(subprocess.check_output(["git","show",pin+"summary.json"]))
assert summary["transitions"]==report["transitions"]
assert summary["refusals"]["contact unknown"]==report["blocked"]
print("C23 journals matched, 109 queries")
