"""Descriptive energy audit requested after LONG. No changes to the decision rules."""
import csv,hashlib,json,gzip,sys,subprocess
from collections import Counter
from pathlib import Path
from reference import HERE

def require(ok):
    if not ok:
        raise ValueError("plateau account")

def projection(r):
    # The longer run has another opening solar reserve and operation namespace.
    return [[(n["id"],n["energy_J"],n["sleep"],n["depth"]) for n in r["nodes"]],
            r["heat_J"],r["spill_J"],r["chemical_J"],r["fees"],r["choices"],
            [(l["pool"],l["owner"]) for l in r["lots"]]]

def audit(lines,ref):
    rows=[]
    for j in range(4):
        key=f"v19p{j:02}"
        h=hashlib.sha256()
        paid=Counter()
        release=0
        residual=0
        income=Counter()
        denies=Counter()
        period={}
        energy={0:50,1:50}
        last=lastDeath=lastSleep=lastIrregular=peak=offered=spent=inactive=0
        for i in range(16384):
            line=next(lines)
            h.update(line)
            r=json.loads(line)
            require(r["config"]["pairId"]==key and r["index"]==i)
            if i<2048:
                require(projection(r)==projection(json.loads(next(ref))))
            if r["births"]:
                last=i+1
            if r["deaths"]:
                lastDeath=i+1
            after={n["id"]:n["energy_J"] for n in r["nodes"]}
            sleeping=tuple(n["id"] for n in r["nodes"] if n["sleep"])
            if sleeping:
                lastSleep=i+1
            if i==104:
                start=sum(after.values())
                before_spill=r["spill_J"]
                before_heat=r["heat_J"]
            if i>=105:
                peak=max(peak,max(energy.values()),max(after.values()))
                paidStep={f["actor"]:f["paid_J"] for f in r["fees"]}
                credited=Counter()
                for q in r["claims"]:
                    if q["kind"]=="recycle":
                        require((q["credit_J"],q["debit_J"])==(0,2))
                        paidStep[q["actor"]]+=2
                        release+=2
                        continue
                    require(q["kind"]=="light" and (q["credit_J"],q["debit_J"])==(8,10))
                    credited[q["actor"]]+=8
                for q in r["rejected"]:
                    denies[q["reason"]]+=1
                for dead in r["deaths"]:
                    require(paidStep[dead]==0)
                    paidStep[dead]=energy[dead]
                    residual+=energy[dead]
                require(set(after)==set(energy)-set(r["deaths"]) and
                        all(after[u]==energy[u]-paidStep[u]+credited[u] for u in after))
                require(r["chemical_J"]==0 and r["offer"]["chemical_J"]==0)
                free=sum(l["pool"]=="free" for l in r["lots"])
                require(free==1)
                paid.update(paidStep)
                income.update(credited)
                offered+=r["offer"]["light_J"]
                spent+=r["solarDebit_J"]
                inactive+=len(sleeping)
                if i>=112:
                    phase=i%16
                    require(len(credited)==(len(after) if phase<8 else 0))
                    marker=(after,sleeping)
                    if phase in period and period[phase]!=marker:
                        lastIrregular=i+1
                    period[phase]=marker
            energy=after
        line=next(lines)
        h.update(line)
        s=json.loads(line)
        require(s["type"]=="summary" and s["windows"]==16384)
        require(all(dict(period[p][0])=={u:8+4*min(p+1,15-p) for u in energy}
                    and not period[p][1] for p in range(16)))
        require(sum(energy.values())-start==sum(income.values())-sum(paid.values()))
        require(s["spill_J"]-before_spill==offered-spent and
                s["heat_J"]-before_heat==sum(paid.values())+spent-sum(income.values()))
        rows.append(dict(pairId=key,depth=s["maxDepth"],lastBirth=last,lastDeath=lastDeath,
            lastSleep=lastSleep,lastDifferentPhase=lastIrregular,alive=len(energy),free=free,
            waste=16-free-len(energy),peak=peak,sleepClosings=inactive,offered_J=offered,
            debit_J=spent,credit_J=sum(income.values()),fees_J=sum(paid.values())-release-residual,recycle_J=release,deaths_J=residual,
            spill_J=offered-spent,loss_J=spent-sum(income.values()),before_J=start,
            end_J=sum(energy.values()),rejected=sum(denies.values()),capDenied=denies["capacity"],
            sha256=h.hexdigest()))
    require(next(lines,None) is None and next(ref,None) is None)
    return rows

if __name__=="__main__":
    b=Path(sys.argv[1])
    path=b/"plateau.jsonl"
    if "--replay" in sys.argv:
        req="".join(json.dumps(dict(pairId=f"v19p{k:02d}",variant="full",capacity=16,
            step_s=900,windows=16384,chemical_J=960,solar_J=655360))+"\n" for k in range(4))
        with path.open("wb") as file:
            subprocess.run([b/"core20_0","-"],input=req.encode(),stdout=file,check=True)
    with path.open("rb") as f,gzip.open(HERE/"results/journal.jsonl.gz","rb") as archive:
        rows=audit(f,(line for line in archive if b'"windows":2048' in line and b'"type":"step"' in line))
    with (b/"plateau.csv").open("w") as out:
        w=csv.DictWriter(out,fieldnames=rows[0],lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    print("verified plateau",len(rows))
