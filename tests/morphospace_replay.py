"""C21 stage-one deterministic GLB replay. Standard library only."""
import argparse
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
ASSETS = {".glb",".gltf",".bin",".obj",".fbx",".dae",".ply",".stl",".blend",".usd",".usdz",".3ds",".mesh"}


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
        from morphospace import generate
        while True:
            job=conn.recv()
            if job is None:
                return
            vector,seed,invalid=job
            before=canonical(vector)
            try:
                result=generate(vector,seed,mode=mode)
            except (TypeError,ValueError):
                if not invalid:
                    raise
                result=b""
            else:
                need(not invalid,"accepted-seed")
                need(type(result) is bytes and result,"not-bytes")
            need(canonical(vector)==before,"input-mutated")
            conn.send_bytes(result)
    except Exception as exc:
        conn.send_bytes(b"FAIL:"+(str(exc) if isinstance(exc,Fail) else type(exc).__name__).encode())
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
        if b.startswith(b"FAIL:"):
            raise Fail("worker-"+str(i)+"-"+b[5:].decode())
        outputs.append(b)
    hashes=[digest(b) for b in outputs]
    if len(set(hashes))!=1 or any(b!=outputs[0] for b in outputs):
        raise Fail("mismatch-"+"-".join(hashes))
    return outputs[0]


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
    from morphospace import traits
    refs={}
    for name in NAMES:
        report["case"]=name
        v=decode((src/"references"/(name+".json")).read_bytes())
        traits.validate(v)
        refs[name]=v
    need(len({traits.canonical(v) for v in refs.values()})==14,"duplicate-reference")
    primary={}
    with producers(root) as workers:
        def run_case(label,v,endpoint=None,command=False):
            report["case"]=label
            sigs=[]
            for seed in SEEDS:
                report["seed"]=seed
                b=compare(workers,v,seed)
                geometry=embedded(b)
                h=digest(b)
                sigs.append(geometry)
                if endpoint:
                    need(primary[endpoint,seed]==h,"endpoint")
                if command:
                    primary[label,seed]=h
                    for mode in (0,1):
                        cli(root,tmp,v,seed,mode,b)
                report["outputs"].append([label,seed,len(b),h,geometry])
            if sigs[0]!=sigs[1]:
                report["changed"]+=1
                if command:
                    report["changedReferences"]+=1
        for name,v in refs.items():
            run_case(name,v,command=True)
        for seed in (0,2**32-1):
            report.update(case="boundary",seed=seed)
            embedded(compare(workers,refs[NAMES[0]],seed))
        for seed in (-1,2**32,False,1.25,"42",None):
            report.update(case="invalid",seed=seed)
            compare(workers,refs[NAMES[0]],seed,True)
        need(report["changedReferences"]>0,"seed-ignored")
        if not only:
            from morphospace import transitions
            for a,b in combinations(sorted(refs),2):
                report["case"]=a+"+"+b
                x,y=refs[a],refs[b]
                ts=points(transitions.samples(x,y),transitions.events(x,y))
                for t in ts:
                    v=transitions.interpolate(x,y,t)
                    traits.validate(v)
                    run_case(f"{a}+{b}@{t!r}",v,a if t==0 else b if t==1 else None)
                report["pairs"]+=1
                print("pairs",report["pairs"],"outputs",len(report["outputs"]),flush=True)
            need(report["pairs"]==91,"pair-count")
    report.pop("case",None)
    report.pop("seed",None)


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
    result=dict(scope="references" if args.references_only else "full",pairs=0,outputs=[],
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
    result["cases"]=len(result.pop("outputs"))//2
    print(canonical(result).decode())
    return int(not result["ok"])


if __name__=="__main__":
    sys.exit(main())
