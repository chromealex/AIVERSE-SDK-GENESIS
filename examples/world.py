"""Turn one set of planet parameters into a ready set of GENESIS creatures.

The native `world` method runs the tree biosphere and the shared-ancestor
grazer for the same planet and applies the designer brief (seed, style,
creature constraints, time budget). This script bakes every returned creature
with the existing generators, using each creature's `traits`, `look` and
`bakeSeed`, and writes one GLB per species plus `world.json`.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import re
import subprocess
import time

from bake import require
import biosphere
import fauna


def request(bridge,planet):
    require(isinstance(planet,dict),"Expected a JSON object of planet parameters")
    raw=subprocess.check_output([Path(bridge).resolve(),
                                 json.dumps(planet,allow_nan=False,separators=(",",":")),"--world"])
    world=json.loads(raw)
    require(world["schema"] in (27,28,29,30) and world["experiment"]=="world","Expected GENESIS world schema 27 to 30")
    return world


def locked(path,selected=()):
    """Read a Studio recipe set without asking the current generator for a replacement."""
    record=json.loads(path.read_text(encoding="utf-8"))
    require(record.get("schema")=="genesis.species-lock/1","Unknown species lock format")
    payload=record["payload"]
    require(hashlib.sha256(payload.encode()).hexdigest()==record["sha256"],"Damaged species lock")
    snapshot=json.loads(payload)
    world=snapshot["world"]
    require(world["experiment"]=="world" and world["schema"]==30,"Unsupported locked world schema")
    ids=set()
    for c in world["creatures"]:
        role=c["role"]
        require(role in ("producer","grazer","predator"),"Unknown locked role")
        name=c["species"]
        require(re.fullmatch(role+r"-[0-9]+",name) and name not in ids,"Invalid locked species id")
        ids.add(name)
        producer=role=="producer"
        require(c["method"]==("biosphere" if producer else "fauna") and
                c["recipe"]["schema"]==(4 if producer else 5) and
                c["recipe"]["lineage"]==("tree" if producer else "grazer"),"Wrong locked recipe")
    require(ids and set(selected)<=ids,"No such locked species")
    if selected:
        world["creatures"]=[c for c in world["creatures"] if c["species"] in selected]
    return snapshot["request"],world


def styled(creature):
    """The creature's recipe with the designer traits and look applied for the bakers."""
    require(creature["method"] in ("fauna","biosphere") and "recipe" in creature,
            "This offline baker needs a fauna or biosphere recipe. Use genesis_export for atlas plans.")
    recipe=copy.deepcopy(creature["recipe"])
    if creature["role"]=="predator":
        recipe["role"]="predator"
    if creature["method"]=="biosphere":
        recipe["growth"]=dict(recipe["growth"],**creature["traits"])
    else:
        recipe["anatomy"]=dict(recipe["anatomy"],**creature["traits"])
        if "look" in creature:
            recipe["look"]=creature["look"]
    return recipe


def develop(bridge,planet,seed=None,cache=None,allow_history=False,budget_ms=None,gait="native",lod=0,gaits=False,*,snapshot=None):
    """Yield (species, GLB bytes, size in metres, recipe) for each creature that can be baked.

    `seed` overrides every creature's bakeSeed. `budget_ms` (default: the
    request's budgetMs) stops baking once the wall-clock time is spent.
    """
    require(seed is None or 0<=seed<2**32,"Expected an unsigned 32-bit seed")
    start=time.monotonic()
    world=request(bridge,planet) if snapshot is None else snapshot
    budget=budget_ms if budget_ms is not None else world["design"]["budget"]["budgetMs"] or None
    baked,skipped=[],[]
    for creature in world["creatures"]:
        species=creature["species"]
        if creature["status"] not in ("living","design-only") and not allow_history:
            skipped.append(dict(species=species,status=creature["status"],generation=creature["generation"]))
            continue
        if budget is not None and baked and (time.monotonic()-start)*1000>budget:
            skipped.append(dict(species=species,status="budget",generation=creature["generation"]))
            continue
        bake_seed=creature["bakeSeed"] if seed is None else seed
        recipe=styled(creature)
        if creature["method"]=="biosphere":
            blob,size,recipe=biosphere.build(recipe,planet,bake_seed,cache)
        elif creature["method"]=="fauna":
            blob,size,recipe=fauna.build(recipe,planet,bake_seed,True,
                                             bridge if gait=="native" else None,lod=lod,gaits=gaits)
        else:
            raise SystemExit(f'Unknown creature method {creature["method"]}')
        baked.append((creature,blob,size,recipe))
    return world,baked,skipped


def wild_metadata(recipe):
    """Sidecar for the scene loader. Geometry is already in metres, facing +X."""
    gait=recipe["gait"]
    meta=dict(forward="+X",ground=0,pattern=gait["pattern"],speed=gait["speedUmPerSecond"]/1e6,
                stride=gait["strideUm"]/1e6,cycle=gait["cycleUs"]/1e6)
    if gait.get("gaits"):
        meta["gaits"]=[dict(name=g["name"],speed=g["speedUmPerSecond"]/1e6) for g in gait["gaits"]]
    return meta


def main():
    parser=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("bridge",type=Path,help="Native specimens0 or specimens1 harness")
    parser.add_argument("output",type=Path,help="New directory for the creature set")
    source=parser.add_mutually_exclusive_group()
    source.add_argument("--planet",type=json.loads,default={"preset":"earth"})
    source.add_argument("--locked",type=Path,help="Bake recipes saved by genesis_catalog action lock")
    parser.add_argument("--species",action="append",default=[],help="Choose a locked species id (repeatable)")
    parser.add_argument("--seed",type=int,help="Override every creature's bakeSeed")
    parser.add_argument("--cache",type=Path,help="Texture cache for the tree generator")
    parser.add_argument("--budget-ms",type=int,help="Wall-clock bake budget; default is the request's budgetMs")
    parser.add_argument("--gait",choices=("native","legacy"),default="native",
                        help="Walk/Idle clips from the native gait method, or the legacy deer walk")
    parser.add_argument("--last-survivor",action="store_true",
                        help="Also bake a grazer that died out before the requested generation")
    parser.add_argument("--lod",type=int,choices=(0,1,2),default=0,
                        help="Animal mesh resolution: 0 full, 1 medium, 2 distant. Rig and gait are shared.")
    parser.add_argument("--wild",action="store_true",
                        help="Include native gait ladder, transitions and playback metadata for genesis_wild (animal GLBs only)")
    args=parser.parse_args()
    require(not args.wild or args.gait=="native","--wild needs --gait native")
    require(not args.output.exists(),"Choose a new destination")
    snapshot=None
    if args.locked:
        if args.seed is not None:
            parser.error("--locked keeps each saved bakeSeed")
        try:
            args.planet,snapshot=locked(args.locked,args.species)
        except OSError:
            parser.error("Cannot read species lock")
        except (ValueError,TypeError,KeyError,AttributeError):
            parser.error("Invalid lock, incompatible recipe or unknown species id")
    elif args.species:
        parser.error("--species needs --locked")
    world,baked,skipped=develop(args.bridge,args.planet,args.seed,args.cache,args.last_survivor,args.budget_ms,args.gait,args.lod,gaits=args.wild,snapshot=snapshot)
    if args.locked and skipped:
        parser.error("A locked species was skipped. Check the budget and --last-survivor")
    args.output.mkdir(parents=True)
    files=[]
    for creature,blob,size,recipe in baked:
        path=args.output/f'{creature["species"]}.glb'
        with path.open("xb") as stream:
            stream.write(blob)
        if args.wild and creature["method"]=="fauna":
            with path.with_suffix(".glb.json").open("x") as stream:
                json.dump(wild_metadata(recipe),stream,indent=2)
        files.append(dict(species=creature["species"],name=creature["name"],role=creature["role"],file=path.name,
                          status=creature["status"],generation=creature["generation"],
                          bakeSeed=recipe["seed"],sizeMetres=size,
                          scaryPermille=creature.get("scaryPermille"),adjusted=creature["adjusted"],
                          sha256=hashlib.sha256(blob).hexdigest()))
    manifest=dict(input=args.planet,status=world["status"],planet=world["planet"],
                  community=world["community"],design=world["design"],creatures=files,skipped=skipped)
    with (args.output/"world.json").open("x") as stream:
        json.dump(dict(manifest,reply=world),stream,indent=2)
    print(json.dumps(manifest,indent=2))


if __name__=="__main__":
    main()
