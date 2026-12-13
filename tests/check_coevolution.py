"""Audit every sampled gas flux and reproduce the compact sensitivity table."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"examples"))
from planets import catalog, layers, profile, simulate


def call(bridge,**params):
    return json.loads(subprocess.check_output([bridge,json.dumps(params),"--coevolution"]))


def audit(result):
    assert result["schema"]==8 and result["experiment"]=="coevolution"
    rows=result["history"]
    assert result["interval"]==1 and len(rows)==result["generation"]+1
    assert rows[0]["tick"]==0 and rows[0]["oxygenPpm"]==0
    born=[-1]*3
    lost=[-1]*3
    for tick,r in enumerate(rows):
        assert tick==r["tick"] and 0<=r["oxygenPpm"]<=1000000-r["carbonDioxidePpm"]
        assert r["carbonDioxidePpm"]>=0
        assert [x["name"] for x in r["lines"]]==["photo","chemo","cloud"]
        for i,line in enumerate(r["lines"]):
            if line["bornAt"]==tick:
                assert tick>0 and born[i]<0 and result["nicheMask"]&(1<<i)
                born[i]=tick
            if line["extinctAt"]==tick:
                assert born[i]>=0 and lost[i]<0
                lost[i]=tick
            assert (line["bornAt"],line["extinctAt"])==(born[i],lost[i])
            assert (line["count"]>0)==(born[i]>=0 and lost[i]<0)
        if tick:
            a=rows[tick-1]
            assert r["fixedPpm"]==a["requestedFixationPpm"]*result["feedback"]
            assert r["respiredPpm"]==a["requestedRespirationPpm"]*result["feedback"]
            assert r["oxygenPpm"]==a["oxygenPpm"]+r["fixedPpm"]-r["respiredPpm"]-r["lostOxygenPpm"]
            assert r["carbonDioxidePpm"]==(a["carbonDioxidePpm"]-r["fixedPpm"]+
                r["respiredPpm"]-r["lostCarbonPpm"]+r["releasedCarbonPpm"])
        if born[0]<0 or born[0]==tick or not result["feedback"]:
            assert r["oxygenPpm"]==0
    assert result["firstLife"]==min((t for t in born if t>=0),default=-1)
    assert result["count"]==sum(line["count"] for line in rows[-1]["lines"])
    assert result["status"]==("living" if result["count"] else
                              "never-emerged" if result["firstLife"]<0 else "extinct")


def suite(native):
    assert profile("jupiter",500000)["temperatureC"]==-1
    out=io.StringIO()
    table=csv.writer(out,lineterminator="\n")
    table.writerow("mode world case Pa mask interior threshold first status photo chemo cloud O2ppm CO2ppm".split())
    def record(label,case,pressure,r):
        row=r["history"][-1]
        table.writerow([mode,label,case,pressure,r["nicheMask"],r["interiorPermille"],
            r["thresholdPermille"],r["firstLife"],r["status"],*[x["count"] for x in row["lines"]],
            row["oxygenPpm"],row["carbonDioxidePpm"]])

    for mode in (0,1):
        bridge=native/f"specimens{mode}"
        for world in ("earth","superEarth","ocean","redStar","locked","alteredAir"):
            run=call(bridge,preset=world,interval=1)
            audit(run)
            assert run==call(bridge,preset=world,interval=1)
            if world=="earth":
                assert run["firstLife"]==48 and next(x["tick"] for x in run["history"] if x["oxygenPpm"])==49
            record(world,"preset","",run)
        for key,recording in catalog().items():
            for case in (("temperate","dry") if recording["level"]=="unknown" else ("reference",)):
                for level in layers().get(key,[{}]):
                    pressure=level.get("pressurePa")
                    result=simulate(bridge,recording,case,overrides={"interval":1},
                                    pressure=pressure,coevolution=True)
                    r=result["result"]
                    audit(r)
                    assert r==call(bridge,**result["input"])
                    if pressure:
                        assert r["gasLayer"] and r["status"]=="never-emerged"
                    record(key,case,result["input"]["pressurePa"],r)
        for label,params in [("abiotic",dict(nicheMask=0)),("no-feedback",dict(feedback=0)),
                             ("dark",dict(lightPermille=0,nicheMask=2)),("vacuum",dict(pressurePa=0))]:
            r=call(bridge,interval=1,**params)
            audit(r)
            assert r["status"]==("living" if label in ("dark","no-feedback") else "never-emerged")
            assert all(x["oxygenPpm"]==0 for x in r["history"])
            record("earth",label,params.get("pressurePa",101325),r)
        cold=call(bridge,interval=1,temperatureC=-40,nicheMask=1,thresholdPermille=450,generations=512)
        audit(cold)
        assert cold["status"]=="extinct" and cold["firstLife"]==25
        assert cold["history"][-1]["lines"][0]["extinctAt"]==86
        for key,pressure,mask in (("earth",None,3),("earth",None,2),
                                  ("jupiter",100000,7),("jupiter",1000000,7)):
            for interior in (200,600,1000):
                for threshold in (450,600,750):
                    inputs=dict(interval=1,nicheMask=mask,interiorPermille=interior,thresholdPermille=threshold)
                    run=simulate(bridge,catalog()[key],"reference",overrides=inputs,
                                 pressure=pressure,coevolution=True)
                    r=run["result"]
                    audit(r)
                    if pressure:
                        assert all(x["oxygenPpm"]==x["waterMilli"]==0 for x in r["history"])
                    record(key,"sweep",run["input"]["pressurePa"],r)
    return out.getvalue()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    report=ROOT/"docs/coevolution.csv"
    results=suite(args.native)
    if args.write:
        report.write_text(results,encoding="utf-8")
    assert results==report.read_text(encoding="utf-8")
    print(f"{len(results.splitlines())-1} audited histories, both numeric modes")
