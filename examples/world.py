"""Turn one set of planet parameters into a ready set of GENESIS creatures.

The native `world` method runs the tree biosphere and the shared-ancestor
grazer for the same planet. This script bakes every returned creature with the
existing generators and writes one GLB per creature plus `world.json`.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

from bake import require
import biosphere
import fauna


def request(bridge,planet):
    require(isinstance(planet,dict),"Expected a JSON object of planet parameters")
    raw=subprocess.check_output([Path(bridge).resolve(),
                                 json.dumps(planet,allow_nan=False,separators=(",",":")),"--world"])
    world=json.loads(raw)
    require(world["schema"]==26 and world["experiment"]=="world","Expected GENESIS world schema 26")
    return world


def develop(bridge,planet,seed=17,cache=None,allow_history=False,gait="native"):
    """Yield (role, GLB bytes, size in metres, recipe) for each creature that can be baked."""
    require(0<=seed<2**32,"Expected an unsigned 32-bit seed")
    world=request(bridge,planet)
    baked,skipped=[],[]
    for creature in world["creatures"]:
        role,recipe=creature["role"],creature["recipe"]
        if creature["status"]!="living" and not allow_history:
            skipped.append(dict(role=role,status=creature["status"],generation=creature["generation"]))
            continue
        if creature["method"]=="biosphere":
            blob,size,recipe=biosphere.build(recipe,planet,seed,cache)
        elif creature["method"]=="fauna":
            blob,size,recipe=fauna.build(recipe,planet,seed,allow_history,
                                             bridge if gait=="native" else None)
        else:
            raise SystemExit(f'Unknown creature method {creature["method"]}')
        baked.append((role,blob,size,recipe))
    return world,baked,skipped


def main():
    parser=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("bridge",type=Path,help="Native specimens0 or specimens1 harness")
    parser.add_argument("output",type=Path,help="New directory for the creature set")
    parser.add_argument("--planet",type=json.loads,default={"preset":"earth"})
    parser.add_argument("--seed",type=int,default=17)
    parser.add_argument("--cache",type=Path,help="Texture cache for the tree generator")
    parser.add_argument("--last-survivor",action="store_true",
                        help="Also bake a grazer that died out before the requested generation")
    parser.add_argument("--gait",choices=("native","legacy"),default="native",help="Grazer walk source")
    args=parser.parse_args()
    require(not args.output.exists(),"Choose a new destination")
    world,baked,skipped=develop(args.bridge,args.planet,args.seed,args.cache,args.last_survivor,args.gait)
    args.output.mkdir(parents=True)
    files=[]
    for role,blob,size,recipe in baked:
        path=args.output/f"{role}.glb"
        with path.open("xb") as stream:
            stream.write(blob)
        files.append(dict(role=role,file=path.name,status=recipe["status"] if "status" in recipe else "living",
                          generation=recipe["generation"],sizeMetres=size,
                          sha256=hashlib.sha256(blob).hexdigest()))
    manifest=dict(input=args.planet,seed=args.seed,status=world["status"],planet=world["planet"],
                  community=world["community"],creatures=files,skipped=skipped)
    with (args.output/"world.json").open("x") as stream:
        json.dump(dict(manifest,reply=world),stream,indent=2)
    print(json.dumps(manifest,indent=2))


if __name__=="__main__":
    main()
