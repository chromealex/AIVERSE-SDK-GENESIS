"""One packaged numeric mode. All six ledgers first, then generation."""
import json
from pathlib import Path
import sys
import schedule41
import independent25
from morphospace.q1 import digest
from morphospace.r4 import field, union
from certificates import need,validate
from matrix import bind,check
from replay import replay,match
from six import jobs


def assess(plan,baseline):
    need(digest(plan)==baseline["result"]["plan"],"plan drift")
    prim=field.prepare(plan)
    before=digest(prim)
    pairs=[(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
    observations=union.diagnose(plan,prim)
    ledger=[]
    for owners,record,old in zip(pairs,observations,baseline["links"],strict=True):
        need(digest(owners)==old["edge"],"owner drift")
        margin=validate(field,prim,owners,record)
        expected=replay(field,schedule41,prim,owners)
        match(record,expected)
        try:
            independent=independent25.verify(prim,owners,record,field.distance)
        except ValueError:
            independent=False
        witness=digest([record[k] for k in ("indices","point","values")])
        ledger.append(dict(edge=old["edge"],kind=record["kind"],proof=record["proof"],
                           margin=margin,witness=witness,verified=True,independent=independent))
    need(digest(prim)==before and digest(plan)==baseline["result"]["plan"],"mutation")
    return ledger


def run(mode,control):
    bind()
    inputs=list(jobs(mode))
    need(len(inputs)==len(control["cases"])==6,"probe count")
    ledgers=[assess(plan,prior) for (_,plan),prior in zip(inputs,control["cases"],strict=True)]
    need(sum(map(len,ledgers))==109,"edge count")
    cases=[]
    for (job,_),links in zip(inputs,ledgers,strict=True):
        if any(not link["independent"] for link in links):
            raise ValueError("unverified mathematical evidence")
        row=check(job)
        need(row.pop("mode")==mode,"mode")
        if any(link["kind"]!="overlap" for link in links):
            need(row["status"]=="rejected" and row["stats"]["stage"]=="contacts","unsafe admission")
        cases.append(dict(result=row,links=links))
    return dict(cases=cases)


if __name__=="__main__":
    base=Path(__file__).resolve().parent.parent/"ms10q-r41-c17/candidate.json"
    print(json.dumps(run(int(sys.argv[1]),json.loads(base.read_text())),sort_keys=True,allow_nan=False))
