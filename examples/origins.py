"""Generate independent consumers with evolving topology in the GENESIS biosphere."""
import argparse
import json
from pathlib import Path
import subprocess
import zlib
import numpy as np
from bake import require, save_capture
from fauna_mesh import Mesh, encode
from fauna_coat import png, mix
from origin_body import build


WORLDS=("earth","superEarth","ocean","redStar","locked","alteredAir")


def noise(rng,u,v,n):
    """Periodic smooth pigment variation with matching circumferential edges."""
    cells=rng.standard_normal((n,n))
    x,y=u*n,v*n
    i,j=x.astype(int),y.astype(int)
    a,b=x-i,y-j
    a,b=a*a*(3-2*a),b*b*(3-2*b)
    return ((1-a)*(cells[i%n,j%n]*(1-b)+cells[i%n,(j+1)%n]*b)
            +a*(cells[(i+1)%n,j%n]*(1-b)+cells[(i+1)%n,(j+1)%n]*b))


def materials(recipe):
    a=recipe["anatomy"]
    # Art direction is separate from fitness. No world name or species lookup.
    hue={"absorb":[132,61,73],"graze":[70,98,63],"filter":[28,101,117],"hunt":[62,39,68]}
    tone=np.array(hue[a["feeding"]],float)
    if a["limb"]=="strut":
        tone=np.array([137.,82.,36.])
    if not a["bilateral"] and a["appendages"]:
        tone=np.array([118.,56.,34.])
    warm=a["feeding"] in ("graze","absorb")
    edge=np.array([228,156,77] if warm else [75,199,179],float)
    if a["feeding"]=="hunt":
        edge=np.array([239.,98.,49.])
    light=np.array([227.,197.,156.] if warm else [158.,201.,193.])
    colors=dict(body=tone,plate=tone*.71,accent=edge*.58+tone*.38,membrane=tone*.81+light*.15,
                ventral=light*.48+tone*.49,dark=tone*.19,eye=[10,16,19],glint=[253,253,250])

    def material(name):
        base=np.array(colors[name],float)
        rough=dict(eye=.10,glint=.12,dark=.59,plate=.34,membrane=.38,body=.49).get(name,.43)
        images={}
        factor=((base/255)**2.2).tolist()
        if name in ("body","plate","membrane","ventral","accent"):
            size=512 if name in ("body","plate") else 256
            rng=np.random.default_rng([recipe["seed"],zlib.crc32(name.encode())])
            u,v=np.meshgrid(np.arange(size)/size,np.arange(size)/size)
            fine=rng.standard_normal(u.shape)
            m=noise(rng,u,v,6)+.52*noise(rng,u,v,15)+.25*noise(rng,u,v,36)
            micro=noise(rng,u,v,83)
            pigment=np.clip(.26*m+.14*micro+.03*fine,0,1)
            color=mix(base,edge,pigment*.55)
            if name=="body":
                if a["bilateral"]:
                    color=mix(color,light,.6*np.clip(np.cos(v*2*np.pi)+m*.11,0,1))
                else:
                    color=mix(color,light,np.clip(.75-1.6*u+.12*m,0,.53))
            if name=="plate":
                color=mix(color,edge,np.clip((u-.76)*3+.18*m,0,.75))
            if name=="membrane":
                color=mix(color,light,.27*np.clip(u+.26*m,0,1))
            ripple=np.sin(2*np.pi*(u*26+.19*m))
            field=m*.35+micro*.46+fine*.17+.16*ripple
            dv,du=np.gradient(field)
            norm=np.stack((-du,-dv,np.full_like(du,.90)),axis=-1)
            norm/=np.linalg.norm(norm,axis=2,keepdims=True)
            images=dict(baseColorTexture=png(color+(19*field)[...,None]),
                        normalTexture=png(127.5*(1+norm)))
            factor=[1.,1.,1.]
        pbr=dict(baseColorFactor=factor+[1.],metallicFactor=0.,roughnessFactor=rough)
        return dict(name=name,pbrMetallicRoughness=pbr,doubleSided=True),images
    return material


def develop(bridge,planet,seed=17):
    request=json.dumps(planet,allow_nan=False,separators=(",",":"))
    recipe=json.loads(subprocess.check_output([Path(bridge).resolve(),request,"--origins"]))
    require(recipe["schema"]==6 and recipe["experiment"]=="origins","Expected GENESIS origins schema 6")
    require(recipe["status"]=="living",f'Consumer extinct at generation {recipe["extinctAt"]}')
    require(0<=seed<2**32,"Expected an unsigned 32-bit pattern seed")
    recipe.update(input=planet,seed=seed)
    mesh=Mesh()
    skeleton=build(mesh,recipe["anatomy"])
    blob,size=encode(mesh,skeleton,None,materials(recipe),recipe)
    return blob,size,recipe


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("output",type=Path)
    group=parser.add_mutually_exclusive_group()
    group.add_argument("--planet",type=json.loads,default={"preset":"earth"})
    group.add_argument("--all",action="store_true")
    parser.add_argument("--bench",type=Path)
    parser.add_argument("--seed",type=int,default=17)
    args=parser.parse_args()
    if args.all:
        args.output.mkdir(parents=True)
    for planet in ([{"preset":k} for k in WORLDS] if args.all else [args.planet]):
        blob,size,recipe=develop(args.bridge,planet,args.seed)
        dest=args.output
        if args.all:
            dest/=planet["preset"]+("" if args.bench else ".glb")
        if args.bench:
            save_capture(blob,size,recipe,args.bench,dest,framing=[.99*max(size),size[1],0])
        else:
            require(dest.suffix.lower()==".glb","Expected a GLB filename")
            with dest.open("xb") as stream:
                stream.write(blob)
        print(recipe["preset"],recipe["generation"],len(blob),flush=True)


if __name__=="__main__":
    main()
