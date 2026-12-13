"""C3 time and existing ocean-interface adapter. Run inside the stage directory."""
import json
from itertools import product
from math import fsum, isfinite
import os
from pathlib import Path
import subprocess
import sys
import column as m
from column import c3, adapter, require, YEAR
import experiment as ex


def station_sample(surf,p,si,source,window,flags=()):
    """Retain the producer's metadata and use the unchanged owner's request."""
    site = surf.site
    require(site.run==window.run and site.time_s==window.end and source and
            window.seconds_per_year==YEAR and window.source=="C3-Julian-365.25d","sample clock")
    request = adapter.prepare(surf,p,si)
    usable = request.payload is not None
    result = dict(regionId=site.region,reservoirId=site.reservoir,run=site.run,
                  start_s=window.start,end_s=window.end,time_s=site.time_s,
                  dt_s=window.end-window.start,substeps=window.sub,
                  secondsPerYear=YEAR,clockSource=window.source,epoch=window.epoch,
                  modelYear=window.year(site.time_s),modelYearStart=window.year(window.start),
                  phase=surf.phase,liquidSolutionKg=surf.solution_kg,
                  temperatureC=surf.temperature_c,salinity=surf.salinity,seaPressureDbar=surf.sea_dbar,
                  source=source,uncertaintyUmolKg=None,flags=sorted(set(flags)|{"uncertaintyUnknown"}),
                  reasons=[] if request.reason=="paired" else [request.reason],
                  oceanAlkalinity=request.payload)
    for k,item,form,e in (("phosphate",p,"dissolved_inorganic_phosphate","P"),
                          ("silicate",si,"dissolved_silicate","Si")):
        known = (item is not None and item.site==site and item.phase==surf.phase=="liquid"
                 and item.form==form and item.unit=="mol_"+e and type(item.amount) in (float,int)
                 and isfinite(item.amount) and item.amount>=0)
        result[k+"Mol"]=item.amount if known else None
        kg=surf.solution_kg
        # Diagnostic only. No deep solution is sent to the surface solver.
        result[k+"UmolKg"]=(item.amount*1e6/kg if known and type(kg) in (float,int)
                              and isfinite(kg) and kg>0 else None)
        if usable and request.reason=="paired":
            result[k+"UmolKg"]=request.payload[k+"UmolKg"]
    return result


def records(site,phase,p,si):
    return (adapter.Dissolved(site,phase,"dissolved_inorganic_phosphate","mol_P",p),
            adapter.Dissolved(site,phase,"dissolved_silicate","mol_Si",si))


def samples():
    data=[]
    for row in json.loads(Path("owners/exchange.json").read_text()):
        x=row["closing"]
        win=c3.Window("C4pair",x["start_s"],x["end_s"],x["substeps"],x["epoch"],
                      x["secondsPerYear"],x["clockSource"])
        site=adapter.Site(win.run,x["regionId"],x["reservoirId"],x["time_s"])
        kg=x["liquid_kg"]+x["salt_kg"]
        require(kg==x["liquidSolutionKg"] and win.year(site.time_s)==x["modelYear"],"C3 mass or time")
        s=adapter.Surface(site,x["phase"],x["seaPressureDbar"],kg,x["SP"],x["T"],
                          x["amount_mol"]["TA"]*1e6/kg,x["amount_mol"]["DIC"]*1e6/kg)
        out=station_sample(s,*records(site,x["phase"],x["phosphateMol"],x["silicateMol"]),
                           "C3 exchange.json",win)
        require(out["oceanAlkalinity"]==x["oceanAlkalinity"],"C3 adapter replay")
        data.append(out)
    state=m.integrate("B10")
    win=c3.Window("B10",0,100*YEAR,400,0.,YEAR,"C3-Julian-365.25d")
    for i,l in enumerate(state["layers"]):
        site=adapter.Site(win.run,47,"ocean/"+str(i),state["time_s"])
        dbar=0 if not i else (l["top"]+l["bottom"])/2
        s=adapter.Surface(site,"liquid",dbar,l["kg"],35,l["T"],2300.,2050.)
        data.append(station_sample(s,*records(site,"liquid",l["P"],l["Si"]),
                                   "C4 B10 conditional",win,state["flags"]))
    for label,p,si in [("missingP",None,.01),("missingSi",.002,None),("zero",0.,0.)]:
        win=c3.interval(label,3600)
        site=adapter.Site(label,0,"upper",3600)
        s=adapter.Surface(site,"liquid",0,1000.,35.,4.,2300.,2050.)
        data.append(station_sample(s,*records(site,"liquid",p,si),"C4 contract",win))
    return data


def native(data):
    for i,r in enumerate(data):
        payload=r["oceanAlkalinity"]
        if payload is None:
            continue
        require(r["seaPressureDbar"]==0 and r["phase"]=="liquid","invalid surface")
        answers=[]
        for mode in "01":
            exe=Path(os.environ["BUILD_ROOT"])/"native"/("specimens"+mode)
            reply=json.loads(subprocess.check_output([exe,json.dumps(payload),"--ocean-alkalinity"]))
            require(reply["schema"]==25 and reply["valid"] and
                    reply["nutrientsSupplied"]==(not r["reasons"]),"SDK validity",i)
            err=fsum(reply[k+"UmolKg"] for k in ("co2","carbonate","bicarbonate"))-payload["dicUmolKg"]
            require(max(abs(err),abs(reply["residualUmolKg"]))<1e-8,"charge or DIC",i)
            answers.append(reply)
        require(answers[0]==answers[1],"SDK modes")
        yield [i,r["run"],reply["nutrientsSupplied"],reply["phTotal"],reply["residualUmolKg"],err]


def hydrothermal():
    # NIST IAPWS-95 pure-water saturation table. Conditional liquid ceiling only.
    for (t,sat),mpa in product(((50,.012352),(100,.10142),(200,1.5549)),(1,10,60)):
        heat=m.HEAT*YEAR
        fluid=min(m.FLOW*YEAR,heat/(c3.CP*(t-2))) if mpa>sat else None
        yield [t,mpa,sat,heat,fluid,min(100.,.01*fluid) if fluid else None,
               "liquid ceiling" if fluid else "two-phase unresolved"]


def benthic():
    def solve(si,fe,ph,t,dbar,isolate=False):
        b=m.minerals.pools() | {"Si.aq":si*1e-4,"P.aq":.0002,"Fe.oxide":fe}
        cfg=m.minerals.example()
        if isolate:
            cfg.update(opalRate=0.,clayRate=0.,alRate=0.,caRate=0.,burialRate=0.)
        def move(a,d,q):
            b[a]-=q
            b[d]+=q
        m.minerals.step(b,dict(kg=100.,tempC=t,pH=ph,dbar=dbar,sp=35.,kgL=1.),1.,cfg,move)
        return b["P.aq"]*1e4,b["P.onFe"]
    for args in product((0,670,2200),(0.,.001,.01),(7.,8.,9.),(2.,8.),(0,6000)):
        yield ["sweep",*args,*solve(*args)]
    vals=[]
    for si,fe in ((0,.001),(670,.001*.075/.011)):
        args=(si,fe,8.,2.,0)
        p,s=solve(*args,isolate=True)
        vals.append(p)
        yield ["sameKdFe",*args,p,s]
    require(abs(vals[1]-vals[0])<1e-10,"KdFe degeneracy")


def circulation():
    for label,k,loop in (("off",0,0),("complete",0,0),("weak",1e-5,0),
                          ("strong",1e-3,0),("up",0,.02),("reverse",0,-.02),
                          ("isolated",0,0),("stopped",1e-5,.02)):
        layers=m.setup("B10")["layers"]
        layers[0]["P"]=0.
        q=fsum(l["P"] for l in layers)
        for t in range(2):
            if label=="complete":
                # All-to-all C3 mass fixture: each donor sampled in receiver mass fractions.
                kg=fsum(l["kg"] for l in layers)
                edges=[("full",i,j,l["kg"]*r["kg"]/kg) for i,l in enumerate(layers)
                       for j,r in enumerate(layers) if i!=j]
            elif label=="stopped" and t:
                edges=[]
            else:
                edges=m.edges_for(layers,YEAR,k,loop)
            m.packets(layers,edges)
            v=[l["P"]*1e6/l["kg"] for l in layers]
            err=fsum(l["P"] for l in layers)-q
            require(abs(err)<1e-10 and (label!="complete" or max(v)-min(v)<1e-10),label)
            yield [label,t+1,*v,err]


def time_split():
    for n in (1,4,365,8766):
        # 365 does not divide a Julian year in integer seconds.
        if YEAR%n:
            try:
                c3.interval("time",YEAR,n)
            except ValueError:
                yield [n,"rejected",None,None,None]
                continue
            raise ArithmeticError("ambiguous division")
        w=c3.interval("time",YEAR,n)
        used={}
        packets=w.consume("rock","solution",.02*YEAR/w.seconds_per_year,used)
        total=fsum(v for a,b,v in packets)
        require(abs(total-.02)<1e-14,"rate")
        try:
            w.consume("rock","solution",.02,used)
        except ValueError:
            yield [n,"accepted",packets[0][1],.02,total]
            continue
        raise ArithmeticError("repeat")


def main():
    ex.write="--write" in sys.argv
    data=samples()
    ex.record("samples.json",json.dumps(data,allow_nan=False,indent=2,sort_keys=True)+"\n")
    ex.table("surface","index run supplied pHTotal chargeError DICError",native(data))
    ex.table("hydrothermal","tempC pressureMPa pSatMPa energyJ waterKg SiCeilingMol phaseGate",hydrothermal())
    ex.table("sediment","test initialSiUmolL oxideMol pH tempC dbar finalPUmolKg retainedPmol",benthic())
    ex.table("circulation","forcing year upper lower middle deep bed residualPmol",circulation())
    ex.table("clock","parts status dt_s molPerYr accumulatedMol",time_split())


if __name__=="__main__":
    main()
