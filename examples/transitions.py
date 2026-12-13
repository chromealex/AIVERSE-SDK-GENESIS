"""Matched Earth transitions. Each row describes a fully specified sensitivity trial."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess

from oxygenation import audit


def scenarios():
    # Keep the marker enabled. Its drift is observational and has no effect on counts.
    for spatial,iron,collective,dispersal in itertools.product((0,1),(1000,100),(0,1),(0,600)):
        yield "factorial",dict(spatialChemistry=spatial,exposedIronPermille=iron,
                               multicellularity=collective,migrationPermille=dispersal)
    for seed in range(16):
        yield "ensemble",dict(seed=seed,migrationPermille=1000)
    for shock,dispersal in itertools.product((False,True),(0,600)):
        args=dict(shortEvents=0,migrationPermille=dispersal,driftPermille=0)
        if shock:
            args["pulses"]=[dict(kind="impact",tick=350,dimmingPermille=800)]
        yield "shock" if shock else "no-shock",args
    for capacity in (2000,3000,3500,4000):
        yield "photosynthesis",dict(photoCapacity=capacity)
    for key in ("driftPermille","mixingPermille","cooperationPermille","waterPermille"):
        yield "zero-"+key,{key:0}


def run(bridge,case,cfg):
    request=json.dumps(dict(cfg,interval=1,mapInterval=512))
    d=json.loads(subprocess.check_output([bridge,request,"--earth-transitions"]))
    h=d["history"]
    if d["schema"]!=15 or len(h)!=513 or not d["elementBalance"] or d["energyResidualJ"] or d["sinkResidualMilliJ"]:
        raise ValueError(f"Unbalanced or incomplete run {request}")
    s=d["settings"]
    audit(h,s)
    end=h[-1]
    o=end["oxygenation"]
    i=end["isolation"]
    m=end.get("multicellularity",{})
    shares=m.get("sharesPpm",["","",""])
    p=end.get("spatialChemistry",{}).get("dissolvedPMmol")
    if p and sum(p)!=end["geology"]["dissolvedPMmol"]:
        raise ValueError("Regional phosphorus imbalance")
    return dict(case=case,seed=s["seed"],spatial=s["spatialChemistry"],iron=s["exposedIronPermille"],
                collective=s["multicellularity"],migration=s["migrationPermille"],drift=s["driftPermille"],
                mixing=s["mixingPermille"],cooperation=s["cooperationPermille"],water=s["waterPermille"],
                shortEvents=s["shortEvents"],photoCapacity=s["photoCapacity"],
                firstLife=d["events"]["firstLife"],firstProduction=o["firstProduction"],
                firstCrossing=o["firstCrossing"],firstSustained=o["firstSustained"],
                persistentSince=o["persistentSince"],drops=o["drops"],oxygenPpm=end["oxygenPpm"],
                firstColony=m.get("firstColony",""),firstDifferentiation=m.get("firstDifferentiation",""),
                solitaryPpm=shares[0],colonyPpm=shares[1],divisionPpm=shares[2],
                consumer=d["events"]["multicellular"],population=end["planet"]["population"],
                landPMmol=sum(p[:32]) if p else "",oceanPMmol=sum(p[32:]) if p else "",
                photoMigrants=sum(r["isolation"]["migrants"] for r in h),
                fstPermille=i["fstPermille"] if i["fstDefined"] else "",
                photoRegions=i["occupied"],longestCurrentIsolation=i["maxIsolationTicks"])


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    rows=[run(args.bridge.resolve(),label,cfg) for label,cfg in scenarios()]
    path=Path(__file__).resolve().parents[1]/"docs"/"transitions.csv"
    output=io.StringIO()
    writer=csv.DictWriter(output,fieldnames=rows[0].keys(),lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    if args.write:
        path.write_bytes(output.getvalue().encode())
    if output.getvalue().encode()!=path.read_bytes():
        raise ValueError("Transition controls differ")
    print(len(rows),"histories reproduced")
    ensemble=[r for r in rows if r["case"]=="ensemble"]
    for key in ("firstCrossing","persistentSince","drops","photoMigrants","firstDifferentiation","oxygenPpm"):
        values=[r[key] for r in ensemble]
        print(key,min(values),max(values),sum(v>0 for v in values))
