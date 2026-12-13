"""Run matched Earth systems and check withheld pressure and oxygen observations."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess


DOCS=Path(__file__).resolve().parents[1]/"docs"
MODERN_PA=98550
REFIT=dict(heatTransportPermille=1400,radiogenicPermille=2100)


def run(bridge,**settings):
    request=json.dumps(dict(settings,interval=1))
    result=json.loads(subprocess.check_output([bridge,request,"--earth-system"]))
    if result["schema"]!=13 or len(result["history"])!=513:
        raise ValueError("Incomplete history")
    if result["energyResidualJ"] or result["sinkResidualMilliJ"] or not result["elementBalance"]:
        raise ValueError(f"Budget failed for {settings}")
    return result


def compare(label,data):
    r=data["history"]
    p=r[-1]["planet"]
    s=data["settings"]
    g=r[-1]["outgassing"]
    end=r[-1].get("regional",{})
    oxygen=sum(i["fixedMmol"] for i in r)
    oxidized=sum(i["oxidizedMmol"] for i in r)
    iron=sum(i["geology"]["ironSinkMmol"] for i in r)
    hydrogen=sum(i["geology"]["hydrogenSinkMmol"] for i in r)
    if oxygen-oxidized-iron-hydrogen!=r[-1]["oxygenPpm"]:
        raise ValueError("Oxygen budget mismatch")
    if p["pressurePa"]+p["lostPa"]!=s["pressurePa"]+g["totalPa"]:
        raise ValueError("Pressure budget mismatch")
    return dict(case=label,seed=s["seed"],split=s["splitCrust"],gas=s["outgasPermille"],
                regional=s["regionalClimate"],transport=s["transportPermille"],
                heatTransport=s["heatTransportPermille"],radiogenic=s["radiogenicPermille"],
                initialPa=s["pressurePa"],nitrogenPa=s["mantleNitrogenPa"],
                crustK=p["crustK"] if s["splitCrust"] else "",mantleK=p["mantleK"],
                heatGW=p["surfaceHeatGW"],crustRadiogenicGW=p["crustRadiogenicGW"],
                pressure207Pa=r[207]["planet"]["pressurePa"],pressure208Pa=r[208]["planet"]["pressurePa"],
                addedPa=g["totalPa"],lostPa=p["lostPa"],pressurePa=p["pressurePa"],
                backgroundCO2Mmol=g["totalCO2Mmol"],backgroundH2Mmol=g["totalH2Mmol"],
                minMilliK=end.get("minMilliK",""),meanMilliK=r[-1]["temperatureMilliK"],
                maxMilliK=end.get("maxMilliK",""),finalIce=p["icePermille"],
                maxIce=max(i["planet"]["icePermille"] for i in r),
                liquidPermille=r[-1]["liquidPermille"][0],
                weatheredCO2=sum(i["geology"]["weatheredCO2Mmol"] for i in r),
                firstLife=data["events"]["firstLife"],firstOxygen=data["events"]["firstOxygen"],
                population=p["population"],grossO2=oxygen,oxidized=oxidized,ironSink=iron,
                hydrogenSink=hydrogen,finalO2ppm=r[-1]["oxygenPpm"])


def pressure_path(forcing,initial,reserve,rate):
    # Reconstruct the two transfers independently in the Earth orbit and 1 g control.
    back=initial//2
    release_carry=escape_carry=0
    values=[initial]
    for activity,xuv in forcing:
        released,release_carry=divmod(reserve*activity*rate+release_carry,128000000)
        reserve-=released
        back+=released
        lost,escape_carry=divmod(back*xuv*134+escape_carry,10000000000)
        back-=lost
        values.append(initial-initial//2+back)
    return values


def pressure_grid(bridge,reference):
    forcing=[(r["planet"]["volcanismPermille"],r["planet"]["xuvPermille"])
             for r in reference["history"][1:]]
    for initial,rate in itertools.product((10000,30000,50000,80000),(100,500,1000)):
        # Vary just the initial nitrogen stock. Do not select on the Archean estimates.
        def evaluate(stock):
            return pressure_path(forcing,initial,stock,rate)[-1]
        lo,hi=0,1000000
        if not evaluate(lo)<=MODERN_PA<=evaluate(hi):
            raise ValueError("Pressure target outside the bracket")
        while hi-lo>1:
            mid=(lo+hi)//2
            if evaluate(mid)<MODERN_PA:
                lo=mid
            else:
                hi=mid
        stock=min((lo,hi),key=lambda v:(abs(evaluate(v)-MODERN_PA),v))
        result=run(bridge,pressurePa=initial,mantleNitrogenPa=stock,outgasPermille=rate)
        actual=[r["planet"]["pressurePa"] for r in result["history"]]
        if actual!=pressure_path(forcing,initial,stock,rate):
            raise ValueError("Inconsistent gas history")
        yield compare("pressure-fit",result)


def scenarios(bridge):
    for crust,rate,regional in itertools.product((0,1),(0,500),(0,1)):
        settings=dict(splitCrust=crust,outgasPermille=rate,regionalClimate=regional)
        case="reference" if crust and rate and regional else "paired"
        result=run(bridge,**settings)
        yield compare(case,result)
        if case=="reference":
            reference=result
    yield compare("thermal-fit",run(bridge,**REFIT))
    for transport in (0,200,400,500,700,800,900,1000):
        yield compare("redistribution",run(bridge,transportPermille=transport))
    for key in ("mantleNitrogenPa","mantleCO2Mmol","mantleH2Mmol"):
        yield compare("no-"+key,run(bridge,**{key:0}))
    yield from pressure_grid(bridge,reference)
    for seed in range(32):
        yield compare("ensemble",run(bridge,seed=seed))


def report(bridge,write):
    rows=list(scenarios(bridge))
    out=io.StringIO()
    table=csv.DictWriter(out,fieldnames=rows[0].keys(),lineterminator="\n")
    table.writeheader()
    table.writerows(rows)
    path=DOCS/"earth-system.csv"
    if write:
        path.write_text(out.getvalue(),encoding="utf-8")
    if out.getvalue()!=path.read_text(encoding="utf-8"):
        raise ValueError("System controls differ from saved report")
    print(len(rows),"histories")
    for case in ("reference","pressure-fit","ensemble","redistribution"):
        subset=[r for r in rows if r["case"]==case]
        print(case,len(subset))
        for key in ("pressurePa","pressure207Pa","pressure208Pa","firstLife","grossO2",
                    "ironSink","hydrogenSink","finalO2ppm","maxIce"):
            values=[r[key] for r in subset]
            print(key,min(values),max(values),"positive",sum(v>0 for v in values))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    report(args.bridge.resolve(),args.write)
