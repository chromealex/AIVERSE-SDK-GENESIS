"""End-to-end audit of element transport and water activity through GENESIS."""
import json
from pathlib import Path
import subprocess
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"examples"))
from properties import SYMBOLS


def invoke(bridge,inputs):
    args=inputs if isinstance(inputs,str) else json.dumps(inputs,separators=(",",":"))
    return subprocess.run([bridge,args,"--geochemistry"],capture_output=True,text=True)


def run(bridge,**settings):
    inputs=dict(interiorPermille=0,interval=1,generations=4)
    inputs.update(settings)
    output=invoke(bridge,inputs)
    if output.returncode:
        raise AssertionError(output.stderr)
    data=json.loads(output.stdout)
    assert data["schema"]==10 and data["experiment"]=="geochemistry"
    assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
    assert [r["tick"] for r in data["history"]]==list(range(inputs["generations"]+1))
    records=data["elements"]
    assert [e["symbol"] for e in records]==SYMBOLS
    for e in records:
        name=e["symbol"]
        assert e["totalMmol"]==inputs.get("elements",{}).get(name,e["totalMmol"])
        access=inputs.get("accessPermille",{}).get(name,1000)
        assert e["availableMmol"]==e["totalMmol"]*access//1000
        assert 0<=e["unallocatedMmol"]<=e["availableMmol"]-e["mineralMmol"]
        for key in ("settlingPermille","releasePermille","solutePermille"):
            if name in inputs.get(key,{}):
                assert e[key]==inputs[key][name]
        if name=="P":
            assert e["mobileMmol"]==e["depositedMmol"]==0
            assert e["unallocatedMmol"]==e["availableMmol"]
            continue
        assert min(e["mobileMmol"],e["depositedMmol"])>=0
        assert e["mobileMmol"]+e["depositedMmol"]==e["unallocatedMmol"]
    initial=sum(e["unallocatedMmol"] for e in records if e["symbol"]!="P")
    phosphorus=next(e["unallocatedMmol"] for e in records if e["symbol"]=="P")
    previous=initial
    for row in data["history"]:
        g=row["geology"]
        assert g["transportEvaluated"] is (row["tick"]>0)
        assert g["liquidWaterMmol"] in (0,data["solventMmol"][0])
        if not g["transportEvaluated"] or not g["liquidWaterMmol"]:
            assert g["waterActivityPermille"]==g["soluteMicromol"]==0
        assert sum(g[key] for key in ("rockPMmol","dissolvedPMmol","organicPMmol","sedimentPMmol"))==phosphorus
        assert g["mobileMmol"]==previous+g["releasedMmol"]-g["settledMmol"]
        previous=g["mobileMmol"]
        assert g["mobileMmol"]+g["depositedMmol"]==initial
        assert 0<=g["waterActivityPermille"]<=1000 and g["soluteMicromol"]>=0
    assert sum(e["mobileMmol"] for e in records)==previous
    return data


def all_symbols(bridge):
    # Synthetic accounting test. Every free atom swaps compartments on wet
    # steps. P has a separate ledger and may not enter the transfer maps.
    stock={s:1000+z for z,s in enumerate(SYMBOLS,1)}
    stock.update(H=4000000,O=4000000,Fe=2000000,C=1000000)
    access={s:750 for s in SYMBOLS}
    full={s:1000 for s in SYMBOLS if s!="P"}
    inputs=dict(elements=stock,accessPermille=access,settlingPermille=full,releasePermille=full)
    a=run(bridge,generations=3,**inputs)
    b=run(bridge,generations=4,**inputs)
    assert a["history"]==b["history"][:4]
    for odd,even in zip(a["elements"],b["elements"],strict=True):
        if odd["symbol"]=="P":
            continue
        amount=odd["unallocatedMmol"]
        assert amount>0
        assert odd["mobileMmol"]==even["depositedMmol"]==0
        assert odd["depositedMmol"]==even["mobileMmol"]==amount
    assert b==run(bridge,generations=4,**inputs)
    return b["history"][-1]["geology"]["mobileMmol"]


def solutes(bridge):
    # Same inventory, change only explicitly assumed dissolved particle load.
    inputs=dict(elements={"Na":50000,"Cl":50000,"P":100000},generations=512,
                settlingPermille={"Na":0,"Cl":0},releasePermille={"Na":0,"Cl":0})
    particles={"Na":1000,"Cl":1000}
    control=run(bridge,solutePermille={"Na":0,"Cl":0},**inputs)
    salt=run(bridge,solutePermille=particles,**inputs)
    assert control["history"][0]==salt["history"][0]
    for run_data in (control,salt):
        initial,first=(r["geology"] for r in run_data["history"][:2])
        assert initial["transportEvaluated"] is False and first["transportEvaluated"] is True
        assert initial["liquidWaterMmol"]==first["liquidWaterMmol"]==1000000
    for a,b in zip(control["history"][1:],salt["history"][1:],strict=True):
        ref=a["geology"]
        test=b["geology"]
        assert ref["waterActivityPermille"]==1000 and ref["soluteMicromol"]==0
        assert test["waterActivityPermille"]==909 and test["soluteMicromol"]==100000000
    assert control["history"][1]["lines"][0]["opportunity"]>salt["history"][1]["lines"][0]["opportunity"]
    assert 0<control["events"]["firstLife"]<salt["events"]["firstLife"]
    assert control["history"][-1]["oxygenPpm"]>salt["history"][-1]["oxygenPpm"]
    rates=dict(solutePermille=particles,settlingPermille={"Na":500,"Cl":500},releasePermille=particles)
    partial=run(bridge,elements=inputs["elements"],**rates)
    assert [r["geology"]["soluteMicromol"] for r in partial["history"][1:]]==[
        50000000,75000000,62500000,68750000]
    for dry in (dict(waterPermille=0),dict(temperatureC=-90)):
        empty=run(bridge,elements=inputs["elements"],**rates,**dry)
        assert all(r["geology"]["liquidWaterMmol"]==0 for r in empty["history"])
        for row in empty["history"][1:]:
            g=row["geology"]
            assert g["waterActivityPermille"]==g["depositedMmol"]==g["soluteMicromol"]==0
    # Water can be present as inventory, yet unavailable until the planet cools.
    cooling=run(bridge,interiorPermille=600,generations=32)
    assert cooling["solventMmol"][0]==1000000
    assert cooling["history"][1]["geology"]["liquidWaterMmol"]==0
    assert cooling["history"][-1]["geology"]["liquidWaterMmol"]==1000000
    blocked=run(bridge,elements=inputs["elements"],accessPermille={"Na":0,"Cl":0},**rates)
    assert blocked["history"][-1]["geology"]["soluteMicromol"]==0
    return control["history"][-1]["oxygenPpm"],salt["history"][-1]["oxygenPpm"]


def invalid(bridge):
    for key in ("settlingPermille","releasePermille","solutePermille"):
        for bad in ({"P":1},{"Na":-1},{"Na":1001},{"na":1},{"Xx":1},{"Cl":1.5},[]):
            assert invoke(bridge,{key:bad}).returncode==1,(key,bad)
        assert invoke(bridge,'{"'+key+'":{"Na":1,"Na":2}}').returncode==1


if __name__=="__main__":
    for mode in range(2):
        bridge=Path(sys.argv[1]).resolve()/f"specimens{mode}"
        total=all_symbols(bridge)
        before,after=solutes(bridge)
        invalid(bridge)
        print(f"{bridge.name} checked 118 inventories, {total} mobile mmol, final O2 {before}/{after} ppm")
