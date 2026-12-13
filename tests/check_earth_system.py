"""Cross-check coupled native Earth histories, external fluxes, layer heat and regional maps."""
import argparse
import hashlib
import json
import math
from pathlib import Path

from check_geochemistry import balance, sink_energy
from check_history import chemistry, inventory
from check_pulses import PAIR, invoke
from check_reconstruction import audit_map


LIMITS={
    "splitCrust":(0,1),"crustSharePermille":(0,1000),"crustConductivityPermille":(250,3000),
    "mantleNitrogenPa":(0,1000000),"mantleCO2Mmol":(0,100000),"mantleH2Mmol":(0,100000),
    "outgasPermille":(0,1000),"regionalClimate":(0,1),"transportPermille":(0,1000),
}
THERMAL=("crustK","crustHeatGW","crustRadiogenicGW","mantleRadiogenicGW",
         "coreCarry","mantleCarry","crustCarry","mantleCapacity","crustCapacity")
GASES=(("nitrogenPa","NitrogenPa","Pa"),("co2Mmol","CO2Mmol","CO2Mmol"),("h2Mmol","H2Mmol","H2Mmol"))


def audit_heat(rows,cfg):
    split=cfg["splitCrust"]
    capacity={"core":6000,"mantle":18000-100*split,"crust":100*split}
    energy=None
    radiogenic=44*cfg["interiorPermille"]*cfg["radiogenicPermille"]//1000
    carry=0
    for tick,row in enumerate(rows):
        p=row["planet"]
        assert p["mantleCapacity"]==capacity["mantle"] and p["crustCapacity"]==capacity["crust"]
        assert p["radiogenicGW"]==p["mantleRadiogenicGW"]+p["crustRadiogenicGW"]==radiogenic
        assert p["crustRadiogenicGW"]==split*radiogenic*cfg["crustSharePermille"]//1000
        decay,carry=divmod(3*radiogenic+carry,1000)
        radiogenic-=decay
        current={}
        for layer,size in capacity.items():
            remainder=p[layer+"Carry"]
            assert abs(remainder)<max(1,size)
            current[layer]=size*p[layer+"K"]+remainder
        if not split:
            assert p["crustK"]==p["crustHeatGW"]==0
        if energy is not None:
            # Opening fluxes drive the following interval. Signed remainders store sub-kelvin heat.
            old=rows[tick-1]["planet"]
            out=old["crustHeatGW"] if split else old["surfaceHeatGW"]
            assert current["core"]-energy["core"]==-old["coreHeatGW"]
            assert current["mantle"]-energy["mantle"]==old["coreHeatGW"]+old["mantleRadiogenicGW"]-out
            assert current["crust"]-energy["crust"]==out+old["crustRadiogenicGW"]-old["surfaceHeatGW"]
            assert sum(current.values())-sum(energy.values())==old["radiogenicGW"]-old["surfaceHeatGW"]
        energy=current


def audit_regions(row,cfg):
    r,g=row["regional"],row["geology"]
    assert r["meanMilliK"]==row["temperatureMilliK"]
    assert r["icePermille"]==row["planet"]["icePermille"]
    assert g["liquidWaterMmol"]==1000*r["liquidPermille"]
    if row["tick"]:
        assert row["liquidPermille"][0]==r["liquidPermille"]*g["waterActivityPermille"]//1000
        assert r["wetLandPermille"]==r["weatheringPermille"]*g["waterActivityPermille"]//1000
    step=cfg["mapInterval"]
    mapped=bool(step and (row["tick"]%step==0 or row["tick"]==cfg["generations"]))
    assert ("map" in row["continents"])==mapped
    for surface in ("land","ocean"):
        for suffix in ("MilliK","IcePermille","LiquidPermille"):
            key=surface+suffix
            assert (key in r)==mapped
            if mapped:
                assert len(r[key])==32
    if not mapped:
        return
    audit_map(row["continents"])
    temperatures=[]
    ice=liquid=warm=area=0
    reference=row["temperatureMilliK"]
    amplitude=min((1000-cfg["transportPermille"])//10,(reference-1)//620,(1200000-reference)//340)
    for i,line in enumerate(row["continents"]["map"].splitlines()):
        strip=0
        for surface,cell in (("land","#"),("ocean",".")):
            n=line.count(cell)
            t=r[surface+"MilliK"][i]
            frozen=r[surface+"IcePermille"][i]
            wet=r[surface+"LiquidPermille"][i]
            assert 1<=t<=1200000 and 0<=frozen+wet<=cfg["waterPermille"] and min(frozen,wet)==0
            if n:
                temperatures.append(t)
            strip+=n*t
            ice+=n*frozen
            liquid+=n*wet
            if surface=="land":
                area+=n
                warm+=n*wet*max(0,min(1000,(t-273160)//20))
        assert strip==64*(reference+amplitude*(341-(31-2*i)**2))
    assert min(temperatures)==r["minMilliK"] and max(temperatures)==r["maxMilliK"]
    assert (ice//2048,liquid//2048)==(r["icePermille"],r["liquidPermille"])
    assert r["weatheringPermille"]==warm//(1000*area)


def audit(data):
    rows,cfg=data["history"],data["settings"]
    assert len(rows)==cfg["generations"]+1
    audit_heat(rows,cfg)
    c,fe,h,o,p=inventory(data)
    initial=cfg["pressurePa"]
    background=initial//2
    lost=loss_carry=weather_carry=0
    manual_c=manual_h=manual_p=0
    previous=(0,0,0)
    for tick,row in enumerate(rows):
        planet,g,d=row["planet"],row["geology"],row["outgassing"]
        assert row["tick"]==tick
        assert ("regional" in row)==bool(cfg["regionalClimate"])
        if cfg["regionalClimate"]:
            audit_regions(row,cfg)
        rate=cfg["outgasPermille"]*planet["volcanismPermille"]
        for stock,param,unit in GASES:
            source=cfg["mantle"+param]
            released=carry=0
            if tick:
                before=rows[tick-1]["outgassing"]
                released,carry=divmod(before[stock]*rate+before["carry"+unit],128000000)
                assert d[stock]==before[stock]-released
            assert d["released"+unit]==released
            assert d["carry"+unit]==(carry if d[stock] else 0)
            assert d[stock]+d["total"+unit]==source and 0<=d[stock]<=source
            if not tick:
                assert d[stock]==source
        background+=d["releasedPa"]
        loss=0
        if tick:
            request=background*cfg["escapePermille"]*planet["xuvPermille"]+loss_carry
            loss,loss_carry=divmod(request,10000000*cfg["gravityMilliG"])
            loss=min(loss,background)
            if loss==background:
                loss_carry=0
        lost+=loss
        background-=loss
        assert planet["lossPa"]==loss and planet["lostPa"]==lost
        assert planet["backgroundPa"]==background
        assert 0<planet["pressurePa"]==initial+d["totalPa"]-lost<=10000000

        pulses=[v for v in cfg.get("pulses",[]) if v["tick"]==tick]
        for kind,name in (("impact","Impacts"),("eruption","Eruptions")):
            assert g[name.lower()]==planet["generated"+name]+sum(v["kind"]==kind for v in pulses)
        manual_c+=sum(v.get("co2Mmol",0) for v in pulses)
        manual_h+=sum(v.get("h2Mmol",0) for v in pulses)
        manual_p+=sum(v.get("phosphorusMmol",0) for v in pulses)
        co2=manual_c+planet["co2TotalMmol"]+d["totalCO2Mmol"]
        h2=manual_h+planet["h2TotalMmol"]+d["totalH2Mmol"]
        phosphorus=manual_p+planet["phosphorusTotalMmol"]
        totals=(co2,h2,phosphorus)
        assert tuple(g["external"+k+"Mmol"] for k in ("CO2","H2","P"))==totals
        assert tuple(g["added"+k+"Mmol"] for k in ("CO2","H2","P"))==tuple(
            a-b for a,b in zip(totals,previous,strict=True))
        previous=totals
        assert balance(row)==(c+co2,fe,h+2*h2,o+2*co2,p+phosphorus),tick
        assert g["externalPotentialJ"]==-394*co2 and g["sinkPotentialMilliJ"]==sink_energy(g)
        assert row["potentialJ"]==-394*(row["co2Mmol"]+g["rockCO2Mmol"])-237*row["h2oMmol"]-51*row["ch4Mmol"]
        if tick:
            prev=rows[tick-1]
            chemistry(prev,row)
            water=row["regional"]["wetLandPermille"] if cfg["regionalClimate"] else row["liquidPermille"][0]
            stock=prev["co2Mmol"]+g["addedCO2Mmol"]+row["oxidizedMmol"]-row["fixedMmol"]-row["reducedMmol"]
            transfer,weather_carry=divmod(stock*water*planet["weatheringPermille"]+weather_carry,10**9)
            if transfer==stock:
                weather_carry=0
            assert g["weatheredCO2Mmol"]==transfer,tick


def controls(bridge):
    fingerprints=[]

    def checked(**inputs):
        request=dict(interval=1,**inputs)
        reply=invoke(bridge,request,"earth-system")
        if reply.returncode:
            raise AssertionError((request,reply.stderr))
        data=json.loads(reply.stdout)
        assert data["schema"]==13 and data["experiment"]=="earthSystem"
        assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
        assert all(data["settings"][k]==v for k,v in request.items() if k!="elements")
        audit(data)
        fingerprints.append(hashlib.sha256(json.dumps(data,sort_keys=True,separators=(",",":")).encode()).digest())
        return data

    full=checked(mapInterval=16)
    assert full==checked(mapInterval=16)
    for n in (0,128):
        assert checked(mapInterval=16,generations=n)["history"]==full["history"][:n+1]
    rows=full["history"]
    assert len(rows)==513 and any(r["regional"]["wetLandPermille"] for r in rows)
    # Force all three source paths to coincide with a generated eruption.
    tick=next(r["tick"] for r in rows if r["planet"]["generatedEruptions"] and
              r["outgassing"]["releasedCO2Mmol"] and r["outgassing"]["releasedH2Mmol"])
    mixed=checked(pulses=[dict(v,tick=tick) for v in PAIR],mapInterval=16)["history"]
    assert mixed[:tick]==rows[:tick]
    for i,(plain,extra) in enumerate(zip(rows,mixed,strict=True)):
        assert plain["outgassing"]==extra["outgassing"]
        for name,amount in (("externalCO2Mmol",1000),("externalH2Mmol",500),("externalPMmol",200)):
            assert extra["geology"][name]-plain["geology"][name]==amount*(i>=tick)
    sealed=checked(escapePermille=0,eruptionPermille=0,bombardmentPermille=0,generations=128)
    assert sealed["history"][-1]["planet"]["pressurePa"]>sealed["settings"]["pressurePa"]
    checked(pressurePa=1,gravityMilliG=100,orbitMilliAu=500,escapePermille=1000,
            mantleNitrogenPa=1000000,outgasPermille=1000,generations=64,mapInterval=7)
    checked(transportPermille=0,crustSharePermille=1000,crustConductivityPermille=250,mapInterval=5,generations=63)
    checked(transportPermille=1000,crustSharePermille=0,crustConductivityPermille=3000,mapInterval=5,generations=63)

    # At the tabulated 102665 Pa point water is liquid through 373493 mK.
    # Integrate every midpoint explicitly, independently of the native binary search.
    for days in (1,17,30):
        event=checked(pressurePa=102665,escapePermille=0,outgasPermille=0,
                      eruptionPermille=0,bombardmentPermille=0,heatDays=120,stepDays=days,
                      generations=256,mapInterval=256,
                      pulses=[dict(kind="impact",tick=256,heatMilliK=90000)])["history"][-1]
        r=event["regional"]
        exposure=weight=0
        durations=set()
        for i,line in enumerate(event["continents"]["map"].splitlines()):
            for name,cell in (("land","#"),("ocean",".")):
                w=line.count(cell)*r[name+"LiquidPermille"][i]
                if not w:
                    continue
                dry=0
                for t in range(0,26*120,days):
                    dt=min(days,26*120-t)
                    if r[name+"MilliK"][i]+90000*math.exp(-(t+dt/2)/120)>=373494:
                        dry+=dt
                durations.add(dry)
                exposure+=w*dry
                weight+=w
        assert min(durations)==0<max(durations)
        assert event["clock"]["dryDays"]==(exposure+weight//2)//weight>0

    # Strip only diagnostics introduced in schema 13, preserving every shared field and event.
    request=dict(mapInterval=32,pulses=PAIR)
    compatible=checked(**request,outgasPermille=0,regionalClimate=0,splitCrust=0)
    reply=invoke(bridge,dict(request,interval=1),"earth-history")
    assert reply.returncode==0
    old=json.loads(reply.stdout)
    assert old["schema"]==12 and old["experiment"]=="earthHistory"
    for key in ("schema","experiment"):
        del compatible[key],old[key]
    for key in LIMITS:
        del compatible["settings"][key]
    for row in compatible["history"]:
        del row["outgassing"]
        for key in THERMAL:
            del row["planet"][key]
    assert compatible==old

    def reject(inputs):
        reply=invoke(bridge,inputs,"earth-system")
        assert reply.returncode==1 and reply.stderr and not reply.stdout,inputs

    for key,(lo,hi) in LIMITS.items():
        for bad in (lo-1,hi+1):
            reject({key:bad})
    reject(dict(geography=0,regionalClimate=1))
    reject(dict(pressurePa=9000001,mantleNitrogenPa=1000000,generations=0))
    reject(dict(co2Stock=900000,mantleCO2Mmol=100000,pulses=PAIR))
    reject(dict(reducedHydrogenMmol=900000,mantleH2Mmol=100000,elements={"H":3880000},pulses=PAIR))
    return fingerprints


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder=parser.parse_args().native
    runs=[controls(folder/f"specimens{mode}") for mode in (0,1)]
    assert runs[0]==runs[1],"Earth system outputs differ across numeric modes"
    print(f"{len(runs[0])} histories per mode, matching replay, layer heat, gas fluxes, maps and schema 12 control")
