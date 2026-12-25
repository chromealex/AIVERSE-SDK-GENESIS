"""Export one static tree from a completed GENESIS biosphere run."""
import argparse
from dataclasses import asdict, dataclass
import hashlib
import json
import math
from pathlib import Path
import subprocess

from bake import require, save_capture
from grow import assemble


@dataclass(frozen=True)
class Form:
    stature: float
    girth: float
    lean: float
    clearance: float
    rise: float
    sag: float
    spread: float
    supports: int
    blades: int
    length: float
    width: float
    tilt: float
    clustering: float
    tint: list[float]


def form_for(state):
    """Art controls computed only from resolved measurements, independent of preset name."""
    require(state["alive"]>0 and state["producersMilli"]>0,
            "No surviving producers. A living tree cannot be exported.")
    def fraction(key):
        value=state[key]
        require(0<=value<=1000, "Invalid "+key)
        return value/1000
    water=fraction("waterMilli")
    light=fraction("lightMilli")
    exposure=fraction("exposureMilli")
    photo=fraction("photoShareMilli")
    grazers=fraction("grazersMilli")
    producers=fraction("producersMilli")
    red=fraction("redPermille")
    ocean=fraction("oceanPermille")
    locked=state["locked"]
    require(locked in (0,1) and 250<=state["gravityMilliG"]<=3000,"Invalid planet")
    load=math.sqrt(state["gravityMilliG"]/1000)-1
    # Short, thick stems for heavy loads. Lean towards persistent directional light.
    coast=max(0,(ocean-.80)/.20)
    shade=max(0,.67-light)
    reserve=1-photo
    return Form(
        stature=(.85+.22*water+.10*shade-.17*exposure-.14*coast)/(1+.58*load),
        girth=1+.56*load+.28*reserve+.19*coast,
        lean=locked*(.13+.23*shade),
        clearance=.20+.26*coast+.15*shade+.09*photo,
        rise=(1-.57*load)*(.98-.29*coast-.30*locked),
        sag=.09+.24*load+.12*reserve,
        spread=.42*load+.60*shade+.30*coast+.42*locked-.36*reserve,
        supports=round(8*coast),
        blades=round(5+3*producers+2*water+1.5*photo-1.6*grazers),
        length=.85+.25*water+.62*shade+.28*(red-.5),
        width=.53+.52*water+.66*shade+.25*photo+.42*(red-.5),
        tilt=.42*exposure+.31*reserve-.60*shade,
        clustering=.87+.66*reserve+.35*exposure,
        tint=[1-.22*water,1-.36*exposure-.44*max(0,red-.5),.66+.32*water])


def develop(bridge,planet,seed,cache):
    require(isinstance(planet,dict) and 0<=seed<=2**32-1,"Expected a planet and a 32-bit seed")
    raw=subprocess.check_output([bridge.resolve(),json.dumps(planet),"--biosphere"])
    return build(json.loads(raw),planet,seed,cache)


def build(recipe,planet,seed,cache):
    """Bake a tree from a biosphere recipe, also the producer entry of a world reply."""
    require(recipe["schema"]==4 and recipe["lineage"]=="tree","Wrong plugin version")
    form=form_for(recipe["biosphere"])
    recipe.update(input=planet,seed=seed,form=asdict(form))
    model,size=assemble(recipe,cache,form)
    return model,size,recipe


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--bench",type=Path,help="Render a PNG and save the scene with the model")
    parser.add_argument("--cache",type=Path)
    parser.add_argument("--planet",type=json.loads,default={"preset":"earth"})
    parser.add_argument("--seed",type=int,default=17)
    parser.add_argument("--span",type=float,help="Fixed camera reference height in metres")
    args=parser.parse_args()
    require(not args.output.exists(),"Choose a new destination")
    if args.span is not None:
        require(args.bench and math.isfinite(args.span) and args.span>0,"Use --bench and positive span")
    model,size,recipe=develop(args.bridge,args.planet,args.seed,args.cache)
    if args.bench:
        span=args.span or max(size)
        save_capture(model,size,recipe,args.bench,args.output,framing=[span]*3)
    else:
        args.output.parent.mkdir(exist_ok=True,parents=True)
        with args.output.open("xb") as f:
            f.write(model)
    print(json.dumps(dict(form=recipe["form"],sizeMetres=size,sha256=hashlib.sha256(model).hexdigest())))


if __name__=="__main__":
    main()
