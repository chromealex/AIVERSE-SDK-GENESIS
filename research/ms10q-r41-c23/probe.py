"""Paired R4 vs R4.1 stage evidence. No asset, source label or pose output."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import math
import os

from stage import HERE, ROOT, git, digest
import control_contacts
from trial import cases, materials, geometry, smooth, textures, detail, s11
from morphospace import q1, r4
from morphospace.r4 import field, union

STAGES = "preflight covers field contacts tree extract attribution weld surface uv rig materials glb exported".split()


def compare(body):
    prim = field.prepare(body)
    original = control_contacts.prepare(prim,field.distance)
    pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
    records = union.diagnose(body,prim)
    counts = Counter()
    assert len(records)==len(pairs)
    for pair, row in zip(pairs,records,strict=True):
        assert tuple(row["owners"])==pair
        old = original(pair)
        if old["kind"]!="unknown":
            assert all(old[k]==row[k] for k in ("kind","point","indices","values"))
        counts[old["kind"]+"_"+row["kind"]] += 1
        if row["kind"]=="overlap":
            x = row["point"]
            assert len(x)==3 and all(map(math.isfinite,x))
            for name, idx, d in zip(pair,row["indices"],row["values"],strict=True):
                assert type(idx) is int and 0<=idx<len(prim)
                p = prim[idx]
                assert p["owner"]==name and math.isfinite(d) and d<0
                assert all(a<y<b for a,y,b in zip(p["lo"],x,p["hi"],strict=True))
                assert field.distance(p,x)==d
        else:
            assert row["kind"] in ("unknown","gap")
            assert all(row[k] is None for k in ("indices","point","values"))
    return dict(counts), q1.digest(records)


def reason(exc):
    # Stable categories only. No subject labels or machine paths in evidence.
    text = str(exc)
    if text in {"contact unknown","contact gap","R4 max_nodes exceeded",
                "R4 max_leaves exceeded","R4 depth exhausted","sample budget",
                "unresolved axial midpoint","unresolved interior sign in uniform leaf","coincident float32 vertices",
                "collapsed or folded float32 triangle","inward or flat dual component",
                "ambiguous mixed leaf","empty or coincident dual vertices",
                "open lattice boundary","missing mixed incident leaf",
                "collapsed or folded dual triangle","triangle budget exceeded",
                "R4 attribution: branching boundary","R4 attribution: swallowed source",
                "R4 attribution: missing direct attachment","R4 attribution: foreign contact",
                "R4 attribution: ambiguous ownership","R4 attribution: coincident surface"}:
        return text
    tb = exc.__traceback__
    while tb.tb_next:
        tb = tb.tb_next
    return Path(tb.tb_frame.f_code.co_filename).name+"@"+str(tb.tb_lineno)


def measure(v,seed,body,slots,cap):
    before = q1.digest(body)
    counts, witnesses = compare(body)
    row = dict(contacts=counts,witnessDigest=witnesses)
    stats = {}
    try:
        raw,a = r4.export_active(v,seed,body,slots=slots,stats=stats)
    except ValueError as exc:
        row["refusal"] = reason(exc)
        return row
    finally:
        assert before==q1.digest(body)==stats["planSha256"]
        row["stats"] = stats
        row["entered"] = STAGES[:STAGES.index(stats["stage"])+1]
    assert hashlib.sha256(raw).hexdigest()==a["sha256"]
    row.update(glb=a["sha256"],audit=q1.digest(a))
    checks = {"cap":len(a["faceParts"])<=cap}
    def expected():
        return materials.expectations(body,seed,textures.build)
    for name, run in (
            ("geometry",lambda:geometry.validate(raw)),
            ("materials",lambda:materials.validate(raw,body,a,expected=expected())),
            ("detail",lambda:detail.validate(raw,body,a)),
            ("smooth",lambda:smooth.validate(raw,body,a)),
            ("s11",lambda:s11.validate(raw,body,a)),
            ("joint",lambda:geometry.validate_q1(raw,body,a,cap,expected=expected()))):
        try:
            run()
            checks[name]=True
        except ValueError as exc:
            checks[name]=reason(exc)
    row["checks"] = checks
    row["accepted"] = all(x is True for x in checks.values())
    return row


if __name__=="__main__":
    assert __debug__ and os.environ["PYTHONHASHSEED"] in ("1","2")
    assert Path(r4.__file__).resolve()==ROOT/"morphospace/r4/__init__.py"
    freeze = (HERE/"FREEZE.md").relative_to(Path.cwd())
    manifest = git("show","HEAD:"+str(freeze)).decode()
    for path in [*HERE.glob("*.py"),HERE/"pins.json"]:
        assert digest(path.read_bytes()) in manifest
    jobs = list(cases())
    assert len(jobs)==6
    totals = Counter()
    for job in jobs:
        row = measure(*job)
        totals.update(row["contacts"])
        print(json.dumps(row,sort_keys=True),flush=True)
    assert totals["overlap_overlap"]==92 and sum(totals.values())==109
