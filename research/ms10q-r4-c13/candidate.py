"""Run exactly the C23 sample after checking a frozen, hash-bound manifest."""
from paired import *
from controls import config_check


def locked(pin):
    registration=freeze(pin)
    if "freeze" not in registration:
        return registration
    manifest=Path(__file__).with_name("frozen.json")
    if not manifest.exists():
        return dict(status="insufficient",reason="no reviewed manifest")
    lock=json.loads(manifest.read_text())
    need(registration["freeze"]==lock["freeze"],"wrong freeze")
    text=blob(pin,C+"FREEZE.md")
    need(hashlib.sha256(text).hexdigest()==lock["document"],"document")
    from freeze_check import checked
    need(lock==checked(),"manifest mismatch")
    for name,item in lock["modules"].items():
        raw=blob(item["pin"],"morphospace/r4/"+name+".py")
        need(hashlib.sha256(raw).hexdigest()==item["sha256"],"module")
    need(set(lock["modules"])==set(NAMES)|{"contacts"},"module set")
    return dict(status="bound",pins={n:i["pin"] for n,i in lock["modules"].items()})


def decision(fn):
    try:
        fn()
    except ValueError as exc:
        return str(exc).split()[0] or "rejected"
    return "pass"


def assess(r4,job,scope):
    import morphospace_boundary as boundary, morphospace_geometry as geometry
    import morphospace_sections_s11 as sections, morphospace_smooth as smooth
    import morphospace_materials as materials
    from morphospace import textures
    (seed,i),v,p,slots,cap,previous=job
    h=m.q1.digest(p)
    record=dict(scope=scope,seed=seed,index=i,plan=h,r2=previous["upstream"],
                priorHash=previous.get("sha256"),stats={})
    need(h==previous.get("plan",h),"plan")
    snapshot=m.q1.digest([v,p,slots])
    stats=record["stats"]
    try:
        data,meta=r4.export_active(v,seed,p,slots=slots,stats=stats)
    except ValueError as exc:
        reason=str(exc)
        need(reason and "/" not in reason and chr(92) not in reason,"unsafe reason")
        need(stats["stage"] and stats["planSha256"]==h,"unbound refusal")
        allowed=("contact gap","contact unknown","sample budget","collapsed or folded dual triangle",
                 "R4 attribution: foreign contact","R4 attribution: swallowed source",
                 "R4 attribution: missing direct attachment","ambiguous mixed leaf","R4 max_nodes exceeded",
                 "R4 max_leaves exceeded","R4 depth exhausted","empty or coincident dual vertices",
                 "leaf budget exceeded","maximum depth","depth exhausted","node budget","leaf budget",
                 "depth limit","root contact")
        return dict(record,status="rejected",reason=reason if reason in allowed else "other refusal")
    finally:
        need(m.q1.digest([v,p,slots])==snapshot,"mutation")
    sig=hashlib.sha256(data).hexdigest()
    need(h==meta["planSha256"]==stats["planSha256"] and meta["sha256"]==sig,"binding")
    need(stats["stage"]=="exported" and stats["bytes"]==len(data),"stage")
    for k in ("nodes","leaves","samples","triangles"):
        need(0<stats[k]<=BUDGET["max_"+k],"budget")
    need({x["id"] for x in p["parts"]}==set(meta["faceParts"]),"lost part")
    mapping=m.q1.digest(meta)
    exp=materials.expectations(p,seed,textures.build)
    checks=dict(boundary=lambda:boundary.validate(data,p,meta,expected_map_sha256=mapping),
                geometry=lambda:geometry.validate(data),
                smooth=lambda:smooth.validate(data,p,meta),
                materials=lambda:materials.validate(data,p,meta,expected=exp),
                s11=lambda:sections.validate(data,p,meta),
                joint=lambda:geometry.validate_q1(data,p,meta,cap,expected=exp))
    gates={}
    for name,fn in checks.items():
        gates[name]=decision(fn)
        need(m.q1.digest(meta)==mapping and m.q1.digest(p)==h,"validator mutation")
    return dict(record,status="exported",sha256=sig,mapping=mapping,gates=gates)


def selected(scope):
    seen=set()
    for job in jobs(scope):
        (seed,i),*_,prev=job
        if scope=="reference":
            if i>=2:
                continue
        else:
            if seed in seen or "sha256" not in prev:
                continue
            seen.add(seed)
        yield job


if __name__=="__main__":
    pin,scope=sys.argv[1:]
    need(scope in ("reference","midpoint"),"scope")
    lock=locked(pin)
    if lock["status"]!="bound":
        print(json.dumps(lock,sort_keys=True))
    else:
        with stage(lock["pins"]) as r4:
            config_check(r4.config([dict(lo=(-1.,)*3,hi=(1.,)*3,radius=1.)]))
            samples=list(selected(scope))
            need(len(samples)==(4 if scope=="reference" else 2),"selection")
            for sample in samples:
                print(json.dumps(assess(r4,sample,scope),sort_keys=True),flush=True)
