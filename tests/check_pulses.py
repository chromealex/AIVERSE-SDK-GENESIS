"""Check simultaneous pulses, external atoms, forcing decay and input limits."""
import argparse
import json
from pathlib import Path
import subprocess

from check_geochemistry import balance, sink_energy


PAIR=[
    dict(kind="impact",tick=100,heatMilliK=5000,dimmingPermille=500,phosphorusMmol=200),
    dict(kind="eruption",tick=100,dimmingPermille=300,co2Mmol=1000,h2Mmol=500),
]


def invoke(bridge,inputs,method="geochemistry"):
    request=inputs if isinstance(inputs,str) else json.dumps(inputs,separators=(",",":"))
    return subprocess.run([bridge,request,"--"+method],capture_output=True,text=True)


def run(bridge,**inputs):
    result=invoke(bridge,inputs)
    if result.returncode:
        raise AssertionError(result.stderr)
    data=json.loads(result.stdout)
    assert data["experiment"]=="geochemistry"
    assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
    return data


def audit(result,baseline,schedule):
    rows=result["history"]
    settings=result["settings"]
    assert len(rows)==len(baseline["history"])==settings["generations"]+1
    c,fe,h,o,p=balance(baseline["history"][0])
    heat=dim=0
    for tick,(row,control) in enumerate(zip(rows,baseline["history"],strict=True)):
        g=row["geology"]
        assert row["tick"]==control["tick"]==tick
        now=[event for event in schedule if event["tick"]==tick]
        def added(key):
            return sum(event.get(key,0) for event in now)
        assert g["impacts"]==sum(event["kind"]=="impact" for event in now)
        assert g["eruptions"]==sum(event["kind"]=="eruption" for event in now)
        heat=heat//2+added("heatMilliK")
        dim=min(1000,dim//2+added("dimmingPermille"))
        assert g["impactHeatMilliK"]==heat and g["dimmingPermille"]==dim
        assert row["temperatureMilliK"]==control["temperatureMilliK"]+heat
        assert g["effectiveLightPermille"]==settings["lightPermille"]*(1000-dim)//1000
        dc,dh,dp=added("co2Mmol"),added("h2Mmol"),added("phosphorusMmol")
        assert (g["addedCO2Mmol"],g["addedH2Mmol"],g["addedPMmol"])==(dc,dh,dp)
        c+=dc
        h+=2*dh
        o+=2*dc
        p+=dp
        assert balance(row)==(c,fe,h,o,p),tick
        assert g["totalPMmol"]==p
        if not tick:
            continue
        prev=rows[tick-1]
        a=prev["geology"]
        # The three sources enter different pools. Keep geological hydrogen
        # separate from the H2 stock used by the carbon reduction pathway.
        assert g["rockPMmol"]==a["rockPMmol"]+dp+g["upliftPMmol"]-g["weatheredPMmol"]
        assert g["reducedHydrogenMmol"]==a["reducedHydrogenMmol"]+dh-2*g["hydrogenSinkMmol"]
        assert row["h2Mmol"]==prev["h2Mmol"]-4*row["reducedMmol"]
        expected=(prev["co2Mmol"]+dc+row["oxidizedMmol"]-row["fixedMmol"]-row["reducedMmol"]
                  +g["returnedCO2Mmol"]-g["weatheredCO2Mmol"])
        assert row["co2Mmol"]==expected
        assert row["oxygenPpm"]==(prev["oxygenPpm"]+row["fixedMmol"]-row["oxidizedMmol"]
                                  -g["ironSinkMmol"]-g["hydrogenSinkMmol"])
        assert g["dissipatedMilliJ"]==sink_energy(a)-sink_energy(g)
        # CO2 adds its own formation potential. The prescribed temperature
        # anomaly is not a chemical energy source.
        assert prev["potentialJ"]-394*dc+row["lightJ"]==(
            row["potentialJ"]+row["dissipatedJ"]+row["aerobicJ"]+row["anaerobicJ"])
        if g["effectiveLightPermille"]==0:
            assert row["fixedMmol"]==row["lightJ"]==0


def controls(bridge):
    inputs=dict(generations=128,interval=1)
    reference=run(bridge,**inputs)
    assert reference==run(bridge,**inputs,pulses=[])
    paired=run(bridge,**inputs,pulses=PAIR)
    audit(paired,reference,PAIR)
    reverse=run(bridge,**inputs,pulses=PAIR[::-1])
    assert paired["history"]==reverse["history"] and paired["events"]==reverse["events"]
    rows=paired["history"]
    assert rows[100]["lightJ"]<reference["history"][100]["lightJ"]
    assert rows[101]["geology"]["impactHeatMilliK"]==2500
    assert rows[101]["geology"]["dimmingPermille"]==400
    assert rows[-1]["geology"]["impactHeatMilliK"]==rows[-1]["geology"]["dimmingPermille"]==0
    # Off-grid event must be reported even if the output cadence skips its tick.
    sparse=run(bridge,generations=128,interval=128,pulses=PAIR)
    assert [r for r in sparse["history"] if r["tick"]==100]==[rows[100]]
    assert sparse["history"][-1]==rows[-1]
    # Simultaneous events with clamping, another event during decay, and
    # injections on both ends of the legal time interval. No sorting required.
    sequence=[
        dict(kind="eruption",tick=16,co2Mmol=100000,h2Mmol=100000,phosphorusMmol=100000),
        dict(kind="impact",tick=1,dimmingPermille=750,heatMilliK=1501),
        dict(kind="eruption",tick=1,dimmingPermille=800,heatMilliK=1270),
        dict(kind="impact",tick=2,dimmingPermille=15,heatMilliK=23),
    ]
    short=dict(generations=16,interval=1,lightPermille=791)
    multi=run(bridge,**short,pulses=sequence)
    audit(multi,run(bridge,**short),sequence)
    assert multi["history"][1]["geology"]["dimmingPermille"]==1000
    assert multi["history"][2]["geology"]["dimmingPermille"]==515
    many=[dict(kind="impact",tick=1,dimmingPermille=1) for _ in range(32)]
    assert run(bridge,generations=1,pulses=many)["history"][-1]["geology"]["impacts"]==32
    return paired["events"],rows[-1],multi["history"][-1]


def reject_invalid(bridge):
    def reject(inputs,method="geochemistry"):
        result=invoke(bridge,inputs,method)
        assert result.returncode==1 and result.stderr and not result.stdout,inputs

    impact=dict(kind="impact",tick=1)
    eruption=dict(kind="eruption",tick=1)
    for value in (None,{},42,[None],["impact"],[{}],[{"tick":1}],[{"kind":"impact"}],
                  [impact]*33,[dict(impact,kind="other")],[dict(impact,tick=0)],
                  [dict(impact,tick=2)],[dict(impact,tick=True)],[dict(impact,unknown=1)],
                  [dict(impact,h2Mmol=1)],[dict(impact,co2Mmol=1)]):
        reject(dict(generations=1,pulses=value))
    for name,limit in (("heatMilliK",200000),("dimmingPermille",1000),
                       ("phosphorusMmol",100000),("co2Mmol",100000),("h2Mmol",100000)):
        for bad in (-1,limit+1,"2",1.25):
            reject(dict(pulses=[dict(eruption,**{name:bad})]))
    reject(dict(cycles=0,pulses=[dict(impact,phosphorusMmol=1)]))
    reject(dict(pulses=[dict(eruption,h2Mmol=100000)]*11))
    reject(dict(co2Stock=900001,pulses=[dict(eruption,co2Mmol=100000)]))
    reject('{"pulses":[{"kind":"impact","tick":1,"tick":2}]}')
    reject('{"pulses":[],"pulses":[]}')
    reject(dict(pulses=PAIR),"intelligence")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    native=parser.parse_args().native
    summaries=[]
    for mode in (0,1):
        bridge=native/f"specimens{mode}"
        summaries.append(controls(bridge))
        reject_invalid(bridge)
        print(f"mode {mode}, simultaneous pulses, decay, budgets and input validation passed")
    assert summaries[0]==summaries[1]
