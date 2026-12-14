"""Cross-check sequential timing records from C11 by immutable package revision."""
from collections import Counter
import csv
import hashlib
import io
import json
from pathlib import Path
import statistics
import subprocess

from morphospace.q1 import require

HERE=Path(__file__).parent
REV="637abc08c8dbfe4721412bc489edf3f52881f225"


def load(table):
    blob=subprocess.check_output(["git","show",REV+":research/ms10q-budget/"+table+".csv"])
    return list(csv.DictReader(io.StringIO(blob.decode())))


def main():
    exports={(r["case"],r["seed"]):r for r in map(json.loads,
            (HERE/"references-c6133e43.jsonl").read_text().splitlines())}
    files=sorted(Path("morphospace/references").glob("*.json"))
    slots={f.stem:i for i,f in enumerate(files)}
    for table,rev in (("baseline","bf80cebe475c0802dabcc2b986ed12b32cb6dea4"),
                      ("candidate","c6133e43d21922ba0e7acd1e3666b70f94ee7e2a")):
        rows=load(table)
        trials=load(table+".samples")
        seen=set()
        for r in rows:
            slot=slots[r["class"]]
            mode,seed=int(r["mode"]),int(r["seed"])
            key=slot,mode,seed
            require(r["revision"]==rev and mode in (0,1) and seed in (42,43)
                    and key not in seen,"trial key")
            seen.add(key)
            require(hashlib.sha256(files[slot].read_bytes()).hexdigest()==r["input_sha256"],"input")
            if table=="candidate":
                row=exports[slot,seed]
                require(r["sha256"]==row.get("sha256","") and
                        (r["status"]=="ok")==("sha256" in row),"outcome")
            match=[t for t in trials if all(t[k]==r[k] for k in ("revision","class","mode","seed"))]
            if r["status"]=="ok":
                ns=[int(t["elapsed_ns"]) for t in match]
                require(len(ns)==5 and min(ns)>0 and statistics.median(ns)/1e6==float(r["median_ms"])
                        and max(ns)/1e6==float(r["max_ms"]) and
                        all(t["sha256"]==r["sha256"] for t in match),"timing")
            else:
                require(r["status"]=="refused" and not match,"refusal")
        require(len(seen)==56,"scope")
        print(table,len(rows),len(trials),dict(Counter(r["status"] for r in rows)))


if __name__=="__main__":
    main()
