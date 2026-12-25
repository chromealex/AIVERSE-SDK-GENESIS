"""Deterministic pigment and fine relief maps for a single grazer."""
import struct
import zlib
import numpy as np


def png(rgb):
    def chunk(tag,data):
        return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data))
    h,w,_=rgb.shape
    rows=np.zeros((h,w*3+1),np.uint8)
    rows[:,1:]=np.clip(rgb,0,255).astype(np.uint8).reshape(h,-1)
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",w,h,8,2,0,0,0))
            +chunk(b"IDAT",zlib.compress(rows.tobytes(),4))+chunk(b"IEND",b""))


def mix(a,b,t):
    t=np.clip(t,0,1)[...,None]
    return a*(1-t)+b*t


def materials(recipe):
    a=recipe["anatomy"]
    web=a["webPermille"]*.001
    fur=a["coatPermille"]*.001
    load=(a["limbPermille"]-1000)/640
    red=(recipe["habitat"]["redPermille"]-520)/350
    long=(a["neckMm"]-620)/240
    coat=mix([168,107,61],[91,59,40],load)
    coat=mix(coat,[149,68,33],red)
    coat=mix(coat,[203,172,119],long)
    coat=mix(coat,[179,170,151],(fur-.75)*7)
    coat=mix(coat,[64,85,96],web)
    hunter=recipe.get("role")=="predator"
    if hunter:
        coat=mix(coat,[87,89,93],.81)
    # Optional designer style tint from the GENESIS world reply.
    look=recipe.get("look")
    if look:
        coat=mix(coat,look["tintRgb"],look["tintPermille"]*.001)
    cream=mix([241,214,177],[204,216,215],web)
    pigments=dict(body=coat,coat=coat,neck=coat,tail=coat,cream=cream,
                  mane=coat*.48,horn=[115,86,60],hoof=[63,53,48],dark=[40,30,27],
                  eye=[18,13,10],iris=[133,78,32],nose=[44,36,35],ear=[158,98,84],glint=[255]*3)

    def maps(name,base):
        size=768 if name=="body" else 384
        rng=np.random.default_rng([recipe["seed"],zlib.crc32(name.encode())])
        u,v=np.meshgrid(np.arange(size)/size,np.arange(size)/size)
        grain=rng.standard_normal(u.shape)
        fibre=sum(np.roll(grain,k,axis=1) for k in range(6))*.408
        warp=.006*fibre+.009*np.sin(31*u+17*v)+.008*np.sin(43*v-52*u)
        height=np.cos(2*np.pi*v)+warp
        color=np.broadcast_to(base,(size,size,3))
        if name in ("body","neck"):
            # Pigmentation follows the dorsal axis and brightens under the belly.
            color=mix(color,base*.42,(height-.40)*1.23)
            color=mix(color,cream,(-height-.43)*2.5 * (np.clip(1.7*u-.19,0,.73) if name=="neck" else 1))
            if name=="body":
                flank=np.clip((.55-abs(height-.18))*2.5,0,1)
                stripe=np.sin(62*(u+warp*.45)+height*1.6)+.28*np.sin(113*u+height*4)
                color=mix(color,base*.27,flank*(.82+.14*np.sin(87*u))*np.clip(red,0,1)*np.clip(stripe*2-.55,0,.8))
                pale=np.zeros_like(u)
                for x,y,r in rng.uniform([.11,-.22,.007],[.81,.55,.018],(48,3)):
                    dist=((u-x)*1.3)**2+((height-y)*.25)**2
                    pale=np.maximum(pale,np.clip(2-dist/r**2,0,1))
                if hunter:
                    saddle=np.clip((height-.08+.13*np.cos(8*u)+warp)*1.6,0,1)
                    color=mix(color,base*.38,saddle)
                else:
                    color=mix(color,cream,pale*.57*np.clip(1-web-abs(red)-abs(load)-abs(long)*.35,0,1))
            if long>0:
                # A warm reticulated pattern for tall browsers.
                near=np.full_like(u,10.)
                for x,y in rng.uniform([0,-1],[1,1],(65,2)):
                    near=np.minimum(near,np.hypot(u-x+warp,(height-y)*.37))
                color=mix(color,base*.54,np.clip((.058-near)*100,0,1)*long)
        if name=="tail":
            color=mix(color,cream,(-height+.02)*2)
            color=mix(color,base*.23,(u-.72)*5)
        if name=="horn":
            fibre+=3*np.sin(u*197+warp*6)
            color=mix(color,base*.30,u**2)
        relief=(fibre*.78+grain*.42)*(1-.68*web)
        dy,dx=np.gradient(relief)
        normal=np.stack([-dx,-dy,np.full_like(dx,2.4)],axis=2)
        normal/=np.linalg.norm(normal,axis=2,keepdims=True)
        return dict(baseColorTexture=png(color+(11*relief+55*warp)[...,None]),
                    normalTexture=png(127.5*(1+normal)))

    def material(name):
        base=np.asarray(pigments[name],float)
        roughness=dict(eye=.11,iris=.18,glint=.1,nose=.28,hoof=.43,horn=.54).get(name,.84-.46*web)
        images=maps(name,base) if name in ("body","neck","coat","cream","tail","horn","mane") else {}
        factor=[1.,1.,1.] if images else ((base/255)**2.2).tolist()
        pbr=dict(baseColorFactor=factor+[1.],metallicFactor=0.,roughnessFactor=roughness)
        return dict(name=name,pbrMetallicRoughness=pbr,doubleSided=True),images
    return material
