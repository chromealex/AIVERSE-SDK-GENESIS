"""Exact join to frozen C25 offline results and R1 control."""
from pathlib import Path
import gzip,json,subprocess
root=Path(__file__).parent
def index(raw):
    rows=list(map(json.loads,gzip.decompress(raw).splitlines()))
    result={(r["seed"],r["pair"],r["t14"]):r for r in rows}
    if len(result)!=len(rows) or len(rows)!=12046:
        raise ValueError("coverage")
    return result
source="f87b64d0:research/ms10q-relative-c25/paired.jsonl.gz"
other=index(subprocess.check_output(["git","show",source]))
base=index((root.parent/"ms10q-repair-c17/audit.jsonl.gz").read_bytes())
rows=index((root/"audit.jsonl.gz").read_bytes())
for k,r in rows.items():
    c=other[k]
    if (r["original"]!=c["original"] or ("event" in c)!=("persistent" in r) or
        any(r[field]!=x for field,x in c["e2"].items()) or
        any(base[k][field]!=x for field,x in c["e1"].items()) or r["old"]!=base[k]["sha256"]):
        raise ValueError("owner mismatch")
print("exact paired rows",len(rows),"E2 violations",sum(bool(r["error"]) for r in rows.values()))
