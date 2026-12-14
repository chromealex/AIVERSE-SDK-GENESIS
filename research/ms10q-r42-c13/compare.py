"""Reproduce the two owners' journal formats on C17's six native jobs."""
from stage import *
import proof
PIN="a671a602201e57dca8bfc03adfbf071d0acd683f"
STAGES="preflight covers field contacts tree extract attribution weld surface uv rig materials glb exported".split()


def one(plan,prior):
    from morphospace.r4 import field,union
    import legacy,certificates
    h=digest(plan)
    need(h==prior["result"]["plan"],"plan changed")
    prim=field.prepare(plan)
    initial=digest(prim)
    pairs=[(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
    rows=union.diagnose(plan,prim)
    own,other=[],[]
    for pair,r,old in zip(pairs,rows,prior["links"],strict=True):
        need(tuple(r["owners"])==pair and digest(pair)==old["edge"],"owner")
        expected=proof.verify(prim,pair,r,legacy,field)
        margin=certificates.validate(field,prim,pair,r)
        kind=expected["kind"]
        values=[r[k] for k in ("indices","point","values")]
        witness=digest(values)
        entry=dict(kind=kind,pair=digest(pair),proof=r["proof"])
        if kind=="overlap":
            entry["witness"]=digest([values[1],values[0],values[2]])
        own.append(entry)
        other.append(dict(edge=digest(pair),kind=kind,proof=r["proof"],margin=margin,
                          witness=witness,verified=True))
    need(digest(prim)==initial and digest(plan)==h,"mutation")
    return own,other


def read(mode):
    import six,matrix
    matrix.bind()
    old=baseline()
    archive(old)
    jobs=list(six.jobs(mode))
    need(len(jobs)==6,"job count")
    pairs=[]
    for (job,p),prior in zip(jobs,old,strict=True):
        scope,index,seed,n,tick,h=job
        need(n==mode and [scope,index,seed,tick,h]==[prior["result"][k] for k in
             ("scope","index","seed","tick","plan")],"selection")
        pairs.append(one(p,prior))
    journal,peer=[],[]
    for (job,p),(edges,links) in zip(jobs,pairs,strict=True):
        row=matrix.check(job)
        need(row.pop("mode")==mode and row["plan"]==digest(p)==row["stats"]["planSha256"],"binding")
        stats=row["stats"]
        stop=stats["stage"]
        if any(not admit(x["kind"]) for x in edges):
            need(stop=="contacts" and row["status"]=="rejected","unsafe")
        record=dict(plan=row["plan"],edges=edges,stats=stats,entered=STAGES[:STAGES.index(stop)+1])
        if row["status"]=="rejected":
            need(row["reason"] and "sha256" not in row,"refusal")
            record["refusal"]=row["reason"]
        else:
            need(row["sha256"] and row["mapping"] and row["checks"],"output")
            record.update(glb=row["sha256"],audit=row["mapping"],accepted=row["status"]=="pass")
        journal.append(record)
        peer.append(dict(result=row,links=links))
    return dict(cases=peer,trial=sha("".join(json.dumps(x,sort_keys=True)+chr(10) for x in journal).encode()))


if __name__=="__main__":
    with stage(PIN):
        mode=int(sys.argv[1])
        if len(sys.argv)>2:
            import adapter
            out=adapter.run(mode,dict(cases=baseline()))
        else:
            out=read(mode)
        print(json.dumps(out,sort_keys=True,allow_nan=False))
