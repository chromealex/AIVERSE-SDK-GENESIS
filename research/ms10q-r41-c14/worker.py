"""One frozen path per process. Machine-readable data stays in memory."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import platform
import sys
from compare import need,digest,prove
from trial import cases
from morphospace import q1,r4,textures
from morphospace.r4 import field,contacts
from gates import detail,geometry,smooth,materials
import morphospace_sections_s11 as s11
import morphospace_boundary as boundary


def edge_rows(plan):
    primitives=field.prepare(plan)
    prim_hash=digest(primitives)
    classify=contacts.prepare(primitives,field.distance)
    links=[]
    for p in plan["parts"]:
        if p["parent"] is None:
            continue
        owners=(p["parent"],p["id"])
        links.append(prove(owners,classify(owners),primitives,field.distance))
    need(prim_hash==digest(primitives),"field mutation")
    return links,prim_hash


def measure(job,ref):
    v,s,p,slots,cap=job
    state=digest(job)
    before=digest(p)
    need(ref["plan"]==before and ref["seed"]==s,"trial identity")
    links,field_hash=edge_rows(p)
    stats={}
    row={k:ref[k] for k in ("scope","seed","index","tick","plan")}
    row.update(stats=stats)
    try:
        try:
            raw,a=r4.export_active(v,s,p,slots=slots,stats=stats)
        except ValueError as exc:
            row.update(status="rejected",reason=str(exc))
        else:
            h=hashlib.sha256(raw).hexdigest()
            need(h==a["sha256"] and a["planSha256"]==before,"artifact")
            mapping=digest(a)
            expected=materials.expectations(p,s,textures.build)
            checks={}
            for name,fn in (
                ("boundary",lambda:boundary.validate(raw,p,a,expected_map_sha256=mapping)),
                ("legacy",lambda:detail.validate(raw,p,a)),
                ("s11",lambda:s11.validate(raw,p,a)),
                ("geometry",lambda:geometry.validate(raw)),
                ("smooth",lambda:smooth.validate(raw,p,a)),
                ("materials",lambda:materials.validate(raw,p,a,expected=expected)),
                ("joint",lambda:geometry.validate_q1(raw,p,a,cap,expected=expected))):
                try:
                    fn()
                except ValueError as exc:
                    checks[name]=str(exc)
                else:
                    checks[name]="pass"
                need(digest(a)==mapping and digest(job)==state,"validator mutation")
            row.update(sha256=h,mapping=mapping,checks=checks,
                       status="pass" if set(checks.values())=={"pass"} else "failed")
    finally:
        need(digest(job)==state and stats["planSha256"]==before,"mutation")
    return dict(result=row,links=links,conditions=digest([state,field_hash]))


if __name__=="__main__":
    need(platform.python_version()=="3.10.22" and sys.flags.optimize==0,"runtime")
    need(Path(r4.__file__).resolve().is_relative_to(Path.cwd()),"stage")
    # Derive the same identifiers from the archived schedules as C17.
    from itertools import combinations
    import gzip
    root=Path("research/ms10q-r2-c17")
    rows=list(map(json.loads,(root/"mid.jsonl").read_text().splitlines()))
    refs=sorted((Path(r4.__file__).parent.parent/"references").glob("*.json"))
    pairs=list(combinations(range(len(refs)),2))
    with gzip.open(root/"audit.jsonl.gz") as source:
        grid={(x["seed"],x["pair"],x["t14"]):x["sha256"] for x in map(json.loads,source)}
    need(len(grid)==12046 and len(rows)==364,"grid")
    output=[]
    for j in cases():
        v,s,p,slots,cap=j
        h=digest(p)
        if slots is None:
            i=next(n for n in range(2) if grid[s,pairs.index((n,n+1)),0]==h)
            ref=dict(scope="reference",index=i,tick=None)
        else:
            i=min(x["pair"] for x in rows if x["seed"]==s and x.get("sha256"))
            need(grid[s,i,10**14//2]==h,"midpoint")
            ref=dict(scope="midpoint",index=i,tick=10**14//2)
        output.append(measure(j,dict(ref,seed=s,plan=h)))
    counts=Counter(e["kind"] for case in output for e in case["links"])
    print(json.dumps(dict(cases=output,counts=counts),sort_keys=True,allow_nan=False))
