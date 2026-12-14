"""Independent observation of a staged producer. Emit only to the parent process."""
from collections import Counter
import json
from pathlib import Path
import platform
import sys
import audit
from audit import old,sha,need,digest,module,C14
from morphospace.r4 import field,contacts
from trial import cases

sys.modules["compare"]=old
worker=module(C14,"research/ms10q-r41-c14/worker.py")
cert=module("ee64bc9b6360e14052dc2194b31ef62c26316e76","research/ms10q-r42-c17/certificates.py")


independent=module("2fd36ebd271af55367b927db0d2042a9772b99e2","research/ms10q-r42-c25/proof.py")


def edges(plan):
    ps=field.prepare(plan)
    state=digest(ps)
    classify=contacts.prepare(ps,field.distance)
    rows=[]
    for part in plan["parts"]:
        if part["parent"] is None:
            continue
        owners=(part["parent"],part["id"])
        r=classify(owners)
        initial=digest(r)
        need(contacts.verify(ps,owners,r) is True and digest(r)==initial,"replay")
        margin=cert.validate(field,ps,owners,dict(r,owners=owners))
        if r["kind"]=="overlap":
            old.prove(owners,r,ps,field.distance)
        need(independent.verify(ps,owners,r,field.distance) is True,"independent witness")
        proof=r["proof"]
        rows.append(dict(edge=digest(owners),kind=r["kind"],verified=True,
                         witness=digest([r[k] for k in ("indices","point","values")]),
                         proof=proof,margin=margin,independent=True))
    need(digest(ps)==state,"mutation")
    return rows,state


if __name__=="__main__":
    need(platform.python_version()=="3.10.22" and not sys.flags.optimize,"runtime")
    for mod in (field,contacts,worker.r4):
        need(Path(mod.__file__).resolve().is_relative_to(Path.cwd()),"stage")
    is_new=sys.argv[1]=="r42"
    if is_new:
        worker.edge_rows=edges
    prior=old.index(audit.archive()[1])
    import hashlib,measure
    output=[]
    journal=hashlib.sha256()
    for job in cases():
        result=worker.measure(job,prior[digest(job[2])][0])
        row=dict(plan=digest(job[2]),edges=measure.audit(job[2],is_new))
        for a,b in zip(row["edges"],result["links"],strict=True):
            need(a["pair"]==b["edge"] and a["kind"]==b["kind"] and
                 a.get("proof")==b.get("proof"),"C23 ledger")
        if is_new:
            r=result["result"]
            row.update(stats=r["stats"],entered=old.STAGES[:old.STAGES.index(r["stats"]["stage"])+1])
            if r["status"]=="rejected":
                refusal=r["reason"]
                result["refusal"]=row["refusal"]=refusal
            else:
                checks={("detail" if k=="legacy" else k):True if v=="pass" else v
                        for k,v in r["checks"].items() if k!="boundary"}
                checks["cap"]=r["stats"]["triangles"]<=job[-1]
                row.update(glb=r["sha256"],audit=r["mapping"],checks=checks,
                           accepted=all(v is True for v in checks.values()))
        journal.update((json.dumps(row,sort_keys=True,allow_nan=False)+"\n").encode())
        output.append(result)
    counts=Counter(e["kind"] for row in output for e in row["links"])
    print(json.dumps(dict(cases=output,counts=counts,journal=journal.hexdigest()),allow_nan=False,sort_keys=True))
