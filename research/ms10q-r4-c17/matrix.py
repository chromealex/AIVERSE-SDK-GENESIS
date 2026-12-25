"""Offline R4 candidate checks. Fail closed if frozen sources are absent."""
from concurrent.futures import ProcessPoolExecutor, as_completed
from hashlib import sha256
from itertools import combinations
import gzip
import json
import os
from pathlib import Path
import sys

import morphospace as m
from morphospace import events, relative_snapshot, textures
from morphospace.q1 import digest, require
from gates import geometry, materials, detail, smooth, CAPS
import morphospace_boundary as boundary
import morphospace_sections_s11 as sections


def bind():
    from morphospace import r4
    folder = Path(r4.__file__).parent
    lock = json.loads(Path(os.environ["R4_LOCK"]).read_text())
    actual = {f.name:sha256(f.read_bytes()).hexdigest() for f in folder.glob("*.py")}
    require(lock["sources"] == actual and len(lock["freeze"]) == 40, "unfrozen R4")
    return r4


def check(job):
    scope, index, seed, mode, tick, expected = job
    r4 = bind()
    refs = sorted((Path(m.__file__).parent/"references").glob("*.json"))
    slots = None
    if scope == "reference":
        p = refs[index]
        vector = m.snapshot(m.read(p), seed, mode)["vector"]
        plan = m.plan(vector, seed)
        cap = CAPS[p.stem]
    else:
        a,b = list(combinations(refs,2))[index]
        entry = next(relative_snapshot.samples(m.read(a),m.read(b),[tick],seed,mode))
        vector,plan,slots = (entry[k] for k in ("vector","plan","slots"))
        cap = CAPS[a.stem]+CAPS[b.stem]
    original = digest(plan)
    require(expected is None or original == expected, "E2 plan mismatch")
    state = digest([vector,plan,slots])
    stats = {}
    row = dict(scope=scope,index=index,seed=seed,mode=mode,tick=tick,plan=original,stats=stats)
    try:
        raw,meta = r4.export_active(vector,seed,plan,slots=slots,stats=stats)
    except ValueError as exc:
        require(bool(str(exc)) and bool(stats.get("stage")), "unbound refusal")
        return dict(row,status="rejected",reason=str(exc))
    finally:
        require(digest([vector,plan,slots]) == state, "input mutation")
    sig = sha256(raw).hexdigest()
    require(sig == meta["sha256"] and original == meta["planSha256"], "binding")
    mapping = digest(meta)
    required = materials.expectations(plan,seed,textures.build)
    checks = {}
    for name,run in (
            ("boundary",lambda:boundary.validate(raw,plan,meta,expected_map_sha256=mapping)),
            ("legacy",lambda:detail.validate(raw,plan,meta)),
            ("s11",lambda:sections.validate(raw,plan,meta)),
            ("smooth",lambda:smooth.validate(raw,plan,meta)),
            ("geometry",lambda:geometry.validate(raw)),
            ("materials",lambda:materials.validate(raw,plan,meta,expected=required)),
            ("joint",lambda:geometry.validate_q1(raw,plan,meta,cap,expected=required))):
        try:
            run()
            checks[name] = "pass"
        except ValueError as exc:
            checks[name] = str(exc)
        require(digest(meta)==mapping and digest(plan)==original,"validator mutation")
    return dict(row,sha256=sig,mapping=mapping,checks=checks,
                status="pass" if set(checks.values())=={"pass"} else "failed")


def jobs(scope):
    if scope == "reference":
        for i in range(14):
            for seed in (42,43):
                for mode in (0,1):
                    yield scope,i,seed,mode,None,None
        return
    with gzip.open("research/ms10q-r2-c17/audit.jsonl.gz") as f:
        for r in map(json.loads,f):
            if scope == "midpoint" and r["t14"] != events.TICKS//2:
                continue
            if scope == "events" and "deltaD" not in r:
                continue
            for mode in (0,1):
                yield scope,r["pair"],r["seed"],mode,r["t14"],r["sha256"]


if __name__=="__main__":
    scope,output = sys.argv[1:]
    work = list(jobs(scope))
    require(len(work)==len(set(work))==dict(reference=56,midpoint=364,events=1756,grid=24092)[scope],"coverage")
    with ProcessPoolExecutor(int(os.environ.get("R4_WORKERS","2"))) as pool, open(output,"x") as log:
        submissions = {pool.submit(check,j):i for i,j in enumerate(work)}
        rows = [None]*len(work)
        for f in as_completed(submissions):
            r = f.result()
            rows[submissions[f]] = r
            print(json.dumps(r,sort_keys=True,allow_nan=False),file=log,flush=True)
    Path(output).write_text("".join(json.dumps(r,sort_keys=True,allow_nan=False)+"\n" for r in rows))
    for a,b in zip(rows[::2],rows[1::2],strict=True):
        require(dict(a,mode=1)==b,"numeric drift")
    sys.exit(int(any(r["status"]!="pass" for r in rows)))
