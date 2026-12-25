"""Indexed ring surfaces, skin weights and a glTF 2.0 skeleton for GENESIS fauna."""
from collections import defaultdict
import numpy as np
from bake import pack, require


def unit(v):
    return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-14)


class Mesh:
    def __init__(self):
        self.parts=defaultdict(list)

    def grid(self,material,points,joint):
        """A sweep with shared normals and a separate UV seam along the back."""
        p=np.asarray(points,dtype=float)
        n,m,_=p.shape
        require(n>=2 and m>=3 and np.isfinite(p).all(),"Bad surface")
        around=np.roll(p,-1,axis=1)-np.roll(p,1,axis=1)
        normal=unit(np.cross(np.gradient(p,axis=0),around))
        reverse=np.sum(normal*(p-p.mean(axis=1,keepdims=True)))<0
        if reverse:
            normal=-normal
        if isinstance(joint,(str,dict)):
            joint=[joint]*n
        require(len(joint)==n,"One skin assignment per ring")
        def seam(v):
            return np.concatenate((v,v[:,:1]),axis=1).reshape(-1,3)
        uv=np.stack(np.meshgrid(np.linspace(0,1,n),np.linspace(0,1,m+1),indexing="ij"),axis=-1)
        starts=np.arange(n*(m+1)).reshape(n,m+1)[:-1,:-1]
        faces=(starts[...,None]+[0,m+1,1,1,m+1,m+2]).reshape(-1,3)
        if reverse:
            faces=faces[:,::-1]
        self.parts[material].append((seam(p),seam(normal),uv.reshape(-1,2),faces,joint,m+1))

    def ellipsoid(self,material,center,radii,joint,basis=None):
        a=np.linspace(-np.pi/2+.006,np.pi/2-.006,21)[:,None]
        b=np.arange(32)*2*np.pi/32
        xyz=np.stack(np.broadcast_arrays(np.sin(a),np.cos(a)*np.cos(b),np.cos(a)*np.sin(b)),axis=-1)
        xyz*=np.array(radii)
        if basis is not None:
            xyz=xyz@np.asarray(basis).T
        self.grid(material,xyz+center,joint)

    def tube(self,material,centers,radii,joint,sides=16):
        points=np.asarray(centers)
        direction=unit(np.gradient(points,axis=0))
        v=np.eye(3)[np.argmin(abs(direction[0]))]
        frames=[]
        for d in direction:
            v=unit(v-d*np.dot(v,d))
            frames.append(v)
        side=np.asarray(frames)
        a=np.arange(sides)[:,None]*(2*np.pi/sides)
        ring=side[:,None,:]*np.cos(a)+np.cross(direction,side)[:,None,:]*np.sin(a)
        self.grid(material,points[:,None,:]+ring*np.broadcast_to(radii,(len(points),))[:,None,None],joint)

    # GPU-TWIN: exempt — offline downsampling of a single GLB before export.
    def reduced(self,lod):
        """Resample rings, keeping both ends, UV seam and the original bone weights."""
        require(lod in (1,2),"Animal LOD must be 0, 1 or 2")
        result=Mesh()
        step=2**lod
        for material,parts in self.parts.items():
            for points,_,_,_,skin,stride in parts:
                grid=points.reshape(-1,stride,3)[:,:-1]
                n,m=grid.shape[:2]
                rows=np.rint(np.linspace(0,n-1,min(n,max(4,1+(n-1)//step)))).astype(int)
                cols=np.rint(np.linspace(0,m,min(m,max(6,m//step)),endpoint=False)).astype(int)
                # Preserve the sole contact point even on a coarse paw.
                if grid[:,:,1].min()<.001:
                    r,c=np.unravel_index(grid[:,:,1].argmin(),(n,m))
                    rows=np.union1d(rows,[r])
                    cols=np.union1d(cols,[c])
                result.grid(material,grid[rows][:,cols],[skin[i] for i in rows])
        return result

    def tangents(self,key):
        # UV rows follow the sweep, columns go around each ring. Include
        # handedness so a viewer can reconstruct the bitangent at the seam.
        frames=[]
        for p,n,_,_,_,stride in self.parts[key]:
            pos=p.reshape(-1,stride,3)
            du=np.gradient(pos,axis=0).reshape(-1,3)
            tangent=unit(du-np.sum(du*n,axis=1,keepdims=True)*n)
            ring=pos[:,:-1]
            dv=np.roll(ring,-1,axis=1)-np.roll(ring,1,axis=1)
            dv=np.concatenate((dv,dv[:,:1]),axis=1).reshape(-1,3)
            sign=np.where(np.sum(np.cross(n,tangent)*dv,axis=1)<0,-1.,1.)
            frames.append(np.column_stack((tangent,sign)))
        return np.concatenate(frames)

    def surface(self,key,bones):
        points,normals,uv,indices,joints,weights=[],[],[],[],[],[]
        offset=0
        for p,n,t,i,skin,stride in self.parts[key]:
            points.append(p)
            normals.append(n)
            uv.append(t)
            indices.append(i+offset)
            ids=np.zeros((len(skin),4),dtype=np.uint16)
            values=np.zeros(ids.shape)
            for row,entry in enumerate(skin):
                if isinstance(entry,str):
                    entry={entry:1.}
                require(1<=len(entry)<=4 and min(entry.values())>=0 and sum(entry.values())>0,
                        "Invalid skin influence")
                for col,(name,w) in enumerate(entry.items()):
                    ids[row,col]=bones[name]
                    values[row,col]=w/sum(entry.values())
            joints.append(np.repeat(ids,stride,axis=0))
            weights.append(np.repeat(values,stride,axis=0))
            offset+=len(p)
        return tuple(np.concatenate(x) for x in (points,normals,uv,indices,joints,weights))


def encode(mesh,skeleton,clip,materials,recipe):
    """Export a bind pose using absolute metric joint positions and local animation keys.

    `clip` is one `(times, translations, rotations)` walk named Walk, or a list of clips, each
    a dict with name, times, translations and rotations (or a tuple in that order). Translation
    keys are absolute local translations, rotations local XYZW, times in seconds."""
    data=bytearray()
    doc=dict(asset=dict(version="2.0",generator="AIVERSE GENESIS",extras=dict(genesis=recipe)),
             scene=0,scenes=[dict(nodes=[0,1])],meshes=[dict(primitives=[])],
             nodes=[dict(name=recipe.get("role",recipe["lineage"]).capitalize(),mesh=0,skin=0)],skins=[],materials=[],textures=[],
             images=[],accessors=[],bufferViews=[])

    def view(blob):
        data.extend(bytes(-len(data)%4))
        doc["bufferViews"].append(dict(buffer=0,byteOffset=len(data),byteLength=len(blob)))
        data.extend(blob)
        return len(doc["bufferViews"])-1

    def attribute(values,kind,component=5126,bounds=False):
        a=np.asarray(values,dtype={5126:"<f4",5125:"<u4",5123:"<u2"}[component])
        require(np.isfinite(a).all(),"Non-finite attribute")
        acc=dict(bufferView=view(a.tobytes()),componentType=component,type=kind,count=len(a))
        if bounds:
            acc.update(min=np.atleast_1d(a.min(axis=0)).tolist(),max=np.atleast_1d(a.max(axis=0)).tolist())
        doc["accessors"].append(acc)
        return len(doc["accessors"])-1

    bones={name:k for k,(name,_,_) in enumerate(skeleton)}
    require(len(bones)==len(skeleton) and skeleton[0][1] is None,"Bad skeleton")
    pivot={name:np.asarray(p) for name,_,p in skeleton}
    matrices=np.tile(np.eye(4),(len(bones),1,1))
    for k,(name,parent,point) in enumerate(skeleton):
        local=pivot[name].copy()
        if parent is not None:
            require(bones[parent]<k,"Parent order")
            local-=pivot[parent]
            doc["nodes"][1+bones[parent]].setdefault("children",[]).append(k+1)
        matrices[k,3,:3]=-pivot[name]  # column-major inverse bind
        doc["nodes"].append(dict(name=name,translation=local.tolist()))
    doc["skins"].append(dict(skeleton=1,joints=list(range(1,len(bones)+1)),
                             inverseBindMatrices=attribute(matrices,"MAT4")))
    low=np.full(3,np.inf)
    high=-low
    for name in sorted(mesh.parts):
        pos,normal,uv,tri,joints,weights=mesh.surface(name,bones)
        low=np.minimum(low,pos.min(axis=0))
        high=np.maximum(high,pos.max(axis=0))
        mat,images=materials(name)
        for key,pixels in images.items():
            tex=len(doc["images"])
            doc["images"].append(dict(bufferView=view(pixels),mimeType="image/png"))
            doc["textures"].append(dict(source=tex))
            if key=="normalTexture":
                mat[key]=dict(index=tex,scale=.48)
            else:
                mat["pbrMetallicRoughness"][key]=dict(index=tex)
        doc["materials"].append(mat)
        attr=dict(POSITION=attribute(pos,"VEC3",bounds=True),NORMAL=attribute(normal,"VEC3"),
                  TEXCOORD_0=attribute(uv,"VEC2"),JOINTS_0=attribute(joints,"VEC4",5123),
                  WEIGHTS_0=attribute(weights,"VEC4"))
        if "normalTexture" in mat:
            attr["TANGENT"]=attribute(mesh.tangents(name),"VEC4")
        indices=attribute(tri.ravel(),"SCALAR",5125)
        for index in attr.values():
            doc["bufferViews"][doc["accessors"][index]["bufferView"]]["target"]=34962
        doc["bufferViews"][doc["accessors"][indices]["bufferView"]]["target"]=34963
        doc["meshes"][0]["primitives"].append(dict(attributes=attr,material=len(doc["materials"])-1,
                                                    indices=indices))
    if clip is not None:
        clips=[("Walk",*clip)] if isinstance(clip,tuple) and len(clip)==3 else clip
        doc["animations"]=[]
        for entry in clips:
            name,times,translations,rotations=((entry["name"],entry["times"],entry["translations"],
                                                entry["rotations"]) if isinstance(entry,dict) else entry)
            times=np.asarray(times,dtype=float)
            require(times[0]==0 and np.all(np.diff(times)>0),"Bad animation times")
            clock=attribute(times,"SCALAR",bounds=True)
            anim=dict(name=name,channels=[],samplers=[])
            for path,keys,kind in (("translation",translations,"VEC3"),("rotation",rotations,"VEC4")):
                for bone,values in keys.items():
                    require(len(values)==len(times),"Mismatched key count")
                    anim["channels"].append(dict(sampler=len(anim["samplers"]),
                                                 target=dict(node=1+bones[bone],path=path)))
                    anim["samplers"].append(dict(input=clock,output=attribute(values,kind),interpolation="LINEAR"))
            require(anim["channels"],"Empty animation")
            doc["animations"].append(anim)
    for key in ("textures","images"):
        if not doc[key]:
            del doc[key]
    doc["buffers"]=[dict(byteLength=len(data))]
    return pack(doc,data),(high-low).tolist()
