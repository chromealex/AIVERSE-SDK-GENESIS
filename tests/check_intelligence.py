"""Reproduce the uncalibrated Earth scenario and its single-factor controls."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess


CASES={
    "earth":{},
    "dark":{"lightPermille":0},
    "no-transmission":{"transmissionPermille":0},
    "no-challenge":{"challengePermille":0},
    "no-nitrogen":{"elements":{"N":0}},
    "no-phosphorus":{"accessPermille":{"P":0}},
    "no-iron":{"elements":{"Fe":0}},
    "no-magnesium":{"accessPermille":{"Mg":0}},
    "no-sulfur":{"elements":{"S":0}},
    "bind-rock":{"rockPermille":1000,"elements":{"Si":500000,"Al":200000}},
    "no-chemical":{"hydrogenStock":0},
    "no-oxygen-atoms":{"elements":{"O":0}},
    "methane":{"alternatives":1,"temperatureC":-175,"waterPermille":0,"methanePermille":1000,
               "elements":{"C":1400000,"H":4080000}},
    "ammonia":{"alternatives":1,"temperatureC":-50,"waterPermille":0,"ammoniaPermille":1000,
               "elements":{"N":1100000,"H":3080000}},
    "mixed":{"alternatives":1,"temperatureC":-50,"waterPermille":50,"ammoniaPermille":1000,
             "methanePermille":1000,"elements":{"N":1100000,"C":1400000,"H":7180000}},
}
CASES["methane-off"]=dict(CASES["methane"],alternatives=0)
CASES["ammonia-off"]=dict(CASES["ammonia"],alternatives=0)
CASES["rock-only"]={"rockPermille":1000}
CASES["traces"]={"elements":{"Og":71,"He":29},"accessPermille":{"Og":500}}

EVENTS="firstLife firstOxygen multicellular mobile learning planning cumulativeCulture".split()
LINES=["water-photo","water-chemical","ammonia","methane"]
REPORT=Path(__file__).resolve().parents[1]/"docs/intelligence-controls.csv"


def call(bridge,inputs,method="intelligence"):
    raw=inputs if isinstance(inputs,str) else json.dumps(inputs,separators=(",",":"))
    output=json.loads(subprocess.check_output([bridge,raw,"--"+method]))
    assert output["schema"]==9 and output["experiment"]==method
    return output


def audit_inventory(result,table):
    entries=table["elements"]
    assert [e["Z"] for e in entries]==list(range(1,119))
    assert len({e["symbol"] for e in entries})==118
    assert result["solventMmol"]==table["solventMmol"]
    available={}
    rocks={}
    for e in entries:
        name=e["symbol"]
        assert e["availableMmol"]==e["totalMmol"]*e["accessPermille"]//1000
        assert e["mineralMmol"]>=0 and e["unallocatedMmol"]>=0
        rocks[name]=e["mineralMmol"]
        available[name]=e["availableMmol"]-rocks[name]-e["unallocatedMmol"]
    assert rocks["Al"]%2==0
    assert rocks["O"]==rocks["Mg"]+3*rocks["Al"]//2+2*rocks["Si"]+rocks["Ca"]+rocks["Fe"]
    water,ammonia,methane=result["solventMmol"]
    available["H"]-=2*water+3*ammonia+4*methane
    available["C"]-=methane
    available["N"]-=ammonia
    available["O"]-=water
    assert all(v==0 for k,v in available.items() if k not in ("H","C","O"))
    return available


def audit(result,table):
    atoms=audit_inventory(result,table)
    assert result["elementBalance"] and result["energyResidualJ"]==0
    rows=result["history"]
    assert len(rows)==513 and result["settings"]["interval"]==1
    births=[-1]*4
    losses=[-1]*4
    for t,r in enumerate(rows):
        assert r["tick"]==t
        assert [x["name"] for x in r["lines"]]==LINES
        for i,line in enumerate(r["lines"]):
            if line["bornAt"]==t:
                assert t>0 and births[i]<0 and r["liquidPermille"][max(0,i-1)]>0
                births[i]=t
            if line["extinctAt"]==t:
                assert births[i]>=0 and losses[i]<0
                losses[i]=t
            assert (line["bornAt"],line["extinctAt"])==(births[i],losses[i])
            assert (line["count"]>0)==(births[i]>=0 and losses[i]<0)
        o,c,h,q,m,w=(r[k] for k in ("oxygenPpm","co2Mmol","h2Mmol","cMmol","ch4Mmol","h2oMmol"))
        assert min(o,c,h,q,m,w)>=0
        assert atoms["H"]==2*h+4*m+2*w and atoms["C"]==c+q+m and atoms["O"]==2*o+2*c+w
        assert r["potentialJ"]==-394*c-51*m-237*w
        assert min(r["strategyPpm"])>=0 and sum(r["strategyPpm"]) in (0,1000000)
        if t==0:
            assert o==0 and not any(l["count"] for l in r["lines"])
            continue
        prev=rows[t-1]
        f,a,b=r["fixedMmol"],r["oxidizedMmol"],r["reducedMmol"]
        assert min(f,a,b)>=0 and f+b<=prev["co2Mmol"]
        assert not f or prev["lines"][0]["count"]>0
        assert o==prev["oxygenPpm"]+f-a and q==prev["cMmol"]+f-a
        assert c==prev["co2Mmol"]+a-f-b and h==prev["h2Mmol"]-4*b
        assert m==prev["ch4Mmol"]+b and w==prev["h2oMmol"]+2*b
        assert r["aerobicJ"]==394*a and r["anaerobicJ"]==131*b
        assert prev["potentialJ"]+r["lightJ"]==r["potentialJ"]+r["dissipatedJ"]+r["aerobicJ"]+r["anaerobicJ"]
        assert r["inherited"] & ~prev["repertoire"]==0
        if r["streak"]:
            assert r["streak"]==prev["streak"]+1
            assert len(r["transferPlan"])>=3 and 0<r["transferCost"]<=20
    first=lambda test: next((row["tick"] for row in rows if test(row)),-1)
    times=[min((t for t in births if t>=0),default=-1),first(lambda r:r["oxygenPpm"]>0)]
    for i,limit in enumerate((1,200000,200000)):
        times.append(first(lambda r:sum(r["strategyPpm"][i:])>=limit))
    times.extend([first(lambda r:r["transferPlan"]),first(lambda r:r["streak"]>=3)])
    assert times==[result["events"][key] for key in EVENTS]
    assert result["criterionNow"]==(rows[-1]["streak"]>=3)
    return times


def suite(native):
    out=io.StringIO()
    table=csv.writer(out,lineterminator="\n")
    table.writerow(["mode","scenario",*EVENTS,"criterionNow","O2ppm",*LINES,
                    "waterMmol","ammoniaMmol","methaneMmol","rockOmmol","energyResidualJ"])
    for mode in (0,1):
        bridge=native/f"specimens{mode}"
        raw=call(bridge,"{}")
        assert call(bridge,"{}")==raw
        for case,args in CASES.items():
            inventory=call(bridge,args,"elements")
            r=call(bridge,dict(args,interval=1))
            times=audit(r,inventory)
            final=r["history"][-1]
            counts=[line["count"] for line in final["lines"]]
            rock=inventory["elements"][7]["mineralMmol"]
            table.writerow([mode,case,*times,int(r["criterionNow"]),final["oxygenPpm"],*counts,
                            *r["solventMmol"],rock,r["energyResidualJ"]])
            if case in ("earth","traces"):
                assert raw["events"]==r["events"] and r["criterionNow"]
                assert all(row==r["history"][row["tick"]] for row in raw["history"])
                assert times==sorted(set(times)) and times[0]>0
                if case=="traces":
                    assert inventory["elements"][-1]["unallocatedMmol"]==35
            if case in ("dark","no-magnesium"):
                assert counts[1]>0 and times[1:]==[-1]*6
            if case=="no-transmission":
                assert times[-2]>0 and times[-1]==-1
                assert not any(row["inherited"] for row in r["history"])
            if case=="no-challenge":
                assert times[-1]==-1
            if case in ("no-nitrogen","no-phosphorus","no-sulfur","no-oxygen-atoms","methane-off","ammonia-off"):
                assert times[0]==-1
            if case=="no-iron":
                assert times[1]>0 and times[2]==-1 and not any(row["aerobicJ"] for row in r["history"])
            if case=="bind-rock":
                assert rock==1302000 and r["solventMmol"][0]==498000
            if case=="rock-only":
                assert rock==2000 and times[1]==-1
            if case=="mixed":
                assert r["solventMmol"]==[50000,1000000,1000000]
            if case in ("methane","ammonia"):
                i=LINES.index(case)
                assert counts[i]>0 and counts[i]==sum(counts) and times[1:]==[-1]*6
                assert r["solventMmol"][i-1]==sum(r["solventMmol"])==1000000
        for method in ("--elements","--intelligence"):
            for bad in ('{"elements":{"Xx":1}}','{"elements":{"Fe":1,"Fe":2}}','{"rockPermille":1001}',
                        '{"accessPermille":{"O":1001}}','{"elements":{"H":-1}}','{"waterPermille":-1}',
                        '{"oxygenPpm":1,"elements":{"O":1}}','{"elements":{"O":1.5}}'):
                test=subprocess.run([bridge,bad,method],capture_output=True)
                assert test.returncode==1 and test.stderr and not test.stdout
        print(f"mode {mode}: {len(CASES)} histories audited, default replay and rejection checks passed")
    return out.getvalue()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    report=suite(args.native)
    if args.write:
        REPORT.write_text(report,encoding="utf-8")
    assert report==REPORT.read_text(encoding="utf-8")
