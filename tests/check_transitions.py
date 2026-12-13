"""Audit local phosphorus, oxygen, multicellularity and marker migration across both native bridges."""
import argparse
import hashlib
import json
from pathlib import Path

from check_circulation import audit as audit_circulation
from check_pulses import PAIR, invoke


LIMITS=dict(geneticIsolation=1,driftPermille=1000,spatialChemistry=1,mixingPermille=1000,
            exposedIronPermille=1000,ironReleasePermille=1000,multicellularity=1,cooperationPermille=1000)


def audit_phosphorus(rows,cfg):
    for tick,row in enumerate(rows):
        p,g,r=row["spatialChemistry"],row["geology"],row["regional"]
        for key in ("dissolvedPMmol","weatheredPMmol","recycledPMmol","uptakePMmol"):
            assert len(p[key])==64 and min(p[key])>=0 and sum(p[key])==g[key],(tick,key)
        assert p["totalMmol"]==g["dissolvedPMmol"]
        runoff=p["runoffByBandMmol"]
        relocation=p["relocationByBandMmol"]
        exchange=p["exchangeByFaceMmol"]
        assert len(runoff)==len(relocation)==32 and len(exchange)==31
        assert p["runoffMmol"]==sum(runoff) and min(runoff)>=0
        assert p["relocatedMmol"]==sum(map(abs,relocation))
        assert p["exchangedMmol"]==sum(map(abs,exchange))
        if not cfg["mixingPermille"]:
            assert not any(runoff) and not any(exchange)
        grid=row["continents"]["map"].splitlines()
        land=[line.count("#") for line in grid]
        area=land+[64-n for n in land]
        water=r["landLiquidPermille"]+r["oceanLiquidPermille"]
        assert len(p["phosphorusPermille"])==64
        for k,n in enumerate(p["dissolvedPMmol"]):
            i=k%32
            assert not n or area[k]
            assert p["phosphorusPermille"][k]==(min(1000,2048*n//area[k]) if n and water[k] else 0)
            if k>=32:
                assert not p["weatheredPMmol"][k]
            if not tick:
                continue
            before=rows[tick-1]["spatialChemistry"]["dissolvedPMmol"]
            if not area[k]:
                assert relocation[i]==(before[k] if k<32 else -before[k])
            if 0<land[i]<64:
                assert not relocation[i]
            if runoff[i]:
                assert land[i] and area[i+32] and water[i] and water[i+32] and row["air"]["moisturePermille"][i]
            if i<31 and exchange[i]:
                assert row["ocean"]["passages"][i]>0 and water[i+32] and water[i+33]
            coast=runoff[i]+relocation[i]
            marine=(exchange[i-1] if i else 0)-(exchange[i] if i<31 else 0)
            local=p["weatheredPMmol"][k]+p["recycledPMmol"][k]-p["uptakePMmol"][k]
            assert n==before[k]+local+(-coast if k<32 else coast+marine),(tick,k)


def rounded(n,d):
    return (n+d//2)//d if n>=0 else -((-n+d//2)//d)


def audit_isolation(rows,cfg):
    ages=[0]*64
    last=[-1]*64
    defined=0
    for tick,row in enumerate(rows):
        iso=row["isolation"]
        photo=row["ecosystems"]["photo"]
        north,south,marker=iso["toNorth"],iso["toSouth"],iso["markerPermille"]
        assert len(north)==len(south)==len(marker)==64
        assert min(north+south)>=0 and iso["migrants"]==sum(north)+sum(south)
        if not cfg["migrationPermille"]:
            assert not iso["migrants"]
        grid=row["continents"]["map"].splitlines()
        regions=[int(line.replace("#","1").replace(".","0"),2) for line in grid]
        regions+=[(1<<64)-1-v for v in regions]
        incoming=[0]*64
        for k in range(64):
            for dest,n in ((k-1,north[k]),(k+1,south[k])):
                if n:
                    assert dest//32==k//32 and regions[k]&regions[dest]
                    incoming[dest]+=n
        opening=[photo[k]+north[k]+south[k]-incoming[k] for k in range(64)]
        assert min(opening)>=0 and sum(opening)==sum(photo)
        ages=[ages[k]+1 if opening[k] and last[k]>=0 and not (north[k]+south[k]+incoming[k]) else 0
              for k in range(64)]
        assert iso["isolatedTicks"]==ages and iso["maxIsolationTicks"]==max(ages)
        # Reconstruct the ordered migration using both gross directions.
        # With drift off the inherited marker is also independently predictable.
        temp=row["regional"]["landMilliK"]+row["regional"]["oceanMilliK"]
        weight=[]
        for k,n in enumerate(opening):
            freq=last[k] if last[k]>=0 else 500
            gradient=max(-80,min(80,int((temp[k]-288150)/500)))
            weight.append(n*(freq+rounded(gradient*freq*(1000-freq),1000000)))
        for k in range(64):
            moved=north[k]+south[k]
            assert moved<=opening[k]
            if not moved:
                continue
            mass=rounded(weight[k]*moved,opening[k])
            sent=rounded(weight[k]*north[k],opening[k])
            opening[k]-=moved
            weight[k]-=mass
            if north[k]:
                opening[k-1]+=north[k]
                weight[k-1]+=sent
            if south[k]:
                opening[k+1]+=south[k]
                weight[k+1]+=mass-sent
        assert opening==photo
        if not cfg["driftPermille"]:
            assert marker==[rounded(m,n) if n else -1 for m,n in zip(weight,photo,strict=True)]
        last=marker
        assert all((0<=f<=1000 if n else f==-1) for f,n in zip(marker,photo,strict=True))
        patches=[(f,n) for f,n in zip(marker,photo,strict=True) if n]
        assert len(patches)==iso["occupied"]
        total=sum(photo)
        mass=sum(f*n for f,n in patches)
        assert iso["meanPermille"]==(rounded(mass,total) if total else 0)
        denom=mass*(1000*total-mass)
        valid=len(patches)>1 and denom>0
        assert iso["fstDefined"]==valid
        # Pairwise squared contrasts avoid subtracting nearly equal second moments.
        variance=sum(n*m*(f-g)**2 for i,(f,n) in enumerate(patches) for g,m in patches[:i])
        assert iso["fstPermille"]==(rounded(1000*variance,denom) if valid else 0)
        defined+=valid
    return defined


def audit_oxygen(rows,cfg):
    produced=consumed=carry=streak=drops=0
    production=crossing=sustained=-1
    iron=rows[0]["geology"]["ferrousMmol"]
    shielded=iron-iron*cfg["exposedIronPermille"]//1000
    for tick,row in enumerate(rows):
        ox,g=row["oxygenation"],row["geology"]
        flux=shielded*cfg["ironReleasePermille"]*row["planet"]["weatheringPermille"]*row["regional"]["wetLandPermille"]
        released,carry=divmod((flux if tick else 0)+carry,10**9)
        shielded-=released
        if not shielded:
            carry=0
        assert ox["releasedMmol"]==released and 0<=ox["shieldedMmol"]==shielded<=g["ferrousMmol"]
        produced+=row["fixedMmol"]
        consumed+=row["oxidizedMmol"]+g["ironSinkMmol"]+g["hydrogenSinkMmol"]
        assert ox["producedMmol"]==produced and ox["consumedMmol"]==consumed
        assert row["oxygenPpm"]==rows[0]["oxygenPpm"]+produced-consumed
        if produced and production<0:
            production=tick
        if row["oxygenPpm"]>=3:
            if crossing<0:
                crossing=tick
            streak+=1
            if streak==12 and sustained<0:
                sustained=tick-11
        else:
            drops+=streak>0
            streak=0
        assert ox["carry"]==carry and ox["thresholdPpm"]==3 and ox["persistenceTicks"]==12
        assert ox["persistentSince"]==(tick-streak+1 if streak>=12 else -1)
        assert ox["runLength"]==streak and ox["drops"]==drops
        assert (ox["firstProduction"],ox["firstCrossing"],ox["firstSustained"])==(production,crossing,sustained)


def audit_colonies(rows,cfg):
    colony=differentiation=-1
    for tick,row in enumerate(rows):
        m=row["multicellularity"]
        food=sum(line["count"] for line in row["lines"][:2])
        shares=m["sharesPpm"]
        assert len(shares)==3 and min(shares)>=0 and sum(shares)==(1000000 if food else 0)
        assert m["supportPermille"]==shares[2]//1000
        if not food:
            assert m["fitnessPermille"]==[0,0,0]
        elif not cfg["cooperationPermille"]:
            assert m["fitnessPermille"]==[1000,940,820]
        if shares[1]>=200000 and colony<0:
            colony=tick
        if shares[2]>=200000 and differentiation<0:
            differentiation=tick
        assert m["firstColony"]==colony and m["firstDifferentiation"]==differentiation


def controls(bridge):
    fingerprints=[]
    def checked(**inputs):
        request=dict(interval=1,mapInterval=1,**inputs)
        reply=invoke(bridge,request,"earth-transitions")
        if reply.returncode:
            raise AssertionError((request,reply.stderr))
        data=json.loads(reply.stdout)
        assert data["schema"]==15 and data["experiment"]=="earthTransitions"
        assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
        cfg,rows=data["settings"],data["history"]
        assert all(cfg[k]==v for k,v in request.items())
        audit_circulation(data)
        audit_oxygen(rows,cfg)
        for setting,key,check in (("spatialChemistry","spatialChemistry",audit_phosphorus),
                                  ("multicellularity","multicellularity",audit_colonies),
                                  ("geneticIsolation","isolation",audit_isolation)):
            assert all((key in row)==bool(cfg[setting]) for row in rows)
            if cfg[setting]:
                check(rows,cfg)
        fingerprints.append(hashlib.sha256(reply.stdout.encode()).digest())
        return data

    full=checked()
    rows=full["history"]
    assert full==checked() and rows[:97]==checked(generations=96)["history"]
    assert any(r["isolation"]["fstDefined"] for r in rows)
    assert any(r["spatialChemistry"]["runoffMmol"] for r in rows)
    # Drift changes the marker, never the counts in its host population.
    stable=checked(driftPermille=0)["history"]
    assert all(a["ecosystems"]==b["ecosystems"] for a,b in zip(rows,stable,strict=True))
    # Baseline phototrophs may never migrate. Stress a populated band and
    # audit actual gross marker transport, including the zero-drift replay.
    pulse=[dict(kind="impact",tick=350,dimmingPermille=800)]
    moved=checked(shortEvents=0,pulses=pulse,driftPermille=0)["history"]
    assert sum(r["isolation"]["migrants"] for r in moved)>0
    transient=checked(seed=2,migrationPermille=1000)["history"][-1]["oxygenation"]
    assert transient["drops"]>0 and 0<transient["firstCrossing"]<transient["persistentSince"]
    checked(mixingPermille=0,migrationPermille=0,cooperationPermille=0,pulses=PAIR,generations=256)
    checked(exposedIronPermille=0,ironReleasePermille=0,cycles=0,generations=128)
    checked(waterPermille=0,generations=32)
    disabled=checked(geneticIsolation=0,spatialChemistry=0,exposedIronPermille=1000,multicellularity=0)
    old=invoke(bridge,dict(interval=1,mapInterval=1),"earth-circulation")
    assert old.returncode==0
    reference=json.loads(old.stdout)
    assert reference["schema"]==14 and reference["experiment"]=="earthCirculation"
    for key in ("schema","experiment"):
        del disabled[key],reference[key]
    for key in LIMITS:
        del disabled["settings"][key]
    for row in disabled["history"]:
        del row["oxygenation"]
    assert disabled==reference

    def reject(inputs):
        reply=invoke(bridge,inputs,"earth-transitions")
        assert reply.returncode==1 and reply.stderr and not reply.stdout,inputs

    for key,limit in LIMITS.items():
        reject({key:-1})
        reject({key:limit+1})
    reject(dict(regionalLife=0,geneticIsolation=1,spatialChemistry=0))
    reject(dict(regionalLife=0,geneticIsolation=0,spatialChemistry=1))
    return fingerprints


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder=parser.parse_args().native
    runs=[controls(folder/f"specimens{mode}") for mode in (0,1)]
    assert runs[0]==runs[1],"Transition outputs differ across numeric modes"
    print(f"{len(runs[0])} histories per mode, matching replay, regional P, oxygen, Fst, migration and schema 14")
