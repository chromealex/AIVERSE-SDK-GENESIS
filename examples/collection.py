"""Generate one named specimen, a group or the full GENESIS collection."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

from bake import export, require
from fetch import CATALOG, source

# Approximate landmarks as fractions of the source height, in ten-thousandths.
# These profiles retarget an inherited response, without adding species solvers.
PROFILES = {
    "herb": (("base","stem","leaves","bud","tips"), (0,1450,4200,7800,10000)),
    "quadruped": (("foot","leg","body","back","upper"), (0,2000,5100,7000,7900)),
    "upright": (("base","lower","body","upper","head"), (0,1400,3750,5950,7200)),
}
YAW = {"quadruped":1.02, "upright":.52, "herb":.38}


def recipe_for(bridge,key,planet,blob):
    item=CATALOG[key]
    require(isinstance(planet,dict) and "lineage" not in planet,"Choose lineage by specimen")
    request=dict(planet,lineage=item["lineage"])
    if set(planet).intersection({"orbitMilliAU","eccentricityPermille","dayHours","tiltTenths",
                                 "digestionPermille","transferPermille","membranePermille",
                                 "carbonDioxidePpm","waterVaporPpm","nitrogenPpm","argonPpm"}):
        request.setdefault("diet",item["diet"])
    raw=subprocess.check_output([bridge.resolve(),json.dumps(request),"--anatomy"])
    recipe=json.loads(raw)
    require(recipe["schema"]==2 and recipe["lineage"]==item["lineage"],"Wrong bridge")
    form=item["form"]
    if form in PROFILES:
        names,levels=PROFILES[form]
        for station,name,level in zip(recipe["stations"],names,levels):
            station.update(name=name,level=level)
    recipe.update(input=request,sourceSha256=hashlib.sha256(blob).hexdigest(),
                  specimen=key,form=form)
    return recipe


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("bench",type=Path)
    parser.add_argument("selection",choices=["all","plants","animals","people",*CATALOG])
    parser.add_argument("output",type=Path)
    parser.add_argument("--planet",type=json.loads,default={"gravityMilliG":1000})
    parser.add_argument("--cache",type=Path)
    args=parser.parse_args()
    for key,item in CATALOG.items():
        if args.selection not in ("all",key,item["group"]):
            continue
        print(key,flush=True)
        dest=args.output/key
        require(not dest.exists(),"Choose a new output directory")
        blob=source(key,args.cache)
        recipe=recipe_for(args.bridge,key,args.planet,blob)
        export(blob,recipe,args.bench,dest,YAW.get(item["form"]))


if __name__=="__main__":
    main()
