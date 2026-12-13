"""Audit geography, event time scales and the legacy control through both native bridges."""
import argparse
import hashlib
import json
from math import exp
from pathlib import Path

from check_geochemistry import balance
from check_history import chemistry, inventory, run as planet_history
from check_pulses import PAIR, invoke


QUIET=dict(bombardmentPermille=0,eruptionPermille=0)
LEGACY=dict(geography=0,shortEvents=0,heatTransportPermille=1000,
            radiogenicPermille=1000,escapePermille=500)


def audit_map(v):
    grid=v["map"].split("\n")
    assert len(grid)==32 and all(len(line)==64 and set(line)<={"#","."} for line in grid)
    land={(x,y) for y,line in enumerate(grid) for x,cell in enumerate(line) if cell=="#"}
    assert 0<len(land)<2048
    tropical=sum(abs(31-2*y)/32<0.398 for x,y in land)
    polar=sum(abs(31-2*y)/32>0.917 for x,y in land)
    coast=sum(any(((x+dx)%64,y+dy) not in land for dx,dy in ((1,0),(-1,0),(0,1),(0,-1))
                  if 0<=y+dy<32) for x,y in land)

    def ratio(n,d):
        return (n*1000+d//2)//d

    assert v["landPermille"]==ratio(len(land),2048)
    assert v["tropicalLandPermille"]==ratio(tropical,len(land))
    assert v["polarLandPermille"]==ratio(polar,len(land))
    assert v["coastPermille"]==ratio(coast,len(land))


def audit(data):
    settings,rows=data["settings"],data["history"]
    assert len(rows)==settings["generations"]+1
    c,fe,h,o,p=inventory(data)
    co2=h2=phosphorus=carry=0
    albedo=290
    for tick,row in enumerate(rows):
        assert row["tick"]==tick
        planet,g=row["planet"],row["geology"]
        assert ("continents" in row)==bool(settings["geography"])
        assert ("clock" in row)==bool(settings["shortEvents"])
        offset,factor=0,1000
        if settings["geography"]:
            v=row["continents"]
            step=settings["mapInterval"]
            assert ("map" in v)==bool(step and (tick%step==0 or tick==settings["generations"]))
            if "map" in v:
                audit_map(v)
            land=v["landPermille"]-290
            offset=max(-40,min(40,int(land/8)+int((v["polarLandPermille"]-63)/4)))
            factor=max(0,min(2000,1000+land+v["tropicalLandPermille"]-375+int((v["coastPermille"]-300)/2)))
            assert (v["albedoOffsetPermille"],v["weatheringFactorPermille"])==(offset,factor)
        assert planet["albedoUsed"]==albedo+offset
        transmitted=1000-g["dimmingPermille"]
        assert planet["absorbedPermille"]==planet["fluxPermille"]*transmitted*(1000-albedo-offset)//1000000
        albedo=planet["albedoPermille"]
        rate=180+planet["tectonicPermille"]//4+570*planet["upliftPermille"]//1000
        weather=min(1000,(settings["weatheringPermille"]*rate//1000)*factor//1000)
        assert planet["weatheringPermille"]==weather
        co2+=g["addedCO2Mmol"]
        h2+=g["addedH2Mmol"]
        phosphorus+=g["addedPMmol"]
        assert (g["externalCO2Mmol"],g["externalH2Mmol"],g["externalPMmol"])==(co2,h2,phosphorus)
        assert g["externalPotentialJ"]==-394*co2
        assert balance(row)==(c+co2,fe,h+2*h2,o+2*co2,p+phosphorus),tick
        if tick:
            prev=rows[tick-1]
            chemistry(prev,row)
            # Carbon stock after redox and before rock transfer, including fractional carry.
            stock=prev["co2Mmol"]+g["addedCO2Mmol"]+row["oxidizedMmol"]-row["fixedMmol"]-row["reducedMmol"]
            transfer,carry=divmod(stock*row["liquidPermille"][0]*weather+carry,10**9)
            if transfer==stock:
                carry=0
            assert g["weatheredCO2Mmol"]==transfer,tick


def audit_pulse(rows,step):
    for tick,row in enumerate(rows):
        g,clock=row["geology"],row["clock"]
        hit=int(tick==100)
        assert (g["impacts"],g["eruptions"])==(hit,hit)
        assert (g["addedPMmol"],g["addedCO2Mmol"],g["addedH2Mmol"])==(200*hit,1000*hit,500*hit)
        assert g["impactHeatMilliK"]==g["dimmingPermille"]==0
        if not hit:
            assert not any(clock.values()),tick
    clock=rows[100]["clock"]
    assert (clock["peakHeatMilliK"],clock["peakDimmingPermille"])==(5000,800)
    assert (clock["heatMilliKDays"],clock["dimmingPermilleDays"])==(150000,292000)
    assert clock["meanHeatMilliK"]==clock["meanDimmingPermille"]==0
    assert clock["shadeMortalityPermille"]==1000*292000//(292000+365000)
    days=26*365
    assert clock["resolvedDays"]==days and clock["substeps"]==(days+step-1)//step

    def sampled(peak,tau):
        total=0
        for start in range(0,days,step):
            dt=min(step,days-start)
            total+=dt*peak*exp(-(start+dt/2)/tau)
        return round(total)

    assert clock["sampledHeatMilliKDays"]==sampled(5000,30)
    assert clock["sampledDimmingPermilleDays"]==sampled(800,365)


def controls(bridge):
    fingerprints=[]

    def checked(interval=1,**inputs):
        request=dict(interval=interval,**inputs)
        reply=invoke(bridge,request,"earth-history")
        if reply.returncode:
            raise AssertionError((request,reply.stderr))
        data=json.loads(reply.stdout)
        assert data["schema"]==12 and data["experiment"]=="earthHistory"
        assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
        assert all(data["settings"][k]==v for k,v in request.items())
        if interval==1:
            audit(data)
        fingerprints.append(hashlib.sha256(json.dumps(data,sort_keys=True,separators=(",",":")).encode()).digest())
        return data

    # Ignore only version labels and parameters that schema 11 cannot represent.
    compatible=checked(**LEGACY)
    old=planet_history(bridge,interval=1)
    for k in ("schema","experiment"):
        del compatible[k],old[k]
    for k in ("geography","shortEvents","heatTransportPermille","radiogenicPermille",
              "heatDays","dustDays","stepDays","acutePermille","mapInterval"):
        del compatible["settings"][k]
    assert compatible==old

    full=checked(mapInterval=37)
    assert full==checked(mapInterval=37)
    moving=full["history"]
    assert len({r["continents"]["map"] for r in moving if "map" in r["continents"]})>1
    sparse=checked(interval=128,mapInterval=37)["history"]
    assert [r["tick"] for r in sparse if "map" in r["continents"]]==[*range(0,513,37),512]
    assert all(r==moving[r["tick"]] for r in sparse)
    fixed=checked(mapInterval=37,mobilityPermille=0)["history"]
    assert all(r["continents"]==fixed[0]["continents"] for r in fixed if "map" in r["continents"])
    flat=checked(geography=0)["history"]
    for group,key in (("planet","albedoUsed"),("planet","absorbedPermille"),
                      ("planet","weatheringPermille"),("geology","weatheredCO2Mmol")):
        assert any(a[group][key]!=b[group][key] for a,b in zip(moving,flat,strict=True)),key

    pulse=dict(**QUIET,generations=128,pulses=PAIR,heatDays=30,dustDays=365,acutePermille=1000)
    for step in (1,7,30):
        audit_pulse(checked(**pulse,stepDays=step)["history"],step)
    slow=checked(**pulse,shortEvents=0)["history"][101]["geology"]
    assert (slow["impactHeatMilliK"],slow["dimmingPermille"])==(2500,400)

    # A nonzero mean at the highest allowed dose must also leave no artificial tail.
    strong=[dict(kind="impact",tick=1,heatMilliK=200000)]*32
    rows=checked(**QUIET,generations=2,pulses=strong,heatDays=3650,stepDays=30,
                 interiorPermille=0,temperatureC=35)["history"]
    event=rows[1]["clock"]
    assert event["heatMilliKDays"]==6400000*3650
    assert event["meanHeatMilliK"]==rows[1]["geology"]["impactHeatMilliK"]==7
    assert event["dryDays"]>0 and event["dryMortalityPermille"]==1000*event["dryDays"]//(event["dryDays"]+30)
    assert not any(rows[2]["clock"].values()) and rows[2]["geology"]["impactHeatMilliK"]==0

    for key,lo,hi in (("geography",0,1),("shortEvents",0,1),("mapInterval",0,512),
                      ("heatDays",1,3650),("dustDays",1,3650),("stepDays",1,30),
                      ("acutePermille",0,1000),("heatTransportPermille",250,3000),
                      ("radiogenicPermille",250,3000)):
        for bad in (lo-1,hi+1):
            reply=invoke(bridge,{key:bad},"earth-history")
            assert reply.returncode==1 and reply.stderr and not reply.stdout,(key,bad)
    reply=invoke(bridge,dict(geography=0,mapInterval=1),"earth-history")
    assert reply.returncode==1 and reply.stderr and not reply.stdout
    return fingerprints


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder=parser.parse_args().native
    runs=[controls(folder/f"specimens{mode}") for mode in (0,1)]
    assert runs[0]==runs[1],"Earth reconstruction differs across numeric modes"
    print(f"{len(runs[0])} histories per mode, matching replay, maps, pulses, budgets and schema 11 control")
