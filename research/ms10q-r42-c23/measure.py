"""Frozen paired experiment. Source IDs stay in memory, never in the journal."""
import json
import math
import os
from pathlib import Path
import re
import sys

from assemble import HERE, OLD, ROOT, git, sha, verify_control
from morphospace import q1, r4
from morphospace.r4 import field, union, contacts
sys.path.append(str(OLD))
from probe import cases, STAGES, reason, materials, geometry, smooth, textures, detail, s11

KINDS = {"overlap","gap","tangent","unknown"}


def require_freeze():
    assert __debug__ and os.environ["PYTHONHASHSEED"] in ("1","2")
    path = (HERE/"FREEZE.md").relative_to(Path.cwd())
    manifest = git("show","HEAD:"+str(path)).decode()
    for p in [*HERE.glob("*.py"),HERE/"run.sh",HERE/"pins.json"]:
        assert sha(p.read_bytes()) in manifest
    verify_control()


def audit(body, candidate):
    prim = field.prepare(body)
    pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
    records = union.diagnose(body,prim)
    edges = []
    for pair,row in zip(pairs,records,strict=True):
        assert tuple(row["owners"])==pair
        if candidate and row["kind"]=="invalid":
            edges.append(dict(kind="invalid",pair=q1.digest(pair),proof=None))
            continue
        assert row["kind"] in KINDS
        edge = dict(kind=row["kind"],pair=q1.digest(pair))
        if candidate:
            proof = row["proof"]
            assert type(proof["nodes"]) is int and 0<=proof["nodes"]<=16384
            assert type(proof["depth"]) is int and 0<=proof["depth"]<=48
            assert re.fullmatch("[a-f0-9]{64}",proof["sha256"])
            assert proof["reason"] in ("scan","extra","cell","supports","cover",
                                         "exact","budget","depth","collapse")
            edge["proof"] = proof
        if row["kind"]=="overlap":
            x = row["point"]
            assert len(x)==3 and all(map(math.isfinite,x))
            for name,idx,val in zip(pair,row["indices"],row["values"],strict=True):
                assert type(idx) is int and 0<=idx<len(prim)
                part = prim[idx]
                assert part["owner"]==name and math.isfinite(val) and val<0
                assert all(a<y<b for a,y,b in zip(part["lo"],x,part["hi"],strict=True))
                assert field.distance(part,x)==val
                if candidate:
                    w = field.witness(part,x)
                    assert w["kind"]=="inside" and w["value"]==val and w["upper"]<0
            edge["witness"] = q1.digest([x,row["indices"],row["values"]])
        else:
            assert all(row[k] is None for k in ("indices","point","values"))
        edges.append(edge)
    return edges


def evaluate(job, edges):
    v,seed,body,slots,cap = job
    stats = {}
    out = dict(stats=stats)
    try:
        raw,a = r4.export_active(v,seed,body,slots=slots,stats=stats)
    except ValueError as exc:
        out["refusal"] = str(exc) if str(exc) in ("contact tangent","contact invalid") else reason(exc)
        return out
    finally:
        out["entered"] = STAGES[:STAGES.index(stats["stage"])+1]
        if any(e["kind"]!="overlap" for e in edges):
            assert stats["stage"]=="contacts"
    assert sha(raw)==a["sha256"]
    out.update(glb=sha(raw),audit=q1.digest(a))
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
    out["checks"] = checks
    out["accepted"] = all(x is True for x in checks.values())
    return out


if __name__=="__main__":
    require_freeze()
    version = sys.argv[1]
    assert version in ("r41","r42")
    assert Path(r4.__file__).resolve()==ROOT/version/"morphospace/r4/__init__.py"
    jobs = list(cases())
    assert len(jobs)==6
    rows = []
    for job in jobs:
        body = job[2]
        before = q1.digest(body)
        edges = audit(body,version=="r42")
        assert before==q1.digest(body)
        rows.append(dict(plan=before,edges=edges))
    assert sum(len(row["edges"]) for row in rows)==109
    for job,row in zip(jobs,rows,strict=True):
        if version=="r42":
            row.update(evaluate(job,row["edges"]))
            assert row["plan"]==q1.digest(job[2])==row["stats"]["planSha256"]
        print(json.dumps(row,sort_keys=True,allow_nan=False),flush=True)
