"""Run sourced planets through GENESIS. Unknowns stay separate from scenario inputs."""
import argparse
import json
import math
from pathlib import Path
import subprocess


def catalog():
    root=Path(__file__).resolve().parents[1]/"data"
    planets={}
    for source in ("solar","exoplanets"):
        for record in json.loads((root/(source+".json")).read_text(encoding="utf-8")):
            key=record["id"]
            if key in planets or not record["sources"]:
                raise ValueError("Duplicate or unsourced planet")
            planets[key]=record
    return planets


def conditions(record,case):
    unknown=record["level"]=="unknown"
    if case not in (("temperate","dry") if unknown else ("reference",)):
        raise ValueError("Choose reference for a Solar System object, temperate or dry for an exoplanet")
    assumptions={}
    def read(key,fallback):
        if record.get(key) is not None:
            return record[key]
        assumptions[key]=fallback
        return fallback

    # These are explicit sensitivity tests, never estimates of unobserved climates.
    wet=case=="temperate" or record["id"]=="earth"
    orbit=record["orbitAU"]
    e=read("eccentricity",0)
    flux=record["fluxEarth"]
    if flux is None:
        flux=record["luminositySolar"]/(orbit*orbit)
    elif record.get("fluxReference")!="semiMajorAxis":
        raise ValueError("Unknown stellar flux reference")
    spin=read("rotationHours",24)
    retrograde=read("retrograde",False)
    solarRate=abs((-1 if retrograde else 1)/spin-1/(record["orbitalDays"]*24))
    # For exact synchronism the habitat uses its locked-site term.
    day=None if solarRate==0 else 1/solarRate
    pressure=read("pressurePa",101325 if wet else record.get("gravityReferencePa",1000))
    gravity=read("gravityMS2",9.80665)
    ppm=read("oxygenPpm",209500 if wet else 0)
    co2=read("carbonDioxidePpm",420 if wet else 0)
    # Untracked gas is an inert balance. Only O2, CO2 and H2O affect uptake.
    params=dict(wide=1,gravityMilliG=round(gravity*1000/9.80665),
                orbitMilliAU=round(orbit*1000),fluxMicroEarth=round(flux*1e6),
                eccentricityPermille=round(e*1000),tiltTenths=round(10*read("tiltDeg",0)),
                dayHours=round(day if day is not None else spin),locked=int(day is None),
                temperatureC=round(read("temperatureC",15 if wet else -60)),
                pressurePa=round(pressure),oxygenPpm=ppm,carbonDioxidePpm=co2)
    if 0<pressure<.001:
        params["pressurePicoPa"]=round(pressure*1e12)
    if record.get("pressureUpperBound"):
        assumptions["pressureAtUpperBound"]=True
    defaults=dict(rainMm=900 if wet else 0,oceanPermille=710 if wet else 0,
                  waterVaporPpm=10000 if wet else 0,argonPpm=0,
                  redPermille=500,magneticPermille=1000,radiationPermille=1000)
    assumptions.update(defaults)
    params.update(defaults)
    mass,radius=record["massEarth"],record["radiusEarth"]
    derived=dict(solarDayHours=day,fluxAtAxisEarth=flux,
                 meanFluxEarth=flux/math.sqrt(1-e*e),
                 periapsisAU=orbit*(1-e),apoapsisAU=orbit*(1+e),
                 densityEarth=mass/radius**3 if mass and radius else None)
    return params,assumptions,derived


def layers():
    path=Path(__file__).resolve().parents[1]/"data/layers.json"
    return json.loads(path.read_text(encoding="utf-8"))


def profile(world,pressure):
    """Sample a particular pressure, interpolating only between published levels."""
    levels=sorted(layers()[world],key=lambda item:item["pressurePa"])
    for row in levels:
        if pressure==row["pressurePa"]:
            return dict(row,betweenCatalogLevels=False)
    for lower,upper in zip(levels,levels[1:]):
        p,q=lower["pressurePa"],upper["pressurePa"]
        if p<pressure<q:
            t=math.log(pressure/p)/math.log(q/p)
            a,b=lower["temperatureC"],upper["temperatureC"]
            if world=="jupiter" and p>=100000:
                temp=round((a+273.15)*((b+273.15)/(a+273.15))**t-273.15)
            else:
                temp=round((1-t)*a+t*b)
            return dict(pressurePa=pressure,temperatureC=temp,betweenCatalogLevels=True,
                        endpoints=[lower,upper])
    raise ValueError("Outside documented profile. Use --override with both pressurePa and temperatureC.")


def simulate(bridge,record,case,generations=192,overrides=None,pressure=None,coevolution=False):
    params,assumptions,derived=conditions(record,case)
    params["generations"]=generations
    layer=None
    if pressure is not None:
        if record["id"] not in layers():
            raise ValueError("No atmospheric profile for this world")
        layer=profile(record["id"],pressure)
        params.update(pressurePa=pressure,temperatureC=layer["temperatureC"])
        if overrides and {"pressurePa","temperatureC"}.intersection(overrides):
            raise ValueError("Use either a layer or a pressure/temperature override")
    if coevolution:
        # Use the catalog as boundary conditions for a counterfactual start.
        defaults=dict(oxygenPpm=0,interiorPermille=600,thresholdPermille=600,nicheMask=3)
        assumptions.update(defaults)
        params.update(defaults,gasLayer=int(record["id"] in layers()))
    if overrides:
        if not isinstance(overrides,dict) or any(type(v) is not int for v in overrides.values()):
            raise ValueError("Expected integer scenario overrides")
        if "orbitMilliAU" in overrides and "fluxMicroEarth" not in overrides:
            newAxis=overrides["orbitMilliAU"]*.001
            if newAxis<=0:
                raise ValueError("Expected a positive orbital radius")
            params["fluxMicroEarth"]=round(1e6*derived["fluxAtAxisEarth"]*(record["orbitAU"]/newAxis)**2)
        if "pressurePa" in overrides:
            params.pop("pressurePicoPa",None)
        params.update(overrides)
    method="--coevolution" if coevolution else "--physiology"
    raw=subprocess.check_output([Path(bridge).resolve(),json.dumps(params,separators=(",",":")),method])
    result=json.loads(raw)
    if coevolution:
        if result["schema"]!=8:
            raise ValueError("Expected the coupled planet model")
        return dict(id=record["id"],case=case,level=record["level"] if layer is None else "atmosphere",
                    layer=layer,catalogDerived=derived,scope="hypothetical-unseeded",
                    assumptions=assumptions,overrides=overrides or {},input=params,result=result)
    if result["schema"]!=7 or not result["forcing"]["wide"]:
        raise ValueError("Expected the wide-range physiology model")
    empty=result.get("emptyAt",-1)
    outcome=dict(consumer=result["status"],ecosystem="empty" if empty>=0 else "occupied",
                 emptyAt=empty,scope="seeded-model",actualLife="unknown" if record["id"]!="earth" else "known")
    return dict(id=record["id"],case=case,level=record["level"] if layer is None else "atmosphere",
                layer=layer,catalogDerived=derived,outcome=outcome,
                assumptions=assumptions,overrides=overrides or {},input=params,result=result)


def main():
    worlds=catalog()
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("output",type=Path,help="New directory for JSON histories")
    parser.add_argument("--coevolution",action="store_true",help="Start empty, with zero free O2 by default")
    parser.add_argument("--models",action="store_true",help="Export cutaway GLBs for surviving populations")
    parser.add_argument("--bench",type=Path,help="Also render living forms with AIVERSE")
    parser.add_argument("--world",choices=worlds,help="Default: run the full catalog")
    parser.add_argument("--case",choices=("reference","temperate","dry"))
    group=parser.add_mutually_exclusive_group()
    group.add_argument("--layers",action="store_true",help="Include all documented atmospheric levels")
    group.add_argument("--pressure-pa",type=int,help="Single pressure within a documented profile")
    parser.add_argument("--generations",type=int,default=192)
    parser.add_argument("--override",type=json.loads,help="Integer inputs for a controlled comparison")
    args=parser.parse_args()
    if args.coevolution and (args.models or args.bench):
        parser.error("Coevolution exports population histories only")
    if args.case and not args.world:
        parser.error("--case requires --world")
    if args.pressure_pa is not None and not args.world:
        parser.error("--pressure-pa requires --world")
    if args.layers and args.world and args.world not in layers():
        parser.error("No atmospheric profile for this world")
    runs=[]
    for key in ([args.world] if args.world else worlds):
        record=worlds[key]
        cases=("temperate","dry") if record["level"]=="unknown" else ("reference",)
        for case in ([args.case] if args.case else cases):
            pressures=[args.pressure_pa]
            if args.layers and key in layers():
                pressures=[item["pressurePa"] for item in layers()[key]]
            for pressure in pressures:
                runs.append(simulate(args.bridge,record,case,args.generations,args.override,pressure,args.coevolution))
    args.output.mkdir(parents=True)
    for run in runs:
        result=run["result"]
        name=run["id"]+"-"+run["case"]
        if run["layer"] is not None:
            name+="-"+str(run["layer"]["pressurePa"])+"Pa"
        (args.output/(name+".json")).write_text(json.dumps(run,indent=2,allow_nan=False,ensure_ascii=False)+"\n",encoding="utf-8")
        if (args.models or args.bench) and result["status"]=="living":
            from physiology import develop, save_capture
            blob,size,recipe=develop(args.bridge,run["input"])
            if recipe!=dict(result,input=run["input"],seed=17):
                raise ValueError("Inconsistent specimen replay")
            if args.bench:
                save_capture(blob,size,recipe,args.bench,args.output/name,yaw=.07,
                             framing=[.95*max(size[0],size[1],size[2]*.74),size[1],0])
            else:
                (args.output/(name+".glb")).write_bytes(blob)
        if args.coevolution:
            print(name,result["status"],result["firstLife"],result["count"],result["history"][-1]["oxygenPpm"])
            continue
        print(name,result["status"],result["count"],result["extinctAt"],run["outcome"]["emptyAt"])


if __name__=="__main__":
    main()
