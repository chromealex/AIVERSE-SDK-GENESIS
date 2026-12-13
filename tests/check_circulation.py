"""Audit moving crust, heat, gas, moisture and regional population ledgers in both bridges."""
import argparse
import hashlib
import json
from math import lcm
from pathlib import Path

from check_earth_system import GASES
from check_geochemistry import balance, sink_energy
from check_history import chemistry, inventory
from check_pulses import PAIR, invoke
from check_reconstruction import audit_map


LIMITS=dict(airPermille=1000,currentPermille=1000,rotationPermille=5000,
            regionalLife=1,migrationPermille=1000,crustEvolutionPermille=1000)
LINES=("photo","chemical","ammonia","methane")


def audit_interior(rows,cfg):
    mass=27300
    source=cfg["crustSharePermille"]*1000
    radiation=44*cfg["interiorPermille"]*cfg["radiogenicPermille"]//1000
    carry=0
    for tick,row in enumerate(rows):
        p,c=row["planet"],row["crust"]
        assert 35<=p["crustCapacity"]<=160
        assert p["crustCapacity"]+p["mantleCapacity"]==18000
        assert c["crustMassZg"]==mass==273*p["crustCapacity"]
        assert c["mantleMassZg"]==4027300-mass
        assert c["crustThicknessM"]==180*p["crustCapacity"]
        assert c["crustSourcePpm"]==source and c["mantleSourcePpm"]==1000000-source
        assert 0<=source<=1000000
        assert p["radiogenicGW"]==radiation==p["crustRadiogenicGW"]+p["mantleRadiogenicGW"]
        assert p["crustRadiogenicGW"]==radiation*source//1000000
        decay,carry=divmod(3*radiation+carry,1000)
        radiation-=decay
        growth,recycle=c["growthZg"],c["recyclingZg"]
        assert min(growth,recycle)>=0 and growth%273==recycle%273==0
        assert c["advectedGW"]==(growth*p["mantleK"]-recycle*p["crustK"])//273
        assert c["extractedSourcePpm"]==80*(1000000-source)*growth//c["mantleMassZg"]
        assert c["recycledSourcePpm"]==source*recycle//mass
        mass+=growth-recycle
        source+=c["extractedSourcePpm"]-c["recycledSourcePpm"]
        heat=[]
        for layer,size in (("core",6000),("mantle",p["mantleCapacity"]),("crust",p["crustCapacity"])):
            assert abs(p[layer+"Carry"])<size
            heat.append(size*p[layer+"K"]+p[layer+"Carry"])
        if tick:
            prev=rows[tick-1]["planet"]
            exchange=prev["crustHeatGW"]+rows[tick-1]["crust"]["advectedGW"]
            assert heat[0]-old[0]==-prev["coreHeatGW"]
            assert heat[1]-old[1]==prev["coreHeatGW"]+prev["mantleRadiogenicGW"]-exchange
            assert heat[2]-old[2]==exchange+prev["crustRadiogenicGW"]-prev["surfaceHeatGW"]
            assert sum(heat)-sum(old)==prev["radiogenicGW"]-prev["surfaceHeatGW"]
        old=heat


def audit_gases(data):
    cfg=data["settings"]
    c,fe,h,o,p=inventory(data)
    initial=cfg["pressurePa"]
    background=initial//2
    lost=loss_carry=0
    co2=h2=phosphorus=0
    for tick,row in enumerate(data["history"]):
        planet,g,d=row["planet"],row["geology"],row["outgassing"]
        assert row["tick"]==tick
        for stock,param,unit in GASES:
            source=cfg["mantle"+param]
            released=carry=0
            before=source
            if tick:
                prev=data["history"][tick-1]
                before=prev["outgassing"][stock]
                request=before*cfg["outgasPermille"]*planet["volcanismPermille"]+prev["outgassing"]["carry"+unit]
                released,carry=divmod(request,128000000)
            assert d["released"+unit]==released and d[stock]==before-released>=0
            assert d["carry"+unit]==(carry if d[stock] else 0)
            assert d[stock]+d["total"+unit]==source
        background+=d["releasedPa"]
        loss=0
        if tick:
            request=background*cfg["escapePermille"]*planet["xuvPermille"]+loss_carry
            loss,loss_carry=divmod(request,10000000*cfg["gravityMilliG"])
            loss=min(background,loss)
            if loss==background:
                loss_carry=0
            chemistry(prev,row)
        lost+=loss
        background-=loss
        assert planet["backgroundPa"]==background and planet["lossPa"]==loss and planet["lostPa"]==lost
        assert planet["pressurePa"]==initial+d["totalPa"]-lost
        co2+=g["addedCO2Mmol"]
        h2+=g["addedH2Mmol"]
        phosphorus+=g["addedPMmol"]
        pulses=[v for v in cfg.get("pulses",[]) if v["tick"]<=tick]
        for name,unit,total in (("co2","CO2",co2),("h2","H2",h2),("phosphorus","P",phosphorus)):
            manual=sum(v.get(name+"Mmol",0) for v in pulses)
            assert total==g["external"+unit+"Mmol"]==manual+planet[name+"TotalMmol"]+d.get("total"+unit+"Mmol",0)
        assert balance(row)==(c+co2,fe,h+2*h2,o+2*co2,p+phosphorus)
        assert g["externalPotentialJ"]==-394*co2 and g["sinkPotentialMilliJ"]==sink_energy(g)


def audit_flow(row,cfg):
    r,a,b=row["regional"],row["air"],row["ocean"]
    audit_map(row["continents"])
    grid=row["continents"]["map"].splitlines()
    sea=[line.count(".") for line in grid]
    ref=row["temperatureMilliK"]
    assert ref==r["meanMilliK"]
    pressure=row["planet"]["pressurePa"]
    # Independent interpolation over the two saturation segments spanning these Earth trials.
    assert 81559<=pressure<=130438
    t0,p0,t1,p1=(367156,81559,373493,102665) if pressure<102665 else (373493,102665,380358,130438)
    boiling=t0+(pressure-p0)*(t1-t0)//(p1-p0)
    def liquid(t):
        return cfg["waterPermille"] if 273160<=t<=boiling else 0

    air,rotation=cfg["airPermille"],cfg["rotationPermille"]
    strength=air*min(1000,pressure//100)//1000
    mixing=strength*2000//(2000+rotation)
    assert sum(a["deltaMilliK"])==0
    assert a["evaporationTotal"]==sum(a["evaporationPermille"])==a["precipitationTotal"]+a["vapourTotal"]
    assert a["precipitationTotal"]==sum(a["precipitationPermille"])
    amplitude=min((1000-cfg["transportPermille"])//10,(ref-1)//620,(1200000-ref)//340)
    temp=[]
    nutrient=[]
    wet=ice=heat=weather=0
    for i,n in enumerate(sea):
        land,water=r["landMilliK"][i],r["oceanMilliK"][i]
        strip=land*(64-n)+water*n
        heat+=strip
        assert strip-64*a["deltaMilliK"][i]-n*b["deltaMilliK"][i]==64*(ref+amplitude*(341-(31-2*i)**2))
        for name,t,count in (("land",land,64-n),("ocean",water,n)):
            assert r[name+"LiquidPermille"][i]==liquid(t)
            assert r[name+"IcePermille"][i]==(cfg["waterPermille"] if t<273160 else 0)
            ice+=count*r[name+"IcePermille"][i]
            wet+=count*liquid(t)
        weather+=(64-n)*liquid(land)*max(0,min(1000,(land-273160)//20))*a["moisturePermille"][i]//1000
        t=water-a["deltaMilliK"][i]-b["deltaMilliK"][i]
        temp.append(t)
        nutrient.append(200+20*(abs(31-2*i)-1) if n and liquid(t) else 0)
        warmth=min(1000,max(250,250+(t-273160)//40))
        assert a["evaporationPermille"][i]==n*liquid(t)*warmth*strength//64000000
        assert a["moisturePermille"][i]==1000-air+min(air,2*a["precipitationPermille"][i])
    assert heat==ref*2048 and ice//2048==r["icePermille"] and wet//2048==r["liquidPermille"]
    assert r["weatheringPermille"]==weather//(1000*(2048-sum(sea)))
    vapour=a["evaporationPermille"]
    for _ in range(3):
        flux=[0]+[int((x-y)*mixing/4000) for x,y in zip(vapour,vapour[1:])]+[0]
        vapour=[v+flux[i]-flux[i+1] for i,v in enumerate(vapour)]
    assert all(0<=rain<=v for rain,v in zip(a["precipitationPermille"],vapour,strict=True))
    assert sum(vapour)==a["evaporationTotal"]
    assert sum(x*n for x,n in zip(b["deltaMilliK"],sea,strict=True))==0
    assert b["heatMoved"]==sum(map(abs,b["heatFlux"]))
    tracer=nutrient.copy()
    moved=0
    for i in range(31):
        j=i+1
        opened=sum(x==y=="." for x,y in zip(grid[i],grid[j],strict=True))
        assert opened==b["passages"][i]
        wind=abs(a["windPermille"][i]+a["windPermille"][j])
        factor=opened*min(liquid(temp[i]),liquid(temp[j]))*cfg["currentPermille"]*(2000+wind)
        quantum=lcm(sea[i],sea[j]) or 1
        def transfer(values):
            raw=(values[i]-values[j])*factor
            return (1 if raw>=0 else -1)*(abs(raw)//(16000000000*quantum))*quantum
        assert b["heatFlux"][i]==transfer(temp)
        amount=transfer(nutrient)
        moved+=abs(amount)
        if opened:
            tracer[i]-=amount//sea[i]
            tracer[j]+=amount//sea[j]
    assert tracer==b["nutrientPermille"] and b["nutrientMoved"]==moved
    flux=[0]+b["heatFlux"]+[0]
    for i,n in enumerate(sea):
        assert n*b["deltaMilliK"][i]==flux[i]-flux[i+1]
        assert 1<=temp[i]+2*b["deltaMilliK"][i]<=1200000
    return [64-n for n in sea]+sea


def audit(data):
    rows,cfg=data["history"],data["settings"]
    assert len(rows)==cfg["generations"]+1
    audit_interior(rows,cfg)
    audit_gases(data)
    for row in rows:
        areas=audit_flow(row,cfg)
        assert ("ecosystems" in row)==bool(cfg["regionalLife"])
        if not cfg["regionalLife"]:
            continue
        life=row["ecosystems"]
        counts=[line["count"] for line in row["lines"]]
        for name,count in zip(LINES,counts,strict=True):
            cells=life[name]
            assert len(cells)==64 and sum(cells)==count and min(cells)>=0
            assert all(not n or area for n,area in zip(cells,areas,strict=True))
        assert life["occupied"]==sum(any(life[k][i] for k in LINES) for i in range(64))
        assert row["planet"]["population"]==sum(counts)
        assert row["planet"]["livingLines"]==sum(n>0 for n in counts)
        assert 0<=life["photoActivity"]<=counts[0]
        assert min(life[k] for k in ("moved","lost","arrivals","founded"))>=0
        if not cfg["migrationPermille"]:
            assert life["moved"]==life["arrivals"]==0


def controls(bridge):
    fingerprints=[]
    def checked(**inputs):
        request=dict(interval=1,mapInterval=1,**inputs)
        reply=invoke(bridge,request,"earth-circulation")
        if reply.returncode:
            raise AssertionError((request,reply.stderr))
        data=json.loads(reply.stdout)
        assert data["schema"]==14 and data["experiment"]=="earthCirculation"
        assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
        assert all(data["settings"][k]==v for k,v in request.items())
        audit(data)
        fingerprints.append(hashlib.sha256(reply.stdout.encode()).digest())
        return data

    full=checked()
    rows=full["history"]
    assert len(rows)==513 and any(r["ocean"]["heatMoved"] for r in rows)
    assert any(r["air"]["precipitationTotal"] for r in rows)
    assert len({r["crust"]["crustMassZg"] for r in rows})>1
    assert checked(generations=96)["history"]==rows[:97]
    assert full==checked()
    checked(migrationPermille=0,pulses=PAIR,generations=160)
    checked(currentPermille=0,rotationPermille=5000,generations=96)
    still=checked(rotationPermille=0,generations=96)
    assert all(not any(r["air"]["windPermille"]) for r in still["history"])
    dry=checked(waterPermille=0,generations=64)
    assert all(not r["air"]["evaporationTotal"] and not r["ocean"]["heatMoved"] and
               not r["ecosystems"]["occupied"] for r in dry["history"])

    # Drop only the new diagnostics. Compare every shared field against the previous bridge.
    disabled=checked(airPermille=0,currentPermille=0,regionalLife=0,crustEvolutionPermille=0)
    old=invoke(bridge,dict(interval=1,mapInterval=1),"earth-system")
    assert old.returncode==0
    reference=json.loads(old.stdout)
    assert reference["schema"]==13 and reference["experiment"]=="earthSystem"
    for key in ("schema","experiment"):
        del disabled[key],reference[key]
    for key in LIMITS:
        del disabled["settings"][key]
    for row in disabled["history"]:
        del row["crust"],row["air"],row["ocean"]
    assert disabled==reference

    def reject(inputs):
        reply=invoke(bridge,inputs,"earth-circulation")
        assert reply.returncode==1 and reply.stderr and not reply.stdout,inputs

    for key,limit in LIMITS.items():
        reject({key:-1})
        reject({key:limit+1})
    reject(dict(splitCrust=0,crustEvolutionPermille=1))
    reject(dict(regionalClimate=0))
    return fingerprints


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder=parser.parse_args().native
    runs=[controls(folder/f"specimens{mode}") for mode in (0,1)]
    assert runs[0]==runs[1],"Circulation outputs differ across numeric modes"
    print(f"{len(runs[0])} histories per mode, matching replay, crust, gas, moisture, ocean, life and schema 13")
