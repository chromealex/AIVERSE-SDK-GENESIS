"""Audit only C23's pre-cut group handoff, before any C7 action."""
import json
from pathlib import Path
import morphospace as m
from morphospace import mesh
from morphospace.q1 import digest, require


def audit(v,seed):
    a,b=(m.snapshot(v,seed,k) for k in (0,1))
    require(a==b,"native mode drift")
    body=m.plan(a["vector"],seed)
    before=digest(body)
    parts=body["parts"]
    order={p["id"]:i for i,p in enumerate(parts)}
    parents={p["id"]:p["parent"] for p in parts}
    m.preflight(body)
    s=mesh.sweeps(body)
    groups=s["contact_groups"]
    require(groups==mesh.plan_groups(body,s) and before==digest(body),"mutation or unstable groups")
    require(set(s["face_parts"])==set(order),"incomplete sweeps")
    require(groups==sorted(groups,key=lambda g:order[g[0]]),"unstable group order")
    seen=set()
    for group in groups:
        require(len(group)>1 and group==sorted(group,key=order.get),"group order")
        require(len(set(group))==len(group) and not seen.intersection(group),"duplicate membership")
        require(len({parents[k] for k in group})==1 and parents[group[0]] is not None,"not siblings")
        seen.update(group)
    return list(map(len,groups))


def main():
    files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    require(len(files)==14,"roster")
    for seed in (42,43):
        groups=[audit(m.read(path),seed) for path in files]
        lengths=[size for sizes in groups for size in sizes]
        print(json.dumps(dict(seed=seed,inputs=len(groups),with_groups=sum(map(bool,groups)),
              groups=len(lengths),children=sum(lengths),largest=max(lengths,default=0))),flush=True)


if __name__=="__main__":
    main()
