"""Exercise the actual packaged GENESIS bridge. No simulation in this reader."""
from pathlib import Path
from collections import Counter
import csv,gzip,hashlib,json,os,subprocess,sys
from readers import audit,validation
from reference import digest,normalize,HERE

def check(ok,why):
    if not ok:
        raise ValueError(why)

def configs():
    for key in range(16):
        c=dict(pairId=f"v19p{key:02d}",variant="full",step_s=900,capacity=8,
               solar_J=10240,chemical_J=960,windows=96)
        yield "m19",c
        yield "half",dict(c,step_s=450)
        yield "no_recycle",dict(c,variant="no_recycle")
        yield "limited",dict(c,capacity=2)
        yield "expanded",dict(c,capacity=16)
        yield "flat",dict(c,variant="flat")
        yield "zero",dict(c,variant="zero",solar_J=0,chemical_J=0)
    for key in range(4):
        yield "long",dict(pairId=f"v19p{key:02d}",variant="full",capacity=16,windows=2048,
                          step_s=900,solar_J=81920,chemical_J=960)

def analyze(label,c,raw,golden):
    q=audit.check(raw,c)
    evidence=validation.Lineage([0,1])
    counts=Counter()
    lots=[dict(id=i,owner=i if i<2 else -1,pool="bound" if i<2 else "free")
          for i in range(c["capacity"])]
    live={i:dict(id=i,sleep=False,energy_J=50) for i in range(2)}
    solar=c["solar_J"]
    chemical=c["chemical_J"]
    heat=spill=0
    history={}
    for i,line in enumerate(raw[:-1]):
        r=json.loads(line)
        if label in ("m19","half"):
            ref=golden[c["pairId"]+"-"+str(c["step_s"])][i]
            check(digest(normalize(r))==ref,f'M19 mismatch {q["runId"]} window {i}')
        free=any(l["pool"]=="free" for l in lots)
        active=any(not n["sleep"] and n["energy_J"]>=45 for n in live.values())
        counts["noFree"]+=not free
        counts["noParent"]+=not active
        counts["joint"]+=free and active
        counts["materialOnlyBlock"]+=active and not free
        counts["energyOnlyBlock"]+=free and not active
        counts["bothBlocked"]+=not free and not active
        counts["noExternal"]+=not any(r["offer"].values())
        counts["birthWindows"]+=bool(r["births"])
        counts["rejected"]+=len(r["rejected"])
        counts["deadFees"]+=sum(f["dead"] for f in r["fees"])
        expected={u:n["energy_J"] for u,n in live.items()}
        due=0
        for f,d in zip(r["fees"],r["choices"]):
            u=f["actor"]
            price=(1 if d["sleep"] else 4)+int(d["sleep"]!=live[u]["sleep"])
            check(d["actor"]==u and f["dead"]==(price>expected[u])
                  and f["paid_J"]==(0 if f["dead"] else price),"price")
            if f["dead"]:
                due+=expected.pop(u)
            else:
                due+=price
                expected[u]-=price
        credits=Counter()
        used=Counter()
        for a in r["claims"]:
            kind=a["kind"]
            u=a["actor"]
            counts[kind]+=1
            if kind in ("light","chemical"):
                used[kind]+=a["debit_J"]
            elif kind=="bind":
                expected[u]-=20
                expected[a["to"]]=14
                due+=6
                if a["lot"] in history:
                    tick,cause=history.pop(a["lot"])
                    check(tick<i and a["cause"]==cause,"reuse")
                    counts["reuse"]+=1
            else:
                expected[u]-=a["debit_J"]
                if kind=="recycle":
                    l=lots[a["lot"]]
                    check(l["pool"]=="waste" and l["cause"]==a["cause"],"release")
                    history[a["lot"]]=(i,a["operationId"])
            if a["credit_J"]:
                credits[a["to"]]+=a["credit_J"]
            check(expected[u]>=0,"premature credit")
            due+=a["heat_J"]
        for u,credit in credits.items():
            expected[u]+=credit
        for channel in ("light","chemical"):
            check(used[channel]<=r["offer"][channel+"_J"],"excess")
        solar-=r["offer"]["light_J"]
        chemical-=used["chemical"]
        spill+=r["offer"]["light_J"]-used["light"]
        heat+=due
        check((solar,chemical,spill,heat,due)==tuple(r[x] for x in
              ("solar_J","chemical_J","spill_J","heat_J","windowHeat_J")),"source")
        live={n["id"]:n for n in r["nodes"]}
        lots=r["lots"]
        check({u:n["energy_J"] for u,n in live.items()}==expected,"individual accounts")
        evidence.step(r)
    e=evidence.report()
    check(q["maxDepth"]==e["maxDepth"]==len(e["witness"])-1 and
          q["liveDepth"]==(-1 if not live else e["lastLiveDepth"]),"lineage")
    names="""noFree noParent joint materialOnlyBlock energyOnlyBlock bothBlocked noExternal
             birthWindows rejected deadFees light chemical exchange recycle reuse""".split()
    return dict(test=label,pairId=c["pairId"],runId=q["runId"],windows=c["windows"],
         alive=q["alive"],extinct=int(q["extinct"]),emptyAt=e["emptyAt"],births=q["births"],
         deaths=q["deaths"],lastBirths=e["lastBirths"],lastDeaths=e["lastDeaths"],
         coexist=q["coexist"],maxDepth=q["maxDepth"],liveDepth=q["liveDepth"],
         reached=int(q["reached1000"]),witness=">".join(map(str,e["witness"])),
         **{k:counts[k] for k in names},solar_J=solar,chemical_J=chemical,heat_J=heat,
         spill_J=spill,personal_J=sum(n["energy_J"] for n in live.values()),
         sha256=hashlib.sha256(b"".join(raw)).hexdigest())

def inspect(source,golden,archive=None):
    rows=[]
    for label,c in configs():
        lines=[next(source) for _ in range(c["windows"]+1)]
        rows.append(analyze(label,c,lines,golden))
        if archive:
            archive.writelines(lines)
        if len(rows) in (32,112,116):
            print("verified",len(rows),flush=True)
    check(next(source,None) is None,"trailing")
    return rows

def invoke(binary,request):
    return subprocess.check_output([binary,request])

def main(b,readback,only=None):
    golden=json.loads((HERE/"golden.json").read_text())
    root=HERE/"results"
    if readback:
        with gzip.open(root/"journal.jsonl.gz","rb") as f:
            rows=inspect(f,golden)
    else:
        requests=b/"requests.jsonl"
        requests.write_text("".join(json.dumps(c)+"\n" for _,c in configs()))
        for mode in (("0","1") if only is None else (only,)):
            binary=b/("core20_"+mode)
            for name,p in (("sample",HERE.parents[1]/"docs/core20/input.json"),
                           ("first",HERE/"first.json")):
                check(invoke(binary,p)==(root/(name+".jsonl")).read_bytes(),name)
            with requests.open("rb") as f,subprocess.Popen([binary,"-"],stdin=f,stdout=subprocess.PIPE) as proc:
                if mode=="0":
                    with (b/"journal.jsonl.gz").open("wb") as file, gzip.GzipFile(
                            filename="",fileobj=file,mode="wb",mtime=0,compresslevel=5) as archive:
                        rows=inspect(proc.stdout,golden,archive)
                else:
                    second=inspect(proc.stdout,golden)
                    if only is None:
                        check(rows==second,"mode mismatch")
                    else:
                        rows=second
                check(proc.wait()==0,"plugin exit")
    dest="mode1.csv" if only=="1" else "series.csv"
    with (b/dest).open("w") as f:
        writer=csv.DictWriter(f,fieldnames=rows[0],lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    print("verified",len(rows),sum(x["windows"] for x in rows),"windows")

if __name__=="__main__":
    main(Path(sys.argv[1]).resolve(),len(sys.argv)>2 and sys.argv[2]=="--readback",sys.argv[2] if len(sys.argv)>2 and sys.argv[2] in ("0","1") else None)
