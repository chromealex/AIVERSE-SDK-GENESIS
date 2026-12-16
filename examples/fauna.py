"""Generate and optionally capture a skinned grazer from a GENESIS planet."""
import argparse
import json
from pathlib import Path
import subprocess
import numpy as np
from bake import require, save_capture
from fauna_head import head, _curve
from fauna_legs import legs, gait_clip, locomotion
from fauna_mesh import Mesh, encode, unit
from fauna_coat import materials
import gait as native_gait


WORLDS=("earth","superEarth","ocean","redStar","locked","alteredAir")


def blend(a,b,t):
    t=float(np.clip(t,0,1))
    return {a:1-t,b:t} if 0<t<1 else (b if t else a)


def body(mesh,traits):
    length,d,w,h,n,f,tail=[traits[k+"Mm"]*.001 for k in
                           ("trunk","depth","width","leg","neck","head","tail")]
    web=traits["webPermille"]*.001
    fur=traits["coatPermille"]*.001
    half=length*.5
    # Haunch, loin, barrel, withers and breast. Vertical distances are
    # fractions of trunk depth, lateral radii are fractions of full width.
    profile=np.array([
        [-half-.41*d, .044,.033,.004],[-half-.37*d,.252,-.13,.205],
        [-half-.23*d,.416,-.283,.39],[-half,.483,-.327,.478],
        [-half*.73,.467,-.282,.45],[-half*.42,.421,-.306,.407],
        [-half*.10,.405,-.416,.447],[half*.28,.434,-.524,.502],
        [half*.62,.50,-.531,.487],[half*.88,.548+.08*fur,-.501,.47],
        [half*1.1,.461,-.433,.403],[half+.295*d,.348,-.286,.267],
        [half+.396*d,.173,-.13,.139],[half+.414*d,.061,.009,.054],[half+.416*d,.035,.023,.005]])
    # Short-legged morphs have a compact ribcage above the elbows.
    compact=np.clip(d/h-.60,0,.55)*1.65
    profile[4:11,2]+=compact*np.array([0,.015,.045,.086,.128,.145,.09])
    profile[8:11,1]-=compact*np.array([.02,.08,.04])
    profile[7:11,3]-=compact*np.array([.015,.043,.045,.02])
    x=np.linspace(profile[0,0],profile[-1,0],112)
    top,bottom,radius=_curve(profile,x).T
    a=np.arange(80)*2*np.pi/80
    c,s=np.cos(a),np.sin(a)
    y=h+d*((top+bottom)[:,None]+(top-bottom)[:,None]*c)*.5
    z=w*radius[:,None]*s*(1-.09*c)
    skin=[blend("pelvis","spine",1+v/half) if v<0 else blend("spine","chest",v/half) for v in x]
    mesh.grid("body",np.stack(np.broadcast_arrays(x[:,None],y,z),axis=-1),skin)

    def sweep(material,path,depth,width,weights):
        axis=unit(np.gradient(path,axis=0))
        up=np.column_stack((-axis[:,1],axis[:,0],axis[:,2]))
        points=path[:,None,:]+up[:,None,:]*(depth[:,None]*c)[...,None]
        points[:,:,2]+=width[:,None]*s
        mesh.grid(material,points,weights)

    t=np.linspace(0,1,65)
    angle=np.radians(53+np.clip((n/d-1)*12,-2,12)-24*web)
    hunter=traits.get("predator",False)
    if hunter:
        # A low, muscular neck projects the jaw ahead of the chest.
        angle=np.radians(24-10*web)
    # Inclination gradually flattens under the jaw.
    path=np.column_stack((half+n*(np.cos(angle)*t-.061*np.sin(np.pi*t)),
                          h+n*(np.sin(angle)*t+.038*np.sin(np.pi*t)),t*0))
    path[:,1]+=.15*d*compact*t
    scale=_curve(np.array([[0,.21*d,.22*w],[.29,.336*d,.322*w],
                           [.67,.323*f,.229*f],[.88,.246*f,.192*f],[1,.15*f,.131*f]]),t)
    if hunter:
        scale=_curve(np.array([[0,.37*d,.32*w],[.29,.40*d,.38*w],
                               [.67,.33*f,.26*f],[.88,.27*f,.21*f],[1,.19*f,.16*f]]),t)
    sweep("neck",path,*scale.T,[blend("chest","neck",v*2) if v<.5 else
                                blend("neck","head",(v-.63)/.37) for v in t])
    center=path[-1].copy()
    head(mesh,traits,center)
    anchor=np.array([-half-.29*d,h+.281*d,0])
    path=anchor+tail*np.column_stack((-(.49+.46*web)*t-.085*np.sin(t*np.pi),
                                      -(.85-.62*web)*t+.066*np.sin(t*2*np.pi),t*0))
    if hunter:
        path=anchor+tail*np.column_stack((-.92*t,-.28*t-.16*t*t+.06*np.sin(t*np.pi),t*0))
    tuft=(.065+.087*fur+.07*web)*d*(1.55 if hunter else 1)
    width=_curve(np.array([[0,.076*d],[.28,tuft*.62],[.68,tuft],[.9,tuft*.61],[1,.0005]]),t)[:,0]
    sweep("tail",path,width*(1-.54*web),width*(1+1.65*web),
          [blend("pelvis","tail",u*5) for u in t])
    return [("root",None,[0.,0.,0.]),("pelvis","root",[-half,h,0]),
            ("spine","pelvis",[0.,h,0]),("chest","spine",[half,h,0]),
            ("neck","chest",[half,h+.16*d,0]),("head","neck",center),("tail","pelvis",anchor)]


def develop(bridge,planet,seed=17,allow_history=False,gait="legacy"):
    request=json.dumps(planet,allow_nan=False,separators=(",",":"))
    recipe=json.loads(subprocess.check_output([Path(bridge).resolve(),request,"--fauna"]))
    return build(recipe,planet,seed,allow_history,bridge if gait=="native" else None)


def build(recipe,planet,seed=17,allow_history=False,bridge=None,lod=0,gaits=False):
    """Bake a grazer from a fauna recipe, also the grazer entry of a world reply.

    With a bridge the native `gait` method animates Walk, WalkRootMotion and Idle and
    its summary goes to `recipe["gait"]`; without one the offline reference walk is kept."""
    require(recipe["schema"]==5 and recipe["lineage"]=="grazer","Expected GENESIS fauna schema 5")
    require(recipe["bodyPlan"]=="deer" and recipe["experiment"]=="shared-ancestor",
            "This generator only supports the shared deer body plan")
    require(recipe["status"]=="living" or (recipe["status"]=="last-survivor" and allow_history),
            f'Grazer extinct at {recipe["extinctAt"]}. Use --last-survivor for generation {recipe["generation"]}.')
    require(0<=seed<2**32,"Expected an unsigned 32-bit pattern seed")
    traits=dict(recipe["anatomy"],gravityMilliG=recipe["habitat"]["gravityMilliG"])
    traits["predator"]=recipe.get("role")=="predator"
    mesh=Mesh()
    skeleton=body(mesh,traits)
    joints=legs(mesh,traits)
    recipe.update(input=planet,seed=seed,locomotion=locomotion(traits,joints))
    # Centre the bind pose for comparison across very different neck and tail lengths.
    xs=[p[:,0] for group in mesh.parts.values() for p,*_ in group]
    offset=(min(x.min() for x in xs)+max(x.max() for x in xs))*.5
    for x in xs:
        x-=offset
    rig=[(name,parent,np.array(p,dtype=float)-[offset,0.,0.]) for name,parent,p in skeleton+joints]
    if bridge is None:
        clip=gait_clip(traits,joints)
    else:
        request=native_gait.rig_request(
            rig,native_gait.deer_legs(),traits["gravityMilliG"],head="head",tail="tail",
            # A slower stalking walk. The native solver still sets reach and contact.
            froude=160 if traits["predator"] else None)
        if gaits:
            request["gaits"]=True
        reply=native_gait.solve(bridge,request)
        recipe["gait"]=native_gait.summary(reply)
        clip=native_gait.clips(reply)
    # Reduce only after centring so every LOD keeps exactly the same bind pose.
    if lod:
        mesh=mesh.reduced(lod)
        recipe["lod"]=lod
    blob,size=encode(mesh,rig,clip,materials(recipe),recipe)
    return blob,size,recipe


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge",type=Path)
    parser.add_argument("output",type=Path,help="New directory for renders or new GLB file without --bench")
    group=parser.add_mutually_exclusive_group()
    group.add_argument("--planet",type=json.loads,default={"preset":"earth"})
    group.add_argument("--all",action="store_true",help="Generate one subdirectory or GLB for each world")
    parser.add_argument("--bench",type=Path)
    parser.add_argument("--seed",type=int,default=17)
    parser.add_argument("--last-survivor",action="store_true",help="Allow a historical specimen after extinction")
    parser.add_argument("--gait",choices=("native","legacy"),default="native",
                        help="Native gait method (Walk, WalkRootMotion, Idle) or the offline reference walk")
    args=parser.parse_args()
    if args.all:
        args.output.mkdir(parents=True)
    for planet in ([{"preset":k} for k in WORLDS] if args.all else [args.planet]):
        blob,size,recipe=develop(args.bridge,planet,args.seed,args.last_survivor,args.gait)
        dest=args.output
        if args.all:
            dest/=planet["preset"]+("" if args.bench else ".glb")
        if args.bench:
            save_capture(blob,size,recipe,args.bench,dest,framing=[.90*max(size),size[1],0])
        else:
            require(dest.suffix.lower()==".glb","Expected a GLB filename")
            with dest.open("xb") as stream:
                stream.write(blob)
        print(recipe["preset"],recipe["status"],recipe["generation"],len(blob),flush=True)


if __name__=="__main__":
    main()
