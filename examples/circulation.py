"""Paired Earth circulation experiments. Read a bridge from an external build."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess


def scenarios():
    for air,current,crust,life in itertools.product((0,800),(0,600),(0,600),(0,1)):
        yield "factorial",dict(airPermille=air,currentPermille=current,
                               crustEvolutionPermille=crust,regionalLife=life)
    for rotation in (0,250,500,2000,5000):
        yield "rotation",dict(rotationPermille=rotation)
    for migration in (0,200,400,800,1000):
        yield "migration",dict(migrationPermille=migration)
    for crust in (200,400,800,1000):
        yield "crust",dict(crustEvolutionPermille=crust)
    yield "dry",dict(waterPermille=0)
    yield "dark",dict(lightPermille=0)
    for seed in range(16):
        yield "ensemble",dict(seed=seed)


def trial(bridge,name,settings):
    request=json.dumps(dict(settings,interval=1,mapInterval=512))
    d=json.loads(subprocess.check_output([bridge,request,"--earth-circulation"]))
    rows=d["history"]
    if d["schema"]!=14 or len(rows)!=513 or not d["elementBalance"] or d["energyResidualJ"] or d["sinkResidualMilliJ"]:
        raise ValueError(f"Unbalanced or incomplete run {request}")
    s=d["settings"]
    end=rows[-1]
    p=end["planet"]
    r=end["regional"]
    c=end["crust"]
    a=end["air"]
    life=end.get("ecosystems",{})
    growth=sum(row["crust"]["growthZg"] for row in rows[:-1])
    recycled=sum(row["crust"]["recyclingZg"] for row in rows[:-1])
    if growth-recycled!=c["crustMassZg"]-rows[0]["crust"]["crustMassZg"]:
        raise ValueError("Crust budget mismatch")
    gross=sum(row["fixedMmol"] for row in rows)
    sinks=sum(row["oxidizedMmol"]+row["geology"]["ironSinkMmol"]+
              row["geology"]["hydrogenSinkMmol"] for row in rows)
    if gross-sinks!=end["oxygenPpm"]:
        raise ValueError("Oxygen budget mismatch")
    def cumulative(key):
        return sum(row["ecosystems"][key] for row in rows) if life else ""
    def count(start):
        if not life:
            return ""
        return sum(sum(life[k][start:start+32]) for k in ("photo","chemical","ammonia","methane"))
    if life and count(0)+count(32)!=p["population"]:
        raise ValueError("Population mismatch")
    return dict(case=name,seed=s["seed"],air=s["airPermille"],current=s["currentPermille"],
                crust=s["crustEvolutionPermille"],life=s["regionalLife"],rotation=s["rotationPermille"],
                migration=s["migrationPermille"],water=s["waterPermille"],light=s["lightPermille"],
                surfaceGW=p["surfaceHeatGW"],mantleK=p["mantleK"],crustM=c["crustThicknessM"],
                growthZg=growth,recycledZg=recycled,crustSourcePpm=c["crustSourcePpm"],
                ceilingStates=sum(row["planet"]["crustCapacity"]==160 for row in rows),
                landWet=r["wetLandPermille"],rain=a["precipitationTotal"],seaHeat=end["ocean"]["heatMoved"],
                minMilliK=r["minMilliK"],meanMilliK=r["meanMilliK"],maxMilliK=r["maxMilliK"],
                ice=p["icePermille"],weatheredCO2=sum(row["geology"]["weatheredCO2Mmol"] for row in rows),
                firstLife=d["events"]["firstLife"],population=p["population"],land=count(0),ocean=count(32),
                occupied=life.get("occupied",""),netInflows=cumulative("moved"),arrivals=cumulative("arrivals"),
                losses=cumulative("lost"),grossO2=gross,sinks=sinks,finalO2ppm=end["oxygenPpm"])


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("--write",action="store_true")
    args=parser.parse_args()
    rows=[trial(args.bridge.resolve(),label,cfg) for label,cfg in scenarios()]
    path=Path(__file__).resolve().parents[1]/"docs"/"circulation.csv"
    output=io.StringIO()
    writer=csv.DictWriter(output,fieldnames=rows[0].keys(),lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    if args.write:
        path.write_text(output.getvalue(),encoding="utf-8")
    if output.getvalue()!=path.read_text(encoding="utf-8"):
        raise ValueError("Circulation controls differ")
    print(len(rows),"histories reproduced")
    ensemble=[r for r in rows if r["case"]=="ensemble"]
    for key in ("firstLife","population","occupied","arrivals","grossO2","finalO2ppm"):
        values=[r[key] for r in ensemble]
        print(key,min(values),max(values))
