"""Sequential follow-up only for exports with final bytes. No settings from outcomes."""
import hashlib
import json
import platform
import statistics
import subprocess
import sys
from pathlib import Path
import morphospace as m
from morphospace.q1 import require
import budget


def main():
    directory=Path(sys.argv[1])
    selected=[json.loads(line) for line in (directory/"q1-references-0.jsonl").read_text().splitlines()]
    require(len(selected)==28 or (len(selected)==2 and all("metrics" in r for r in selected)),"reference log")
    files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    result=dict(python=platform.python_version(),system=platform.system(),machine=platform.machine(),
                compiler=subprocess.check_output(["c++","--version"],text=True).splitlines()[0],
                flags="-O1 -DNDEBUG",warmups=1,concurrent_system_load=True,rows=[])
    for row in selected:
        # A failed export has no measurable end-to-end GLB time.
        if "sha256" not in row:
            continue
        vector=m.read(files[row["case"]])
        seed=row["seed"]
        reference=None
        for mode in (0,1):
            trials=budget.measure(lambda: m.generate(vector,seed,mode))
            require(all(r["sha256"]==row["sha256"] and r["status"]=="ok" for r in trials),"drift")
            raw=m.generate(vector,seed,mode)
            require(reference is None or raw==reference,"cross-mode bytes")
            reference=raw
            ns=[r["elapsed_ns"] for r in trials]
            result["rows"].append(dict(case=row["case"],seed=seed,mode=mode,elapsed_ns=ns,
                median_ms=statistics.median(ns)/1e6,max_ms=max(ns)/1e6,bytes=len(raw),
                sha256=hashlib.sha256(raw).hexdigest()))
    print(json.dumps(result,indent=2))


if __name__=="__main__":
    main()
