"""Evaluate prescribed Earth disturbances without assigning years to ticks."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess


def cases():
    hit=dict(kind="impact",tick=380)
    gas=dict(kind="eruption",tick=380)
    yield "control",{},[]
    yield "dust",{},[dict(hit,dimmingPermille=1000)]
    yield "heat",{},[dict(hit,heatMilliK=100000)]
    yield "phosphorus",{},[dict(hit,phosphorusMmol=1000)]
    yield "dust-P",{},[dict(hit,dimmingPermille=1000,phosphorusMmol=1000)]
    yield "impact",{},[dict(hit,heatMilliK=100000,dimmingPermille=1000,phosphorusMmol=1000)]
    yield "aerosol",{},[dict(gas,dimmingPermille=500)]
    yield "carbon",{},[dict(gas,co2Mmol=10000)]
    yield "hydrogen",{},[dict(gas,h2Mmol=40000)]
    yield "hydrogen-spread",{},[dict(gas,tick=380+14*i,h2Mmol=4000) for i in range(10)]
    yield "inert-H2",{"hydrogenRate":0},[dict(gas,h2Mmol=40000)]
    yield "inert-H2-spread",{"hydrogenRate":0},[dict(gas,tick=380+14*i,h2Mmol=4000) for i in range(10)]
    yield "eruption",{},[dict(gas,co2Mmol=10000,h2Mmol=40000,dimmingPermille=500)]
    yield "both",{},[dict(hit,heatMilliK=100000,dimmingPermille=1000,phosphorusMmol=1000),
                     dict(gas,co2Mmol=10000,h2Mmol=40000,dimmingPermille=500)]
    for rate in (0,600):
        settings=dict(elements={"P":0},weatheringPermille=rate)
        yield f"no-P-{rate}",settings,[]
        yield f"add-P-{rate}",settings,[dict(hit,tick=80,phosphorusMmol=1000)]


def trial(bridge,name,settings,schedule):
    request=dict(settings,pulses=schedule,interval=1)
    result=json.loads(subprocess.check_output([bridge,json.dumps(request),"--geochemistry"]))
    history=result["history"]
    assert len(history)==513 and result["elementBalance"]
    assert result["energyResidualJ"]==result["sinkResidualMilliJ"]==0
    return dict(case=name,firstLife=result["events"]["firstLife"],
                firstFix=next((r["tick"] for r in history if r["fixedMmol"]),-1),
                fix380=history[380]["fixedMmol"],fixTotal=sum(r["fixedMmol"] for r in history),
                oxygen400=history[400]["oxygenPpm"],oxygen512=history[-1]["oxygenPpm"],
                h2SinkTotal=sum(r["geology"]["hydrogenSinkMmol"] for r in history),
                h2Remaining=history[-1]["geology"]["reducedHydrogenMmol"],
                dissolvedP=history[-1]["geology"]["dissolvedPMmol"])


def report(bridge):
    rows=[trial(bridge,*case) for case in cases()]
    index={r["case"]:r for r in rows}
    assert index["control"]["fix380"]>0
    assert index["dust"]["fix380"]==index["heat"]["fix380"]==0
    for name in ("inert-H2","inert-H2-spread"):
        assert index[name]["h2Remaining"]==40000 and index[name]["h2SinkTotal"]==0
        for key in ("firstLife","firstFix","fixTotal","oxygen400","oxygen512","dissolvedP"):
            assert index[name][key]==index["control"][key]
    for name in ("hydrogen","hydrogen-spread","eruption","both"):
        row=index[name]
        assert row["h2SinkTotal"]*2+row["h2Remaining"]==40000
    assert index["no-P-600"]["fixTotal"]==index["add-P-0"]["fixTotal"]==0
    assert index["add-P-600"]["fixTotal"]>0
    output=io.StringIO()
    table=csv.DictWriter(output,fieldnames=rows[0].keys(),lineterminator="\n")
    table.writeheader()
    table.writerows(rows)
    return output.getvalue()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    data=report(args.bridge.resolve())
    path=Path(__file__).resolve().parents[1]/"docs"/"pulse-trials.csv"
    print(data,end="")
    if args.write:
        path.write_text(data,encoding="utf-8")
    if data!=path.read_text(encoding="utf-8"):
        raise ValueError("Disturbance histories differ from the checked-in report")
