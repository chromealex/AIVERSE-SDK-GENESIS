"""Audit finite C, H, O, Fe and P reservoirs and paired geochemical controls."""
import argparse
import json
from pathlib import Path
import subprocess


def run(bridge,inputs):
    request=json.dumps(dict(inputs,interval=1),separators=(",",":"))
    return json.loads(subprocess.check_output([bridge,request,"--geochemistry"]))


def reservoirs(iron,hydrogen=0):
    # Hold the mobile inventories fixed when changing geological reserves.
    return dict(ferrousMmol=iron,reducedHydrogenMmol=hydrogen,
                elements={"O":1800000+iron,"Fe":1000+iron,"H":2080000+2*hydrogen})


CASES={
    "earth":{},
    "no-weathering":{"weatheringPermille":0},
    "no-burial":{"burialPermille":0},
    "no-recycling":{"recyclingPermille":0},
    "iron-off":{"ironRate":0},
    "no-sinks":reservoirs(0),
    "hydrogen":reservoirs(0,80000),
    "mixed":reservoirs(120000,80000),
    "tracer":{"elements":{"Na":800000},"settlingPermille":{"Na":50},"releasePermille":{"Na":25},
              "solutePermille":{"Na":1000}},
    "no-light":{"lightPermille":0},
    "no-phosphorus":{"elements":{"P":0}},
    "no-cycles":{"cycles":0},
}


def balance(row):
    g=row["geology"]
    carbon=row["co2Mmol"]+g["rockCO2Mmol"]+row["cMmol"]+g["buriedCMmol"]+row["ch4Mmol"]
    iron=g["ferrousMmol"]+2*g["ferricMmol"]
    hydrogen=2*(row["h2Mmol"]+row["h2oMmol"]+2*row["ch4Mmol"]+g["waterMmol"]+g["reducedHydrogenMmol"])
    # Geological O2 is a diagnostic of bound atoms, not a second oxygen pool.
    oxygen=(2*(row["oxygenPpm"]+row["co2Mmol"]+g["rockCO2Mmol"])+row["h2oMmol"]+
            g["ferrousMmol"]+3*g["ferricMmol"]+g["waterMmol"])
    phosphorus=g["rockPMmol"]+g["dissolvedPMmol"]+g["sedimentPMmol"]+g["organicPMmol"]
    return carbon,iron,hydrogen,oxygen,phosphorus


def sink_energy(g):
    return -251429*g["ferrousMmol"]-743523*g["ferricMmol"]-237141*g["waterMmol"]


def audit(result):
    assert result["schema"]==10 and result["experiment"]=="geochemistry" and result["sinkResidualMilliJ"]==0
    assert result["elementBalance"] and result["energyResidualJ"]==0
    settings=result["settings"]
    rows=result["history"]
    assert len(rows)==513 and settings["interval"]==1
    initial=rows[0]["geology"]
    stocks=balance(rows[0])
    # Reconstruct the initial allocations without treating solvent molecules
    # or the additional P cycle as part of the free element transport.
    table=result["elements"]
    assert [e["Z"] for e in table]==list(range(1,119)) and len({e["symbol"] for e in table})==118
    water,ammonia,methane=result["solventMmol"]
    allocated={"C":stocks[0]+methane,"Fe":stocks[1],"O":stocks[3]+water,
               "H":stocks[2]+2*water+3*ammonia+4*methane,"P":stocks[4],"N":ammonia}
    for e in table:
        assert e["availableMmol"]==e["totalMmol"]*e["accessPermille"]//1000
        residual=e["mobileMmol"]+e["depositedMmol"]
        assert residual+(stocks[4] if e["symbol"]=="P" else 0)==e["unallocatedMmol"]
        assert e["availableMmol"]==e["mineralMmol"]+residual+allocated.get(e["symbol"],0)
    assert sum(e["mobileMmol"] for e in table)==rows[-1]["geology"]["mobileMmol"]
    assert sum(e["depositedMmol"] for e in table)==rows[-1]["geology"]["depositedMmol"]
    assert stocks[0]==400000 and stocks[1]==initial["ferrousMmol"]
    assert stocks[2]==80000+2*initial["reducedHydrogenMmol"] and stocks[3]==800000+stocks[1]
    for tick,r in enumerate(rows):
        g=r["geology"]
        assert r["tick"]==tick and balance(r)==stocks
        assert g["totalPMmol"]==stocks[4]
        assert all(v>=0 for k,v in g.items() if k.endswith("Mmol"))
        assert min(r[k] for k in ("oxygenPpm","co2Mmol","h2Mmol","cMmol","ch4Mmol","h2oMmol"))>=0
        assert r["potentialJ"]==-394*(r["co2Mmol"]+g["rockCO2Mmol"])-237*r["h2oMmol"]-51*r["ch4Mmol"]
        assert g["phosphorusPermille"]==min(1000,g["dissolvedPMmol"])
        assert g["sinkPotentialMilliJ"]==sink_energy(g)
        assert g["dissipatedTotalMilliJ"]==sink_energy(initial)-sink_energy(g)
        assert 2*g["geologicalOxygenMmol"]==g["ferricMmol"]+g["waterMmol"]
        if not tick:
            assert not r["oxygenPpm"] and not g["geologicalOxygenMmol"]
            continue
        p=rows[tick-1]
        a=p["geology"]
        assert g["mobileMmol"]==a["mobileMmol"]-g["settledMmol"]+g["releasedMmol"]
        assert g["depositedMmol"]==a["depositedMmol"]+g["settledMmol"]-g["releasedMmol"]
        assert g["settledMmol"]<=a["mobileMmol"] and g["releasedMmol"]<=a["depositedMmol"]
        assert 0<=g["waterActivityPermille"]<=1000
        f,o,d=r["fixedMmol"],r["oxidizedMmol"],r["reducedMmol"]
        assert min(f,o,d)>=0 and f+d<=p["co2Mmol"] and o<=min(p["cMmol"],p["oxygenPpm"])
        assert r["h2Mmol"]==p["h2Mmol"]-4*d and r["ch4Mmol"]==p["ch4Mmol"]+d
        assert r["h2oMmol"]==p["h2oMmol"]+2*d
        # Independently validate the sink allocation against its finite reserves.
        fe,h=g["ironSinkMmol"],g["hydrogenSinkMmol"]
        fe_limit=min(settings["ironRate"],a["ferrousMmol"]//4)
        h_limit=min(settings["hydrogenRate"],a["reducedHydrogenMmol"]//2)
        assert fe<=fe_limit and h<=h_limit
        assert fe+h==min(fe_limit+h_limit,p["oxygenPpm"]+f-o)
        assert g["ferrousMmol"]==a["ferrousMmol"]-4*fe and g["ferricMmol"]==a["ferricMmol"]+2*fe
        assert g["reducedHydrogenMmol"]==a["reducedHydrogenMmol"]-2*h
        assert g["waterMmol"]==a["waterMmol"]+2*h
        assert g["geologicalOxygenMmol"]==a["geologicalOxygenMmol"]+fe+h
        assert r["oxygenPpm"]==p["oxygenPpm"]+f-o-fe-h
        assert g["dissipatedMilliJ"]==sink_energy(a)-sink_energy(g)>=0
        assert r["aerobicJ"]==394*o and r["anaerobicJ"]==131*d
        assert p["potentialJ"]+r["lightJ"]==r["potentialJ"]+r["dissipatedJ"]+r["aerobicJ"]+r["anaerobicJ"]
        # Carbon transfers occur after the redox exchanges.
        weather,release=g["weatheredCO2Mmol"],g["returnedCO2Mmol"]
        burial,returned=g["burialFluxMmol"],g["returnedCMmol"]
        assert release<=a["rockCO2Mmol"] and returned<=a["buriedCMmol"] and burial<=f
        assert g["rockCO2Mmol"]==a["rockCO2Mmol"]+weather-release
        assert g["buriedCMmol"]==a["buriedCMmol"]+burial-returned
        assert r["co2Mmol"]==p["co2Mmol"]+o-f-d+release-weather
        assert r["cMmol"]==p["cMmol"]+f-o+returned-burial
        # Resolve P transfers from opening pools only.
        w,u,b,v,z=(g[k] for k in ("weatheredPMmol","uptakePMmol","buriedPMmol","recycledPMmol","upliftPMmol"))
        assert w<=a["rockPMmol"] and u<=a["dissolvedPMmol"] and b+v<=a["organicPMmol"] and z<=a["sedimentPMmol"]
        assert g["rockPMmol"]==a["rockPMmol"]+z-w
        assert g["dissolvedPMmol"]==a["dissolvedPMmol"]+w+v-u
        assert g["organicPMmol"]==a["organicPMmol"]+u-v-b
        assert g["sedimentPMmol"]==a["sedimentPMmol"]+b-z
    first_o2=next((x["tick"] for x in rows if x["oxygenPpm"]>0),-1)
    assert first_o2==result["events"]["firstOxygen"]
    return rows[-1]["geology"]


def suite(native):
    reference={}
    for mode in (0,1):
        bridge=native/f"specimens{mode}"
        ends={}
        events={}
        for name,inputs in CASES.items():
            result=run(bridge,inputs)
            ends[name]=audit(result)
            events[name]=result["events"]
            if name=="earth":
                assert result==run(bridge,inputs)
            summary=result["events"],ends[name]
            if mode==0:
                reference[name]=summary
            else:
                assert reference[name]==summary,name
        ref=ends["earth"]
        assert events["iron-off"]==events["no-sinks"]
        assert 0<events["iron-off"]["firstOxygen"]<events["earth"]["firstOxygen"]
        assert events["no-sinks"]["firstOxygen"]<events["hydrogen"]["firstOxygen"]
        assert events["no-phosphorus"]["firstLife"]==events["no-light"]["firstOxygen"]==-1
        assert ref["rockCO2Mmol"]>ends["no-weathering"]["rockCO2Mmol"]==0
        assert ref["buriedCMmol"]>ends["no-burial"]["buriedCMmol"]==0
        assert ref["sedimentPMmol"]>ends["no-burial"]["sedimentPMmol"]==0
        assert ref["dissolvedPMmol"]>ends["no-recycling"]["dissolvedPMmol"]
        assert ends["tracer"]["depositedMmol"]>0 and ends["tracer"]["waterActivityPermille"]<1000
        assert ref["geologicalOxygenMmol"]>ends["iron-off"]["geologicalOxygenMmol"]==0
        assert ends["no-sinks"]["geologicalOxygenMmol"]==ends["no-light"]["geologicalOxygenMmol"]==0
        assert ends["no-phosphorus"]["totalPMmol"]==0
        assert ends["hydrogen"]["waterMmol"]>0
        assert ends["mixed"]["waterMmol"]>0 and ends["mixed"]["ferricMmol"]>0
        assert ends["no-cycles"]["buriedCMmol"]==ends["no-cycles"]["rockCO2Mmol"]==0
        for bad in ({"cycles":2},{"ironRate":10001},{"burialPermille":-1},{"ferrousMmol":1000001}):
            p=subprocess.run([bridge,json.dumps(bad),"--geochemistry"],capture_output=True)
            assert p.returncode==1 and p.stderr and not p.stdout
        print(f"mode {mode}, {len(CASES)} geochemical histories and invalid input checks passed")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    suite(parser.parse_args().native)
