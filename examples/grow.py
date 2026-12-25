"""Grow a static tree from an ECS phenotype and six CC0 texture maps."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

import numpy as np

from bake import pack, require, save_capture
from fetch import CATALOG, read

UP = np.array([0.,1.,0.])
GOLDEN = np.pi*(3-np.sqrt(5))


def unit(v):
    return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-12)


def horizontal(angle):
    return np.stack((np.cos(angle),np.zeros_like(angle),np.sin(angle)),axis=-1)


def sweep(paths, radii, sides,ground=False):
    """Sweep tapering rings along a batch of curved wood axes."""
    count,n,_=paths.shape
    axis=unit(np.gradient(paths,axis=1))
    # Transport the first radial direction without flipping at a vertical tangent.
    ref=np.eye(3)[np.argmin(abs(axis[:,0]),axis=1)]
    frames=[]
    for direction in axis.transpose(1,0,2):
        ref=unit(ref-direction*np.sum(ref*direction,axis=1,keepdims=True))
        frames.append(ref)
    u=np.stack(frames,axis=1)
    v=np.cross(axis,u)
    a=np.linspace(0,2*np.pi,sides+1)[None,None,:,None]
    radial=u[:,:,None,:]*np.cos(a)+v[:,:,None,:]*np.sin(a)
    width=radii[:,:,None,None]
    if sides==18:
        # Buttresses fade out along the trunk. Keep the seam periodic.
        width=width*(1+.24*np.cos(5*a)*np.exp(-5*paths[:,:,None,1:2]))
    xyz=paths[:,:,None,:]+radial*width
    if sides==18:
        xyz[:,0,:,1]=0  # Tilted first ring must still touch the ground plane.
    if ground:
        # Keep steep rings of stocky stems and arch roots above the ground.
        # Move the ring as a unit to preserve triangles, then recompute normals.
        lower=xyz[:,:,:,1].min(axis=2)
        if np.any(lower<0):
            xyz[:,:,:,1]+=np.maximum(0,-lower)[:,:,None]
    along=np.gradient(xyz,axis=1)
    around=np.roll(xyz[:,:,:-1],-1,axis=2)-np.roll(xyz[:,:,:-1],1,axis=2)
    normal=unit(np.cross(np.concatenate((around,around[:,:,:1]),axis=2),along))
    uv=np.empty((*xyz.shape[:-1],2))
    uv[...,0]=a[...,0]/(2*np.pi)
    dist=np.linalg.norm(np.diff(paths,axis=1),axis=2).cumsum(axis=1)
    uv[...,1]=np.pad(dist,((0,0),(1,0)))[:,:,None]/.65
    start=np.arange(count*n*(sides+1)).reshape(count,n,sides+1)[:,:-1,:-1]
    step=sides+1
    faces=start[...,None]+[0,1,step,1,step+1,step]
    return xyz.reshape(-1,3),normal.reshape(-1,3),uv.reshape(-1,2),faces.ravel()


def relax(paths):
    # Smooth control points before sprouting the next order, preserving both ends.
    paths[:,1:-1]=.23*paths[:,:-2]+.54*paths[:,1:-1]+.23*paths[:,2:]
    return paths


def fork(rng,parents,num,length,spread,up,steps):
    """Place daughter axes on their parent curves, staggered by a spiral angle."""
    count,n,_=parents.shape
    t=(np.arange(num)[None,:]+rng.uniform(.1,.9,(count,num)))/num
    pos=(.27+.71*t)*(n-1)
    i=pos.astype(int)
    row=np.arange(count)[:,None]
    base=parents[row,i]
    tangent=parents[row,i+1]-base
    start=(base+tangent*(pos-i)[...,None]).reshape(-1,3)
    tangent=unit(tangent.reshape(-1,3))
    angle=np.arctan2(tangent[:,2],tangent[:,0])
    side=np.where(np.tile(np.arange(num),count)%2,1,-1)
    angle+=side*rng.uniform(.48,1.52,len(angle))*spread
    d=unit(.42*tangent+horizontal(angle)+UP*rng.uniform(up-.3,up+.3,(len(angle),1)))
    size=length*rng.uniform(.65,1.2,len(angle))*(1.15-.45*t.ravel())
    s=np.linspace(0,1,steps)[None,:,None]
    wobble=rng.normal(0,.045,(len(angle),steps,3))
    wobble[:,0]=0
    return relax(start[:,None,:]+size[:,None,None]*(s*d[:,None,:]+.19*s*s*UP+wobble))


def leaves(rng,twigs,leaf_size,form=None):
    # A rib and two curved edges per leaf. Sample intact leaves in the diffuse atlas.
    count,n,_=twigs.shape
    num=9 if form is None else form.blades
    f=(np.arange(num)[None,:]+rng.uniform(.1,.9,(count,num)))/num
    if form is not None:
        f=1-(1-f)**form.clustering
    pos=(.12+.87*f)*(n-1)
    i=pos.astype(int)
    row=np.arange(count)[:,None]
    base=twigs[row,i]
    segment=twigs[row,i+1]-base
    origin=(base+segment*(pos-i)[...,None]).reshape(-1,3)
    angle=(np.arange(num)[None,:]*GOLDEN+rng.uniform(0,6.28,(count,1))).ravel()
    length=leaf_size*rng.uniform(.64,1.30,(len(angle),1,1))
    axis=unit(horizontal(angle)+.48*unit(segment.reshape(-1,3))+
              UP*rng.uniform(-.35,.8,(len(angle),1)))
    if form is not None:
        axis=unit(axis+UP*form.tilt)
    side=unit(np.cross(UP,axis)+UP*rng.uniform(-.85,.85,(len(angle),1)))
    side=unit(side-axis*np.sum(axis*side,axis=1,keepdims=True))
    normal=np.cross(axis,side)
    # Index pairs form a pointed tip and a small petiole.
    x=np.array([0,.17,.17,.17,.51,.51,.51,.8,.8,.8,1])
    y=np.array([0,-.116,0,.116,-.202,0,.202,-.125,0,.125,0])
    atlas_y=y
    if form is not None:
        y=y*form.width
    z=.10*np.sin(x*np.pi)-.30*abs(y)-.09*x*x
    xyz=origin[:,None,:]+length*(axis[:,None,:]*x[:,None]+side[:,None,:]*y[:,None]+
                                  normal[:,None,:]*z[:,None])
    normals=unit(normal[:,None,:]+side[:,None,:]*(1.5*y[:,None])+
                 axis[:,None,:]*(.45*x[:,None]-.13))
    atlas=np.array([[[61,71],[16,94]],[[28,129],[72,118]],[[98,110],[121,120]],
                    [[31,279],[72,262]],[[250,99],[286,65]],[[226,57],[253,19]]])
    a,b=atlas[rng.integers(len(atlas),size=len(angle))].transpose(1,0,2)
    delta=b-a
    cross=np.stack((-delta[:,1],delta[:,0]),axis=1)
    uv=(a[:,None,:]+delta[:,None,:]*x[:,None]+cross[:,None,:]*atlas_y[:,None]*.83)/352
    faces=np.arange(len(angle))[:,None]*len(x)+[
        0,1,2,0,2,3,1,4,2,2,4,5,2,5,3,3,5,6,
        4,7,5,5,7,8,5,8,6,6,8,9,7,10,8,8,10,9]
    return xyz.reshape(-1,3),normals.reshape(-1,3),uv.reshape(-1,2),faces.ravel()


# GPU-TWIN: exempt — bounded offline GLB authoring, no runtime mesh update.
def geometry(growth,seed,form=None):
    rng=np.random.default_rng(seed)
    height=growth["leaderMm"]/1000
    radius=growth["radiusMm"]/1000
    count=growth["branchCount"]
    length=growth["lateralMm"]/1000
    # Interpolate among inherited forms, leaving pre-atmosphere recipes intact.
    spread=(growth.get("spreadingPermille",500)-500)/500
    if form is not None:
        height*=form.stature
        radius*=form.girth
        spread=np.clip(spread+form.spread,-1,1)
    t=np.linspace(0,1,39)
    trunk=UP*t[:,None]*height
    trunk+=horizontal(4*t+seed)*(.115*t[:,None])
    trunk+=horizontal(19*t)*(.032*np.sin(9*t)[:,None])
    trunk+=rng.normal(0,.012,trunk.shape)*t[:,None]
    if form is not None:
        trunk[:,0]+=height*form.lean*t**1.6
    r=radius*((1-t)**.70+.025+.63*np.exp(-28*t))
    wood=[sweep(trunk[None,:,:],r[None,:],18,ground=form is not None)]
    # Uneven whorls and a narrower crown near the leader.
    level=.27+.70*(np.arange(count)+rng.uniform(.08,.92,count))/count
    if form is not None:
        level=form.clearance+(.97-form.clearance)*(level-.27)/.70
    base=np.array([np.interp(level,t,axis) for axis in trunk.T]).T
    azimuth=np.arange(count)*GOLDEN+rng.uniform(-.25,.25,count)+seed
    breadth=(1.03-1.10*(level-.48)**2)*rng.uniform(.74,1.18,count)
    lift=rng.uniform(-.1,.55,count)+.65*level
    s=np.linspace(0,1,11)[None,:,None]
    bend=horizontal(azimuth[:,None]+.32*np.sin(5*s[:,:,0]+azimuth[:,None]))
    direction=bend*(1-.38*level[:,None,None])*(1+.48*spread)
    direction+=UP*((lift[:,None,None]+.28*s)*(1-.48*spread))
    if form is not None:
        # Distal sag under load. A fixed light direction favours one half of the crown.
        direction[:,:,1]*=form.rise
        direction[:,:,1]-=form.sag*s[:,:,0]**2
        breadth*=1+form.lean*np.cos(azimuth)
    branches=base[:,None,:]+length*breadth[:,None,None]*(direction*s+
             rng.normal(0,.033,(count,11,3))*np.sqrt(s))
    relax(branches)
    layers=[(branches,.35,10)]
    second=fork(rng,branches,6,length*.53,1.1+.36*spread,.38-.24*spread,7)
    layers.append((second,.14,7))
    third=fork(rng,second,4,length*.29,1.35,.34,5)
    layers.append((third,.063,5))
    twigs=fork(rng,third,growth["shootsPerTwig"],length*.175,1.55,.18,4)
    layers.append((twigs,.022,4))
    for paths,factor,sides in layers:
        widths=radius*factor*np.linspace(1,.17,paths.shape[1])
        wood.append(sweep(paths,np.broadcast_to(widths,paths.shape[:2]),sides,ground=form is not None))
    if form is not None and form.supports:
        wood.append(supports(rng,trunk,radius,form.supports))
    offsets=np.cumsum([0]+[len(m[0]) for m in wood[:-1]])
    stem=[np.concatenate([m[i] for m in wood]) for i in range(3)]
    stem.append(np.concatenate([m[3]+offset for m,offset in zip(wood,offsets)]))
    blade=growth["leafMm"]/1000
    foliage=leaves(rng,twigs,blade if form is None else blade*form.length,form)
    return stem,foliage


def supports(rng,trunk,radius,count):
    """Generate arched support roots joining the lower trunk to the floor."""
    start=trunk[rng.integers(4,12,count)]
    a=np.linspace(0,2*np.pi,count,endpoint=False)+rng.uniform(-.28,.28,count)
    t=np.linspace(0,1,13)[None,:,None]
    reach=radius*rng.uniform(5,10,(count,1,1))
    angle=a[:,None]+rng.uniform(-.32,.32,(count,1))*t[:,:,0]
    curve=reach*horizontal(angle)*np.sin(1.48*t)
    path=start[:,None,:]+curve
    path[:,:,1]=start[:,1:2]*(1-t[:,:,0]**rng.uniform(.95,1.56,(count,1)))
    # Secondary roots start on the primary curves and seek separate ground contacts.
    base=path[np.arange(count),rng.integers(3,8,count)]
    side=rng.choice([-1,1],(count,1))
    split=base[:,None,:]+.55*reach*horizontal(angle+side*.78)*np.sin(1.46*t)
    split[:,:,1]=base[:,1:2]*(1-t[:,:,0]**1.25)
    paths=np.concatenate((path,split))
    paths[:,:,[0,2]]+=rng.normal(0,.026,(2*count,13,2))*np.sin(t*np.pi)
    relax(paths)
    paths[:,-1,[0,2]]=paths[:,-2,[0,2]]
    widths=radius*rng.uniform(.38,.62,(count,1))*(1-.74*t[:,:,0]+.13*t[:,:,0]**12)
    return sweep(paths,np.concatenate((widths,.51*widths)),9,ground=True)


def assemble(recipe,cache,form=None):
    doc=dict(asset=dict(version="2.0",generator="AIVERSE GENESIS",extras=dict(genesis=recipe)),
             scene=0,scenes=[dict(nodes=[0])],nodes=[dict(mesh=0)],meshes=[dict(primitives=[])],
             bufferViews=[],accessors=[],images=[],textures=[],materials=[])
    data=bytearray()

    def view(blob):
        data.extend(bytes(-len(data)%4))
        doc["bufferViews"].append(dict(buffer=0,byteOffset=len(data),byteLength=len(blob)))
        data.extend(blob)
        return len(doc["bufferViews"])-1

    def attribute(values,kind):
        values=values.astype("<u4" if kind=="SCALAR" else "<f4")
        acc=dict(bufferView=view(values.tobytes()),type=kind,count=len(values),
                 componentType=5125 if kind=="SCALAR" else 5126)
        if kind=="VEC3":
            acc.update(min=values.min(0).tolist(),max=values.max(0).tolist())
        doc["accessors"].append(acc)
        return len(doc["accessors"])-1

    wood,leaves_mesh=geometry(recipe["growth"],recipe["seed"],form)
    for material,(name,mesh) in enumerate(zip(("branch","leaves"),(wood,leaves_mesh))):
        for suffix in ("diff","nor_gl","arm"):
            key=f"textures/tree_small_02_{name}_{suffix}_2k.jpg"
            item=CATALOG["tree"]["files"][key]
            image=read(item,cache)
            doc["images"].append(dict(bufferView=view(image),mimeType="image/jpeg"))
            doc["textures"].append(dict(source=len(doc["images"])-1))
        tex=material*3
        doc["materials"].append(dict(name=name,doubleSided=True,
            normalTexture=dict(index=tex+1,scale=.7),
            pbrMetallicRoughness=dict(baseColorTexture=dict(index=tex),metallicFactor=0,
                                      roughnessFactor=.92,metallicRoughnessTexture=dict(index=tex+2))))
        if form is not None and name=="leaves":
            doc["materials"][-1]["pbrMetallicRoughness"]["baseColorFactor"]=[*form.tint,1.]
        xyz,normals,uv,tri=mesh
        attribs=dict(POSITION=attribute(xyz,"VEC3"),NORMAL=attribute(normals,"VEC3"),
                     TEXCOORD_0=attribute(uv,"VEC2"))
        doc["meshes"][0]["primitives"].append(dict(material=material,attributes=attribs,
                                                    indices=attribute(tri,"SCALAR")))
    doc["buffers"]=[dict(byteLength=len(data))]
    bounds=np.ptp(np.concatenate((wood[0],leaves_mesh[0])),axis=0)
    return pack(doc,data),bounds.tolist()


def develop(bridge,planet,seed,cache):
    require(isinstance(planet,dict) and 0<=seed<=2**32-1,"Expected a planet and a 32-bit seed")
    request=dict(planet)
    request.setdefault("lineage","tree")
    raw=subprocess.check_output([bridge.resolve(),json.dumps(request),"--grow"])
    recipe=json.loads(raw)
    require(recipe["schema"]==3 and recipe["lineage"]=="tree","Wrong plugin version")
    recipe.update(input=request,seed=seed)
    model,size=assemble(recipe,cache)
    return model,size,recipe


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--bench",type=Path,help="Render a PNG and save the scene with the model")
    parser.add_argument("--cache",type=Path)
    parser.add_argument("--planet",type=json.loads,default={})
    parser.add_argument("--seed",type=int,default=17)
    args=parser.parse_args()
    require(not args.output.exists(),"Choose a new destination")
    model,size,recipe=develop(args.bridge,args.planet,args.seed,args.cache)
    if args.bench:
        span=max(5.65,.91*max(size))
        save_capture(model,size,recipe,args.bench,args.output,framing=[span]*3)
    else:
        args.output.parent.mkdir(exist_ok=True,parents=True)
        with args.output.open("xb") as f:
            f.write(model)
    print(json.dumps(dict(growth=recipe["growth"],sizeMetres=size,sha256=hashlib.sha256(model).hexdigest())))


if __name__=="__main__":
    main()
