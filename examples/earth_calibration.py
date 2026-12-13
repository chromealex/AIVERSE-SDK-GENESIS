"""Fit one pressure coefficient, then test epochs withheld from all fits."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess
from fit_interior import fit

DOCS=Path(__file__).resolve().parents[1]/"docs"


def simulate(bridge,**settings):
    request=json.dumps(dict(settings,interval=1))
    result=json.loads(subprocess.check_output([bridge,request,"--earth-history"]))
    if not result["elementBalance"] or result["energyResidualJ"] or result["sinkResidualMilliJ"]:
        raise ValueError(f"Unbalanced {settings}")
    if len(result["history"])!=513:
        raise ValueError("Incomplete history")
    return result


def pressure_fit(rows):
    # The same star and initial pressure as in the paired reference.
    # XUV photons are independent of the magnetic and biological states.
    forcing=[row["planet"]["xuvPermille"] for row in rows[1:]]
    def endpoint(k):
        background=50700
        carry=0
        for flux in forcing:
            lost,carry=divmod(background*k*flux+carry,10**10)
            background-=lost
        return 50700+background
    grid=[(abs(p-98550),k,p) for k in range(1001) for p in (endpoint(k),)]
    return min(grid)


def interval(rows,young,old):
    return [r for r in rows if young*512<=4540*(512-r["tick"])<=old*512]


def summary(label,data):
    r=data["history"]
    p=r[-1]["planet"]
    s=data["settings"]
    arch=interval(r,2500,3000)
    sturtian=interval(r,659,717)
    marinoan=interval(r,635,645)
    cambrian=interval(r,485,540)
    pc=interval(r,252,360)
    return dict(case=label,seed=s["seed"],transport=s["heatTransportPermille"],
                radiogenic=s["radiogenicPermille"],escape=s["escapePermille"],
                geography=s["geography"],shortEvents=s["shortEvents"],acute=s["acutePermille"],
                mantleK=p["mantleK"],heatGW=p["surfaceHeatGW"],pressurePa=p["pressurePa"],
                archMinK=min(x["planet"]["mantleK"] for x in arch),
                archMaxK=max(x["planet"]["mantleK"] for x in arch),
                pressure207Pa=r[207]["planet"]["pressurePa"],pressure208Pa=r[208]["planet"]["pressurePa"],
                glaciatedSteps=sum(x["planet"]["glaciated"] for x in r),
                sturtianIce=sum(x["planet"]["glaciated"] for x in sturtian),
                marinoanIce=sum(x["planet"]["glaciated"] for x in marinoan),
                firstLife=data["events"]["firstLife"],firstOxygen=data["events"]["firstOxygen"],
                cambrianMinPpm=min(x["oxygenPpm"] for x in cambrian),
                cambrianMaxPpm=max(x["oxygenPpm"] for x in cambrian),
                pcPeakPpm=max(x["oxygenPpm"] for x in pc),
                finalO2ppm=r[-1]["oxygenPpm"],finalMilliK=r[-1]["temperatureMilliK"],
                population=p["population"],culture=data["events"]["cumulativeCulture"])


def series(bridge,pairs):
    old=dict(heatTransportPermille=1000,radiogenicPermille=1000,escapePermille=500)
    for label,options in (("original",dict(old,geography=0,shortEvents=0)),
                          ("pressure-only",dict(heatTransportPermille=1000,radiogenicPermille=1000,
                                                geography=0,shortEvents=0)),
                          ("thermal-only",dict(geography=0,shortEvents=0,escapePermille=500)),
                          ("fits-only",dict(geography=0,shortEvents=0)),
                          ("geography-only",dict(old,shortEvents=0)),
                          ("clock-only",dict(old,geography=0)),
                          ("without-map",dict(geography=0)),("without-clock",dict(shortEvents=0)),
                          ("without-acute",dict(acutePermille=0))):
        yield summary(label,simulate(bridge,**options))
    for h,r,_,_ in pairs:
        yield summary("thermal-grid",simulate(bridge,heatTransportPermille=h,radiogenicPermille=r))
    for seed in range(32):
        yield summary("ensemble",simulate(bridge,seed=seed))


def table(rows):
    buf=io.StringIO()
    writer=csv.DictWriter(buf,fieldnames=rows[0].keys(),lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    return buf.getvalue()


def report(bridge,write):
    ref=simulate(bridge)
    err,k,p=pressure_fit(ref["history"])
    pair,accepted=fit()
    settings=ref["settings"]
    if (k,p)!=(settings["escapePermille"],ref["history"][-1]["planet"]["pressurePa"]):
        raise ValueError("Native pressure control differs from fitted result")
    if pair!=(settings["heatTransportPermille"],settings["radiogenicPermille"]):
        raise ValueError("Native thermal control differs from fitted result")
    print("Pressure absolute error, coefficient, endpoint",err,k,p)
    rows=[summary("reference",ref),*series(bridge,accepted)]
    for key in ("thermal-grid","ensemble"):
        subset=[r for r in rows if r["case"]==key]
        print(key,len(subset))
        for field in ("archMinK","archMaxK","sturtianIce","marinoanIce","firstLife","firstOxygen",
                      "cambrianMaxPpm","pcPeakPpm","finalO2ppm"):
            values=[r[field] for r in subset]
            print(field,min(values),max(values))
    # No event is added to the calibration or the natural-history ensemble.
    # One specified impact tests the resolution of the acute response.
    pulses=[dict(tick=400,kind="impact",heatMilliK=160000,dimmingPermille=800)]
    samples=[]
    for step in (1,7,30):
        result=simulate(bridge,bombardmentPermille=0,eruptionPermille=0,pulses=pulses,stepDays=step)
        state=result["history"][400]
        samples.append(dict(stepDays=step,**state["clock"],population=state["planet"]["population"],
                            nextHeat=result["history"][401]["clock"]["peakHeatMilliK"]))
    for name,value in (("earth-calibration.csv",table(rows)),("earth-clock.csv",table(samples))):
        path=DOCS/name
        if write:
            path.write_text(value,encoding="utf-8")
        if value!=path.read_text(encoding="utf-8"):
            raise ValueError(f"Mismatch in {name}")
    print(len(rows),"histories and",len(samples),"short-event controls")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    report(args.bridge.resolve(),args.write)
