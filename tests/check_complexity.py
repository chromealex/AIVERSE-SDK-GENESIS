"""Audit inheritance, developmental costs and the regional food web in both native bridges."""
import argparse
import hashlib
import json
from pathlib import Path

from check_circulation import LINES, audit_gases, audit_interior
from check_pulses import invoke
from check_transitions import audit_colonies, audit_isolation, audit_oxygen, audit_phosphorus


LIMITS=dict(inheritance=1,variationPermille=1000,development=1,organizationPermille=1000,feedingPermille=1000)


def audit_inheritance(row,prior,cfg,food,energy):
    traits=row["inheritance"]
    pressure=min(1000,20*row.get("foodWeb",{}).get("pressurePermille",0))
    assert traits["energyPermille"]==energy and traits["selectionPressurePermille"]==pressure
    shares=traits["sharesPpm"]
    assert len(shares)==8 and min(shares)>=0 and sum(shares)==(1000000 if food else 0)
    for bit,label in ((1,"cooperation"),(2,"specialization"),(4,"defense")):
        assert traits[label+"Permille"]==sum(s for i,s in enumerate(shares) if bit&i)//1000
    if not food:
        assert traits["fitnessPermille"]==[0]*8
        return
    advantage=energy*cfg["challengePermille"]//1000*(500+food//2)//1000
    cooperation=180*advantage//1000-40
    specialization=240*advantage//1000
    defense=360*pressure//1000-50
    w=[1000,1000+cooperation,940,940+cooperation+specialization]
    fitness=w+[v+defense for v in w]
    assert traits["fitnessPermille"]==fitness
    last=prior["inheritance"]["sharesPpm"]
    if not any(last) or not cfg["variationPermille"]:
        assert shares==[1000000]+[0]*7
        return
    selected=[v*s for v,s in zip(fitness,last,strict=True)]
    outgoing=[v*cfg["variationPermille"]//100000 for v in selected]
    # Accumulate incoming mass by Hamming distance, then resolve equal remainders by profile ID.
    weights=[v-3*outgoing[i]+sum(n for j,n in enumerate(outgoing) if (i^j).bit_count()==1)
             for i,v in enumerate(selected)]
    assert sum(weights)==sum(selected)
    quota=[divmod(1000000*v,sum(weights)) for v in weights]
    order=sorted(range(8),key=lambda i:-quota[i][1])
    extras=order[:1000000-sum(n for n,_ in quota)]
    assert shares==[n+(i in extras) for i,(n,_) in enumerate(quota)]


def audit_development(row,prior,cfg,food,energy,events):
    d=row["development"]
    roles,tissues,organs=d["rolesPpm"],d["tissuesPermille"],d["organsPermille"]
    assert len(roles)==5 and len(tissues)==3 and len(organs)==2
    assert min(roles+tissues+organs)>=0 and max(tissues+organs)<=1000
    assert sum(roles)==(1000000 if food else 0)
    specialized=sum(roles[1:])
    assert specialized<=row["multicellularity"]["sharesPpm"][2]
    budget=min(food,energy,row["liquidPermille"][0])
    spent=(specialized+9999)//10000+(sum(tissues)+39)//40+(sum(organs)+19)//20
    assert d["budgetPermille"]==budget and d["spentPermille"]==spent<=budget
    if not cfg["organizationPermille"] or (cfg["inheritance"] and not cfg["variationPermille"]):
        assert specialized==spent==0
    previous=prior["development"]["rolesPpm"]
    coupling=prior.get("inheritance",{}).get("cooperationPermille",1000)*cfg["organizationPermille"]//1000
    def partners(i,j):
        shared=min(previous[i],previous[j],roles[i],roles[j])
        return min(1000,max(0,(shared-5000)//40))*coupling//1000
    supply=partners(2,4)
    feeding=min(organs[0],partners(1,2),supply,budget-spent)
    motion=min(organs[1],supply,partners(3,4))
    assert d["herbivorePermille"]==feeding and d["predatorPermille"]==feeding*motion//1000
    assert d["supportPermille"]==min(feeding,(feeding+motion)//2)
    for key,condition in (("firstSpecialization",specialized>=50000),
                          ("firstTissue",max(tissues)>=200),("firstOrgan",max(organs)>=200)):
        if condition:
            events.setdefault(key,row["tick"])
        assert d[key]==events.get(key,-1)


def audit_web(row,prior,events):
    web=row["foodWeb"]
    old=prior["foodWeb"]
    h,p=web["herbivores"],web["predators"]
    counts=[old["herbivores"],old["predators"]]
    lost=[0,0]
    grid=row["continents"]["map"].splitlines()
    wet=row["regional"]["landLiquidPermille"]+row["regional"]["oceanLiquidPermille"]
    for k in range(64):
        if k<32:
            wet[k]=wet[k]*row["air"]["moisturePermille"][k]//1000
        wet[k]=wet[k]*row["geology"]["waterActivityPermille"]//1000
        if not wet[k] or ("#" if k<32 else ".") not in grid[k%32]:
            for i,key in enumerate(("herbivoresByRegion","predatorsByRegion")):
                assert not web[key][k]
                lost[i]+=old[key][k]
    for i,group in enumerate(("herbivores","predators")):
        vector=web[group+"ByRegion"]
        assert len(vector)==64 and min(vector)>=0 and sum(vector)==web[group]
        assert lost[i]==web["lost"+group.capitalize()]<=counts[i]
        key="first"+group[:-1].capitalize()
        if web[group]:
            events.setdefault(key,row["tick"])
        assert web[key]==events.get(key,-1)
    if web["foundedHerbivores"]:
        assert prior["development"]["herbivorePermille"]>=100
    if web["foundedPredators"]:
        assert prior["development"]["predatorPermille"]>=100
    # Predators convert an existing herbivore, so their founding adds no consumer.
    opening=sum(counts)-sum(lost)+web["foundedHerbivores"]
    before=1000*opening+old["consumerCarryMilli"]-web["droppedCarryMilli"]
    change=web["birthsMilli"]-web["deathsMilli"]-web["eatenHerbivoreMilli"]+web["clampedMilli"]
    assert 1000*(h+p)+web["consumerCarryMilli"]==before+change
    assert min(web[k] for k in ("birthsMilli","deathsMilli","eatenHerbivoreMilli","eatenBasalMilli"))>=0
    assert 0<=web["pressurePermille"]<=1000
    if not opening:
        assert not (web["birthsMilli"] or web["eatenBasalMilli"] or web["eatenHerbivoreMilli"])
    return [h,p]


def audit(data):
    rows,cfg=data["history"],data["settings"]
    assert len(rows)==cfg["generations"]+1
    audit_gases(data)
    audit_interior(rows,cfg)
    for check in (audit_colonies,audit_oxygen,audit_isolation,audit_phosphorus):
        check(rows,cfg)
    populations=[]
    events={}
    for t,row in enumerate(rows):
        prior=rows[max(0,t-1)]
        for key,setting in (("inheritance","inheritance"),("development","development"),("foodWeb","feedingPermille")):
            assert (key in row)==bool(cfg[setting])
        eco=row["ecosystems"]
        counts=[v["count"] for v in row["lines"]]
        for name,count in zip(LINES,counts,strict=True):
            assert len(eco[name])==64 and min(eco[name])>=0 and sum(eco[name])==count
        food=min(1000,sum(counts[:2]))
        pa=row["planet"]["pressurePa"]*row["oxygenPpm"]//1000000
        aerobic=min(row["aerobicJ"]//20,1000*pa//(pa+5000))
        chemical=min(1000,row["anaerobicJ"]*3//10) if counts[1] else 0
        energy=max(eco["photoActivity"],chemical,aerobic)
        if cfg["inheritance"]:
            audit_inheritance(row,prior,cfg,food,energy)
        if cfg["development"]:
            audit_development(row,prior,cfg,food,energy,events)
        counts+=audit_web(row,prior,events) if cfg["feedingPermille"] else [0,0]
        populations.append(counts)
        planet=row["planet"]
        assert planet["population"]==sum(counts) and planet["livingLines"]==sum(n>0 for n in counts)
        earlier=populations[t-5] if t>=5 else [0]*6
        lost=sum(a>0 and b==0 for a,b in zip(earlier,counts,strict=True))
        assert planet["lostLines"]==lost
        decline=(sum(earlier)-sum(counts))*1000//sum(earlier) if sum(earlier)>sum(counts) else 0
        assert planet["declinePermille"]==decline
    return events


def controls(bridge):
    fingerprints=[]

    def checked(**inputs):
        request=dict(interval=1,mapInterval=1,**inputs)
        reply=invoke(bridge,request,"earth-complexity")
        if reply.returncode:
            raise AssertionError((request,reply.stderr))
        data=json.loads(reply.stdout)
        assert data["schema"]==16 and data["experiment"]=="earthComplexity"
        assert data["elementBalance"] and data["energyResidualJ"]==data["sinkResidualMilliJ"]==0
        assert all(data["settings"][k]==v for k,v in request.items() if k!="elements")
        events=audit(data)
        fingerprints.append(hashlib.sha256(reply.stdout.encode()).digest())
        if events:
            sparse=invoke(bridge,dict(inputs,interval=512),"earth-complexity")
            assert sparse.returncode==0
            samples={r["tick"]:r for r in json.loads(sparse.stdout)["history"]}
            for tick in events.values():
                for group in ("inheritance","development","foodWeb"):
                    expected=data["history"][tick].get(group,{})
                    if group=="foodWeb":
                        expected={k:v for k,v in expected.items() if not k.endswith("ByRegion")}
                    assert samples[tick].get(group,{})==expected
        return data

    full=checked()
    assert full==checked() and full["history"][:97]==checked(generations=96)["history"]
    dead=checked(waterPermille=0,generations=128)
    assert all(not r["planet"]["population"] for r in dead["history"])
    for cfg in (dict(variationPermille=0),dict(organizationPermille=0)):
        rows=checked(**cfg)["history"]
        assert any(row["planet"]["population"] for row in rows)
        assert all(not row["foodWeb"]["herbivores"] and not row["foodWeb"]["predators"] for row in rows)
    checked(inheritance=0)
    checked(feedingPermille=0)
    disabled=checked(inheritance=0,development=0,feedingPermille=0)
    old=invoke(bridge,dict(interval=1,mapInterval=1),"earth-transitions")
    assert old.returncode==0
    reference=json.loads(old.stdout)
    assert reference["schema"]==15 and reference["experiment"]=="earthTransitions"
    for key in ("schema","experiment"):
        del disabled[key],reference[key]
    for key in LIMITS:
        del disabled["settings"][key]
    assert disabled==reference

    def reject(inputs):
        reply=invoke(bridge,inputs,"earth-complexity")
        assert reply.returncode==1 and reply.stderr and not reply.stdout,inputs

    for key,limit in LIMITS.items():
        reject({key:-1})
        reject({key:limit+1})
    reject(dict(multicellularity=0))
    reject(dict(development=0,feedingPermille=1))
    reject(dict(regionalLife=0,spatialChemistry=0,geneticIsolation=0,feedingPermille=1))
    return fingerprints


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder=parser.parse_args().native
    runs=[controls(folder/f"specimens{mode}") for mode in (0,1)]
    assert runs[0]==runs[1],"Complexity outputs differ across numeric modes"
    print(f"{len(runs[0])} histories per mode, matching replay, inheritance, organization, food web and schema 15")
