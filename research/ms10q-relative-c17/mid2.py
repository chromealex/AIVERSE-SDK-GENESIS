"""Separate midpoint export probes. No intermediate class cap is inferred."""
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import gzip
import json
from pathlib import Path
import sys
import morphospace as m
from morphospace import relative_snapshot as wire, events, textures
from morphospace.q1 import digest, require
from gates import geometry, materials, detail, smooth
from schedule import pairs


def check(job):
    prior,(a,b),mode=job
    seed=prior["seed"]
    row=next(wire.samples(a,b,[events.TICKS//2],seed,job[2]))
    body=row["plan"]
    require(digest(body)==prior["sha256"],"audit mismatch")
    out=dict(mode=mode,pair=prior["pair"],seed=seed)
    if prior["error"]:
        return dict(out,status="preflight")
    try:
        raw,audit=m.q1.export_active(row["vector"],seed,body,slots=row["slots"])
    except ValueError as exc:
        return dict(out,status="rejected",reason=str(exc))
    require(digest(body)==prior["sha256"],"input drift")
    checks={}
    for name,run in (
            ("materials",lambda:materials.validate(raw,body,audit,
                expected=materials.expectations(body,seed,textures.build))),
            ("smooth",lambda:smooth.validate(raw,body,audit)),
            ("detail",lambda:detail.validate(raw,body,audit)),
            ("geometry",lambda:geometry.validate(raw))):
        try:
            run()
            checks[name]="pass"
        except ValueError as exc:
            checks[name]=str(exc)
    return dict(out,status="exported",sha256=audit["sha256"],checks=checks)


if __name__=="__main__":
    refs=list(pairs())
    with gzip.open(Path(__file__).with_name("audit.jsonl.gz")) as f:
        jobs=[(r,refs[r["pair"]]) for r in map(json.loads,f) if r["t14"]==events.TICKS//2]
    require(len(jobs)==len({(r["seed"],r["pair"]) for r,_ in jobs})==182,"coverage")
    with ProcessPoolExecutor(4) as pool, open(sys.argv[1],"w") as f:
        futures=[pool.submit(check,(*j,m)) for j in jobs for m in (0,1)]
        from concurrent.futures import as_completed
        rows=[]
        for future in as_completed(futures):
            row=future.result()
            rows.append(row)
            print(json.dumps(row),file=f,flush=True)
    rows.sort(key=lambda r:(r["seed"],r["pair"],r["mode"]))
    Path(sys.argv[1]).write_text("".join(json.dumps(r)+"\n" for r in rows))
    for s in (42,43):
        print(s,Counter(r["status"] for r in rows if r["seed"]==s))
    sys.exit(int(any(r["status"]!="exported" or set(r["checks"].values())!={"pass"} for r in rows)))
