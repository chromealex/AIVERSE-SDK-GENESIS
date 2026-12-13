"""Audit the native coupled planet history without fitting biological outcomes."""
import argparse
import hashlib
import json
from math import isqrt
from pathlib import Path

from check_geochemistry import balance, sink_energy
from check_pulses import PAIR, invoke


def run(bridge,**inputs):
    result=invoke(bridge,inputs,"planet-history")
    if result.returncode:
        raise AssertionError((inputs,result.stderr))
    data=json.loads(result.stdout)
    assert data["schema"]==11 and data["experiment"]=="planetHistory"
    assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
    return data


def inventory(data):
    first=data["history"][0]
    c,fe,h,o,p=balance(first)
    water,ammonia,methane=data["solventMmol"]
    allocated={"C":c+methane,"Fe":fe,"H":h+2*water+3*ammonia+4*methane,
               "N":ammonia,"O":o+water,"P":p}
    assert [e["Z"] for e in data["elements"]]==list(range(1,119))
    for e in data["elements"]:
        mobile=e["mobileMmol"]+e["depositedMmol"]
        assert e["availableMmol"]==e["totalMmol"]*e["accessPermille"]//1000
        assert e["availableMmol"]==e["mineralMmol"]+mobile+allocated.get(e["symbol"],0)
    return c,fe,h,o,p


def chemistry(previous,row):
    g=row["geology"]
    a=previous["geology"]
    co2,h2,p=g["addedCO2Mmol"],g["addedH2Mmol"],g["addedPMmol"]
    f,o,d=row["fixedMmol"],row["oxidizedMmol"],row["reducedMmol"]
    assert min(f,o,d,co2,h2,p)>=0
    assert f+d<=previous["co2Mmol"]+co2 and o<=min(previous["oxygenPpm"],previous["cMmol"])
    assert row["h2Mmol"]==previous["h2Mmol"]-4*d and row["ch4Mmol"]==previous["ch4Mmol"]+d
    assert row["h2oMmol"]==previous["h2oMmol"]+2*d
    assert row["co2Mmol"]==(previous["co2Mmol"]+co2+o-f-d+g["returnedCO2Mmol"]-g["weatheredCO2Mmol"])
    assert row["cMmol"]==previous["cMmol"]+f-o+g["returnedCMmol"]-g["burialFluxMmol"]
    fe,hyd=g["ironSinkMmol"],g["hydrogenSinkMmol"]
    assert row["oxygenPpm"]==previous["oxygenPpm"]+f-o-fe-hyd
    assert g["geologicalOxygenMmol"]==a["geologicalOxygenMmol"]+fe+hyd
    assert g["ferrousMmol"]==a["ferrousMmol"]-4*fe
    assert g["reducedHydrogenMmol"]==a["reducedHydrogenMmol"]+h2-2*hyd
    assert g["rockPMmol"]==a["rockPMmol"]+p+g["upliftPMmol"]-g["weatheredPMmol"]
    assert g["mobileMmol"]==a["mobileMmol"]-g["settledMmol"]+g["releasedMmol"]
    assert g["depositedMmol"]==a["depositedMmol"]+g["settledMmol"]-g["releasedMmol"]
    assert g["dissipatedMilliJ"]==sink_energy(a)-sink_energy(g)>=0
    assert g["dissipatedTotalMilliJ"]==a["dissipatedTotalMilliJ"]+g["dissipatedMilliJ"]
    assert previous["potentialJ"]-394*co2+row["lightJ"]==(
        row["potentialJ"]+row["dissipatedJ"]+row["aerobicJ"]+row["anaerobicJ"])


def climate(row,prev,settings,water):
    g,h=row["geology"],row["planet"]
    flux=h["fluxPermille"]
    transmitted=1000-g["dimmingPermille"]
    assert g["effectiveLightPermille"]==min(1000,settings["lightPermille"]*flux*transmitted//1000000)
    absorbed=flux*transmitted*(1000-h["albedoUsed"])//1000000
    assert h["absorbedPermille"]==absorbed
    assert h["emissionMilliK"]==100*isqrt(isqrt(2550**4*absorbed//710))
    assert h["weatheringPermille"]<=settings["weatheringPermille"]
    carbon=(prev["co2Mmol"] if prev else row["co2Mmol"])+g["addedCO2Mmol"]
    def div(v,d):
        return v//d if v>=0 else -((-v)//d)
    pressure=h["pressurePa"]
    rise=33000+div(20000*(carbon-100000),carbon+100000)
    assert h["greenhouseMilliK"]==rise*2*pressure//(pressure+101400)
    equilibrium=273150+settings["temperatureC"]*1000+h["emissionMilliK"]-255000+h["greenhouseMilliK"]-33000
    opening=prev["planet"]["climateMilliK"] if prev else equilibrium
    assert h["climateMilliK"]==opening+div(equilibrium-opening,4)
    if row["tick"]:
        wet=273160<=row["temperatureMilliK"]<=584191 and pressure>=612
        free=1000-h["icePermille"]
        assert g["liquidWaterMmol"] in (0,water*free//1000)
        if not wet:
            assert not g["liquidWaterMmol"]
        if not water:
            assert not h["icePermille"]
        assert h["glaciated"]==(h["icePermille"]>(350 if prev["planet"]["glaciated"] else 699))
        assert h["iceTransition"]==(h["glaciated"]!=prev["planet"]["glaciated"])


def audit(data):
    settings=data["settings"]
    rows=data["history"]
    assert settings["interval"]==1 and len(rows)==settings["generations"]+1
    c,fe,h,o,p=inventory(data)
    initial=rows[0]["planet"]["pressurePa"]
    assert initial==settings["pressurePa"]
    co2=h2=phosphorus=lost=impacts=eruptions=0
    collapses=extinctions=0
    collapsing=extinct=False
    carry=0
    for tick,row in enumerate(rows):
        planet,g=row["planet"],row["geology"]
        assert row["tick"]==tick
        climate(row,rows[tick-1] if tick else None,settings,data["solventMmol"][0])
        assert planet["ageMilliMa"]==(4540000*tick+256)//512
        assert planet["coreK"]>planet["mantleK"]>0
        for key in ("tectonicPermille","magneticPermille","icePermille"):
            assert 0<=planet[key]<=1000
        for key in ("longitudeA","longitudeB"):
            assert 0<=planet[key]<360000
        assert 0<=planet["lossPa"]<=initial//2-lost
        if tick:
            prev=rows[tick-1]["planet"]
            request=prev["backgroundPa"]*settings["escapePermille"]*planet["xuvPermille"]+carry
            denominator=10000000*settings["gravityMilliG"]
            assert planet["lossPa"]==min(prev["backgroundPa"],request//denominator)
            carry=request%denominator if planet["backgroundPa"] else 0
            assert planet["albedoUsed"]==prev["albedoPermille"]
        assert planet["separationMilliDeg"]==(planet["longitudeB"]-planet["longitudeA"])%360000
        assert planet["albedoPermille"]==290+260*planet["icePermille"]*settings["iceFeedbackPermille"]//1000000
        lost+=planet["lossPa"]
        assert planet["lostPa"]==lost
        assert planet["pressurePa"]==initial-lost and planet["backgroundPa"]==initial//2-lost
        denominator=7*512-2*tick
        assert planet["luminosityPermille"]==(5000*512+denominator//2)//denominator
        square=settings["orbitMilliAu"]**2
        assert planet["fluxPermille"]==(planet["luminosityPermille"]*1000000+square//2)//square
        co2+=g["addedCO2Mmol"]
        h2+=g["addedH2Mmol"]
        phosphorus+=g["addedPMmol"]
        impacts+=g["impacts"]
        eruptions+=g["eruptions"]
        if not settings.get("pulses"):
            assert (planet["impactCount"],planet["eruptionCount"])==(impacts,eruptions)
            assert (planet["co2TotalMmol"],planet["h2TotalMmol"],planet["phosphorusTotalMmol"])==(co2,h2,phosphorus)
        assert (g["externalCO2Mmol"],g["externalH2Mmol"],g["externalPMmol"])==(co2,h2,phosphorus)
        assert balance(row)==(c+co2,fe,h+2*h2,o+2*co2,p+phosphorus),tick
        assert g["totalPMmol"]==p+phosphorus and g["externalPotentialJ"]==-394*co2
        assert g["sinkPotentialMilliJ"]==sink_energy(g)
        assert row["potentialJ"]==-394*(row["co2Mmol"]+g["rockCO2Mmol"])-237*row["h2oMmol"]-51*row["ch4Mmol"]
        assert all(v>=0 for k,v in g.items() if k.endswith("Mmol"))
        assert min(row[k] for k in ("oxygenPpm","co2Mmol","h2Mmol","cMmol","ch4Mmol","h2oMmol"))>=0
        if tick:
            chemistry(rows[tick-1],row)
        else:
            assert not (co2 or h2 or phosphorus or lost or impacts or eruptions)
        # Reconstruct the five-step crisis windows from raw population counts.
        current=[v["count"] for v in row["lines"]]
        old=[v["count"] for v in rows[tick-5]["lines"]] if tick>=5 else [0]*4
        initial_lines=sum(x>0 for x in old)
        missing=sum(x>0 and y==0 for x,y in zip(old,current,strict=True))
        collapse=sum(old)>0 and 4*sum(current)<=sum(old)
        extinction=initial_lines>=2 and 4*missing>=3*initial_lines
        collapses+=collapse and not collapsing
        extinctions+=extinction and not extinct
        collapsing,extinct=collapse,extinction
        assert planet["population"]==sum(current) and planet["livingLines"]==sum(x>0 for x in current)
        assert (planet["collapses"],planet["extinctions"])==(collapses,extinctions)
    return [r["planet"] for r in rows]


def controls(bridge):
    fingerprints=[]
    def checked(**inputs):
        data=run(bridge,interval=1,**inputs)
        planets=audit(data)
        encoded=json.dumps(data,sort_keys=True,separators=(",",":")).encode()
        fingerprints.append(hashlib.sha256(encoded).digest())
        return data,planets

    raw=run(bridge)
    full,earth=checked()
    assert len(earth)==513
    assert raw["events"]==full["events"]
    assert all(r==full["history"][r["tick"]] for r in raw["history"])
    assert full==run(bridge,interval=1)
    for count in (0,87,321):
        prefix,_=checked(generations=count)
        assert prefix["history"]==full["history"][:count+1]
    end=earth[-1]
    assert end["coreK"]<earth[0]["coreK"] and end["mantleK"]<earth[0]["mantleK"]
    assert end["lostPa"]>0 and end["impactCount"]>0 and end["eruptionCount"]>0
    assert any(p["convergencePermille"] for p in earth) and any(p["divergencePermille"] for p in earth)
    _,fixed=checked(mobilityPermille=0)
    assert all(p["tectonicPermille"]==0 and p["longitudeA"]==fixed[0]["longitudeA"]
               and p["longitudeB"]==fixed[0]["longitudeB"] for p in fixed)
    _,unshielded=checked(dynamoPermille=0)
    assert all(p["magneticPermille"]==0 for p in unshielded)
    assert any(p["magneticPermille"] for p in earth)
    _,retained=checked(escapePermille=0,generations=128)
    assert all(p["pressurePa"]==retained[0]["pressurePa"] and not p["lostPa"] for p in retained)
    _,heavy=checked(gravityMilliG=4000,generations=128)
    assert 0<heavy[-1]["lostPa"]<earth[128]["lostPa"]
    _,cold=checked(orbitMilliAu=1800,generations=128)
    _,reflect=checked(orbitMilliAu=1800,iceFeedbackPermille=0,generations=128)
    assert any(p["icePermille"] and p["albedoPermille"]>290 for p in cold)
    assert any(p["icePermille"] for p in reflect)
    assert all(p["albedoPermille"]==290 for p in reflect)
    _,no_hits=checked(bombardmentPermille=0)
    _,no_vents=checked(eruptionPermille=0)
    _,other=checked(seed=793)
    assert any((p["impactCount"],p["eruptionCount"])!=(s["impactCount"],s["eruptionCount"])
               for p,s in zip(earth,other,strict=True))
    for p,h,v in zip(earth,no_hits,no_vents,strict=True):
        assert h["impactCount"]==v["eruptionCount"]==0
        assert h["eruptionCount"]==p["eruptionCount"] and v["impactCount"]==p["impactCount"]
    manual,_=checked(bombardmentPermille=0,eruptionPermille=0,pulses=PAIR,generations=128)
    g=manual["history"][100]["geology"]
    assert (g["impacts"],g["eruptions"])==(1,1)
    assert (g["addedPMmol"],g["addedCO2Mmol"],g["addedH2Mmol"])==(200,1000,500)
    combined,_=checked(pulses=PAIR,generations=128)
    assert combined["history"][:100]==full["history"][:100]
    for key,amount in (("externalPMmol",200),("externalCO2Mmol",1000),("externalH2Mmol",500)):
        assert combined["history"][-1]["geology"][key]==full["history"][128]["geology"][key]+amount
    checked(cycles=0,generations=128)
    checked(orbitMilliAu=500,gravityMilliG=100,pressurePa=10000000,temperatureC=600,
            escapePermille=1000,seed=2147483647,waterPermille=0)
    checked(orbitMilliAu=3000,gravityMilliG=5000,pressurePa=1,temperatureC=-273)
    limited,_=checked(co2Stock=1000000,elements={"P":10000000},eruptionPermille=1000)
    assert limited["history"][-1]["geology"]["externalPMmol"]==0
    assert limited["history"][-1]["geology"]["externalCO2Mmol"]==0
    for pulses,expected in ((1,0),(24,1)):
        shock,_=checked(pulses=[dict(tick=440+2*i,kind="impact",heatMilliK=200000) for i in range(pulses)])
        assert shock["history"][-1]["planet"]["extinctions"]==expected
    for key,bad in (("seed",-1),("mobilityPermille",-1),("dynamoPermille",1001),
                    ("orbitMilliAu",499),("gravityMilliG",0),("escapePermille",1001),
                    ("bombardmentPermille",-1),("eruptionPermille",1001),("iceFeedbackPermille",1001)):
        reply=invoke(bridge,{key:bad},"planet-history")
        assert reply.returncode==1 and reply.stderr and not reply.stdout,key
    return fingerprints


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder=parser.parse_args().native
    runs=[controls(folder/f"specimens{mode}") for mode in (0,1)]
    assert runs[0]==runs[1],"History outputs differ across numeric modes"
    print(f"{len(runs[0])} audited histories per mode, matching replay, prefixes, controls and budgets")
