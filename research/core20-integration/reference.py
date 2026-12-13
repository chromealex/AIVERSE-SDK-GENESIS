"""Extract only reference digests from the immutable M19 control."""
from hashlib import sha256
import gzip,json,subprocess
from pathlib import Path

HERE=Path(__file__).resolve().parent
REV="cd580a780e59582c122216824c35d06bf7c26401"
ARCHIVE="1cf6f67299eb40a9c1e383965cc27af98b1b3573bc75c70a9081ebdbcecbfb34"
def digest(x):
    return sha256(json.dumps(x,sort_keys=True,separators=(",",":")).encode()).hexdigest()

def num(x):
    return -1 if x is None else int(x[1:])

def normalize(row):
    return {k:row[k] for k in ("index","begin_s","end_s","offer","fees","choices","deaths",
        "solar_J","chemical_J","solarDebit_J","chemicalDebit_J","windowHeat_J",
        "spill_J","heat_J","claims","rejected","nodes","lots","births","maxDepth","liveDepth","coexist")}

def project(r,totals,born):
    c=r["config"] if "config" in r else dict(pairId=r["pairId"],step_s=r["step_s"])
    run=f'C20-{c["pairId"]}-full-8-96-{c["step_s"]}-10240-960'
    def cause(x):
        return (x or "").replace(r["runId"],run)
    def relation(n):
        return dict(id=num(n["id"]),parent=num(n["parent"]),founder=num(n["founder"]),
                    bits={k:n[k] for k in ("bias","share","tag")},born=born[n["id"]],depth=n["depth"])
    claims=[dict(actor=num(q["actor"]),to=num(q["to"]),lot=num(q["lot"]),cause=cause(q["cause"]),
                 operationId=cause(q["operationId"]),kind=q["kind"],debit_J=q["debit_J"],
                 credit_J=q["credit_J"],heat_J=q["heat_J"]) for q in r["batch"]["claims"]]
    choices=[]
    fees=[]
    for a in r["proposal"]["order"]:
        item=r["choices"][a]
        q=item["order"] or {}
        choices.append(dict(actor=num(a),sleep=item["target"]=="sleep",kind=q.get("kind","none"),
                            to=num(q.get("to")),lot=num(q.get("lot"))))
        fees.append(dict(actor=num(a),paid_J=r["decision"]["paid_J"][a],dead=a in r["decision"]["dead"]))
    g=r["graphAfter"]
    for u in r["children"]:
        born[u]=r["index"]
    nodes=[dict(relation(n),energy_J=r["stockAfter"]["energy_J"][n["id"]],
                sleep=n["state"]=="sleep") for n in g["nodes"]]
    byname={n["id"]:n for n in g["nodes"]}
    births=[relation(byname[x["child"]]) for x in g["event"]["births"]]
    lots=[dict(id=num(l["id"]),owner=num(l["owner"]),pool=l["pool"],cause=cause(l["cause"]))
          for l in r["stockAfter"]["lots"]]
    totals["heat_J"]+=r["heat_J"]
    totals["spill_J"]+=r["solarSpill_J"]
    totals["liveDepth"]=max((n["depth"] for n in nodes),default=-1)
    totals["maxDepth"]=max(totals["liveDepth"],totals["maxDepth"])
    totals["coexist"]+=len({n["founder"] for n in nodes})==2
    return dict(totals,index=r["index"],begin_s=r["begin_s"],end_s=r["end_s"],
        offer=dict(light_J=r["absorbed_J"],chemical_J=r["chemical_J"]),fees=fees,choices=choices,
        solar_J=r["solarAfter_J"],chemical_J=r["chemicalAfter_J"],windowHeat_J=r["heat_J"],
        solarDebit_J=r["payment"]["solarDebit_J"],chemicalDebit_J=r["payment"]["chemicalDebit_J"],
        claims=claims,rejected=[dict(actor=num(a["actor"]),reason=a["reason"]) for a in r["batch"]["rejected"]],
        nodes=nodes,lots=lots,births=births,deaths=list(map(num,r["decision"]["dead"])))

def export():
    raw=subprocess.check_output(["git","show",REV+":research/ve19-integration/results/journal.jsonl.gz"])
    if sha256(raw).hexdigest()!=ARCHIVE:
        raise ValueError("M19 archive")
    import io
    records={}
    with gzip.GzipFile(fileobj=io.BytesIO(raw)) as f:
        for line in f:
            if b'"variant":"full"' not in line:
                continue
            r=json.loads(line)
            if r["index"]>=96:
                continue
            if r["index"]==0:
                totals=dict(heat_J=0,spill_J=0,maxDepth=0,coexist=0)
                born=dict(n0=-1,n1=-1)
            rec=records.setdefault(r["pairId"]+"-"+str(r["step_s"]),[])
            if len(rec)!=r["index"]:
                raise ValueError("M19 gap")
            rec.append(digest(project(r,totals,born)))
    if len(records)!=32 or any(len(x)!=96 for x in records.values()):
        raise ValueError("M19 coverage")
    return json.dumps(records,sort_keys=True,indent=1)+"\n"

if __name__=="__main__":
    print(export(),end="")
