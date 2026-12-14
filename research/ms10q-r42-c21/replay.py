"""C21 stage-one independent replay. Only aggregates leave the temporary directory."""
from collections import Counter
import hashlib
import itertools
import json
import math
import os
from pathlib import Path
import pickle
import platform
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
CONTROL = "25818cdad49175161173401d4ef7d0563a60438e"
AREA = "research/ms10q-r42-c23/"
FREEZE = "a671a602201e57dca8bfc03adfbf071d0acd683f"


def need(test, reason):
    if not test:
        raise RuntimeError(reason)


def encode(x):
    return json.dumps(x, separators=(",", ":"), allow_nan=False).encode()


def same(a,b):
    return hashlib.sha256(a).digest()==hashlib.sha256(b).digest() and a==b


def git(rev,path):
    return subprocess.check_output(["git","show",rev+":"+path],cwd=ROOT)


def shape(x,z=0.):
    return dict(parts=[dict(id=k,parent=parent,points=[[u,0.,v],[u,0.,v+1.]],
                           radii=[[.25,.25]]*2,color=[1.,1.,1.,1.])
                       for k,parent,u,v in (("a",None,0.,0.),("b","a",x,z))])


def synthetic():
    return [shape(.25),shape(2.),shape(.5),shape(0.),shape(0.,1.),
            shape(math.nextafter(.5,0.)),shape(math.nextafter(.5,1.))]


def budget_control():
    # R4.1 has 682 complete rounds for six tuples and four remaining probes.
    from morphospace.r4 import contacts
    code = 682-(1+8+64+512)
    target = tuple(-1+(2*sum(((code>>(3*i+j))&1)<<i for i in range(4))+1)/16
                   for j in range(3))
    records = [dict(owner=k,lo=(-1.,)*3,hi=(1.,)*3,radius=.001,center=c)
               for k,c in zip("aaabb",[(-.8,)*3,(-.7,)*3,target,target,(.8,)*3])]
    def distance(record,p):
        return math.dist(record["center"],p)-record["radius"]
    query = contacts.prepare(records,distance)
    need([query(pair)["kind"] for pair in (("a","b"),("b","a"))]==["unknown","overlap"],
         "legacy budget control")


def check_row(prim,pair,row,field):
    proof = row["proof"]
    for key,limit in (("nodes",16384),("depth",48)):
        need(type(proof[key]) is int and 0<=proof[key]<=limit,"proof budget")
    need(type(proof["reason"]) is str and proof["reason"] and
         re.fullmatch("[0-9a-f]{64}",proof["sha256"]), "proof encoding")
    if row["kind"]!="overlap":
        need(row["kind"] in ("gap","tangent","unknown") and
             all(row[k] is None for k in ("indices","point","values")), "invalid negative")
        return
    point = row["point"]
    need(len(point)==3 and all(map(math.isfinite,point)), "point")
    for owner,i,value in zip(pair,row["indices"],row["values"],strict=True):
        need(type(i) is int and 0<=i<len(prim),"index")
        p = prim[i]
        need(p["owner"]==owner and all(a<x<b for a,x,b in
             zip(p["lo"],point,p["hi"],strict=True)), "support")
        w = field.witness(p,point)
        need(w["kind"]=="inside" and w["upper"]<0 and w["margin"]==-w["upper"] and
             math.isfinite(value) and value==w["value"]==field.distance(p,point)<0,"strict sign")


def core(row,swap=False):
    return [row["kind"],row["point"],*(row[k][::-1] if swap and row[k] else row[k]
            for k in ("indices","values"))]


def historic(root,real):
    from morphospace.r4 import field, contacts
    budget_control()
    if real:
        from trial import cases
        jobs = [(v,s,b) for v,s,b,_,_ in cases()]
        need(len(jobs)==6,"cohort")
    else:
        jobs = [(dict(version="morphospace/1",plant=0),42+i%2,b) for i,b in enumerate(synthetic())]
    inputs = []
    counts = Counter()
    for v,s,b in jobs:
        pairs = [(p["parent"],p["id"]) for p in b["parts"] if p["parent"] is not None]
        query = contacts.prepare(field.prepare(b),field.distance)
        rows = [query(pair) for pair in pairs]
        counts.update(r["kind"] for r in rows)
        inputs.append((v,s,b,pairs,rows))
    if real:
        need(counts=={"overlap":100,"unknown":9},"R4.1 control")
    print("R4.1",dict(counts),flush=True)
    (root/"inputs").write_bytes(pickle.dumps(inputs))


def measure(folder,mode,real):
    import morphospace as m
    from morphospace.r4 import field,contacts,union
    inputs = pickle.loads((folder.parent/"inputs").read_bytes())
    totals = Counter()
    for index,(vector,seed,body,pairs,old) in enumerate(inputs):
        snap = m.snapshot(vector,seed,mode)
        original = encode(body)
        prim = field.prepare(body)
        query = contacts.prepare(prim,field.distance)
        rows = union.diagnose(body,prim)
        reflected = [query(pair[::-1]) for pair in reversed(pairs)]
        repeated = [query(pair) for pair in reversed(pairs)]
        for pair,prior,row,back,again in zip(pairs,old,rows,reversed(reflected),
                                            reversed(repeated),strict=True):
            need(tuple(row["owners"])==pair,"parent order")
            check_row(prim,pair,row,field)
            check_row(prim,pair[::-1],back,field)
            totals[prior["kind"]+"_"+row["kind"]] += 1
            if prior["kind"]=="unknown":
                totals["reason_"+row["proof"]["reason"]] += 1
            totals["old_witness_change"] += prior["kind"]=="overlap" and core(prior)!=core(row)
            totals["swap_class"] += row["kind"]!=back["kind"]
            totals["swap_point"] += row["point"]!=back["point"]
            totals["swap_fields"] += encode(core(row))!=encode(core(back,True))
            totals["swap_digest"] += row["proof"]["sha256"]!=back["proof"]["sha256"]
            totals["repeat_change"] += any(encode(row[k])!=encode(again[k]) for k in again)
        if not real:
            kind = rows[0]["kind"]
            allowed = ({"overlap"},{"gap"},{"unknown","tangent"},{"overlap"},
                       {"unknown","tangent"},{"unknown","overlap"},{"unknown","gap"})
            need(kind in allowed[index],"analytic class")
            if index==0:
                forged = dict(repeated[0],proof=dict(repeated[0]["proof"],sha256="0"*64))
                try:
                    contacts.verify(prim,pairs[0],forged)
                except ValueError:
                    pass
                else:
                    raise RuntimeError("forged transcript accepted")
        need(encode(body)==original,"plan mutation")
        for key,obj in (("snapshot",snap),("plan",body),("forward",rows),("back",reflected)):
            (folder/f"{index}.{key}").write_bytes(encode(obj))
    (folder/"totals").write_bytes(encode(totals))
    print(platform.machine(),mode,dict(totals),flush=True)


def run(root,real,short):
    if real:
        need(FREEZE and git(FREEZE,AREA+"FREEZE.md"),"freeze")
        for name in ("audit.jsonl.gz","mid.jsonl"):
            path = "research/ms10q-r2-c17/"+name
            need(git(CONTROL,path)==(ROOT/path).read_bytes(),"schedule")
    env = dict(os.environ,BUILD_ROOT=str(root))
    old = root/"ms10q-r41-c23"
    old.mkdir()
    for name in ("stage.py","probe.py","pins.json","synthetic.py","run.sh"):
        (old/name).write_bytes(git(CONTROL,"research/ms10q-r41-c23/"+name))
    candidate = root/"ms10q-r42-c23"
    candidate.mkdir()
    manifest = git(FREEZE,AREA+"FREEZE.md")
    for name in ("assemble.py","pins.json"):
        data = git(FREEZE,AREA+name)
        need(hashlib.sha256(data).hexdigest().encode() in manifest,"manifest")
        (candidate/name).write_bytes(data)
    driver = candidate/"assemble.py"
    subprocess.run(["python3","-B",driver],cwd=ROOT,env=env,check=True)

    if short:
        subprocess.run(["python3","-B",Path(__file__).with_name("short.py")],cwd=ROOT,
                       env=dict(env,PYTHONPATH=str(root/"r42")),check=True)
        return

    def launch(cmd,folder,arch,mode,rep):
        src = root/("r41" if arch=="control" else "r42")
        subprocess.run([*cmd,"-B",__file__,str(folder),arch,str(mode),str(int(real))],
                       cwd=ROOT,timeout=1200,check=True,env=dict(env,PYTHONHASHSEED=str(rep+1),
                       PYTHONPATH=os.pathsep.join(map(str,(src,src/"tests")))))

    launch(["python3"],root,"control",0,0)
    if real:
        first = (root/"inputs").read_bytes()
        launch(["python3"],root,"control",0,1)
        need(same(first,(root/"inputs").read_bytes()),"legacy repeat")
    runs = {}
    ref = root/"reference"
    ref.mkdir()
    launch(["python3"],ref,"reference",0,0)
    if real:
        other = root/"reference2"
        other.mkdir()
        launch(["python3"],other,"reference",0,1)
        need(all(same(p.read_bytes(),(other/p.name).read_bytes()) for p in ref.iterdir()),
             "reference repeat")
    for code in itertools.product(range(2),repeat=3):
        a,mode,rep = code
        arch = ("arm64","x86_64")[a]
        folder = root/str(len(runs))
        folder.mkdir()
        launch(["arch","-"+arch,sys.executable],folder,arch,mode,rep)
        runs[code] = folder
    failed = False
    for axis,name in enumerate(("architecture","mode","process","reference")):
        pairs = ([(ref,runs[0,0,0])] if axis==3 else
                 [(d,runs[k[:axis]+(1,)+k[axis+1:]]) for k,d in runs.items() if not k[axis]])
        errors = Counter()
        for left,right in pairs:
            names = {p.name for d in (left,right) for p in d.iterdir()}
            for n in names:
                if not same((left/n).read_bytes(),(right/n).read_bytes()):
                    errors[n.split(".")[-1]] += 1
        print(name,len(pairs),"pairs, differences",dict(errors))
        failed |= bool(errors)
    totals = json.loads((ref/"totals").read_bytes())
    need(not failed and not totals["repeat_change"],"replay mismatch")


if __name__=="__main__":
    try:
        if len(sys.argv)==5:
            folder,arch,mode,real = sys.argv[1:]
            if arch in ("control","reference"):
                need(sys.version_info[:3]==(3,10,22) and __debug__,"reference interpreter")
            else:
                need(sys.version_info[:3]==(3,12,0) and platform.machine()==arch,"interpreter")
            if arch=="control":
                historic(Path(folder),bool(int(real)))
            else:
                measure(Path(folder),int(mode),bool(int(real)))
        else:
            base = Path(os.environ["BUILD_ROOT"]).resolve()
            need(ROOT not in (base,*base.parents),"external build")
            need(sys.argv[1:] in ([],["--frozen"],["--short"]),"arguments")
            with tempfile.TemporaryDirectory(dir=base) as tmp:
                run(Path(tmp),"--frozen" in sys.argv,"--short" in sys.argv)
    except Exception as exc:
        import traceback
        print(type(exc).__name__,[(t.name,t.lineno) for t in traceback.extract_tb(exc.__traceback__)],
              str(exc) if type(exc) is RuntimeError else "stopped")
        sys.exit(1)
