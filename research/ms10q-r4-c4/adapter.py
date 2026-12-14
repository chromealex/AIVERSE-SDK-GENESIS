"""R4 observer. GPU-TWIN: exempt — offline decoded asset inspection."""
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import morphospace_detail as q
import morphospace_boundary as boundary
import morphospace_sections_s11 as frozen


def _pin(module, digest):
    q.need(sha256(Path(module.__file__).read_bytes()).hexdigest()==digest,
           "unexpected validator revision")


_pin(frozen, "07392e2ea9b19d4de9d40dda85285e82fc3b330ea11c28ca014eea4682b46e68")
_pin(boundary, "b5c46d180ddfd080cd82702d4142fe553ea5ab31b30c2ab0ae4de7e610948b53")


def inspect(data, plan, audit):
    """Keep the original verdict even when all local plane probes pass."""
    specs = frozen.schedule(plan)
    binding = q.digest(audit)
    plan_digest = q.digest(plan)
    digest = sha256(data).hexdigest()
    report = dict(version="S1.1", scheduled=len(specs), planes=[], accepted=False)
    try:
        frozen.validate(data, plan, audit)
        report["accepted"] = True
    except ValueError as exc:
        report["error"] = str(exc)
    report.update(plan=plan_digest, sha256=digest, mapping=binding)
    if not specs:
        return report
    try:
        physical = boundary.validate(data, plan, audit)
        points,faces,materials = q.decoded(data)
        q.need(materials==audit["faceMaterials"], "material permutation")
        owners = audit["faceParts"]
        parts = {p["id"]:p for p in plan["parts"]}
        _,loops = q.patches(points,faces,owners,audit["joins"],parts)
        q.need(physical["interfaces"]==loops and physical["mapSha256"]==q.digest(audit),
               "inconsistent physical seam")
    except ValueError as exc:
        report["blocked"] = str(exc)
        return report
    tree = frozen._seam_tree(points,faces)
    tris = defaultdict(list)
    for face,name in zip(faces,owners):
        tris[name].append(tuple(points[i] for i in face))

    def wall(p,d,tol):
        return [(t,owners[i],out) for t,i,out,_ in frozen._walls(tree,points,faces,p,d,tol)]

    for (name,k),spec in sorted(specs.items()):
        row = dict(part=name, twiceStation=k, accepted=False)
        try:
            measured = frozen._plane(parts[name],spec,tris[name],wall,loops)
            row["measured"] = measured
            q.need(all(e<=.15 for e in measured["errors"]), "radius")
            row["accepted"] = True
        except ValueError as exc:
            row["error"] = str(exc)
        report["planes"].append(row)
    return report


def validate(data, plan, audit):
    report = inspect(data,plan,audit)
    q.need(report["accepted"],report.get("error","S1.1 rejection"))
    q.need(len(report["planes"])==report["scheduled"] and
           all(p["accepted"] for p in report["planes"]), "incomplete section audit")
    return report


def export_active(vector, seed, plan, *, slots=None, stats=None):
    from morphospace import r4
    before = q.digest(plan)
    try:
        data,audit = r4.export_active(vector,seed,plan,slots=slots,stats=stats)
    finally:
        q.need(before==q.digest(plan), "plan drift")
    q.need(before==q.digest(plan)==audit["planSha256"], "plan drift")
    q.need(sha256(data).hexdigest()==audit["sha256"], "byte drift")
    mapping = q.digest(audit)
    report = inspect(data,plan,audit)
    q.need(before==q.digest(plan) and mapping==q.digest(audit), "input drift")
    return data,audit,report
