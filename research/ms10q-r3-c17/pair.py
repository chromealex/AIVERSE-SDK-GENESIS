"""Run frozen section readers against one immutable byte string per emitted case."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys
import morphospace as m
from morphospace import relative_snapshot, events, textures
from morphospace.q1 import require,digest
from schedule import pairs
from gates import geometry, materials, detail, smooth, CAPS
import morphospace_boundary as boundary
import morphospace_sections_s1 as sections
import morphospace_sections_s11 as corrected


def result(fn):
    try:
        fn()
    except ValueError as exc:
        return str(exc)
    return "pass"


def audit(scope,row,mode,refs,grid):
    key=row["case" if scope=="reference" else "pair"]
    seed=row["seed"]
    report=dict(scope=scope,index=key,seed=seed,upstream=row["status"])
    if "sha256" not in row:
        require(row["status"]=="rejected" and row.get("reason"),"missing upstream refusal")
        return dict(report,reason=row["reason"])
    if scope=="reference":
        path=refs[key]
        body=m.plan(m.snapshot(m.read(path),seed,mode)["vector"],seed)
        raw,meta=m.generate_q1(m.read(path),seed,mode)
        require(digest(meta)==row["audit"],"map drift")
    else:
        entry=next(relative_snapshot.samples(*grid[key],[events.TICKS//2],seed,mode))
        body=entry["plan"]
        raw,meta=m.q1.export_active(entry["vector"],seed,body,slots=entry["slots"])
    sig=hashlib.sha256(raw).hexdigest()
    require(sig==row["sha256"]==meta["sha256"] and digest(body)==meta["planSha256"],"byte or plan mismatch")
    original=digest(meta)
    report.update(sha256=sig,plan=digest(body),mapping=original,slots=len(sections.schedule(body)))
    expected=materials.expectations(body,seed,textures.build)
    m.preflight(body)
    for name,fn in (
        ("boundary",lambda:boundary.validate(raw,body,meta,expected_map_sha256=original)),
        ("legacy",lambda:detail.validate(raw,body,meta)),
        ("s1",lambda:sections.validate(raw,body,meta)),
        ("s11",lambda:corrected.validate(raw,body,meta)),
        ("smooth",lambda:smooth.validate(raw,body,meta)),
        ("geometry",lambda:geometry.validate(raw)),
        ("materials",lambda:materials.validate(raw,body,meta,expected=expected))):
        report[name]=result(fn)
        require(digest(meta)==original and digest(body)==report["plan"],"mutation")
    old=row["issues"].get("detail","pass") if scope=="reference" else row["checks"]["detail"]
    require(report["legacy"]==old,"legacy mismatch")
    if scope=="reference":
        cap=CAPS[path.stem]
        report["combined"]=result(lambda:geometry.validate_q1(raw,body,meta,cap,expected=expected))
        require((report["combined"]=="pass")==(row["status"]=="pass"),"combined mismatch")
    require(report["boundary"]=="pass" or report["s1"]!="pass","missing physical weld")
    require(report["boundary"]=="pass" or report["s11"]!="pass","missing physical weld")
    require(corrected.schedule(body)==sections.schedule(body),"station drift")
    require(report["s11"]!="pass" or report["s1"]=="pass","unexpected relaxation")
    return report


if __name__=="__main__":
    mode=int(sys.argv[1])
    folder=Path(sys.argv[2])
    refs=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    grid=list(pairs())
    with open(sys.argv[3],"w") as out:
        for scope,file in (("reference",f"references-{mode}.jsonl"),("midpoint","mid.jsonl")):
            if len(sys.argv)>4 and scope!=sys.argv[4]: continue
            seen=set()
            for row in map(json.loads,(folder/file).read_text().splitlines()):
                if row.get("mode",mode)!=mode:
                    continue
                r=audit(scope,row,mode,refs,grid)
                seen.add((r["index"],r["seed"]))
                print(json.dumps(r,sort_keys=True),file=out,flush=True)
            require(seen=={(i,s) for i in range(14 if scope=="reference" else 91)
                           for s in (42,43)},"coverage")
