"""C21 Q1 stage-one deterministic GLB replay. Standard library only."""
import argparse
import zlib
from contextlib import contextmanager
import hashlib
from itertools import combinations
import json
import math
import multiprocessing as mp
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

NAMES = "tree grass shrub fern cactus fish quadruped bird arthropod biped serpent medusa cephalopod hexapod".split()
SEEDS = (42,43)
MODES = (0,0,1,1)
ASSETS = {".glb",".gltf",".bin",".obj",".fbx",".dae",".ply",".stl",".blend",".usd",".usdz",".3ds",".mesh",".png",".jpg",".jpeg",".webp",".ktx2",".bmp",".tga"}


class Fail(Exception):
    pass


def need(ok, code):
    if not ok:
        raise Fail(code)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def unique(pairs):
    obj = dict(pairs)
    need(len(obj)==len(pairs), "duplicate-key")
    return obj


def decode(raw):
    def invalid(_):
        raise Fail("nonfinite")
    return json.loads(raw, object_pairs_hook=unique, parse_constant=invalid)


def canonical(obj):
    return json.dumps(obj, allow_nan=False, sort_keys=True, separators=(",",":")).encode()


def embedded(data):
    """Check container, embedded geometry, and skin presence. C24 owns geometry."""
    need(type(data) is bytes and len(data)>=28 and len(data)%4==0, "length")
    magic,version,length,n,kind = struct.unpack_from("<4sIII4s",data)
    need((magic,version,length,kind)==(b"glTF",2,len(data),b"JSON"), "header")
    need(n%4==0 and 28+n<=length,"json-length")
    size,kind = struct.unpack_from("<I4s",data,20+n)
    need(kind==b"BIN\x00" and size>0 and size+28+n==length,"binary")
    doc = decode(data[20:20+n].decode("utf8"))
    need(doc["asset"]["version"]=="2.0","asset")
    def inspect(o):
        if isinstance(o,dict):
            for k,v in o.items():
                need(k.lower() not in ("uri","url","extensions","extensionsused","extensionsrequired"),"external")
                inspect(v)
        elif isinstance(o,list):
            for v in o:
                inspect(v)
        elif isinstance(o,str):
            need("://" not in o and not o.lower().startswith(("data:","file:")),"resource")
    inspect(doc)
    need(len(doc["buffers"])==1,"buffers")
    real=doc["buffers"][0]["byteLength"]
    need(type(real) is int and 0<real<=size<real+4,"byteLength")
    views=doc["bufferViews"]
    for v in views:
        start=v.get("byteOffset",0)
        length=v["byteLength"]
        need(v["buffer"]==0 and type(start) is int and type(length) is int and
             start>=0 and length>0 and start+length<=real,"view")
    def index(i,arr):
        need(type(i) is int and 0<=i<len(arr),"index")
        return arr[i]
    def accessor(i):
        item=index(i,doc["accessors"])
        index(item["bufferView"],views)
        need(item["count"]>0,"empty")
        return item
    need(doc["meshes"] and doc["skins"] and doc["nodes"],"content")
    used=set()
    for node in doc["nodes"]:
        if "mesh" in node:
            index(node["mesh"],doc["meshes"])
            used.add(node["mesh"])
            skin=index(node["skin"],doc["skins"])
            need(skin["joints"],"skeleton")
            accessor(skin["inverseBindMatrices"])
    need(len(used)==len(doc["meshes"]),"unbound")
    for mesh in doc["meshes"]:
        need(mesh["primitives"],"primitives")
        for p in mesh["primitives"]:
            for key in ("POSITION","NORMAL","JOINTS_0","WEIGHTS_0"):
                accessor(p["attributes"][key])
            accessor(p["indices"])
    return digest(data[28+n:])


def png(raw):
    """Validate encoded boundaries and checksums. C10 owns pixel semantics."""
    need(raw.startswith(b"\x89PNG\r\n\x1a\n"),"signature")
    offset=8
    seen=False
    while offset+12<=len(raw):
        n,kind=struct.unpack_from(">I4s",raw,offset)
        end=offset+12+n
        need(end<=len(raw),"chunk-size")
        need(zlib.crc32(raw[offset+4:end-4])==struct.unpack_from(">I",raw,end-4)[0],"crc")
        if offset==8:
            need(kind==b"IHDR" and n==13 and min(struct.unpack_from(">II",raw,16))>0,"ihdr")
        else:
            need(kind!=b"IHDR","duplicate-ihdr")
        if kind==b"IEND":
            need(seen and n==0 and end==len(raw),"iend")
            return
        if kind==b"IDAT" and n:
            seen=True
        offset=end
    raise Fail("truncated")


def image_bytes(data):
    """Return each encoded image in GLB order. Never write image data."""
    embedded(data)
    n=struct.unpack_from("<I",data,12)[0]
    doc=decode(data[20:20+n])
    images=doc.get("images")
    need(isinstance(images,list) and images,"images")
    views=doc["bufferViews"]
    textures=doc["textures"]
    materials=doc["materials"]
    def at(i,seq):
        need(type(i) is int and 0<=i<len(seq),"resource-index")
        return seq[i]
    resources=[]
    for im in images:
        need(im.get("mimeType")=="image/png","image-type")
        view=at(im["bufferView"],views)
        need("byteStride" not in view,"image-stride")
        start=28+n+view.get("byteOffset",0)
        raw=data[start:start+view["byteLength"]]
        png(raw)
        resources.append(raw)
    used=set()
    for mesh in doc["meshes"]:
        for primitive in mesh["primitives"]:
            mat=at(primitive["material"],materials)
            pbr=mat["pbrMetallicRoughness"]
            slots=[pbr["baseColorTexture"],pbr["metallicRoughnessTexture"]]
            if "normalTexture" in mat:
                slots.append(mat["normalTexture"])
            for slot in slots:
                source=at(slot["index"],textures)["source"]
                at(source,images)
                used.add(source)
    need(len(used)==len(images),"unused-image")
    return tuple(resources)


def consistent(outputs):
    blocks=[image_bytes(b) for b in outputs]
    hashes=[list(map(digest,items)) for items in blocks]
    need(all(x==blocks[0] for x in blocks) and all(x==hashes[0] for x in hashes),
         "image-mismatch")
    need(len({digest(b) for b in outputs})==1 and all(b==outputs[0] for b in outputs),
         "glb-mismatch")
    return outputs[0],hashes[0]


def reject_mesh(event,args):
    if event=="open" and isinstance(args[0],(bytes,str)):
        if Path(os.fsdecode(args[0])).suffix.lower() in ASSETS:
            raise Fail("external-file")
    if event in ("socket.connect","socket.getaddrinfo"):
        raise Fail("network")


def worker(conn,root,mode):
    sys.path.insert(0,str(root))
    sys.addaudithook(reject_mesh)
    try:
        from morphospace import generate_q1
        while True:
            job=conn.recv()
            if job is None:
                return
            vector,seed,invalid=job
            before=canonical(vector)
            try:
                try:
                    result,audit=generate_q1(vector,seed,mode=mode)
                except (TypeError,ValueError) as exc:
                    if not invalid:
                        if str(exc)=="C7 stitch unavailable":
                            raise Fail("stitch")
                        if str(exc).startswith("thickness part="):
                            raise Fail("thickness")
                        raise
                    need(str(exc).startswith("seed "),"wrong-seed-refusal")
                    result=b""
                else:
                    need(not invalid,"accepted-seed")
                    need(type(result) is bytes and result,"not-bytes")
                    need(audit["schema"]=="ms10q/1" and audit["sha256"]==digest(result),"audit")
                need(canonical(vector)==before,"input-mutated")
            except Exception as exc:
                result=b"FAIL:"+(str(exc) if isinstance(exc,Fail) else type(exc).__name__).encode()
            conn.send_bytes(result)
    finally:
        conn.close()


@contextmanager
def producers(root):
    ctx=mp.get_context("spawn")
    jobs=[]
    try:
        for i,mode in enumerate(MODES):
            parent,child=ctx.Pipe()
            proc=ctx.Process(target=worker,args=(child,root,mode))
            os.environ["PYTHONHASHSEED"]=str(123+i)
            proc.start()
            child.close()
            jobs.append((parent,proc))
        need(len({p.pid for _,p in jobs})==4,"workers")
        yield [c for c,_ in jobs]
    finally:
        for c,p in jobs:
            try:
                c.send(None)
            except (BrokenPipeError, OSError):
                pass
            c.close()
            p.join(2)
            if p.is_alive():
                p.kill()
                p.join()


def compare(workers,vector,seed,invalid=False):
    for i,c in enumerate(workers):
        v=dict(reversed(vector.items())) if i%2 else vector
        c.send((v,seed,invalid))
    outputs=[]
    for i,c in enumerate(workers):
        need(c.poll(300),"worker-timeout")
        b=c.recv_bytes(128*1024**2)
        outputs.append(b)
    errors=[b[5:].decode() if b.startswith(b"FAIL:") else "ok" for b in outputs]
    if any(e!="ok" for e in errors):
        raise Fail("workers-"+"-".join(errors))
    if invalid:
        need(all(b==b"" for b in outputs),"invalid-output")
        return
    return consistent(outputs)


def points(samples,events=()):
    ts=list(samples)
    need(all(type(t) in (float,int) and math.isfinite(t) and 0<=t<=1 for t in ts)
         and sorted(set(ts))==ts and {0,.25,.5,.75,1}<=set(ts),"samples")
    for t in events:
        need(all(round(t+d,14) in ts for d in (-1e-6,0.,1e-6) if 0<=t+d<=1),"event-gap")
    return ts

def cli(root,tmp,v,seed,mode,expected):
    req=tmp/"anonymous.json"
    req.write_bytes(canonical(v))
    out=tmp/f"sample-{mode}-{seed}.glb"
    result=subprocess.run([sys.executable,"-B","-m","morphospace","--mode",str(mode),
                           "--seed",str(seed),"--input",str(req),"--output",str(out)],
                          cwd=root,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=300)
    need(result.returncode==0 and out.is_file(),"cli")
    need(out.read_bytes()==expected,"cli-bytes")
    out.unlink()


def replay(root,native,tmp,report,only):
    sys.path.insert(0,str(root))
    os.environ.update(MORPH_NATIVE=str(native),TMPDIR=str(tmp),BUILD_ROOT=str(tmp),
                      PYTHONDONTWRITEBYTECODE="1")
    binaries=[native/("morphospace_"+str(i)) for i in (0,1)]
    need(all(p.is_file() and os.access(p,os.X_OK) for p in binaries),"missing-package")
    need(not binaries[0].samefile(binaries[1]),"mode-alias")
    report["package"]=[digest(p.read_bytes()) for p in binaries]
    src=root/"morphospace"
    need(not any(f.suffix.lower() in ASSETS for f in src.rglob("*")),"packaged-mesh")
    from morphospace import traits, generate_q1
    refs={}
    for name in NAMES:
        v=decode((src/"references"/(name+".json")).read_bytes())
        traits.validate(v)
        refs[name]=v
    need(len({traits.canonical(v) for v in refs.values()})==14,"duplicate-reference")
    primary={}
    with producers(root) as workers:
        def run_case(v,endpoint=None,command=False):
            report["cases"]+=1
            case=report["cases"]
            signatures=[]
            for seed in SEEDS:
                try:
                    b,images=compare(workers,v,seed)
                    binary=embedded(b)
                    h=digest(b)
                    if endpoint:
                        need(primary.get((endpoint,seed))==h,"endpoint")
                    if command:
                        primary[command,seed]=h
                        for mode in (0,1):
                            cli(root,tmp,v,seed,mode,b)
                    report["outputs"].append([case,seed,len(b),h,binary,images])
                    signatures.append((binary,images))
                except (Fail,ValueError,TypeError,KeyError,IndexError) as exc:
                    report["errors"].append([case,seed,str(exc) if isinstance(exc,Fail)
                                             else type(exc).__name__])
            if len(signatures)==2:
                if signatures[0][0]!=signatures[1][0]:
                    report["changed"]+=1
                    if command:
                        report["changedReferences"]+=1
                if signatures[0][1]!=signatures[1][1]:
                    report["changedTextures"]+=1
        for name,v in refs.items():
            run_case(v,command=name)
        for seed in (0,2**32-1):
            try:
                compare(workers,refs[NAMES[0]],seed)
            except Fail as exc:
                report["errors"].append([0,seed,str(exc)])
        for seed in (-1,2**32,False,1.25,"42",None):
            try:
                compare(workers,refs[NAMES[0]],seed,True)
            except Fail as exc:
                report["errors"].append([0,seed,str(exc)])
        if not only:
            from morphospace import transitions
            for a,b in combinations(sorted(refs),2):
                x,y=refs[a],refs[b]
                ts=points(transitions.samples(x,y),transitions.events(x,y))
                for t in ts:
                    v=transitions.interpolate(x,y,t)
                    traits.validate(v)
                    run_case(v,a if t==0 else b if t==1 else None)
                report["pairs"]+=1
                print("pairs",report["pairs"],"outputs",len(report["outputs"]),
                      "errors",len(report["errors"]),flush=True)
            need(report["pairs"]==91 and report["cases"]==5469,"schedule")
        need(not report["errors"],"case-failures")
        need(report["changedReferences"]>0,"seed-ignored")
        need(len(report["outputs"])==2*report["cases"],"incomplete")
        need(report["package"]==[digest(p.read_bytes()) for p in binaries],"package-changed")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",type=Path,default=Path.cwd(),help="Integrated source root")
    parser.add_argument("--native",type=Path,help="Directory containing both packaged drivers")
    parser.add_argument("--report",type=Path,help="New or replaceable JSON report outside source")
    parser.add_argument("--references-only",action="store_true",help="Skip transition samples")
    args=parser.parse_args()
    root=args.root.resolve()
    out=args.report
    if not out and "BUILD_ROOT" not in os.environ:
        print('{"failure":"missing-build-root"}')
        return 2
    out=(out or Path(os.environ["BUILD_ROOT"])/"morphospace-replay.json").resolve()
    native=(args.native or Path(os.environ.get("MORPH_NATIVE",str(out.parent/"native")))).resolve()
    result=dict(scope="references" if args.references_only else "full",pairs=0,outputs=[],errors=[],cases=0,changedTextures=0,
                changed=0,changedReferences=0,modes=MODES,ok=False)
    try:
        need(not out.is_relative_to(root) and out.suffix==".json","external-report")
        out.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=out.parent) as temp:
            replay(root,native,Path(temp),result,args.references_only)
        result["ok"]=True
    except Exception as exc:
        result["failure"]=str(exc) if isinstance(exc,Fail) else type(exc).__name__
    if result.get("failure")!="external-report":
        with tempfile.NamedTemporaryFile(dir=out.parent,delete=False) as file:
            file.write(canonical(result)+b"\n")
        os.replace(file.name,out)
    result["verified"]=len(result.pop("outputs"))
    result["rejected"]=len(result.pop("errors"))
    print(canonical(result).decode())
    return int(not result["ok"])


if __name__=="__main__":
    sys.exit(main())
