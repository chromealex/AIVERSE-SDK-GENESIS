"""Join C14's paired measurements without rerunning the long series."""
from collections import Counter
import csv
import gzip
import json
from pathlib import Path
import subprocess
from audit import summary
from morphospace.q1 import require

SOURCE="df51734f5cc8ee929d417241c18bbf35e0868174:research/ms10q-events-baseline/paired.csv"
ROOT=Path(__file__).parent


def reconcile(rows,table):
    require(summary(rows)==json.loads((ROOT/"audit.json").read_text()),"summary")
    labels=("pair","seed","t14")
    def key(r):
        return tuple(int(r[k]) for k in labels)
    other={key(r):r for r in table}
    require(len(other)==len(table)==len(rows),"paired roster")
    counts=Counter()
    for r in rows:
        v=other.pop(key(r))
        require(r["original"]==bool(int(v["old"])) and r["parts"]==int(v["v2_parts"])
                and r["D"]==float(v["v2_D_m"]) and r["limit"]==float(v["v2_limit_m"])
                and r["limit"]==max(.00002,.00002*r["D"]),"measurement")
        status="fail" if r["h"]<r["limit"] else "pass"
        require(status==v["v2_preflight"]==("fail" if r["error"] else "pass"),"refusal")
        counts[str(r["seed"])+"."+v["old"]+"."+v["v1_preflight"]+"."+status]+=1
    return counts


if __name__=="__main__":
    with gzip.open(ROOT/"audit.jsonl.gz") as f:
        rows=list(map(json.loads,f))
    table=list(csv.DictReader(subprocess.check_output(["git","show",SOURCE],text=True).splitlines()))
    result=reconcile(rows,table)
    bad=next(r for r in rows if r["error"])
    for mutation in (rows[:-1],rows+[bad],[{**r,"error":None} if r is bad else r for r in rows],
                     [{**r,"limit":0} if r is bad else r for r in rows]):
        try:
            reconcile(mutation,table)
        except ValueError:
            continue
        raise ValueError("missed substitution")
    print(json.dumps(result,sort_keys=True,indent=2))
