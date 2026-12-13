"""Generate or replay B, C, water-column F and diagnostic outputs."""
import argparse
import csv
import io
import json
from collections import defaultdict
from decimal import Decimal as D, getcontext
from math import fsum
from pathlib import Path
import column as m

getcontext().prec = 60
Y = m.YEAR
E = ("P","Si")
write = False


def record(name,text):
    path = Path(name)
    if write:
        path.write_text(text)
    if path.read_text()!=text:
        raise ValueError(f"{name} differs")


def table(name,heading,rows):
    data = io.StringIO()
    out = csv.writer(data,lineterminator="\n")
    out.writerow(heading.split())
    out.writerows(rows)
    record(name+".csv",data.getvalue())


def masses(state):
    return [dict(sorted((k,v) for k,v in l.items() if k not in m.META)) for l in state["layers"]]


def audit(name):
    """Independent high precision signed flow reconstruction at every interval."""
    start = s = m.setup(name)
    rows = defaultdict(list)
    worst = D(0)
    for step in range(1,401):
        before = m.stocks(s["layers"])
        s,log = m.advance(s,m.window(s,Y//4))
        predicted = {key:D(str(v)) for key,v in before.items()}
        last = {}
        for tag,i,a,j,b,v in log:
            if a.split(".")[0]!=b.split(".")[0] or v<0:
                raise ArithmeticError((name,step,i,a,tag))
            q = D(str(v))
            predicted[i,a] -= q
            predicted[j,b] += q
            last[i,a] = last[j,b] = tag
            rows[tag,i,a,j,b].append(v)
        for key,v in m.stocks(s["layers"]).items():
            err = abs(predicted[key]-D(str(v)))
            if v<0 or err>max(1,D(str(before[key])))*D("1e-10"):
                raise ArithmeticError((name,step,key,last.get(key,"no transfer"),err))
            worst = max(worst,err)
        if step==200:
            check = json.loads(json.dumps(s,sort_keys=True,allow_nan=False))
            w = m.window(s,Y//4)
            m.require(m.advance(s,w)==m.advance(check,w),name,"checkpoint")
            s = check
    flows = [[*k,fsum(v)] for k,v in sorted(rows.items())]
    a,b = [m.totals(x["layers"]) for x in (start,s)]
    residual = {e:b[e]-v for e,v in a.items()}
    for e,r in residual.items():
        m.require(abs(r)<=1e-10*max(1,a[e]),name,e,r)
    # Independent electron sink check for the abiotic subset.
    def q(a,b):
        return fsum(v for tag,_,x,_,y,v in flows if tag=="redox" and (x,y)==(a,b))
    oxygen = q("O2.air","O2.used")+q("O2.aq","O2.used")
    electrons = (3*q("N.n2","N.no2")+5*q("N.n2","N.no3")+q("Fe.II","Fe.III")
                 +8*q("S.sulfide","S.sulfate")+14*q("Fe.pyrite","Fe.II"))
    m.require(abs(4*oxygen-electrons)<1e-10 and q("H2.aq","H2.used")==0,name,"electron budget")
    # Positive sign = acid delivered to the prescribed buffer.
    protons = (q("N.n2","N.no2")+q("N.n2","N.no3")-q("Fe.II","Fe.III")
               +3*q("Fe.III","Fe.oxide")+q("S.sulfide","S.sulfate")
               -5*q("S.sulfide","S.zero")+q("S.sulfide","S.fes")+2*q("Fe.pyrite","Fe.II"))
    return dict(initial=masses(start),final=masses(s),end_s=s["time_s"],step_s=Y//4,
                flags=s["flags"],flows=flows,residualMol=residual,peakStepMol=float(worst),
                redoxHplusMol=protons,redoxO2Mol=oxygen,electronResidual=4*oxygen-electrons),s


def values(s):
    return [[r[i] for r in m.profile(s)] for i in (4,5)]


def errors(a,b):
    return [max(abs(u-v) for u,v in zip(x,y)) for x,y in zip(values(a),values(b))]


def diagnostics(state, label, factor):
    for e, v in zip(E, values(state)):
        yield [label,factor,e,*v,fsum(v[-2:])/2-fsum(v[:2])/2]


def sensitivity(base):
    batch = []
    for key in m.FACTORS:
        for scale in (.5,2.):
            s = m.integrate("B10",**{key:scale})
            batch.append((key,scale,s))
    match = []
    for i,(k,f,s) in enumerate(batch):
        for j,g,r in batch[:i]:
            p,si = errors(s,r)
            if max(p,si)<=1e-8:
                match.append([k,f,j,g,p,si])
    table("equivalent","factor1 scale1 factor2 scale2 maxP maxSi",match)
    table("sensitivity","factor scale element upper lower middle deep bed delta",
          (row for k,f,s in [("base",1,base),*batch] for row in diagnostics(s,k,f)))
    fine = m.integrate("B10",sub=8)
    records = []
    for n in (1,2,4,8):
        normal = m.integrate("B10",sub=n)
        reverse = m.integrate("B10",sub=n,reverse=True)
        for e,err,order in zip(E,errors(normal,fine),errors(normal,reverse)):
            records.append([n,Y//n,e,err,order,err<.1 if n==4 else ""])
    table("time","substeps dt_s element maxVsEight orderEffect passAtFour",records)


def horizons():
    rows = []
    for initial in (0.,1.,2.):
        s = m.setup("B10",initial=initial)
        day,_ = m.advance(s,m.window(s,m.c3.DAY))
        for e,v in zip(E,values(day)):
            rows.append([initial,day["time_s"],e,*v,"",""])
        streak = 0
        first = None
        for year in range(1,1001):
            old = s
            for _ in range(4):
                s,_ = m.advance(s,m.window(s,Y//4))
            changes = errors(s,old)
            streak = streak+1 if max(changes)<1e-4 else 0
            if streak==10 and first is None:
                first=year
            if year in (1,10,100,1000):
                for e,v,d in zip(E,values(s),changes):
                    rows.append([initial,s["time_s"],e,*v,d,first or ""])
    table("horizons","initial time_s element upper lower middle deep bed maxAnnualChange firstPlateauYear",rows)


def bounds(ledger):
    records=[]
    with open("observations/scores.csv") as f:
        scores=list(csv.DictReader(f))
    for e in E:
        opening=fsum(l[e] for l in ledger["initial"])
        delivered=fsum(v for tag,_,a,_,b,v in ledger["flows"] if tag in ("river","vent") and b==e)
        all_mol=fsum(v for l in ledger["initial"] for k,v in l.items() if k.split(".")[0]==e)
        for r in scores:
            if r["element"]!=e or r["model"]!="B10" or r["band"]!="gradient":
                continue
            floor=.75*float(r["observed"])
            inv=next(x["observed"] for x in scores if x["section"]==r["section"]
                     and x["element"]==e and x["band"]=="inventory" and x["model"]=="B10")
            for label,mol in (("supplied",opening+delivered),("all",all_mol)):
                bound=mol*1e6*9.81/25e6
                records.append([r["section"],e,label,mol,inv,bound,floor,bound<floor])
    table("bounds","section element budget mol observedInventoryMol maxDelta minRequired excluded",records)


def main():
    global write
    parser = argparse.ArgumentParser()
    parser.add_argument("--write",action="store_true")
    write = parser.parse_args().write
    all_runs={}
    profiles=[]
    states=[]
    for case in m.B+m.C:
        data,state=audit(case)
        all_runs[case]=data
        if case in m.B:
            profiles.extend(m.profile(state))
        for i,l in enumerate(state["layers"]):
            fields=["P","Si","N.dissolved","N.nh4","N.no2","N.no3","O2.aq","Fe.II",
                    "Fe.III","S.sulfate","S.sulfide"]
            states.append([case,i,l["kg"],l["T"],35,l["top"],l["bottom"],
                           *[l[k]*1e6/l["kg"] for k in fields],l["Fe.oxide"],l["Fe.pyrite"]])
    # Never overwrite the frozen input to station scoring.
    saved=write
    write=False
    table("profiles","model layer top_dbar bottom_dbar phosphateUmolKg silicateUmolKg",profiles)
    write=saved
    record("ledger.json", json.dumps(all_runs,sort_keys=True,allow_nan=False,indent=1)+"\n")
    table("states","case layer kg tempC sp topDbar bottomDbar P Si N2asN NH4 NO2 NO3 O2 FeII FeIII sulfate sulfide oxideMol pyriteFeMol",states)
    bounds(all_runs["B10"])
    sensitivity(m.integrate("B10"))
    horizons()
    print("B/C balances audited at every step. F and factor controls reproduced.")


if __name__=="__main__":
    main()
